// file access from bl_file.cpp. a handle is a FILE*, or an AAsset* with the low bit set for files in the apk.
#pragma once

#include "bl.h"

enum blFileOpenMode {
    kBlFileOpenWrite = 0,
    kBlFileOpenRead = 1,
    kBlFileOpenAppend = 2,
};

int BlFile_Android_OpenFD(const char* path, int* start, int* length);
void* BlFile_Android_Open(const char* path);
void BlFile_Android_Close(void* asset);
bool BlFile_Android_Exist(const char* path);
u32 BlFile_Android_GetSize(void* asset);
blErrorCode BlFile_Android_Read(void* asset, u8* data, u32 size);
void BlFile_Android_Seek(void* asset, u32 offset);
void* BlFile_Open(const char* path, blFileOpenMode mode);
void BlFile_Close(void* file);
u32 BlFile_GetSize(const char* path);
u32 BlFile_GetSize(void* file);
u32 BlFile_CurrLoc(void* file);
void BlFile_Seek(void* file, u32 offset);
blErrorCode BlFile_Write(void* file, const u8* data, u32 size);
blErrorCode BlFile_Read(void* file, u8* data, u32 size);
blErrorCode BlFile_ReadLine(void* file, char* text, u32 size);
blErrorCode BlFile_Flush(void* file);
