// sprite renderer: batched 2d sprites.
#pragma once

#include "bl.h"
#include "bl_graphics.h"

#include "bl_guardedarray.h"

class blMaterial;
struct blSprite;

// left cap, middle, right cap.
typedef blGuardedArray<const blSprite*, 3> blThreePatch;
// the corners, edges and centre, row by row from the top.
typedef blGuardedArray<const blSprite*, 9> blNinePatch;

void* BlSpriteRenderer_Create(u32 capacity, u32 extraVertexWords, int unknown);
blErrorCode BlSpriteRenderer_Destroy(void* renderer);
blErrorCode BlSpriteRenderer_Begin(void* renderer, const blMaterial* material);
blErrorCode BlSpriteRenderer_End(void* renderer);
blErrorCode BlSpriteRenderer_Flush(void* renderer);
blErrorCode BlSpriteRenderer_EnableClampedVertices(void* renderer);
blErrorCode BlSpriteRenderer_DisableClampedVertices(void* renderer);
blErrorCode BlSpriteRenderer_EnableClippingRect(void* renderer, const blRect& rect);
blErrorCode BlSpriteRenderer_DisableClippingRect(void* renderer);
blErrorCode BlSpriteRenderer_EnableGlobalMatrix(void* renderer, const blMat2x3& matrix);
blErrorCode BlSpriteRenderer_DisableGlobalMatrix(void* renderer);
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blMat2x3& transform, u32 colour,
    const u8* pixels, blBlendMode blend);
void BlSpriteRenderer_AddRadiusProgressBarSprite(void* renderer, const blSprite& sprite, const blMat2x3& transform,
    u32 colour, const u8* pixels, blBlendMode blend, f32 progress);
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blMat2x3& transform,
    const u32* colours, const u8* pixels, blBlendMode blend);
void BlSpriteRenderer_AddSpriteWithCustomBlendFactors(void* renderer, const blSprite& sprite,
    const blMat2x3& transform, u32 colour, const u8* pixels, blBlendFactor src, blBlendFactor dst);
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blVec2& position, bl2DAnchor anchor,
    u32 colour, const u8* pixels, blBlendMode blend);
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blVec2& position, bl2DAnchor anchor,
    const u32* colours, const u8* pixels, blBlendMode blend);
void BlSpriteRenderer_DrawThreePatch(void* renderer, const blThreePatch& patch, const blVec2& position,
    bl2DAnchor anchor, f32 width, const u32* colours, f32 scale);
void BlSpriteRenderer_DrawThreePatch(void* renderer, const blThreePatch& patch, const blVec2& position,
    bl2DAnchor anchor, f32 width, u32 colour, f32 scale);
void BlSpriteRenderer_DrawNinePatch(void* renderer, const blNinePatch& patch, const blVec2& position,
    bl2DAnchor anchor, const blVec2& size, u32 colour, f32 scale);
void BlSpriteRenderer_DrawNinePatch(void* renderer, const blNinePatch& patch, const blRect& rect, u32 colour, f32 scale);
f32 BlSpriteRenderer_CalcRenderedAreaOfSprite(void* renderer, const blSprite& sprite, const blMat2x3& transform);
