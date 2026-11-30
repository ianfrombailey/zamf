// nanigans install tracking (nothing on android; the object is not known).
#pragma once

#include "bl.h"

void BlNanigans_TrackTutorial(const char* user);
void BlNanigans_TrackInstall(const char* user);
void BlNanigans_TrackAppOpen(const char* user);
