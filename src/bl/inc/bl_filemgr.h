// file manager: paths and file queries. the path functions themselves are in the app layer (bl_app.cpp).
#pragma once

#include "bl.h"

int BlFileMgr_FileExists(const char* path, int a);
int BlFileMgr_DirectoryExists(const char* path);

blErrorCode BlFileMgr_FindFilePathFromResource(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromDocuments(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromCache(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromTemp(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_GetDocumentsPath(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_GetDownloadCachePath(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_GetTempPath(char* path, u32 size, const char* name);
