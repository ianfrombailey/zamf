// facebook session from bl_facebook.cpp.
#pragma once

#include "bl.h"

void* BlFacebook_Create(const char* appId);
blErrorCode BlFacebook_Destroy(void* facebook);
