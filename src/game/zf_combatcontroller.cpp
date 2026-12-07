// the combat controller: zooms in on a fight with an enemy, runs the attack options in the enemy hud and the quick
// time events, and zooms back out.
#include "zf_combatcontroller.h"
#include "Decomp.h"
#include "bl_2dscene.h"
#include "bl_graphics.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bl_tweaker.h"
#include "character_base.h"
#include "decorator_enemy.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "pet.h"
#include "promo_hud.h"
#include "state_inventory.h"
#include "todo_hud.h"
#include "zamf_quests.h"
#include "zf_chatcontroller.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_tweener.h"

extern f32 ZAMF_UpdateTime;
extern f32 ZAMF_UpdateTimeModifier;

// the quick time actions from quick_action_table.zcfg.
static blGuardedArray<zamf::SQuickAction, 20> s_quickActions;
static u32 s_quickAction_Count;
static blStringTable s_quickActionStrings;

// 002e5f5c
void zfCombatController::Init()
{
    m_enabled = 1;
    m_unknown34C = 0;
    m_openStore = 0;
    m_openMerchant = 0;
    m_broken = 0;
    m_active = 0;
    m_deactivating = 0;
    m_shutdownRequested = 0;
    m_levelUp = 0;
    m_busy = 0;
    m_inStore = 0;
    m_attackCount = 0;
    m_zoomFactor = 1.0f;
    m_pHud = new EnemyHud();
    blSingleton<blHudManager>::Instance()->InitializeHUD(m_pHud);
    BlMemZero(&s_quickActionStrings, sizeof(s_quickActionStrings));
    SerializeQuickActions();
}

// 002e6048
void zfCombatController::TearDown()
{
    if (m_enabled == 0)
        return;
    m_pPlayer = nullptr;
    m_pEnemy = nullptr;
    blSingleton<blHudManager>::Instance()->UnloadHUD(kZAMF_EnemyHud);
    m_enabled = 0;
    BlStringTable_Free(&s_quickActionStrings);
}

// 002e60b0
zfCombatController::zfCombatController()
{
    m_savedScenePos.x = 0.0f;
    m_savedScenePos.y = 0.0f;
    m_zoomFactor = 1.0f;
    m_pEnemy = nullptr;
    m_pPlayer = nullptr;
    m_pHud = nullptr;
    m_enabled = 0;
    m_active = 0;
    m_busy = 0;
    m_inStore = 0;
    m_deactivating = 0;
    m_shutdownRequested = 0;
    m_targetDied = 0;
    m_unknown34C = 0;
    m_openStore = 0;
    m_openMerchant = 0;
    m_broken = 0;
    m_reprocess = 0;
    m_needsReloadScene = 0;
    m_attackCount = 0;
    m_levelUp = 0;
    m_quickTimeFlags = 0;
    m_enabled = 0;
    m_active = 0;
    m_playerAttacked = 0;
}

// 002e61f4
zfCombatController::~zfCombatController()
{
    TearDown();
    m_active = 0;
    BlStringTable_Free(&s_quickActionStrings);
}

// 002e6260: starts a fight with the targeted enemy when nothing else is going on.
void zfCombatController::Activate()
{
    if (DEnemy::IsLocked() != 0 || m_enabled == 0 || m_levelUp != 0 || m_active != 0 || m_deactivating != 0)
        return;
    if (blSingleton<blPopup>::Instance()->IsActive() != 0)
        return;
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0 || m_pPlayer->GetSaveData()->unknownD0 == 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes() != 0)
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0)
        return;
    u32 health = m_pEnemy->GetAttributeValue(ICharacter::kAttributeHealth);
    // the original's sign test of health | (health - 1).
    if ((int)(health | (health - 1)) < 0 || m_pEnemy->IsAlive() == 0)
        return;
    m_active = 1;
    m_needsReloadScene = 0;
    m_reprocess = 0;
    m_deactivating = 0;
    m_shutdownRequested = 0;
    m_targetDied = 0;
    m_openStore = 0;
    m_openMerchant = 0;
    m_inStore = 0;
    m_busy = 0;
    m_unknown34C = 0;
    m_playerAttacked = 0;
    m_pHud->ChangeToCancel();
    m_pPlayer->SetTarget(m_pEnemy);
    ZoomIn();
    blCombatEvent event(0x641, nullptr);
    RaiseEvent(&event);
}

