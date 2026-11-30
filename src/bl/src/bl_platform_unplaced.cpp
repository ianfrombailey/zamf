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

// 0011fc14: nothing on android.
void BlNanigans_TrackTutorial(const char* user)
{
}

// 0011fc0c: nothing on android.
void BlNanigans_TrackInstall(const char* user)
{
}

// 0011fc1c: nothing on android.
void BlNanigans_TrackAppOpen(const char* user)
{
}
