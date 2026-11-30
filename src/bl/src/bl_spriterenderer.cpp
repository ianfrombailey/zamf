#include "bl_spriterenderer.h"

#include "GLES2/gl2.h"
#include "bl_colour.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_material.h"
#include "bl_textureatlas.h"

#include <cstdlib>
#include <cstring>

// ARM size 0x50.
struct SSpriteRenderer {
    u32 capacity;            // 0x00: sprites per batch
    u32 extraVertexWords;    // 0x04
    u8* pVertices;           // 0x08: 4 vertices per sprite, material->vertexSize bytes each
    u16* pIndices;           // 0x0c: one strip, degenerate triangles between sprites
    const blMaterial* pMaterial; // 0x10: set between Begin and End
    u32 count;               // 0x14
    int clipping;            // 0x18
    blRect clipRect;         // 0x1c
    int globalMatrix;        // 0x2c
    blMat2x3 matrix;         // 0x30
    int clampedVertices;     // 0x48
    int widenMiddle;         // 0x4c: patch middles are drawn a texel wider on each side
};

// the vertex layout every sprite material shares: position, texture coordinates, colour.
static const u32 kPositionOffset = 0x00;
static const u32 kUVOffset = 0x08;
static const u32 kColourOffset = 0x10;
static const u32 kExtraOffset = 0x14;

// 0x3f7fe000: the texture coordinate gradient sprites use (a corner texel).
static const f32 kGradientUV = 0.99951171875f;

static void L_SetVec2(u8* at, f32 x, f32 y)
{
    reinterpret_cast<f32*>(at)[0] = x;
    reinterpret_cast<f32*>(at)[1] = y;
}

// 00137418: capacity sprites; indices make one strip with degenerate joins.
void* BlSpriteRenderer_Create(u32 capacity, u32 extraVertexWords, int unknown)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(malloc(sizeof(SSpriteRenderer)));
    if (renderer == nullptr)
        return nullptr;
    renderer->widenMiddle = unknown;
    renderer->capacity = capacity;
    renderer->extraVertexWords = extraVertexWords;
    renderer->pVertices = static_cast<u8*>(malloc(capacity * (extraVertexWords + 0x14) * 4));
    if (renderer->pVertices == nullptr) {
        free(renderer);
        return nullptr;
    }
    renderer->pIndices = static_cast<u16*>(malloc(capacity * 0xc - 2));
    if (renderer->pIndices == nullptr) {
        if (renderer->pVertices != nullptr)
            free(renderer->pVertices);
        free(renderer);
        return nullptr;
    }
    u16 vertex = 0;
    u32 index = 0;
    for (u32 i = 0; i < capacity - 1; i++) {
        renderer->pIndices[index] = vertex;
        renderer->pIndices[index + 1] = vertex + 1;
        renderer->pIndices[index + 2] = vertex + 2;
        renderer->pIndices[index + 3] = vertex + 3;
        renderer->pIndices[index + 4] = vertex + 3;
        renderer->pIndices[index + 5] = vertex + 4;
        index += 6;
        vertex += 4;
    }
    renderer->pIndices[index] = vertex;
    renderer->pIndices[index + 1] = vertex + 1;
    renderer->pIndices[index + 2] = vertex + 2;
    renderer->pIndices[index + 3] = vertex + 3;
    renderer->pMaterial = nullptr;
    renderer->count = 0;
    renderer->clipping = 0;
    return renderer;
}

// 0013762c
blErrorCode BlSpriteRenderer_Destroy(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->pIndices != nullptr)
        free(renderer->pIndices);
    if (renderer->pVertices != nullptr)
        free(renderer->pVertices);
    free(renderer);
    return kBlErrorSuccess;
}

// 00137690
blErrorCode BlSpriteRenderer_Begin(void* rendererIn, const blMaterial* material)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->count != 0 || renderer->pMaterial != nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (material == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    renderer->pMaterial = material;
    renderer->count = 0;
    renderer->clipping = 0;
    renderer->globalMatrix = 0;
    renderer->clampedVertices = 0;
    return kBlErrorSuccess;
}

