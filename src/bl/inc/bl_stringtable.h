// packed string storage from bl_stringtable.cpp.
#pragma once

#include "bl_staticbuffer.h"

struct blStringTable {
    int owned; // 0x0
    char* pData; // 0x4
    u32 capacity; // 0x8
    u32 used; // 0xc
    blStaticBuffer* staticBuffer; // 0x10
};
CHECK_SIZE(blStringTable, 0x14);

// strings are kept as offsets into pData (offset 0 is an empty string), stored in a const char*.
blErrorCode BlStringTable_Init(blStringTable* table, u32 size, blStaticBuffer* staticBuffer);
blErrorCode BlStringTable_SerializeIn(blStringTable* table, const u8* data);
blErrorCode BlStringTable_SerializeIntoNewData(blStringTable* table, const u8* data, blStaticBuffer* staticBuffer);
blErrorCode BlStringTable_SerializeOut(blStringTable* table, void* mutableBuffer);
blErrorCode BlStringTable_SerializeOut(blStringTable* table, u8* data, u32 size, u32* written);
void BlStringTable_Free(blStringTable* table);
void BlStringTable_Reset(blStringTable* table);
const char* BlStringTable_AddStringAndReturnString(blStringTable* table, const char* text, int unique);
const char* BlStringTable_AddString(blStringTable* table, const char* text, int unique);
const char* BlStringTable_RemapString(const blStringTable* table, const char* offset);
