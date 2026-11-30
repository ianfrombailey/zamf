#include "bl_fontrenderer.h"

#include "GLES2/gl2.h"
#include "bl_colour.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_guardedarray.h"
#include "bl_material.h"
#include "bl_resourcemgr.h"
#include "bl_spriterenderer.h"
#include "bl_textureatlas.h"
#include "bl_ttfont.h"

#include <cstdlib>

// ARM size 0x14.
struct SFontRenderedIcon {
    const blFontIconType* pType; // 0x00
    blVec2 position;             // 0x04
    blVec2 scale;                // 0x0c
};

// ARM size 0xd34.
struct SFontRenderer {
    u32 capacity;                // 0x00
    u32 unknown4;                // 0x04
    u8* pVertices;               // 0x08: 4 vertices of 16 bytes per glyph
    u16* pIndices;               // 0x0c
    const blTTFont* pFont;       // 0x10
    blMaterial* pMaterial;       // 0x14
    u32 count;                   // 0x18
    const blTextureAtlas* pIconAtlas; // 0x1c
    blMaterial* pIconMaterial;   // 0x20
    int iconMode;                // 0x24
    u32 iconId;                  // 0x28
    u32 iconTypeCount;           // 0x2c
    blGuardedArray<blFontIconType, 64> iconTypes;      // 0x30
    u32 renderedIconCount;       // 0x830
    blGuardedArray<SFontRenderedIcon, 64> renderedIcons; // 0x834
};

// 0010d0ec: the glyph for a character code, else the space, else the first glyph.
const blGlyph* BlFontUtil_FindGlyphByID(const blTTFont* font, u32 id)
{
    for (u32 level = 0; level < font->lookupLevelCount; level++) {
        if (font->ppLookups[level][id & 0xff].code == id)
            return &font->pGlyphs[font->ppLookups[level][id & 0xff].glyph];
    }
    if (id == 0x20)
        return font->pGlyphs;
    return BlFontUtil_FindGlyphByID(font, 0x20);
}

// 0010d170
inline blVec2& operator+=(blVec2& a, const blVec2& b)
{
    a = a + b;
    return a;
}

// 0010d198: the product of each axis (not a cross product).
blVec2 BlVec2_Cross(const blVec2& a, const blVec2& b)
{
    blVec2 result;
    result.x = a.x * b.x;
    result.y = a.y * b.y;
    return result;
}

// 0010d288: 0 for a continuation byte.
u32 BlFontRenderer_GetUTF8EncodedCharLength(u8 lead)
{
    if ((lead & 0x80) == 0)
        return 1;
    if ((lead & 0xe0) == 0xc0)
        return 2;
    if ((lead & 0xf0) == 0xe0)
        return 3;
    if ((lead & 0xf8) == 0xf0)
        return 4;
    if ((lead & 0xfc) == 0xf8)
        return 5;
    return 0;
}

// 0010d2f4
u32 BlFontRenderer_GetUTF8GlyphId(const char* text)
{
    u32 length = BlFontRenderer_GetUTF8EncodedCharLength(static_cast<u8>(*text));
    if (length == 0 || *text == '\0')
        return 0;
    if (length == 1)
        return static_cast<u8>(*text);
    u32 id = static_cast<u8>(*text) & (0x7f >> length);
    while (true) {
        text++;
        length--;
        if (length == 0)
            break;
        id = (static_cast<u8>(*text) & 0x3f) | id << 6;
    }
    return id;
}

// 0010d37c
const blFontIconType* BlFontRenderer_GetFontIconByName(void* rendererIn, u32 id)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    for (u32 i = 0; i < renderer->iconTypeCount; i++) {
        if (renderer->iconTypes[i].id == id)
            return &renderer->iconTypes[i];
    }
    return nullptr;
}

