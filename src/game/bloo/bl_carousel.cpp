// scrolling carousels: the container's children are placed on the scroll area's plates every frame.
#include "bl_carousel.h"
#include "Decomp.h"
#include "bloo/bl_app.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "bloo/bl_levelobject.h"

u32 blCarousel::s_numCarousels;
blGuardedArray<blCarousel*, 6> blCarousel::s_carousels;

// 000c07cc
blCarouselEvent::blCarouselEvent(u32 type, blGameObject* sender, u32 index)
{
    m_type = type;
    m_pSender = sender;
    m_index = index;
}

// 000c1174: 1 at the middle of the range, falling to 0 at both ends.
static f32 L_ProgressRelativeToCenter(f32 value, f32 low, f32 high)
{
    f32 t = (value - low) / (high - low);
    if (t > 0.5f)
        t = 0.5f - (t - 0.5f);
    return t / 0.5f;
}

// 000c11e4: the scroll area's selection callback does nothing.
static void L_SelectionChanged(void* context, blScrollArea* area, u32 plate) {}

// 000c11f0: a horizontal carousel on the parent scene, clipped to the size.
blCarousel::blCarousel(blSceneObject* parent, blVec2 size)
{
    m_pContainer = parent;
    m_parentAsHudElement = 0;
    s_carousels[s_numCarousels++] = this;
    BlScrollArea_Init(&m_scroll, L_SelectionChanged, this);
    BlScrollArea_IgnoreNumPlates(&m_scroll, 1);
    m_pContainer->AddEventCallback(100, this, &blCarousel::OnTouch, &m_scroll);
    m_pContainer->AddEventCallback(101, this, &blCarousel::OnTouch, &m_scroll);
    IGame::GetGrandParent()->AddEventCallback(102, this, &blCarousel::OnTouch, &m_scroll);
    m_pContainer = parent;
    m_pContainer->SetClippingDims(size.x, size.y);
    m_pContainer->SetWidth(size.x);
    m_pContainer->SetHeight(size.y);
    m_scrollThreshold = 10.0f;
    m_touchStart.x = 0.0f;
    m_touchStart.y = 0.0f;
    m_pSelectedItem = nullptr;
    m_spacing = 5.0f;
    m_boundsAdjustment.x = 0.0f;
    m_boundsAdjustment.y = 0.0f;
    m_scaleEffectFactor = 0.5f;
    m_disabled = 0;
    m_snapPending = 1;
    m_autoSelecting = 0;
    m_variablePlates = 0;
    m_fade = 0;
    m_alpha = 0;
    m_scale = 0;
    m_flip = 0;
    m_events = 1;
    m_snap = 1;
    m_centre = 0;
    MakeVertical(0);
    Reset();
}

// 000c1488: the items are released; the container is deleted unless a hud element owns it.
blCarousel::~blCarousel()
{
    blCarousel* self = this;
    s_carousels.Remove(self);
    s_numCarousels--;
    blSceneNode* node = m_pContainer->GetNode()->GetFirstChild();
    while (node != nullptr) {
        RemoveItem(node->GetObject());
        node = m_pContainer->GetNode()->GetFirstChild();
    }
    m_pContainer->RemoveEventCallback(100, this, &blCarousel::OnTouch);
    m_pContainer->RemoveEventCallback(101, this, &blCarousel::OnTouch);
    IGame::GetGrandParent()->RemoveEventCallback(101, this, &blCarousel::OnTouch);
    IGame::GetGrandParent()->RemoveEventCallback(102, this, &blCarousel::OnTouch);
    if (m_parentAsHudElement == 0) {
        if (m_pContainer != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pContainer);
            m_pContainer = nullptr;
        }
    } else {
        m_pContainer = nullptr;
    }
}

