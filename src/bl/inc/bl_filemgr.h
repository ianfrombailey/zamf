// file manager: paths and file queries. the path functions themselves are in the app layer (bl_app.cpp).
#pragma once

#include "bl.h"

struct blStaticBuffer;

// the 0x28 bytes after "BLFF" at the start of every bl file and pack entry.
struct blBlFileHeader {
    u32 magic;      // 0x00: what the file holds, e.g. 'BLPK'
    u32 version;    // 0x04
    u32 hash;       // 0x08: djb2 of the uncompressed data
    u32 dataSize;   // 0x0c: bytes stored after the header
    u32 flags;      // 0x10: bit 0 compressed
    u8 md5[16];     // 0x14: zero unless asked for
    u32 timestamp;  // 0x24
};
CHECK_SIZE(blBlFileHeader, 0x28);

// one file inside a pack.
struct blPackFileEntry {
    u32 nameHash; // 0x00
    u32 offset;   // 0x04: of the entry's "BLFF"
    u32 size;     // 0x08
};
CHECK_SIZE(blPackFileEntry, 0xc);

// an open .blpk.
struct blPackFile {
    void* pFile;                // 0x00
    u32 entryCount;             // 0x04
    blPackFileEntry* pEntries;  // 0x08
    char md5[0x21];             // 0x0c
    u32 nameHash;               // 0x30
    u32 unknown34;              // 0x34
    u32 fileHash;               // 0x38
};
CHECK_SIZE(blPackFile, 0x3c);

// what BlFileMgr_GetFileType finds.
enum blFileType {
    kBlFileTypeNone = 0,
    kBlFileTypeFile = 1,
    kBlFileTypeDirectory = 2,
};

bool BlFileMgr_FileExists(const char* path, int fileSystemOnly);
bool BlFileMgr_DirectoryExists(const char* path);
blFileType BlFileMgr_GetFileType(const char* path);
blErrorCode BlFileMgr_CopyFile(const char* from, const char* to);
blErrorCode BlFileMgr_MoveFile(const char* from, const char* to);
blErrorCode BlFileMgr_TestCorruptFile(const char* path);

blErrorCode BlFileMgr_FindFilePathFromResource(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromDocuments(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromCache(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromTemp(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_GetDocumentsPath(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_GetDownloadCachePath(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_GetTempPath(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_SaveBlFile(const char* path, u32 magic, u32 version, const u8* data, u32 size, int compress,
    int withMd5, blStaticBuffer* staticBuffer);
blErrorCode BlFileMgr_SaveBlFile(const char* path, u32 magic, u32 version, u32 timestamp, const u8* data, u32 size,
    int compress, int withMd5, blStaticBuffer* staticBuffer);
blErrorCode BlFileMgr_GetBlFileHeader(const char* path, blBlFileHeader* header);
blErrorCode BlFileMgr_LoadBlFile(const char* path, u32 magic, u32 version, void* buffer, blBlFileHeader* header);
blErrorCode BlFileMgr_LoadBlFile(const char* path, u32 magic, u32 version, u32 timestamp, void* buffer,
    blBlFileHeader* header);
blErrorCode BlFileMgr_GetFileDataSz(const char* path, u32* size);
blErrorCode BlFileMgr_GetFileMd5(const char* path, char* md5);
blErrorCode BlFileMgr_GetFileHashIncludingHeader(const char* path, u32* hash);
blErrorCode BlFileMgr_GetFileMd5IncludingHeader(const char* path, char* md5);
blErrorCode BlFileMgr_GetFileMd5(blPackFile* pack, const char* name, char* md5);
bool BlFileMgr_DebugBlFileExists(const char* path);
blErrorCode BlFileMgr_LoadBlFileFromOpenedFile(void* file, u32 magic, u32 version, u32 minTimestamp,
    blBlFileHeader* header, void* buffer, int headerOnly);
blErrorCode BlFileMgr_LoadBlFile(blPackFile* pack, u32 nameHash, u32 magic, u32 version, u32 minTimestamp,
    blBlFileHeader* header, void* buffer, u32* offset, int headerOnly);
blErrorCode BlFileMgr_LoadBlFile(blPackFile* pack, const char* name, u32 magic, u32 version, u32 minTimestamp,
    blBlFileHeader* header, void* buffer, u32* offset, int headerOnly);
blErrorCode BlFileMgr_DeleteFile(const char* path);
void BlFileMgr_StripDirectory(const char* path, char* name, u32 size);
blErrorCode BlFileMgr_FindFilePath(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_FindFilePathFromAssets(char* path, u32 size, const char* name);
blErrorCode BlFileMgr_ClearCache();
blErrorCode BlFileMgr_ClearTmp();
blErrorCode BlFileMgr_GetHomePath(char* path, u32 size);
void BlFileMgr_CleanAllocations();
