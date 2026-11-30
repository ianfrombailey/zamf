#include "bl_batch2dloader.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "bl_hashtable.h"
#include "bl_resourcemgr.h"
#include "bl_staticbuffer.h"
#include "bl_textureatlas.h"

#include <cstdlib>

// ARM size 0x10.
struct blBatch2DLoader {
    blStaticBuffer* pAllocBuffer;                     // 0x00
    blHashTable<blBatch2DSpriteEntry, 4>* pSprites;   // 0x04
    blHashTable<blBatch2DSceneEntry, 4>* pScenes;     // 0x08
    blTextureAtlas* pAtlas;                           // 0x0c
};

// 001022c4: reserves spriteCount empty sprites at the end of the atlas.
void* BlBatch2DLoader_Create(blStaticBuffer* allocBuffer, blTextureAtlas* atlas, const blBatch2DSpriteEntry* sprites,
    u32 spriteCount, const blBatch2DSceneEntry* scenes, u32 sceneCount)
{
    blBatch2DLoader* loader;
    if (allocBuffer == nullptr)
        loader = static_cast<blBatch2DLoader*>(malloc(sizeof(blBatch2DLoader)));
    else
        loader = reinterpret_cast<blBatch2DLoader*>(
            BlStaticBuffer_AllocInt(allocBuffer, sizeof(blBatch2DLoader), __FILE__, __LINE__));
    if (loader == nullptr) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    loader->pAllocBuffer = allocBuffer;
    loader->pAtlas = atlas;
    loader->pSprites = new blHashTable<blBatch2DSpriteEntry, 4>(spriteCount);
    if (loader->pSprites == nullptr) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    for (u32 i = 0; i < spriteCount; i++) {
        blBatch2DSpriteEntry entry;
        entry.size = sprites[i].size;
        entry.key = sprites[i].key;
        entry.position = sprites[i].position;
        entry.atlasIndex = 0xffffffff;
        loader->pSprites->SetItem(sprites[i].key, entry);
    }
    loader->pScenes = new blHashTable<blBatch2DSceneEntry, 4>(sceneCount);
    if (loader->pScenes == nullptr) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    for (u32 i = 0; i < sceneCount; i++)
        loader->pScenes->SetItem(scenes[i].key, scenes[i]);
    if (atlas->capacity < atlas->count + spriteCount) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    for (u32 i = 0; i < spriteCount; i++) {
        blSprite* sprite = &atlas->pSprites[atlas->count + i];
        BlMemZero(sprite, sizeof(blSprite));
        sprite->type = 0;
    }
    atlas->count += spriteCount;
    return loader;
}

// 001024c0
int BlBatch2DLoader_Destroy(void* loaderIn)
{
    blBatch2DLoader* loader = static_cast<blBatch2DLoader*>(loaderIn);
    if (loader->pScenes != nullptr)
        delete loader->pScenes;
    if (loader->pSprites != nullptr)
        delete loader->pSprites;
    if (loader->pAllocBuffer == nullptr) {
        if (loader != nullptr)
            free(loader);
    } else {
        BlStaticBuffer_Release(loader->pAllocBuffer, reinterpret_cast<u8*>(loader));
    }
    return 0;
}

// 00102520
bool BlBatch2DLoader_CanLoadScene(void* loader, u32 key)
{
    return static_cast<blBatch2DLoader*>(loader)->pScenes->ItemExists(key);
}

// 00102544: width and height are not used.
u32 BlBatch2DLoader_GetLoadedSpriteAtlasIndex(void* loader, u32 width, u32 height, u32 key)
{
    blBatch2DSpriteEntry* entry = static_cast<blBatch2DLoader*>(loader)->pSprites->GetItem(key);
    if (entry == nullptr)
        return 0xffffffff;
    return entry->atlasIndex;
}

// 0010257c: loads bl2d_<w>_<h>_<key>.blsp into the entry's place in the atlas. the entry's atlas index is never
// set, as in the original, so every scene loads its own copy.
blSprite* BlBatch2DLoader_LoadSpriteEntry(void* loaderIn, blStaticBuffer* tileBuffer, blStaticBuffer* allocBuffer,
    u32 width, u32 height, u32 key, const blVec2& size, u32 id, f32 scale)
{
    char name[516];
    blBatch2DLoader* loader = static_cast<blBatch2DLoader*>(loaderIn);
    blBatch2DSpriteEntry* entry = loader->pSprites->GetItem(key);
    if (entry == nullptr || entry->atlasIndex != 0xffffffff)
        return nullptr;
    BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "bl2d_%u_%u_%u.blsp", width, height, key);
    blLoadedSprite* loaded =
        BlResourceMgr_LoadSpriteInt(name, loader->pAtlas->pTexture->format, tileBuffer, nullptr, 0);
    blSprite sprite;
    BlMemCpy(sprite.verts, loaded->sprite.verts, sizeof(sprite.verts));
    BlMemCpy(sprite.uvs, loaded->sprite.uvs, sizeof(sprite.uvs));
    sprite.id = id;
    sprite.type = 0;
    sprite.size = size;
    sprite.unknown8 = key;
    u32 loadedFlags = loaded->flags;
    if ((loaded->flags & 2) != 0)
        scale = scale + 1.0f;
    blUIntPoint2 placeSize = entry->size;
    blSprite* added = BlTextureAtlas_AddSpriteBlind(loader->pAtlas, sprite, placeSize, loaded->pPixels, scale,
        loadedFlags & 1, entry->position);
    BlResourceMgr_UnloadSprite(loaded);
    return added;
}

// 00102714
blTextureAtlas* BlBatch2DLoader_GetTextureAtlas(void* loader)
{
    return static_cast<blBatch2DLoader*>(loader)->pAtlas;
}
