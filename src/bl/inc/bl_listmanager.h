// named lists of strings loaded from a BLLS file, with random picks. from bl_listmanager.cpp.
#pragma once

#include "bl_hashtable.h"
#include "bl_stringtable.h"

struct SListReferenceAnchor {
    u32 list; // 0x0: hash of the list that made the pick
    u32 index; // 0x4
};

struct blList {
    u32 hash; // 0x0
    u32 anchorHash; // 0x4: lists with the same anchor share their last random index
    u32 count; // 0x8
    const char** items; // 0xc
};
CHECK_SIZE(blList, 0x10);

struct blListManager {
    u32 unknown0; // 0x0
    blStaticBuffer* staticBuffer; // 0x4
    u32 listCount; // 0x8
    blList* lists; // 0xc
    blStringTable strings; // 0x10
    blHashTable<SListReferenceAnchor, 4>* anchors; // 0x24
};
CHECK_OFFSET(blListManager, strings, 0x10);
CHECK_OFFSET(blListManager, anchors, 0x24);

blErrorCode BlListManager_Init(blListManager* manager, const char* path, blStaticBuffer* loadBuffer,
                               blStaticBuffer* staticBuffer, u32 anchorCount);
void BlListManager_ClearLastCategoryTables(blListManager* manager);
void BlListManager_Free(blListManager* manager);
const char* BlListManager_GetRandomItem(blListManager* manager, u32 hash);
bool BlListManager_ListSubstringMatches(blListManager* manager, u32 hash, const char* text);
const char* BlListManager_GetItemAtIndex(blListManager* manager, u32 hash, u32 index);
u32 BlListManager_GetListSize(blListManager* manager, u32 hash);