static void L_SlideCombatHudsOut()
{
    DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(1);
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->SlideHudOut();
    EventHud* eventHud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
    if (eventHud != nullptr)
        eventHud->SlideOut();
    PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
    if (promo != nullptr)
        promo->SlideOut();
}

static void L_SlideCombatHudsIn()
{
    DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (defaultHud != nullptr)
        defaultHud->SlideHudIn();
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->SlideHudIn();
    EventHud* eventHud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
    if (eventHud != nullptr)
        eventHud->SlideIn();
    PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
    if (promo != nullptr)
        promo->SlideIn();
}

// 002e6490: turns the player to the enemy and zooms the scene so the enemy's sprite lands at a fixed screen x.
void zfCombatController::ZoomIn()
{
    blTweener* tweener = blSingleton<blTweener>::Instance();
    Pet* pet = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet();
    if (pet != nullptr)
        pet->HideChatBubble();
    L_SlideCombatHudsOut();
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    blSceneObject* enemy = m_pEnemy->GetSceneObject();
    blSceneObject* player = m_pPlayer->GetSceneObject();
    f32 enemyX = enemy->GetWorldPos(1).x;
    f32 playerX = player->GetWorldPos(1).x;
    int enemyRight = playerX < enemyX;
    if (enemyRight != 0 && !player->IsFlippedX()) {
        player->FlipX();
    } else if (enemyRight == 0 && player->IsFlippedX()) {
        player->FlipX();
    }
    m_pHud->SetEnemy(m_pEnemy, enemyRight);
    if (BlRound(BlAbs(enemyX - playerX) / 244.0f) > 2)
        m_pHud->ShowBubble();
    f32 screenWidth = (f32)BlGraphics_GetScreenWidth();
    f32 sceneWidth = scene->GetRealWidth();
    bl2DScene* scene2D = scene->GetBl2DInfo()->pScene;

    // the sprite the enemy replaces in the scene.
    u32 sprite = 0;
    u32* key = nullptr;
    (void)key;
    blHashTable<blSceneObject*, 4>* table =
        blSingleton<blRenderManager>::Instance()->GetBl2DSpriteReplacementTable(scene->GetUniqueID());
    blSceneObject** entry = nullptr;
    while (table->IterationHasNext(entry)) {
        entry = table->IterationNext(entry, &sprite);
        if (*entry == enemy)
            break;
        sprite = 0;
    }
    bl2DSceneFrame* frame = Bl2DScene_GetNodeFrameByName(scene->GetBl2DInfo()->pScene, sprite, nullptr, 0);
    f32 x = frame->transform.tx - scene->blGameObject::GetPosition().x + enemy->blGameObject::GetPosition().x;
    x = x + (m_zoomFactor - 1.0f) * x;
    x = (f32)((f64)x - (f64)((m_zoomFactor - 1.0f) * sceneWidth) * 0.5);
    f32 scrollX = scene->blGameObject::GetPosition().x;
    f32 wanted;
    if (enemyRight != 0)
        wanted = screenWidth - 600.0f;
    else
        wanted = 350.0f;

    // finds the scroll that puts the sprite (seen through its parallax layer, at the zoom) at the wanted x.
    f32 savedOffset = scene2D->offsetX;
    f32 savedScale = scene2D->scale;
    scene2D->scale = m_zoomFactor;
    scene2D->offsetX = scrollX;
    f32 shown = Bl2DScene_CalcParallaxPos(scene2D, x, frame->unknown2C) + scrollX;
    while (!BlFloatEqu(wanted, shown, 2.0f)) {
        scrollX = scrollX + (wanted - shown);
        scene2D->offsetX = scrollX;
        shown = Bl2DScene_CalcParallaxPos(scene2D, x, frame->unknown2C) + scrollX;
    }
    scene2D->offsetX = savedOffset;
    scene2D->scale = savedScale;

    f32 offsetY = 80.0f;
    f32 y = (f32)((f64)BlGraphics_GetScreenHeight() * 0.5 + (f64)offsetY);
    scrollX = BlMax(blSingleton<EpisodeManager>::Instance()->GetMinScroll() * m_zoomFactor -
                        (f32)BlGraphics_GetScreenWidth() * (m_zoomFactor - 1.0f),
        scrollX);
    scrollX = BlMin(blSingleton<EpisodeManager>::Instance()->GetMaxScroll() * m_zoomFactor, scrollX);
    m_savedScenePos = blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetPosition();
    tweener->RemoveTween(scene);
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->DisableClipping();
    tweener->AddTween(scene, 500, (blTweener::ETweenProgress_Style)4)
        ->TweenScaleX(m_zoomFactor)
        ->TweenScaleY(m_zoomFactor)
        ->TweenY(y)
        ->TweenX(scrollX)
        ->WithCallback(this, &zfCombatController::OnZoomedIn, nullptr);
}

