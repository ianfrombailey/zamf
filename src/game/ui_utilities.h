// screen and scrolling helpers (object name not known: 002c3bf0..002c3fd4, after tutorial_arrow_component.cpp).
#pragma once

#include "bl.h"

// a rect laid out from an anchor of its parent.
struct SRegionLayout {
    bl2DAnchor parentAnchor; // 0x00: the point of the parent rect it hangs from
    blVec2 offset;           // 0x04
    blVec2 size;             // 0x0c
    bl2DAnchor anchor;       // 0x14: the point of the region at that position
};
CHECK_SIZE(SRegionLayout, 0x18);

// a touch-dragged scroll that keeps moving after the release.
struct SScrollingInfo {
    blVec2 touchStart;  // 0x00
    blVec2 touchLast;   // 0x08
    f32 scroll;         // 0x10
    f32 scrollStart;    // 0x14: the scroll when the touch went down
    f64 touchTime;      // 0x18
    f64 updateTime;     // 0x20
    f32 velocity;       // 0x28
    f32 friction;       // 0x2c: taken off the velocity each update
    f32 dragOffset;     // 0x30
    f32 maxScroll;      // 0x34
    int state;          // 0x38: 0 still, 1 dragging, 2 coasting
};
CHECK_OFFSET(SScrollingInfo, state, 0x38);

int UIPointInRegion(const blRect& parent, const SRegionLayout& layout, const blVec2& point);
void UIGetScreenRect(blRect& rect, int rotated);
void UI_UpdateScrollingTouchMove(SScrollingInfo* info, const blVec2& point);
void UI_UpdateScrollingTouchUp(SScrollingInfo* info, const blVec2& point);
void UI_UpdateScrollingTouchDown(SScrollingInfo* info, const blVec2& point);
void UI_UpdateScrolling(SScrollingInfo* info);
