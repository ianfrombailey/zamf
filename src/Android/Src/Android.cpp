// host side of the android platform layer. empty until the port fills the jni function table.
#include "jni.h"

#include "android/asset_manager.h"

#include "Decomp.h"

AAssetManager* AAssetManager_fromJava(JNIEnv* env, jobject assetManager)
{
    NotPorted(0, "AAssetManager_fromJava");
}

AAsset* AAssetManager_open(AAssetManager* mgr, const char* filename, int mode)
{
    NotPorted(0, "AAssetManager_open");
}

int AAsset_read(AAsset* asset, void* buf, size_t count)
{
    NotPorted(0, "AAsset_read");
}

off_t AAsset_seek(AAsset* asset, off_t offset, int whence)
{
    NotPorted(0, "AAsset_seek");
}

void AAsset_close(AAsset* asset)
{
    NotPorted(0, "AAsset_close");
}

off_t AAsset_getLength(AAsset* asset)
{
    NotPorted(0, "AAsset_getLength");
}

int AAsset_openFileDescriptor(AAsset* asset, off_t* outStart, off_t* outLength)
{
    NotPorted(0, "AAsset_openFileDescriptor");
}
