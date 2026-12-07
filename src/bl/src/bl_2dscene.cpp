#include "bl_2dscene.h"

#include "bl_colour.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_material.h"
#include "bl_spriterenderer.h"
#include "bl_textureatlas.h"

#include <cfloat>

// 000fe054: 0 and 1 are exact; the rest spread over min..max in (1 << bits) - 3 steps.
f32 BlUncompressFloatRL(u32 value, f32 min, f32 max, u32 bits)
{
    if (value == 0)
        return 0.0f;
    if (value == 1)
        return 1.0f;
    f32 step = 1.0f / static_cast<f32>(static_cast<int>((1 << bits) - 3));
    return static_cast<f32>(value - 2) * step * (max - min) + min;
}

// 000fe0d8: the 128 bit layout: flags 10, a b c d 13 each, tx ty 11 each, r g b a 5 each, sprite 9, depth 7,
// blend 3, unknown2C 5.
void Bl2DSceneFrame_FromCompressedFrame(bl2DSceneFrame* frame, const bl2DSceneCompressedFrame* packed,
    const bl2DSceneCompressedFrameBounds* bounds)
{
    const u8* b = packed->bits;
    frame->flags = static_cast<u16>((b[1] & 3) << 8 | b[0]);
    frame->transform.a =
        BlUncompressFloatRL(static_cast<u16>((b[2] & 0x7f) << 6 | b[1] >> 2), bounds->transform.x, bounds->transform.y, 13);
    frame->transform.b = BlUncompressFloatRL(static_cast<u16>((b[4] & 0xf) << 9 | b[2] >> 7 | b[3] << 1),
        bounds->transform.x, bounds->transform.y, 13);
    frame->transform.c = BlUncompressFloatRL(static_cast<u16>((b[6] & 1) << 12 | b[4] >> 4 | b[5] << 4),
        bounds->transform.x, bounds->transform.y, 13);
    frame->transform.d =
        BlUncompressFloatRL(static_cast<u16>((b[7] & 0x3f) << 7 | b[6] >> 1), bounds->transform.x, bounds->transform.y, 13);
    frame->transform.tx = BlUncompressFloatRL(static_cast<u16>((b[9] & 1) << 10 | b[7] >> 6 | b[8] << 2),
        bounds->translation.x, bounds->translation.y, 11);
    frame->transform.ty = BlUncompressFloatRL(static_cast<u16>((b[10] & 0xf) << 7 | b[9] >> 1), bounds->translation.x,
        bounds->translation.y, 11);
    u32 r = BlRound(BlUncompressFloatRL(static_cast<u8>((b[11] & 1) << 4 | b[10] >> 4), bounds->colour.x,
                        bounds->colour.y, 5) * 255.0f);
    u32 g = BlRound(BlUncompressFloatRL(static_cast<u8>((b[11] & 0x3f) >> 1), bounds->colour.x, bounds->colour.y, 5) *
        255.0f);
    u32 bl = BlRound(BlUncompressFloatRL(static_cast<u8>((b[12] & 7) << 2 | b[11] >> 6), bounds->colour.x,
                         bounds->colour.y, 5) * 255.0f);
    u32 a = BlRound(BlUncompressFloatRL(static_cast<u8>(b[12] >> 3), bounds->colour.x, bounds->colour.y, 5) * 255.0f);
    frame->colour = BlColour_FromRGBA(r, g, bl, a);
    frame->sprite = static_cast<u16>((b[14] & 1) << 8 | b[13]);
    frame->depth = BlUncompressFloatRL(static_cast<u8>(b[14] >> 1), bounds->depth.x, bounds->depth.y, 7);
    frame->unknown28 = b[15] & 7;
    frame->unknown2C = BlUncompressFloatRL(static_cast<u8>(b[15] >> 3), bounds->unknown2C.x, bounds->unknown2C.y, 5);
}

