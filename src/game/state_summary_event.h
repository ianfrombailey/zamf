// the event summary state (state_summary_event.cpp): the player's event rank (F to A+), its ranking-tier bonus
// item and the end rewards.
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"
#include "loot_manager.h"
#include "zf_eventmanager.h"

class DPlayer;
class blEvent;
class blSceneObject;

class SummaryStateEvent : public virtual blGameState, public blSingleton<SummaryStateEvent> {
public:
    SummaryStateEvent();
    ~SummaryStateEvent();
    void SetupScenes();
    void Init() override;
    void PollEventData();
    void InfoButton(blEvent* event);
    void BackButton(blEvent* event);
    void TrashItem(blEvent* event);
    void BeginCounting(blEvent* event);
    void OnFieldSlam(blEvent* event);
    void OnSlamComplete(blEvent* event);
    void OnCountComplete(blEvent* event);
    void OnRankUp(blEvent* event);
    void OnRankUpComplete(blEvent* event);
    void OnAllCountsComplete(blEvent* event);
    void OnBarAnimComplete(blEvent* event);
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void HandleButtonTouch(blEvent* event);
    void TimeForAReward(const ZFEventManager::SEventReward* reward);
    void OnFadedOut(blEvent* event);
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void ToMainMenu();
    void OnGroupDataReceived(blEvent* event);
    // 002eba98
    void SetEventID(u32 id) { m_eventID = id; }
    // 002ebaa8
    u32 GetEventID() { return m_eventID; }
    // 002ebab8
    void SetCharacter(DPlayer* character) { m_pCharacter = character; }

    blSceneObject* m_pScene;                    // 0x04: episode_summary.bl2d
    blSceneObject* m_pStats;                    // 0x08
    u32 m_unknownC;                             // 0x0c
    blSceneObject* m_pBar;                      // 0x10
    u32 m_unknown14;                            // 0x14
    blSceneObject* m_bonusTexts[4];             // 0x18
    LootManager::SLoot* m_pLoot;                // 0x28
    DPlayer* m_pCharacter;                      // 0x2c
    u32 m_unknown30;                            // 0x30
    int m_buttonPressed;                        // 0x34
    int m_rankUpPending;                        // 0x38
    int m_continueBar;                          // 0x3c
    u32 m_rank;                                 // 0x40: 0 F .. 6 A+
    u32 m_unknown44;                            // 0x44
    u32 m_targetRank;                           // 0x48
    u32 m_unknown4C;                            // 0x4c
    u32 m_unknown50;                            // 0x50
    ZFEventManager::SEventRankingTier* m_pTier; // 0x54: the player's ranking tier
    u32 m_unknown58;                            // 0x58
    u32 m_eventID;                              // 0x5c
};
CHECK_OFFSET(SummaryStateEvent, m_pCharacter, 0x2c);
CHECK_OFFSET(SummaryStateEvent, m_eventID, 0x5c);