// 000c1640: a plate is as large as the largest item plus the spacing.
void blCarousel::AddItem(blSceneObject* item)
{
    item->SetTouchable(0);
    m_pContainer->GetNode()->AddChild(item);
    if (m_variablePlates == 0) {
        blVec2 dims = BlScrollArea_GetPlateDims(&m_scroll, 0);
        if (m_vertical == 0) {
            if (dims.x < item->GetRealWidth() + m_spacing)
                BlScrollArea_SetPlateWidth(&m_scroll, item->GetRealWidth() + m_spacing);
        } else if (dims.y < item->GetRealHeight() + m_spacing) {
            BlScrollArea_SetPlateHeight(&m_scroll, item->GetHeight() + m_spacing);
        }
        BlScrollArea_SetNumPlates(&m_scroll, m_pContainer->GetNode()->GetNumChildren());
    } else {
        BlScrollArea_SetNumVariablePlates(&m_scroll, m_pContainer->GetNode()->GetNumChildren());
        f32 height = item->GetHeight() + m_spacing;
        BlScrollArea_SetSpecificPlateHeight(&m_scroll, height, m_pContainer->GetNode()->GetNumChildren() - 1);
    }
}

// 000c181c: the rest are spaced again by the removed item's size.
void blCarousel::RemoveItem(blSceneObject* item)
{
    item->SetTouchable(1);
    item->SetSubRender(0);
    m_pContainer->GetNode()->RemoveChild(item);
    u32 index = 0;
    for (blSceneNode* node = m_pContainer->GetNode()->GetFirstChild(); node != nullptr; node = node->GetNextSibling()) {
        blGameObject* object = node->GetObject();
        if (m_vertical == 0)
            object->SetX((f32)index * (m_spacing + item->GetWidth()));
        else
            object->SetY((f32)index * (m_spacing + item->GetHeight()));
        index++;
    }
    BlScrollArea_SetNumPlates(&m_scroll, m_pContainer->GetNode()->GetNumChildren());
}

// 000c195c
void blCarousel::Reset()
{
    m_pSelectedItem = nullptr;
    BlScrollArea_SetPlateHeight(&m_scroll, 0.0f);
    BlScrollArea_SetPlateWidth(&m_scroll, 0.0f);
    BlScrollArea_SetSelected(&m_scroll, 0, 0, 1);
    BlScrollArea_SetNumPlates(&m_scroll, 1);
    BlScrollArea_Update(&m_scroll);
    BlScrollArea_SetNumPlates(&m_scroll, 0);
}

// 000c19d4: removes every item, deleting them (or recycling their level objects) when asked.
void blCarousel::Clear(int destroy)
{
    Reset();
    blSingleton<blEventManager>::Instance()->ResetActiveTargets();
    blSceneNode* node = m_pContainer->GetNode()->GetFirstChild();
    if (node == nullptr)
        return;
    do {
        blSceneObject* item = node->GetObject();
        RemoveItem(item);
        if (destroy != 0) {
            if (item->GetLevelObject() == nullptr) {
                if (item != nullptr)
                    blSingleton<blObjectManager>::Instance()->PrepareToDelete(item);
            } else {
                static_cast<blLevelObject*>(item->GetLevelObject())->Recycle();
            }
        }
        node = m_pContainer->GetNode()->GetFirstChild();
    } while (node != nullptr);
    m_pSelectedItem = nullptr;
    BlScrollArea_SetNumPlates(&m_scroll, 0);
}

// 000c1ab8
void blCarousel::SetEffect(ESpecialEffect effect, int enable)
{
    switch (effect) {
    case kEffectScale:
        m_scale = enable;
        break;
    case kEffectFade:
        m_fade = enable;
        break;
    case kEffectAlpha:
        m_alpha = enable;
        break;
    case kEffectFlip:
        m_flip = enable;
        break;
    case kEffectSnap:
        m_snap = enable;
        break;
    case kEffectCentre:
        m_centre = enable;
        break;
    case kEffectEvents:
        m_events = enable;
        break;
    case kEffectVariablePlates:
        m_variablePlates = enable;
        break;
    case kEffectIgnoreNumPlates:
        BlScrollArea_IgnoreNumPlates(&m_scroll, enable);
        break;
    }
}