// 000fe3e4
u32 Bl2DScene_GetAnimationIndexFromId(const bl2DScene* scene, u32 id)
{
    for (u32 i = 0; i < scene->animationCount; i++) {
        if (scene->pAnimations[i].id == id)
            return i;
    }
    return 0xffffffff;
}

// 000fe42c
u32 Bl2DScene_GetAnimationFrameCountByIndex(const bl2DScene* scene, u32 index)
{
    // port: a missing animation (-1, e.g. CollectAll's smoke) read the entry before the array on arm; the 64-bit
    // index runs far past it on the host.
    if (index >= scene->animationCount)
        return 0;
    return scene->pAnimations[index].endFrame - scene->pAnimations[index].startFrame + 1;
}

// 000fe45c
static bool L_Bl2DScene_DoesAnimationAffectSprite(const bl2DScene* scene, const bl2DSceneAnimation* animation,
    u32 sprite)
{
    u32 word = 0;
    u32 bit = sprite;
    while (bit > 0x1f) {
        word++;
        bit -= 0x20;
    }
    return (animation->spriteMask[word] & 1 << bit) != 0;
}

// 000fe4b4
f32 Bl2DScene_CalcParallaxPos(const bl2DScene* scene, f32 x, f32 factor)
{
    return (((scene->offsetX - 512.0f) / scene->scale + 512.0f) - static_cast<f32>(scene->width) * 0.5f) *
            factor * scene->scale +
        x;
}

// the sprite a node shows.
static const blSprite* L_NodeSprite(const bl2DScene* scene, const blTextureAtlas* atlas, const bl2DSceneFrame* node)
{
    return &atlas->pSprites[node->sprite + scene->spriteBase];
}

// 000fe53c: keeps each node's alpha.
void Bl2DScene_RecolourSprites(bl2DScene* scene, u32 colour)
{
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[i];
        u32 alpha = BlColour_GetA(node->colour);
        node->colour = colour;
        BlColour_SetA(node->colour, alpha);
    }
}

// 000fe5a0: id 0 matches every sprite but excludeId.
void Bl2DScene_ColourModulateSprites(bl2DScene* scene, u32 colour, u32 id, u32 excludeId)
{
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[i];
        const blSprite* sprite = L_NodeSprite(scene, scene->pAtlases[0], node);
        if (sprite->id != excludeId && (sprite->id == id || id == 0)) {
            u32 alpha = BlColour_GetA(node->colour);
            node->colour = BlColour_Modulate(colour, node->colour);
            BlColour_SetA(node->colour, alpha);
        }
    }
}

// 000fe658
void Bl2DScene_AlphaFade(bl2DScene* scene, u32 id, f32 amount)
{
    const blTextureAtlas* atlas = scene->pAtlases[0];
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[i];
        if (L_NodeSprite(scene, atlas, node)->id == id || id == 0) {
            int alpha = static_cast<int>(static_cast<f32>(BlColour_GetA(node->colour)) * (1.0f - amount));
            BlColour_SetA(node->colour, BlClamp(alpha, 0, 0xff));
        }
    }
}

// 000fe724
void Bl2DScene_ColourFade(bl2DScene* scene, u32 id, f32 amount)
{
    const blTextureAtlas* atlas = scene->pAtlases[0];
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[i];
        if (id == 0 || L_NodeSprite(scene, atlas, node)->id == id)
            node->colour = BlColour_Fade(node->colour, amount);
    }
}

// a node's frame at scene frame index (clamped to the node's own frames).
static void L_Bl2DScene_GetNodeFrame(const bl2DScene* scene, u32 node, u32 local, bl2DSceneFrame& out)
{
    u32 index = scene->nodeFrameIndices.m_pData[scene->nodeIndexStarts.m_pData[node] + local];
    if ((scene->flags & kBl2DSceneFlagCompressedFrames) == 0)
        out = scene->frames.m_pData[index];
    else
        Bl2DSceneFrame_FromCompressedFrame(&out, &scene->compressedFrames.m_pData[index], &scene->bounds);
}

