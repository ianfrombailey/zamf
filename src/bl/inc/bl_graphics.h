// graphics setup. no assert in this object names its file; it sits between bl_gamecenter.cpp and bl_http.cpp.
#pragma once

#include "bl.h"

blErrorCode BlApp_CreateGraphics(u32 width, u32 height, f32 scale);
