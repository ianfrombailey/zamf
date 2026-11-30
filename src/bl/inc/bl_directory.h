// directories from bl_directory.cpp.
#pragma once

#include "bl.h"

bool BlDirectory_MakeDirectory(const char* path);
blErrorCode BlDirectory_Delete(const char* path, int keepRoot);
void* BlDirectory_Create(const char* path);
void BlDirectory_Destroy(void* directory);
u32 BlDirectory_GetNumEntries(void* directory);
const char* BlDirectory_GetEntryPath(void* directory, u32 index);