// 000fe7b4: every node to the animation's frame (frames past the end go to its first), moved by transform.
void Bl2DScene_UpdateAnimation(bl2DScene* scene, u32 animation, u32 frame, const blMat2x3* transform)
{
    bl2DSceneAnimation* anim = &scene->pAnimations[animation];
    if (anim == nullptr)
        return;
    if (anim->endFrame < anim->startFrame + frame)
        frame = 0;
    u32 current = anim->startFrame + frame;
    if (transform == nullptr)
        return;
    scene->offsetX = transform->tx + 512.0f;
    for (u32 i = 0; i < scene->nodeCount; i++) {
        u32 local;
        if (current < scene->nodeStartFrames[i])
            local = 0;
        else if (scene->nodeStartFrames[i] + scene->nodeFrameCounts[i] - 1 < current)
            local = scene->nodeFrameCounts[i] - 1;
        else
            local = current - scene->nodeStartFrames[i];
        bl2DSceneFrame node;
        L_Bl2DScene_GetNodeFrame(scene, i, local, node);
        scene->nodeFrames[i] = node;
        scene->nodeFrames[i].transform = *transform * scene->nodeFrames[i].transform;
    }
}

// 000fe9cc: only the sprites the animation moves. a frame replaces the node with the same sprite and depth (and is
// transformed), else fills the first unused node (untransformed). past a node's last frame the index is
// count - start - 1, as in the original.
void Bl2DScene_UpdatePartialAnimation(bl2DScene* scene, u32 animation, u32 frame, const blMat2x3* transform)
{
    u32 current = 0;
    bl2DSceneAnimation* anim = &scene->pAnimations[animation];
    if (anim != nullptr)
        current = anim->startFrame + frame;
    if (transform == nullptr)
        return;
    scene->offsetX = transform->tx + 512.0f;
    for (u32 i = 0; i < scene->nodeCount; i++) {
        u32 local;
        if (current < scene->nodeStartFrames[i])
            local = 0;
        else if (scene->nodeStartFrames[i] + scene->nodeFrameCounts[i] - 1 < current)
            local = scene->nodeFrameCounts[i] - scene->nodeStartFrames[i] - 1;
        else
            local = current - scene->nodeStartFrames[i];
        bl2DSceneFrame node;
        L_Bl2DScene_GetNodeFrame(scene, i, local, node);
        if (!L_Bl2DScene_DoesAnimationAffectSprite(scene, anim, node.sprite))
            continue;
        bool placed = false;
        for (u32 j = 0; j < scene->nodeCount; j++) {
            if (scene->nodeFrames[j].sprite == node.sprite && scene->nodeFrames[j].depth == node.depth) {
                placed = true;
                scene->nodeFrames[j] = node;
                scene->nodeFrames[j].transform = *transform * scene->nodeFrames[j].transform;
                break;
            }
        }
        if (!placed) {
            for (u32 j = 0; j < scene->nodeCount; j++) {
                if ((scene->nodeFrames[j].flags & 1) == 0) {
                    scene->nodeFrames[j] = node;
                    break;
                }
            }
        }
    }
}

// 000fecf8
static int L_Bl2DScene_DepthComp(const void* a, const void* b)
{
    const bl2DSceneFrame* left = static_cast<const bl2DSceneFrame*>(a);
    const bl2DSceneFrame* right = static_cast<const bl2DSceneFrame*>(b);
    if (left->depth == right->depth)
        return 0;
    return left->depth < right->depth ? -1 : 1;
}

// 000fed50
void Bl2DScene_SortByDepth(bl2DScene* scene)
{
    BlQSort(scene->nodeFrames.GetData(), scene->nodeCount, sizeof(bl2DSceneFrame), L_Bl2DScene_DepthComp);
}

