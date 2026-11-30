#include "bl_resourcemgr.h"

#include "GLES2/gl2.h"
#include "bl_debug.h"
#include "bl_directory.h"
#include "bl_file.h"
#include "bl_filemgr.h"
#include "bl_hashtable.h"
#include "bl_mutablebuffer.h"
#include "bl_permdata.h"
#include "bl_pool.h"
#include "bl_staticbuffer.h"
#include "bl_func.h"

#include <cstdlib>

// where a resource was loaded from, for debugging. every resource struct starts with it.
struct SResourceSource {
    const char* file; // 0x00
    u32 line;         // 0x04
    u32 unknown8;     // 0x08: set to 0
};

struct STextureResource {
    SResourceSource source; // 0x00
    blTexture texture;      // 0x0c
};

struct SMaterialResource {
    SResourceSource source; // 0x00
};

struct STextureAtlasResource {
    SResourceSource source; // 0x00
};

struct S2DSceneResource {
    SResourceSource source; // 0x00
};

struct STTFontResource {
    SResourceSource source; // 0x00
};

struct SSpriteResource {
    SResourceSource source; // 0x00
};

struct SBatch2DLoaderResource {
    SResourceSource source; // 0x00
};

// where a file was last found among the packs.
struct SCachedFileLoc {
    u32 packIndex; // 0x00
    u32 offset;    // 0x04
};

// 00403e18
static blPool<STextureResource, 128>* s_pTexturePool;
// 00403e1c
static blPool<SMaterialResource, 128>* s_pMaterialPool;
// 00403e20
static blPool<STextureAtlasResource, 64>* s_pTextureAtlasPool;
// 00403e24
static blPool<S2DSceneResource, 768>* s_p2DScenePool;
// 00403e28
static blPool<STTFontResource, 64>* s_pTTFontPool;
// 00403e2c
static blPool<SSpriteResource, 256>* s_pSpritePool;
// 00403e30
static blPool<SBatch2DLoaderResource, 8>* s_pBatch2DLoaderPool;
// a gl texture kept for the whole run and handed to blank textures of the same size and format.
struct SPermanentTextureSlot {
    u32 width;            // 0x00
    u32 height;           // 0x04
    blPixelFormat format; // 0x08
    u32 glName;           // 0x0c
    int inUse;            // 0x10
};

// 00403e34
static u32 s_permanentTextureSlotCount;
// 00403e38
static SPermanentTextureSlot s_permanentTextureSlots[16];
// 00403f78
static blHashTable<SCachedFileLoc, 4>* s_pCachedFileLocs;
// 00403f7c
static blPackFile s_packFiles[128];
// 00405d7c
static u32 s_packFileCount;
// 00405d80
static int s_resourceMgrCreated;

// the empty glTexImage2D both texture makers do for each format (the original repeats it). rgba_5551 is given as
// rgb, as in the original; unknown formats get no image.
static void L_TexImageForFormat(blPixelFormat format, u32 width, u32 height)
{
    switch (format) {
    case kBlPixelFormatA8:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, width, height, 0, GL_ALPHA, GL_UNSIGNED_BYTE, nullptr);
        break;
    case kBlPixelFormatRGB888:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
        break;
    case kBlPixelFormatRGBA8888:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        break;
    case kBlPixelFormatRGB565:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, nullptr);
        break;
    case kBlPixelFormatRGBA5551:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGB, GL_UNSIGNED_SHORT_5_5_5_1, nullptr);
        break;
    case kBlPixelFormatRGBA4444:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, nullptr);
        break;
    default:
        break;
    }
}

// 001273b8
u32 BlResourceMgr_GetNumTextures()
{
    return s_permanentTextureSlotCount;
}

// 001273c8: the index-th loaded texture, newest first.
blTexture* BlResourceMgr_GetTextureWithIndex(u32 index)
{
    STextureResource* resource = nullptr;
    u32 i = 0;
    while (s_pTexturePool->IterationHasNext(resource)) {
        resource = s_pTexturePool->IterationNext(resource);
        if (index == i)
            return &resource->texture;
        i++;
    }
    return nullptr;
}