// 0013779c: draws the batch as one triangle strip.
blErrorCode BlSpriteRenderer_Flush(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->pMaterial == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (renderer->count == 0)
        return kBlErrorSuccess;
    BlMaterial_Begin(renderer->pMaterial, 0);
    BlMaterial_SetAttributeData(renderer->pMaterial, renderer->pVertices, renderer->pMaterial->vertexSize);
    glDrawElements(GL_TRIANGLE_STRIP, renderer->count * 6 - 2, GL_UNSIGNED_SHORT, renderer->pIndices);
    BlMaterial_End(renderer->pMaterial);
    renderer->count = 0;
    return kBlErrorSuccess;
}

// 00137728
blErrorCode BlSpriteRenderer_End(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->pMaterial == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    blErrorCode error = BlSpriteRenderer_Flush(renderer);
    if (error != kBlErrorSuccess)
        return error;
    renderer->pMaterial = nullptr;
    renderer->count = 0;
    return kBlErrorSuccess;
}

// 0013784c
blErrorCode BlSpriteRenderer_EnableClampedVertices(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    renderer->clampedVertices = 1;
    return kBlErrorSuccess;
}

// 00137884
blErrorCode BlSpriteRenderer_DisableClampedVertices(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    renderer->clampedVertices = 0;
    return kBlErrorSuccess;
}

// 001378bc
blErrorCode BlSpriteRenderer_EnableClippingRect(void* rendererIn, const blRect& rect)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    renderer->clipping = 1;
    renderer->clipRect = rect;
    return kBlErrorSuccess;
}

// 00137908
blErrorCode BlSpriteRenderer_DisableClippingRect(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    renderer->clipping = 0;
    return kBlErrorSuccess;
}

// 00137948: flushes, then every later sprite is moved by matrix.
blErrorCode BlSpriteRenderer_EnableGlobalMatrix(void* rendererIn, const blMat2x3& matrix)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    BlSpriteRenderer_Flush(renderer);
    renderer->globalMatrix = 1;
    renderer->matrix = matrix;
    return kBlErrorSuccess;
}

// 001379a0
blErrorCode BlSpriteRenderer_DisableGlobalMatrix(void* rendererIn)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->globalMatrix == 0)
        return kBlErrorSuccess;
    BlSpriteRenderer_Flush(renderer);
    renderer->globalMatrix = 0;
    return kBlErrorSuccess;
}

// writes the four corners of rect (min, max x min y, min x max y, max) at stride.
static void L_SetQuad(u8* at, u32 stride, const blRect& rect)
{
    L_SetVec2(at, rect.min.x, rect.min.y);
    L_SetVec2(at + stride, rect.max.x, rect.min.y);
    L_SetVec2(at + stride * 2, rect.min.x, rect.max.y);
    L_SetVec2(at + stride * 3, rect.max.x, rect.max.y);
}