// 002e6ac0: back to the saved position (the x clamped to the scroll range).
void zfCombatController::ZoomOut()
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    blTweener* tweener = blSingleton<blTweener>::Instance();
    tweener->RemoveTween(scene);
    blGameObject* current = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    blSceneObject* player = m_pPlayer->GetSceneObject();
    blVec2 target = m_savedScenePos;
    if (m_levelUp != 0) {
        f32 playerX = player->GetWorldPos(0).x;
        f32 width = current->GetRealWidth() * m_zoomFactor;
        f32 screenWidth = (f32)BlGraphics_GetScreenWidth();
        f32 left = (f32)((f64)playerX - (f64)width * 0.5);
        target.x = screenWidth * 0.5f - left;
    }
    // the level-up x above is replaced by the scene's current x.
    target.x = BlMax(current->GetPosition().x, blSingleton<EpisodeManager>::Instance()->GetMinScroll());
    target.x = BlMin(target.x, blSingleton<EpisodeManager>::Instance()->GetMaxScroll());
    blRect bounds = {{0.0f, 0.0f}, {blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetRealWidth(),
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetRealHeight()}};
    (void)bounds;
    tweener->AddTween(scene, 500, (blTweener::ETweenProgress_Style)4)
        ->TweenScaleX(1.0f)
        ->TweenScaleY(1.0f)
        ->TweenX(target.x)
        ->TweenY(target.y)
        ->WithCallback(this, &zfCombatController::OnZoomedOut, nullptr);
    m_active = 0;
    L_SlideCombatHudsIn();
    m_active = 1;
}

// 002e6dc8
void zfCombatController::HideBubble()
{
    if (m_active != 0 && m_deactivating == 0)
        m_pHud->HideBubble();
}

// 002e6e00
void zfCombatController::EnterStore()
{
    if (m_active != 0) {
        m_inStore = 1;
        m_pHud->HideBubble();
    }
}

// 002e6e34
void zfCombatController::ReturnFromStore()
{
    if (m_active == 0 || m_inStore == 0)
        return;
    blSceneObject* enemy = m_pEnemy->GetSceneObject();
    blSceneObject* player = m_pPlayer->GetSceneObject();
    f32 enemyX = enemy->GetWorldPos(1).x;
    f32 playerX = player->GetWorldPos(1).x;
    int enemyRight = playerX < enemyX;
    if (enemyRight != 0 && !player->IsFlippedX())
        player->FlipX();
    else if (enemyRight == 0 && player->IsFlippedX())
        player->FlipX();
    if (BlRound(BlAbs(enemyX - playerX) / 244.0f) > 2)
        m_pHud->ShowBubble();
    RollInOptions();
}

// 002e6f60
void zfCombatController::UpdateHud(blEvent*)
{
    if (m_active != 0 && m_deactivating == 0 && m_shutdownRequested == 0 && m_openStore == 0 && m_openMerchant == 0 &&
        m_pEnemy != nullptr && m_targetDied == 0)
        m_pHud->UpdatePosition();
}

// 002e6fe8: the player's attack options that have an attack type.
void zfCombatController::PollPlayerAttacks()
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    m_pPlayer->ClearCombat();
    m_attackCount = 0;
    u32 attacks[5];
    zamf::EAmmo_Type ammo[5];
    DPlayer::EPlayerEquip_Type equip[5];
    m_pPlayer->GetCombatOptions(attacks, ammo, equip);
    for (u32 i = 0; i < 4; i++) {
        if (attacks[i] == 0)
            continue;
        zamf::SAttackType attack = blSingleton<LocationManager>::Instance()->GetAttackType(attacks[i]);
        if (BlStrCmp(attack.description, "") == 0)
            continue;
        m_ammo[m_attackCount] = ammo[i];
        m_equip[m_attackCount] = equip[i];
        m_attacks[m_attackCount++] = attack;
    }
}

