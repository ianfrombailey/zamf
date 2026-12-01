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

// a quarter of the radius progress bar: its positions and texture coordinates as rects.
struct SRadiusQuarter {
    blRect position;
    blRect uv;
};

// writes one piece of the radius progress bar at vertex index (the four corners in the order given), colours it,
// moves it by the global matrix and counts it. after a flush the pointers start again at the batch start but the
// vertex index keeps counting, as in the original.
static void L_AddRadiusPiece(SSpriteRenderer* renderer, u8*& positions, u8*& uvs, u8*& colours, u32 stride,
    u32& index, u32 colour, const blVec2* corners, const blVec2* uvCorners)
{
    for (u32 i = 0; i < 4; i++) {
        L_SetVec2(positions + stride * (index + i), corners[i].x, corners[i].y);
        L_SetVec2(uvs + stride * (index + i), uvCorners[i].x, uvCorners[i].y);
    }
    for (u32 i = 0; i < 4; i++)
        *reinterpret_cast<u32*>(colours + stride * (index + i)) = colour;
    if (renderer->globalMatrix != 0) {
        for (u32 i = 0; i < 4; i++) {
            f32* position = reinterpret_cast<f32*>(positions + stride * (index + i));
            blVec2 point = {position[0], position[1]};
            blVec2 moved = renderer->matrix * point;
            position[0] = moved.x;
            position[1] = moved.y;
        }
    }
    index += 4;
    renderer->count++;
    if (renderer->count >= renderer->capacity) {
        BlSpriteRenderer_Flush(renderer);
        positions = renderer->pVertices + stride * renderer->count * 4;
        uvs = positions + kUVOffset;
        colours = positions + kColourOffset;
    }
}

// tan of a share of a full turn.
static f32 L_TanTurn(f32 share)
{
    return static_cast<f32>(tan(static_cast<double>(share * 360.0f * 3.14159f / 180.0f)));
}