// the positions and texture coordinates of an axis aligned sprite, cut to the clip rect (the texture coordinates
// cut by the same share). false when nothing is left.
static bool L_SetRectQuad(const SSpriteRenderer* renderer, u8* positions, u8* uvs, u32 stride, const blSprite& sprite,
    const blRect& rect)
{
    if (renderer->clipping == 0) {
        L_SetQuad(positions, stride, rect);
        for (u32 i = 0; i < 4; i++)
            L_SetVec2(uvs + i * stride, sprite.uvs[i * 2], sprite.uvs[i * 2 + 1]);
        return true;
    }
    blRect clipped;
    if (!BlIntersect(rect, renderer->clipRect, clipped))
        return false;
    L_SetQuad(positions, stride, clipped);
    blRect uv;
    uv.min.x = sprite.uvs[0];
    uv.min.y = sprite.uvs[1];
    uv.max.x = sprite.uvs[6];
    uv.max.y = sprite.uvs[7];
    if (clipped != rect) {
        blVec2 dims = BlRectDims(rect);
        f32 left = (clipped.min.x - rect.min.x) / dims.x;
        f32 right = (clipped.max.x - rect.min.x) / dims.x;
        f32 top = (clipped.min.y - rect.min.y) / dims.y;
        f32 bottom = (clipped.max.y - rect.min.y) / dims.y;
        blVec2 uvDims = BlRectDims(uv);
        blRect cut;
        cut.min.x = uv.min.x + left * uvDims.x;
        cut.max.x = uv.min.x + right * uvDims.x;
        cut.min.y = uv.min.y + top * uvDims.y;
        cut.max.y = uv.min.y + bottom * uvDims.y;
        uv = cut;
    }
    L_SetQuad(uvs, stride, uv);
    return true;
}

static void L_ApplyGlobalMatrix(const SSpriteRenderer* renderer, u8* positions, u32 stride)
{
    if (renderer->globalMatrix == 0)
        return;
    for (u32 i = 0; i < 4; i++) {
        f32* position = reinterpret_cast<f32*>(positions + i * stride);
        blVec2 point = {position[0], position[1]};
        blVec2 moved = renderer->matrix * point;
        position[0] = moved.x;
        position[1] = moved.y;
    }
}

// 00137e90: an axis aligned sprite with a colour per corner.
static void L_AddTextureSprite(SSpriteRenderer* renderer, u8* positions, u8* uvs, u8* colours, u8* extra, u32 stride,
    const blSprite& sprite, const blRect& rect, const u32* cornerColours)
{
    if (!L_SetRectQuad(renderer, positions, uvs, stride, sprite, rect))
        return;
    L_ApplyGlobalMatrix(renderer, positions, stride);
    for (u32 i = 0; i < 4; i++)
        *reinterpret_cast<u32*>(colours + i * stride) = cornerColours[i];
    renderer->count++;
}

// 00138264: an axis aligned sprite in one colour.
static void L_AddTextureSprite(SSpriteRenderer* renderer, u8* positions, u8* uvs, u8* colours, u8* extra, u32 stride,
    const blSprite& sprite, const blRect& rect, u32 colour)
{
    if (!L_SetRectQuad(renderer, positions, uvs, stride, sprite, rect))
        return;
    L_ApplyGlobalMatrix(renderer, positions, stride);
    for (u32 i = 0; i < 4; i++)
        *reinterpret_cast<u32*>(colours + i * stride) = colour;
    renderer->count++;
}

// the sprite's quad (the corners in verts 0 1 and 6 7) moved by transform, for the clip path.
static blRect L_TransformedQuad(const blSprite& sprite, const blMat2x3& transform)
{
    blRect quad;
    quad.min.x = sprite.verts[0];
    quad.min.y = sprite.verts[1];
    quad.max.x = sprite.verts[6];
    quad.max.y = sprite.verts[7];
    return transform * quad;
}

// 00138610: with a clip rect only the corners are moved (a rotated sprite turns into its box).
static void L_AddTextureSprite(SSpriteRenderer* renderer, u8* positions, u8* uvs, u8* colours, u8* extra, u32 stride,
    const blSprite& sprite, const blMat2x3& transform, u32 colour)
{
    if (renderer->clipping != 0) {
        L_AddTextureSprite(renderer, positions, uvs, colours, extra, stride, sprite,
            L_TransformedQuad(sprite, transform), colour);
        return;
    }
    for (u32 i = 0; i < 4; i++) {
        blVec2 corner = {sprite.verts[i * 2], sprite.verts[i * 2 + 1]};
        blVec2 point = transform * corner;
        L_SetVec2(positions + i * stride, point.x, point.y);
    }
    for (u32 i = 0; i < 4; i++)
        L_SetVec2(uvs + i * stride, sprite.uvs[i * 2], sprite.uvs[i * 2 + 1]);
    for (u32 i = 0; i < 4; i++)
        *reinterpret_cast<u32*>(colours + i * stride) = colour;
    L_ApplyGlobalMatrix(renderer, positions, stride);
    renderer->count++;
}

