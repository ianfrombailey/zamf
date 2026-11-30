// rect helpers (the object between bl_random and bl_resourcemgr).
#include "bl.h"
#include "bl_func.h"

// 0012720c
void BlClampRect(blRect& rect)
{
    BlClampVec(rect.min);
    BlClampVec(rect.max);
}

// 00127228: min and max put in order.
void BlFixRectangle(const blRect& rect, blRect& out)
{
    out.min.x = BlMin(rect.min.x, rect.max.x);
    out.max.x = BlMax(rect.min.x, rect.max.x);
    out.min.y = BlMin(rect.min.y, rect.max.y);
    out.max.y = BlMax(rect.min.y, rect.max.y);
}

// 00127294: false when they do not touch; out is the overlap.
bool BlIntersect(const blRect& a, const blRect& b, blRect& out)
{
    blRect fa;
    blRect fb;
    BlFixRectangle(a, fa);
    BlFixRectangle(b, fb);
    if (fa.max.x < fb.min.x || fa.min.x > fb.max.x || fa.min.y > fb.max.y || fa.max.y < fb.min.y)
        return false;
    out.min.x = BlMax(fa.min.x, fb.min.x);
    out.max.x = BlMin(fa.max.x, fb.max.x);
    out.min.y = BlMax(fa.min.y, fb.min.y);
    out.max.y = BlMin(fa.max.y, fb.max.y);
    return true;
}

// 00126b08: y grows upwards, so the top is max.y.
void BlGetAnchorPointInRect(const blRect& rect, bl2DAnchor anchor, blVec2& point)
{
    switch (anchor) {
    case kBlAnchorTopLeft:
        point.x = rect.min.x;
        point.y = rect.max.y;
        break;
    case kBlAnchorTop:
        point.x = (rect.min.x + rect.max.x) * 0.5f;
        point.y = rect.max.y;
        break;
    case kBlAnchorTopRight:
        point.x = rect.max.x;
        point.y = rect.max.y;
        break;
    case kBlAnchorLeft:
        point.x = rect.min.x;
        point.y = (rect.min.y + rect.max.y) * 0.5f;
        break;
    case kBlAnchorCenter:
        point.x = (rect.min.x + rect.max.x) * 0.5f;
        point.y = (rect.min.y + rect.max.y) * 0.5f;
        break;
    case kBlAnchorRight:
        point.x = rect.max.x;
        point.y = (rect.min.y + rect.max.y) * 0.5f;
        break;
    case kBlAnchorBottomLeft:
        point.x = rect.min.x;
        point.y = rect.min.y;
        break;
    case kBlAnchorBottom:
        point.x = (rect.min.x + rect.max.x) * 0.5f;
        point.y = rect.min.y;
        break;
    case kBlAnchorBottomRight:
        point.x = rect.max.x;
        point.y = rect.min.y;
        break;
    default:
        break;
    }
}

// 00126c8c: the rect of the given size whose anchor point is at position.
void BlLayoutRectToAnchor(const blVec2& position, const blVec2& size, bl2DAnchor anchor, blRect& rect)
{
    switch (anchor) {
    case kBlAnchorTopLeft:
        rect.min.x = position.x;
        rect.min.y = position.y - size.y;
        rect.max.x = position.x + size.x;
        rect.max.y = position.y;
        break;
    case kBlAnchorTop:
        rect.min.x = position.x - size.x * 0.5f;
        rect.min.y = position.y - size.y;
        rect.max.x = position.x + size.x * 0.5f;
        rect.max.y = position.y;
        break;
    case kBlAnchorTopRight:
        rect.min.x = position.x - size.x;
        rect.min.y = position.y - size.y;
        rect.max.x = position.x;
        rect.max.y = position.y;
        break;
    case kBlAnchorLeft:
        rect.min.x = position.x;
        rect.min.y = position.y - size.y * 0.5f;
        rect.max.x = position.x + size.x;
        rect.max.y = position.y + size.y * 0.5f;
        break;
    case kBlAnchorCenter:
        rect.min.x = position.x - size.x * 0.5f;
        rect.min.y = position.y - size.y * 0.5f;
        rect.max.x = position.x + size.x * 0.5f;
        rect.max.y = position.y + size.y * 0.5f;
        break;
    case kBlAnchorRight:
        rect.min.x = position.x - size.x;
        rect.min.y = position.y - size.y * 0.5f;
        rect.max.x = position.x;
        rect.max.y = position.y + size.y * 0.5f;
        break;
    case kBlAnchorBottomLeft:
        rect.min.x = position.x;
        rect.min.y = position.y;
        rect.max.x = position.x + size.x;
        rect.max.y = position.y + size.y;
        break;
    case kBlAnchorBottom:
        rect.min.x = position.x - size.x * 0.5f;
        rect.min.y = position.y;
        rect.max.x = position.x + size.x * 0.5f;
        rect.max.y = position.y + size.y;
        break;
    case kBlAnchorBottomRight:
        rect.min.x = position.x - size.x;
        rect.min.y = position.y;
        rect.max.x = position.x;
        rect.max.y = position.y + size.y;
        break;
    default:
        break;
    }
}

// 00127000: the centre of the rect laid out at the anchor. top right keeps position.y, as in the original.
void BlGetRectCentreForAnchor(const blVec2& position, const blVec2& size, bl2DAnchor anchor, blVec2& centre)
{
    switch (anchor) {
    case kBlAnchorTopLeft:
        centre.x = position.x + size.x * 0.5f;
        centre.y = position.y - size.y * 0.5f;
        break;
    case kBlAnchorTop:
        centre.x = position.x;
        centre.y = position.y - size.y * 0.5f;
        break;
    case kBlAnchorTopRight:
        centre.x = position.x - size.x * 0.5f;
        centre.y = position.y;
        break;
    case kBlAnchorLeft:
        centre.x = position.x + size.x * 0.5f;
        centre.y = position.y;
        break;
    case kBlAnchorCenter:
        centre.x = position.x;
        centre.y = position.y;
        break;
    case kBlAnchorRight:
        centre.x = position.x - size.x * 0.5f;
        centre.y = position.y;
        break;
    case kBlAnchorBottomLeft:
        centre.x = position.x + size.x * 0.5f;
        centre.y = position.y + size.y * 0.5f;
        break;
    case kBlAnchorBottom:
        centre.x = position.x;
        centre.y = position.y + size.y * 0.5f;
        break;
    case kBlAnchorBottomRight:
        centre.x = position.x - size.x * 0.5f;
        centre.y = position.y + size.y * 0.5f;
        break;
    default:
        break;
    }
}
