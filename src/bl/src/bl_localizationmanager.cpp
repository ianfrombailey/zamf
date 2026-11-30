#include "bl_localizationmanager.h"

#include "bl_hashtable.h"
#include "bl_mutablearray.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "bl_stringtable.h"

#include <cstdint>

// 'BLLM'
static const u32 kMetadataMagic = 0x4d4c4c42;
// 'BLLP'
static const u32 kLanguagePackMagic = 0x504c4c42;

struct SLocalizationManager {
    blLocale* active; // 0x0
    blMutableArray<blLocale>* locales; // 0x4
    blHashTable<const char*, 4>* strings; // 0x8: by hash
    blStaticBuffer* staticBuffer; // 0xc
    blStringTable table; // 0x10
};
CHECK_OFFSET(SLocalizationManager, table, 0x10);
CHECK_SIZE(SLocalizationManager, 0x24);

// 0011ce94
static void L_BlLocalizationManager_UnloadLocalizations(SLocalizationManager* manager)
{
    BlStringTable_Free(&manager->table);
    if (manager->staticBuffer != nullptr)
        BlStaticBuffer_ReleaseAll(manager->staticBuffer);
    manager->strings->RemoveAll();
    manager->active = nullptr;
}

// 0011ced0: 0x28 bytes are allocated for a 0x24 byte manager.
void* BlLocalizationManager_Init(blStaticBuffer* staticBuffer)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(malloc(sizeof(SLocalizationManager) + 4));
    if (manager == nullptr)
        return nullptr;
    BlMemZero(manager, sizeof(SLocalizationManager) + 4);
    manager->staticBuffer = staticBuffer;
    manager->locales = new blMutableArray<blLocale>();
    manager->strings = new blHashTable<const char*, 4>(0x2000);
    BlStringTable_Init(&manager->table, 0, staticBuffer);
    BlLocalizationManager_SerializeInMetadata(manager, nullptr);
    return manager;
}

// 0011cf60
void BlLocalizationManager_Free(void* handle)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    L_BlLocalizationManager_UnloadLocalizations(manager);
    if (manager->locales != nullptr) {
        delete manager->locales;
        manager->locales = nullptr;
    }
    if (manager->strings != nullptr) {
        delete manager->strings;
        manager->strings = nullptr;
    }
    manager->active = nullptr;
    if (manager != nullptr)
        free(manager);
}

// 0011cfd0
bool BlLocalizationManager_SupportsLocale(void* manager, u32 codeHash)
{
    return false;
}

// 0011cfe0
void BlLocalizationManager_SerializeInMetadata(void* handle, void* buffer)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    void* data = buffer;
    if (buffer == nullptr)
        data = BlMutableBuffer_Create(0, nullptr);
    if (BlResourceMgr_LoadBlFile("localizations.bllm", kMetadataMagic, 1, data, nullptr) == kBlErrorSuccess) {
        const u32* header = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(data));
        const u32* record = header + 1;
        for (u32 i = 0; i < header[0]; i++) {
            blLocale locale;
            BlMemCpy(&locale, record, sizeof(blLocale));
            manager->locales->PushBack(locale);
            record += sizeof(blLocale) / 4;
        }
    }
    if (buffer == nullptr)
        BlMutableBuffer_Destroy(data);
}

