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
#include "bl_2dscene.h"
#include "bl_batch2dloader.h"
#include "bl_material.h"
#include "bl_textureatlas.h"
#include "bl_ttfont.h"
#include "bl_stringtable.h"

#include <cstdlib>

// where a resource was loaded from, for debugging. every resource struct starts with it.
struct SResourceSource {
    const char* file; // 0x00
    u32 line;         // 0x04
    blStaticBuffer* pAllocBuffer; // 0x08: where the resource's arrays were allocated, null for malloc
};

struct STextureResource {
    SResourceSource source; // 0x00
    blTexture texture;      // 0x0c
};

struct SMaterialResource {
    SResourceSource source; // 0x00
    blMaterial material;    // 0x0c
};
CHECK_SIZE(SMaterialResource, 0x44);

struct STextureAtlasResource {
    SResourceSource source; // 0x00
    blTextureAtlas atlas;   // 0x0c
};
CHECK_SIZE(STextureAtlasResource, 0x1c);

struct S2DSceneResource {
    SResourceSource source; // 0x00
    bl2DScene scene;        // 0x0c
};
CHECK_SIZE(S2DSceneResource, 0xbc);

struct STTFontResource {
    SResourceSource source; // 0x00
    blTTFont font;          // 0x0c
};
CHECK_SIZE(STTFontResource, 0x30);

// the third word holds the load buffer the sprite's pixels stay in.
struct SSpriteResource {
    const char* file;      // 0x00
    u32 line;              // 0x04
    void* pBuffer;         // 0x08
    blLoadedSprite sprite; // 0x0c
};
CHECK_SIZE(SSpriteResource, 0x74);

struct SBatch2DLoaderResource {
    SResourceSource source; // 0x00
    void* pLoader;          // 0x0c
};
CHECK_SIZE(SBatch2DLoaderResource, 0x10);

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
    resource->source.pAllocBuffer = nullptr;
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
    resource->source.pAllocBuffer = nullptr;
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


static SMaterialResource* L_GetMaterialResource(blMaterial* material)
{
    return reinterpret_cast<SMaterialResource*>(reinterpret_cast<u8*>(material) - offsetof(SMaterialResource, material));
}

// a string table offset from the file, as the pointer RemapString takes.
static const char* L_FileString(const blStringTable* table, u32 offset)
{
    return BlStringTable_RemapString(table, reinterpret_cast<const char*>(static_cast<uintptr_t>(offset)));
}

// 00128fa8: a 'BLMT' v3 file: 8 header words (attribute count, texture map count, three values, vertex and
// fragment shader text), the attributes, then the string table. texture maps are only allocated. the failure
// paths after the load keep the file buffer and the arrays, as in the original.
static bool L_BlResourceMgr_LoadMaterial(blMaterial* material, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    blStringTable table;
    const char* sources[2];
    GLint status;
    GLsizei logLength;
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    if (BlResourceMgr_LoadBlFile(path, 0x544d4c42, 3, buffer, nullptr) != kBlErrorSuccess) { // 'BLMT'
        BlMutableBuffer_Destroy(buffer);
        return false;
    }
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    material->attributeCount = data[0];
    material->textureMapCount = data[1];
    material->blendSrc = data[2];
    material->blendDst = data[3];
    material->unknown10 = data[4];
    u32 attributesSize = material->attributeCount * sizeof(blMaterialAttribute);
    if (BlStringTable_SerializeIn(&table, reinterpret_cast<const u8*>(data + 8 + material->attributeCount * 5)) !=
        kBlErrorSuccess)
        return false;
    material->attributes = blDynamicGuardedArray<blMaterialAttribute>();
    if (material->attributeCount != 0) {
        void* attributes = allocBuffer == nullptr ? malloc(attributesSize)
                                                  : BlStaticBuffer_AllocInt(allocBuffer, attributesSize, __FILE__, __LINE__);
        material->attributes = blDynamicGuardedArray<blMaterialAttribute>(attributes, material->attributeCount);
        if (material->attributes.GetData() == nullptr)
            return false;
        BlMemCpy(material->attributes.GetData(), data + 8, attributesSize);
    }
    material->textureMaps = blDynamicGuardedArray<blMaterialTextureMap>();
    if (material->textureMapCount != 0) {
        u32 mapsSize = material->textureMapCount * sizeof(blMaterialTextureMap);
        void* maps = allocBuffer == nullptr ? malloc(mapsSize) : BlStaticBuffer_AllocInt(allocBuffer, mapsSize, __FILE__, __LINE__);
        material->textureMaps = blDynamicGuardedArray<blMaterialTextureMap>(maps, material->textureMapCount);
        if (material->textureMaps.GetData() == nullptr)
            return false;
    }
    sources[0] = L_FileString(&table, data[6]);
    sources[1] = L_FileString(&table, data[7]);
    material->program = glCreateProgram();
    material->vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(material->vertexShader, 1, &sources[0], nullptr);
    glCompileShader(material->vertexShader);
    glGetShaderiv(material->vertexShader, GL_COMPILE_STATUS, &status);
    if (status == 0) {
        logLength = 0;
        glGetShaderiv(material->vertexShader, GL_INFO_LOG_LENGTH, &logLength);
        if (logLength != 0) {
            char* log = static_cast<char*>(malloc(logLength));
            glGetShaderInfoLog(material->vertexShader, logLength, &logLength, log);
            if (log != nullptr)
                free(log);
        }
        glDeleteShader(material->vertexShader);
        glDeleteProgram(material->program);
        return false;
    }
    material->fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(material->fragmentShader, 1, &sources[1], nullptr);
    glCompileShader(material->fragmentShader);
    glGetShaderiv(material->fragmentShader, GL_COMPILE_STATUS, &status);
    if (status == 0) {
        logLength = 0;
        glGetShaderiv(material->fragmentShader, GL_INFO_LOG_LENGTH, &logLength);
        if (logLength != 0) {
            char* log = static_cast<char*>(malloc(logLength));
            glGetShaderInfoLog(material->fragmentShader, logLength, &logLength, log);
            if (log != nullptr)
                free(log);
        }
        glDeleteShader(material->vertexShader);
        glDeleteShader(material->fragmentShader);
        glDeleteProgram(material->program);
        return false;
    }
    glAttachShader(material->program, material->vertexShader);
    glAttachShader(material->program, material->fragmentShader);
    material->vertexSize = 0;
    for (u32 i = 0; i < material->attributeCount; i++) {
        const char* name = L_FileString(&table, material->attributes[i].name);
        material->attributes[i].name = BlHash(name);
        glBindAttribLocation(material->program, i, name);
        material->vertexSize +=
            material->attributes[i].count * BlMaterial_GetAttributeSize(material->attributes[i].type);
    }
    glLinkProgram(material->program);
    glGetProgramiv(material->program, GL_LINK_STATUS, &status);
    if (status == 0) {
        logLength = 0;
        glGetProgramiv(material->program, GL_INFO_LOG_LENGTH, &logLength);
        if (logLength != 0) {
            char* log = static_cast<char*>(malloc(logLength));
            glGetProgramInfoLog(material->program, logLength, &logLength, log);
            if (log != nullptr)
                free(log);
        }
        glDeleteShader(material->vertexShader);
        glDeleteShader(material->fragmentShader);
        glDeleteProgram(material->program);
        return false;
    }
    material->recipHalfScreenDimsLocation = glGetUniformLocation(material->program, "u_recipHalfScreenDims");
    BlMutableBuffer_Destroy(buffer);
    return true;
}

