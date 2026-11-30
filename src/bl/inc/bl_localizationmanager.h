// string tables per language: localizations.bllm lists the locales, <code>.bllp holds one language. from
// bl_localizationmanager.cpp.
#pragma once

#include "bl_staticbuffer.h"

struct blLocale {
    u32 unknown0; // 0x0
    char code[8]; // 0x4: "en", also the pack name
    char name[0x20]; // 0xc
};
CHECK_SIZE(blLocale, 0x2c);

void* BlLocalizationManager_Init(blStaticBuffer* staticBuffer);
void BlLocalizationManager_Free(void* manager);
bool BlLocalizationManager_SupportsLocale(void* manager, u32 codeHash);
void BlLocalizationManager_SerializeInMetadata(void* manager, void* buffer);
blErrorCode BlLocalizationManager_SerializeInSingleLanguagePack(void* manager, const char* code, void* buffer);
blErrorCode BlLocalizationManager_SetLocale(void* manager, u32 codeHash, u32 unused);
u32 BlLocalizationManager_NumLocales(void* manager);
const char* BlLocalizationManager_GetActiveLocaleName(void* manager);
const char* BlLocalizationManager_GetActiveLocaleCodeString(void* manager);
u32 BlLocalizationManager_GetActiveLocaleCodeHash(void* manager);
const blLocale* BlLocalizationManager_GetActiveLocale(void* manager);
const char* BlLocalizationManager_GetString(void* manager, u32 hash);