// 0013a92c: the sprite drawn as a clockwise wipe of progress (0 to 1), a quarter at a time (top right, bottom
// right, bottom left, top left in the sprite's own corner order), each in two triangles and then whole. the pixels
// are not used.
void BlSpriteRenderer_AddRadiusProgressBarSprite(void* rendererIn, const blSprite& sprite, const blMat2x3& transform,
    u32 colour, const u8* pixels, blBlendMode blend, f32 progress)
{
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
    u32 stride = renderer->pMaterial->vertexSize;
    u8* positions = renderer->pVertices + stride * renderer->count * 4;
    u8* uvs = positions + kUVOffset;
    u8* colours = positions + kColourOffset;
    for (u32 i = 0; i < 4; i++) {
        blVec2 corner = {sprite.verts[i * 2], sprite.verts[i * 2 + 1]};
        blVec2 point = transform * corner;
        L_SetVec2(positions + stride * i, point.x, point.y);
    }
    for (u32 i = 0; i < 4; i++)
        L_SetVec2(uvs + stride * i, sprite.uvs[i * 2], sprite.uvs[i * 2 + 1]);

    // the box from vertex 2 to vertex 1; its size is taken before any clipping.
    const f32* v2 = reinterpret_cast<const f32*>(positions + stride * 2);
    const f32* v1 = reinterpret_cast<const f32*>(positions + stride);
    const f32* t2 = reinterpret_cast<const f32*>(uvs + stride * 2);
    const f32* t1 = reinterpret_cast<const f32*>(uvs + stride);
    blRect box = {{v2[0], v2[1]}, {v1[0], v1[1]}};
    blRect uvBox = {{t2[0], t2[1]}, {t1[0], t1[1]}};
    blVec2 size = {box.max.x - box.min.x, box.max.y - box.min.y};
    blVec2 uvSize = {uvBox.max.x - uvBox.min.x, uvBox.max.y - uvBox.min.y};

    if (renderer->clipping != 0) {
        blRect quad = {{sprite.verts[4], sprite.verts[5]}, {sprite.verts[2], sprite.verts[3]}};
        quad = transform * quad;
        blRect clipped;
        if (!BlIntersect(quad, renderer->clipRect, clipped))
            return;
        L_SetVec2(positions + stride * 2, clipped.min.x, clipped.min.y);
        L_SetVec2(positions + stride * 3, clipped.max.x, clipped.min.y);
        L_SetVec2(positions, clipped.min.x, clipped.max.y);
        L_SetVec2(positions + stride, clipped.max.x, clipped.max.y);
        blRect uv = {{sprite.uvs[4], sprite.uvs[5]}, {sprite.uvs[2], sprite.uvs[3]}};
        if (clipped != quad) {
            blVec2 dims = BlRectDims(quad);
            f32 left = (clipped.min.x - quad.min.x) / dims.x;
            f32 right = (clipped.max.x - quad.min.x) / dims.x;
            f32 top = (clipped.min.y - quad.min.y) / dims.y;
            f32 bottom = (clipped.max.y - quad.min.y) / dims.y;
            blVec2 uvDims = BlRectDims(uv);
            blRect cut;
            cut.min.x = uv.min.x + left * uvDims.x;
            cut.min.y = uv.min.y + top * uvDims.y;
            cut.max.x = uv.min.x + right * uvDims.x;
            cut.max.y = uv.min.y + bottom * uvDims.y;
            uv = cut;
        }
        L_SetVec2(uvs + stride * 2, uv.min.x, uv.min.y);
        L_SetVec2(uvs + stride * 3, uv.max.x, uv.min.y);
        L_SetVec2(uvs, uv.min.x, uv.max.y);
        L_SetVec2(uvs + stride, uv.max.x, uv.max.y);
        box = clipped;
        uvBox = uv;
    }

    blVec2 centre = {BlMin(box.min.x + size.x / 2.0f, box.max.x), BlMin(box.min.y + size.y / 2.0f, box.max.y)};
    blVec2 uvCentre = {BlMin(uvBox.min.x + uvSize.x / 2.0f, uvBox.max.x),
        BlMin(uvBox.min.y + uvSize.y / 2.0f, uvBox.max.y)};
    SRadiusQuarter quarters[4];
    quarters[0].position = {{BlClamp(centre.x, box.min.x, box.max.x), BlClamp(centre.y, box.min.y, box.max.y)},
        box.max};
    quarters[0].uv = {uvCentre, uvBox.max};
    quarters[1].position = {{centre.x, box.min.y}, {box.max.x, centre.y}};
    quarters[1].uv = {{uvCentre.x, uvBox.min.y}, {uvBox.max.x, uvCentre.y}};
    quarters[2].position = {{box.min.x, centre.y}, {centre.x, box.max.y}};
    quarters[2].uv = {{uvBox.min.x, uvCentre.y}, {uvCentre.x, uvBox.max.y}};
    quarters[3].position = {box.min, centre};
    quarters[3].uv = {uvBox.min, uvCentre};

    u32 index = 0;
    blVec2 p[4];
    blVec2 t[4];

    // top right
    const blRect& q0 = quarters[0].position;
    const blRect& u0 = quarters[0].uv;
    if (progress <= 0.125f && q0.max != q0.min) {
        f32 x = BlMin(q0.max.x, q0.min.x + L_TanTurn(progress) * size.x * 0.5f);
        f32 u = BlMin(u0.max.x, u0.min.x + L_TanTurn(progress) * uvSize.x * 0.5f);
        p[2] = q0.min; p[3] = {x, box.max.y}; p[0] = {q0.min.x, q0.max.y}; p[1] = {x, box.max.y};
        t[2] = u0.min; t[3] = {u, u0.max.y}; t[0] = {u0.min.x, u0.max.y}; t[1] = {u, u0.max.y};
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress < 0.25f && progress > 0.125f && q0.max != q0.min) {
        f32 y = BlMin(q0.max.y, q0.min.y + L_TanTurn(0.25f - progress) * size.y * 0.5f);
        f32 v = BlMin(u0.max.y, u0.min.y + L_TanTurn(0.25f - progress) * uvSize.y * 0.5f);
        p[2] = q0.min; p[3] = {q0.max.x, y}; p[0] = {q0.min.x, q0.max.y}; p[1] = q0.max;
        t[2] = u0.min; t[3] = {u0.max.x, v}; t[0] = {u0.min.x, u0.max.y}; t[1] = u0.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress >= 0.25f && q0.max != q0.min) {
        p[2] = q0.min; p[3] = {q0.max.x, q0.min.y}; p[0] = {q0.min.x, q0.max.y}; p[1] = q0.max;
        t[2] = u0.min; t[3] = {u0.max.x, u0.min.y}; t[0] = {u0.min.x, u0.max.y}; t[1] = u0.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }

    // bottom right
    const blRect& q1 = quarters[1].position;
    const blRect& u1 = quarters[1].uv;
    if (progress <= 0.375f && progress > 0.25f && q1.max != q1.min) {
        f32 y = BlMin(q1.max.y, q1.min.y - L_TanTurn(progress - 0.25f) * size.y * 0.5f);
        f32 v = BlMin(u1.max.y, u1.min.y - L_TanTurn(progress - 0.25f) * uvSize.y * 0.5f);
        p[2] = centre; p[3] = q1.max; p[0] = centre; p[1] = {q1.max.x, y};
        t[2] = uvCentre; t[3] = u1.max; t[0] = uvCentre; t[1] = {u1.max.x, v};
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress < 0.5f && progress > 0.375f && q1.max != q1.min) {
        f32 x = BlMin(q1.max.x, q1.min.x + L_TanTurn(0.5f - progress) * size.x * 0.5f);
        f32 u = BlMin(u1.max.x, u1.min.x + L_TanTurn(0.5f - progress) * uvSize.x * 0.5f);
        p[2] = {x, q1.min.y}; p[3] = {q1.max.x, q1.min.y}; p[0] = centre; p[1] = q1.max;
        t[2] = {u, u1.min.y}; t[3] = {u1.max.x, u1.min.y}; t[0] = uvCentre; t[1] = u1.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress >= 0.5f && q1.max != q1.min) {
        p[2] = q1.min; p[3] = {q1.max.x, q1.min.y}; p[0] = {q1.min.x, q1.max.y}; p[1] = q1.max;
        t[2] = u1.min; t[3] = {u1.max.x, u1.min.y}; t[0] = {u1.min.x, u1.max.y}; t[1] = u1.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }

    // bottom left
    const blRect& q3 = quarters[3].position;
    const blRect& u3 = quarters[3].uv;
    if (progress <= 0.625f && progress > 0.5f && q3.max != q3.min) {
        f32 x = BlMin(q3.max.x, q3.min.x - L_TanTurn(progress - 0.5f) * size.x * 0.5f);
        f32 u = BlMin(u3.max.x, u3.min.x - L_TanTurn(progress - 0.5f) * uvSize.x * 0.5f);
        p[2] = {x, q3.min.y}; p[3] = {centre.x, q3.min.y}; p[0] = centre; p[1] = centre;
        t[2] = {u, u3.min.y}; t[3] = {uvCentre.x, u3.min.y}; t[0] = uvCentre; t[1] = uvCentre;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress < 0.75f && progress > 0.625f && q3.max != q3.min) {
        f32 y = BlMin(q3.max.y, q3.min.y - L_TanTurn(0.75f - progress) * size.y * 0.5f);
        f32 v = BlMin(u3.max.y, u3.min.y - L_TanTurn(0.75f - progress) * uvSize.y * 0.5f);
        p[2] = q3.min; p[3] = {q3.max.x, q3.min.y}; p[0] = {q3.min.x, y}; p[1] = q3.max;
        t[2] = u3.min; t[3] = {u3.max.x, u3.min.y}; t[0] = {u3.min.x, v}; t[1] = u3.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress >= 0.75f && q3.max != q3.min) {
        p[2] = q3.min; p[3] = {q3.max.x, q3.min.y}; p[0] = {q3.min.x, q3.max.y}; p[1] = q3.max;
        t[2] = u3.min; t[3] = {u3.max.x, u3.min.y}; t[0] = {u3.min.x, u3.max.y}; t[1] = u3.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }

    // top left
    const blRect& q2 = quarters[2].position;
    const blRect& u2 = quarters[2].uv;
    if (progress <= 0.875f && progress > 0.75f && q2.max != q2.min) {
        f32 y = BlMin(q2.max.y, q2.min.y + L_TanTurn(progress - 0.75f) * size.y * 0.5f);
        f32 v = BlMin(u2.max.y, u2.min.y + L_TanTurn(progress - 0.75f) * uvSize.y * 0.5f);
        p[2] = q2.min; p[3] = centre; p[0] = {q2.min.x, y}; p[1] = {q2.min.x, y};
        t[2] = u2.min; t[3] = uvCentre; t[0] = {u2.min.x, v}; t[1] = {u2.min.x, v};
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress > 0.875f && progress < 1.0f && q2.max != q2.min) {
        f32 x = BlMin(q2.max.x, q2.min.x - L_TanTurn(1.0f - progress) * size.x * 0.5f);
        f32 u = BlMin(u2.max.x, u2.min.x - L_TanTurn(1.0f - progress) * uvSize.x * 0.5f);
        p[2] = q2.min; p[3] = centre; p[0] = {q2.min.x, q2.max.y}; p[1] = {x, q2.max.y};
        t[2] = u2.min; t[3] = uvCentre; t[0] = {u2.min.x, u2.max.y}; t[1] = {u, u2.max.y};
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
    if (progress == 1.0f) {
        p[2] = q2.min; p[3] = centre; p[0] = {q2.min.x, q2.max.y}; p[1] = q2.max;
        t[2] = u2.min; t[3] = uvCentre; t[0] = {u2.min.x, u2.max.y}; t[1] = u2.max;
        L_AddRadiusPiece(renderer, positions, uvs, colours, stride, index, colour, p, t);
    }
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