// 000fed88: anchors nodes to a new layout size. flags 0x20/0x08/0x10 move x to the right edge, stretch it, or
// centre it; 0x100/0x40/0x80 do the same for y. the node index runs on across atlases, as in the original.
void Bl2DScene_Resize(bl2DScene* scene, const blVec2& size)
{
    f32 width = size.x;
    f32 height = size.y;
    u32 n = 0;
    for (u32 i = 0; i < scene->atlasCount; i++) {
        const blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            bl2DSceneFrame* node = &scene->nodeFrames[n];
            n++;
            if ((node->flags & 1) == 0 || ((node->flags & 0x38) == 0 && (node->flags & 0x1c0) == 0))
                continue;
            const blSprite* sprite = L_NodeSprite(scene, atlas, node);
            if ((node->flags & 0x20) != 0)
                node->transform.tx = node->transform.tx + (width - static_cast<f32>(scene->width));
            else if ((node->flags & 8) != 0)
                node->transform.a = ((width - static_cast<f32>(scene->width)) + sprite->size.x * node->transform.a) /
                    sprite->size.x;
            else if ((node->flags & 0x10) != 0)
                node->transform.tx = node->transform.tx + (width - static_cast<f32>(scene->width)) * 0.5f;
            if ((node->flags & 0x100) != 0)
                node->transform.ty = node->transform.ty - (height - static_cast<f32>(scene->height));
            else if ((node->flags & 0x40) != 0)
                node->transform.d = ((static_cast<f32>(scene->height) - height) + sprite->size.y * node->transform.d) /
                    sprite->size.y;
            else if ((node->flags & 0x80) != 0)
                node->transform.ty = node->transform.ty - (height - static_cast<f32>(scene->height)) * 0.5f;
        }
    }
}

// 000ff014
void Bl2DScene_HideNodeBySpriteId(bl2DScene* scene, u32 sprite)
{
    for (u32 i = 0; i < scene->nodeCount; i++) {
        if (scene->nodeFrames[i].sprite == sprite)
            scene->nodeFrames[i].flags &= ~1u;
    }
}

// 000ff06c
void Bl2DScene_HideNodeByName(bl2DScene* scene, u32 id)
{
    for (u32 i = 0; i < scene->atlasCount; i++) {
        const blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            bl2DSceneFrame* node = &scene->nodeFrames[j];
            if (L_NodeSprite(scene, atlas, node)->id == id)
                node->flags &= ~1u;
        }
    }
}

// 000ff10c: keepAlpha 0 keeps each node's alpha.
void Bl2DScene_SetColourByName(bl2DScene* scene, u32 id, u32 colour, int replaceAlpha)
{
    for (u32 i = 0; i < scene->atlasCount; i++) {
        const blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            bl2DSceneFrame* node = &scene->nodeFrames[j];
            if (L_NodeSprite(scene, atlas, node)->id != id && id != 0)
                continue;
            if (replaceAlpha == 0) {
                u32 alpha = BlColour_GetA(node->colour);
                node->colour = colour;
                BlColour_SetA(node->colour, alpha);
            } else {
                node->colour = colour;
            }
        }
    }
}

// 000ff1d8
void Bl2DScene_ShowNodeBySpriteId(bl2DScene* scene, u32 sprite)
{
    for (u32 i = 0; i < scene->nodeCount; i++) {
        if (scene->nodeFrames[i].sprite == sprite)
            scene->nodeFrames[i].flags |= 1;
    }
}

// 000ff22c
void Bl2DScene_HideNodesByDepthRange(bl2DScene* scene, u32 low, u32 high)
{
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[i];
        if (node->depth >= static_cast<f32>(low) && node->depth <= static_cast<f32>(high))
            node->flags &= ~1u;
    }
}

