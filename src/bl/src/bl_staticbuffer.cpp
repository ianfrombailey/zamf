#include "bl_staticbuffer.h"

#include "bl_debug.h"
#include "bl_func.h"

#include <cstdlib>

// 0013d23c
blErrorCode BlStaticBuffer_Init(blStaticBuffer* buffer, u32 size)
{
    u32 aligned = BlWordAlignOffset(size);
    buffer->pData = static_cast<u8*>(malloc(aligned));
    if (buffer->pData == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    buffer->size = aligned;
    buffer->frontUsed = 0;
    buffer->backStart = aligned;
    buffer->fromFront = 0;
    return kBlErrorSuccess;
}

// 0013d2a0
void BlStaticBuffer_Free(blStaticBuffer* buffer)
{
    if (buffer->pData != nullptr)
        free(buffer->pData);
}

// 0013d2bc: null when it does not fit. the first block comes from the back, then the ends take turns.
u8* BlStaticBuffer_AllocInt(blStaticBuffer* buffer, u32 size, const char* file, u32 line)
{
    u32 aligned = BlWordAlignOffset(size);
    u32 total = aligned + 8;
    if (buffer->backStart - buffer->frontUsed < total)
        return nullptr;
    u8* block;
    u32 tag;
    if (buffer->fromFront == 0) {
        buffer->backStart -= total;
        block = buffer->pData + buffer->backStart;
        tag = aligned << 2 | 1;
    } else {
        block = buffer->pData + buffer->frontUsed;
        buffer->frontUsed += total;
        tag = aligned << 2 | 2 | 1;
    }
    buffer->fromFront = buffer->fromFront == 0;
    BlMemCpy(block, &tag, 4);
    BlMemCpy(block + aligned + 4, &tag, 4);
    return block + 4;
}

// 0013d394
bool BlStaticBuffer_OwnsBlock(blStaticBuffer* buffer, u8* block)
{
    return buffer->pData < block && block < buffer->pData + buffer->size;
}

// 0013d3c0: marks the block free, then gives back every free block at that end.
void BlStaticBuffer_Release(blStaticBuffer* buffer, u8* block)
{
    u32* header = reinterpret_cast<u32*>(block - 4);
    u32 tag = *header;
    *header &= ~1u;
    block[tag >> 2] &= 0xfe;
    if ((*header & 2) == 0) {
        while (buffer->backStart < buffer->size &&
            (*reinterpret_cast<u32*>(buffer->pData + buffer->backStart) & 1) == 0)
            buffer->backStart += (*reinterpret_cast<u32*>(buffer->pData + buffer->backStart) >> 2) + 8;
    } else {
        while (buffer->frontUsed != 0) {
            u32* footer = reinterpret_cast<u32*>(buffer->pData + buffer->frontUsed - 4);
            if ((*footer & 1) != 0)
                break;
            buffer->frontUsed = buffer->frontUsed - (*footer >> 2) - 8;
        }
    }
}

// 0013d48c
void BlStaticBuffer_ReleaseAll(blStaticBuffer* buffer)
{
    buffer->frontUsed = 0;
    buffer->backStart = buffer->size;
}

// 0013d4a4
u32 BlStaticBuffer_GetMaxPossibleAlloc(blStaticBuffer* buffer)
{
    if (buffer->backStart - buffer->frontUsed < 9)
        return 0;
    if (buffer->backStart - buffer->frontUsed - 8 < 8)
        return 0;
    return buffer->backStart - buffer->frontUsed - 16;
}

// 0013d4e0
bool BlStaticBuffer_HasAllocations(blStaticBuffer* buffer)
{
    return !(buffer->frontUsed == 0 && buffer->backStart == buffer->size);
}

// 0013d504
u32 BlStaticBuffer_GetTotalAllocSize(blStaticBuffer* buffer)
{
    return buffer->frontUsed + buffer->size - buffer->backStart;
}
