#include "bl_stringmanager.h"

#include "bl_localizationmanager.h"
#include "bl_buffermanager.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_permdata.h"
#include "bl_popup.h"

const char* BLOOReplacementStringLookupFunc(void* context, const char* name);

// 000f54c0
blStringManager::blStringManager()
{
    m_pStrings = nullptr;
    m_pLocalization = nullptr;
    BlMemZero(&m_table, sizeof(m_table));
}

// 000f5748
blStringManager::~blStringManager()
{
    BlStringTable_Free(&m_table);
    if (m_pStrings != nullptr) {
        delete m_pStrings;
        m_pStrings = nullptr;
    }
    if (m_pLocalization != nullptr)
        BlLocalizationManager_Free(m_pLocalization);
    blSingleton<blBufferManager>::Instance()->ReleaseData(m_bufferId);
    blSingleton<blBufferManager>::Instance()->ReleaseBuffer(m_bufferId);
}

// 000f5948
void blStringManager::RemoveAllStrings()
{
    m_pStrings->RemoveAll();
}

// 000f595c: the same locale choice as Init.
void blStringManager::SetLocalizationLocale(u32 language)
{
    if (BlPermData_GetUInt(BlHash("stringDebug")) == 0 || BlHash("en") == language) {
        BlLocalizationManager_SetLocale(m_pLocalization, language, 0);
        return;
    }
    const char* device = BlGetDeviceLanguage();
    if (BlHash(device) == BlHash("zh-Hans")) {
        BlLocalizationManager_SetLocale(m_pLocalization, BlHash("zhs_deb"), 0);
    } else if (BlHash(device) == BlHash("zh-Hant")) {
        BlLocalizationManager_SetLocale(m_pLocalization, BlHash("zht_deb"), 0);
    } else {
        char locale[8];
        BlStrPrintf(__FILE__, __LINE__, locale, sizeof(locale), "%s_deb", device);
        BlLocalizationManager_SetLocale(m_pLocalization, BlHash(locale), 0);
    }
}

// 000f5b00: the key itself when it has no translation; size is not used.
const char* blStringManager::GetLocalizedString(const char* key, u32 size)
{
    if (key == nullptr)
        return "";
    if (BlHash(key) == BlHash(""))
        return key;
    const char* text = BlLocalizationManager_GetString(m_pLocalization, BlHash(key));
    if (text == nullptr)
        return key;
    return text;
}

// 000f5ab0
const char* blStringManager::GetString(u32 hash)
{
    const char** item = m_pStrings->GetItem(hash);
    if (item == nullptr)
        return nullptr;
    return GetLocalizedString(BlStringTable_RemapString(&m_table, *item), 0x81);
}

// 000f54f0: with the stringDebug perm flag on a non english device, the "<language>_deb" locale is used.
void blStringManager::Init(u32 count, u32 bufferSize, u32 bufferId, u32 language)
{
    m_pStrings = new blHashTable<const char*, 4>(count);
    if (m_pStrings == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    blErrorCode error = BlStringTable_Init(&m_table, 0, nullptr);
    if (error != 0)
        BlDebug_PushError(error, __FILE__, __LINE__, false);
    m_bufferSize = bufferSize;
    m_bufferId = bufferId;
    blBufferManager::SPersistentBuffer* buffer;
    if (!blSingleton<blBufferManager>::Instance()->DoesPersistentBufferExist(m_bufferId))
        buffer = blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(m_bufferId, m_bufferSize);
    else
        buffer = blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(m_bufferId);
    if (buffer == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    m_pLocalization = BlLocalizationManager_Init(&buffer->buffer);
    if (BlPermData_GetUInt(BlHash("stringDebug")) == 0 || BlHash("en") == language) {
        BlLocalizationManager_SetLocale(m_pLocalization, language, 0);
        return;
    }
    const char* device = BlGetDeviceLanguage();
    if (BlHash(device) == BlHash("zh-Hans")) {
        BlLocalizationManager_SetLocale(m_pLocalization, BlHash("zhs_deb"), 0);
    } else if (BlHash(device) == BlHash("zh-Hant")) {
        BlLocalizationManager_SetLocale(m_pLocalization, BlHash("zht_deb"), 0);
    } else {
        char locale[8];
        BlStrPrintf(__FILE__, __LINE__, locale, sizeof(locale), "%s_deb", device);
        BlLocalizationManager_SetLocale(m_pLocalization, BlHash(locale), 0);
    }
}

// 000f57d8: a duplicate replaces the old string (after a debug popup).
void blStringManager::AddString(u32 hash, const char* text, int fillInVars)
{
    if (m_pStrings->ItemExists(hash)) {
        BlDebug_PushError(kBlErrorDuplicate, __FILE__, __LINE__, false);
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Duplicate String Added",
            "D_ Duplicate string, old string replaced. WARNING");
        RemoveString(hash);
        AddString(hash, text, fillInVars);
        return;
    }
    char buffer[0x800];
    BlMemZero(buffer, sizeof(buffer));
    if (fillInVars == 0)
        BlStrCpy(buffer, text, sizeof(buffer));
    else
        BlStrFillInVars_s(buffer, sizeof(buffer), text, BLOOReplacementStringLookupFunc, nullptr);
    const char* offset = BlStringTable_AddString(&m_table, buffer, 0);
    m_pStrings->SetItem(hash, offset);
}

// 000f58fc
void blStringManager::RemoveString(u32 hash)
{
    if (!m_pStrings->ItemExists(hash))
        BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    else
        m_pStrings->RemoveItem(hash);
}
