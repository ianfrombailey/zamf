// asset updater: downloads changed assets after launch, from bl_updater.cpp.
#pragma once

#include "bl.h"

// (ok, pending downloads, context, update title, update message, app data json node)
typedef void (*BlUpdaterCheckFunc)(int ok, u32 pending, void* context, const char* title, const char* message,
                                   void* appData);
// (done, unused, context)
typedef void (*BlUpdaterGetFilesFunc)(int done, u32 value, void* context);
// asks whether a delayed pack is needed at a point: (context, needed at)
typedef int (*BlUpdaterNeededFunc)(void* context, u32 at);

void* BlUpdater_Create(void* web, void* downloader, u32 maxAssets, u32 maxDelayed, const char* directory);
void BlUpdater_RaiseError(void* updater, u32 status);
int BlUpdater_GetFiles(void* updater, BlUpdaterGetFilesFunc callback, void* context);
int BlUpdater_DownloadDelayedPacksIfNecessary(void* updater, BlUpdaterNeededFunc callback, void* context);
int BlUpdater_Check(void* updater, const char* url, BlUpdaterCheckFunc callback, void* context, void* mutex);
bool BlUpdater_DownloadsPending(void* updater);
blErrorCode BlUpdater_Destroy(void* updater);
int BlUpdater_ProcessError(void* updater);
f32 BlUpdater_GetProgress(void* updater);
void BlUpdater_ClearAssetsDirty(void* updater);
int BlUpdater_AssetsAreDirty(void* updater);
u32 BlUpdater_NumPendingAssets(void* updater);
int BlUpdater_DelayedAssetIsNeededImmediately(void* updater, BlUpdaterNeededFunc callback, void* context);
