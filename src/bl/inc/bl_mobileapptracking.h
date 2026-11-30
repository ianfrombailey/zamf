// mobile app tracking events through java, from bl_mobileapptracking.cpp.
#pragma once

#include "bl.h"

void BlMobileAppTracking_LogCustomEvent(const char* name);

// 0030bc2c: nothing on android.
inline void BlMobileAppTracking_EnterForeground() {}
// 0030bc30: nothing on android.
inline void BlMobileAppTracking_EnterBackground() {}
