// the ndk asset manager calls the game makes (android/asset_manager.h and asset_manager_jni.h names). the host port
// implements these.
#pragma once

#include "jni.h"

#include <sys/types.h>

struct AAssetManager;
struct AAsset;

enum {
    AASSET_MODE_UNKNOWN = 0,
    AASSET_MODE_RANDOM = 1,
    AASSET_MODE_STREAMING = 2,
    AASSET_MODE_BUFFER = 3,
};

AAssetManager* AAssetManager_fromJava(JNIEnv* env, jobject assetManager);
AAsset* AAssetManager_open(AAssetManager* mgr, const char* filename, int mode);
int AAsset_read(AAsset* asset, void* buf, size_t count);
off_t AAsset_seek(AAsset* asset, off_t offset, int whence);
void AAsset_close(AAsset* asset);
off_t AAsset_getLength(AAsset* asset);
int AAsset_openFileDescriptor(AAsset* asset, off_t* outStart, off_t* outLength);
