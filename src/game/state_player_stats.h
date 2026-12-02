// the player-status state (state_player_stats.cpp): the stats screen where skill points are spent on attack,
// energy, health and luck, or reset for gold.
#pragma once

#include "bl.h"
#include "Decomp.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blEvent;
class blSceneObject;

class PlayerStatusState : public virtual blGameState, public blSingleton<PlayerStatusState> {
public:
    // the stats a skill point goes to (ICharacter's kAttributeStat* values); kStatAll is every stat.
    enum EPlayerStatID : u32 {
        kStatAttack = 0xb,
        kStatEnergy = 0xc,
        kStatHealth = 0xd,
        kStatLuck = 0xe,
        kStatAll = 0xf,
    };

    PlayerStatusState();
    ~PlayerStatusState();
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    int HandleBackKey() override;
    void LoadResources();
    void UpdateUnusedSkillPoint(int recount);
    void UpdatePlayerStats();
    void SetSkillPoints(EPlayerStatID stat, int assign);
    void DoBtnAnimation(u32 sprite);
    void SetButtonState(u32 stat, int enabled);
    void CloseEvent(blEvent* event);
    void InventoryButton(blEvent* event);
    void Customize(blEvent* event);
    void OnResetPoints(blEvent* event);
    void OnSkillPointSet(blEvent* event);
    void OnAnimationEnd(blEvent* event);
    void OnMenuConfirm(blEvent* event);

    blSceneObject* m_pScene;                     // 0x04: stats_screen.bl2d
    // 0-3 the stat markers (attack, energy, health, luck), 4-7 damage, health, energy and luck amounts, 8 the
    // points, 9 the reset cost.
    blGuardedArray<blSceneObject*, 10> m_texts; // 0x08
    u32 m_totalSkillPoints;                     // 0x30: unspent plus spent
    int m_wasFacingLeft;                        // 0x34: the player is turned back on cleanup
    blSceneObject* m_pNotice;                   // 0x38: notification_bounce.bl2d
};
CHECK_OFFSET(PlayerStatusState, m_pScene, 0x4);
CHECK_OFFSET(PlayerStatusState, m_pNotice, 0x38);