// 000c1b78: places every item on its plate with the effects, hides the ones outside the clip; a snapping
// carousel picks the item nearest the middle, and once the scroll slows tweens everything onto it.
void blCarousel::Update()
{
    if (m_autoSelecting != 0)
        return;
    if (m_disabled != 0)
        return;
    int visible;
    if (m_pContainer->GetNumRegisteredParents() == 0) {
        visible = m_pContainer->IsVisible(0);
    } else if (m_pContainer->GetRegisteredParentAt(0) == nullptr) {
        visible = 1;
    } else {
        visible = m_pContainer->IsVisible(m_pContainer->GetRegisteredParentAt(0)->GetUniqueID());
    }
    if (visible == 0)
        return;
    blSceneNode* node = m_pContainer->GetNode()->GetFirstChild();
    if (node == nullptr)
        return;
    blRect clip = m_pContainer->GetFinalClippingRect();
    blRect bounds = m_pContainer->GetBounds();
    blVec2 dims = BlRect_GetDimensions(bounds);
    blVec2 position = m_pContainer->GetPosition();
    BlScrollArea_SetRect(&m_scroll, clip);
    BlScrollArea_Update(&m_scroll);
    if (m_pContainer->GetNode()->GetParentNode() == nullptr) {
        bounds = m_pContainer->GetFinalbounds();
        position.x = m_pContainer->GetFinalPosition().x + m_pContainer->GetRealWidth() * 0.5f;
        position.y = m_pContainer->GetFinalPosition().y + m_pContainer->GetRealHeight() * 0.5f;
    }
    f32 centre = position.x;
    f32 low = bounds.min.x;
    f32 high = bounds.max.x;
    if (m_vertical != 0) {
        low = bounds.min.y;
        high = bounds.max.y;
        centre = position.y;
    }
    f32 value = 0.0f;
    f32 progress = 0.0f;
    f32 best = 0.0f;
    u32 bestIndex = (u32)-1;
    blSceneObject* item = nullptr;
    u32 index = 0;
    while (node != nullptr) {
        item = node->GetObject();
        blVec2 plate = BlScrollArea_GetPlateRenderPos(&m_scroll, index);
        if (m_vertical == 0) {
            value = plate.x;
            if (m_centre != 0)
                value = value - dims.x * 0.5f + item->GetWidth() * 0.5f;
            item->SetX(value);
            if (m_flip != 0) {
                if (value <= 0.0f && !item->IsFlippedX())
                    item->FlipX();
                else if (value > 0.0f && item->IsFlippedX())
                    item->FlipX();
            }
        } else {
            value = plate.y - high;
            if (m_centre != 0) {
                f32 half = BlAbs(item->GetHeight()) * -0.5f;
                value = value + (dims.y * 0.5f + half);
            }
            value = -value;
            item->SetY(value);
            if (m_flip != 0) {
                if (value <= 0.0f && !item->IsFlippedY())
                    item->FlipY();
                else if (value > 0.0f && item->IsFlippedY())
                    item->FlipY();
            }
        }
        if (m_centre == 0) {
            value = value + centre;
            progress = L_ProgressRelativeToCenter(value, low, high);
        }
        if (m_snap != 0 && (progress > best || m_pSelectedItem == nullptr)) {
            m_pSelectedItem = item;
            bestIndex = index;
            best = progress;
        }
        if (m_scale != 0) {
            if (m_scaleEffectFactor > progress)
                item->SetScale(m_scaleEffectFactor, m_scaleEffectFactor);
            else
                item->SetScale(progress, progress);
        }
        if (m_alpha != 0)
            item->SetAlpha(progress);
        if (m_fade != 0) {
            progress = BlAbs(progress - 1.0f);
            item->SetFade(progress);
        }
        blRect itemBounds = item->GetBounds();
        int inside = 1;
        if (clip.max.x < itemBounds.min.x)
            inside = 0;
        if (clip.min.x > itemBounds.max.x)
            inside = 0;
        if (clip.min.y > itemBounds.max.y)
            inside = 0;
        if (clip.max.y < itemBounds.min.y)
            inside = 0;
        item->SetVisible(inside != 0 ? 1 : 0);
        node = node->GetNextSibling();
        index++;
    }
    if (m_snap == 0)
        return;
    if (m_snapPending == 0)
        return;
    if (!(BlAbs(m_scroll.velocity) < 5.0f))
        return;
    BlScrollArea_ScrollToItem(&m_scroll, bestIndex);
    // the centring uses the last item of the pass above for every item (faithful).
    node = m_pContainer->GetNode()->GetFirstChild();
    index = 0;
    while (node != nullptr) {
        blVec2 plate = BlScrollArea_GetPlateRenderPos(&m_scroll, index);
        blTweener::blTweenObject* tween =
            blSingleton<blTweener>::Instance()->AddTween(node->GetObject(), 350, (blTweener::ETweenProgress_Style)0);
        if (m_vertical == 0) {
            value = plate.x;
            if (m_centre != 0)
                value = value - dims.x * 0.5f + item->GetWidth() * 0.5f;
            tween->TweenX(value);
        } else {
            value = plate.y - high;
            if (m_centre != 0) {
                f32 half = BlAbs(item->GetHeight()) * -0.5f;
                value = value + (dims.y * 0.5f + half);
            }
            value = -value;
            tween->TweenY(value);
        }
        if (m_centre == 0) {
            value = value + centre;
            progress = L_ProgressRelativeToCenter(value, low, high);
        }
        if (m_scale != 0) {
            if (m_scaleEffectFactor > progress)
                tween->TweenScaleX(m_scaleEffectFactor)->TweenScaleY(m_scaleEffectFactor);
            else
                tween->TweenScaleX(progress)->TweenScaleY(progress);
        }
        if (m_alpha != 0)
            tween->TweenAlpha(progress);
        if (m_fade != 0) {
            progress = BlAbs(progress - 1.0f);
            tween->TweenFade(progress);
        }
        node = node->GetNextSibling();
        index++;
    }
    blSingleton<blTimer>::Instance()->AddDelay(360, this, &blCarousel::OnAutoSelectionComplete, nullptr, 0);
    blCarouselEvent snapped(0x388, m_pSelectedItem, bestIndex);
    RaiseEvent(&snapped);
    m_autoSelecting = 1;
    m_snapPending = 0;
    blCarouselEvent done(0x387, nullptr, 0);
    RaiseEvent(&done);
    m_scroll.velocity = 0.0f;
}

