// string manager: localized strings. 0x24 bytes on arm; layout not decompiled yet.
#pragma once

#include "bl_hashtable.h"
#include "bl_singleton.h"
#include "bl_stringtable.h"

class blStringManager : public blSingleton<blStringManager> {
public:
    blStringManager();
    ~blStringManager();
    void RemoveAllStrings();
    void SetLocalizationLocale(u32 language);
    const char* GetLocalizedString(const char* key, u32 size);
    const char* GetString(u32 hash);
    void Init(u32 count, u32 bufferSize, u32 bufferId, u32 language);
    void AddString(u32 hash, const char* text, int fillInVars);
    void RemoveString(u32 hash);

    blHashTable<const char*, 4>* m_pStrings; // +00: hash to an offset in the string table
    blStringTable m_table;    // +04, arm size 0x14
    void* m_pLocalization;    // +18: a bl_localizationmanager table
    u32 m_bufferSize;         // +1c
    u32 m_bufferId;           // +20: the persistent buffer holding the localization data
};
