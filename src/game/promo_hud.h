// the promo hud (promo_hud.cpp): the sliding panel that shows the active promo's items.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_event.h"
#include "bloo/bl_eventhandler.h"
#include "bloo/bl_hud.h"

class CHudElement;
template <class T> class CCounterHudElement;
template <class T> class CTextHudElement;

// ARM layout: Hud at 0, the event listeners at 0x18, the members from 0x1b0. ARM size 0x23c.
class PromoHud : public Hud, public blEventHandler<16> {
public:
    static u32 kPromoPanelAnimation_Open;       // 0040f3d0
    static u32 kPromoPanelAnimation_Close;      // 0040f3d4
    static u32 kPromoPanelAnimation_OpenPromo;
    static u32 kPromoPanelAnimation_OpenIdle1;
    static u32 kPromoPanelAnimation_OpenIdle2;
    static u32 kPromoPanelAnimation_ClosedIdle;
    static u32 kPromoItemType_Skulls;
    static u32 kPromoItemType_Cash;
    static u32 kPromoItemType_Energy;
    static u32 kPromoItemType_Clothing;
    static u32 kPromoItemType_Item;
    static u32 kPromoPurchaseType_Skulls;
    static u32 kPromoPurchaseType_Cash;
    static u32 kPromoPurchaseType_IAP;

    PromoHud();
    ~PromoHud() override;
    void Init() override;

    void AddCallbacks(Hud* hud);
    void OnEventHudExpanded(blEvent* event);
    void OnEventHudCollapsed(blEvent* event);
    void TouchUp(blEvent* event);
    void OpenInAppStore(blEvent* event);
    int AwardItem(u32 index);
    void BuyItemCB(blEvent* event);
    void BuyItem(blEvent* event);
    void Toggle(blEvent* event);
    void ToggleComplete(blEvent* event);
    void ExpandTouchArea();
    void CollapseTouchArea();
    void SlideComplete(blEvent* event);
    void MoveUp();
    void MoveDown();
    void SlideOut();
    void UpdatePromo();
    int TestPromo();
    void SlideIn();
    void SlideDown(f32 amount);
    void SlideUp();
    void CreateMainPanel();
    void CreateButtons();
    void UpdatePromoTimer(f32 elapsed);
    u32 GetNumItems();
    bool HasPromo();

    // the panel's state (m_state).
    enum EState {
        kStateOpening = 0,
        kStateOpenOne = 1, // open on one item
        kStateOpenTwo = 2, // open on two items
        kStateClosing = 3,
        kStateClosed = 4,
        kStateHidden = 5, // set by the constructor
    };

    blVec2 m_origin;                                       // 0x1b0: the panel's resting position
    blGuardedArray<CHudElement*, 2> m_elements;            // 0x1b8: 0 is the panel
    blGuardedArray<CTextHudElement<char*>*, 13> m_texts;   // 0x1c0
    blGuardedArray<CCounterHudElement<u32>*, 1> m_timers;  // 0x1f4
    u8 m_unknown1F8[0x10];                                 // 0x1f8
    u8 m_unknown208[0x10];                                 // 0x208
    u32 m_unknown218;                                      // 0x218
    u32 m_state;                                           // 0x21c
    blVec2 m_inPosition;                                   // 0x220: on screen
    blVec2 m_outPosition;                                  // 0x228: slid off to the right
    f32 m_slideOffset;                                     // 0x230
    f32 m_elapsed;                                         // 0x234: time the timer has run
    int m_touched;                                         // 0x238: set by a touch on the promo marker until the slide is done
};