// 0012742c: by gl texture name.
blTexture* BlResourceMgr_GetTextureWithId(u32 id)
{
    STextureResource* resource = nullptr;
    do {
        if (!s_pTexturePool->IterationHasNext(resource))
            return nullptr;
        resource = s_pTexturePool->IterationNext(resource);
    } while (resource->texture.glName != id);
    return &resource->texture;
}

// 001282dc: also sizes the texture for the format.
blErrorCode BlResourceMgr_CreatePermanentTextureSlot(u32 width, u32 height, blPixelFormat format)
{
    if (s_permanentTextureSlotCount > 15)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    SPermanentTextureSlot* slot = &s_permanentTextureSlots[s_permanentTextureSlotCount];
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    L_TexImageForFormat(format, width, height);
    slot->width = width;
    slot->height = height;
    slot->format = format;
    slot->glName = name;
    slot->inUse = 0;
    s_permanentTextureSlotCount++;
    return kBlErrorSuccess;
}

// 001284a8
void BlResourceMgr_DestroyPermanentTextureSlots()
{
    for (u32 i = 0; i < s_permanentTextureSlotCount; i++)
        glDeleteTextures(1, &s_permanentTextureSlots[i].glName);
    s_permanentTextureSlotCount = 0;
}

// 00128508: takes a free permanent slot of the same size and format, else a new gl texture.
static void L_BlResourceMgr_CreateBlankTexture(blTexture* texture, u32 width, u32 height, blPixelFormat format)
{
    texture->width = width;
    texture->height = height;
    texture->format = format;
    texture->permanentSlot = -1;
    for (u32 i = 0; i < s_permanentTextureSlotCount; i++) {
        SPermanentTextureSlot* slot = &s_permanentTextureSlots[i];
        if (slot->inUse == 0 && slot->width == texture->width && slot->height == texture->height &&
            slot->format == texture->format) {
            texture->permanentSlot = i;
            texture->glName = slot->glName;
            slot->inUse = 1;
            break;
        }
    }
    if (texture->permanentSlot == -1) {
        GLuint name;
        glGenTextures(1, &name);
        texture->glName = name;
    }
    glBindTexture(GL_TEXTURE_2D, texture->glName);
    L_TexImageForFormat(texture->format, texture->width, texture->height);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// 00127488: opens a .blpk and reads its entry table. the file stays open in pack.
static blErrorCode L_BlResourceMgr_ReadPackFile(blPackFile& pack, const char* path)
{
    u8 tag[4];
    blBlFileHeader header;
    u32 count;
    pack.pFile = BlFile_Open(path, kBlFileOpenRead);
    if (pack.pFile == nullptr)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    if (BlFile_Read(pack.pFile, tag, 4) != kBlErrorSuccess) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (tag[0] != 'B' || tag[1] != 'L' || tag[2] != 'F' || tag[3] != 'F') {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (BlFile_Read(pack.pFile, reinterpret_cast<u8*>(&header), sizeof(header)) != kBlErrorSuccess) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (header.magic != 0x4b504c42) { // 'BLPK'
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorBadDataCode, __FILE__, __LINE__, false);
    }
    if (header.version != 4) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorBadVersion, __FILE__, __LINE__, false);
    }
    if (header.dataSize == 0) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    if (BlFile_Read(pack.pFile, reinterpret_cast<u8*>(&count), 4) != kBlErrorSuccess) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    pack.entryCount = count;
    u32 size = pack.entryCount * sizeof(blPackFileEntry);
    if (pack.entryCount == 0) {
        pack.pEntries = nullptr;
        return kBlErrorSuccess;
    }
    pack.pEntries = static_cast<blPackFileEntry*>(malloc(size));
    if (pack.pEntries == nullptr) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    }
    if (BlFile_Read(pack.pFile, reinterpret_cast<u8*>(pack.pEntries), size) != kBlErrorSuccess) {
        BlFile_Close(pack.pFile);
        pack.pFile = nullptr;
        if (pack.pEntries != nullptr)
            free(pack.pEntries);
        return BlDebug_PushError(kBlErrorNotABLFile, __FILE__, __LINE__, false);
    }
    return kBlErrorSuccess;
}

