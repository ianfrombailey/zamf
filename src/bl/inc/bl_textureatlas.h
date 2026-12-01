// texture atlases (bl_textureatlas.cpp): sprites cut from one texture.
#pragma once

#include "bl.h"

struct blTexture;

// one sprite in an atlas, copied from the file. ARM size 0x54.
struct blSprite {
    u32 id;             // 0x00
    u32 type;           // 0x04: 0 pixels, 2 a sprite record plus a white block
    u32 unknown8;       // 0x08
    blVec2 size;        // 0x0c: in layout units
    f32 verts[8];       // 0x14: quad corners
    f32 uvs[8];         // 0x34: u0 v1, u1 v1, u0 v0, u1 v0 (texture coordinates)
};
static_assert(sizeof(blSprite) == 0x54, "blSprite size");

void BlSprite_CreateTextureRectangle(blSprite* sprite, const blVec2& size);

// a sprite as stored in 'BL2D' and 'BLSP' files; pixels may follow. ARM size 0x4c.
struct blSpriteRecord {
    u32 id;           // 0x00
    u32 type;         // 0x04
    blVec2 size;      // 0x08
    u32 unknown10;    // 0x10
    u32 unknown14[3]; // 0x14
    u32 width;        // 0x20
    u32 height;       // 0x24
    u32 unknown28[8]; // 0x28
    u32 flags;        // 0x48: 1 and 2 go to BlTextureAtlas_AddSprite
};
static_assert(sizeof(blSpriteRecord) == 0x4c, "blSpriteRecord size");

// ARM size 0x10.
struct blTextureAtlas {
    u32 capacity;       // 0x00: count + 0x40, room for sprites added at run time
    u32 count;          // 0x04
    blSprite* pSprites; // 0x08
    blTexture* pTexture; // 0x0c: null when the atlas has no texture of its own
};
CHECK_SIZE(blTextureAtlas, 0x10);

blSprite* BlTextureAtlas_AddSprite(blTextureAtlas* atlas, const blSprite& sprite, const blUIntPoint2& size,
    const u8* pixels, f32 scale, int share, int halfTexel, const blUIntPoint2& padding);
blErrorCode BlTextureAtlas_ReplaceSprite(blTextureAtlas* atlas, u32 index, const blSprite& sprite,
    const blUIntPoint2& size, const u8* pixels, f32 scale, u32 flags);
void BlTextureAtlas_Clear(blTextureAtlas* atlas);
void BlTextureAtlas_AddRadialSpriteWhite(blTextureAtlas* atlas);
blTexture* BlTextureAtlas_GetTexture(const blTextureAtlas* atlas);
blSprite* BlTextureAtlas_GetSpriteByIndex(const blTextureAtlas* atlas, u32 index);
bool BlTextureAtlas_HasSpriteByName(const blTextureAtlas* atlas, u32 id);
blSprite* BlTextureAtlas_GetSpriteByName(const blTextureAtlas* atlas, u32 id);
blSprite* BlTextureAtlas_AddSpriteBlind(blTextureAtlas* atlas, const blSprite& sprite, const blUIntPoint2& size,
    const u8* pixels, f32 scale, int halfTexel, const blUIntPoint2& position);
blErrorCode BlTextureAtlas_AddEmptySprite(blTextureAtlas* atlas);
blSprite* BlTextureAtlas_CloneSprite(blTextureAtlas* atlas, u32 index, u32 id);
int BlTexture_ClearPixels(const blTexture* texture, const blUIntPoint2& position, const blUIntPoint2& size);
int BlTexture_FillRadialPixels(const blTexture* texture);
int BlTexture_ReplacePixels(const blTexture* texture, const blUIntPoint2& position, const blUIntPoint2& size,
    const u8* pixels);
