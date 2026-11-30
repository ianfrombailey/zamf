// font renderer: batched glyphs from a blTTFont, with icons drawn through a sprite renderer.
#pragma once

#include "bl.h"

class blMaterial;
class blTTFont;
struct blGlyph;
struct blTextureAtlas;
struct blSprite;

enum blIconAlign {
    kBlIconAlign0 = 0,
    kBlIconAlign1 = 1,
    kBlIconAlign2 = 2,
};

enum blTextAlign {
    kBlTextAlignLeft = 0,
    kBlTextAlignRight = 1,
    kBlTextAlignCenter = 2,
};

// an icon the renderer can put in a line: a sprite from the icon atlas. ARM size 0x20.
struct blFontIconType {
    u32 id;                  // 0x00
    u32 width;               // 0x04: advance
    blVec2 padding;          // 0x08
    blVec2 scale;            // 0x10
    blIconAlign align;       // 0x18
    const blSprite* pSprite; // 0x1c
};

// widths of the faded band on each edge of a clip rect.
struct blBorder {
    f32 left;   // 0x00
    f32 right;  // 0x04
    f32 top;    // 0x08
    f32 bottom; // 0x0c
};

const blGlyph* BlFontUtil_FindGlyphByID(const blTTFont* font, u32 id);
blVec2 BlVec2_Cross(const blVec2& a, const blVec2& b);
u32 BlFontRenderer_GetUTF8EncodedCharLength(u8 lead);
u32 BlFontRenderer_GetUTF8GlyphId(const char* text);
const blFontIconType* BlFontRenderer_GetFontIconByName(void* renderer, u32 id);
void BlFontRenderer_ResetIconSource(void* renderer, const blTextureAtlas* atlas, blMaterial* material);
blErrorCode BlFontRenderer_AddIconType(void* renderer, u32 id, blVec2 scale, blIconAlign align, const blVec2& padding,
    int extraWidth);
void BlFontRenderer_Destroy(void* renderer);
void* BlFontRenderer_Create(u32 capacity);
int BlFontRenderer_Begin(void* renderer, blMaterial* material, const blTTFont* font);
blErrorCode BlFontRenderer_Flush(void* renderer);
blErrorCode BlFontRenderer_End(void* renderer);
int BlFontRenderer_IsIconMode(void* renderer);
blErrorCode BlFontRenderer_SwitchMode(void* renderer, u32 id, int iconMode);
f32 BlFontRenderer_WriteLine(void* renderer, const u32* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, u32 maxChars);
f32 BlFontRenderer_WriteLine(void* renderer, const char* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, u32 maxChars);
u32 BlFontRenderer_GetLineLength(void* renderer, const char* text);
u32 BlFontRenderer_GetLineLength(void* renderer, const u32* text);
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* renderer, const char* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, const blBorder& fade,
    u32 maxChars);
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* renderer, const u32* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, const blBorder& fade,
    u32 maxChars);
f32 BlFontRenderer_WriteClippedLine(void* renderer, const char* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, u32 maxChars);
f32 BlFontRenderer_WriteClippedLine(void* renderer, const u32* text, const blMat2x3& transform, const blVec2& scale,
    u32 colourTop, u32 colourBottom, u32 unknown, const blRect& clip, u32 maxChars);
void BlFontRenderer_Write(void* renderer, const char* text, const blVec2& position, bl2DAnchor anchor, f32 scale,
    blTextAlign align, u32 colourTop, u32 colourBottom, u32 unknown);
f32 BlFontRenderer_WriteLine(void* renderer, void* spriteRenderer, const u32* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour, u32 maxChars);
f32 BlFontRenderer_WriteLine(void* renderer, void* spriteRenderer, const char* text, const blMat2x3& transform,
    const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour, u32 maxChars);
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* renderer, void* spriteRenderer, const char* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, const blBorder& fade, u32 maxChars);
f32 BlFontRenderer_WriteClippedLineWithFadedEdges(void* renderer, void* spriteRenderer, const u32* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, const blBorder& fade, u32 maxChars);
f32 BlFontRenderer_WriteClippedLine(void* renderer, void* spriteRenderer, const char* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, u32 maxChars);
f32 BlFontRenderer_WriteClippedLine(void* renderer, void* spriteRenderer, const u32* text,
    const blMat2x3& transform, const blVec2& scale, u32 colourTop, u32 colourBottom, u32 unknown, u32 iconColour,
    const blRect& clip, u32 maxChars);