// 002e7130
void zfCombatController::RequestShutdown()
{
    if (m_active == 0 || m_shutdownRequested != 0 || m_enabled == 0)
        return;
    blCombatEvent event(0x642, nullptr);
    RaiseEvent(&event);
    if (m_busy == 0 || m_deactivating != 0)
        Deactivate();
    else
        m_shutdownRequested = 1;
}

// 002e71b0: ends the fight at once: the scene snaps back and the huds return.
void zfCombatController::FastDeactivate()
{
    if (m_active == 0 || m_enabled == 0)
        return;
    ZAMF_UpdateTimeModifier = 1.0f;
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    blVec2 target = m_savedScenePos;
    if (m_levelUp != 0) {
        blGameObject* current = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
        f32 playerX = m_pPlayer->GetSceneObject()->GetWorldPos(0).x;
        f32 width = current->GetRealWidth() * m_zoomFactor;
        f32 screenWidth = (f32)BlGraphics_GetScreenWidth();
        f32 left = (f32)((f64)playerX - (f64)width * 0.5);
        target.x = screenWidth * 0.5f - left;
    }
    target.x = BlMax(target.x, blSingleton<EpisodeManager>::Instance()->GetMinScroll());
    target.x = BlMin(target.x, blSingleton<EpisodeManager>::Instance()->GetMaxScroll());
    blRect bounds = {{0.0f, 0.0f}, {blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetRealWidth(),
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->GetRealHeight()}};
    (void)bounds;
    scene->SetScale(1.0f, 1.0f);
    scene->SetPosition(target);
    scene->DisableClipping();
    DefaultHud* defaultHud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (defaultHud != nullptr) {
        defaultHud->Enable(4);
        defaultHud->Enable(5);
    }
    blSingleton<EpisodeManager>::Instance()->ClearLockOn();
    m_pPlayer->ClearCombat();
    m_pHud->ClearEnemy(nullptr);
    m_pHud->Clear();
    m_pHud->Hide();
    m_pEnemy = nullptr;
    m_deactivating = 0;
    m_shutdownRequested = 0;
    m_deactivating = 0;
    m_active = 0;
    m_busy = 0;
    m_targetDied = 0;
    L_SlideCombatHudsIn();
    if (m_levelUp != 0 && defaultHud != nullptr)
        defaultHud->ExpBarFilled(nullptr);
    blCombatEvent event(0x640, nullptr);
    RaiseEvent(&event);
    if (m_needsReloadScene == 0) {
        if (m_reprocess != 0)
            blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
    } else {
        blSingleton<EpisodeManager>::Instance()->SetInBetweenScenes();
        blSingleton<blTweener>::Instance()
            ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 0xfa,
                (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(blSingleton<EpisodeManager>::Instance(), &EpisodeManager::ReloadAfterDelay, nullptr);
    }
    m_needsReloadScene = 0;
    m_reprocess = 0;
}

// 002e7610
void zfCombatController::Deactivate()
{
    ZAMF_UpdateTimeModifier = 1.0f;
    if (m_active == 0 || m_enabled == 0 || m_deactivating != 0)
        return;
    m_busy = 1;
    m_pHud->HideBubble();
    m_pPlayer->ClearCombat();
    m_deactivating = 1;
    if (m_shutdownRequested == 0) {
        RollInOptions();
    } else {
        blSingleton<EpisodeManager>::Instance()->ClearLockOn();
        m_pHud->ClosePlate();
        ZoomOut();
    }
}

// 002e76c8
void zfCombatController::RollOutOptions()
{
    if (m_active == 0 || m_deactivating != 0 || m_targetDied != 0 || m_pPlayer->GetSaveData()->unknownD0 == 0 ||
        m_shutdownRequested != 0)
        return;
    PollPlayerAttacks();
    m_pHud->UpdateCombatOptions(m_attacks, m_attackCount, m_ammo, m_equip);
    m_pHud->RollOut();
    m_unknown34C = 0;
}

// 002e7788
void zfCombatController::RollInOptions()
{
    if (m_active != 0)
        m_pHud->RollIn();
}

// 002e77b0
void zfCombatController::OnHudReady(blEvent*)
{
    if (m_active != 0 && m_deactivating == 0)
        RollOutOptions();
}

// 002e77e4
void zfCombatController::OnHudCollapsed(blEvent*)
{
    if (m_deactivating != 0) {
        blSingleton<EpisodeManager>::Instance()->ClearLockOn();
        m_pHud->ClosePlate();
    }
    if (m_active != 0 && m_deactivating == 0 && m_shutdownRequested == 0 && m_pEnemy != nullptr && m_inStore != 0) {
        RollOutOptions();
        m_inStore = 0;
    }
}

// 002e7874
void zfCombatController::OnHudClear(blEvent*)
{
    blSingleton<EpisodeManager>::Instance()->ClearLockOn();
    m_pHud->ClearEnemy(nullptr);
    m_pHud->Clear();
    m_pHud->Hide();
    m_pEnemy = nullptr;
    if (m_shutdownRequested == 0 && m_deactivating != 0)
        ZoomOut();
}

// 002e78f4
void zfCombatController::OnFailedPopup(blEvent*)
{
    if (m_active != 0 && m_deactivating == 0 && m_shutdownRequested == 0 && m_pEnemy != nullptr)
        RollOutOptions();
}

// 002e7948: an action instead of an attack: stops the idle callback and rolls the options in.
void zfCombatController::PerformAction()
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    blSceneObject* scene = m_pPlayer->GetSceneObject();
    scene->RemoveEventCallback(0x12c, m_pPlayer->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback);
    m_unknown34C = 0;
    m_busy = 1;
    RollInOptions();
}