// 0010d3e4
void BlFontRenderer_ResetIconSource(void* rendererIn, const blTextureAtlas* atlas, blMaterial* material)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    for (u32 i = 0; i < 0x40; i++) {
        blFontIconType& type = renderer->iconTypes[i];
        type.id = 0;
        type.width = 0;
        type.pSprite = nullptr;
        type.padding.x = 0.0f;
        type.padding.y = 0.0f;
        type.scale.x = 0.0f;
        type.scale.y = 0.0f;
    }
    for (u32 i = 0; i < 0x40; i++) {
        SFontRenderedIcon& icon = renderer->renderedIcons[i];
        icon.pType = nullptr;
        icon.scale.x = 0.0f;
        icon.scale.y = 0.0f;
        icon.position.x = 0.0f;
        icon.position.y = 0.0f;
    }
    renderer->pIconAtlas = atlas;
    renderer->pIconMaterial = material;
    renderer->iconTypeCount = 0;
    renderer->renderedIconCount = 0;
}

// 0010d514: on device type 7 the width goes through doubles with twice the sprite width.
blErrorCode BlFontRenderer_AddIconType(void* rendererIn, u32 id, blVec2 scale, blIconAlign align,
    const blVec2& padding, int extraWidth)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    if (renderer->pIconAtlas == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->iconTypeCount >= 0x40)
        return BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
    blFontIconType& type = renderer->iconTypes[renderer->iconTypeCount];
    type.id = id;
    type.scale = scale;
    type.pSprite = BlTextureAtlas_GetSpriteByName(renderer->pIconAtlas, id);
    if (type.pSprite == nullptr)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    type.padding = padding;
    u32 width;
    if (BlGetDeviceType() == 7) {
        double spriteWidth = type.pSprite->size.x;
        width = static_cast<u32>(static_cast<double>(extraWidth) + (spriteWidth + spriteWidth));
    } else {
        width = static_cast<u32>(static_cast<f32>(extraWidth) + type.pSprite->size.x);
    }
    type.width = width;
    type.align = align;
    renderer->iconTypeCount++;
    return kBlErrorSuccess;
}

// 0010d66c
void BlFontRenderer_Destroy(void* rendererIn)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    if (renderer->pVertices != nullptr)
        free(renderer->pVertices);
    if (renderer->pIndices != nullptr)
        free(renderer->pIndices);
    if (renderer != nullptr)
        free(renderer);
}

// 0010d6ac: capacity glyphs in one strip with degenerate joins.
void* BlFontRenderer_Create(u32 capacity)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(malloc(sizeof(SFontRenderer)));
    if (renderer == nullptr)
        return nullptr;
    renderer->capacity = capacity;
    renderer->pVertices = static_cast<u8*>(malloc(capacity << 6));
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
    renderer->count = 0;
    renderer->iconMode = 0;
    return renderer;
}

// 0010d8ac
int BlFontRenderer_Begin(void* rendererIn, blMaterial* material, const blTTFont* font)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    renderer->pFont = font;
    renderer->pMaterial = material;
    return 0;
}

// 0010d8cc
blErrorCode BlFontRenderer_Flush(void* rendererIn)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->pMaterial == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    if (renderer->count == 0)
        return kBlErrorSuccess;
    BlMaterial_SetTexture(renderer->pMaterial, 0, renderer->pFont->pTexture, kBlTextureFilterLinear,
        kBlTextureFilterLinear);
    BlMaterial_Begin(renderer->pMaterial);
    BlMaterial_SetAttributeData(renderer->pMaterial, renderer->pVertices, renderer->pMaterial->vertexSize);
    glDrawElements(GL_TRIANGLE_STRIP, renderer->count * 6 - 2, GL_UNSIGNED_SHORT, renderer->pIndices);
    BlMaterial_End(renderer->pMaterial);
    renderer->count = 0;
    return kBlErrorSuccess;
}

// 0010d9a4
blErrorCode BlFontRenderer_End(void* rendererIn)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (renderer->pMaterial == nullptr)
        return BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
    blErrorCode error = BlFontRenderer_Flush(renderer);
    if (error != kBlErrorSuccess)
        return error;
    renderer->pMaterial = nullptr;
    renderer->pFont = nullptr;
    return kBlErrorSuccess;
}

