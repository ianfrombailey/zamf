#include "bl_filemgr.h"

#include "bl_debug.h"
#include "bl_file.h"
#include "bl_func.h"
#include "bl_compress.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"

#include <cstdio>
#include <sys/stat.h>

// 0010aa78: fileSystemOnly skips the apk.
bool BlFileMgr_FileExists(const char* path, int fileSystemOnly)
{
    if (fileSystemOnly == 0) {
        void* file = BlFile_Open(path, kBlFileOpenRead);
        if (file == nullptr)
            return false;
        BlFile_Close(file);
        return true;
    }
    struct stat info;
    return stat(path, &info) == 0;
}

// 0010aac4
bool BlFileMgr_DirectoryExists(const char* path)
{
    struct stat info;
    if (stat(path, &info) != 0)
        return false;
    return (info.st_mode & S_IFDIR) != 0;
}

// 0010ab00
blFileType BlFileMgr_GetFileType(const char* path)
{
    struct stat info;
    if (stat(path, &info) != 0)
        return kBlFileTypeNone;
    if ((info.st_mode & S_IFMT) == S_IFREG)
        return kBlFileTypeFile;
    if ((info.st_mode & S_IFMT) == S_IFDIR)
        return kBlFileTypeDirectory;
    return kBlFileTypeNone;
}

