#include "ui_utilities.h"
#include "bl_func.h"
#include "bl_graphics.h"

// 002c3bf0
int UIPointInRegion(const blRect& parent, const SRegionLayout& layout, const blVec2& point)
{
    blVec2 position;
    BlGetAnchorPointInRect(parent, layout.parentAnchor, position);
    position = position + layout.offset;
    blRect region;
    BlLayoutRectToAnchor(position, layout.size, layout.anchor, region);
    return BlRect_ContainsPoint(region, point);
}

// 002c3c50: rotated swaps the width and height.
void UIGetScreenRect(blRect& rect, int rotated)
{
    if (rotated == 0) {
        rect.min.x = 0.0f;
        rect.min.y = 0.0f;
        rect.max.x = (f32)BlGraphics_GetScreenWidth();
        rect.max.y = (f32)BlGraphics_GetScreenHeight();
    } else {
        rect.min.x = 0.0f;
        rect.min.y = 0.0f;
        rect.max.x = (f32)BlGraphics_GetScreenHeight();
        rect.max.y = (f32)BlGraphics_GetScreenWidth();
    }
}

// 002c3cc8: the velocity is the offset change times the time since the last update (faithful).
void UI_UpdateScrollingTouchMove(SScrollingInfo* info, const blVec2& point)
{
    if (info->state != 1)
        return;
    f32 previous = info->dragOffset;
    info->dragOffset = point.y - info->touchStart.y;
    info->dragOffset = BlMax(info->dragOffset, info->scrollStart);
    info->dragOffset = BlMin(info->dragOffset, info->maxScroll);
    info->touchLast = point;
    info->touchTime = BlSecondsSinceReferenceDate(1);
    info->velocity = (info->dragOffset - previous) * (f32)(info->touchTime - info->updateTime);
}

// 002c3d94: coasts when dragged far enough.
void UI_UpdateScrollingTouchUp(SScrollingInfo* info, const blVec2& point)
{
    if (BlAbs(info->dragOffset) > 4.0f) {
        info->state = 2;
    } else {
        info->state = 0;
        info->velocity = 0.0f;
    }
}

// 002c3de4
void UI_UpdateScrollingTouchDown(SScrollingInfo* info, const blVec2& point)
{
    info->touchStart = point;
    info->dragOffset = 0.0f;
    info->state = 1;
    info->scrollStart = info->scroll;
}

// 002c3e14: dragging follows the touch; coasting slows by the friction and stops under 5. the scroll stays in
// 0..maxScroll.
void UI_UpdateScrolling(SScrollingInfo* info)
{
    if (info->state == 1) {
        info->scroll = info->dragOffset + info->scrollStart;
    } else {
        if (info->state != 2)
            return;
        f64 now = BlSecondsSinceReferenceDate(1);
        f32 previous = info->velocity;
        if (info->velocity > 0.0f)
            info->velocity = BlMax(info->velocity - info->friction, 0.0f);
        else if (info->velocity < 0.0f)
            info->velocity = BlMin(info->velocity + info->friction, 0.0f);
        if (BlAbs(info->velocity) < 5.0f) {
            info->state = 0;
            info->velocity = 0.0f;
        }
        info->scroll = info->scroll + (previous * 0.5f + info->velocity * 0.5f);
        info->updateTime = now;
    }
    if (info->scroll < 0.0f) {
        info->scroll = 0.0f;
        info->velocity = 0.0f;
        info->state = 0;
    } else if (info->scroll > info->maxScroll) {
        info->scroll = info->maxScroll;
        info->velocity = 0.0f;
        info->state = 0;
    }
}
