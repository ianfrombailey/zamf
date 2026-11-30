// text manager: lays out marked up text (colours, icons, wrapping, anchors) and writes it through a font renderer.
#pragma once

#include "bl.h"
#include "bl_fontrenderer.h"

class blTTFont;
struct blTextureAtlas;

void BlTextManager_Destroy(void* manager);
void* BlTextManager_Create2(u32 charCapacity, u32 stateCapacity, void* fontRenderer, const blTTFont* font,
    const char* file, u32 line);
void BlTextManager_AddTransformMatrix(void* manager, const blMat2x3& matrix);
void BlTextManager_SetShadowColor(void* manager, u32 colour);
void BlTextManager_SetIconColor(void* manager, u32 colour);
void BlTextManager_SetColor(void* manager, u32 colour);
void BlTextManager_AdjustCursor(void* manager, const blVec2& delta, blTextAlign align);
void BlTextManager_SetBottomColor(void* manager, u32 colour);
void BlTextManager_SetTopColor(void* manager, u32 colour);
void BlTextManager_SetScale(void* manager, const blVec2& scale);
void BlTextManager_Reset(void* manager, void* fontRenderer, const blTTFont* font);
void BlTextManager_Reset(void* manager);
void BlTextManager_PushToRenderer(void* manager, f32 fade);
void BlTextManager_PushToRenderer(void* manager, const blRect* clip, f32 fade);
void BlTextManager_PushToRenderer(void* manager, const blRect* clip, const blBorder* border, f32 fade);
void BlTextManager_PushToRenderer(void* manager, void* spriteRenderer, f32 fade);
void BlTextManager_PushToRenderer(void* manager, void* spriteRenderer, const blRect* clip, f32 fade);
void BlTextManager_PushToRenderer(void* manager, void* spriteRenderer, const blRect* clip, const blBorder* border,
    f32 fade);
void BlTextManager_SetMaxLineWidth(void* manager, f32 width);
void BlTextManager_SetAnchor(void* manager, bl2DAnchor anchor, const blVec2& position);
void BlTextManager_AddPositionWriteBack(void* manager, blVec2* position);
u32 BlTextManager_AddText(void* manager, const char* text, blTextAlign align);
u32 BlTextManager_AddText(void* manager, const char* text, blTextAlign align, const blVec2& scale);
void BlTextManager_RegisterIcon(void* manager, u32 id, const blTextureAtlas* atlas);
void BlTextManager_Finish(void* manager);
f32 BlTextManager_GetTextHeight(void* manager);
f32 BlTextManager_GetTextWidth(void* manager);
void BlTextManager_WriteImmediate(void* fontRenderer, const blTTFont* font, const char* text, const blVec2& position,
    bl2DAnchor anchor, f32 maxLineWidth, blTextAlign align, u32 colourTop, u32 colourBottom, u32 shadowColour,
    const blRect* clip, const blMat2x3& transform, const blVec2& scale);
void BlTextManager_WriteImmediate(void* fontRenderer, void* spriteRenderer, const blTTFont* font, const char* text,
    const blVec2& position, bl2DAnchor anchor, f32 maxLineWidth, blTextAlign align, u32 colourTop, u32 colourBottom,
    u32 shadowColour, u32 iconColour, const blRect* clip, const blMat2x3& transform, const blVec2& scale);
u32 BlTextManager_GetNumLines(void* fontRenderer, void* spriteRenderer, const blTTFont* font, const char* text,
    const blVec2& position, bl2DAnchor anchor, f32 maxLineWidth, blTextAlign align, const blRect* clip,
    const blMat2x3& transform, const blVec2& scale);
void BlTextManager_FreeImmediate();
f32 BlTextManager_GetLastImmediateTextHeight();
f32 BlTextManager_GetLastImmediateTextWidth();
void BlTextManager_FindFirstOccurance(void* manager, char* text, char c);
