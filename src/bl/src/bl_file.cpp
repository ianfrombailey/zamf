#include "bl_file.h"

#include "android/asset_manager.h"
#include "bl_debug.h"
#include "jni.h"

#include <cstdio>

extern JavaVM* s_pBlJNI_Vm;
extern jobject s_BlJNI_jobj;

// 003ffa28
static AAssetManager* s_pAssetManager;

// 003fe73c
static const char* s_openModes[] = {"wb", "rb", "ab"};

static bool L_IsAsset(void* file)
{
    return (reinterpret_cast<uintptr_t>(file) & 1) != 0;
}

static AAsset* L_GetAsset(void* file)
{
    return reinterpret_cast<AAsset*>(reinterpret_cast<uintptr_t>(file) & ~static_cast<uintptr_t>(1));
}

// 00109a40: asked from java once.
static AAssetManager* L_Android_GetAssetManager()
{
    if (s_pAssetManager == nullptr) {
        JNIEnv* env;
        s_pBlJNI_Vm->GetEnv(reinterpret_cast<void**>(&env), 0x10004);
        bool attached = env == nullptr;
        if (attached)
            s_pBlJNI_Vm->AttachCurrentThread(&env, nullptr);
        jclass rendererClass = env->GetObjectClass(s_BlJNI_jobj);
        jmethodID method =
            env->GetMethodID(rendererClass, "OS_GetAssetManager", "()Landroid/content/res/AssetManager;");
        jobject manager = env->CallObjectMethod(s_BlJNI_jobj, method);
        if (manager != nullptr)
            s_pAssetManager = AAssetManager_fromJava(env, manager);
        if (attached)
            s_pBlJNI_Vm->DetachCurrentThread();
    }
    return s_pAssetManager;
}

// 00109b34: a file descriptor for an uncompressed asset, -1 if it is not in the apk.
int BlFile_Android_OpenFD(const char* path, int* start, int* length)
{
    AAsset* asset = AAssetManager_open(L_Android_GetAssetManager(), path, AASSET_MODE_UNKNOWN);
    if (asset == nullptr)
        return -1;
    off_t assetStart = 0;
    off_t assetLength = 0;
    int fd = AAsset_openFileDescriptor(asset, &assetStart, &assetLength);
    *start = static_cast<int>(assetStart);
    *length = static_cast<int>(assetLength);
    AAsset_close(asset);
    return fd;
}

// 00109b88
void* BlFile_Android_Open(const char* path)
{
    return AAssetManager_open(L_Android_GetAssetManager(), path, AASSET_MODE_UNKNOWN);
}

// 00109bac
void BlFile_Android_Close(void* asset)
{
    AAsset_close(static_cast<AAsset*>(asset));
}

// 00109bc4
bool BlFile_Android_Exist(const char* path)
{
    void* asset = BlFile_Android_Open(path);
    if (asset != nullptr)
        BlFile_Android_Close(asset);
    return asset != nullptr;
}

// 00109bf0
u32 BlFile_Android_GetSize(void* asset)
{
    return static_cast<u32>(AAsset_getLength(static_cast<AAsset*>(asset)));
}

// 00109c0c
blErrorCode BlFile_Android_Read(void* asset, u8* data, u32 size)
{
    if (asset == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (AAsset_read(static_cast<AAsset*>(asset), data, size) < 1)
        return BlDebug_PushError(kBlErrorEndOfFile, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 00109c74
void BlFile_Android_Seek(void* asset, u32 offset)
{
    AAsset_seek(static_cast<AAsset*>(asset), offset, SEEK_SET);
}

// 00109c94: the apk first, whatever the mode, then the file system.
void* BlFile_Open(const char* path, blFileOpenMode mode)
{
    void* asset = BlFile_Android_Open(path);
    if (asset == nullptr)
        return fopen(path, s_openModes[mode]);
    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(asset) | 1);
}

// 00109cdc
void BlFile_Close(void* file)
{
    if (!L_IsAsset(file))
        fclose(static_cast<FILE*>(file));
    else
        BlFile_Android_Close(L_GetAsset(file));
}

// 00109d0c
u32 BlFile_GetSize(const char* path)
{
    void* file = BlFile_Open(path, kBlFileOpenRead);
    u32 size = 0;
    if (file == nullptr) {
        BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    } else {
        size = BlFile_GetSize(file);
        BlFile_Close(file);
    }
    return size;
}

// 00109d5c
u32 BlFile_GetSize(void* file)
{
    if (L_IsAsset(file))
        return BlFile_Android_GetSize(L_GetAsset(file));
    FILE* f = static_cast<FILE*>(file);
    long at = ftell(f);
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, at, SEEK_SET);
    return static_cast<u32>(size);
}

// 00109dbc: file system files only.
u32 BlFile_CurrLoc(void* file)
{
    return static_cast<u32>(ftell(static_cast<FILE*>(file)));
}

// 00109dd8
void BlFile_Seek(void* file, u32 offset)
{
    if (!L_IsAsset(file))
        fseek(static_cast<FILE*>(file), offset, SEEK_SET);
    else
        BlFile_Android_Seek(L_GetAsset(file), offset);
}

// 00109e18
blErrorCode BlFile_Write(void* file, const u8* data, u32 size)
{
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (fwrite(data, size, 1, static_cast<FILE*>(file)) != 1)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 00109e84
blErrorCode BlFile_Read(void* file, u8* data, u32 size)
{
    if (L_IsAsset(file))
        return BlFile_Android_Read(L_GetAsset(file), data, size);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (fread(data, size, 1, static_cast<FILE*>(file)) != 1)
        return BlDebug_PushError(kBlErrorEndOfFile, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 00109f10
blErrorCode BlFile_ReadLine(void* file, char* text, u32 size)
{
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (fgets(text, size, static_cast<FILE*>(file)) == nullptr)
        return kBlErrorEndOfFile;
    return kBlErrorSuccess;
}

// 00109f6c
blErrorCode BlFile_Flush(void* file)
{
    fflush(static_cast<FILE*>(file));
    return kBlErrorSuccess;
}
