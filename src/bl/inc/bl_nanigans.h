// nanigans install tracking (nothing on android; the object is not known).
#pragma once

#include "bl.h"

void BlNanigans_TrackTutorial(const char* user);
void BlNanigans_TrackInstall(const char* user);
void BlNanigans_TrackAppOpen(const char* user);

// 0011fc24: nothing on android.
inline void BlNanigans_TrackPurchase(const char* product, const char* price) {}
