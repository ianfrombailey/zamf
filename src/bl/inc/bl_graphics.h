// graphics setup. no assert in this object names its file; it sits between bl_gamecenter.cpp and bl_http.cpp.
#pragma once

#include "bl.h"

// the 5 modes from BlGraphics_GetBlendModeFactors. names made from their factors; 2 and 3 have the same ones.
enum blBlendMode {
    kBlBlendModeOpaque = 0,
    kBlBlendModeMultiply = 1,
    kBlBlendModeAdditive = 2,
    kBlBlendModeAdditive2 = 3,
    kBlBlendModeAlpha = 4,
};

// indexes into the gl blend factor table; names follow the gl values.
enum blBlendFactor {
    kBlBlendFactorZero = 0,
    kBlBlendFactorOne = 1,
    kBlBlendFactorSrcColour = 2,
    kBlBlendFactorOneMinusSrcColour = 3,
    kBlBlendFactorDstColour = 4,
    kBlBlendFactorOneMinusDstColour = 5,
    kBlBlendFactorSrcAlpha = 6,
    kBlBlendFactorOneMinusSrcAlpha = 7,
    kBlBlendFactorDstAlpha = 8,
    kBlBlendFactorOneMinusDstAlpha = 9,
    // stored, but leaves the gl state alone
    kBlBlendFactorNone = 11,
};

blErrorCode BlApp_CreateGraphics(u32 width, u32 height, f32 scale);
void BlGraphics_GetBlendModeFactors(blBlendMode mode, blBlendFactor* src, blBlendFactor* dst);
void BlGraphics_SetBlendFactors(blBlendFactor src, blBlendFactor dst);
blBlendFactor BlGraphics_GetSrcBlendFactor();
blBlendFactor BlGraphics_GetDstBlendFactor();
u32 BlGraphics_GetScreenWidth();
u32 BlGraphics_GetScreenHeight();
const blRect& BlGraphics_GetScreenRect();
f32 BlGraphics_GetScreenScaleFactor();
void BlGraphics_SetScreenScaleFactor(f32 scale);
void BlGraphics_EnableScissorTest(const blVec2& center, const blVec2& size);
void BlGraphics_EnableScissorTest(const blRect& rect);
void BlGraphics_DisableScissorTest();
void BlGraphics_ClearScreen(u32 colour);
