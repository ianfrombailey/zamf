#include "bl_scrollarea.h"
#include "PortFrame.h"

#include <cstdio>

// float to u32 as __aeabi_f2uiz does it: negatives and NaN give 0, large values saturate.
static u32 L_FloatToU32(f32 value)
{
    if (!(value > 0.0f))
        return 0;
    if (value >= 4294967296.0f)
        return 0xffffffffu;
    return static_cast<u32>(value);
}

// 00131fac
void BlScrollArea_Init(blScrollArea* area, BlScrollAreaSelectFunc callback, void* context)
{
    area->variablePlates = 0;
    BlMemZero(area, sizeof(blScrollArea));
    area->selected = 0xffffffffu;
    area->selectCallback = callback;
    area->selectContext = context;
    area->ignoreNumPlates = 0;
    area->expandedYOffset = 0.0f;
}

// 00131ffc
void BlScrollArea_Free(blScrollArea* area)
{
}

// 00132004: the variable case recomputes the count inside its loop, from the smallest height so far.
static void L_BlScrollArea_RecalcNumPlatesPerRender(blScrollArea* area)
{
    if (area->horizontal == 0) {
        if (area->variablePlates == 1) {
            u32 smallest = 0xffffffffu;
            for (u32 i = 0; i < area->numPlates; i++) {
                if (area->plateHeights[i] < smallest)
                    smallest = area->plateHeights[i];
                area->platesPerRender =
                    L_FloatToU32((area->rect.max.y - area->rect.min.y) / static_cast<f32>(smallest) + 2.0f);
            }
        } else if (!(area->plateHeight < 0.001f)) {
            area->platesPerRender = L_FloatToU32((area->rect.max.y - area->rect.min.y) / area->plateHeight + 2.0f);
        } else {
            area->platesPerRender = 0;
        }
    } else if (!(area->plateWidth < 0.001f)) {
        area->platesPerRender = L_FloatToU32((area->rect.max.x - area->rect.min.x) / area->plateWidth + 2.0f);
    } else {
        area->platesPerRender = 0;
    }
}

// 00132170
void BlScrollArea_SetRect(blScrollArea* area, const blRect& rect)
{
    area->rect = rect;
    L_BlScrollArea_RecalcNumPlatesPerRender(area);
}

// 00132194: clamps the scroll and works out the first visible plate.
static void L_BlScrollArea_ScrollChanged(blScrollArea* area, int adjustForSelected)
{
    if (area->horizontal == 0) {
        f32 half = (area->rect.max.y - area->rect.min.y) * 0.5f;
        if (area->scroll > half)
            area->scroll = half;
        f32 lowest = 0.0f;
        if (area->variablePlates == 1) {
            for (u32 i = 0; i < area->numPlates; i++)
                lowest = lowest - static_cast<f32>(area->plateHeights[i]);
            lowest = lowest + (area->rect.max.y - area->rect.min.y) * 0.5f;
        } else {
            lowest = -area->plateHeight * static_cast<f32>(area->numPlates)
                + (area->rect.max.y - area->rect.min.y) * 0.5f;
        }
        if (area->scroll < lowest)
            area->scroll = lowest;
        if (area->variablePlates == 1) {
            f32 total = 0.0f;
            u32 first = 0;
            for (u32 i = 0; i < area->numPlates; i++) {
                total = total + static_cast<f32>(area->plateHeights[i]);
                if (-area->scroll > total)
                    first = i;
            }
            if (area->numPlates - area->platesPerRender < first)
                first = area->numPlates - area->platesPerRender;
            if (area->rect.max.y - area->rect.min.y > total)
                area->scroll = 0.0f;
            area->firstVisible = first;
            area->firstVisible = BlMax(0u, area->firstVisible);
            area->firstVisible = BlMin(area->firstVisible, area->numPlates);
        } else {
            if (area->plateHeight * static_cast<f32>(area->numPlates) < area->rect.max.y - area->rect.min.y)
                area->scroll = 0.0f;
            area->firstVisible = L_FloatToU32(-area->scroll / area->plateHeight);
            if (adjustForSelected != 0 && area->selected < area->firstVisible)
                area->firstVisible =
                    L_FloatToU32(BlMax(0.0f, (-area->scroll - area->expandedYOffset) / area->plateHeight));
            area->firstVisible = BlMax(0u, area->firstVisible);
            area->firstVisible = BlMin(area->firstVisible, area->numPlates);
        }
    } else {
        f32 highest = area->plateWidth * static_cast<f32>(area->numPlates)
            + (area->rect.max.x - area->rect.min.x) * 0.5f;
        if (area->scroll > highest)
            area->scroll = highest;
        f32 lowest = (area->rect.max.x - area->rect.min.x) * -0.5f;
        if (area->scroll < lowest)
            area->scroll = lowest;
        if (area->ignoreNumPlates == 0) {
            if (area->plateWidth * static_cast<f32>(area->numPlates) < area->rect.max.x - area->rect.min.x)
                area->scroll = 0.0f;
        } else if (area->numPlates == 1) {
            area->scroll = 0.0f;
        }
        area->firstVisible = L_FloatToU32(-area->scroll / area->plateWidth);
    }
    area->firstVisible = BlMax(0u, area->firstVisible);
    area->firstVisible = BlMin(area->firstVisible, area->numPlates);
}

