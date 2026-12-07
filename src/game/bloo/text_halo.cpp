#include "text_halo.h"
#include "PortFrame.h"

#include "bl_colour.h"
#include "bl_fontrenderer.h"
#include "bl_func.h"
#include "bl_material.h"
#include "bl_spriterenderer.h"
#include "bl_text_manager.h"
#include "bl_textureatlas.h"

#include "zamf_utilities.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// 00385ef0
static const blMat2x3 s_identityMatrix = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};

// 000fd5f4
STextHalo* TextHalo_Create()
{
    STextHalo* halo = static_cast<STextHalo*>(malloc(sizeof(STextHalo)));
    BlMemZero(halo, sizeof(STextHalo));
    return halo;
}

// 000fd61c
void TextHalo_Destroy(STextHalo* halo)
{
    if (halo != nullptr)
        free(halo);
}

// 000fd634: the last element moves into the gap.
static void L_TextHalo_RemoveText(STextHalo* halo, u32 index)
{
    memcpy(&halo->elems[index], &halo->elems[halo->count - 1], sizeof(STextHaloElement));
    halo->count--;
}

// 000fd680
void TextHalo_AddText(STextHalo* halo, const char* text, const blVec2& position, ETextHaloAnchor anchor, u32 colour,
    const blSprite* sprite)
{
    if (halo->count >= 32) {
        u32 oldest = halo->elems[0].serial;
        u32 index = 0;
        for (u32 i = 1; i < halo->count; i++) {
            if (halo->elems[i].serial < oldest) {
                oldest = halo->elems[i].serial;
                index = i;
            }
        }
        L_TextHalo_RemoveText(halo, index);
    }
    STextHaloElement* elem = &halo->elems[halo->count];
    halo->count++;
    elem->anchor = anchor;
    if (anchor == kTextHaloAnchorScreen)
        elem->position = position;
    else if (anchor == kTextHaloAnchorHalo)
        elem->position = position - halo->origin;
    BlStrCpy(elem->text, text, 0x80);
    elem->serial = halo->serial;
    elem->time = 0.0f;
    elem->colour = colour;
    elem->pSprite = sprite;
    halo->serial++;
}

// 000fd7dc: a text lives 30 updates.
void TextHalo_Update(STextHalo* halo, const blVec2& origin)
{
    halo->origin = origin;
    for (u32 i = 0; i < halo->count; i++)
        halo->elems[i].time = halo->elems[i].time + 0.033333335f * PortFrame_Scale();
    for (u32 i = halo->count; i != 0;) {
        i--;
        if (halo->elems[i].time >= 1.0f)
            L_TextHalo_RemoveText(halo, i);
    }
}

// 000fd8a4
static blVec2 L_TextHalo_GetElemPos(const blVec2& position, f32 time)
{
    blVec2 result;
    result.x = position.x;
    result.y = position.y + time * 100.0f;
    return result;
}

// 000fd8e0
static u32 L_TextHalo_GetElemColour(f32 time, u32 colour)
{
    u32 alpha = static_cast<u32>((1.0 - pow(static_cast<double>(time), 4.0)) * 255.0);
    return colour & BlColour_FromRGBA(0xff, 0xff, 0xff, alpha);
}

// 000fd968: the position is left unset for an unknown anchor, as the original.
void TextHalo_Render(STextHalo* halo, void* fontRenderer, void* spriteRenderer, const blTTFont* font,
    blMaterial* fontMaterial, blMaterial* spriteMaterial, const blTextureAtlas* atlas, f32 fade)
{
    if (spriteMaterial != nullptr)
        BlMaterial_SetTexture(spriteMaterial, 0, atlas->pTexture, static_cast<blTextureFilter>(0),
            static_cast<blTextureFilter>(0));
    BlFontRenderer_Begin(fontRenderer, fontMaterial, font);
    if (spriteMaterial != nullptr)
        BlSpriteRenderer_Begin(spriteRenderer, spriteMaterial);
    for (u32 i = 0; i < halo->count; i++) {
        STextHaloElement* elem = &halo->elems[i];
        blVec2 position;
        if (elem->anchor == kTextHaloAnchorScreen) {
            position = L_TextHalo_GetElemPos(elem->position, elem->time);
        } else if (elem->anchor == kTextHaloAnchorHalo) {
            blVec2 absolute = elem->position + halo->origin;
            position = L_TextHalo_GetElemPos(absolute, elem->time);
        }
        bl2DAnchor textAnchor = kBlAnchorCenter;
        if (elem->pSprite != nullptr) {
            position.y = static_cast<f32>(floor(static_cast<double>(position.y)));
            // the original passes the fade truncated to an integer as the colour.
            BlSpriteRenderer_AddSprite(spriteRenderer, *elem->pSprite, position, kBlAnchorLeft,
                L_TextHalo_GetElemColour(elem->time, static_cast<u32>(fade)), nullptr, kBlBlendModeAlpha);
            textAnchor = kBlAnchorRight;
        }
        blVec2 scale = {2.0f, 2.0f};
        if (BlGetDeviceType() == 7) {
            scale.x = 1.0f;
            scale.y = 1.0f;
        }
        u32 colour = L_TextHalo_GetElemColour(elem->time, elem->colour);
        colour = BlColour_Fade(colour, fade);
        BlTextManager_WriteImmediate(fontRenderer, font, elem->text, position, textAnchor, 512.0f, kBlTextAlignCenter,
            colour, colour, 0, nullptr, s_identityMatrix, scale);
    }
    if (spriteMaterial != nullptr)
        BlSpriteRenderer_End(spriteRenderer);
    BlFontRenderer_End(fontRenderer);
}