// 000c2580
void blCarousel::OnAutoSelectionComplete(blEvent* event)
{
    m_autoSelecting = 0;
}

// 000c2598: down starts a drag (the release is caught anywhere), moves scroll (0x386 past the threshold), a
// release near its start selects the plate under it (or the snapped item).
void blCarousel::OnTouch(blEvent* event)
{
    if (m_disabled != 0)
        return;
    blScrollArea* area = &m_scroll;
    blTouchEvent* touch = static_cast<blTouchEvent*>(event);
    if (event->m_type == 0x65) {
        IGame::GetGrandParent()->RemoveEventCallback(101, this, &blCarousel::OnTouch);
        if (m_events != 0) {
            m_snapPending = 1;
            blCarouselEvent released(0x385, m_pContainer, 0);
            RaiseEvent(&released);
        }
        BlScrollArea_TouchUp(area, touch->m_position, 1, 0);
        blVec2 start = {area->touchStartX, area->touchStartY};
        if (BlVec2_DistanceBetweenPoints(start, touch->m_position) < m_scrollThreshold) {
            u32 selected;
            if (m_snap == 0) {
                selected = BlScrollArea_GetSelected(&m_scroll);
                u32 i = 0;
                for (blSceneNode* node = m_pContainer->GetNode()->GetFirstChild(); node != nullptr;
                     node = node->GetNextSibling()) {
                    if (i == selected) {
                        m_pSelectedItem = node->GetObject();
                        break;
                    }
                    i++;
                }
            } else {
                selected = GetSelectionIndex();
            }
            blCarouselEvent chosen(900, m_pSelectedItem, selected);
            RaiseEvent(&chosen);
        }
        m_touchStart.x = 0.0f;
        m_touchStart.y = 0.0f;
    } else if (event->m_type == 0x66) {
        static const blVec2 kZero = {0.0f, 0.0f};
        if (m_events != 0 && touch->m_position != m_touchStart && m_touchStart != kZero) {
            BlScrollArea_TouchMove(area, touch->m_position);
            if (BlVec2_DistanceBetweenPoints(touch->m_position, m_touchStart) > m_scrollThreshold) {
                blCarouselEvent scrolled(0x386, m_pContainer, 0);
                RaiseEvent(&scrolled);
            }
        }
    } else if (event->m_type == 100) {
        IGame::GetGrandParent()->AddEventCallback(101, this, &blCarousel::OnTouch, &m_scroll);
        BlScrollArea_TouchDown(area, touch->m_position);
        m_touchStart = touch->m_position;
    }
}