// 00132674
void BlScrollArea_SetHorizontalFlag(blScrollArea* area, int horizontal)
{
    area->horizontal = horizontal;
}

// 00132684
void BlScrollArea_SetPlateWidth(blScrollArea* area, f32 width)
{
    area->plateWidth = width;
    L_BlScrollArea_RecalcNumPlatesPerRender(area);
}

// 001326a0
void BlScrollArea_SetPlateHeight(blScrollArea* area, f32 height)
{
    area->variablePlates = 0;
    area->plateHeight = height;
    L_BlScrollArea_RecalcNumPlatesPerRender(area);
}

// 001326c0
void BlScrollArea_SetSpecificPlateHeight(blScrollArea* area, f32 height, u32 plate)
{
    area->plateHeights[plate] = L_FloatToU32(height);
    L_BlScrollArea_RecalcNumPlatesPerRender(area);
}

// 001326e8
void BlScrollArea_SetNumVariablePlates(blScrollArea* area, u32 count)
{
    area->numPlates = count;
    area->variablePlates = 1;
    L_BlScrollArea_RecalcNumPlatesPerRender(area);
}

// 00132708
void BlScrollArea_SetNumPlates(blScrollArea* area, u32 count)
{
    area->variablePlates = 0;
    area->numPlates = count;
    L_BlScrollArea_RecalcNumPlatesPerRender(area);
}

// 00132728: the plate one past the last rendered one also counts.
int BlScrollArea_IsPlateVisible(blScrollArea* area, u32 plate)
{
    if (plate < area->firstVisible || area->firstVisible + area->platesPerRender < plate)
        return 0;
    return 1;
}

// 00132764
u32 BlScrollArea_GetFirstVisiblePlate(blScrollArea* area)
{
    return area->firstVisible;
}

// 00132778
u32 BlScrollArea_GetNumVisiblePlates(blScrollArea* area)
{
    return BlMin(area->numPlates - area->firstVisible, area->platesPerRender);
}

// 001327a8: the top left of a plate.
blVec2 BlScrollArea_GetPlateRenderPos(blScrollArea* area, u32 plate)
{
    blVec2 pos;
    pos.x = area->rect.min.x;
    if (area->horizontal == 0) {
        if (area->variablePlates == 1) {
            f32 y = area->rect.max.y;
            for (u32 i = 0; i < plate; i++)
                y = y - static_cast<f32>(area->plateHeights[i]);
            pos.y = y - area->scroll;
        } else {
            pos.y = (area->rect.max.y - static_cast<f32>(plate) * area->plateHeight) - area->scroll;
        }
    } else {
        pos.x = static_cast<f32>(plate) * area->plateWidth - area->scroll;
        pos.y = (area->rect.max.y - static_cast<f32>(plate) * area->plateHeight) - area->scroll;
    }
    return pos;
}