// 000ff2c8: the marker is the deepest node in low..high showing sprite markerId; type 0 hides low..marker, type 1
// hides marker..high (exclusive of the marker).
void Bl2DScene_HideNodesByDepthRangeMarker(bl2DScene* scene, u32 low, u32 high, u32 markerId,
    blDepthRangeMarkerType type)
{
    f32 marker = 0.0f;
    for (u32 i = 0; i < scene->atlasCount; i++) {
        const blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            const bl2DSceneFrame* node = &scene->nodeFrames[j];
            if (node->depth >= static_cast<f32>(low) && node->depth <= static_cast<f32>(high) &&
                L_NodeSprite(scene, atlas, node)->id == markerId && node->depth >= marker)
                marker = node->depth;
        }
        for (u32 j = 0; j < scene->nodeCount; j++) {
            bl2DSceneFrame* node = &scene->nodeFrames[j];
            if (type == kBlDepthRangeMarkerBelow) {
                if (node->depth >= static_cast<f32>(low) && node->depth <= marker)
                    node->flags &= ~1u;
            } else if (type == kBlDepthRangeMarkerAbove) {
                if (node->depth > marker && node->depth <= static_cast<f32>(high))
                    node->flags &= ~1u;
            }
        }
    }
}

// 000ff598: callback bit 0 keeps the node, bit 1 resets the texture filter. flag 4 nodes draw unfiltered, 0x200
// nodes are skipped. alpha scales each node's alpha, fade darkens it.
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade, f32 alpha,
    Bl2DSceneRenderCallback callback, void* userData)
{
    if (scene == nullptr)
        return;
    u32 n = 0;
    u32 filter = 1;
    const blTextureAtlas* atlas = scene->pAtlases[0];
    BlMaterial_SetTexture(material, 0, atlas->pTexture, static_cast<blTextureFilter>(filter),
        static_cast<blTextureFilter>(filter));
    BlSpriteRenderer_Begin(renderer, material);
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[n];
        u32 visible = node->flags & 1;
        const blSprite* sprite = L_NodeSprite(scene, atlas, node);
        blMat2x3 transform = node->transform;
        transform.tx = Bl2DScene_CalcParallaxPos(scene, transform.tx, node->unknown2C);
        if (visible != 0 && callback != nullptr) {
            u32 result = callback(userData, scene, renderer, material, *node, *sprite, fade, alpha);
            visible = result & 1;
            if ((result & 2) != 0) {
                BlMaterial_SetTexture(material, 0, atlas->pTexture, static_cast<blTextureFilter>(filter),
                    static_cast<blTextureFilter>(filter));
                filter = 3;
            }
        }
        if (visible != 0) {
            u32 wanted = (node->flags & 4) == 0;
            if (filter != wanted) {
                BlSpriteRenderer_End(renderer);
                filter = wanted;
                BlMaterial_SetTexture(material, 0, atlas->pTexture, static_cast<blTextureFilter>(wanted),
                    static_cast<blTextureFilter>(wanted));
                BlSpriteRenderer_Begin(renderer, material);
            }
            if ((node->flags & 0x200) == 0) {
                u32 colour = node->colour;
                BlColour_SetA(colour, static_cast<u32>(static_cast<f32>(BlColour_GetA(colour)) * alpha));
                BlSpriteRenderer_AddSprite(renderer, *sprite, transform, BlColour_Fade(colour, fade), nullptr,
                    static_cast<blBlendMode>(node->unknown28));
            }
        }
        n++;
    }
    BlSpriteRenderer_End(renderer);
}

// 000ff4bc
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material)
{
    Bl2DScene_Render(scene, renderer, material, 0.0f, 1.0f, nullptr, nullptr);
}

// 000ff4ec: fade 1, as in the original.
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, Bl2DSceneRenderCallback callback,
    void* userData)
{
    Bl2DScene_Render(scene, renderer, material, 1.0f, 1.0f, callback, userData);
}

// 000ff518
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade)
{
    Bl2DScene_Render(scene, renderer, material, fade, 1.0f, nullptr, nullptr);
}

