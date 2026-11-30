// downloads single files through the web interface and verifies their md5, from bl_file_dl.cpp.
#pragma once

#include "bl.h"

// (ok, context, local path)
typedef void (*BlFileDownloaderFunc)(int ok, void* context, const char* path);
// a downloaded pack was loaded: (pack name, context)
typedef void (*BlFileDownloaderPackFunc)(const char* name, void* context);

blErrorCode ExtraFile_CheckStatus(void* downloader, const char* path, const char* md5);
void* BlFileDownloader_Create(void* web, BlFileDownloaderPackFunc packCallback, void* packContext,
                              const char* packDirectory);
blErrorCode BlFileDownloader_Destroy(void* downloader);
int BlFileDownloader_DownloadFile(void* downloader, const char* url, const char* md5, const char* path, u32 size,
                                  BlFileDownloaderFunc callback, void* context, int isPack);
f32 BlFileDownloader_GetProgress(void* downloader);
int BlFileDownloader_IsDownloadingOrVerifying(void* downloader);
