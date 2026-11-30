// growable buffers from bl_mutablebuffer.cpp, handed out as void* from a pool of 512. one made on a static buffer
// cannot grow.
#pragma once

#include "bl.h"

struct blStaticBuffer;

void BlMutableBuffer_ReleasePool();
void* BlMutableBuffer_CreateInt(u32 capacity, const char* file, u32 line, blStaticBuffer* staticBuffer);
void BlMutableBuffer_Destroy(void* buffer);
u32 BlMutableBuffer_GetSize(void* buffer);
blErrorCode BlMutableBuffer_AppendData(void* buffer, const u8* data, u32 size);
blErrorCode BlMutableBuffer_PostAppendData(void* buffer, u8** data, u32 size);
u8* BlMutableBuffer_GetData(void* buffer);
void BlMutableBuffer_Clear(void* buffer);

#define BlMutableBuffer_Create(capacity, staticBuffer) \
    BlMutableBuffer_CreateInt(capacity, __FILE__, __LINE__, staticBuffer)