// 002e79e8: the event's user data points at the attack index (none means 1).
void zfCombatController::OnPlayerAttack(blEvent* event)
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    u32 index;
    if (event == nullptr)
        index = 1;
    else
        index = *static_cast<u32*>(event->m_pUserData);
    blSceneObject* scene = m_pPlayer->GetSceneObject();
    scene->ClearAnimationQueue();
    scene->RemoveEventCallback(0x12c, m_pPlayer->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback);
    m_unknown34C = 0;
    m_busy = 1;
    if (m_pPlayer->PrepareAttack(m_pEnemy, m_attacks[index], m_equip[index]) == 0)
        OnPlayerAttackEnd(nullptr);
    else
        RollInOptions();
}

// 002e7b1c: after the player's attack: the enemy hits back, the options come back, or a store opens.
void zfCombatController::OnPlayerAttackEnd(blEvent*)
{
    if (m_active == 0)
        return;
    zfCombatController* self = blSingleton<zfCombatController>::Instance();
    m_pPlayer->GetSceneObject()->RemoveEventCallback(0x12e, self, &zfCombatController::OnPlayerAttackEnd);
    m_pPlayer->GetSceneObject()->RemoveEventCallback(0x12c, blSingleton<zfCombatController>::Instance(),
        &zfCombatController::OnPlayerAttackEnd);
    m_pPlayer->ChooseIdleAnimation();
    m_pPlayer->GetSceneObject()->AddEventCallback(0x12c, m_pPlayer->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback, nullptr);
    m_busy = 0;
    if (m_deactivating != 0)
        return;
    if (m_openStore != 0) {
        GetApp()->OpenStore(2, 0);
        m_openStore = 0;
        return;
    }
    if (m_openMerchant != 0) {
        EnterStore();
        L_SlideCombatHudsOut();
        blSingleton<InventoryState>::Instance()->SetMerchant(nullptr, 1);
        blSingleton<blTweener>::Instance()
            ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 0xfa,
                (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PushTransitionCallback,
                static_cast<blGameState*>(blSingleton<InventoryState>::Instance()));
        m_openMerchant = 0;
        return;
    }
    m_playerAttacked = 1;
    m_pHud->ChangeToFlee();
    int retaliate = 0;
    if (m_pEnemy != nullptr)
        retaliate = m_pEnemy->ShouldRetalliate();
    if (retaliate != 0)
        OnZombieAttack();
    else if (m_shutdownRequested == 0 && m_pEnemy != nullptr && m_deactivating == 0)
        RollOutOptions();
    else
        Deactivate();
}

// 002e7e34
void zfCombatController::OnZombieAttack()
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    // CharacterWrapper::AsHead (0016d5b4).
    m_pEnemy->As<CharacterBase>(nullptr)->GetHeadDecorator()->ChooseIdleAnimation();
    blSceneObject* scene = m_pEnemy->GetSceneObject();
    scene->RemoveEventCallback(0x12c, m_pEnemy->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback);
    scene->ClearAnimationQueue();
    m_pEnemy->PrepareAttack(m_pPlayer);
    m_busy = 1;
}

