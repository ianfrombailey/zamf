// resource manager: pack files (.blpk), scenes, textures.
#pragma once

#include "bl.h"

struct blPackFile;
struct blBlFileHeader;
struct blStaticBuffer;
class bl2DScene;
class blMaterial;
class blTTFont;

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
void BlResourceMgr_Unload2DScene(bl2DScene* scene, int a);
void BlResourceMgr_UnloadTTFont(const blTTFont* font);
blPackFile* BlResourceMgr_GetPackFile(u32 index);
int BlResourceMgr_GetFilePackIndex(blPackFile* pack, u32 nameHash);
bool BlFileMgr_FileIsInPack(blPackFile* pack, const char* name);
blTexture* BlResourceMgr_LoadTextureInt(const char* path, blStaticBuffer* staticBuffer, blStaticBuffer* tileBuffer,
    const char* file, u32 line);
blErrorCode BlResourceMgr_LoadBlFile(const char* path, u32 magic, u32 version, void* buffer, blBlFileHeader* header);
blErrorCode BlResourceMgr_GetFileMd5(const char* name, char* md5);
bool BlResourceMgr_BlFileExists(const char* name);