// 0010da24
int BlFontRenderer_IsIconMode(void* renderer)
{
    if (renderer == nullptr)
        return 0;
    return static_cast<SFontRenderer*>(renderer)->iconMode;
}

// 0010da40: in icon mode every character draws icon id.
blErrorCode BlFontRenderer_SwitchMode(void* rendererIn, u32 id, int iconMode)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    if (renderer == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    renderer->iconMode = iconMode;
    renderer->iconId = iconMode == 0 ? 0 : id;
    return kBlErrorSuccess;
}

// 0010da94: draws icon id through the sprite renderer at the cursor and moves the cursor past it. the rendered
// icon slot is filled but its count never moves, and the renderer leaves icon mode, as in the original.
static void L_BlFontRenderer_DrawIcon(SFontRenderer* renderer, void* spriteRenderer, const blMat2x3& transform,
    const blRect* clip, u32 id, const blVec2& scale, blVec2& cursor, u32 colour)
{
    if (spriteRenderer == nullptr)
        return;
    const blFontIconType* type = BlFontRenderer_GetFontIconByName(renderer, id);
    if (type == nullptr)
        return;
    SFontRenderedIcon& icon = renderer->renderedIcons[renderer->renderedIconCount];
    icon.pType = type;
    icon.scale = BlVec2_Cross(type->scale, scale);
    blMat2x3 matrix = transform;
    matrix.a = icon.scale.x;
    matrix.d = icon.scale.y;
    blVec2 offset = cursor + type->padding;
    blVec2 at = {matrix.tx, matrix.ty};
    at += offset;
    if (type->align == 1 || type->align == 2) {
        at.x = at.x + type->pSprite->size.x * 0.5f * icon.scale.x;
        at.y = at.y + type->pSprite->size.y * 0.5f * icon.scale.y;
    } else if (type->align == 0) {
        at.x = at.x + type->pSprite->size.x * 0.5f * icon.scale.x;
        at.y = at.y - type->pSprite->size.y * 0.5f * icon.scale.y;
        at.y = at.y + static_cast<f32>(renderer->pFont->unknown18) * icon.scale.y;
    }
    icon.position = at;
    matrix.tx = at.x;
    matrix.ty = at.y;
    BlMaterial_SetTexture(renderer->pIconMaterial, 0, BlTextureAtlas_GetTexture(renderer->pIconAtlas),
        kBlTextureFilterLinear, kBlTextureFilterLinear);
    BlSpriteRenderer_Begin(spriteRenderer, renderer->pIconMaterial);
    if (clip != nullptr)
        BlSpriteRenderer_EnableClippingRect(spriteRenderer, *clip);
    BlSpriteRenderer_AddSprite(spriteRenderer, *type->pSprite, matrix, colour, nullptr, static_cast<blBlendMode>(4));
    if (clip != nullptr)
        BlSpriteRenderer_DisableClippingRect(spriteRenderer);
    BlSpriteRenderer_End(spriteRenderer);
    cursor.x = cursor.x + static_cast<f32>(type->width) * type->scale.x;
    renderer->iconMode = 0;
}

// 0010dd88
static void L_BlFontRenderer_DrawIcon(SFontRenderer* renderer, void* spriteRenderer, const blMat2x3& transform,
    u32 id, const blVec2& scale, blVec2& cursor, const u32* colour)
{
    L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, nullptr, id, scale, cursor, *colour);
}

static void L_SetVertex(u8* at, f32 x, f32 y)
{
    reinterpret_cast<f32*>(at)[0] = x;
    reinterpret_cast<f32*>(at)[1] = y;
}