// 002e7efc: the enemy's (or the player's) attack animation ended.
void zfCombatController::OnZombieAttackEnd(blEvent* event)
{
    if (m_active == 0)
        return;
    if (m_pEnemy == nullptr) {
        Deactivate();
        return;
    }
    m_busy = 0;
    u32 animation = event != nullptr ? static_cast<blAnimationEvent*>(event)->m_animation : 0;
    bool known;
    if (event == nullptr || animation == m_pEnemy->m_attackAnimation || animation == m_pEnemy->m_attackAnimation + 1 ||
        animation == m_pPlayer->m_currentAttack.unknown18 || animation == m_pPlayer->m_currentAttack.unknown18 + 1)
        known = true;
    else
        known = false;
    if (!known) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ OnZombieAttackEnd", nullptr);
        return;
    }
    if (event != nullptr &&
        (animation == m_pPlayer->m_currentAttack.unknown18 || animation == m_pPlayer->m_currentAttack.unknown18 + 1))
        m_pPlayer->GetSceneObject()->RemoveEventCallback(0x12c, this, &zfCombatController::OnZombieAttackEnd);
    blSceneObject* scene = m_pEnemy->GetSceneObject();
    m_pEnemy->ChooseIdleAnimation();
    scene->AddEventCallback(0x12c, m_pEnemy->As<CharacterBase>(nullptr), &CharacterBase::IdleAnimationCompleteCallback,
        nullptr);
    scene->RemoveEventCallback(0x12e, this, &zfCombatController::OnZombieAttackEnd);
    if (m_deactivating != 0)
        return;
    if (m_shutdownRequested == 0 && m_pEnemy != nullptr)
        RollOutOptions();
    else
        Deactivate();
}

// 002e810c: after the player attacked, an enemy that hits back gets one last attack.
int zfCombatController::HandleBackKey()
{
    if (m_active == 0)
        return 0;
    if (m_deactivating != 0)
        return 0;
    m_busy = 1;
    bool retaliate;
    if (m_playerAttacked == 0 || m_pEnemy->ShouldRetalliate() == 0)
        retaliate = false;
    else
        retaliate = true;
    if (retaliate) {
        RollInOptions();
        OnZombieAttack();
        m_shutdownRequested = 1;
        return 1;
    }
    m_unknown34C = 0;
    m_openStore = 0;
    m_openMerchant = 0;
    m_broken = 0;
    Deactivate();
    return 1;
}

// 002e81bc
void zfCombatController::OnCancelPressed(blEvent*)
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    m_busy = 1;
    bool retaliate;
    if (m_playerAttacked == 0 || m_pEnemy->ShouldRetalliate() == 0)
        retaliate = false;
    else
        retaliate = true;
    if (retaliate) {
        RollInOptions();
        OnZombieAttack();
        m_shutdownRequested = 1;
    } else {
        m_unknown34C = 0;
        m_openStore = 0;
        m_openMerchant = 0;
        m_broken = 0;
        Deactivate();
    }
}

// 002e8268
void zfCombatController::OnZoomedIn(blEvent* event)
{
    OnActivated(event);
}

// 002e8280
void zfCombatController::OnZoomedOut(blEvent* event)
{
    OnDeactivated(event);
}

// 002e8298
void zfCombatController::OnActivated(blEvent*)
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    blSingleton<EpisodeManager>::Instance()->LockToObject(m_pEnemy->GetSceneObject());
    m_pHud->Show();
    m_pHud->EndQuickTime(nullptr);
    m_pHud->HideOptions();
    m_pHud->OpenPlate();
}

