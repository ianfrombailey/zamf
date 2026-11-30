// bitmap fonts ('BLFN' files): glyphs, a texture and a per character lookup.
#pragma once

#include "bl.h"

struct blTexture;

// ARM size 0x20, copied from the file. the low byte of the code picks the lookup slot.
struct blGlyph {
    u32 code;     // 0x00
    f32 u;        // 0x04: texels in the font texture
    f32 v;        // 0x08
    f32 width;    // 0x0c
    f32 height;   // 0x10
    f32 xOffset;  // 0x14
    f32 yOffset;  // 0x18
    int advance;  // 0x1c
};
static_assert(sizeof(blGlyph) == 0x20, "blGlyph size");

// one lookup slot: a character code and its glyph index; code -1 is empty.
struct blGlyphLookup {
    u32 code;  // 0x00
    u32 glyph; // 0x04
};

// ARM size 0x24.
class blTTFont {
public:
    u32 magic;                   // 0x00: 0x22b once loaded
    u32 lookupLevelCount;        // 0x04
    blGlyphLookup** ppLookups;   // 0x08: levels of 256 slots, a new level for each clash
    u32 glyphCount;              // 0x0c
    blGlyph* pGlyphs;            // 0x10
    u32 unknown14;               // 0x14: file word 12
    u32 unknown18;               // 0x18: file word 11, the line height
    blTexture* pTexture;         // 0x1c
    u32 unknown20;               // 0x20
};
CHECK_SIZE(blTTFont, 0x24);