// 000c2880
void blCarousel::UpdateCarousels()
{
    for (u32 i = 0; i < s_numCarousels; i++)
        s_carousels[i]->Update();
}

// 000c28d4
void blCarousel::EnableCarousel()
{
    m_disabled = 0;
    m_pContainer->SetTouchable(1);
    m_pContainer->EnableClipping();
    for (blSceneNode* node = m_pContainer->GetNode()->GetFirstChild(); node != nullptr; node = node->GetNextSibling())
        node->GetObject()->SetVisible(1);
}

// 000c2968: unless kept visible, the items hide too.
void blCarousel::DisableCarousel(int keepVisible)
{
    m_disabled = 1;
    if (keepVisible != 0)
        return;
    m_pContainer->SetTouchable(0);
    m_pContainer->DisableClipping();
    for (blSceneNode* node = m_pContainer->GetNode()->GetFirstChild(); node != nullptr; node = node->GetNextSibling())
        node->GetObject()->SetVisible(0);
}

// 000c2a08: sets the scroll velocity and asks for a snap.
void blCarousel::SetSpeed(f32 speed)
{
    m_snapPending = 1;
    m_scroll.velocity = speed;
}

// 000c2a28
void blCarousel::SetScrollThreshold(f32 threshold)
{
    m_scrollThreshold = threshold;
}

// 000c2a3c
u32 blCarousel::GetSelectionIndex()
{
    blSceneNode* node = m_pContainer->GetNode();
    if (node == nullptr || m_pSelectedItem == nullptr)
        return 0;
    return node->GetIndexOfChildNode(m_pSelectedItem->GetNode());
}

// 000c2a8c
void blCarousel::SetSelectedItemIndex(u32 index)
{
    BlScrollArea_SetSelected(&m_scroll, index, 0, 1);
}

// 000c2ab0
void blCarousel::MakeVertical(int vertical)
{
    m_vertical = vertical;
    BlScrollArea_SetHorizontalFlag(&m_scroll, m_vertical == 0);
    blSceneNode* first = m_pContainer->GetNode()->GetFirstChild();
    if (first == nullptr)
        return;
    blGameObject* item = first->GetObject();
    blVec2 dims = BlScrollArea_GetPlateDims(&m_scroll, 0);
    if (m_vertical == 0) {
        if (dims.x < item->GetRealWidth() + m_spacing)
            BlScrollArea_SetPlateWidth(&m_scroll, item->GetRealWidth() + m_spacing);
    } else if (dims.y < item->GetRealHeight() + m_spacing) {
        BlScrollArea_SetPlateHeight(&m_scroll, item->GetRealHeight() + m_spacing);
    }
    BlScrollArea_SetNumPlates(&m_scroll, m_pContainer->GetNode()->GetNumChildren());
}

// 000c2c30
u32 blCarousel::GetNumItems()
{
    if (m_pContainer->GetNode() == nullptr)
        return 0;
    return m_pContainer->GetNode()->GetNumChildren();
}

// 000c2c74
void blCarousel::SetScrollboundsAdjustment(f32 x, f32 y)
{
    m_boundsAdjustment.x = x;
    m_boundsAdjustment.y = y;
}