// 001294c8
blMaterial* BlResourceMgr_LoadMaterialInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* allocBuffer,
    const char* file, u32 line)
{
    if (!s_pMaterialPool->CanReserve())
        return nullptr;
    SMaterialResource* resource = s_pMaterialPool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    if (!L_BlResourceMgr_LoadMaterial(&resource->material, path, staticBuffer, allocBuffer, file, line)) {
        s_pMaterialPool->Release(resource);
        return nullptr;
    }
    return &resource->material;
}

// frees a material's arrays; the gl program and shaders are left alone, as in the original.
static void L_FreeMaterialArrays(blMaterial* material)
{
    blStaticBuffer* allocBuffer = L_GetMaterialResource(material)->source.pAllocBuffer;
    if (allocBuffer == nullptr) {
        if (material->textureMaps.GetData() != nullptr)
            free(material->textureMaps.GetData());
        if (material->attributes.GetData() != nullptr)
            free(material->attributes.GetData());
    } else {
        BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(material->textureMaps.GetData()));
        BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(material->attributes.GetData()));
    }
}

// 00129560: the new buffers are used for the load, the resource keeps the old alloc buffer.
blMaterial* BlResourceMgr_ReloadMaterialInt(blMaterial* material, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    L_FreeMaterialArrays(material);
    if (!L_BlResourceMgr_LoadMaterial(material, path, staticBuffer, allocBuffer, file, line))
        return nullptr;
    return material;
}

// 00129628
void BlResourceMgr_UnloadMaterial(blMaterial* material)
{
    L_FreeMaterialArrays(material);
    s_pMaterialPool->Release(L_GetMaterialResource(material));
}

// malloc, or the alloc buffer when there is one (each call site passes its own line).
static void* L_ResourceAlloc(blStaticBuffer* allocBuffer, u32 size, const char* file, u32 line)
{
    if (allocBuffer == nullptr)
        return malloc(size);
    return BlStaticBuffer_AllocInt(allocBuffer, size, file, line);
}

// the body of both 'BL2D' loaders (the original repeats it). version 0x13 has no per animation values in the file
// (they are zeroed); 0x15 does. a full atlas or texture pool, or a missing end tag, returns null with the buffer and
// the scene kept, as in the original.
static bl2DScene* L_BlResourceMgr_Read2DScene(const char* path, u32 version, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    S2DSceneResource* resource = s_p2DScenePool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    bl2DScene* scene = &resource->scene;
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    if (BlResourceMgr_LoadBlFile(path, 0x44324c42, version, buffer, nullptr) != kBlErrorSuccess) { // 'BL2D'
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    const u32* header = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u8* data = reinterpret_cast<const u8*>(header + 12);
    scene->width = header[1];
    scene->height = header[2];
    scene->unknown30 = header[3];
    scene->nodeCount = header[5];
    scene->unknown44 = header[6];
    scene->atlasCount = header[7];
    scene->animationCount = header[8];
    scene->frameCount = header[4];
    scene->flags = header[0];
    scene->unknown4 = header[9];
    scene->unknown8 = header[10];
    scene->spriteBase = 0;
    scene->scale = 1.0f;
    scene->unknown48 = header[11];

    u32 size = header[5] * sizeof(bl2DSceneFrame);
    void* block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
    BlMemZero(block, size);
    scene->nodeFrames = blDynamicGuardedArray<bl2DSceneFrame>(block, header[5]);
    if (scene->nodeFrames.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    size = header[5] * 4;
    scene->nodeStartFrames = blDynamicGuardedArray<u32>(L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__),
        header[5]);
    if (scene->nodeStartFrames.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    if (version == 0x13) {
        BlMemZero(scene->nodeStartFrames.GetData(), size);
    } else {
        BlMemCpy(scene->nodeStartFrames.GetData(), data, size);
        data += size;
    }
    size = header[5] * 4;
    scene->nodeFrameCounts = blDynamicGuardedArray<u32>(L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__),
        header[5]);
    if (scene->nodeFrameCounts.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    BlMemCpy(scene->nodeFrameCounts.GetData(), data, size);
    data += size;
    scene->nodeIndexStarts = blDynamicGuardedArray<u32>(L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__),
        header[5]);
    if (scene->nodeIndexStarts.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    u32 indicesSize = 0;
    u32 indexCount = 0;
    for (u32 i = 0; i < header[5]; i++) {
        scene->nodeIndexStarts[i] = indexCount;
        indexCount += scene->nodeFrameCounts[i];
        indicesSize += scene->nodeFrameCounts[i] * 4;
    }
    scene->nodeFrameIndices =
        blDynamicGuardedArray<u32>(L_ResourceAlloc(allocBuffer, indicesSize, __FILE__, __LINE__), indexCount);
    u8* indices = reinterpret_cast<u8*>(scene->nodeFrameIndices.GetData());
    if (scene->nodeFrameIndices.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    for (u32 i = 0; i < header[5]; i++) {
        u32 length = scene->nodeFrameCounts[i] * 4;
        BlMemCpy(indices, data, length);
        data += length;
        indices += length;
    }
    if ((scene->flags & kBl2DSceneFlagCompressedFrames) == 0) {
        size = scene->frameCount * sizeof(bl2DSceneFrame);
        scene->frames = blDynamicGuardedArray<bl2DSceneFrame>(
            L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__), scene->frameCount);
        if (scene->frames.GetData() == nullptr) {
            BlMutableBuffer_Destroy(buffer);
            s_p2DScenePool->Release(resource);
            return nullptr;
        }
        BlMemCpy(scene->frames.GetData(), data, size);
        data += size;
    } else {
        BlMemCpy(&scene->bounds, data, sizeof(scene->bounds));
        data += sizeof(scene->bounds);
        size = scene->frameCount * sizeof(bl2DSceneCompressedFrame);
        scene->compressedFrames = blDynamicGuardedArray<bl2DSceneCompressedFrame>(
            L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__), scene->frameCount);
        if (scene->compressedFrames.GetData() == nullptr) {
            BlMutableBuffer_Destroy(buffer);
            s_p2DScenePool->Release(resource);
            return nullptr;
        }
        BlMemCpy(scene->compressedFrames.GetData(), data, size);
        data += size;
    }
    for (u32 i = 0; i < scene->atlasCount; i++) {
        if (!s_pTextureAtlasPool->CanReserve())
            return nullptr;
        STextureAtlasResource* atlasResource = s_pTextureAtlasPool->Reserve();
        atlasResource->source.file = file;
        atlasResource->source.line = line;
        atlasResource->source.pAllocBuffer = allocBuffer;
        blTextureAtlas* atlas = &atlasResource->atlas;
        atlas->count = *reinterpret_cast<const u32*>(data);
        atlas->capacity = atlas->count + 0x40;
        u32 spritesSize = atlas->count * sizeof(blSprite);
        data += 4;
        atlas->pSprites = static_cast<blSprite*>(
            L_ResourceAlloc(allocBuffer, atlas->capacity * sizeof(blSprite), __FILE__, __LINE__));
        BlMemCpy(atlas->pSprites, data, spritesSize);
        data += spritesSize;
        atlas->pTexture = nullptr;
        if ((scene->flags & kBl2DSceneFlagOwnsAtlases) != 0) {
            if (!s_pTexturePool->CanReserve())
                return nullptr;
            STextureResource* textureResource = s_pTexturePool->Reserve();
            textureResource->source.file = file;
            textureResource->source.line = line;
            textureResource->source.pAllocBuffer = allocBuffer;
            u32 textureSize;
            L_BlResourceMgr_LoadTextureFromData(&textureResource->texture, data, &textureSize, tileBuffer);
            data += textureSize;
            atlas->pTexture = &textureResource->texture;
        }
        scene->pAtlases[i] = atlas;
    }
    u32 tag = *reinterpret_cast<const u32*>(data);
    data += 4;
    if (tag != 0x44324c42)
        return nullptr;
    size = scene->animationCount * sizeof(bl2DSceneAnimation);
    scene->pAnimations = static_cast<bl2DSceneAnimation*>(L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__));
    BlMemCpy(scene->pAnimations, data, size);
    BlMutableBuffer_Destroy(buffer);
    return scene;
}

