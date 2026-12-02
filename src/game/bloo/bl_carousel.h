// scrolling carousels (bl_carousel.cpp, object name not known): the children of a container scene laid out on a
// scroll area, with optional scale, fade, alpha, flip and snap-to-centre effects.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_scrollarea.h"
#include "bloo/bl_event.h"
#include "bloo/bl_eventhandler.h"

class blSceneObject;
class blGameObject;

// a carousel event: 900 item selected, 0x385 touch released, 0x386 scrolled, 0x387 snap done, 0x388 snapped.
class blCarouselEvent : public blEvent {
public:
    blCarouselEvent(u32 type, blGameObject* sender, u32 index);

    u32 m_index; // 0x0c
};

class blCarousel : public blEventHandler<16> {
public:
    // the effects SetEffect turns on and off.
    enum ESpecialEffect {
        kEffectScale = 0,
        kEffectFade = 1,
        kEffectAlpha = 2,
        kEffectFlip = 3,
        kEffectSnap = 4,
        kEffectCentre = 5,
        kEffectEvents = 6,
        kEffectVariablePlates = 7,
        kEffectIgnoreNumPlates = 8,
    };

    blCarousel(blSceneObject* parent, blVec2 size);
    ~blCarousel();
    void AddItem(blSceneObject* item);
    void RemoveItem(blSceneObject* item);
    void Reset();
    void Clear(int destroy);
    void SetEffect(ESpecialEffect effect, int enable);
    void Update() override;
    void OnAutoSelectionComplete(blEvent* event);
    void OnTouch(blEvent* event);
    static void UpdateCarousels();
    void EnableCarousel();
    void DisableCarousel(int keepVisible);
    void SetSpeed(f32 speed);
    void SetScrollThreshold(f32 threshold);
    u32 GetSelectionIndex();
    void SetSelectedItemIndex(u32 index);
    void MakeVertical(int vertical);
    u32 GetNumItems();
    void SetScrollboundsAdjustment(f32 x, f32 y);
    // 002129d4
    int IsEnabled() { return m_disabled == 0; }
    // 002129ec
    blSceneObject* GetContainer() { return m_pContainer; }
    // 00212a00
    void SetSpaceBetweenItems(f32 space) { m_spacing = space; }
    // 00212a14: adds to the last variable plate. with no plates the arm build's index -1 lands on variablePlates, the
    // word before the heights; the host does that explicitly instead of indexing 16 GB past the array.
    void AddHeight(u32 height)
    {
        if (m_variablePlates == 0)
            return;
        if (m_scroll.numPlates == 0)
            m_scroll.variablePlates += static_cast<int>(height);
        else
            m_scroll.plateHeights[m_scroll.numPlates - 1] += height;
    }
    // 00253fe4
    void SetScaleEffectFactor(f32 factor) { m_scaleEffectFactor = factor; }
    // 00253ffc
    blSceneObject* GetSelectedItem() { return m_pSelectedItem; }
    // 0029b39c
    void SetParentAsHudElement(int value) { m_parentAsHudElement = value; }

    static u32 s_numCarousels;                        // 003ff638
    static blGuardedArray<blCarousel*, 6> s_carousels; // 003ff63c

    blScrollArea m_scroll;          // 0x198
    blSceneObject* m_pContainer;    // 0x5f0
    blSceneObject* m_pSelectedItem; // 0x5f4
    f32 m_spacing;                  // 0x5f8
    f32 m_scaleEffectFactor;        // 0x5fc: the smallest scale
    f32 m_scrollThreshold;          // 0x600: a release closer than this selects
    blVec2 m_touchStart;            // 0x604
    int m_flip;                     // 0x60c
    int m_scale;                    // 0x610
    int m_fade;                     // 0x614
    int m_alpha;                    // 0x618
    int m_snap;                     // 0x61c
    int m_variablePlates;           // 0x620
    int m_centre;                   // 0x624
    int m_events;                   // 0x628
    blVec2 m_boundsAdjustment;      // 0x62c
    u32 m_unknown634;               // 0x634
    int m_vertical;                 // 0x638
    int m_disabled;                 // 0x63c
    int m_snapPending;              // 0x640: a release asked for a snap
    int m_autoSelecting;            // 0x644
    int m_parentAsHudElement;       // 0x648: the container belongs to a hud element
};
CHECK_OFFSET(blCarousel, m_scroll, 0x198);
CHECK_OFFSET(blCarousel, m_pContainer, 0x5f0);
CHECK_OFFSET(blCarousel, m_parentAsHudElement, 0x648);
