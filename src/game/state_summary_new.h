// the episode summary state (state_summary_new.cpp): counts the five stats into the rank bar, gives the rank
// rewards and offers the next episode.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"
#include "episode_manager.h"
#include "loot_manager.h"

class DPlayer;
class blEvent;
class blSceneObject;

class SummaryStateNew : public virtual blGameState, public blSingleton<SummaryStateNew> {
public:
    SummaryStateNew();
    ~SummaryStateNew();
    void Init() override;
    void LSerializeInEpScoreTable();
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
    void OnFadedOut(blEvent* event);
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    bool NextEpisode(zamf::SEpisode* episode);
    void ToMainMenu();
    zamf::SEpisode* L_ActualEpisodeByIndex(u32 index);
    // 002d0624
    void SetCharacter(DPlayer* character) { m_pCharacter = character; }

    blSceneObject* m_pScene;                         // 0x004: episode_summary.bl2d
    blSceneObject* m_pStats;                         // 0x008
    blSceneObject* m_boxes[4];                       // 0x00c: the reward crates, one per rank above D
    blSceneObject* m_pBar;                           // 0x01c
    u32 m_unknown20;                                 // 0x020
    LootManager::SLoot* m_pLoot;                     // 0x024
    blGuardedArray<blSceneObject*, 5> m_descriptions; // 0x028
    blGuardedArray<blSceneObject*, 5> m_scores;      // 0x03c
    DPlayer* m_pCharacter;                           // 0x050
    u32 m_episode;                                   // 0x054: the active save's episode
    int m_buttonPressed;                             // 0x058
    int m_rankUpPending;                             // 0x05c: the bar filled, rank up when it stops
    int m_continueBar;                               // 0x060: the bar restarts after the rank up
    SScoringData m_scoring;                          // 0x064: quests, scavenged, kills, secrets, deaths
    SScoringData m_maxima;                           // 0x0b8: the score table's maxima
    SScoringData m_weights;                          // 0x10c: the points per stat
    blGuardedArray<zamf::SRankData, 8> m_ranks;      // 0x160
    u32 m_field;                                     // 0x220: the stat being counted
    u32 m_rank;                                      // 0x224: 0 D .. 4 A+
    u32 m_total;                                     // 0x228: points counted so far
    u32 m_unknown22C;                                // 0x22c
    u32 m_previousBest;                              // 0x230: the episode's best points before this run
};
CHECK_OFFSET(SummaryStateNew, m_pCharacter, 0x50);
CHECK_OFFSET(SummaryStateNew, m_ranks, 0x160);
CHECK_OFFSET(SummaryStateNew, m_previousBest, 0x230);
