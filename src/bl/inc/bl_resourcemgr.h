// resource manager: pack files (.blpk), scenes, textures.
#pragma once

#include "bl.h"
#include "bl_textureatlas.h"

struct blPackFile;
struct blBlFileHeader;
struct blStaticBuffer;
class bl2DScene;
class blMaterial;
class blTTFont;
struct blTextureAtlas;

// a sprite file kept in its load buffer. ARM size 0x68.
struct blLoadedSprite {
    blSprite sprite;       // 0x00
    const u8* pPixels;     // 0x54: in the load buffer
    u32 width;             // 0x58
    u32 height;            // 0x5c
    blPixelFormat format;  // 0x60
    u32 flags;             // 0x64
};
CHECK_SIZE(blLoadedSprite, 0x68);

// a loaded texture. ARM size 0x14.
struct blTexture {
    int permanentSlot;    // 0x00: -1 when the texture owns its gl name
    u32 width;            // 0x04
    u32 height;           // 0x08
    blPixelFormat format; // 0x0c
    u32 glName;           // 0x10
};

blErrorCode BlResourceMgr_CreatePermanentTextureSlot(u32 width, u32 height, blPixelFormat format);
void BlResourceMgr_DestroyPermanentTextureSlots();
blTexture* BlResourceMgr_CreateBlankTextureInt(u32 width, u32 height, blPixelFormat format, const char* file, u32 line);
void BlResourceMgr_UnloadTexture(const blTexture* texture);

u32 BlResourceMgr_GetNumTextures();
blTexture* BlResourceMgr_GetTextureWithIndex(u32 index);
blTexture* BlResourceMgr_GetTextureWithId(u32 id);
blPackFile* BlResourceMgr_GetLoadedPackFileFromName(u32 nameHash);
bool BlResourceMgr_PackFileIsLoaded(u32 nameHash);
blErrorCode BlResourceMgr_AddPackFile(const char* name, int withMd5, int reopen);
blErrorCode BlResourceMgr_ClosePackFileByName(u32 nameHash);
void BlResourceMgr_CloseAllPackFiles();
blErrorCode BlApp_CreateResourceMgr();
void BlApp_DestroyResourceMgr();
void BlResourceMgr_UnloadMaterial(blMaterial* material);
void BlResourceMgr_Unload2DScene(bl2DScene* scene, int freeArrays);
void BlResourceMgr_UnloadTextureAtlas(const blTextureAtlas* atlas);
blMaterial* BlResourceMgr_LoadMaterialInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* allocBuffer,
    const char* file, u32 line);
blMaterial* BlResourceMgr_ReloadMaterialInt(blMaterial* material, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line);
bl2DScene* BlResourceMgr_Load2DSceneIntV1(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line);
bl2DScene* BlResourceMgr_Load2DSceneInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line);
bl2DScene* BlResourceMgr_Reload2DSceneInt(bl2DScene* scene, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line);
void BlResourceMgr_UnloadTTFont(const blTTFont* font);
blPackFile* BlResourceMgr_GetPackFile(u32 index);
int BlResourceMgr_GetFilePackIndex(blPackFile* pack, u32 nameHash);
bool BlFileMgr_FileIsInPack(blPackFile* pack, const char* name);
blTexture* BlResourceMgr_LoadTextureInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    const char* file, u32 line);
blErrorCode BlResourceMgr_LoadBlFile(const char* path, u32 magic, u32 version, void* buffer, blBlFileHeader* header);
blErrorCode BlResourceMgr_GetFileMd5(const char* name, char* md5);
bool BlResourceMgr_BlFileExists(const char* name);
blTextureAtlas* BlResourceMgr_LoadTextureAtlasInt(const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line);
blTextureAtlas* BlResourceMgr_LoadDynamicTextureAtlasInt(const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const blUIntPoint2& dims, blPixelFormat format,
    u32 capacity, const char* file, u32 line);
blTextureAtlas* BlResourceMgr_ReloadTextureAtlasInt(const blTextureAtlas* atlas, const char* path,
    blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer, const char* file, u32 line);
blTextureAtlas* BlResourceMgr_CreateDynamicTextureAtlasInt(const blUIntPoint2& dims, blPixelFormat format,
    u32 capacity, blStaticBuffer* allocBuffer, const char* file, u32 line);
blTextureAtlas* BlResourceMgr_RecreateDynamicTextureAtlasInt(blTextureAtlas* atlas, const blUIntPoint2& dims,
    blPixelFormat format, const char* file, u32 line);
blTTFont* BlResourceMgr_LoadTTFontInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line);
blTTFont* BlResourceMgr_ReloadTTFontInt(const blTTFont* font, const char* path, blStaticBuffer* staticBuffer,
    blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, const char* file, u32 line);
blLoadedSprite* BlResourceMgr_LoadSpriteInt(const char* path, blPixelFormat format, blStaticBuffer* staticBuffer,
    const char* file, u32 line);
void BlResourceMgr_UnloadSprite(const blLoadedSprite* sprite);
u32 BlResourceMgr_GetNum2DScenes();
bl2DScene* BlResourceMgr_Get2DScene(u32 index);
void* BlResourceMgr_LoadBatch2DLoaderInt(const char* path, blTextureAtlas* atlas, blStaticBuffer* staticBuffer,
    blStaticBuffer* allocBuffer, const char* file, u32 line);
void BlResourceMgr_UnloadBatch2DLoader(void* loader);
blErrorCode BlResourceMgr_CopyFromFileFromPack(const char* name, const char* destPath);
bl2DScene* BlResourceMgr_Load2DSceneExInt(const char* path, blTextureAtlas* atlas, void* batch,
    blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer, u32 skipCount,
    u32* skipIds, f32 scale, u32 flags, const char* file, u32 line);