// 00138790: one colour over the whole quad (the sprite's corner colours are not used on this path).
static void L_AddLinearGradientSprite(SSpriteRenderer* renderer, u8* positions, u8* uvs, u8* colours, u8* extra,
    u32 stride, const blSprite& sprite, const blRect& rect, u32 colour)
{
    if (!L_SetRectQuad(renderer, positions, uvs, stride, sprite, rect))
        return;
    for (u32 i = 0; i < 4; i++)
        L_SetVec2(uvs + i * stride, kGradientUV, kGradientUV);
    for (u32 i = 0; i < 4; i++)
        *reinterpret_cast<u32*>(colours + i * stride) = colour;
    renderer->count++;
}

// 00138ab8: the corner colours are kept in the sprite's texture coordinate words; colour is not used.
static void L_AddLinearGradientSprite(SSpriteRenderer* renderer, u8* positions, u8* uvs, u8* colours, u8* extra,
    u32 stride, const blSprite& sprite, const blMat2x3& transform, u32 colour)
{
    if (renderer->clipping != 0) {
        L_AddLinearGradientSprite(renderer, positions, uvs, colours, extra, stride, sprite,
            L_TransformedQuad(sprite, transform), colour);
        return;
    }
    for (u32 i = 0; i < 4; i++) {
        blVec2 corner = {sprite.verts[i * 2], sprite.verts[i * 2 + 1]};
        blVec2 point = transform * corner;
        L_SetVec2(positions + i * stride, point.x, point.y);
    }
    for (u32 i = 0; i < 4; i++)
        L_SetVec2(uvs + i * stride, kGradientUV, kGradientUV);
    const u32* cornerColours = reinterpret_cast<const u32*>(sprite.uvs);
    for (u32 i = 0; i < 4; i++)
        *reinterpret_cast<u32*>(colours + i * stride) = cornerColours[i];
    renderer->count++;
}

// 0038f488: the four quads of a radial gradient over the unit square; the second corner is the centre.
static const blVec2 s_radialQuads[4][4] = {
    {{0.0f, 0.5f}, {0.5f, 0.5f}, {0.14645f, 0.14645f}, {0.5f, 0.0f}},
    {{0.5f, 0.0f}, {0.5f, 0.5f}, {0.85355f, 0.14645f}, {1.0f, 0.5f}},
    {{0.0f, 0.5f}, {0.5f, 0.5f}, {0.14645f, 0.85355f}, {0.5f, 1.0f}},
    {{1.0f, 0.5f}, {0.5f, 0.5f}, {0.85355f, 0.85355f}, {0.5f, 1.0f}},
};

// 00138be4: four quads around the centre, the centre in the inner colour (the sprite's first vert word) and the
// rest in the outer one (the second), each modulated by colour. a flush part way keeps writing after the old
// vertices, as in the original.
static void L_AddRadialGradientSprite(SSpriteRenderer* renderer, u8* positions, u8* uvs, u8* colours, u8* extra,
    u32 stride, const blSprite& sprite, const blMat2x3& transform, u32 colour)
{
    const u32* spriteColours = reinterpret_cast<const u32*>(sprite.verts);
    u32 inner = BlColour_Modulate(spriteColours[0], colour);
    u32 outer = BlColour_Modulate(spriteColours[1], colour);
    for (u32 i = 0; i < 16; i++)
        L_SetVec2(uvs + i * stride, kGradientUV, kGradientUV);
    for (u32 quad = 0; quad < 4; quad++) {
        for (u32 i = 0; i < 4; i++) {
            blVec2 point = transform * s_radialQuads[quad][i];
            L_SetVec2(positions + i * stride, point.x, point.y);
        }
        for (u32 i = 0; i < 4; i++)
            *reinterpret_cast<u32*>(colours + i * stride) = outer;
        *reinterpret_cast<u32*>(colours + stride) = inner;
        renderer->count++;
        if (renderer->count >= renderer->capacity)
            BlSpriteRenderer_Flush(renderer);
        positions += stride * 4;
        colours += stride * 4;
    }
}

