// a list of plates scrolled by touch, vertical or horizontal, from bl_scrollarea.cpp.
#pragma once

#include "bl.h"

struct blScrollArea;

// called with the context, the area and the plate that was picked.
typedef void (*BlScrollAreaSelectFunc)(void* context, blScrollArea* area, u32 plate);

struct blScrollArea {
    u32 selected; // 0x000: ~0 for none
    f32 scroll; // 0x004: negative scrolls down the list
    f32 velocity; // 0x008
    f32 expandedYOffset; // 0x00c: extra space under the selected plate
    blRect rect; // 0x010
    u32 numPlates; // 0x020
    f32 plateHeight; // 0x024
    int horizontal; // 0x028
    f32 plateWidth; // 0x02c
    int ignoreNumPlates; // 0x030
    int variablePlates; // 0x034
    u32 plateHeights[256]; // 0x038: used when variablePlates is 1
    u32 firstVisible; // 0x438
    u32 platesPerRender; // 0x43c
    int touching; // 0x440
    f32 touchStartScroll; // 0x444
    f32 touchStartX; // 0x448
    f32 touchStartY; // 0x44c
    BlScrollAreaSelectFunc selectCallback; // 0x450
    void* selectContext; // 0x454
};
CHECK_OFFSET(blScrollArea, plateHeights, 0x38);
CHECK_OFFSET(blScrollArea, firstVisible, 0x438);
CHECK_SIZE(blScrollArea, 0x458);

void BlScrollArea_Init(blScrollArea* area, BlScrollAreaSelectFunc callback, void* context);
void BlScrollArea_Free(blScrollArea* area);
void BlScrollArea_SetRect(blScrollArea* area, const blRect& rect);
void BlScrollArea_SetHorizontalFlag(blScrollArea* area, int horizontal);
void BlScrollArea_SetPlateWidth(blScrollArea* area, f32 width);
void BlScrollArea_SetPlateHeight(blScrollArea* area, f32 height);
void BlScrollArea_SetSpecificPlateHeight(blScrollArea* area, f32 height, u32 plate);
void BlScrollArea_SetNumVariablePlates(blScrollArea* area, u32 count);
void BlScrollArea_SetNumPlates(blScrollArea* area, u32 count);
int BlScrollArea_IsPlateVisible(blScrollArea* area, u32 plate);
u32 BlScrollArea_GetFirstVisiblePlate(blScrollArea* area);
u32 BlScrollArea_GetNumVisiblePlates(blScrollArea* area);
blVec2 BlScrollArea_GetPlateRenderPos(blScrollArea* area, u32 plate);
blVec2 BlScrollArea_GetPlateDims(blScrollArea* area, u32 plate);
void BlScrollArea_Update(blScrollArea* area);
void BlScrollArea_TouchDown(blScrollArea* area, const blVec2& point);
void BlScrollArea_TouchMove(blScrollArea* area, const blVec2& point);
void BlScrollArea_TouchUp(blScrollArea* area, const blVec2& point, u32 tapped, int force);
void BlScrollArea_ScrollToItem(blScrollArea* area, u32 plate);
void BlScrollArea_SetTopPlate(blScrollArea* area, u32 plate);
void BlScrollArea_SetSelected(blScrollArea* area, u32 plate, int scrollTo, int notify);
u32 BlScrollArea_GetSelected(blScrollArea* area);
int BlScrollArea_IgnoreNumPlates(blScrollArea* area, int ignore);
void BlScrollArea_SetExpandedYOffset(blScrollArea* area, f32 offset);
f32 BlScrollArea_GetExpandedYOffset(blScrollArea* area);