// 0012eed4: a 'BLTA' v7 file: sprite count, the sprites, then the texture.
blTextureAtlas* BlResourceMgr_LoadTextureAtlasInt(const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    if (!s_pTextureAtlasPool->CanReserve())
        return nullptr;
    STextureAtlasResource* resource = s_pTextureAtlasPool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    blTextureAtlas* atlas = &resource->atlas;
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    if (BlResourceMgr_LoadBlFile(path, 0x41544c42, 7, buffer, nullptr) != kBlErrorSuccess) { // 'BLTA'
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    atlas->count = data[0];
    atlas->capacity = atlas->count + 0x40;
    u32 count = atlas->count;
    atlas->pSprites =
        static_cast<blSprite*>(L_ResourceAlloc(allocBuffer, atlas->capacity * sizeof(blSprite), __FILE__, __LINE__));
    BlMemCpy(atlas->pSprites, data + 1, count * sizeof(blSprite));
    if (!s_pTexturePool->CanReserve())
        return nullptr;
    STextureResource* textureResource = s_pTexturePool->Reserve();
    textureResource->source.file = file;
    textureResource->source.line = line;
    textureResource->source.pAllocBuffer = allocBuffer;
    L_BlResourceMgr_LoadTextureFromData(&textureResource->texture,
        reinterpret_cast<const u8*>(data + 1) + count * sizeof(blSprite), nullptr, tileBuffer);
    atlas->pTexture = &textureResource->texture;
    BlMutableBuffer_Destroy(buffer);
    return atlas;
}

// 0012f08c: the same as BlResourceMgr_LoadTextureAtlasInt; dims, format and the count are not used.
blTextureAtlas* BlResourceMgr_LoadDynamicTextureAtlasInt(const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const blUIntPoint2& dims, blPixelFormat format,
    u32 capacity, const char* file, u32 line)
{
    return BlResourceMgr_LoadTextureAtlasInt(path, staticBuffer, tileBuffer, allocBuffer, file, line);
}

// 0012f244: reloads the texture only.
blTextureAtlas* BlResourceMgr_ReloadTextureAtlasInt(const blTextureAtlas* atlas, const char* path,
    blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer, const char* file, u32 line)
{
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    if (BlResourceMgr_LoadBlFile(path, 0x41544c42, 7, buffer, nullptr) != kBlErrorSuccess) {
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    const u8* data = BlMutableBuffer_GetData(buffer);
    u32 count = atlas->count;
    if (atlas->pTexture->permanentSlot == -1)
        glDeleteTextures(1, &atlas->pTexture->glName);
    else
        s_permanentTextureSlots[atlas->pTexture->permanentSlot].inUse = 0;
    L_BlResourceMgr_LoadTextureFromData(atlas->pTexture, data + count * sizeof(blSprite) + 4, nullptr, tileBuffer);
    BlMutableBuffer_Destroy(buffer);
    return const_cast<blTextureAtlas*>(atlas);
}

// 0012f328: an empty atlas with room for capacity sprites on a blank texture.
blTextureAtlas* BlResourceMgr_CreateDynamicTextureAtlasInt(const blUIntPoint2& dims, blPixelFormat format,
    u32 capacity, blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    if (!s_pTextureAtlasPool->CanReserve())
        return nullptr;
    STextureAtlasResource* resource = s_pTextureAtlasPool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    blTextureAtlas* atlas = &resource->atlas;
    atlas->capacity = capacity;
    atlas->count = 0;
    atlas->pSprites =
        static_cast<blSprite*>(L_ResourceAlloc(allocBuffer, atlas->capacity * sizeof(blSprite), __FILE__, __LINE__));
    if (!s_pTexturePool->CanReserve())
        return nullptr;
    STextureResource* textureResource = s_pTexturePool->Reserve();
    textureResource->source.file = file;
    textureResource->source.line = line;
    textureResource->source.pAllocBuffer = allocBuffer;
    L_BlResourceMgr_CreateBlankTexture(&textureResource->texture, dims.x, dims.y, format);
    atlas->pTexture = &textureResource->texture;
    return atlas;
}

// 0012f438: empties the atlas and makes its texture again (the old gl name is not deleted).
blTextureAtlas* BlResourceMgr_RecreateDynamicTextureAtlasInt(blTextureAtlas* atlas, const blUIntPoint2& dims,
    blPixelFormat format, const char* file, u32 line)
{
    atlas->count = 0;
    L_BlResourceMgr_CreateBlankTexture(atlas->pTexture, dims.x, dims.y, format);
    return atlas;
}

// 0012f464
void BlResourceMgr_UnloadTextureAtlas(const blTextureAtlas* atlas)
{
    STextureAtlasResource* resource = reinterpret_cast<STextureAtlasResource*>(
        reinterpret_cast<u8*>(const_cast<blTextureAtlas*>(atlas)) - offsetof(STextureAtlasResource, atlas));
    if (resource->source.pAllocBuffer == nullptr) {
        if (atlas->pSprites != nullptr)
            free(atlas->pSprites);
    } else {
        BlStaticBuffer_Release(resource->source.pAllocBuffer, reinterpret_cast<u8*>(atlas->pSprites));
    }
    BlResourceMgr_UnloadTexture(atlas->pTexture);
    s_pTextureAtlasPool->Release(resource);
}

// 0038e440
static const blUIntPoint2 s_zeroPoint = {0, 0};

// the arrays an Ex loader allocated so far, released in order when it fails.
struct SSceneExArrays {
    void* blocks[6]; // animation frames, values, lengths, starts, frame indices, frames
    u32 count;
    int keepValues;  // version 0x13 never releases the values array
};

static void L_ReleaseSceneExArrays(const SSceneExArrays& arrays, blStaticBuffer* allocBuffer)
{
    if (allocBuffer == nullptr) {
        for (u32 i = 0; i < arrays.count; i++) {
            if ((i != 1 || arrays.keepValues == 0) && arrays.blocks[i] != nullptr)
                free(arrays.blocks[i]);
        }
    } else {
        for (u32 i = 0; i < arrays.count; i++) {
            if (i != 1 || arrays.keepValues == 0)
                BlStaticBuffer_Release(allocBuffer, static_cast<u8*>(arrays.blocks[i]));
        }
    }
}

// skips a set of sprite records with no pixels (type 2 records carry a sprite after them).
static const u8* L_SkipSpriteRecords(const u8* data, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        const blSpriteRecord* record = reinterpret_cast<const blSpriteRecord*>(data);
        data += sizeof(blSpriteRecord);
        if (record->type == 2)
            data += sizeof(blSprite);
    }
    return data;
}

// a type 2 record: its sprite goes in with the pixels after it, then a 3x3 white block at 0x7fd, 0x7fd.
static const u8* L_AddWhiteBlockSprite(blTextureAtlas* atlas, const u8* data, const blUIntPoint2& size)
{
    // port: the original's 9 byte block is read as 16-bit pixels (18 bytes); sized for 4 bytes a pixel, all white.
    u8 white[9 * 4];
    const blSprite* sprite = reinterpret_cast<const blSprite*>(data + sizeof(blSpriteRecord));
    const u8* pixels = data + sizeof(blSpriteRecord) + sizeof(blSprite);
    BlTextureAtlas_AddSprite(atlas, *sprite, size, pixels, 0.0f, 0, 0, s_zeroPoint);
    blUIntPoint2 position = {0x7fd, 0x7fd};
    blUIntPoint2 blockSize = {3, 3};
    for (u32 i = 0; i < sizeof(white); i++)
        white[i] = 0xff;
    BlTexture_ReplacePixels(atlas->pTexture, position, blockSize, white);
    return pixels;
}

static bool L_IsSkippedSprite(u32 id, u32 skipCount, const u32* skipIds)
{
    for (u32 i = 0; i < skipCount; i++) {
        if (id == skipIds[i])
            return true;
    }
    return false;
}

// the body of both Ex loaders (the original repeats it): a 'BL2D' scene whose sprites are added to the given atlas
// (or the batch loader's) instead of atlases of its own. skipIds get empty sprites. flag 0x10 scenes keep each
// sprite's pixels in bl2d_<w>_<h>_<n>.blsp or the batch loader; version 0x15 flag 0x40 scenes hold two record sets,
// the second for device type 7. on failure the atlas goes back to its old sprite count.
static bl2DScene* L_BlResourceMgr_Read2DSceneEx(const char* path, u32 version, blTextureAtlas* atlasIn, void* batch,
    blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, u32 skipCount,
    u32* skipIds, f32 scale, u32 flags, const char* file, u32 line)
{
    SSceneExArrays arrays;
    arrays.count = 0;
    arrays.keepValues = version == 0x13;
    S2DSceneResource* resource = s_p2DScenePool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    bl2DScene* scene = &resource->scene;
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    if (BlResourceMgr_LoadBlFile(path, 0x44324c42, version, buffer, nullptr) != kBlErrorSuccess) {
        BlMutableBuffer_Destroy(buffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    const u32* header = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u8* data = reinterpret_cast<const u8*>(header + 12);
    scene->width = header[1];
    scene->height = header[2];
    scene->unknown30 = header[3];
    scene->nodeCount = header[5];
    scene->unknown44 = header[6];
    scene->atlasCount = header[7];
    scene->animationCount = header[8];
    scene->frameCount = header[4];
    scene->flags = header[0] & ~kBl2DSceneFlagOwnsAtlases;
    scene->unknown4 = header[9];
    scene->unknown8 = header[10];
    scene->spriteBase = 0;
    scene->scale = 1.0f;
    scene->unknown48 = header[11];

    // each step: allocate, record it, and on a null block release what is recorded so far.
    u32 size = header[5] * sizeof(bl2DSceneFrame);
    void* block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
    BlMemZero(block, size);
    scene->nodeFrames = blDynamicGuardedArray<bl2DSceneFrame>(block, header[5]);
    arrays.blocks[arrays.count++] = block;
    if (scene->nodeFrames.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        L_ReleaseSceneExArrays(arrays, allocBuffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    size = header[5] * 4;
    block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
    scene->nodeStartFrames = blDynamicGuardedArray<u32>(block, header[5]);
    arrays.blocks[arrays.count++] = block;
    if (scene->nodeStartFrames.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        if (version != 0x13)
            L_ReleaseSceneExArrays(arrays, allocBuffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    if (version == 0x13) {
        BlMemZero(block, size);
    } else {
        BlMemCpy(block, data, size);
        data += size;
    }
    block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
    scene->nodeFrameCounts = blDynamicGuardedArray<u32>(block, header[5]);
    arrays.blocks[arrays.count++] = block;
    if (scene->nodeFrameCounts.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        L_ReleaseSceneExArrays(arrays, allocBuffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    BlMemCpy(block, data, size);
    data += size;
    block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
    scene->nodeIndexStarts = blDynamicGuardedArray<u32>(block, header[5]);
    arrays.blocks[arrays.count++] = block;
    if (scene->nodeIndexStarts.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        L_ReleaseSceneExArrays(arrays, allocBuffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    u32 indicesSize = 0;
    u32 indexCount = 0;
    for (u32 i = 0; i < header[5]; i++) {
        scene->nodeIndexStarts[i] = indexCount;
        indexCount += scene->nodeFrameCounts[i];
        indicesSize += scene->nodeFrameCounts[i] * 4;
    }
    block = L_ResourceAlloc(allocBuffer, indicesSize, __FILE__, __LINE__);
    scene->nodeFrameIndices = blDynamicGuardedArray<u32>(block, indexCount);
    arrays.blocks[arrays.count++] = block;
    u8* indices = reinterpret_cast<u8*>(scene->nodeFrameIndices.GetData());
    if (scene->nodeFrameIndices.GetData() == nullptr) {
        BlMutableBuffer_Destroy(buffer);
        L_ReleaseSceneExArrays(arrays, allocBuffer);
        s_p2DScenePool->Release(resource);
        return nullptr;
    }
    for (u32 i = 0; i < header[5]; i++) {
        u32 length = scene->nodeFrameCounts[i] * 4;
        BlMemCpy(indices, data, length);
        data += length;
        indices += length;
    }
    if ((scene->flags & kBl2DSceneFlagCompressedFrames) == 0) {
        size = scene->frameCount * sizeof(bl2DSceneFrame);
        block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
        scene->frames = blDynamicGuardedArray<bl2DSceneFrame>(block, scene->frameCount);
        arrays.blocks[arrays.count++] = block;
        if (scene->frames.GetData() == nullptr) {
            BlMutableBuffer_Destroy(buffer);
            L_ReleaseSceneExArrays(arrays, allocBuffer);
            s_p2DScenePool->Release(resource);
            return nullptr;
        }
        BlMemCpy(block, data, size);
        data += size;
    } else {
        BlMemCpy(&scene->bounds, data, sizeof(scene->bounds));
        size = scene->frameCount * sizeof(bl2DSceneCompressedFrame);
        block = L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__);
        scene->compressedFrames = blDynamicGuardedArray<bl2DSceneCompressedFrame>(block, scene->frameCount);
        arrays.blocks[arrays.count++] = block;
        if (scene->compressedFrames.GetData() == nullptr) {
            BlMutableBuffer_Destroy(buffer);
            L_ReleaseSceneExArrays(arrays, allocBuffer);
            s_p2DScenePool->Release(resource);
            return nullptr;
        }
        BlMemCpy(block, data + sizeof(scene->bounds), size);
        data += sizeof(scene->bounds) + size;
    }

    u32 spriteCount = *reinterpret_cast<const u32*>(data);
    scene->atlasCount = 1;
    scene->pAtlases[0] = atlasIn;
    if (batch != nullptr)
        scene->pAtlases[0] = BlBatch2DLoader_GetTextureAtlas(batch);
    data += 4;
    blTextureAtlas* atlas = scene->pAtlases[0];
    scene->spriteBase = atlas->count;
    bool failed = false;
    if ((scene->flags & kBl2DSceneFlagExternalPixels) == 0) {
        for (u32 i = 0; i < spriteCount && !failed; i++) {
            const blSpriteRecord* record = reinterpret_cast<const blSpriteRecord*>(data);
            const u8* next = data + sizeof(blSpriteRecord);
            blSprite sprite;
            sprite.id = record->id;
            sprite.type = record->type;
            sprite.size = record->size;
            sprite.unknown8 = record->unknown10;
            blUIntPoint2 dims = {record->width, record->height};
            BlMemCpy(sprite.verts, record->unknown28, sizeof(sprite.verts));
            BlMemZero(sprite.uvs, sizeof(sprite.uvs));
            if (L_IsSkippedSprite(sprite.id, skipCount, skipIds)) {
                if (BlTextureAtlas_AddEmptySprite(scene->pAtlases[0]) != kBlErrorSuccess)
                    failed = true;
                else
                    next += BlCalcPixelBufferSz(scene->pAtlases[0]->pTexture->format, dims.x, dims.y);
            } else if (sprite.type == 0) {
                f32 spriteScale = scale;
                if ((record->flags & 2) != 0)
                    spriteScale = scale + 1.0f;
                blUIntPoint2 spriteSize = dims;
                if ((flags & 2) != 0) {
                    spriteSize.x = 0;
                    spriteSize.y = 0;
                }
                if (BlTextureAtlas_AddSprite(scene->pAtlases[0], sprite, spriteSize, next, spriteScale, flags & 1,
                        record->flags & 1, s_zeroPoint) == nullptr)
                    failed = true;
                else
                    next += BlCalcPixelBufferSz(scene->pAtlases[0]->pTexture->format, dims.x, dims.y);
            } else if (sprite.type == 2) {
                next = L_AddWhiteBlockSprite(scene->pAtlases[0], data, dims);
            }
            data = next;
        }
    } else {
        if (version != 0x13 && (scene->flags & kBl2DSceneFlagTwoSpriteSets) != 0 && BlGetDeviceType() == 7)
            data = L_SkipSpriteRecords(data, spriteCount);
        for (u32 i = 0; i < spriteCount && !failed; i++) {
            const blSpriteRecord* record = reinterpret_cast<const blSpriteRecord*>(data);
            const u8* next = data + sizeof(blSpriteRecord);
            if (L_IsSkippedSprite(record->id, skipCount, skipIds)) {
                if (BlTextureAtlas_AddEmptySprite(scene->pAtlases[0]) != kBlErrorSuccess)
                    failed = true;
            } else {
                blUIntPoint2 dims = {record->width, record->height};
                if (record->type == 0 && batch == nullptr) {
                    char name[516];
                    BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "bl2d_%u_%u_%u.blsp", record->width,
                        record->height, record->unknown10);
                    blLoadedSprite* loaded = BlResourceMgr_LoadSpriteInt(name,
                        scene->pAtlases[0]->pTexture->format, tileBuffer, nullptr, 0);
                    blSprite sprite;
                    BlMemCpy(sprite.verts, loaded->sprite.verts, sizeof(sprite.verts));
                    BlMemCpy(sprite.uvs, loaded->sprite.uvs, sizeof(sprite.uvs));
                    sprite.id = record->id;
                    sprite.type = record->type;
                    sprite.size = record->size;
                    sprite.unknown8 = record->unknown10;
                    u32 loadedFlags = loaded->flags;
                    f32 spriteScale = scale;
                    if ((loaded->flags & 2) != 0)
                        spriteScale = scale + 1.0f;
                    blUIntPoint2 spriteSize = dims;
                    if ((flags & 2) != 0) {
                        spriteSize.x = 0;
                        spriteSize.y = 0;
                    }
                    blSprite* added = BlTextureAtlas_AddSprite(scene->pAtlases[0], sprite, spriteSize,
                        loaded->pPixels, spriteScale, flags & 1, loadedFlags & 1, s_zeroPoint);
                    BlResourceMgr_UnloadSprite(loaded);
                    if (added == nullptr)
                        failed = true;
                } else if (record->type == 0 && batch != nullptr) {
                    blSprite* added;
                    u32 index = BlBatch2DLoader_GetLoadedSpriteAtlasIndex(batch, record->width, record->height,
                        record->unknown10);
                    if (index == 0xffffffff)
                        added = BlBatch2DLoader_LoadSpriteEntry(batch, tileBuffer, allocBuffer, record->width,
                            record->height, record->unknown10, record->size, record->id, scale);
                    else
                        added = BlTextureAtlas_CloneSprite(scene->pAtlases[0], index, record->id);
                    if (added == nullptr)
                        failed = true;
                } else if (record->type == 2) {
                    next = L_AddWhiteBlockSprite(scene->pAtlases[0], data, dims);
                }
            }
            data = next;
        }
        if (!failed && version != 0x13 && (scene->flags & kBl2DSceneFlagTwoSpriteSets) != 0 &&
            BlGetDeviceType() != 7)
            data = L_SkipSpriteRecords(data, spriteCount);
    }
    if (!failed && *reinterpret_cast<const u32*>(data) == 0x44324c42) {
        size = scene->animationCount * sizeof(bl2DSceneAnimation);
        scene->pAnimations = static_cast<bl2DSceneAnimation*>(L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__));
        BlMemCpy(scene->pAnimations, data + 4, size);
        BlMutableBuffer_Destroy(buffer);
        return scene;
    }
    scene->pAtlases[0]->count = scene->spriteBase;
    BlMutableBuffer_Destroy(buffer);
    L_ReleaseSceneExArrays(arrays, allocBuffer);
    s_p2DScenePool->Release(resource);
    return nullptr;
}

// 0012aac8: a version 0x13 'BL2D' file into the given atlas.
static bl2DScene* L_BlResourceMgr_Load2DSceneExIntV1(const char* path, blTextureAtlas* atlas, void* batch,
    blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, u32 skipCount,
    u32* skipIds, f32 scale, u32 flags, const char* file, u32 line)
{
    if (!s_p2DScenePool->CanReserve())
        return nullptr;
    return L_BlResourceMgr_Read2DSceneEx(path, 0x13, atlas, batch, staticBuffer, tileBuffer, allocBuffer, skipCount,
        skipIds, scale, flags, file, line);
}

// 0012c9d4: version 0x15, or 0x13 through the V1 loader.
bl2DScene* BlResourceMgr_Load2DSceneExInt(const char* path, blTextureAtlas* atlas, void* batch,
    blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, u32 skipCount,
    u32* skipIds, f32 scale, u32 flags, const char* file, u32 line)
{
    blBlFileHeader header;
    if (!s_p2DScenePool->CanReserve())
        return nullptr;
    BlResourceMgr_LoadBlFile(path, 0xffffffff, 0xffffffff, nullptr, &header);
    if (header.magic == 0x44324c42 && header.version == 0x13)
        return L_BlResourceMgr_Load2DSceneExIntV1(path, atlas, batch, staticBuffer, tileBuffer, allocBuffer,
            skipCount, skipIds, scale, flags, file, line);
    return L_BlResourceMgr_Read2DSceneEx(path, 0x15, atlas, batch, staticBuffer, tileBuffer, allocBuffer, skipCount,
        skipIds, scale, flags, file, line);
}

// 001296d8: a version 0x13 'BL2D' file.
bl2DScene* BlResourceMgr_Load2DSceneIntV1(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    if (!s_p2DScenePool->CanReserve())
        return nullptr;
    return L_BlResourceMgr_Read2DScene(path, 0x13, staticBuffer, tileBuffer, allocBuffer, file, line);
}

// 00129f84: version 0x15, or 0x13 through the V1 loader.
bl2DScene* BlResourceMgr_Load2DSceneInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    blBlFileHeader header;
    if (!s_p2DScenePool->CanReserve())
        return nullptr;
    BlResourceMgr_LoadBlFile(path, 0xffffffff, 0xffffffff, nullptr, &header);
    if (header.magic == 0x44324c42 && header.version == 0x13)
        return BlResourceMgr_Load2DSceneIntV1(path, staticBuffer, tileBuffer, allocBuffer, file, line);
    return L_BlResourceMgr_Read2DScene(path, 0x15, staticBuffer, tileBuffer, allocBuffer, file, line);
}

// 0012a8c0: reloads the atlas textures only. the skip always counts two per animation arrays (one too many for a
// 0x13 file) and plain frames, and the sprites are skipped, not read again, as in the original.
bl2DScene* BlResourceMgr_Reload2DSceneInt(bl2DScene* scene, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, 0x44324c42, 0x15, buffer, nullptr);
    if (error != kBlErrorSuccess)
        error = BlResourceMgr_LoadBlFile(path, 0x44324c42, 0x13, buffer, nullptr);
    if (error != kBlErrorSuccess) {
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    const u8* header = BlMutableBuffer_GetData(buffer);
    u32 nodeCount = *reinterpret_cast<const u32*>(header + 0x14);
    const u8* data = header + 0x30 + nodeCount * 4 + nodeCount * 4;
    for (u32 i = 0; i < *reinterpret_cast<const u32*>(header + 0x14); i++)
        data += scene->nodeFrameCounts[i] * 4;
    data += scene->frameCount * sizeof(bl2DSceneFrame);
    for (u32 i = 0; i < scene->atlasCount; i++) {
        blTextureAtlas* atlas = scene->pAtlases[i];
        if (atlas->pTexture->permanentSlot == -1)
            glDeleteTextures(1, &atlas->pTexture->glName);
        else
            s_permanentTextureSlots[atlas->pTexture->permanentSlot].inUse = 0;
        atlas->count = *reinterpret_cast<const u32*>(data);
        atlas->capacity = atlas->count + 0x40;
        data += 4 + atlas->count * sizeof(blSprite);
        if ((scene->flags & kBl2DSceneFlagOwnsAtlases) != 0) {
            u32 textureSize;
            L_BlResourceMgr_LoadTextureFromData(atlas->pTexture, data, &textureSize, tileBuffer);
            data += textureSize;
        }
    }
    u32 tag = *reinterpret_cast<const u32*>(data);
    BlMutableBuffer_Destroy(buffer);
    if (tag != 0x44324c42)
        return nullptr;
    return scene;
}

// 0012ec58: freeArrays 0 leaves the arrays (a scene whose memory went with its static buffer).
void BlResourceMgr_Unload2DScene(bl2DScene* scene, int freeArrays)
{
    S2DSceneResource* resource =
        reinterpret_cast<S2DSceneResource*>(reinterpret_cast<u8*>(scene) - offsetof(S2DSceneResource, scene));
    if (freeArrays != 0) {
        blStaticBuffer* allocBuffer = resource->source.pAllocBuffer;
        if (allocBuffer == nullptr) {
            if (scene->pAnimations != nullptr)
                free(scene->pAnimations);
            if ((scene->flags & kBl2DSceneFlagCompressedFrames) == 0) {
                if (scene->frames.GetData() != nullptr)
                    free(scene->frames.GetData());
            } else {
                if (scene->compressedFrames.GetData() != nullptr)
                    free(scene->compressedFrames.GetData());
            }
            if (scene->nodeFrameIndices.GetData() != nullptr)
                free(scene->nodeFrameIndices.GetData());
            if (scene->nodeIndexStarts.GetData() != nullptr)
                free(scene->nodeIndexStarts.GetData());
            if (scene->nodeStartFrames.GetData() != nullptr)
                free(scene->nodeStartFrames.GetData());
            if (scene->nodeFrameCounts.GetData() != nullptr)
                free(scene->nodeFrameCounts.GetData());
            if (scene->nodeFrames.GetData() != nullptr)
                free(scene->nodeFrames.GetData());
        } else {
            BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->pAnimations));
            if ((scene->flags & kBl2DSceneFlagCompressedFrames) == 0)
                BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->frames.GetData()));
            else
                BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->compressedFrames.GetData()));
            BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->nodeFrameIndices.GetData()));
            BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->nodeIndexStarts.GetData()));
            BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->nodeStartFrames.GetData()));
            BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->nodeFrameCounts.GetData()));
            BlStaticBuffer_Release(allocBuffer, reinterpret_cast<u8*>(scene->nodeFrames.GetData()));
        }
    }
    if ((scene->flags & kBl2DSceneFlagOwnsAtlases) != 0) {
        for (u32 i = 0; i < scene->atlasCount; i++)
            BlResourceMgr_UnloadTextureAtlas(scene->pAtlases[i]);
    }
    s_p2DScenePool->Release(resource);
}

