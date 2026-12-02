// the combat controller (zf_combatcontroller.cpp): zooms in on a fight with an enemy, runs the attack options in
// the enemy hud and the quick time events, and zooms back out.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_stringtable.h"
#include "decorator_player.h"
#include "item_components.h"
#include "location_manager.h"
#include "bloo/bl_event.h"
#include "bloo/bl_eventhandler.h"
#include "bloo/bl_singleton.h"

class DEnemy;
class DPlayer;
class EnemyHud;
namespace zamf {
struct SQuickAction;
}

// raised by the combat controller: 0x640 ended, 0x641 started, 0x642 shutting down. ARM size 0xc.
class blCombatEvent : public blEvent {
public:
    // 002e3870
    blCombatEvent(u32 type, void* userData)
    {
        m_type = type;
        m_pUserData = userData;
    }
};

class zfCombatController : public blSingleton<zfCombatController>, public blEventHandler<32> {
public:
    zfCombatController();
    ~zfCombatController();
    void Init();
    void TearDown();
    void Activate();
    void ZoomIn();
    void ZoomOut();
    void HideBubble();
    void EnterStore();
    void ReturnFromStore();
    void UpdateHud(blEvent* event);
    void PollPlayerAttacks();
    void RequestShutdown();
    void FastDeactivate();
    void Deactivate();
    void RollOutOptions();
    void RollInOptions();
    void OnHudReady(blEvent* event);
    void OnHudCollapsed(blEvent* event);
    void OnHudClear(blEvent* event);
    void OnFailedPopup(blEvent* event);
    void PerformAction();
    void OnPlayerAttack(blEvent* event);
    void OnPlayerAttackEnd(blEvent* event);
    void OnZombieAttack();
    void OnZombieAttackEnd(blEvent* event);
    int HandleBackKey();
    void OnCancelPressed(blEvent* event);
    void OnZoomedIn(blEvent* event);
    void OnZoomedOut(blEvent* event);
    void OnActivated(blEvent* event);
    void OnDeactivated(blEvent* event);
    zamf::SQuickAction* ChooseQuickTime(u32* flags, u32 kind);
    void StartQuickTime();
    // 001810f8
    void GotoIAP() { m_openStore = 1; }
    // 001810e4
    void GotoPremium() { m_openMerchant = 1; }
    // 0018110c
    void Broken() { m_broken = 1; }
    // 00181120
    // 00181120
    void SetLevelUpQueued(int queued) { m_levelUp = queued; }
    void OnQuickTimeExpire(blEvent* event);
    void SetTargetEnemy(DEnemy* enemy);
    void OnPlayerTouchQTE(blEvent* event);
    void RegisterTweakerVars();
    static void DeregisterTweakerVars();
    static int SerializeQuickActions();
    void OnEnemySceneDeleted(blEvent* event);
    void Disable();
    void Enable();
    void SetNeedsReloadScene();

    // 0016fd70
    int IsActive() { return m_active; }
    // 0016fd50
    bool IsEnemy(DEnemy* enemy) { return m_pEnemy == enemy; }
    // 00230acc
    DEnemy* GetTargetEnemy() { return m_pEnemy; }
    // 001930cc
    void TargetDied()
    {
        m_targetDied = 1;
        RequestShutdown();
    }
    // 0019f140
    int IsBusy() { return m_busy; }
    // 0019f12c
    int IsInStore() { return m_inStore; }
    // 001ada54
    void SetCurrentPlayer(DPlayer* player) { m_pPlayer = player; }
    // 001ada68
    void SetZoomFactor(f32 zoom) { m_zoomFactor = zoom; }

    blVec2 m_savedScenePos;   // +318: the scene's position before the zoom
    f32 m_zoomFactor;         // +320
    DEnemy* m_pEnemy;         // +324
    DPlayer* m_pPlayer;       // +328
    EnemyHud* m_pHud;         // +32c
    int m_enabled;            // +330
    int m_active;             // +334
    int m_busy;               // +338: an attack or option runs
    int m_inStore;            // +33c
    int m_deactivating;       // +340
    int m_shutdownRequested;  // +344
    int m_targetDied;         // +348: set by TargetDied
    int m_unknown34C;         // +34c
    int m_openStore;          // +350
    int m_openMerchant;       // +354
    int m_broken;             // +358: the equipped item broke
    int m_playerAttacked;     // +35c
    int m_reprocess;          // +360
    int m_needsReloadScene;   // +364
    u32 m_attackCount;        // +368
    blGuardedArray<zamf::SAttackType, 5> m_attacks;                 // +36c
    blGuardedArray<zamf::EAmmo_Type, 5> m_ammo;                     // +434
    blGuardedArray<DPlayer::EPlayerEquip_Type, 5> m_equip;          // +448
    int m_levelUp;            // +45c
    u32 m_quickTimeFlags;     // +460
};