// the next free sprite's vertices.
static void L_NextVertices(SSpriteRenderer* renderer, u8*& positions, u8*& uvs, u8*& colours, u8*& extra, u32& stride)
{
    stride = renderer->pMaterial->vertexSize;
    positions = renderer->pVertices + stride * renderer->count * 4;
    uvs = positions + kUVOffset;
    colours = positions + kColourOffset;
    extra = positions + kExtraOffset;
}

// 00139ea8: flushes on a blend change or a full batch. sprite types: 0 texture, 1 linear gradient, 2 radial.
void BlSpriteRenderer_AddSpriteWithCustomBlendFactors(void* rendererIn, const blSprite& sprite,
    const blMat2x3& transform, u32 colour, const u8* pixels, blBlendFactor src, blBlendFactor dst)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (BlGraphics_GetSrcBlendFactor() != src || BlGraphics_GetDstBlendFactor() != dst) {
        BlSpriteRenderer_Flush(renderer);
        BlGraphics_SetBlendFactors(src, dst);
    }
    if (renderer->count >= renderer->capacity)
        BlSpriteRenderer_Flush(renderer);
    u8* positions;
    u8* uvs;
    u8* colours;
    u8* extra;
    u32 stride;
    L_NextVertices(renderer, positions, uvs, colours, extra, stride);
    if (sprite.type == 1)
        L_AddLinearGradientSprite(renderer, positions, uvs, colours, extra, stride, sprite, transform, colour);
    else if (sprite.type == 0)
        L_AddTextureSprite(renderer, positions, uvs, colours, extra, stride, sprite, transform, colour);
    else if (sprite.type == 2)
        L_AddRadialGradientSprite(renderer, positions, uvs, colours, extra, stride, sprite, transform, colour);
}

// 00139e3c: the first of the colours; empty sprites are skipped.
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blMat2x3& transform,
    const u32* colours, const u8* pixels, blBlendMode blend)
{
    if (sprite.size.x == 0.0f || sprite.size.y == 0.0f)
        return;
    blBlendFactor src = static_cast<blBlendFactor>(1);
    blBlendFactor dst = static_cast<blBlendFactor>(0);
    BlGraphics_GetBlendModeFactors(blend, &src, &dst);
    BlSpriteRenderer_AddSpriteWithCustomBlendFactors(renderer, sprite, transform, colours[0], pixels, src, dst);
}

// 0013a7e4
void BlSpriteRenderer_AddSprite(void* rendererIn, const blSprite& sprite, const blMat2x3& transform, u32 colour,
    const u8* pixels, blBlendMode blend)
{
    if (sprite.size.x == 0.0f || sprite.size.y == 0.0f)
        return;
    blBlendFactor src = static_cast<blBlendFactor>(1);
    blBlendFactor dst = static_cast<blBlendFactor>(0);
    BlGraphics_GetBlendModeFactors(blend, &src, &dst);
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    if (BlGraphics_GetSrcBlendFactor() != src || BlGraphics_GetDstBlendFactor() != dst) {
        BlSpriteRenderer_Flush(renderer);
        BlGraphics_SetBlendFactors(src, dst);
    }
    if (renderer->count >= renderer->capacity)
        BlSpriteRenderer_Flush(renderer);
    u8* positions;
    u8* uvs;
    u8* colours;
    u8* extra;
    u32 stride;
    L_NextVertices(renderer, positions, uvs, colours, extra, stride);
    if (sprite.type == 1)
        L_AddLinearGradientSprite(renderer, positions, uvs, colours, extra, stride, sprite, transform, colour);
    else if (sprite.type == 0)
        L_AddTextureSprite(renderer, positions, uvs, colours, extra, stride, sprite, transform, colour);
    else if (sprite.type == 2)
        L_AddRadialGradientSprite(renderer, positions, uvs, colours, extra, stride, sprite, transform, colour);
}