// 002e832c
void zfCombatController::OnDeactivated(blEvent*)
{
    blSingleton<EpisodeManager>::Instance()->ClearLockOn();
    m_pHud->Clear();
    m_pHud->ClearEnemy(nullptr);
    m_pHud->Hide();
    Pet* pet = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet();
    if (pet != nullptr)
        pet->ShowChatBubble();
    blSingleton<EpisodeManager>::Instance()->GetQuestManager()->ShowHud();
    m_shutdownRequested = 0;
    m_deactivating = 0;
    m_active = 0;
    m_busy = 0;
    m_targetDied = 0;
    bool hasScene;
    if (m_pEnemy == nullptr || m_pEnemy->GetSceneObject() == nullptr)
        hasScene = false;
    else
        hasScene = true;
    if (hasScene)
        m_pEnemy->GetSceneObject()->RemoveEventCallback(2, this, &zfCombatController::OnEnemySceneDeleted);
    m_pEnemy = nullptr;
    if (m_needsReloadScene == 0) {
        if (m_reprocess == 0) {
            // m_shutdownRequested was cleared above, so this never runs.
            if (m_shutdownRequested != 0)
                blSingleton<EpisodeManager>::Instance()->RefreshLocation();
        } else {
            blSingleton<EpisodeManager>::Instance()->ReprocessLocation();
        }
    } else {
        blSingleton<EpisodeManager>::Instance()->SetInBetweenScenes();
        blSingleton<blTweener>::Instance()
            ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 0xfa,
                (blTweener::ETweenProgress_Style)0)
            ->TweenFade(1.0f)
            ->WithCallback(blSingleton<EpisodeManager>::Instance(), &EpisodeManager::ReloadAfterDelay, nullptr);
    }
    m_needsReloadScene = 0;
    m_reprocess = 0;
    if (m_levelUp != 0)
        static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->ExpBarFilled(nullptr);
    blCombatEvent event(0x640, nullptr);
    RaiseEvent(&event);
}

// 002e8580: picks a quick time action of the kind (a single bit) by chance and sets the hud's button.
zamf::SQuickAction* zfCombatController::ChooseQuickTime(u32* flags, u32 kind)
{
    zamf::SQuickAction* chosen = nullptr;
    f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
    u32 i = 0;
    int offensive = 1;
    do {
        if ((u32)(1 << (i & 0xff)) == kind) {
            while (true) {
                bool more;
                if (i < s_quickAction_Count && chosen == nullptr)
                    more = true;
                else
                    more = false;
                if (!more)
                    break;
                if (s_quickActions[i].chance > roll)
                    chosen = &s_quickActions[i];
                roll = roll - s_quickActions[i].chance;
                i++;
            }
            if (chosen == nullptr)
                chosen = &s_quickActions[0];
            u32 id = chosen->attackID;
            if (id == (u32)BlHash("extra_damage"))
                m_quickTimeFlags = 1;
            else if (id == (u32)BlHash("double_hit"))
                m_quickTimeFlags = 2;
            else if (id == (u32)BlHash("insta_kill"))
                m_quickTimeFlags = 4;
            else if (id == (u32)BlHash("critical_hit"))
                m_quickTimeFlags = 8;
            else if (id == (u32)BlHash("stagger"))
                m_quickTimeFlags = 0x10;
            else if (id == (u32)BlHash("triple_hit"))
                m_quickTimeFlags = 0x20;
            else if (id == (u32)BlHash("break_shield"))
                m_quickTimeFlags = 0x200;
            else if (id == (u32)BlHash("penetrate"))
                m_quickTimeFlags = 0x400;
            else if (id == (u32)BlHash("staggeralt"))
                m_quickTimeFlags = 0x800;
            else {
                offensive = 0;
                if (id == (u32)BlHash("dodge"))
                    m_quickTimeFlags = 0x40;
                else if (id == (u32)BlHash("block"))
                    m_quickTimeFlags = 0x80;
                else if (id == (u32)BlHash("reflect"))
                    m_quickTimeFlags = 0x100;
                else {
                    m_quickTimeFlags = 0x1000;
                    return nullptr;
                }
            }
            *flags = m_quickTimeFlags;
            m_pHud->SetQuickTime(chosen, offensive);
            return chosen;
        }
        i++;
    } while ((1 << (i & 0xff)) < 0x1000);
    return nullptr;
}

// 002e88dc: time stops and the scene dims while the quick time button shows.
void zfCombatController::StartQuickTime()
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    ZAMF_UpdateTimeModifier = 0.0f;
    ZAMF_UpdateTime = 0.0f;
    m_pHud->StartQuickTime();
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetFade(0.2f);
}

// 002e8958
void zfCombatController::OnQuickTimeExpire(blEvent* event)
{
    ZAMF_UpdateTimeModifier = 1.0f;
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetFade(0.0f);
    blSceneObject* button = static_cast<blSceneObject*>(event->m_pSender);
    button->RemoveEventCallback(0x12c, this, &zfCombatController::OnQuickTimeExpire);
    button->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("outro"), 1);
    m_pHud->DisableQuickTime();
    button->AddEventCallback(0x12c, m_pHud, &EnemyHud::EndQuickTime, nullptr);
}

