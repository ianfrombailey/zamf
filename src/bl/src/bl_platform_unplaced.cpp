// platform stubs whose source file is not known yet (they sit after bl_directory.cpp).
#include "bl.h"

// 001082e4: ios only; nothing on android.
void* BlPlatform_CreateAutoReleasePool()
{
    return nullptr;
}

// 001082ec
void BlPlatform_DeleteAutoReleasePool(void* pool)
{
}