// 001328cc
blVec2 BlScrollArea_GetPlateDims(blScrollArea* area, u32 plate)
{
    blVec2 dims;
    dims.x = area->rect.max.x - area->rect.min.x;
    if (area->horizontal == 0) {
        if (area->variablePlates == 1)
            dims.y = static_cast<f32>(area->plateHeights[plate]);
        else
            dims.y = area->plateHeight;
    } else {
        dims.x = area->plateWidth;
        dims.y = area->plateHeight;
    }
    return dims;
}

// 00132938: moves by the velocity, slows it, and springs back past the ends.
void BlScrollArea_Update(blScrollArea* area)
{
    const f32 scale = PortFrame_Scale(); // port
    f32 total = 0.0f;
    bool scrolls; // computed and never read, as in the original
    if (area->variablePlates == 1) {
        for (u32 i = 0; i < area->numPlates; i++)
            total = total + static_cast<f32>(area->plateHeights[i]);
        scrolls = area->rect.max.y - area->rect.min.y < total;
    } else {
        scrolls = area->plateHeight * static_cast<f32>(area->numPlates) > area->rect.max.y - area->rect.min.y;
    }
    (void)scrolls;

    if (area->horizontal != 0) {
        if (area->ignoreNumPlates == 0) {
            if (!(area->plateWidth * static_cast<f32>(area->numPlates) > area->rect.max.x - area->rect.min.x)) {
                area->scroll = 0.0f;
                area->velocity = 0.0f;
                return;
            }
        } else if (area->numPlates == 1) {
            area->scroll = 0.0f;
            area->velocity = 0.0f;
            return;
        }
        if (area->touching == 0) {
            area->scroll = area->scroll + area->velocity * scale;
            L_BlScrollArea_ScrollChanged(area, 0);
            if (!(area->velocity > 0.0f))
                area->velocity = BlMin(area->velocity + 2.0f * scale, 0.0f);
            else
                area->velocity = BlMax(area->velocity - 2.0f * scale, 0.0f);
        }
        f32 end = area->plateWidth * static_cast<f32>(area->numPlates);
        if (area->scroll > end) {
            area->velocity = area->velocity - (area->scroll - end) * 0.02f * scale;
            if (area->velocity > -9.0f)
                area->velocity = -9.0f;
            if (area->scroll + area->velocity * scale <= end) {
                area->scroll = end;
                area->velocity = 0.0f;
            }
        }
        if (!(area->scroll < 0.0f))
            return;
        area->velocity = area->velocity - (area->scroll - 0.0f) * 0.02f * scale;
        if (area->velocity < 9.0f)
            area->velocity = 9.0f;
        if (!(area->scroll + area->velocity * scale >= 0.0f))
            return;
        area->scroll = 0.0f;
        area->velocity = 0.0f;
        return;
    }

    if (area->ignoreNumPlates == 0) {
        if (!(area->plateHeight * static_cast<f32>(area->numPlates) > area->rect.max.y - area->rect.min.y)) {
            area->scroll = 0.0f;
            area->velocity = 0.0f;
            return;
        }
    } else if (area->numPlates == 1) {
        area->scroll = 0.0f;
        area->velocity = 0.0f;
        return;
    }
    if (area->touching != 0)
        return;

    // the bottom edge of the selected plate.
    u32 selectedEnd = 0;
    if (area->variablePlates == 1) {
        for (u32 i = 0; i < area->selected + 1; i++)
            selectedEnd += area->plateHeights[i];
    } else {
        selectedEnd = L_FloatToU32(static_cast<f32>(area->selected + 1) * area->plateHeight);
    }
    area->scroll = area->scroll + area->velocity * scale;
    if (area->firstVisible <= area->selected && static_cast<f32>(selectedEnd) < -area->scroll
        && static_cast<f32>(selectedEnd) + area->expandedYOffset > -area->scroll) {
        L_BlScrollArea_ScrollChanged(area, 1);
        if (area->selected < area->firstVisible)
            area->scroll = area->scroll + area->expandedYOffset;
    } else {
        L_BlScrollArea_ScrollChanged(area, 0);
    }

    if (area->velocity > 0.0f)
        area->velocity = BlMax(area->velocity - 2.0f * scale, 0.0f);
    else if (area->velocity < 0.0f)
        area->velocity = BlMin(area->velocity + 2.0f * scale, 0.0f);

    if (area->scroll > 0.0f) {
        area->velocity = area->velocity - area->scroll * 0.02f * scale;
        if (area->velocity > -9.0f)
            area->velocity = -9.0f;
        if (area->scroll + area->velocity * scale <= 0.0f) {
            area->scroll = 0.0f;
            area->velocity = 0.0f;
        }
    }

    f32 bottom;
    if (area->variablePlates == 1)
        bottom = (area->rect.max.y - area->rect.min.y) - total;
    else
        bottom = -area->plateHeight * static_cast<f32>(area->numPlates) + (area->rect.max.y - area->rect.min.y);
    if (area->selected != 0xffffffffu && area->firstVisible < area->selected)
        bottom = bottom - area->expandedYOffset;
    if (area->scroll < bottom) {
        area->velocity = area->velocity - (area->scroll - bottom) * 0.02f * scale;
        if (area->velocity < 9.0f)
            area->velocity = 9.0f;
    }
}

