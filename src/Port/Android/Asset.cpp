// the ndk asset manager over the port's assets folder (the apk's assets/ extracted).
#include "android/asset_manager.h"
#include "PortApp.h"

#include <cstdio>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

struct AAssetManager {
    int unused;
};

struct AAsset {
    FILE* file;
    std::string path;
    off_t length;
};

static AAssetManager s_manager;

AAssetManager* AAssetManager_fromJava(JNIEnv* env, jobject assetManager)
{
    return &s_manager;
}

AAsset* AAssetManager_open(AAssetManager* mgr, const char* filename, int mode)
{
    if (mgr == nullptr || filename == nullptr)
        return nullptr;
    std::string path = port::AssetsDir() + "/" + filename;
    FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr)
        return nullptr;
    struct stat info;
    if (fstat(fileno(file), &info) != 0) {
        std::fclose(file);
        return nullptr;
    }
    // AAsset pointers carry a tag in bit 0 in bl_file, so they must be at least 2 aligned; new gives that.
    AAsset* asset = new AAsset;
    asset->file = file;
    asset->path = path;
    asset->length = info.st_size;
    return asset;
}

int AAsset_read(AAsset* asset, void* buf, size_t count)
{
    size_t read = std::fread(buf, 1, count, asset->file);
    if (read == 0 && std::ferror(asset->file))
        return -1;
    return static_cast<int>(read);
}

off_t AAsset_seek(AAsset* asset, off_t offset, int whence)
{
    if (fseeko(asset->file, offset, whence) != 0)
        return -1;
    return ftello(asset->file);
}

void AAsset_close(AAsset* asset)
{
    std::fclose(asset->file);
    delete asset;
}

off_t AAsset_getLength(AAsset* asset)
{
    return asset->length;
}

// the whole file; the sound player that takes the descriptor closes it.
int AAsset_openFileDescriptor(AAsset* asset, off_t* outStart, off_t* outLength)
{
    int fd = open(asset->path.c_str(), O_RDONLY);
    if (fd < 0)
        return -1;
    *outStart = 0;
    *outLength = asset->length;
    return fd;
}
