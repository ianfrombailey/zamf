#include "bl_textureatlas.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "bl_resourcemgr.h"

#include <cstring>

// 00140968
blTexture* BlTextureAtlas_GetTexture(const blTextureAtlas* atlas)
{
    return atlas->pTexture;
}

// 00140978
blSprite* BlTextureAtlas_GetSpriteByIndex(const blTextureAtlas* atlas, u32 index)
{
    return &atlas->pSprites[index];
}

// 00140990
bool BlTextureAtlas_HasSpriteByName(const blTextureAtlas* atlas, u32 id)
{
    for (u32 i = 0; i < atlas->count; i++) {
        if (atlas->pSprites[i].id == id)
            return true;
    }
    return false;
}

// 001409d4
blSprite* BlTextureAtlas_GetSpriteByName(const blTextureAtlas* atlas, u32 id)
{
    for (u32 i = 0; i < atlas->count; i++) {
        if (atlas->pSprites[i].id == id)
            return &atlas->pSprites[i];
    }
    return nullptr;
}

// 00140a24: the rect around a sprite grown by border on each side, clipped to the texture.
static void L_BlTextureAtlas_CalcAlphaRegion(const blTextureAtlas* atlas, const blUIntPoint2& position,
    const blUIntPoint2& size, u32 border, blUIntPoint2& outPosition, blUIntPoint2& outSize)
{
    blUIntPoint2 regionPosition;
    blUIntPoint2 regionSize;
    regionSize.x = size.x + border * 2;
    regionSize.y = size.y + border * 2;
    if (border < position.x) {
        regionPosition.x = position.x - border;
    } else {
        regionPosition.x = 0;
        regionSize.x -= border;
    }
    if (border < position.y) {
        regionPosition.y = position.y - border;
    } else {
        regionPosition.y = 0;
        regionSize.y -= border;
    }
    if (atlas->pTexture->width < regionPosition.x + regionSize.x)
        regionSize.x = atlas->pTexture->width - regionPosition.x;
    if (atlas->pTexture->height < regionPosition.y + regionSize.y)
        regionSize.y = atlas->pTexture->height - regionPosition.y;
    outPosition = regionPosition;
    outSize = regionSize;
}

// 00140b10: inside the texture and clear (with the border) of every other pixel sprite.
static bool L_BlTextureAtlas_CanPlaceSprite(const blTextureAtlas* atlas, u32 index, const blUIntPoint2& position,
    const blUIntPoint2& size, u32 border)
{
    blUIntPoint2 regionPosition;
    blUIntPoint2 regionSize;
    blUIntPoint2 otherPosition;
    blUIntPoint2 otherSize;
    if (position.x + size.x >= atlas->pTexture->width)
        return false;
    if (position.y + size.y >= atlas->pTexture->height)
        return false;
    L_BlTextureAtlas_CalcAlphaRegion(atlas, position, size, border, regionPosition, regionSize);
    for (u32 i = 0; i < atlas->count; i++) {
        if (i == index)
            continue;
        const blSprite* sprite = &atlas->pSprites[i];
        if (sprite->type != 0)
            continue;
        otherPosition.x = BlRound(sprite->uvs[0] * static_cast<f32>(atlas->pTexture->width));
        otherPosition.y = BlRound(sprite->uvs[5] * static_cast<f32>(atlas->pTexture->height));
        otherSize.x = BlRound((sprite->uvs[2] - sprite->uvs[0]) * static_cast<f32>(atlas->pTexture->width));
        otherSize.y = BlRound((sprite->uvs[1] - sprite->uvs[5]) * static_cast<f32>(atlas->pTexture->height));
        if (regionPosition.x < otherPosition.x + otherSize.x && otherPosition.x < regionPosition.x + regionSize.x &&
            regionPosition.y < otherPosition.y + otherSize.y && otherPosition.y < regionPosition.y + regionSize.y)
            return false;
    }
    return true;
}