// 001330b0
void BlScrollArea_TouchDown(blScrollArea* area, const blVec2& point)
{
    area->touching = BlRect_ContainsPoint(area->rect, point);
    if (area->touching != 0) {
        area->touchStartScroll = area->scroll;
        area->touchStartX = point.x;
        area->touchStartY = point.y;
        area->velocity = 0.0f;
        if (area->selected < area->firstVisible)
            area->touchStartScroll = area->touchStartScroll - area->expandedYOffset;
    }
}

// 0013313c
void BlScrollArea_TouchMove(blScrollArea* area, const blVec2& point)
{
    if (area->touching == 0)
        return;
    f32 old = area->scroll;
    if (area->horizontal == 0)
        area->scroll = (area->touchStartY - point.y) + area->touchStartScroll;
    else
        area->scroll = (area->touchStartX - point.x) + area->touchStartScroll;
    L_BlScrollArea_ScrollChanged(area, 1);
    if (area->selected < area->firstVisible)
        area->scroll = area->scroll + area->expandedYOffset;
    area->velocity = area->velocity * 0.5f + (area->scroll - old) * 0.5f / PortFrame_Scale();
}

// 00133238: the plate under a point, or ~0.
static u32 L_BlScrollArea_SelectionUnderTouch(blScrollArea* area, const blVec2& point)
{
    if (!BlRect_ContainsPoint(area->rect, point))
        return 0xffffffffu;
    f32 y = (area->rect.max.y - point.y) - area->scroll;
    u32 selection = 0xffffffffu;
    if (area->variablePlates == 1) {
        u32 top = 0;
        for (u32 i = 0; i < area->numPlates; i++) {
            if (static_cast<f32>(top) < y)
                selection = i;
            top += area->plateHeights[i];
        }
        if (area->numPlates < selection || selection == 0xffffffffu)
            return 0xffffffffu;
        if (area->firstVisible <= area->selected && area->selected < area->firstVisible + area->platesPerRender) {
            if (static_cast<f32>(selection * area->plateHeights[selection]) < y && area->selected < selection)
                y = y - area->expandedYOffset;
        }
        top = 0;
        for (u32 i = 0; i < area->numPlates; i++) {
            if (static_cast<f32>(top) < y)
                selection = i;
            top += area->plateHeights[i];
        }
    } else if (area->horizontal == 0) {
        selection = L_FloatToU32(y / area->plateHeight);
        if (area->firstVisible <= area->selected && area->selected < area->firstVisible + area->platesPerRender) {
            // the adjusted y is never used afterwards (faithful).
            if (static_cast<f32>(selection) * area->plateHeight < y && area->selected < selection)
                y = y - area->expandedYOffset;
        }
    } else {
        selection = L_FloatToU32(((area->rect.max.x - point.x) - area->scroll) / area->plateWidth);
    }
    if (area->numPlates <= selection)
        selection = 0xffffffffu;
    return selection;
}

