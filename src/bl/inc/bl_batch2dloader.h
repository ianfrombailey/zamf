// batch 2d loader (bl_batch2dloader.cpp): sprites and scenes drawn from one atlas, from a 'BLB2' file.
#pragma once

#include "bl.h"

struct blStaticBuffer;
struct blTextureAtlas;
struct blSprite;

// where a sprite goes in the atlas, keyed by its file number. ARM size 0x18.
struct blBatch2DSpriteEntry {
    u32 atlasIndex;        // 0x00: -1 until loaded (the file's word is replaced)
    blUIntPoint2 size;     // 0x04
    u32 key;               // 0x0c
    blUIntPoint2 position; // 0x10: in the atlas texture
};
static_assert(sizeof(blBatch2DSpriteEntry) == 0x18, "blBatch2DSpriteEntry size");

// a scene the loader can place, by key.
struct blBatch2DSceneEntry {
    u32 key; // 0x00
};

void* BlBatch2DLoader_Create(blStaticBuffer* allocBuffer, blTextureAtlas* atlas, const blBatch2DSpriteEntry* sprites,
    u32 spriteCount, const blBatch2DSceneEntry* scenes, u32 sceneCount);
bool BlBatch2DLoader_CanLoadScene(void* loader, u32 key);
int BlBatch2DLoader_Destroy(void* loader);
blTextureAtlas* BlBatch2DLoader_GetTextureAtlas(void* loader);
u32 BlBatch2DLoader_GetLoadedSpriteAtlasIndex(void* loader, u32 width, u32 height, u32 a);
blSprite* BlBatch2DLoader_LoadSpriteEntry(void* loader, blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer,
    u32 width, u32 height, u32 a, const blVec2& size, u32 id, f32 scale);
