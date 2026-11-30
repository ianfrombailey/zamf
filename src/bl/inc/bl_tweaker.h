// debug tweakables: empty in the release build.
#pragma once

#include "bl.h"

enum blTweakableDataType {
    kBlTweakableInt = 1,
    kBlTweakableUInt = 4,
    kBlTweakableBool = 6,
    kBlTweakableString = 0x13,
};

int BlTweaker_RegisterTweakable(void* value, blTweakableDataType type, const char* name);
int BlTweaker_PushCategory(const char* name, int unknown);
int BlTweaker_PopCategory();
