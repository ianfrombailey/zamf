// the ndk asset manager over the port's assets folder (the apk's assets/ extracted).
#include "android/asset_manager.h"
#include "PortApp.h"
#include "PortSound.h"

#include <cstdio>
#include <fcntl.h>
#include <map>
#include <mutex>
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
    off_t position;
};

// bigger reads than the c library's own, which matter on a memory card
const size_t kReadBuffer = 64 * 1024;

static AAssetManager s_manager;
static std::mutex s_descriptorMutex;
static std::map<int, std::string> s_descriptors; // the last asset each descriptor was opened for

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
    asset->position = 0;
    std::setvbuf(file, nullptr, _IOFBF, kReadBuffer);
    return asset;
}

// opens the file again at its position: open files do not outlive the vita's sleep.
static bool L_Reopen(AAsset* asset)
{
    FILE* file = std::fopen(asset->path.c_str(), "rb");
    std::fprintf(stderr, "asset: %s %s\n", asset->path.c_str(), file != nullptr ? "opened again" : "could not be opened again");
    if (file == nullptr)
        return false;
    std::setvbuf(file, nullptr, _IOFBF, kReadBuffer);
    std::fclose(asset->file);
    asset->file = file;
    return fseeko(file, asset->position, SEEK_SET) == 0;
}

int AAsset_read(AAsset* asset, void* buf, size_t count)
{
    size_t read = std::fread(buf, 1, count, asset->file);
    if (read < count && std::ferror(asset->file)) {
        if (!L_Reopen(asset))
            return -1;
        read = std::fread(buf, 1, count, asset->file);
        if (read == 0 && std::ferror(asset->file))
            return -1;
    }
    asset->position += static_cast<off_t>(read);
    return static_cast<int>(read);
}

off_t AAsset_seek(AAsset* asset, off_t offset, int whence)
{
    off_t target = whence == SEEK_SET ? offset : whence == SEEK_CUR ? asset->position + offset : asset->length + offset;
    if (fseeko(asset->file, target, SEEK_SET) != 0) {
        off_t old = asset->position;
        asset->position = target;
        if (!L_Reopen(asset)) {
            asset->position = old;
            return -1;
        }
    }
    asset->position = target;
    return target;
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
    {
        std::lock_guard<std::mutex> lock(s_descriptorMutex);
        s_descriptors[fd] = asset->path;
    }
    *outStart = 0;
    *outLength = asset->length;
    return fd;
}

std::string port::sound::DescriptorAsset(int fd)
{
    std::lock_guard<std::mutex> lock(s_descriptorMutex);
    auto it = s_descriptors.find(fd);
    return it != s_descriptors.end() ? it->second : std::string();
}