// 0011d0d8: falls back to en.bllp when the pack is missing. the file: two equal counts, the string offsets, the
// hashes, then the string table.
blErrorCode BlLocalizationManager_SerializeInSingleLanguagePack(void* handle, const char* code, void* buffer)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    if (code == nullptr)
        return kBlErrorBadHandle;
    if (manager->active != nullptr)
        return kBlErrorBadOperation;
    void* data = buffer;
    if (buffer == nullptr)
        data = BlMutableBuffer_Create(0, nullptr);
    char path[0x204];
    BlStrCpy(path, code, sizeof(path));
    BlStrCat(path, ".bllp", sizeof(path));
    blErrorCode error = BlResourceMgr_LoadBlFile(path, kLanguagePackMagic, 1, data, nullptr);
    if (error == kBlErrorFileNotFound)
        error = BlResourceMgr_LoadBlFile("en.bllp", kLanguagePackMagic, 1, data, nullptr);
    if (error != kBlErrorSuccess) {
        if (buffer == nullptr)
            BlMutableBuffer_Destroy(data);
        return error;
    }
    const u32* header = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(data));
    const u32* cursor = header + 2;
    if (header[0] != header[1]) {
        if (buffer == nullptr)
            BlMutableBuffer_Destroy(data);
        return kBlErrorBadData;
    }
    {
        blMutableArray<const u32*> offsets;
        for (u32 i = 0; i < header[0]; i++) {
            const u32* offset = cursor;
            offsets.PushBack(offset);
            cursor++;
        }
        const u32* hashes = cursor;
        for (u32 i = 0; i < header[0]; i++) {
            // the offset is kept as a pointer until the string table is in.
            const char* value = reinterpret_cast<const char*>(static_cast<uintptr_t>(*offsets[i]));
            manager->strings->SetItem(hashes[i], value);
        }
        cursor += header[0];
    }
    if (manager->table.owned != 0)
        BlStringTable_Free(&manager->table);
    blErrorCode result = BlStringTable_SerializeIntoNewData(&manager->table, reinterpret_cast<const u8*>(cursor),
                                                            manager->staticBuffer);
    const char** entry = nullptr;
    while (manager->strings->IterationHasNext(entry)) {
        u32 hash;
        entry = manager->strings->IterationNext(entry, &hash);
        if (*entry == nullptr) {
            if (buffer == nullptr)
                BlMutableBuffer_Destroy(data);
            return kBlErrorBadHandle;
        }
        const char* offset = *entry;
        const char* text = BlStringTable_RemapString(&manager->table, offset);
        manager->strings->SetItem(hash, text);
    }
    if (buffer == nullptr)
        BlMutableBuffer_Destroy(data);
    return result;
}

// 0011d390: once a locale is active every other one fails with a bad operation (the pack load refuses).
blErrorCode BlLocalizationManager_SetLocale(void* handle, u32 codeHash, u32 unused)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    blLocale* locale = nullptr;
    u32 count = manager->locales->GetNumItems();
    for (u32 i = 0; i < count; i++) {
        blLocale* item = &(*manager->locales)[i];
        if (BlHash(item->code) == codeHash) {
            locale = item;
            break;
        }
    }
    if (locale == nullptr)
        return kBlErrorItemNotFound;
    if (manager->active == locale)
        return kBlErrorBadOperation;
    if (manager->active == nullptr)
        L_BlLocalizationManager_UnloadLocalizations(manager);
    blErrorCode error = BlLocalizationManager_SerializeInSingleLanguagePack(manager, locale->code, nullptr);
    if (error == kBlErrorSuccess)
        manager->active = locale;
    return error;
}

// 0011d450
u32 BlLocalizationManager_NumLocales(void* handle)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    if (manager->locales == nullptr)
        return 0;
    return manager->locales->GetNumItems();
}

// 0011d478
const char* BlLocalizationManager_GetActiveLocaleName(void* handle)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    if (manager->active == nullptr)
        return nullptr;
    return manager->active->name;
}

// 0011d498
const char* BlLocalizationManager_GetActiveLocaleCodeString(void* handle)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    if (manager->active == nullptr)
        return nullptr;
    return manager->active->code;
}

// 0011d4b8
u32 BlLocalizationManager_GetActiveLocaleCodeHash(void* handle)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    if (manager->active == nullptr)
        return 0;
    return BlHash(manager->active->code);
}

// 0011d4e4
const blLocale* BlLocalizationManager_GetActiveLocale(void* handle)
{
    return static_cast<SLocalizationManager*>(handle)->active;
}

// 0011d4f8
const char* BlLocalizationManager_GetString(void* handle, u32 hash)
{
    SLocalizationManager* manager = static_cast<SLocalizationManager*>(handle);
    if (manager->active == nullptr)
        return nullptr;
    if (manager->strings == nullptr)
        return nullptr;
    if (!manager->strings->ItemExists(hash))
        return nullptr;
    return *manager->strings->GetItem(hash);
}
