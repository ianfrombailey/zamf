// playhaven content requests through java, from bl_playhaven.cpp.
#pragma once

#include "bl.h"

void BlPlayHaven_RecordGameOpen(void* playhaven);
void BlPlayHaven_RequestContentForPlacement(void* playhaven, const char* placement);

// 0030bc20: nothing on android.
inline void BlPlayHaven_RemoveNotificationView(void* playhaven, const char* placement) {}
