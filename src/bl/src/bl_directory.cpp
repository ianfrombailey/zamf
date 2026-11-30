#include "bl_directory.h"

#include <dirent.h>
#include <cstdlib>
#include <unistd.h>
#include "bl_func.h"
#include "bl_filemgr.h"
#include "bl_mutablearray.h"

#include <sys/stat.h>

// 0010809c: true on failure, as in the original (callers treat it as an error code).
bool BlDirectory_MakeDirectory(const char* path)
{
    return mkdir(path, 0755) != 0;
}

// a directory entry's name.
struct SDirEntry {
    char name[0x204];
};

// ARM size 0x208.
struct SDirectory {
    char path[0x204];                       // 0x000
    blMutableArray<SDirEntry>* pEntries;    // 0x204
};

// 00107d68: deletes the contents (recursively) and, unless keepRoot, the directory. the rmdir result is mapped
// as if it were an errno (so only 0 succeeds), as in the original.
blErrorCode BlDirectory_Delete(const char* path, int keepRoot)
{
    char child[516];
    void* directory = BlDirectory_Create(path);
    if (directory == nullptr)
        return kBlErrorFileNotFound;
    u32 count = BlDirectory_GetNumEntries(directory);
    for (u32 i = 0; i < count; i++) {
        if (BlStrCmp(BlDirectory_GetEntryPath(directory, i), ".") == 0)
            continue;
        if (BlStrCmp(BlDirectory_GetEntryPath(directory, i), "..") == 0)
            continue;
        BlStrPrintf(__FILE__, __LINE__, child, sizeof(child), "%s/%s", path, BlDirectory_GetEntryPath(directory, i));
        if (!BlFileMgr_DirectoryExists(child))
            BlFileMgr_DeleteFile(child);
        else
            BlDirectory_Delete(child, 0);
    }
    BlDirectory_Destroy(directory);
    if (keepRoot != 0)
        return kBlErrorSuccess;
    int result = rmdir(path);
    switch (result) {
    case 0:
        return kBlErrorSuccess;
    case 2:
    case 20:
        return kBlErrorFileNotFound;
    case 5:
        return static_cast<blErrorCode>(1);
    default:
        return kBlErrorBadOperation;
    }
}

// 00107f94: the entry names, read once.
void* BlDirectory_Create(const char* path)
{
    SDirEntry entry;
    SDirectory* directory = static_cast<SDirectory*>(malloc(sizeof(SDirectory)));
    if (directory == nullptr)
        return nullptr;
    BlStrCpy(directory->path, path, sizeof(directory->path));
    directory->pEntries = new blMutableArray<SDirEntry>();
    DIR* dir = opendir(path);
    if (dir == nullptr) {
        free(directory);
        return nullptr;
    }
    for (dirent* item = readdir(dir); item != nullptr; item = readdir(dir)) {
        BlStrCpy(entry.name, item->d_name, sizeof(entry.name));
        directory->pEntries->PushBack(entry);
    }
    closedir(dir);
    return directory;
}

// 001080c8
void BlDirectory_Destroy(void* directoryIn)
{
    SDirectory* directory = static_cast<SDirectory*>(directoryIn);
    if (directory->pEntries != nullptr)
        delete directory->pEntries;
    if (directory != nullptr)
        free(directory);
}

// 001080fc
u32 BlDirectory_GetNumEntries(void* directory)
{
    return static_cast<SDirectory*>(directory)->pEntries->GetNumItems();
}

// 0010811c
const char* BlDirectory_GetEntryPath(void* directory, u32 index)
{
    return (*static_cast<SDirectory*>(directory)->pEntries)[index].name;
}