// 0010ab54: in 50 KB pieces.
blErrorCode BlFileMgr_CopyFile(const char* from, const char* to)
{
    u8 buffer[51200];
    void* in = BlFile_Open(from, kBlFileOpenRead);
    if (in == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    void* out = BlFile_Open(to, kBlFileOpenWrite);
    if (out == nullptr) {
        BlFile_Close(in);
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    }
    u32 size = BlFile_GetSize(in);
    int offset = 0;
    for (; offset + sizeof(buffer) < size; offset += sizeof(buffer)) {
        blErrorCode error = BlFile_Read(in, buffer, sizeof(buffer));
        if (error != kBlErrorSuccess) {
            BlFile_Close(in);
            BlFile_Close(out);
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        }
        error = BlFile_Write(out, buffer, sizeof(buffer));
        if (error != kBlErrorSuccess) {
            BlFile_Close(in);
            BlFile_Close(out);
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        }
    }
    u32 left = size - offset;
    if (left != 0) {
        blErrorCode error = BlFile_Read(in, buffer, left);
        if (error != kBlErrorSuccess) {
            BlFile_Close(in);
            BlFile_Close(out);
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        }
        error = BlFile_Write(out, buffer, left);
        if (error != kBlErrorSuccess) {
            BlFile_Close(in);
            BlFile_Close(out);
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        }
    }
    BlFile_Close(in);
    BlFile_Close(out);
    return kBlErrorSuccess;
}

// 0010ad64: success, file not found if from is gone, else unknown.
blErrorCode BlFileMgr_MoveFile(const char* from, const char* to)
{
    if (rename(from, to) == 0)
        return kBlErrorSuccess;
    if (!BlFileMgr_FileExists(from, 1))
        return kBlErrorFileNotFound;
    return kBlErrorUnknown;
}

// 0010adac: debug tool. rewrites path from a copy with one random byte changed in every 50 KB. the files stay open
// on errors, as in the original.
blErrorCode BlFileMgr_TestCorruptFile(const char* path)
{
    char documents[516];
    char copy[516];
    u8 buffer[51200];
    BlFileMgr_GetDocumentsPath(documents, sizeof(documents), nullptr);
    BlStrPrintf(__FILE__, __LINE__, copy, sizeof(copy), "%s/corrupt.tmp", documents);
    BlFileMgr_CopyFile(path, copy);
    void* in = BlFile_Open(copy, kBlFileOpenRead);
    void* out = BlFile_Open(path, kBlFileOpenWrite);
    if (in == nullptr || out == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    u32 size = BlFile_GetSize(in);
    int offset = 0;
    for (; offset + sizeof(buffer) < size; offset += sizeof(buffer)) {
        blErrorCode error = BlFile_Read(in, buffer, sizeof(buffer));
        if (error != kBlErrorSuccess)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        int at = BlRandom_NextInt(0, sizeof(buffer) - 1);
        buffer[at] = static_cast<u8>(BlRandom_NextInt(0, 0xff));
        error = BlFile_Write(out, buffer, sizeof(buffer));
        if (error != kBlErrorSuccess)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
    }
    u32 left = size - offset;
    if (left != 0) {
        blErrorCode error = BlFile_Read(in, buffer, left);
        if (error != kBlErrorSuccess)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        int at = BlRandom_NextInt(0, left - 1);
        buffer[at] = static_cast<u8>(BlRandom_NextInt(0, 0xff));
        error = BlFile_Write(out, buffer, left);
        if (error != kBlErrorSuccess)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
    }
    BlFile_Close(in);
    BlFile_Close(out);
    return kBlErrorSuccess;
}

// 0010b000: stamped with the current time.
blErrorCode BlFileMgr_SaveBlFile(const char* path, u32 magic, u32 version, const u8* data, u32 size, int compress,
    int withMd5, blStaticBuffer* staticBuffer)
{
    return BlFileMgr_SaveBlFile(path, magic, version, BlSecondsSince1970(1), data, size, compress, withMd5,
        staticBuffer);
}

// 0010b03c: "BLFF", the header, then the data, deflated when compress is set. a failed compress returns without
// closing the file, as in the original.
blErrorCode BlFileMgr_SaveBlFile(const char* path, u32 magic, u32 version, u32 timestamp, const u8* data, u32 size,
    int compress, int withMd5, blStaticBuffer* staticBuffer)
{
    void* compressed;
    blBlFileHeader header;
    void* file = BlFile_Open(path, kBlFileOpenWrite);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (compress != 0) {
        compressed = BlMutableBuffer_Create(size >> 1, staticBuffer);
        blErrorCode error = BlCompress_CompressData(compressed, data, size);
        if (error != kBlErrorSuccess)
            return error;
    }
    blErrorCode error = BlFile_Write(file, reinterpret_cast<const u8*>("BLFF"), 4);
    if (error != kBlErrorSuccess) {
        BlFile_Close(file);
        return error;
    }
    header.magic = magic;
    header.version = version;
    header.hash = BlHash(data, size);
    header.flags = 0;
    header.timestamp = timestamp;
    if (withMd5 == 0)
        BlMemZero(header.md5, sizeof(header.md5));
    else
        BlFileMd5(data, size, header.md5);
    if (compress == 0) {
        header.dataSize = size;
    } else {
        header.flags |= 1;
        header.dataSize = BlMutableBuffer_GetSize(compressed);
    }
    error = BlFile_Write(file, reinterpret_cast<const u8*>(&header), sizeof(header));
    if (error != kBlErrorSuccess) {
        BlFile_Close(file);
        return error;
    }
    if (compress == 0)
        error = BlFile_Write(file, data, size);
    else
        error = BlFile_Write(file, BlMutableBuffer_GetData(compressed), header.dataSize);
    if (error != kBlErrorSuccess) {
        BlFile_Close(file);
        return error;
    }
    BlFile_Close(file);
    if (compress != 0)
        BlMutableBuffer_Destroy(compressed);
    return kBlErrorSuccess;
}

// 0010b22c
blErrorCode BlFileMgr_GetBlFileHeader(const char* path, blBlFileHeader* header)
{
    u8 tag[4];
    blBlFileHeader read;
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    if (BlFile_Read(file, tag, 4) != kBlErrorSuccess) {
        BlFile_Close(file);
        return kBlErrorNotABLFile;
    }
    if (tag[0] != 'B' || tag[1] != 'L' || tag[2] != 'F' || tag[3] != 'F') {
        BlFile_Close(file);
        return kBlErrorNotABLFile;
    }
    blErrorCode error = BlFile_Read(file, reinterpret_cast<u8*>(&read), sizeof(read));
    BlFile_Close(file);
    if (error != kBlErrorSuccess)
        return kBlErrorNotABLFile;
    memcpy(header, &read, sizeof(read));
    return kBlErrorSuccess;
}

// 0010b328: any timestamp.
blErrorCode BlFileMgr_LoadBlFile(const char* path, u32 magic, u32 version, void* buffer, blBlFileHeader* header)
{
    return BlFileMgr_LoadBlFile(path, magic, version, 0, buffer, header);
}

// 0010b358: appends the data (inflated if needed) to the mutable buffer and checks its hash. timestamp 0 takes any.
blErrorCode BlFileMgr_LoadBlFile(const char* path, u32 magic, u32 version, u32 timestamp, void* buffer,
    blBlFileHeader* header)
{
    u8 tag[4];
    blBlFileHeader read;
    void* compressed;
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    blErrorCode error = BlFile_Read(file, tag, 4);
    if (error != kBlErrorSuccess) {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (tag[0] != 'B' || tag[1] != 'L' || tag[2] != 'F' || tag[3] != 'F') {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    error = BlFile_Read(file, reinterpret_cast<u8*>(&read), sizeof(read));
    if (header != nullptr)
        *header = read;
    if (error != kBlErrorSuccess) {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (read.magic != magic) {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorBadDataCode, __FILE__, __LINE__, false);
    }
    if (read.version != version) {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorBadVersion, __FILE__, __LINE__, false);
    }
    if (read.dataSize == 0) {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (timestamp != 0 && read.timestamp != timestamp) {
        BlFile_Close(file);
        return kBlErrorBadTimestamp;
    }
    u32 isCompressed = read.flags & 1;
    u8* data = nullptr;
    if (isCompressed == 0) {
        error = BlMutableBuffer_PostAppendData(buffer, &data, read.dataSize);
    } else {
        compressed = BlMutableBuffer_Create(0, nullptr);
        error = BlMutableBuffer_PostAppendData(compressed, &data, read.dataSize);
    }
    if (error != kBlErrorSuccess) {
        BlFile_Close(file);
        return error;
    }
    error = BlFile_Read(file, data, read.dataSize);
    if (error != kBlErrorSuccess) {
        if (isCompressed != 0)
            BlMutableBuffer_Destroy(compressed);
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    BlFile_Close(file);
    u32 size = read.dataSize;
    if (isCompressed != 0) {
        u8* packed = BlMutableBuffer_GetData(compressed);
        size = BlCompress_CalcUncompressedSize(packed);
        error = BlMutableBuffer_PostAppendData(buffer, &data, size);
        if (error != kBlErrorSuccess) {
            BlMutableBuffer_Destroy(compressed);
            return error;
        }
        error = BlCompress_UncompressData(data, size, packed, read.dataSize);
        if (error != kBlErrorSuccess) {
            BlMutableBuffer_Destroy(compressed);
            return error;
        }
        BlMutableBuffer_Destroy(compressed);
    }
    if (BlHash(data, size) != read.hash)
        return BlDebug_PushError(kBlErrorBadHash, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 0010b6f8: the uncompressed size. the second header read is not checked, as in the original.
blErrorCode BlFileMgr_GetFileDataSz(const char* path, u32* size)
{
    u8 tag[4];
    blBlFileHeader read;
    u8 sizeWord[512];
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    if (BlFile_Read(file, tag, 4) != kBlErrorSuccess) {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (tag[0] != 'B' || tag[1] != 'L' || tag[2] != 'F' || tag[3] != 'F') {
        BlFile_Close(file);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    BlFile_Read(file, reinterpret_cast<u8*>(&read), sizeof(read));
    if ((read.flags & 1) == 0) {
        *size = read.dataSize;
    } else {
        BlFile_Read(file, sizeWord, BlCompress_GetCompressHeaderSize());
        *size = BlCompress_CalcUncompressedSize(sizeWord);
    }
    BlFile_Close(file);
    return kBlErrorSuccess;
}

// 0010b874: the md5 stored in the header, as 32 hex digits.
blErrorCode BlFileMgr_GetFileMd5(const char* path, char* md5)
{
    u8 tag[4];
    blBlFileHeader read;
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    if (BlFile_Read(file, tag, 4) != kBlErrorSuccess) {
        BlFile_Close(file);
        return kBlErrorNotABLFile;
    }
    if (BlFile_Read(file, reinterpret_cast<u8*>(&read), sizeof(read)) != kBlErrorSuccess) {
        BlFile_Close(file);
        return kBlErrorNotABLFile;
    }
    BlMakeNiceMd5(read.md5, md5);
    BlFile_Close(file);
    return kBlErrorSuccess;
}

// 0010b93c: djb2 of the whole file in 16 KB reads. the file is never closed, as in the original.
blErrorCode BlFileMgr_GetFileHashIncludingHeader(const char* path, u32* hash)
{
    u8 buffer[16384];
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return kBlErrorFileNotFound;
    u32 size = BlFile_GetSize(file);
    u32 done = 0;
    blErrorCode error = kBlErrorSuccess;
    u32 value = 5381;
    while (done < size) {
        if (size - done <= sizeof(buffer)) {
            error = BlFile_Read(file, buffer, size - done);
            BlHash(buffer, size - done, &value);
            break;
        }
        error = BlFile_Read(file, buffer, sizeof(buffer));
        done += sizeof(buffer);
        BlHash(buffer, sizeof(buffer), &value);
    }
    *hash = value;
    return error;
}

// 0010ba44: md5 of the whole file, as 32 hex digits.
blErrorCode BlFileMgr_GetFileMd5IncludingHeader(const char* path, char* md5)
{
    u32 hash[4];
    u32 block[16];
    void* file = BlFile_Open(path, kBlFileOpenRead);
    if (file == nullptr)
        return kBlErrorFileNotFound;
    u32 size = BlFile_GetSize(file);
    u32 done = 0;
    blErrorCode error = kBlErrorSuccess;
    BlMd5_InitHash(hash);
    while (done < size) {
        if (size - done <= sizeof(block)) {
            error = BlFile_Read(file, reinterpret_cast<u8*>(block), size - done);
            BlMd5_Finalize(block, hash, size - done, size);
            break;
        }
        error = BlFile_Read(file, reinterpret_cast<u8*>(block), sizeof(block));
        done += sizeof(block);
        BlMd5_ProcessBlock(block, hash);
    }
    BlMakeNiceMd5(reinterpret_cast<u8*>(hash), md5);
    BlFile_Close(file);
    return error;
}

// 0010bb2c: the stored md5 of a file inside a pack.
blErrorCode BlFileMgr_GetFileMd5(blPackFile* pack, const char* name, char* md5)
{
    u8 tag[4];
    blBlFileHeader read;
    u32 index = 0xffffffff;
    u32 hash = BlHash(name);
    for (u32 i = 0; i < pack->entryCount; i++) {
        if (pack->pEntries[i].nameHash == hash) {
            index = i;
            break;
        }
    }
    if (index == 0xffffffff)
        return kBlErrorFileNotFound;
    void* file = pack->pFile;
    BlFile_Seek(file, pack->pEntries[index].offset);
    if (BlFile_Read(file, tag, 4) != kBlErrorSuccess)
        return kBlErrorNotABLFile;
    if (BlFile_Read(file, reinterpret_cast<u8*>(&read), sizeof(read)) != kBlErrorSuccess)
        return kBlErrorNotABLFile;
    BlMakeNiceMd5(read.md5, md5);
    return kBlErrorSuccess;
}

// 0010bc24
bool BlFileMgr_DebugBlFileExists(const char* path)
{
    return false;
}

// 003ffa2c: the largest compressed file seen
static u32 s_maxUncompressedSize;

// 0010bc30: reads a bl file at the current position. magic and version 0xffffffff take any; files older than
// minTimestamp give kBlErrorFileTooOld. headerOnly stops after the header.
blErrorCode BlFileMgr_LoadBlFileFromOpenedFile(void* file, u32 magic, u32 version, u32 minTimestamp,
    blBlFileHeader* header, void* buffer, int headerOnly)
{
    u8 tag[4];
    blBlFileHeader read;
    blUncompressSession session;
    u8 block[16388];
    blErrorCode error = BlFile_Read(file, tag, 4);
    if (error != kBlErrorSuccess)
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    if (tag[0] != 'B' || tag[1] != 'L' || tag[2] != 'F' || tag[3] != 'F')
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    error = BlFile_Read(file, reinterpret_cast<u8*>(&read), sizeof(read));
    if (header != nullptr)
        memcpy(header, &read, sizeof(read));
    if (headerOnly != 0)
        return kBlErrorSuccess;
    if (error != kBlErrorSuccess)
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    if (magic != 0xffffffff && read.magic != magic)
        return BlDebug_PushError(kBlErrorBadDataCode, __FILE__, __LINE__, false);
    if (version != 0xffffffff && read.version != version)
        return BlDebug_PushError(kBlErrorBadVersion, __FILE__, __LINE__, false);
    if (read.dataSize == 0)
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    if (read.timestamp < minTimestamp)
        return kBlErrorFileTooOld;
    if (buffer == nullptr)
        return kBlErrorSuccess;
    u8* data = nullptr;
    if ((read.flags & 1) == 0) {
        error = BlMutableBuffer_PostAppendData(buffer, &data, read.dataSize);
        if (error != kBlErrorSuccess)
            return error;
        if (BlFile_Read(file, data, read.dataSize) != kBlErrorSuccess)
            return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
        if (BlHash(data, read.dataSize) != read.hash)
            return BlDebug_PushError(kBlErrorBadHash, __FILE__, __LINE__, false);
        return kBlErrorSuccess;
    }
    // compressed: inflate as it is read, 0x4002 bytes at a time
    u32 size = 0;
    for (u32 done = 0; done < read.dataSize; done += 0x4002) {
        u32 chunk = BlMin(0x4002u, read.dataSize - done);
        error = BlFile_Read(file, block, chunk);
        if (error != kBlErrorSuccess)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        if (done == 0) {
            size = BlCompress_CalcUncompressedSize(block);
            s_maxUncompressedSize = BlMax(s_maxUncompressedSize, size);
            error = BlMutableBuffer_PostAppendData(buffer, &data, size);
            if (error != kBlErrorSuccess)
                return BlDebug_PushError(error, __FILE__, __LINE__, false);
            error = BlCompress_BeginUncompress(session, data, size);
            if (error != kBlErrorSuccess)
                return BlDebug_PushError(error, __FILE__, __LINE__, false);
        }
        if (BlCompress_UncompressNextBlock(session, block, chunk) == 0)
            break;
    }
    error = BlCompress_FinishUncompress(session);
    if (error != kBlErrorSuccess)
        return BlDebug_PushError(error, __FILE__, __LINE__, false);
    if (BlHash(data, size) != read.hash)
        return BlDebug_PushError(kBlErrorBadHash, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 0010c124: offset gets where the entry starts in the pack.
blErrorCode BlFileMgr_LoadBlFile(blPackFile* pack, u32 nameHash, u32 magic, u32 version, u32 minTimestamp,
    blBlFileHeader* header, void* buffer, u32* offset, int headerOnly)
{
    int index = BlResourceMgr_GetFilePackIndex(pack, nameHash);
    if (index == -1)
        return kBlErrorFileNotFound;
    void* file = pack->pFile;
    BlFile_Seek(file, pack->pEntries[index].offset);
    if (offset != nullptr)
        *offset = pack->pEntries[index].offset;
    blErrorCode error =
        BlFileMgr_LoadBlFileFromOpenedFile(file, magic, version, minTimestamp, header, buffer, headerOnly);
    if (error != kBlErrorSuccess)
        return BlDebug_PushError(error, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 0010c1e8
blErrorCode BlFileMgr_LoadBlFile(blPackFile* pack, const char* name, u32 magic, u32 version, u32 minTimestamp,
    blBlFileHeader* header, void* buffer, u32* offset, int headerOnly)
{
    return BlFileMgr_LoadBlFile(pack, BlHash(name), magic, version, minTimestamp, header, buffer, offset,
        headerOnly);
}

// 0010c228
blErrorCode BlFileMgr_DeleteFile(const char* path)
{
    if (path == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (remove(path) != 0)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    return kBlErrorSuccess;
}

// 0010c290: the part after the last '/'. a name that reaches size is cut, but writing goes on, as in the original.
void BlFileMgr_StripDirectory(const char* path, char* name, u32 size)
{
    char* out = name;
    for (const char* c = path; *c != '\0'; c++) {
        if (*c == '/') {
            out = name;
        } else {
            *out = *c;
            out++;
        }
        if (static_cast<u32>(out - name) == size)
            out[-1] = '\0';
    }
    *out = '\0';
}

// 0010c2f4: a real path as given, then documents, cache, resources and the apk.
blErrorCode BlFileMgr_FindFilePath(char* path, u32 size, const char* name)
{
    if (BlFileMgr_FileExists(name, 1)) {
        BlStrCpy(path, name, size);
        return kBlErrorSuccess;
    }
    if (BlFileMgr_FindFilePathFromDocuments(path, size, name) == kBlErrorSuccess)
        return kBlErrorSuccess;
    if (BlFileMgr_FindFilePathFromCache(path, size, name) == kBlErrorSuccess)
        return kBlErrorSuccess;
    if (BlFileMgr_FindFilePathFromResource(path, size, name) == kBlErrorSuccess)
        return kBlErrorSuccess;
    return BlFileMgr_FindFilePathFromAssets(path, size, name);
}

// 0010c3a8
blErrorCode BlFileMgr_FindFilePathFromAssets(char* path, u32 size, const char* name)
{
    if (!BlFile_Android_Exist(name))
        return kBlErrorFileNotFound;
    BlStrCpy(path, name, size);
    return kBlErrorSuccess;
}

// 0010c3ec
blErrorCode BlFileMgr_ClearCache()
{
    return kBlErrorBadOperation;
}

// 0010c3f4
blErrorCode BlFileMgr_ClearTmp()
{
    return kBlErrorBadOperation;
}

// 0010c3fc
blErrorCode BlFileMgr_GetHomePath(char* path, u32 size)
{
    *path = '\0';
    return kBlErrorSuccess;
}

// 0010c410
void BlFileMgr_CleanAllocations()
{
}