// tries the places around each pixel sprite (right, below, left, above, then past its far corner) and keeps the
// one nearest the origin. the original repeats this in ReplaceSprite and AddSprite. the last try uses size for
// both the offset and the test, the others use fitSize.
static bool L_BlTextureAtlas_SearchPlace(const blTextureAtlas* atlas, u32 index, const blUIntPoint2& fitSize,
    const blUIntPoint2& size, blUIntPoint2& position)
{
    const f32 width = static_cast<f32>(atlas->pTexture->width);
    const f32 height = static_cast<f32>(atlas->pTexture->height);
    blUIntPoint2 best = {atlas->pTexture->width + 1, atlas->pTexture->height + 1};
    bool found = false;
    for (u32 i = 0; i < atlas->count; i++) {
        const blSprite* sprite = &atlas->pSprites[i];
        if (sprite->type != 0)
            continue;
        bool fits;
        position.x = static_cast<u32>(sprite->uvs[2] * width + static_cast<f32>(3u));
        position.y = static_cast<u32>(sprite->uvs[5] * height);
        fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        if (!fits) {
            position.y += 3;
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.x = static_cast<u32>(sprite->uvs[0] * width);
            position.y = static_cast<u32>(sprite->uvs[1] * height + static_cast<f32>(3u));
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.x += 3;
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.x = static_cast<u32>(sprite->uvs[0] * width - static_cast<f32>(fitSize.x) - static_cast<f32>(3u));
            position.y = static_cast<u32>(sprite->uvs[5] * height);
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.y += 3;
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.x = static_cast<u32>(sprite->uvs[0] * width);
            position.y =
                static_cast<u32>(sprite->uvs[5] * height - static_cast<f32>(fitSize.y) - static_cast<f32>(3u));
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.x += 3;
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, fitSize, 3);
        }
        if (!fits) {
            position.x = static_cast<u32>(sprite->uvs[2] * width + static_cast<f32>(size.x) + static_cast<f32>(3u));
            position.y = static_cast<u32>(sprite->uvs[5] * height + static_cast<f32>(size.y) + static_cast<f32>(3u));
            fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, size, 3);
        }
        if (fits) {
            found = true;
            if (position.x + position.y < best.x + best.y)
                best = position;
        }
    }
    position = best;
    return found;
}

// 00140cc4: puts a sprite in place of sprite index: at the origin, its old place, the place of a sprite with the
// same id, or the nearest free place.
blErrorCode BlTextureAtlas_ReplaceSprite(blTextureAtlas* atlas, u32 index, const blSprite& sprite,
    const blUIntPoint2& size, const u8* pixels, f32 scale, u32 flags)
{
    blUIntPoint2 position;
    blUIntPoint2 regionPosition;
    blUIntPoint2 regionSize;
    blSprite* target = &atlas->pSprites[index];
    u32 oldX = static_cast<u32>(target->uvs[0] * static_cast<f32>(atlas->pTexture->width));
    u32 oldY = static_cast<u32>(target->uvs[5] * static_cast<f32>(atlas->pTexture->height));
    memcpy(target, &sprite, sizeof(blSprite));
    if (target->type != 0)
        return kBlErrorSuccess;
    position.x = 0;
    position.y = 0;
    bool fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, size, 3);
    if (!fits) {
        position.x = oldX;
        position.y = oldY;
        fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, size, 3);
    }
    if (!fits) {
        for (u32 i = 0; i < atlas->count; i++) {
            const blSprite* other = &atlas->pSprites[i];
            if (other->type == sprite.type && other->id == sprite.id && other->unknown8 == sprite.unknown8) {
                position.x = static_cast<u32>(other->uvs[0] * static_cast<f32>(atlas->pTexture->width));
                position.y = static_cast<u32>(other->uvs[5] * static_cast<f32>(atlas->pTexture->height));
                if (position.x != 0 && position.y != 0)
                    fits = true;
                break;
            }
        }
    }
    if (!fits)
        fits = L_BlTextureAtlas_SearchPlace(atlas, index, size, size, position);
    if (!fits) {
        position.x = atlas->pTexture->width - size.x - 1;
        position.y = 0;
        fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, size, 3);
    }
    if (!fits)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    L_BlTextureAtlas_CalcAlphaRegion(atlas, position, size, 2, regionPosition, regionSize);
    BlTexture_ClearPixels(atlas->pTexture, regionPosition, regionSize);
    BlTexture_ReplacePixels(atlas->pTexture, position, size, pixels);
    if ((flags & 1) != 0)
        scale = scale + 1.0f;
    const f32 width = static_cast<f32>(atlas->pTexture->width);
    const f32 height = static_cast<f32>(atlas->pTexture->height);
    target->uvs[0] = (static_cast<f32>(position.x) + scale) / width;
    target->uvs[1] = (static_cast<f32>(position.y + size.y) - scale) / height;
    target->uvs[2] = (static_cast<f32>(position.x + size.x) - scale) / width;
    target->uvs[3] = target->uvs[1];
    target->uvs[4] = target->uvs[0];
    target->uvs[5] = (static_cast<f32>(position.y) + scale) / height;
    target->uvs[6] = target->uvs[2];
    target->uvs[7] = target->uvs[5];
    return kBlErrorSuccess;
}