// the sprite's centre for a position at the given anchor of the sprite.
static blMat2x3 L_AnchoredMatrix(const blSprite& sprite, const blVec2& position, bl2DAnchor anchor)
{
    blMat2x3 matrix;
    matrix.a = 1.0f;
    matrix.b = 0.0f;
    matrix.c = 0.0f;
    matrix.d = 1.0f;
    matrix.tx = position.x;
    matrix.ty = position.y;
    switch (anchor) {
    case kBlAnchorTopLeft:
        matrix.tx = matrix.tx + sprite.size.x * 0.5f;
        matrix.ty = matrix.ty - sprite.size.y * 0.5f;
        break;
    case kBlAnchorTop:
        matrix.ty = matrix.ty - sprite.size.y * 0.5f;
        break;
    case kBlAnchorTopRight:
        matrix.tx = matrix.tx - sprite.size.x * 0.5f;
        matrix.ty = matrix.ty - sprite.size.y * 0.5f;
        break;
    case kBlAnchorLeft:
        matrix.tx = matrix.tx + sprite.size.x * 0.5f;
        break;
    case kBlAnchorRight:
        matrix.tx = matrix.tx - sprite.size.x * 0.5f;
        break;
    case kBlAnchorBottomLeft:
        matrix.tx = matrix.tx + sprite.size.x * 0.5f;
        matrix.ty = matrix.ty + sprite.size.y * 0.5f;
        break;
    case kBlAnchorBottom:
        matrix.ty = matrix.ty + sprite.size.y * 0.5f;
        break;
    case kBlAnchorBottomRight:
        matrix.tx = matrix.tx - sprite.size.x * 0.5f;
        matrix.ty = matrix.ty + sprite.size.y * 0.5f;
        break;
    default:
        break;
    }
    return matrix;
}

// 001379f0
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blVec2& position, bl2DAnchor anchor,
    u32 colour, const u8* pixels, blBlendMode blend)
{
    if (sprite.size.x == 0.0f || sprite.size.y == 0.0f)
        return;
    blMat2x3 matrix = L_AnchoredMatrix(sprite, position, anchor);
    BlSpriteRenderer_AddSprite(renderer, sprite, matrix, colour, pixels, blend);
}

// 00137c40
void BlSpriteRenderer_AddSprite(void* renderer, const blSprite& sprite, const blVec2& position, bl2DAnchor anchor,
    const u32* colours, const u8* pixels, blBlendMode blend)
{
    if (sprite.size.x == 0.0f || sprite.size.y == 0.0f)
        return;
    blMat2x3 matrix = L_AnchoredMatrix(sprite, position, anchor);
    BlSpriteRenderer_AddSprite(renderer, sprite, matrix, colours, pixels, blend);
}

// a position moved from the anchor point to the top left of a size.
static void L_AnchorToTopLeft(blVec2& position, const blVec2& size, bl2DAnchor anchor)
{
    switch (anchor) {
    case kBlAnchorTop:
        position.x = position.x - size.x * 0.5f;
        break;
    case kBlAnchorTopRight:
        position.x = position.x - size.x;
        break;
    case kBlAnchorLeft:
        position.y = position.y + size.y * 0.5f;
        break;
    case kBlAnchorCenter:
        position.y = position.y + size.y * 0.5f;
        position.x = position.x - size.x * 0.5f;
        break;
    case kBlAnchorRight:
        position.y = position.y + size.y * 0.5f;
        position.x = position.x - size.x;
        break;
    case kBlAnchorBottomLeft:
        position.y = position.y + size.y;
        break;
    case kBlAnchorBottom:
        position.y = position.y + size.y;
        position.x = position.x - size.x * 0.5f;
        break;
    case kBlAnchorBottomRight:
        position.y = position.y + size.y;
        position.x = position.x - size.x;
        break;
    default:
        break;
    }
}