// 00127764
blPackFile* BlResourceMgr_GetPackFile(u32 index)
{
    if (index < s_packFileCount)
        return &s_packFiles[index];
    return nullptr;
}

// 001277a4
blPackFile* BlResourceMgr_GetLoadedPackFileFromName(u32 nameHash)
{
    for (u32 i = 0; i < s_packFileCount; i++) {
        if (s_packFiles[i].nameHash == nameHash)
            return &s_packFiles[i];
    }
    return nullptr;
}

// 0012781c
bool BlResourceMgr_PackFileIsLoaded(u32 nameHash)
{
    return BlResourceMgr_GetLoadedPackFileFromName(nameHash) != nullptr;
}

// 00127844: opens a pack by file name. an already open pack is skipped unless reopen is set; withMd5 also stores
// the md5 of the whole file.
blErrorCode BlResourceMgr_AddPackFile(const char* name, int withMd5, int reopen)
{
    u32 fileHash;
    char md5[36];
    char path[516];
    char fileName[516];
    blErrorCode error = BlFileMgr_FindFilePath(path, sizeof(path), name);
    if (error != kBlErrorSuccess)
        return error;
    if (s_packFileCount >= 128)
        return kBlErrorOutOfSpace;
    BlFileMgr_StripDirectory(name, fileName, sizeof(fileName));
    u32 nameHash = BlHash(fileName);
    if (reopen == 0 && BlResourceMgr_PackFileIsLoaded(nameHash))
        return kBlErrorSuccess;
    if (withMd5 == 0)
        md5[0] = '\0';
    else
        BlFileMgr_GetFileMd5IncludingHeader(path, md5);
    BlFileMgr_GetFileHashIncludingHeader(path, &fileHash);
    error = L_BlResourceMgr_ReadPackFile(s_packFiles[s_packFileCount], path);
    if (error != kBlErrorSuccess)
        return error;
    s_packFiles[s_packFileCount].nameHash = nameHash;
    s_packFiles[s_packFileCount].fileHash = fileHash;
    BlStrCpy(s_packFiles[s_packFileCount].md5, md5, sizeof(s_packFiles[0].md5));
    s_packFileCount++;
    s_pCachedFileLocs->RemoveAll();
    return kBlErrorSuccess;
}

// 00127a30: the last pack moves into the closed one's place.
blErrorCode BlResourceMgr_ClosePackFileByName(u32 nameHash)
{
    u32 index = 0xffffffff;
    for (u32 i = 0; i < s_packFileCount; i++) {
        if (s_packFiles[i].nameHash == nameHash) {
            index = i;
            break;
        }
    }
    if (index == 0xffffffff)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    BlFile_Close(s_packFiles[index].pFile);
    if (s_packFiles[index].pEntries != nullptr)
        free(s_packFiles[index].pEntries);
    s_packFileCount--;
    if (index < s_packFileCount)
        memcpy(&s_packFiles[index], &s_packFiles[s_packFileCount], sizeof(blPackFile));
    s_pCachedFileLocs->RemoveAll();
    return kBlErrorSuccess;
}

// 00127bac
void BlResourceMgr_CloseAllPackFiles()
{
    for (u32 i = 0; i < s_packFileCount; i++) {
        BlFile_Close(s_packFiles[i].pFile);
        if (s_packFiles[i].pEntries != nullptr)
            free(s_packFiles[i].pEntries);
    }
    s_packFileCount = 0;
    s_pCachedFileLocs->RemoveAll();
}

