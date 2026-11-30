// the android OpenSL ES extensions the game uses.
#pragma once

#include "SLES/OpenSLES.h"

typedef int64_t SLAint64;

#define SL_DATALOCATOR_ANDROIDFD ((SLuint32)0x800007BC)

struct SLDataLocator_AndroidFD {
    SLuint32 locatorType;
    SLint32 fd;
    SLAint64 offset;
    SLAint64 length;
};