// 0010ddbc: one glyph at the cursor (top colour on the top corners), then the cursor moves by its advance.
static void L_BlFontRenderer_AddGlyph(SFontRenderer* renderer, u32 id, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unused, blVec2& cursor)
{
    const blGlyph* glyph = BlFontUtil_FindGlyphByID(renderer->pFont, id);
    u32 stride = renderer->pMaterial->vertexSize;
    u8* positions = renderer->pVertices + stride * renderer->count * 4;
    u8* uvs = positions + 8;
    u8* colours = positions + 0x10;
    f32* corners[4];
    for (u32 i = 0; i < 4; i++)
        corners[i] = reinterpret_cast<f32*>(positions + i * stride);
    corners[0][0] = cursor.x + glyph->xOffset * scale.x;
    corners[0][1] = cursor.y + (static_cast<f32>(renderer->pFont->unknown18) - glyph->yOffset) * scale.y;
    corners[1][0] = corners[0][0];
    corners[1][1] = corners[0][1] - glyph->height * scale.y;
    corners[2][0] = corners[0][0] + glyph->width * scale.x;
    corners[2][1] = corners[0][1];
    corners[3][0] = corners[2][0];
    corners[3][1] = corners[1][1];
    for (u32 i = 0; i < 4; i++) {
        blVec2 point = {corners[i][0], corners[i][1]};
        blVec2 moved = transform * point;
        corners[i][0] = moved.x;
        corners[i][1] = moved.y;
    }
    const blTexture* texture = renderer->pFont->pTexture;
    f32 width = static_cast<f32>(texture->width);
    f32 height = static_cast<f32>(texture->height);
    L_SetVertex(uvs, (glyph->u + 0.0f) / width, (glyph->v + 0.0f) / height);
    L_SetVertex(uvs + stride, (glyph->u + 0.0f) / width, (glyph->v + glyph->height) / height);
    L_SetVertex(uvs + stride * 2, (glyph->u + glyph->width) / width, (glyph->v + 0.0f) / height);
    L_SetVertex(uvs + stride * 3, (glyph->u + glyph->width) / width, (glyph->v + glyph->height) / height);
    *reinterpret_cast<u32*>(colours) = colourTop;
    *reinterpret_cast<u32*>(colours + stride) = colourBottom;
    *reinterpret_cast<u32*>(colours + stride * 2) = colourTop;
    *reinterpret_cast<u32*>(colours + stride * 3) = colourBottom;
    cursor.x = cursor.x + static_cast<f32>(glyph->advance) * scale.x;
    renderer->count++;
}

// 0010e188: whether a quad touches the rect. the right edge is tested against the rect's max y and a corner is
// enough on y, as in the original. nothing calls it in this build.
static bool L_BlFontRenderer_QuadTouchesRect(const blVec2& left, const blVec2& unused, const blVec2& right,
    const blVec2& bottom, const blRect& rect)
{
    if (right.x < rect.min.x || left.x > rect.max.y)
        return false;
    return !(right.y < rect.min.y) || !(bottom.y > rect.max.y);
}