// 0012f4c0: grows the level list by one level of empty slots.
static void L_AddLookupLevel(blTTFont* font)
{
    blGlyphLookup** levels =
        static_cast<blGlyphLookup**>(malloc((font->lookupLevelCount + 1) * sizeof(blGlyphLookup*)));
    if (font->lookupLevelCount != 0) {
        memcpy(levels, font->ppLookups, font->lookupLevelCount * sizeof(blGlyphLookup*));
        if (font->ppLookups != nullptr)
            free(font->ppLookups);
    }
    font->ppLookups = levels;
    font->ppLookups[font->lookupLevelCount] = static_cast<blGlyphLookup*>(malloc(256 * sizeof(blGlyphLookup)));
    for (u32 i = 0; i < 256; i++)
        font->ppLookups[font->lookupLevelCount][i].code = 0xffffffff;
    font->lookupLevelCount++;
}

// 0012f56c: a 'BLFN' v2 file: glyph count, 12 header words, the glyphs, then the texture. a glyph goes into every
// level whose slot is empty (the loop does not stop at the first), a new level only when none is.
static blErrorCode L_LoadBMFont(blTTFont* font, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, 0x4e464c42, 2, buffer, nullptr); // 'BLFN'
    if (error != kBlErrorSuccess) {
        BlMutableBuffer_Destroy(buffer);
        return error;
    }
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    BlMutableBuffer_GetSize(buffer);
    font->glyphCount = data[0];
    font->unknown18 = data[11];
    font->unknown14 = data[12];
    u32 count = font->glyphCount;
    u32 size = count * sizeof(blGlyph);
    font->pGlyphs = static_cast<blGlyph*>(L_ResourceAlloc(allocBuffer, size, __FILE__, __LINE__));
    memcpy(font->pGlyphs, data + 13, size);
    for (u32 i = 0; i < font->glyphCount; i++) {
        u32 slot = font->pGlyphs[i].code & 0xff;
        bool placed = false;
        for (u32 level = 0; level < font->lookupLevelCount; level++) {
            if (font->ppLookups[level][slot].code == 0xffffffff) {
                font->ppLookups[level][slot].code = font->pGlyphs[i].code;
                font->ppLookups[level][slot].glyph = i;
                placed = true;
            }
        }
        if (!placed) {
            L_AddLookupLevel(font);
            font->ppLookups[font->lookupLevelCount - 1][slot].code = font->pGlyphs[i].code;
            font->ppLookups[font->lookupLevelCount - 1][slot].glyph = i;
        }
    }
    if (!s_pTexturePool->CanReserve())
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    STextureResource* textureResource = s_pTexturePool->Reserve();
    textureResource->source.file = file;
    textureResource->source.line = line;
    textureResource->source.pAllocBuffer = allocBuffer;
    font->pTexture = &textureResource->texture;
    L_BlResourceMgr_LoadTextureFromData(font->pTexture, reinterpret_cast<const u8*>(data + 13 + count * 8), nullptr,
        tileBuffer);
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 0012f800
blTTFont* BlResourceMgr_LoadTTFontInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    if (!s_pTTFontPool->CanReserve())
        return nullptr;
    STTFontResource* resource = s_pTTFontPool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    blTTFont* font = &resource->font;
    font->lookupLevelCount = 0;
    if (L_LoadBMFont(font, path, staticBuffer, tileBuffer, allocBuffer, file, line) != kBlErrorSuccess) {
        s_pTTFontPool->Release(resource);
        return nullptr;
    }
    font->magic = 0x22b;
    return font;
}