// 000ff544
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade,
    Bl2DSceneRenderCallback callback, void* userData)
{
    Bl2DScene_Render(scene, renderer, material, fade, 1.0f, callback, userData);
}

// 000ff570
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade, f32 alpha)
{
    Bl2DScene_Render(scene, renderer, material, fade, alpha, nullptr, nullptr);
}

// 000ff790: the nth node showing sprite id; size gets the sprite's size. the node index runs on across atlases.
bl2DSceneFrame* Bl2DScene_GetNodeFrameByName(bl2DScene* scene, u32 id, blVec2* size, u32 nth)
{
    u32 n = 0;
    u32 found = 0;
    for (u32 i = 0; i < scene->atlasCount; i++) {
        const blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            bl2DSceneFrame* node = &scene->nodeFrames[n];
            const blSprite* sprite = L_NodeSprite(scene, atlas, node);
            if (sprite->id == id) {
                if (found == nth) {
                    if (size != nullptr)
                        *size = sprite->size;
                    return &scene->nodeFrames[n];
                }
                found++;
            }
            n++;
        }
    }
    return nullptr;
}

// 000ff87c
bl2DSceneFrame* Bl2DScene_GetNodeFrameByName(const bl2DScene* scene, u32 id, blVec2* size)
{
    return Bl2DScene_GetNodeFrameByName(const_cast<bl2DScene*>(scene), id, size, 0);
}

// 000ff8a0: the box around every node showing sprite id. an empty result keeps max at FLT_MIN (the smallest
// positive float), as in the original.
blRect Bl2DScene_GetBoundsByName(const bl2DScene* scene, u32 id)
{
    blRect bounds;
    bounds.min.x = FLT_MAX;
    bounds.min.y = FLT_MAX;
    bounds.max.x = FLT_MIN;
    bounds.max.y = FLT_MIN;
    u32 n = 0;
    for (u32 i = 0; i < scene->atlasCount; i++) {
        const blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            const bl2DSceneFrame* node = &scene->nodeFrames.m_pData[n];
            const blSprite* sprite = L_NodeSprite(scene, atlas, node);
            if (sprite->id == id) {
                blVec2 corners[4];
                corners[0].x = 0.0f;
                corners[0].y = 0.0f;
                corners[1].x = sprite->size.x;
                corners[1].y = 0.0f;
                corners[2].x = 0.0f;
                corners[2].y = sprite->size.y;
                corners[3] = sprite->size;
                for (u32 k = 0; k < 4; k++) {
                    blVec2 point = node->transform * corners[k];
                    bounds.min.x = BlMin(bounds.min.x, point.x);
                    bounds.min.y = BlMin(bounds.min.y, point.y);
                    bounds.max.x = BlMax(bounds.max.x, point.x);
                    bounds.max.y = BlMax(bounds.max.y, point.y);
                }
            }
            n++;
        }
    }
    return bounds;
}

// 000ffa68: replaces the atlas sprite with this id (searched over the scene's sprite range).
blErrorCode Bl2DScene_ReplaceSprite(bl2DScene* scene, u32 id, const blSprite& sprite, const blUIntPoint2& size,
    const u8* pixels, f32 scale, u32 flags)
{
    for (u32 i = 0; i < scene->atlasCount; i++) {
        blTextureAtlas* atlas = scene->pAtlases[i];
        for (u32 j = 0; j < scene->nodeCount; j++) {
            if (atlas->pSprites[scene->spriteBase + j].id == id)
                return BlTextureAtlas_ReplaceSprite(atlas, scene->spriteBase + j, sprite, size, pixels, scale, flags);
        }
    }
    return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
}

// 000ffb28
int Bl2DSceneBatchRender_Begin(bl2DSceneBatchRender* batch, void* renderer)
{
    batch->pMaterial = nullptr;
    batch->pRenderer = renderer;
    batch->pTexture = nullptr;
    batch->filter = 1;
    return 0;
}

