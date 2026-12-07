// the event hud (event_hud.cpp): the sliding panel with the running event's score, rank and next reward, or an
// event's promo image.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_event.h"
#include "bloo/bl_eventhandler.h"
#include "bloo/bl_hud.h"
#include "zf_eventmanager.h"

class CHudElement;
class CWrappedButtonElement;
class blSceneObject;
template <class T> class CCounterHudElement;
template <class T> class CTextHudElement;
template <class T> class CProgressBarHudElement;

// ARM layout: Hud at 0, the event listeners at 0x18, the members from 0x1b0. ARM size 0x238.
class EventHud : public Hud, public blEventHandler<16> {
public:
    // the panel's state (m_state).
    enum EState {
        kStateOpening = 0,
        kStateOpen = 1,
        kStateClosing = 2,
        kStateClosed = 3,
        kStateNone = 4, // set by the constructor
    };

    static u32 kEventPanelAnimation_Open;       // 0040e950
    static u32 kEventPanelAnimation_Close;      // 0040e954
    static u32 kEventPanelAnimation_OpenPromo;  // 0040e958
    static u32 kEventPanelAnimation_OpenIdle;   // 0040e95c
    static u32 kEventPanelAnimation_ClosedIdle; // 0040e960

    EventHud();
    ~EventHud() override;
    void Init() override;
    void MoreInfo(blEvent* event);
    void TouchUp(blEvent* event);
    void Toggle(blEvent* event);
    void UpdateTimeUntilEvent(blEvent* event);
    void ToggleComplete(blEvent* event);
    void ExpandTouchArea();
    void CollapseTouchArea();
    void AddCallbacks(Hud* hud);
    void OnPromoHudExpanded(blEvent* event);
    void OnPromoHudCollapsed(blEvent* event);
    void SlideComplete(blEvent* event);
    void MoveUp();
    void MoveDown();
    void SlideOut();
    int IsPromoVisible();
    void ShowEventPromo(u32 id);
    void HideEventPromo();
    blVec2 GetEventHUDPosition();
    void SlideIn();
    void SlideDown(f32 amount);
    void SlideUp();
    void CreateMainPanel();
    void CreateButtons();
    void UpdateToLatestEventProgress(int rewarded, int pending);
    void UpdateEventProgress();
    void SetActiveEvent(u32 id);
    void SetEventReward(ZFEventManager::SEventReward* reward, int next);
    void SetRank(u32 rank);
    void SetScore(u32 score);
    void SetRemainingScore(u32 score);
    void SetEventColour(u32 colour);
    void SetEventIcons(const char* small, const char* medium, const char* large);
    void UpdateEventTimer(f32 elapsed);
    int HandleBackKey();

    blVec2 m_origin;                                          // 0x1b0: the panel's resting position
    blGuardedArray<CHudElement*, 2> m_elements;               // 0x1b8: 0 is the panel
    blGuardedArray<CTextHudElement<u32>*, 1> m_nextReward;    // 0x1c0: the score left to the next reward
    blGuardedArray<CCounterHudElement<u32>*, 2> m_counters;   // 0x1c4: score, rank
    blGuardedArray<CTextHudElement<char*>*, 3> m_texts;       // 0x1cc: reward text, item window text, promo timer
    blGuardedArray<CWrappedButtonElement*, 3> m_buttons;      // 0x1d8: event, more info, toggle
    blGuardedArray<CProgressBarHudElement<u32>*, 1> m_bars;   // 0x1e4: score bar
    blSceneObject* m_pNoReward;                               // 0x1e8: shown on the item marker when no reward is left
    blSceneObject* m_pPromoImage;                             // 0x1ec
    u32 m_state;                                              // 0x1f0
    u32 m_eventId;                                            // 0x1f4
    u32 m_rank;                                               // 0x1f8
    u32 m_score;                                              // 0x1fc
    u32 m_remaining;                                          // 0x200: score left to the next reward
    u32 m_nextScore;                                          // 0x204: the next reward's score
    blVec2 m_inPosition;                                      // 0x208: on screen
    blVec2 m_outPosition;                                     // 0x210: slid off to the right
    f32 m_slideOffset;                                        // 0x218
    f32 m_timer;                                              // 0x21c: toggles the score and time left every 5 s
    int m_promoVisible;                                       // 0x220
    u32 m_unknown224;                                         // 0x224
    int m_hideOnSlide;                                        // 0x228: hide once the slide is done
    int m_iconsSet;                                           // 0x22c
    int m_showTime;                                           // 0x230
    int m_noRewardShown;                                      // 0x234: m_pNoReward is on the item marker
};
CHECK_OFFSET(EventHud, m_origin, 0x1b0);
CHECK_OFFSET(EventHud, m_pNoReward, 0x1e8);
CHECK_OFFSET(EventHud, m_noRewardShown, 0x234);