// 0010e22c: a glyph cut to clip; fade (left, right, top, bottom widths) lowers the alpha near those edges. a glyph
// outside the clip only moves the cursor, by its unscaled advance.
static void L_BlFontRenderer_AddClippedGlyph(SFontRenderer* renderer, u32 id, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unused, const blRect& clip, const blBorder* fade,
    blVec2& cursor)
{
    const blGlyph* glyph = BlFontUtil_FindGlyphByID(renderer->pFont, id);
    u32 stride = renderer->pMaterial->vertexSize;
    u8* positions = renderer->pVertices + stride * renderer->count * 4;
    u8* uvs = positions + 8;
    u8* colours = positions + 0x10;
    blRect quad;
    quad.min.x = cursor.x + glyph->xOffset * scale.x;
    quad.max.x = quad.min.x + glyph->width * scale.x;
    quad.max.y = cursor.y + (static_cast<f32>(renderer->pFont->unknown18) - glyph->yOffset) * scale.y;
    quad.min.y = quad.max.y - glyph->height * scale.y;
    quad = transform * quad;
    blRect cut;
    if (!BlIntersect(quad, clip, cut)) {
        cursor.x = cursor.x + static_cast<f32>(glyph->advance);
        return;
    }
    const blTexture* texture = renderer->pFont->pTexture;
    blRect uv;
    uv.min.x = (glyph->u + 0.0f) / static_cast<f32>(texture->width);
    uv.min.y = (glyph->v + glyph->height) / static_cast<f32>(texture->height);
    uv.max.x = (glyph->u + glyph->width) / static_cast<f32>(texture->width);
    uv.max.y = (glyph->v + 0.0f) / static_cast<f32>(texture->height);
    if (cut != quad) {
        blVec2 dims = BlRectDims(quad);
        f32 left = (cut.min.x - quad.min.x) / dims.x;
        f32 right = (cut.max.x - quad.min.x) / dims.x;
        f32 top = (cut.min.y - quad.min.y) / dims.y;
        f32 bottom = (cut.max.y - quad.min.y) / dims.y;
        blVec2 uvDims = BlRectDims(uv);
        blRect moved;
        moved.min.x = uv.min.x + left * uvDims.x;
        moved.max.x = uv.min.x + right * uvDims.x;
        moved.min.y = uv.min.y + top * uvDims.y;
        moved.max.y = uv.min.y + bottom * uvDims.y;
        uv = moved;
    }
    L_SetVertex(positions, cut.min.x, cut.max.y);
    L_SetVertex(positions + stride, cut.min.x, cut.min.y);
    L_SetVertex(positions + stride * 2, cut.max.x, cut.max.y);
    L_SetVertex(positions + stride * 3, cut.max.x, cut.min.y);
    L_SetVertex(uvs, uv.min.x, uv.max.y);
    L_SetVertex(uvs + stride, uv.min.x, uv.min.y);
    L_SetVertex(uvs + stride * 2, uv.max.x, uv.max.y);
    L_SetVertex(uvs + stride * 3, uv.max.x, uv.min.y);
    u32* c[4];
    for (u32 i = 0; i < 4; i++)
        c[i] = reinterpret_cast<u32*>(colours + i * stride);
    if (fade == nullptr) {
        *c[0] = colourTop;
        *c[1] = colourBottom;
        *c[2] = colourTop;
        *c[3] = colourBottom;
    } else {
        f32 alpha[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        if (fade->left > 0.0f) {
            alpha[0] = BlMin(alpha[0], (cut.min.x - clip.min.x) / fade->left);
            alpha[1] = BlMin(alpha[1], (cut.min.x - clip.min.x) / fade->left);
            alpha[2] = BlMin(alpha[2], (cut.max.x - clip.min.x) / fade->left);
            alpha[3] = BlMin(alpha[3], (cut.max.x - clip.min.x) / fade->left);
        }
        if (fade->right > 0.0f) {
            alpha[0] = BlMin(alpha[0], (clip.max.x - cut.min.x) / fade->right);
            alpha[1] = BlMin(alpha[1], (clip.max.x - cut.min.x) / fade->right);
            alpha[2] = BlMin(alpha[2], (clip.max.x - cut.max.x) / fade->right);
            alpha[3] = BlMin(alpha[3], (clip.max.x - cut.max.x) / fade->right);
        }
        if (fade->top > 0.0f) {
            alpha[0] = BlMin(alpha[0], (clip.max.y - cut.max.y) / fade->top);
            alpha[2] = BlMin(alpha[2], (clip.max.y - cut.max.y) / fade->top);
            alpha[1] = BlMin(alpha[1], (clip.max.y - cut.min.y) / fade->top);
            alpha[3] = BlMin(alpha[3], (clip.max.y - cut.min.y) / fade->top);
        }
        if (fade->bottom > 0.0f) {
            alpha[0] = BlMin(alpha[0], (cut.max.y - clip.min.y) / fade->bottom);
            alpha[2] = BlMin(alpha[2], (cut.max.y - clip.min.y) / fade->bottom);
            alpha[1] = BlMin(alpha[1], (cut.min.y - clip.min.y) / fade->bottom);
            alpha[3] = BlMin(alpha[3], (cut.min.y - clip.min.y) / fade->bottom);
        }
        u32 base[4] = {colourTop, colourBottom, colourTop, colourBottom};
        for (u32 i = 0; i < 4; i++) {
            *c[i] = base[i];
            if (alpha[i] != 1.0f)
                BlColour_SetA(*c[i], static_cast<u32>(alpha[i] * 255.0f));
        }
    }
    cursor.x = cursor.x + static_cast<f32>(glyph->advance) * scale.x;
    renderer->count++;
}

// 0010ec14
f32 BlFontRenderer_WriteLine(void* renderer, const u32* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, u32 maxChars)
{
    return BlFontRenderer_WriteLine(renderer, nullptr, text, transform, scale, colourTop, colourBottom, unknown,
        0xffffffff, maxChars);
}

// 0010ec50
f32 BlFontRenderer_WriteLine(void* renderer, const char* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, u32 maxChars)
{
    return BlFontRenderer_WriteLine(renderer, nullptr, text, transform, scale, colourTop, colourBottom, unknown,
        0xffffffff, maxChars);
}

// 0010ec8c: in icon mode each character counts the icon sprite's width.
u32 BlFontRenderer_GetLineLength(void* rendererIn, const char* text)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    u32 length = 0;
    for (const u8* c = reinterpret_cast<const u8*>(text); *c != 0; c++) {
        if (renderer->iconMode == 0) {
            length += BlFontUtil_FindGlyphByID(renderer->pFont, *c)->advance;
        } else {
            const blFontIconType* type = BlFontRenderer_GetFontIconByName(renderer, renderer->iconId);
            length = static_cast<u32>(static_cast<f32>(length) + type->pSprite->size.x);
        }
    }
    return length;
}