// 001414f4: share reuses the place of a sprite with the same unknown8 and size. the place is sized with
// padding, which also moves the quad's right and top edges. halfTexel insets the coordinates by one more texel.
blSprite* BlTextureAtlas_AddSprite(blTextureAtlas* atlas, const blSprite& sprite, const blUIntPoint2& size,
    const u8* pixels, f32 scale, int share, int halfTexel, const blUIntPoint2& padding)
{
    blUIntPoint2 position;
    blUIntPoint2 padded;
    blUIntPoint2 regionPosition;
    blUIntPoint2 regionSize;
    if (atlas->count >= atlas->capacity) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    u32 index = atlas->count;
    blSprite* target = &atlas->pSprites[index];
    memcpy(target, &sprite, sizeof(blSprite));
    if (target->type == 2) {
        target->verts[0] = sprite.verts[0];
        target->verts[1] = sprite.verts[1];
        atlas->count++;
        return target;
    }
    if (target->type != 0) {
        atlas->count++;
        return target;
    }
    if (size.x == 0 && size.y == 0) {
        for (u32 i = 0; i < 8; i++)
            target->uvs[i] = 0.0f;
        atlas->count++;
        return target;
    }
    padded.x = size.x + padding.x;
    padded.y = size.y + padding.y;
    if (share != 0) {
        for (u32 i = 0; i < atlas->count; i++) {
            const blSprite* other = &atlas->pSprites[i];
            if (other->size == sprite.size && other->unknown8 == sprite.unknown8) {
                memcpy(target->verts, other->verts, sizeof(target->verts));
                memcpy(target->uvs, other->uvs, sizeof(target->uvs));
                atlas->count++;
                return target;
            }
        }
    }
    position.x = 0;
    position.y = 0;
    bool fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, padded, 3);
    if (!fits)
        fits = L_BlTextureAtlas_SearchPlace(atlas, index, padded, size, position);
    if (!fits) {
        position.x = atlas->pTexture->width - padded.x - 1;
        position.y = 0;
        fits = L_BlTextureAtlas_CanPlaceSprite(atlas, index, position, padded, 3);
    }
    if (!fits) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    L_BlTextureAtlas_CalcAlphaRegion(atlas, position, size, 2, regionPosition, regionSize);
    BlTexture_ClearPixels(atlas->pTexture, regionPosition, regionSize);
    BlTexture_ReplacePixels(atlas->pTexture, position, size, pixels);
    target->verts[2] = target->verts[2] + static_cast<f32>(padding.x);
    target->verts[6] = target->verts[6] + static_cast<f32>(padding.x);
    target->verts[1] = target->verts[1] - static_cast<f32>(padding.y);
    target->verts[3] = target->verts[3] - static_cast<f32>(padding.y);
    if (halfTexel != 0)
        scale = scale + 1.0f;
    const f32 width = static_cast<f32>(atlas->pTexture->width);
    const f32 height = static_cast<f32>(atlas->pTexture->height);
    target->uvs[0] = (static_cast<f32>(position.x) + scale) / width;
    target->uvs[1] = (static_cast<f32>(position.y) + (static_cast<f32>(padded.y) - scale)) / height;
    target->uvs[2] = (static_cast<f32>(position.x) + (static_cast<f32>(padded.x) - scale)) / width;
    target->uvs[3] = target->uvs[1];
    target->uvs[4] = target->uvs[0];
    target->uvs[5] = (static_cast<f32>(position.y) + scale) / height;
    target->uvs[6] = target->uvs[2];
    target->uvs[7] = target->uvs[5];
    atlas->count++;
    return target;
}