// 002e8a30
void zfCombatController::SetTargetEnemy(DEnemy* enemy)
{
    if (m_pEnemy != nullptr)
        m_pEnemy->GetSceneObject()->RemoveEventCallback(2, this, &zfCombatController::OnEnemySceneDeleted);
    m_pEnemy = enemy;
    if (m_pEnemy != nullptr)
        m_pEnemy->GetSceneObject()->AddEventCallback(2, this, &zfCombatController::OnEnemySceneDeleted, m_pEnemy);
}

// 002e8ae0
void zfCombatController::OnPlayerTouchQTE(blEvent*)
{
    if (m_active == 0 || m_deactivating != 0)
        return;
    ZAMF_UpdateTimeModifier = 1.0f;
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetFade(0.0f);
    blSceneObject* button = m_pHud->m_pQuickTime;
    button->RemoveEventCallback(0x12c, this, &zfCombatController::OnQuickTimeExpire);
    button->SetAnimState(blSceneObject::kBl2DAnimState0, BlHash("outro"), 1);
    button->AddEventCallback(0x12c, m_pHud, &EnemyHud::EndQuickTime, nullptr);
    m_pHud->DisableQuickTime();
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_QuickTimeSuccess.wav"), 0, 0);
    m_pPlayer->ActivateQuickTime();
}

// 002e8c0c
void zfCombatController::RegisterTweakerVars()
{
    while (BlTweaker_PopCategory() == 0) {
    }
    BlTweaker_PushCategory("Combat Controller", 0);
    BlTweaker_RegisterTweakable(&m_zoomFactor, (blTweakableDataType)1, "Combat Zoom Factor");
    BlTweaker_PushCategory("Quick Time Events", 0);
    for (u32 i = 0; i < s_quickAction_Count; i++) {
        zamf::SQuickAction& action = s_quickActions[i];
        BlTweaker_PushCategory(action.description, 0);
        BlTweaker_RegisterTweakable(&action.chance, (blTweakableDataType)1, "Chance(0-1)");
        BlTweaker_RegisterTweakable(&action.time, (blTweakableDataType)1, "Duration");
        BlTweaker_RegisterTweakable(&action.cost, (blTweakableDataType)4, "cost amount");
        BlTweaker_PopCategory();
    }
    BlTweaker_PopCategory();
    BlTweaker_PopCategory();
}

// 002e8d04
void zfCombatController::DeregisterTweakerVars()
{
}

// 002e8d0c: quick_action_table.zcfg: 8-word records, then the string table.
int zfCombatController::SerializeQuickActions()
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("quick_action_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != 0)
        return error;
    const u32* data = (const u32*)BlMutableBuffer_GetData(buffer);
    const u32* record = data + 1;
    if (s_quickActionStrings.owned != 0)
        BlStringTable_Free(&s_quickActionStrings);
    BlMemZero(&s_quickActionStrings, sizeof(s_quickActionStrings));
    BlStringTable_SerializeIntoNewData(&s_quickActionStrings, (const u8*)(record + data[0] * 8), nullptr);
    for (u32 i = 0; i < data[0]; i++) {
        zamf::SQuickAction action;
        BlMemZero(&action, sizeof(action));
        memcpy(&action, record, 7 * 4);
        action.description = BlStringTable_RemapString(&s_quickActionStrings, (const char*)(uintptr_t)record[7]);
        s_quickActions[i] = action;
        record += 8;
    }
    s_quickAction_Count = data[0];
    BlMutableBuffer_Destroy(buffer);
    return 0;
}

// 002e8e84: the user data is the deleted object's character.
void zfCombatController::OnEnemySceneDeleted(blEvent* event)
{
    void* deleted = event->m_pUserData;
    if (m_pEnemy == nullptr)
        FastDeactivate();
    if ((void*)m_pEnemy == deleted) {
        RequestShutdown();
        m_pHud->ClearEnemy(nullptr);
        m_pEnemy = nullptr;
    }
}

// 001ada7c
void zfCombatController::Disable()
{
    if (m_active == 0)
        m_enabled = 0;
}

// 001adaa0
void zfCombatController::Enable()
{
    if (m_active == 0)
        m_enabled = 1;
}

// 001adac4
void zfCombatController::SetNeedsReloadScene()
{
    m_needsReloadScene = 1;
}