// 0010ed1c
u32 BlFontRenderer_GetLineLength(void* rendererIn, const u32* text)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    u32 length = 0;
    for (const u32* c = text; *c != 0; c++) {
        if (renderer->iconMode == 0) {
            length += BlFontUtil_FindGlyphByID(renderer->pFont, *c)->advance;
        } else {
            const blFontIconType* type = BlFontRenderer_GetFontIconByName(renderer, renderer->iconId);
            length = static_cast<u32>(static_cast<f32>(length) + type->pSprite->size.x);
        }
    }
    return length;
}

// 0010edac
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* renderer, const char* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, const blBorder& fade,
    u32 maxChars)
{
    return BlFontRenderer_WriteClippedLineWithFadedEdges(renderer, nullptr, text, transform, scale, colourTop,
        colourBottom, unknown, 0xffffffff, clip, fade, maxChars);
}

// 0010edf0
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* renderer, const u32* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, const blBorder& fade,
    u32 maxChars)
{
    return BlFontRenderer_WriteClippedLineWithFadedEdges(renderer, nullptr, text, transform, scale, colourTop,
        colourBottom, unknown, 0xffffffff, clip, fade, maxChars);
}

// 0010ee34
f32 BlFontRenderer_WriteClippedLine(void* renderer, const char* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, u32 maxChars)
{
    return BlFontRenderer_WriteClippedLine(renderer, nullptr, text, transform, scale, colourTop, colourBottom, unknown,
        0xffffffff, clip, maxChars);
}

// 0010ee74
f32 BlFontRenderer_WriteClippedLine(void* renderer, const u32* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, u32 maxChars)
{
    return BlFontRenderer_WriteClippedLine(renderer, nullptr, text, transform, scale, colourTop, colourBottom, unknown,
        0xffffffff, clip, maxChars);
}

// 0010eeb4: a block of text from position down, one line per '\n'. anchor, scale and align are not used.
void BlFontRenderer_Write(void* rendererIn, const char* text, const blVec2& position, bl2DAnchor anchor, f32 scale,
    blTextAlign align, u32 colourTop, u32 colourBottom, u32 unknown)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blMat2x3 matrix;
    matrix.a = 1.0f;
    matrix.b = 0.0f;
    matrix.c = 0.0f;
    matrix.d = 1.0f;
    matrix.tx = position.x;
    matrix.ty = position.y - static_cast<f32>(renderer->pFont->unknown18);
    blVec2 cursor = {0.0f, 0.0f};
    blVec2 unit = {1.0f, 1.0f};
    for (const char* c = text; *c != '\0'; c++) {
        if (*c == '\n') {
            cursor.x = 0.0f;
            cursor.y = cursor.y - static_cast<f32>(renderer->pFont->unknown18);
        } else {
            L_BlFontRenderer_AddGlyph(renderer, static_cast<u8>(*c), matrix, unit, colourTop, colourBottom, unknown,
                cursor);
        }
    }
}