// 00141e34: a type 2 sprite with no place.
blErrorCode BlTextureAtlas_AddEmptySprite(blTextureAtlas* atlas)
{
    if (atlas->count >= atlas->capacity)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    blSprite* sprite = &atlas->pSprites[atlas->count];
    sprite->id = 0;
    sprite->type = 2;
    sprite->size.x = 0.0f;
    sprite->size.y = 0.0f;
    sprite->verts[0] = 0.0f;
    sprite->verts[1] = 0.0f;
    atlas->count++;
    return kBlErrorSuccess;
}

// 00141eb4
void BlTextureAtlas_Clear(blTextureAtlas* atlas)
{
    atlas->count = 0;
}

// 00141ec4: a 3x3 white block in the texture's far corner.
void BlTextureAtlas_AddRadialSpriteWhite(blTextureAtlas* atlas)
{
    u8 white[36];
    for (u32 i = 0; i < sizeof(white); i++)
        white[i] = 0xff;
    blUIntPoint2 position = {atlas->pTexture->width - 3, atlas->pTexture->height - 3};
    blUIntPoint2 size = {3, 3};
    BlTexture_ReplacePixels(atlas->pTexture, position, size, white);
}

// 00141f18: a sprite at a place chosen by the caller.
blSprite* BlTextureAtlas_AddSpriteBlind(blTextureAtlas* atlas, const blSprite& sprite, const blUIntPoint2& size,
    const u8* pixels, f32 scale, int halfTexel, const blUIntPoint2& position)
{
    blUIntPoint2 regionPosition;
    blUIntPoint2 regionSize;
    if (atlas->count >= atlas->capacity) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    blSprite* target = &atlas->pSprites[atlas->count];
    memcpy(target, &sprite, sizeof(blSprite));
    if (target->type == 0) {
        L_BlTextureAtlas_CalcAlphaRegion(atlas, position, size, 2, regionPosition, regionSize);
        BlTexture_ClearPixels(atlas->pTexture, regionPosition, regionSize);
        BlTexture_ReplacePixels(atlas->pTexture, position, size, pixels);
        if (halfTexel != 0)
            scale = scale + 1.0f;
        const f32 width = static_cast<f32>(atlas->pTexture->width);
        const f32 height = static_cast<f32>(atlas->pTexture->height);
        target->uvs[0] = (static_cast<f32>(position.x) + scale) / width;
        target->uvs[1] = (static_cast<f32>(position.y) + (static_cast<f32>(size.y) - scale)) / height;
        target->uvs[2] = (static_cast<f32>(position.x) + (static_cast<f32>(size.x) - scale)) / width;
        target->uvs[3] = target->uvs[1];
        target->uvs[4] = target->uvs[0];
        target->uvs[5] = (static_cast<f32>(position.y) + scale) / height;
        target->uvs[6] = target->uvs[2];
        target->uvs[7] = target->uvs[5];
    }
    atlas->count++;
    return target;
}

// 00142128: a copy of sprite index under a new id.
blSprite* BlTextureAtlas_CloneSprite(blTextureAtlas* atlas, u32 index, u32 id)
{
    if (atlas->count >= atlas->capacity) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        return nullptr;
    }
    blSprite* target = &atlas->pSprites[atlas->count];
    const blSprite* source = &atlas->pSprites[index];
    memcpy(target, source, sizeof(blSprite));
    target->id = id;
    atlas->count++;
    return target;
}