// frees the lookup levels and glyphs with free() even when the glyphs came from an alloc buffer, as in the original.
static void L_FreeFont(const blTTFont* font)
{
    for (u32 i = 0; i < font->lookupLevelCount; i++) {
        if (font->ppLookups[i] != nullptr)
            free(font->ppLookups[i]);
    }
    if (font->ppLookups != nullptr)
        free(font->ppLookups);
    if (font->pGlyphs != nullptr)
        free(font->pGlyphs);
    BlResourceMgr_UnloadTexture(font->pTexture);
}

// 0012f8ac
blTTFont* BlResourceMgr_ReloadTTFontInt(const blTTFont* font, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    blTTFont* target = const_cast<blTTFont*>(font);
    L_FreeFont(target);
    target->lookupLevelCount = 0;
    if (L_LoadBMFont(target, path, staticBuffer, tileBuffer, allocBuffer, file, line) != kBlErrorSuccess)
        return nullptr;
    return target;
}

// 0012f960
void BlResourceMgr_UnloadTTFont(const blTTFont* font)
{
    L_FreeFont(font);
    s_pTTFontPool->Release(reinterpret_cast<STTFontResource*>(
        reinterpret_cast<u8*>(const_cast<blTTFont*>(font)) - offsetof(STTFontResource, font)));
}