// 0010efac: up to maxChars characters, returns where the cursor ended; in icon mode each is the current icon (through spriteRenderer).
f32 BlFontRenderer_WriteLine(void* rendererIn, void* spriteRenderer, const u32* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour, u32 maxChars)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blVec2 cursor = {0.0f, 0.0f};
    for (u32 i = 0; text[i] != 0 && i < maxChars; i++) {
        if (renderer->iconMode == 0)
            L_BlFontRenderer_AddGlyph(renderer, text[i], transform, scale, colourTop, colourBottom, unknown, cursor);
        else
            L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, renderer->iconId, scale, cursor,
                &iconColour);
    }
    return cursor.x;
}

// 0010f048
f32 BlFontRenderer_WriteLine(void* rendererIn, void* spriteRenderer, const char* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour, u32 maxChars)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blVec2 cursor = {0.0f, 0.0f};
    for (u32 i = 0; text[i] != '\0' && i < maxChars; i++) {
        if (renderer->iconMode == 0)
            L_BlFontRenderer_AddGlyph(renderer, static_cast<u8>(text[i]), transform, scale, colourTop, colourBottom,
                unknown, cursor);
        else
            L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, renderer->iconId, scale, cursor,
                &iconColour);
    }
    return cursor.x;
}

// 0010f0e8
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* rendererIn, void* spriteRenderer, const char* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, const blBorder& fade, u32 maxChars)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blVec2 cursor = {0.0f, 0.0f};
    for (u32 i = 0; text[i] != '\0' && i < maxChars; i++) {
        if (renderer->iconMode == 0)
            L_BlFontRenderer_AddClippedGlyph(renderer, static_cast<u8>(text[i]), transform, scale, colourTop,
                colourBottom, unknown, clip, &fade, cursor);
        else
            L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, &clip, renderer->iconId, scale, cursor,
                iconColour);
    }
    return cursor.x;
}

// 0010f194
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* rendererIn, void* spriteRenderer, const u32* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, const blBorder& fade, u32 maxChars)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blVec2 cursor = {0.0f, 0.0f};
    for (u32 i = 0; text[i] != 0 && i < maxChars; i++) {
        if (renderer->iconMode == 0)
            L_BlFontRenderer_AddClippedGlyph(renderer, text[i], transform, scale, colourTop, colourBottom, unknown,
                clip, &fade, cursor);
        else
            L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, &clip, renderer->iconId, scale, cursor,
                iconColour);
    }
    return cursor.x;
}

// 0010f23c
f32 BlFontRenderer_WriteClippedLine(void* rendererIn, void* spriteRenderer, const char* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, u32 maxChars)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blVec2 cursor = {0.0f, 0.0f};
    for (u32 i = 0; text[i] != '\0' && i < maxChars; i++) {
        if (renderer->iconMode == 0)
            L_BlFontRenderer_AddClippedGlyph(renderer, static_cast<u8>(text[i]), transform, scale, colourTop,
                colourBottom, unknown, clip, nullptr, cursor);
        else
            L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, &clip, renderer->iconId, scale, cursor,
                iconColour);
    }
    return cursor.x;
}

// 0010f2e8
f32 BlFontRenderer_WriteClippedLine(void* rendererIn, void* spriteRenderer, const u32* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, u32 maxChars)
{
    SFontRenderer* renderer = static_cast<SFontRenderer*>(rendererIn);
    blVec2 cursor = {0.0f, 0.0f};
    for (u32 i = 0; text[i] != 0 && i < maxChars; i++) {
        if (renderer->iconMode == 0)
            L_BlFontRenderer_AddClippedGlyph(renderer, text[i], transform, scale, colourTop, colourBottom, unknown,
                clip, nullptr, cursor);
        else
            L_BlFontRenderer_DrawIcon(renderer, spriteRenderer, transform, &clip, renderer->iconId, scale, cursor,
                iconColour);
    }
    return cursor.x;
}
