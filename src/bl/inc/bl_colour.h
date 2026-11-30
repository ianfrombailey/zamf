// colour helpers kept in a header in the original (instances sit in the bloo objects).
#pragma once

#include "bl.h"

// 000e60b0
inline void BlColour_SetR(u32& colour, u32 r)
{
    colour = (colour & 0xffffff00) | (r & 0xff);
}

// 000e60d4
inline void BlColour_SetG(u32& colour, u32 g)
{
    colour = (colour & 0xffff00ff) | (g & 0xff) << 8;
}

// 000e60f8
inline void BlColour_SetB(u32& colour, u32 b)
{
    colour = (colour & 0xff00ffff) | (b & 0xff) << 16;
}

// 000e6120: channel by channel product.
inline u32 BlColour_Modulate(u32 a, u32 b)
{
    f32 ar = static_cast<f32>(BlColour_GetR(a)) / 255.0f;
    f32 ag = static_cast<f32>(BlColour_GetG(a)) / 255.0f;
    f32 ab = static_cast<f32>(BlColour_GetB(a)) / 255.0f;
    f32 aa = static_cast<f32>(BlColour_GetA(a)) / 255.0f;
    f32 br = static_cast<f32>(BlColour_GetR(b)) / 255.0f;
    f32 bg = static_cast<f32>(BlColour_GetG(b)) / 255.0f;
    f32 bb = static_cast<f32>(BlColour_GetB(b)) / 255.0f;
    f32 ba = static_cast<f32>(BlColour_GetA(b)) / 255.0f;
    u32 r = static_cast<u32>(ar * br * 255.0f);
    u32 g = static_cast<u32>(ag * bg * 255.0f);
    u32 bl = static_cast<u32>(ab * bb * 255.0f);
    u32 al = static_cast<u32>(aa * ba * 255.0f);
    return BlColour_FromRGBA(r & 0xff, g & 0xff, bl & 0xff, al & 0xff);
}

// 000e62b4: r, g and b each within tolerance.
inline bool BlColour_NoAlphaEqu(u32 a, u32 b, u32 tolerance)
{
    if (BlAbs(static_cast<int>(BlColour_GetR(a) - BlColour_GetR(b))) > static_cast<int>(tolerance))
        return false;
    if (BlAbs(static_cast<int>(BlColour_GetG(a) - BlColour_GetG(b))) > static_cast<int>(tolerance))
        return false;
    if (BlAbs(static_cast<int>(BlColour_GetB(a) - BlColour_GetB(b))) > static_cast<int>(tolerance))
        return false;
    return true;
}

// 000e6344: darkens r, g and b by amount; alpha stays.
inline u32 BlColour_Fade(u32 colour, f32 amount)
{
    u32 result = colour;
    BlColour_SetR(result, static_cast<u32>(static_cast<f32>(BlColour_GetR(colour)) * (1.0f - amount)));
    BlColour_SetG(result, static_cast<u32>(static_cast<f32>(BlColour_GetG(colour)) * (1.0f - amount)));
    BlColour_SetB(result, static_cast<u32>(static_cast<f32>(BlColour_GetB(colour)) * (1.0f - amount)));
    return result;
}

// 000c771c: adds amount (0..1) to every channel, alpha too, capped at 255.
inline u32 BlColour_Lighten(u32 colour, f32 amount)
{
    f32 add = amount * 255.0f;
    f32 r = BlMin(static_cast<f32>(BlColour_GetR(colour)) + add, 255.0f);
    f32 g = BlMin(static_cast<f32>(BlColour_GetG(colour)) + add, 255.0f);
    f32 b = BlMin(static_cast<f32>(BlColour_GetB(colour)) + add, 255.0f);
    f32 a = BlMin(static_cast<f32>(BlColour_GetA(colour)) + add, 255.0f);
    return BlColour_FromRGBA(static_cast<u32>(r), static_cast<u32>(g), static_cast<u32>(b), static_cast<u32>(a));
}