// 00130190: a 'BLSP' v5 file in the asked format. the pixels stay in the load buffer until the unload.
blLoadedSprite* BlResourceMgr_LoadSpriteInt(const char* path, blPixelFormat format, blStaticBuffer* staticBuffer,
    const char* file, u32 line)
{
    if (!s_pSpritePool->CanReserve()) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    SSpriteResource* resource = s_pSpritePool->Reserve();
    resource->file = file;
    resource->line = line;
    resource->pBuffer = buffer;
    if (BlResourceMgr_LoadBlFile(path, 0x50534c42, 5, buffer, nullptr) != kBlErrorSuccess) { // 'BLSP'
        BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
        s_pSpritePool->Release(resource);
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    if (data[5] != static_cast<u32>(format)) {
        BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
        s_pSpritePool->Release(resource);
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    blLoadedSprite* sprite = &resource->sprite;
    const blSpriteRecord* record = reinterpret_cast<const blSpriteRecord*>(data);
    sprite->flags = record->flags;
    sprite->sprite.id = record->id;
    sprite->sprite.type = record->type;
    sprite->sprite.unknown8 = record->unknown10;
    sprite->sprite.size = record->size;
    BlMemCpy(sprite->sprite.verts, record->unknown28, sizeof(sprite->sprite.verts));
    BlMemZero(sprite->sprite.uvs, sizeof(sprite->sprite.uvs));
    sprite->width = data[8];
    sprite->height = data[9];
    sprite->format = format;
    BlCalcPixelBufferSz(format, sprite->width, sprite->height);
    sprite->pPixels = reinterpret_cast<const u8*>(data + 19);
    return sprite;
}

static SSpriteResource* L_GetSpriteResource(const blLoadedSprite* sprite)
{
    return reinterpret_cast<SSpriteResource*>(
        reinterpret_cast<u8*>(const_cast<blLoadedSprite*>(sprite)) - offsetof(SSpriteResource, sprite));
}

// 00130380
void BlResourceMgr_UnloadSprite(const blLoadedSprite* sprite)
{
    BlMutableBuffer_Destroy(L_GetSpriteResource(sprite)->pBuffer);
    s_pSpritePool->Release(L_GetSpriteResource(sprite));
}

// 001303b0
u32 BlResourceMgr_GetNum2DScenes()
{
    return s_p2DScenePool->GetNumItems();
}

// 001303c8: newest first.
bl2DScene* BlResourceMgr_Get2DScene(u32 index)
{
    S2DSceneResource* resource = nullptr;
    u32 i = 0;
    while (s_p2DScenePool->IterationHasNext(resource)) {
        resource = s_p2DScenePool->IterationNext(resource);
        if (index == i)
            return &resource->scene;
        i++;
    }
    return nullptr;
}

// 0013042c: a 'BLB2' v3 (or v2) file for the given atlas. flag 1 files hold a half size sprite set first, used
// unless the device type is 7.
void* BlResourceMgr_LoadBatch2DLoaderInt(const char* path, blTextureAtlas* atlas, blStaticBuffer* staticBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line)
{
    if (!s_pBatch2DLoaderPool->CanReserve()) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    SBatch2DLoaderResource* resource = s_pBatch2DLoaderPool->Reserve();
    resource->source.file = file;
    resource->source.line = line;
    resource->source.pAllocBuffer = allocBuffer;
    void* buffer = BlMutableBuffer_Create(
        staticBuffer != nullptr ? BlStaticBuffer_GetMaxPossibleAlloc(staticBuffer) : 0, staticBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, 0x32424c42, 3, buffer, nullptr); // 'BLB2'
    if (error != kBlErrorSuccess)
        error = BlResourceMgr_LoadBlFile(path, 0x32424c42, 2, buffer, nullptr);
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
        s_pBatch2DLoaderPool->Release(resource);
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    blBatch2DSpriteEntry* entries = reinterpret_cast<blBatch2DSpriteEntry*>(data + 5);
    u32 width = data[1];
    u32 height = data[2];
    bool half = (data[0] & 1) != 0 && BlGetDeviceType() != 7;
    if (half) {
        width >>= 1;
        height >>= 1;
    }
    if (atlas->pTexture->width != width || atlas->pTexture->height != height) {
        BlDebug_PushError(kBlErrorBadData, __FILE__, __LINE__, false);
        s_pBatch2DLoaderPool->Release(resource);
        BlMutableBuffer_Destroy(buffer);
        return nullptr;
    }
    blBatch2DSpriteEntry* halfSprites = nullptr;
    blBatch2DSpriteEntry* sprites = entries;
    if ((data[0] & 1) != 0) {
        sprites = entries + data[3];
        halfSprites = entries;
    }
    u32 count = data[3];
    blBatch2DSceneEntry* scenes = reinterpret_cast<blBatch2DSceneEntry*>(sprites + count);
    half = (data[0] & 1) != 0 && BlGetDeviceType() != 7;
    if (half)
        resource->pLoader = BlBatch2DLoader_Create(allocBuffer, atlas, halfSprites, data[3], scenes, data[4]);
    else
        resource->pLoader = BlBatch2DLoader_Create(allocBuffer, atlas, sprites, data[3], scenes, data[4]);
    BlMutableBuffer_Destroy(buffer);
    return resource->pLoader;
}

// 001306c4
void BlResourceMgr_UnloadBatch2DLoader(void* loader)
{
    SBatch2DLoaderResource* found = nullptr;
    SBatch2DLoaderResource* resource = nullptr;
    while (s_pBatch2DLoaderPool->IterationHasNext(resource)) {
        resource = s_pBatch2DLoaderPool->IterationNext(resource);
        if (resource->pLoader == loader) {
            found = resource;
            break;
        }
    }
    if (found == nullptr) {
        BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
        return;
    }
    BlBatch2DLoader_Destroy(loader);
    s_pBatch2DLoaderPool->Release(found);
}

// 00130760: copies a pack entry out to destPath in 16 KB blocks.
static blErrorCode L_BlResourceMgr_CopyFileFromPack(blPackFile* pack, const char* name, const char* destPath)
{
    u8 block[0x4000];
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
    void* source = pack->pFile;
    BlFile_Seek(source, pack->pEntries[index].offset);
    u32 left = pack->pEntries[index].size;
    void* dest = BlFile_Open(destPath, kBlFileOpenWrite);
    if (dest == nullptr)
        return BlDebug_PushError(kBlErrorFileNotFound, __FILE__, __LINE__, false);
    while (left != 0) {
        if (left <= 0x4000) {
            BlFile_Read(source, block, left);
            BlFile_Write(dest, block, left);
            left = 0;
        } else {
            BlFile_Read(source, block, 0x4000);
            BlFile_Write(dest, block, 0x4000);
            left -= 0x4000;
        }
    }
    BlFile_Close(dest);
    return kBlErrorSuccess;
}

// 001308ec: the oldest pack holding the file (the search runs on down to pack 0).
blErrorCode BlResourceMgr_CopyFromFileFromPack(const char* name, const char* destPath)
{
    int found = -1;
    for (int i = s_packFileCount - 1; i >= 0; i--) {
        if (BlFileMgr_FileIsInPack(&s_packFiles[i], name))
            found = i;
    }
    if (found == -1 || L_BlResourceMgr_CopyFileFromPack(&s_packFiles[found], name, destPath) != kBlErrorSuccess)
        return kBlErrorFileNotFound;
    return kBlErrorSuccess;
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
