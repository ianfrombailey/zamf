// the main game hud: the top bar (level, health, energy, money) and the location plate (default_hud.cpp).
#pragma once

#include "bl_guardedarray.h"
#include "bloo/bl_event.h"
#include "bloo/bl_hud.h"

class CHudElement;
class CWrappedButtonElement;
template <class T> class CProgressBarHudElement;
template <class T> class CTextHudElement;
template <class T> class CCounterHudElement;
class blSceneObject;

class DefaultHud : public Hud {
public:
    DefaultHud();
    ~DefaultHud() override;
    void Init() override;
    void Hide() override;
    void OpenSettings(blEvent* event);
    void OpenMap(blEvent* event);
    void OpenStore(blEvent* event);
    void Disable(u32 item, int instant);
    void Enable(u32 item);
    void Refresh();
    void ProgressBarStateChange(blEvent* event);
    void ExpBarFilled(blEvent* event);
    void OnPlayerReadyForUpdate(blEvent* event);
    void FortifySafehouse(blEvent* event);
    void SwitchLocationType(u32 type, int instant);
    void SetLocationHasSubText(int hasSubText);
    void SlideHudOut(int keepTop);
    void SlideHudIn();
    void SlideTopIn();
    void SlideOutCompleteCallBack(blEvent* event);
    void OnPlayerTookHit(blEvent* event);
    void OnPlayerWounded(blEvent* event);
    void OnHealthEffectComplete(blEvent* event);
    void OnPlayerExhausted(blEvent* event);
    void OnPlayerRefreshed(blEvent* event);
    static void EnableLowEnergyMode();
    static void DisableLowEnergyMode();
    void UpdateEnergyTimer(f32 elapsed);

    blGuardedArray<CHudElement*, 2> m_panels;                    // 0x18: the top bar, the location plate
    blGuardedArray<CWrappedButtonElement*, 7> m_buttons;          // 0x20: energy, get more, cash, gold, fortify,
                                                                 // map, settings
    blGuardedArray<CProgressBarHudElement<int>*, 3> m_bars;       // 0x3c: health, exp, energy
    blGuardedArray<CTextHudElement<int>*, 3> m_numbers;           // 0x48: level, health, multiplier
    blGuardedArray<CTextHudElement<char*>*, 4> m_texts;           // 0x54: name, title, title 2, sub text
    blGuardedArray<CCounterHudElement<u32>*, 3> m_counters;       // 0x64: energy, gold, cash
    blSceneObject* m_pHeartDamaged;                               // 0x70
    blSceneObject* m_pLowEnergy;                                  // 0x74
    blVec2 m_plateIn;                                             // 0x78
    blVec2 m_plateOut;                                            // 0x80
    blVec2 m_topIn;                                               // 0x88
    blVec2 m_topOut;                                              // 0x90
    int m_storeOpened;                                            // 0x98: a store opened over a full screen ui
    u32 m_unknown9C;                                              // 0x9c
    int m_showTimer;                                              // 0xa0: the energy text shows the refill time
    f32 m_timer;                                                  // 0xa4
    char m_timerText[0x20];                                       // 0xa8
    int m_slidingOut;                                             // 0xc8
};