// 00127c64
blErrorCode BlApp_CreateResourceMgr()
{
    s_permanentTextureSlotCount = 0;
    s_packFileCount = 0;
    s_pTexturePool = new blPool<STextureResource, 128>();
    if (s_pTexturePool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_pMaterialPool = new blPool<SMaterialResource, 128>();
    if (s_pMaterialPool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_pTextureAtlasPool = new blPool<STextureAtlasResource, 64>();
    if (s_pTextureAtlasPool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_p2DScenePool = new blPool<S2DSceneResource, 768>();
    if (s_p2DScenePool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_pTTFontPool = new blPool<STTFontResource, 64>();
    if (s_pTTFontPool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_pSpritePool = new blPool<SSpriteResource, 256>();
    if (s_pSpritePool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_pBatch2DLoaderPool = new blPool<SBatch2DLoaderResource, 8>();
    if (s_pBatch2DLoaderPool == nullptr)
        return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
    s_pCachedFileLocs = new blHashTable<SCachedFileLoc, 4>(0x10000);
    s_resourceMgrCreated = 1;
    return kBlErrorSuccess;
}

// walks a pool without doing anything; the original's loop bodies are empty (leak reports compiled out).
template <class T, u32 N> static void L_WalkPool(blPool<T, N>* pool)
{
    T* resource = nullptr;
    while (pool->IterationHasNext(resource))
        resource = pool->IterationNext(resource);
}

// 00127f1c
void BlApp_DestroyResourceMgr()
{
    L_WalkPool(s_pTexturePool);
    L_WalkPool(s_pMaterialPool);
    L_WalkPool(s_pTextureAtlasPool);
    L_WalkPool(s_p2DScenePool);
    L_WalkPool(s_pTTFontPool);
    L_WalkPool(s_pSpritePool);
    L_WalkPool(s_pBatch2DLoaderPool);
    delete s_pCachedFileLocs;
    s_pCachedFileLocs = nullptr;
    delete s_pTexturePool;
    s_pTexturePool = nullptr;
    delete s_pMaterialPool;
    s_pMaterialPool = nullptr;
    delete s_pTextureAtlasPool;
    s_pTextureAtlasPool = nullptr;
    delete s_p2DScenePool;
    s_p2DScenePool = nullptr;
    delete s_pTTFontPool;
    s_pTTFontPool = nullptr;
    delete s_pSpritePool;
    s_pSpritePool = nullptr;
    delete s_pBatch2DLoaderPool;
    s_pBatch2DLoaderPool = nullptr;
    for (u32 i = 0; i < s_packFileCount; i++) {
        if (s_packFiles[i].pFile != nullptr) {
            BlFile_Close(s_packFiles[i].pFile);
            if (s_packFiles[i].pEntries != nullptr)
                free(s_packFiles[i].pEntries);
        }
    }
    BlMutableBuffer_ReleasePool();
    BlPermData_ReleaseHashTable();
    BlFileMgr_CleanAllocations();
    s_resourceMgrCreated = 0;
}

// 00128770: data is a 'BLTX' texture: width, height, format, flags, then the pixels, or for flag 4 a zero ended list
// of tile names (bltb_<hash>.bltb, rows of the texture). flag 2 keeps no texture (glName -1, the generated name
// leaks, as in the original). size gets what the texture took of the data.
static bool L_BlResourceMgr_LoadTextureFromData(blTexture* texture, const u8* data, u32* size,
    blStaticBuffer* staticBuffer)
{
    char name[516];
    if (size != nullptr)
        *size = 0;
    const u32* header = reinterpret_cast<const u32*>(data);
    texture->width = header[0];
    texture->height = header[1];
    texture->format = static_cast<blPixelFormat>(header[2]);
    texture->permanentSlot = -1;
    for (u32 i = 0; i < s_permanentTextureSlotCount; i++) {
        SPermanentTextureSlot* slot = &s_permanentTextureSlots[i];
        if (slot->inUse == 0 && slot->width == texture->width && slot->height == texture->height &&
            slot->format == texture->format) {
            texture->permanentSlot = i;
            texture->glName = slot->glName;
            slot->inUse = 1;
            break;
        }
    }
    if (texture->permanentSlot == -1) {
        GLuint glName;
        glGenTextures(1, &glName);
        texture->glName = glName;
        glBindTexture(GL_TEXTURE_2D, glName);
        L_TexImageForFormat(texture->format, texture->width, texture->height);
    }
    glBindTexture(GL_TEXTURE_2D, texture->glName);
    if ((header[3] & 4) != 0) {
        const u32* tiles = reinterpret_cast<const u32*>(data + 0x10);
        u32 y = 0;
        u32 i = 0;
        for (; tiles[i] != 0; i++) {
            BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "bltb_%08x.bltb", tiles[i]);
            void* buffer = BlMutableBuffer_Create(
                staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
            if (BlResourceMgr_LoadBlFile(name, 0x42544c42, 1, buffer, nullptr) != kBlErrorSuccess) { // 'BLTB'
                BlMutableBuffer_Destroy(buffer);
                return false;
            }
            u8* pixels = BlMutableBuffer_GetData(buffer);
            u32 rows = BlMutableBuffer_GetSize(buffer) / header[0] >> 2;
            if (texture->format == kBlPixelFormatRGBA4444)
                rows <<= 1;
            if (texture->format == kBlPixelFormatRGBA8888)
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, y, header[0], rows, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            else if (texture->format == kBlPixelFormatRGBA4444)
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, y, header[0], rows, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, pixels);
            y += rows;
            BlMutableBuffer_Destroy(buffer);
        }
        if (size != nullptr)
            *size = (i + 5) * 4;
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (header[3] & 8) != 0 ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (header[3] & 0x10) != 0 ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        return true;
    }
    const u8* pixels = data + 0x10;
    bool noTexture = (header[3] & 2) != 0;
    if (noTexture) {
        texture->glName = 0xffffffff;
        return true;
    }
    u32 width = texture->width;
    u32 height = texture->height;
    switch (texture->format) {
    case kBlPixelFormatA8:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, width, height, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
        break;
    case kBlPixelFormatRGB888:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        break;
    case kBlPixelFormatRGBA8888:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        break;
    case kBlPixelFormatRGB565:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, pixels);
        break;
    case kBlPixelFormatRGBA5551:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGB, GL_UNSIGNED_SHORT_5_5_5_1, pixels);
        break;
    case kBlPixelFormatRGBA4444:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, pixels);
        break;
    default:
        break;
    }
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (size != nullptr) {
        if (!noTexture)
            *size = (texture->width * BlCalcBitsPerPixel(texture->format) * texture->height >> 3) + 0x10;
        else
            *size = 0x10;
    }
    return true;
}

// 00128dfc: a 'BLTX' version 2 file.
blTexture* BlResourceMgr_LoadTextureInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    const char* file, u32 line)
{
    if (!s_pTexturePool->CanReserve())
        return nullptr;
    STextureResource* resource = s_pTexturePool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.unknown8 = 0;
    blTexture* texture = &resource->texture;
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    if (BlResourceMgr_LoadBlFile(path, 0x58544c42, 2, buffer, nullptr) != kBlErrorSuccess) {
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    L_BlResourceMgr_LoadTextureFromData(texture, BlMutableBuffer_GetData(buffer), nullptr, tileBuffer);
    BlMutableBuffer_Destroy(buffer);
    return texture;
}

// 00128ee4
blTexture* BlResourceMgr_CreateBlankTextureInt(u32 width, u32 height, blPixelFormat format, const char* file, u32 line)
{
    if (!s_pTexturePool->CanReserve())
        return nullptr;
    STextureResource* resource = s_pTexturePool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.unknown8 = 0;
    L_BlResourceMgr_CreateBlankTexture(&resource->texture, width, height, format);
    return &resource->texture;
}

// 00128f50: a permanent slot is only marked free.
void BlResourceMgr_UnloadTexture(const blTexture* texture)
{
    if (texture->permanentSlot == -1)
        glDeleteTextures(1, &texture->glName);
    else
        s_permanentTextureSlots[texture->permanentSlot].inUse = 0;
    s_pTexturePool->Release(reinterpret_cast<STextureResource*>(
        reinterpret_cast<u8*>(const_cast<blTexture*>(texture)) - offsetof(STextureResource, texture)));
}

// 0012f9f4: documents, cache, then the packs newest first, then resources.
blErrorCode BlResourceMgr_GetFileMd5(const char* name, char* md5)
{
    char path[516];
    if (BlFileMgr_FindFilePathFromDocuments(path, sizeof(path), name) == kBlErrorSuccess)
        return BlFileMgr_GetFileMd5(path, md5);
    if (BlFileMgr_FindFilePathFromCache(path, sizeof(path), name) == kBlErrorSuccess)
        return BlFileMgr_GetFileMd5(path, md5);
    for (int i = s_packFileCount - 1; i >= 0; i--) {
        if (s_packFiles[i].pFile != nullptr && BlFileMgr_GetFileMd5(&s_packFiles[i], name, md5) == kBlErrorSuccess)
            return kBlErrorSuccess;
    }
    blErrorCode error = BlFileMgr_FindFilePathFromResource(path, sizeof(path), name);
    if (error == kBlErrorSuccess)
        error = BlFileMgr_GetFileMd5(path, md5);
    return error;
}

// 0012fb38: documents, cache, then the packs.
bool BlResourceMgr_BlFileExists(const char* name)
{
    char path[516];
    if (BlFileMgr_FindFilePathFromDocuments(path, sizeof(path), name) == kBlErrorSuccess)
        return true;
    if (BlFileMgr_FindFilePathFromCache(path, sizeof(path), name) == kBlErrorSuccess)
        return true;
    for (int i = s_packFileCount - 1; i >= 0; i--) {
        if (s_packFiles[i].pFile == nullptr)
            continue;
        u32 hash = BlHash(name);
        for (u32 j = 0; j < s_packFiles[i].entryCount; j++) {
            if (s_packFiles[i].pEntries[j].nameHash == hash)
                return true;
        }
    }
    return false;
}

// 0012fc7c: makes <download cache>/bl/uc.
static bool L_BlResourceMgr_MakeUncompressedCacheDir()
{
    char path[516];
    if (BlFileMgr_GetDownloadCachePath(path, sizeof(path), "bl") != kBlErrorSuccess)
        return false;
    if (!BlFileMgr_DirectoryExists(path) && BlDirectory_MakeDirectory(path))
        return false;
    BlStrCat(path, "/uc", sizeof(path));
    if (!BlFileMgr_DirectoryExists(path) && BlDirectory_MakeDirectory(path))
        return false;
    return true;
}

// 0012fd50: saves an uncompressed copy under <download cache>/bl/uc. nothing in this build calls it.
static blErrorCode L_BlResourceMgr_SaveUncompressedCopy(const char* name, u32 magic, u32 version, u32 timestamp,
    const u8* data, u32 size)
{
    char relative[516];
    char path[516];
    if (!L_BlResourceMgr_MakeUncompressedCacheDir())
        return kBlErrorUnknown;
    BlStrPrintf(__FILE__, __LINE__, relative, sizeof(relative), "bl/uc/%s", name);
    blErrorCode error = BlFileMgr_GetDownloadCachePath(path, sizeof(path), relative);
    if (error == kBlErrorSuccess)
        error = BlFileMgr_SaveBlFile(path, magic, version, timestamp, data, size, 0, 0, nullptr);
    return error;
}

// 0012fe30: the pack last seen holding the file, else the newest copy among the packs (remembered), else
// documents, cache, temp and resources.
blErrorCode BlResourceMgr_LoadBlFile(const char* path, u32 magic, u32 version, void* buffer, blBlFileHeader* header)
{
    char filePath[516];
    blBlFileHeader read;
    blBlFileHeader best;
    SCachedFileLoc location;
    blErrorCode error = kBlErrorFileNotFound;
    u32 hash = BlHash(path);
    SCachedFileLoc* cached = s_pCachedFileLocs->GetItem(hash);
    if (cached != nullptr) {
        void* file = s_packFiles[cached->packIndex].pFile;
        BlFile_Seek(file, cached->offset);
        if (BlFileMgr_LoadBlFileFromOpenedFile(file, magic, version, 0, header, buffer, 0) == kBlErrorSuccess)
            return kBlErrorSuccess;
    }
    int bestPack = -1;
    best.timestamp = 0;
    for (int i = s_packFileCount - 1; i >= 0; i--) {
        if (s_packFiles[i].pFile == nullptr)
            continue;
        error = BlFileMgr_LoadBlFile(&s_packFiles[i], path, magic, version, best.timestamp, &read, nullptr, nullptr,
            1);
        if (error == kBlErrorSuccess && best.timestamp < read.timestamp) {
            bestPack = i;
            memcpy(&best, &read, sizeof(read));
        }
    }
    if (bestPack != -1) {
        location.packIndex = bestPack;
        error = BlFileMgr_LoadBlFile(&s_packFiles[bestPack], path, magic, version, best.timestamp, &read, buffer,
            &location.offset, 0);
        if (error == kBlErrorSuccess) {
            if (header != nullptr)
                *header = read;
            s_pCachedFileLocs->SetItem(hash, location);
        }
    }
    if (error == kBlErrorSuccess)
        return error;
    if (BlFileMgr_FindFilePathFromDocuments(filePath, sizeof(filePath), path) == kBlErrorSuccess &&
        BlFileMgr_LoadBlFile(filePath, magic, version, buffer, header) == kBlErrorSuccess)
        return kBlErrorSuccess;
    if (BlFileMgr_FindFilePathFromCache(filePath, sizeof(filePath), path) == kBlErrorSuccess &&
        BlFileMgr_LoadBlFile(filePath, magic, version, buffer, header) == kBlErrorSuccess)
        return kBlErrorSuccess;
    error = BlFileMgr_FindFilePathFromTemp(filePath, sizeof(filePath), path);
    if (error == kBlErrorSuccess) {
        error = BlFileMgr_LoadBlFile(filePath, magic, version, buffer, header);
        if (error == kBlErrorSuccess)
            return kBlErrorSuccess;
    }
    error = BlFileMgr_FindFilePathFromResource(filePath, sizeof(filePath), path);
    if (error != kBlErrorSuccess)
        return error;
    return BlFileMgr_LoadBlFile(filePath, magic, version, buffer, header);
}

// 00129628
void BlResourceMgr_UnloadMaterial(blMaterial* material)
{
    NOT_DECOMPILED(0x00129628);
}

// 0012ec58
void BlResourceMgr_Unload2DScene(bl2DScene* scene, int a)
{
    NOT_DECOMPILED(0x0012ec58);
}

// 0012f960
void BlResourceMgr_UnloadTTFont(const blTTFont* font)
{
    NOT_DECOMPILED(0x0012f960);
}

// 001309a0
int BlResourceMgr_GetFilePackIndex(blPackFile* pack, u32 nameHash)
{
    for (u32 i = 0; i < pack->entryCount; i++) {
        if (pack->pEntries[i].nameHash == nameHash)
            return i;
    }
    return -1;
}

// 001309ec: a null pack searches every open pack.
bool BlFileMgr_FileIsInPack(blPackFile* pack, const char* name)
{
    if (name == nullptr)
        return false;
    if (pack == nullptr) {
        for (u32 i = 0; (pack = BlResourceMgr_GetPackFile(i)) != nullptr; i++) {
            if (BlFileMgr_FileIsInPack(pack, name))
                return true;
        }
        return false;
    }
    return BlResourceMgr_GetFilePackIndex(pack, BlHash(name)) != -1;
}