// 00138f2c: a left cap, a stretched middle and a right cap side by side, width wide, rounded to whole pixels and
// drawn with clamped vertices. one flush check covers all three quads, as in the original.
void BlSpriteRenderer_DrawThreePatch(void* rendererIn, const blThreePatch& patch, const blVec2& position,
    bl2DAnchor anchor, f32 width, const u32* colours, f32 scale)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    int clamped = renderer->clampedVertices;
    renderer->clampedVertices = 1;
    if (renderer->count >= renderer->capacity)
        BlSpriteRenderer_Flush(renderer);
    f32 height = patch[1]->size.y * scale;
    blVec2 at = position;
    blVec2 size = {width, height};
    L_AnchorToTopLeft(at, size, anchor);
    at.x = static_cast<f32>(BlRound(at.x));
    at.y = static_cast<f32>(BlRound(at.y));
    size.x = static_cast<f32>(BlRound(size.x));
    size.y = static_cast<f32>(BlRound(size.y));
    u32 stride = renderer->pMaterial->vertexSize;
    f32 xs[4];
    xs[0] = at.x;
    xs[1] = at.x + patch[0]->size.x * scale;
    xs[2] = (at.x + size.x) - patch[2]->size.x * scale;
    xs[3] = at.x + size.x;
    for (u32 i = 0; i < 4; i++)
        xs[i] = static_cast<f32>(BlRound(xs[i]));
    for (u32 part = 0; part < 3; part++) {
        u8* positions;
        u8* uvs;
        u8* cornerColours;
        u8* extra;
        L_NextVertices(renderer, positions, uvs, cornerColours, extra, stride);
        const blSprite* sprite = patch[part];
        blRect quad;
        quad.min.x = xs[part];
        quad.max.x = xs[part + 1];
        if (part == 1 && renderer->widenMiddle != 0) {
            quad.min.x = quad.min.x - 1.0f;
            quad.max.x = quad.max.x + 1.0f;
        }
        quad.min.y = at.y - sprite->size.y * scale;
        quad.max.y = at.y;
        L_AddTextureSprite(renderer, positions, uvs, cornerColours, extra, stride, *sprite, quad, colours);
    }
    renderer->clampedVertices = clamped;
}

// 00138eec: one colour on every corner.
void BlSpriteRenderer_DrawThreePatch(void* renderer, const blThreePatch& patch, const blVec2& position,
    bl2DAnchor anchor, f32 width, u32 colour, f32 scale)
{
    u32 colours[4] = {colour, colour, colour, colour};
    BlSpriteRenderer_DrawThreePatch(renderer, patch, position, anchor, width, colours, scale);
}

