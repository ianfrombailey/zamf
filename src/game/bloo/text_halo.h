// floating texts that rise and fade over about a second (text_halo.cpp).
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"

struct blSprite;
class blTTFont;
class blMaterial;
struct blTextureAtlas;

enum ETextHaloAnchor {
    kTextHaloAnchorScreen = 0,
    kTextHaloAnchorHalo = 1, // kept relative to the halo's origin
};

// ARM size 0x9c.
struct STextHaloElement {
    ETextHaloAnchor anchor;  // 0x00
    blVec2 position;         // 0x04
    char text[0x80];         // 0x0c
    u32 serial;              // 0x8c: order added, the oldest goes first when full
    f32 time;                // 0x90: 0 to 1
    u32 colour;              // 0x94
    const blSprite* pSprite; // 0x98: an icon under the text, may be null
};

// ARM size 0x1390.
struct STextHalo {
    u32 count;                                  // 0x0000
    blGuardedArray<STextHaloElement, 32> elems; // 0x0004
    blVec2 origin;                              // 0x1384
    u32 serial;                                 // 0x138c
};
CHECK_OFFSET(STextHalo, origin, 0x1384);
CHECK_SIZE(STextHalo, 0x1390);

STextHalo* TextHalo_Create();
void TextHalo_Destroy(STextHalo* halo);
void TextHalo_AddText(STextHalo* halo, const char* text, const blVec2& position, ETextHaloAnchor anchor, u32 colour,
    const blSprite* sprite);
void TextHalo_Update(STextHalo* halo, const blVec2& origin);
void TextHalo_Render(STextHalo* halo, void* fontRenderer, void* spriteRenderer, const blTTFont* font,
    blMaterial* fontMaterial, blMaterial* spriteMaterial, const blTextureAtlas* atlas, f32 fade);
