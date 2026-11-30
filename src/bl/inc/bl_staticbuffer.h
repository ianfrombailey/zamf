// a fixed buffer that hands out blocks from both ends in turn, from bl_staticbuffer.cpp. each block has a u32 tag
// before and after it: size << 2, bit 1 set for blocks from the front, bit 0 set while in use.
#pragma once

#include "bl.h"

struct blStaticBuffer {
    u8* pData;      // 0x00
    u32 size;       // 0x04
    u32 frontUsed;  // 0x08: bytes used from the front
    u32 backStart;  // 0x0c: start of the blocks taken from the back
    int fromFront;  // 0x10: where the next block comes from
};
CHECK_SIZE(blStaticBuffer, 0x14);

blErrorCode BlStaticBuffer_Init(blStaticBuffer* buffer, u32 size);
void BlStaticBuffer_Free(blStaticBuffer* buffer);
u8* BlStaticBuffer_AllocInt(blStaticBuffer* buffer, u32 size, const char* file, u32 line);
bool BlStaticBuffer_OwnsBlock(blStaticBuffer* buffer, u8* block);
void BlStaticBuffer_Release(blStaticBuffer* buffer, u8* block);
void BlStaticBuffer_ReleaseAll(blStaticBuffer* buffer);
u32 BlStaticBuffer_GetMaxPossibleAlloc(blStaticBuffer* buffer);
bool BlStaticBuffer_HasAllocations(blStaticBuffer* buffer);
u32 BlStaticBuffer_GetTotalAllocSize(blStaticBuffer* buffer);