// 000ffb50
void Bl2DSceneBatchRender_ResetState(bl2DSceneBatchRender* batch)
{
    if (batch->pMaterial != nullptr)
        BlSpriteRenderer_End(batch->pRenderer);
    batch->pMaterial = nullptr;
    batch->pTexture = nullptr;
}

// begins a batch for the scene's texture unless the last scene had the same material and texture.
static void L_Bl2DSceneBatchRender_Prepare(bl2DSceneBatchRender* batch, const blTextureAtlas* atlas,
    blMaterial* material)
{
    if (batch->pMaterial == material && batch->pTexture == atlas->pTexture)
        return;
    if (batch->pMaterial != nullptr)
        BlSpriteRenderer_End(batch->pRenderer);
    BlMaterial_SetTexture(material, 0, atlas->pTexture, kBlTextureFilterLinear, kBlTextureFilterLinear);
    batch->filter = 1;
    BlSpriteRenderer_Begin(batch->pRenderer, material);
    batch->pMaterial = material;
    batch->pTexture = atlas->pTexture;
}

// 000ffb78
void Bl2DSceneBatchRender_Render(bl2DSceneBatchRender* batch, bl2DScene* scene, blMaterial* material, f32 fade)
{
    Bl2DSceneBatchRender_RenderWithCallback(batch, scene, material, fade, nullptr, nullptr);
}

// 000ffd30: the callback gets alpha 1.
void Bl2DSceneBatchRender_RenderWithCallback(bl2DSceneBatchRender* batch, bl2DScene* scene, blMaterial* material,
    f32 fade, Bl2DSceneRenderCallback callback, void* userData)
{
    if (scene == nullptr)
        return;
    u32 n = 0;
    const blTextureAtlas* atlas = scene->pAtlases[0];
    L_Bl2DSceneBatchRender_Prepare(batch, atlas, material);
    for (u32 i = 0; i < scene->nodeCount; i++) {
        bl2DSceneFrame* node = &scene->nodeFrames[n];
        u32 visible = node->flags & 1;
        const blSprite* sprite = L_NodeSprite(scene, atlas, node);
        blMat2x3 transform = node->transform;
        transform.tx = Bl2DScene_CalcParallaxPos(scene, transform.tx, node->unknown2C);
        if (visible != 0 && callback != nullptr) {
            u32 result = callback(userData, scene, batch->pRenderer, material, *node, *sprite, fade, 1.0f);
            visible = result & 1;
            if ((result & 2) != 0) {
                BlMaterial_SetTexture(material, 0, atlas->pTexture, static_cast<blTextureFilter>(batch->filter),
                    static_cast<blTextureFilter>(batch->filter));
                batch->filter = 3;
            }
        }
        if (visible != 0) {
            u32 wanted = (node->flags & 4) == 0;
            if (batch->filter != wanted) {
                BlSpriteRenderer_End(batch->pRenderer);
                BlMaterial_SetTexture(material, 0, atlas->pTexture, static_cast<blTextureFilter>(wanted),
                    static_cast<blTextureFilter>(wanted));
                batch->filter = wanted;
                BlSpriteRenderer_Begin(batch->pRenderer, material);
            }
            if ((node->flags & 0x200) == 0)
                BlSpriteRenderer_AddSprite(batch->pRenderer, *sprite, transform, BlColour_Fade(node->colour, fade),
                    nullptr, static_cast<blBlendMode>(node->unknown28));
        }
        n++;
    }
}

// 000fff50
int Bl2DSceneBatchRender_End(bl2DSceneBatchRender* batch)
{
    if (batch->pMaterial != nullptr)
        BlSpriteRenderer_End(batch->pRenderer);
    batch->pMaterial = nullptr;
    batch->pTexture = nullptr;
    batch->pRenderer = nullptr;
    return 0;
}
