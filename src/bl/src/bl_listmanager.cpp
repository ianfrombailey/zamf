#include "bl_listmanager.h"

#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"

#include <cstdint>

// 'BLLS'
static const u32 kListFileMagic = 0x534c4c42;

// the file: a list count, a {count, hash, anchorHash} header per list, every list's string offsets in order, then
// the string table.
struct SListFileHeader {
    u32 count; // 0x0
    u32 hash; // 0x4
    u32 anchorHash; // 0x8
};

// 0011c488
blErrorCode BlListManager_Init(blListManager* manager, const char* path, blStaticBuffer* loadBuffer,
                               blStaticBuffer* staticBuffer, u32 anchorCount)
{
    manager->staticBuffer = staticBuffer;
    manager->anchors = new blHashTable<SListReferenceAnchor, 4>(anchorCount);
    u32 capacity = loadBuffer == nullptr ? 0 : BlStaticBuffer_GetMaxPossibleAlloc(loadBuffer);
    void* buffer = BlMutableBuffer_Create(capacity, loadBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, kListFileMagic, 1, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    manager->listCount = data[0];
    if (staticBuffer == nullptr)
        manager->lists = static_cast<blList*>(malloc(data[0] * sizeof(blList)));
    else
        manager->lists = reinterpret_cast<blList*>(BlStaticBuffer_AllocInt(staticBuffer, data[0] * sizeof(blList),
                                                                            __FILE__, __LINE__));
    const SListFileHeader* headers = reinterpret_cast<const SListFileHeader*>(data + 1);
    const u32* offsets = data + data[0] * 3 + 1;
    for (u32 i = 0; i < data[0]; i++) {
        blList* list = &manager->lists[i];
        const SListFileHeader* header = &headers[i];
        list->hash = header->hash;
        list->anchorHash = header->anchorHash;
        list->count = header->count;
        if (staticBuffer == nullptr)
            list->items = static_cast<const char**>(malloc(list->count * sizeof(const char*)));
        else
            list->items = reinterpret_cast<const char**>(
                BlStaticBuffer_AllocInt(staticBuffer, list->count * sizeof(const char*), __FILE__, __LINE__));
        u32 count = header->count;
        // the offsets are kept as pointers until the string table is in.
        for (u32 j = 0; j < list->count; j++)
            list->items[j] = reinterpret_cast<const char*>(static_cast<uintptr_t>(offsets[j]));
        offsets += count;
    }
    BlStringTable_SerializeIntoNewData(&manager->strings, reinterpret_cast<const u8*>(offsets), staticBuffer);
    for (u32 i = 0; i < data[0]; i++) {
        blList* list = &manager->lists[i];
        for (u32 j = 0; j < list->count; j++)
            list->items[j] = BlStringTable_RemapString(&manager->strings, list->items[j]);
    }
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 0011c6f0
void BlListManager_ClearLastCategoryTables(blListManager* manager)
{
    manager->anchors->RemoveAll();
}

// 0011c704
void BlListManager_Free(blListManager* manager)
{
    if (manager->anchors != nullptr)
        delete manager->anchors;
    BlStringTable_Free(&manager->strings);
    if (manager->staticBuffer == nullptr) {
        for (u32 i = 0; i < manager->listCount; i++) {
            if (manager->lists[i].items != nullptr)
                free(manager->lists[i].items);
        }
        if (manager->lists != nullptr)
            free(manager->lists);
    } else {
        for (u32 i = 0; i < manager->listCount; i++)
            BlStaticBuffer_Release(manager->staticBuffer, reinterpret_cast<u8*>(manager->lists[i].items));
        BlStaticBuffer_Release(manager->staticBuffer, reinterpret_cast<u8*>(manager->lists));
    }
}

// 0011c7d0: lists sharing an anchor take turns: the second pick reuses the first one's index, then the anchor
// is cleared.
const char* BlListManager_GetRandomItem(blListManager* manager, u32 hash)
{
    blList* list = nullptr;
    for (u32 i = 0;; i++) {
        if (i >= manager->listCount)
            return nullptr;
        list = &manager->lists[i];
        if (list->hash == hash)
            break;
    }
    if (list->count == 0)
        return nullptr;
    u32 index = BlRandom_NextUInt(0, list->count - 1);
    if (list->anchorHash != 0) {
        SListReferenceAnchor* anchor = manager->anchors->GetItem(list->anchorHash);
        if (anchor == nullptr || anchor->index >= list->count || anchor->list == hash) {
            SListReferenceAnchor value;
            value.list = hash;
            value.index = index;
            manager->anchors->SetItem(list->anchorHash, value);
        } else {
            index = anchor->index;
            manager->anchors->RemoveItem(list->anchorHash);
        }
    }
    return list->items[index];
}

// 0011c8b4
static blList* L_BlListManager_GetList(blListManager* manager, u32 hash)
{
    for (u32 i = 0;; i++) {
        if (i >= manager->listCount)
            return nullptr;
        blList* list = &manager->lists[i];
        if (list->hash == hash) {
            if (list->count != 0)
                return list;
            return nullptr;
        }
    }
}

// 0011c908: true when any item of the list is in the text. no null check on the list.
bool BlListManager_ListSubstringMatches(blListManager* manager, u32 hash, const char* text)
{
    blList* list = L_BlListManager_GetList(manager, hash);
    for (u32 i = 0; i < list->count; i++) {
        if (strstr(text, list->items[i]) != nullptr)
            return true;
    }
    return false;
}

// 0011c968: no checks.
const char* BlListManager_GetItemAtIndex(blListManager* manager, u32 hash, u32 index)
{
    blList* list = L_BlListManager_GetList(manager, hash);
    return list->items[index];
}

// 0011c994
u32 BlListManager_GetListSize(blListManager* manager, u32 hash)
{
    blList* list = L_BlListManager_GetList(manager, hash);
    if (list == nullptr)
        return 0;
    return list->count;
}
