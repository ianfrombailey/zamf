#include "bl_stringtable.h"

#include "bl_debug.h"
#include "bl_mutablebuffer.h"

#include <cstdlib>

// "BLST" read as a little endian word.
static const u32 kStringTableTag = 0x54534c42;

// 0013d520
blErrorCode BlStringTable_Init(blStringTable* table, u32 size, blStaticBuffer* staticBuffer)
{
    table->staticBuffer = staticBuffer;
    table->owned = 1;
    table->capacity = size + 1;
    if (staticBuffer == nullptr)
        table->pData = static_cast<char*>(malloc(table->capacity));
    else
        table->pData = reinterpret_cast<char*>(BlStaticBuffer_AllocInt(staticBuffer, table->capacity, __FILE__, __LINE__));
    *table->pData = '\0';
    table->used = 1;
    return kBlErrorSuccess;
}

// 0013d590: points into data, which must outlive the table.
blErrorCode BlStringTable_SerializeIn(blStringTable* table, const u8* data)
{
    u32 tag;
    BlMemCpy(&tag, data, 4);
    if (tag != kStringTableTag)
        return BlDebug_PushError(kBlErrorBadDataCode, __FILE__, __LINE__, false);
    u32 size;
    BlMemCpy(&size, data + 4, 4);
    table->staticBuffer = nullptr;
    table->owned = 0;
    table->capacity = size;
    table->used = size;
    table->pData = reinterpret_cast<char*>(const_cast<u8*>(data + 8));
    return kBlErrorSuccess;
}

// 0013d5f8
blErrorCode BlStringTable_SerializeIntoNewData(blStringTable* table, const u8* data, blStaticBuffer* staticBuffer)
{
    u32 tag;
    BlMemCpy(&tag, data, 4);
    if (tag != kStringTableTag)
        return BlDebug_PushError(kBlErrorBadDataCode, __FILE__, __LINE__, false);
    u32 size;
    BlMemCpy(&size, data + 4, 4);
    table->staticBuffer = staticBuffer;
    table->owned = 1;
    table->capacity = size;
    table->used = size;
    if (staticBuffer == nullptr)
        table->pData = static_cast<char*>(malloc(table->used));
    else
        table->pData = reinterpret_cast<char*>(BlStaticBuffer_AllocInt(staticBuffer, table->used, __FILE__, __LINE__));
    BlMemCpy(table->pData, data + 8, table->used);
    return kBlErrorSuccess;
}

// 0013d6ac
blErrorCode BlStringTable_SerializeOut(blStringTable* table, void* mutableBuffer)
{
    u8 tag[4] = {'B', 'L', 'S', 'T'};
    blErrorCode error = BlMutableBuffer_AppendData(mutableBuffer, tag, 4);
    if (error != kBlErrorSuccess)
        return error;
    error = BlMutableBuffer_AppendData(mutableBuffer, reinterpret_cast<const u8*>(&table->used), 4);
    if (error != kBlErrorSuccess)
        return error;
    error = BlMutableBuffer_AppendData(mutableBuffer, reinterpret_cast<const u8*>(table->pData), table->used);
    if (error != kBlErrorSuccess)
        return error;
    return kBlErrorSuccess;
}

// 0013d720
blErrorCode BlStringTable_SerializeOut(blStringTable* table, u8* data, u32 size, u32* written)
{
    *written = 0;
    u32 tag = kStringTableTag;
    u32 need = 4;
    if (size < need)
        return kBlErrorOutOfSpace;
    BlMemCpy(data + *written, &tag, 4);
    *written += 4;
    need += 4;
    if (size < need)
        return kBlErrorOutOfSpace;
    BlMemCpy(data + *written, &table->used, 4);
    *written += 4;
    need += table->used;
    if (size < need)
        return kBlErrorOutOfSpace;
    BlMemCpy(data + *written, table->pData, table->used);
    *written += table->used;
    return kBlErrorSuccess;
}

// 0013d7e0
void BlStringTable_Free(blStringTable* table)
{
    if (table->owned != 0) {
        if (table->staticBuffer == nullptr) {
            if (table->pData != nullptr)
                free(table->pData);
        } else {
            BlStaticBuffer_Release(table->staticBuffer, reinterpret_cast<u8*>(table->pData));
        }
    }
    BlMemZero(table, sizeof(blStringTable));
}

// 0013d828
void BlStringTable_Reset(blStringTable* table)
{
    *table->pData = '\0';
    table->used = 1;
}

// 0013d840: finds text among the stored strings (the empty one at 0 is skipped).
static const char* L_FindString(const blStringTable* table, const char* text)
{
    const char* p = table->pData;
    bool matching = false;
    int at = 0;
    const char* start = nullptr;
    for (;;) {
        while (true) {
            if (static_cast<u32>(p - table->pData) >= table->used) {
                if (!matching)
                    start = nullptr;
                return start;
            }
            if (*p == '\0')
                break;
            if (matching) {
                if (*p == text[at])
                    at++;
                else
                    matching = false;
            }
            p++;
        }
        if (matching && text[at] == '\0')
            break;
        p++;
        if (static_cast<u32>(p - table->pData) < table->used) {
            if (*p != '\0') {
                matching = true;
                at = 0;
                start = p;
            }
        } else {
            matching = false;
        }
    }
    return start;
}

// 0013d904
const char* BlStringTable_AddStringAndReturnString(blStringTable* table, const char* text, int unique)
{
    return BlStringTable_RemapString(table, BlStringTable_AddString(table, text, unique));
}

// 0013d93c: returns the offset. growing frees the old data with free even when a static buffer gave it, as in
// the original.
const char* BlStringTable_AddString(blStringTable* table, const char* text, int unique)
{
    uintptr_t offset = table->used;
    if (unique != 0) {
        const char* found = L_FindString(table, text);
        if (found != nullptr)
            return reinterpret_cast<const char*>(static_cast<uintptr_t>(found - table->pData));
    }
    u32 length = BlStrLen(text);
    u32 size = table->used + length + 1;
    if (table->capacity < size) {
        char* data = static_cast<char*>(malloc(size));
        *data = '\0';
        if (table->used != 0)
            BlMemCpy(data, table->pData, table->used);
        table->capacity = size;
        if (table->owned != 0 && table->pData != nullptr)
            free(table->pData);
        table->pData = data;
        table->owned = 1;
    }
    BlMemCpy(table->pData + table->used, text, length + 1);
    table->used = size;
    return reinterpret_cast<const char*>(offset);
}

// 0013da18: an offset past the end gives the empty string at 0.
const char* BlStringTable_RemapString(const blStringTable* table, const char* offset)
{
    uintptr_t at = reinterpret_cast<uintptr_t>(offset);
    if (at < table->used)
        return table->pData + at;
    return table->pData;
}
