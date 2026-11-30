// asset updater: downloads changed assets after launch.
#pragma once

#include "bl.h"

void BlUpdater_ClearAssetsDirty(void* updater);
f32 BlUpdater_GetProgress(void* updater);
int BlUpdater_DelayedAssetIsNeededImmediately(void* updater, int (*callback)(void*, u32), void* context);
