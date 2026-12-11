#include "bl_mutablebuffer.h"

#include "bl_debug.h"
#include "bl_pool.h"
#include "bl_staticbuffer.h"
#include "PortSave.h"

#include <cstdlib>
#include <mutex>

struct SMutableBuffer {
    blStaticBuffer* pStaticBuffer; // 0x00
    u32 capacity;                  // 0x04
    u32 size;                      // 0x08
    u8* pData;                     // 0x0c
};
CHECK_SIZE(SMutableBuffer, 0x10);

// 00403e10: made on the first create
static blPool<SMutableBuffer, 512>* s_pMutableBufferPool;
// port: the save thread makes buffers too
static std::mutex s_poolMutex;

// 0011f5e4
void BlMutableBuffer_ReleasePool()
{
    PortSave_Wait();
    if (s_pMutableBufferPool != nullptr) {
        s_pMutableBufferPool->ReleaseAll();
        delete s_pMutableBufferPool;
        s_pMutableBufferPool = nullptr;
    }
}

// 0011f62c: null when the pool is full (the reserve does not check) or the memory is not there.
void* BlMutableBuffer_CreateInt(u32 capacity, const char* file, u32 line, blStaticBuffer* staticBuffer)
{
    std::lock_guard<std::mutex> lock(s_poolMutex);
    if (s_pMutableBufferPool == nullptr)
        s_pMutableBufferPool = new blPool<SMutableBuffer, 512>();
    SMutableBuffer* buffer = s_pMutableBufferPool->Reserve();
    if (buffer == nullptr)
        return nullptr;
    buffer->pStaticBuffer = staticBuffer;
    buffer->capacity = capacity;
    buffer->size = 0;
    buffer->pData = nullptr;
    if (capacity != 0) {
        if (buffer->pStaticBuffer == nullptr)
            buffer->pData = static_cast<u8*>(malloc(capacity));
        else
            buffer->pData = BlStaticBuffer_AllocInt(buffer->pStaticBuffer, capacity, __FILE__, __LINE__);
        if (buffer->pData == nullptr) {
            s_pMutableBufferPool->Release(buffer);
            return nullptr;
        }
    }
    return buffer;
}

// 0011f710
void BlMutableBuffer_Destroy(void* handle)
{
    SMutableBuffer* buffer = static_cast<SMutableBuffer*>(handle);
    if (buffer->pData != nullptr) {
        if (buffer->pStaticBuffer == nullptr) {
            if (buffer->pData != nullptr)
                free(buffer->pData);
        } else {
            BlStaticBuffer_Release(buffer->pStaticBuffer, buffer->pData);
        }
    }
    std::lock_guard<std::mutex> lock(s_poolMutex);
    s_pMutableBufferPool->Release(buffer);
}

// 0011f768
u32 BlMutableBuffer_GetSize(void* handle)
{
    return static_cast<SMutableBuffer*>(handle)->size;
}

// 0011f77c: doubles the capacity, or more if needed.
static blErrorCode L_BlMutableBuffer_EnsureCapacity(SMutableBuffer* buffer, u32 capacity)
{
    if (buffer->capacity >= capacity)
        return kBlErrorSuccess;
    u32 grown = BlMax(buffer->capacity * 2, capacity);
    if (buffer->pStaticBuffer != nullptr)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    u8* data = static_cast<u8*>(malloc(grown));
    if (data == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    BlMemCpy(data, buffer->pData, buffer->size);
    if (buffer->pData != nullptr)
        free(buffer->pData);
    buffer->pData = data;
    buffer->capacity = grown;
    return kBlErrorSuccess;
}

// 0011f82c
blErrorCode BlMutableBuffer_AppendData(void* handle, const u8* data, u32 size)
{
    SMutableBuffer* buffer = static_cast<SMutableBuffer*>(handle);
    blErrorCode error = L_BlMutableBuffer_EnsureCapacity(buffer, buffer->size + size);
    if (error != kBlErrorSuccess)
        return error;
    BlMemCpy(buffer->pData + buffer->size, data, size);
    buffer->size += size;
    return kBlErrorSuccess;
}

// 0011f888: reserves size bytes at the end and gives back where to write them.
blErrorCode BlMutableBuffer_PostAppendData(void* handle, u8** data, u32 size)
{
    SMutableBuffer* buffer = static_cast<SMutableBuffer*>(handle);
    blErrorCode error = L_BlMutableBuffer_EnsureCapacity(buffer, buffer->size + size);
    if (error != kBlErrorSuccess)
        return error;
    *data = buffer->pData + buffer->size;
    buffer->size += size;
    return kBlErrorSuccess;
}

// 0011f8d8
u8* BlMutableBuffer_GetData(void* handle)
{
    return static_cast<SMutableBuffer*>(handle)->pData;
}

// 0011f8ec
void BlMutableBuffer_Clear(void* handle)
{
    static_cast<SMutableBuffer*>(handle)->size = 0;
}