// 001334bc
void BlScrollArea_TouchUp(blScrollArea* area, const blVec2& point, u32 tapped, int force)
{
    area->touching = 0;
    if (tapped == 0) {
        if (area->firstVisible == area->selected)
            L_BlScrollArea_ScrollChanged(area, 1);
        return;
    }
    u32 selection = L_BlScrollArea_SelectionUnderTouch(area, point);
    if (selection != 0xffffffffu && (area->selected != selection || force != 0)) {
        area->selected = selection;
        if (area->selectCallback != nullptr)
            area->selectCallback(area->selectContext, area, selection);
    }
}

// 00133548: the vertical case converts the negated index as unsigned (faithful).
void BlScrollArea_ScrollToItem(blScrollArea* area, u32 plate)
{
    if (area->horizontal == 0)
        area->scroll = static_cast<f32>(0u - plate) * area->plateHeight;
    else
        area->scroll = area->plateWidth * static_cast<f32>(plate);
}

// 0013359c
void BlScrollArea_SetTopPlate(blScrollArea* area, u32 plate)
{
    area->firstVisible = plate;
    if (area->variablePlates == 1) {
        s32 offset = 0;
        for (u32 i = 0; i < plate; i++)
            offset -= area->plateHeights[i];
        area->scroll = static_cast<f32>(offset);
    } else {
        area->scroll = -area->plateHeight * static_cast<f32>(plate);
    }
    L_BlScrollArea_ScrollChanged(area, 1);
    if (area->selected < area->firstVisible)
        area->scroll = area->scroll + area->expandedYOffset;
    area->velocity = 0.0f;
}

// 00133658
void BlScrollArea_SetSelected(blScrollArea* area, u32 plate, int scrollTo, int notify)
{
    if (plate >= area->numPlates)
        return;
    if (area->selected == plate && notify == 0) {
        puts("returning from setselected func in scroll area");
        return;
    }
    if (scrollTo != 0) {
        if (area->horizontal == 0) {
            if (area->variablePlates == 1) {
                s32 offset = 0;
                for (u32 i = 0; i < plate; i++)
                    offset -= area->plateHeights[i];
                area->scroll = (area->rect.max.y + static_cast<f32>(offset)) - (area->rect.max.y - area->rect.min.y);
            } else {
                area->scroll = (area->rect.max.y - (area->rect.max.y - area->rect.min.y))
                    - static_cast<f32>(plate) * area->plateHeight;
            }
        } else {
            area->scroll = area->rect.max.x - static_cast<f32>(plate) * area->plateWidth;
        }
    }
    area->selected = plate;
    if (notify != 0 && area->selectCallback != nullptr)
        area->selectCallback(area->selectContext, area, plate);
}

// 001337c0
u32 BlScrollArea_GetSelected(blScrollArea* area)
{
    return area->selected;
}

// 001337d0
int BlScrollArea_IgnoreNumPlates(blScrollArea* area, int ignore)
{
    area->ignoreNumPlates = ignore;
    return 0;
}

// 001337e4
void BlScrollArea_SetExpandedYOffset(blScrollArea* area, f32 offset)
{
    area->expandedYOffset = offset;
}

// 001337f4
f32 BlScrollArea_GetExpandedYOffset(blScrollArea* area)
{
    return area->expandedYOffset;
}
