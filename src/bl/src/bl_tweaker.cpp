// debug tweakables: the release build keeps only empty functions.
#include "bl_tweaker.h"

// 001e6a3c
int BlTweaker_RegisterTweakable(void* value, blTweakableDataType type, const char* name)
{
    return 0;
}

// 001e6a4c
int BlTweaker_PushCategory(const char* name, int unknown)
{
    return 0;
}

// 001e6a5c
int BlTweaker_PopCategory()
{
    return 0;
}