// 001394b8: corners keep their size, edges stretch, the centre fills; the middle column and row are widened by
// a texel when the renderer asks for it. the left anchor leaves the position as it is, as in the original.
void BlSpriteRenderer_DrawNinePatch(void* rendererIn, const blNinePatch& patch, const blVec2& position,
    bl2DAnchor anchor, const blVec2& size, u32 colour, f32 scale)
{
    SSpriteRenderer* renderer = static_cast<SSpriteRenderer*>(rendererIn);
    int clamped = renderer->clampedVertices;
    renderer->clampedVertices = 1;
    if (renderer->count >= renderer->capacity)
        BlSpriteRenderer_Flush(renderer);
    blVec2 at = position;
    if (anchor != kBlAnchorLeft)
        L_AnchorToTopLeft(at, size, anchor);
    at.x = static_cast<f32>(BlRound(at.x));
    at.y = static_cast<f32>(BlRound(at.y));
    blVec2 dims;
    dims.x = static_cast<f32>(BlRound(size.x));
    dims.y = static_cast<f32>(BlRound(size.y));
    u32 stride = renderer->pMaterial->vertexSize;
    f32 outerXs[4] = {at.x, at.x + patch[0]->size.x * scale, (at.x + dims.x) - patch[2]->size.x * scale,
        at.x + dims.x};
    f32 middleXs[4] = {at.x, at.x + patch[3]->size.x * scale, (at.x + dims.x) - patch[5]->size.x * scale,
        at.x + dims.x};
    f32 ys[4] = {at.y, at.y - patch[0]->size.y * scale, (at.y - dims.y) + patch[6]->size.y * scale, at.y - dims.y};
    for (u32 i = 0; i < 4; i++) {
        outerXs[i] = static_cast<f32>(BlRound(outerXs[i]));
        ys[i] = static_cast<f32>(BlRound(ys[i]));
        middleXs[i] = static_cast<f32>(BlRound(middleXs[i]));
    }
    for (u32 part = 0; part < 9; part++) {
        u32 row = part / 3;
        u32 column = part % 3;
        const f32* xs = row == 1 ? middleXs : outerXs;
        u8* positions;
        u8* uvs;
        u8* colours;
        u8* extra;
        L_NextVertices(renderer, positions, uvs, colours, extra, stride);
        blRect quad;
        quad.min.x = xs[column];
        quad.min.y = ys[row + 1];
        quad.max.x = xs[column + 1];
        quad.max.y = ys[row];
        if (renderer->widenMiddle != 0) {
            if (column == 1) {
                quad.min.x = quad.min.x - 1.0f;
                quad.max.x = quad.max.x + 1.0f;
            }
            if (row == 1) {
                quad.min.y = quad.min.y - 1.0f;
                quad.max.y = quad.max.y + 1.0f;
            }
        }
        L_AddTextureSprite(renderer, positions, uvs, colours, extra, stride, *patch[part], quad, colour);
    }
    renderer->clampedVertices = clamped;
}


// 00139470: a patch filling rect.
void BlSpriteRenderer_DrawNinePatch(void* renderer, const blNinePatch& patch, const blRect& rect, u32 colour, f32 scale)
{
    blVec2 position;
    BlGetAnchorPointInRect(rect, kBlAnchorTopLeft, position);
    blVec2 size = BlRectDims(rect);
    BlSpriteRenderer_DrawNinePatch(renderer, patch, position, kBlAnchorTopLeft, size, colour, scale);
}

// twice the area of the quad's two triangles (p0 p1 p2 and p1 p2 p3), each taken as positive.
static f32 L_QuadArea(const blVec2* p)
{
    blVec2 a = p[1] - p[0];
    blVec2 b = p[2] - p[0];
    f32 area = BlAbs(a.x * b.y - a.y * b.x);
    a = p[2] - p[1];
    b = p[3] - p[1];
    return area + BlAbs(a.x * b.y - a.y * b.x);
}

// 00139fac: the screen area a sprite covers (summed cross products, not halved). gradient and texture sprites use
// their quad, radial sprites their four quads.
f32 BlSpriteRenderer_CalcRenderedAreaOfSprite(void* renderer, const blSprite& sprite, const blMat2x3& transform)
{
    f32 area = 0.0f;
    blVec2 points[4];
    if (sprite.type == 1 || sprite.type == 0) {
        for (u32 i = 0; i < 4; i++) {
            blVec2 corner = {sprite.verts[i * 2], sprite.verts[i * 2 + 1]};
            points[i] = transform * corner;
        }
        area = area + L_QuadArea(points);
    } else if (sprite.type == 2) {
        for (u32 quad = 0; quad < 4; quad++) {
            for (u32 i = 0; i < 4; i++)
                points[i] = transform * s_radialQuads[quad][i];
            area = area + L_QuadArea(points);
        }
    }
    return area;
}
