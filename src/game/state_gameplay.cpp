#include "state_gameplay.h"
#include "Decomp.h"
#include "bl_inapppurchase.h"
#include "bloo/bl_app.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_tweener.h"
#include "customization_manager.h"
#include "decorator_enemy.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "pet.h"
#include "promo_hud.h"
#include "todo_hud.h"
#include "zamf_quests.h"
#include "zf_combatcontroller.h"
#include "zf_eventmanager.h"
#include "zombie_game.h"

// 00230b18 (00230ae0 base object)
GameplayState::GameplayState()
{
    m_updateEventHud = 0;
}

// 00230b80 (00230b64 thunk): the huds (made once), the episode start, its event and the store restore.
void GameplayState::Init()
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    GetApp()->EnteredGameplay(0);
    m_pZombies = blSceneObject::CreateAsBl2D("zombie.bl2d", kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0);
    m_pZombies->SetPersistent(1);
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud == nullptr) {
        defaultHud = new DefaultHud();
        blSingleton<blHudManager>::Instance()->InitializeHUD(defaultHud);
    } else {
        defaultHud->Refresh();
        defaultHud->Show();
    }
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud == nullptr) {
        eventHud = new EventHud();
        blSingleton<blHudManager>::Instance()->InitializeHUD(eventHud);
    }
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud == nullptr) {
        promoHud = new PromoHud();
        blSingleton<blHudManager>::Instance()->InitializeHUD(promoHud);
    }
    if (promoHud != nullptr)
        promoHud->AddCallbacks(eventHud);
    if (eventHud != nullptr)
        eventHud->AddCallbacks(promoHud);
    episodes->EpisodeStart();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    u32 event = events->GetEventByEpisodeName(BlHash(episodes->GetEpisodeName()));
    if (events->CheckEventTriggerConditions(event) == 0) {
        blSingleton<ZFEventManager>::Instance()->InProgressEvents();
    } else if (events->StartEvent(event) != 0) {
        events->SetActiveEvent(event);
    }
    BlInAppPurchase_RestorePurchases(nullptr, nullptr, nullptr, nullptr, nullptr);
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->LoadEfx();
}

// 00230df8 (00230ddc thunk)
void GameplayState::Cleanup()
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    blSingleton<CustomizationManager>::Instance()->Reset();
    episodes->GetQuestManager()->ReleaseCurrentChats();
    episodes->CleanPreviousLocation();
    blSingleton<blHudManager>::Instance()->HideAll();
    m_pZombies->SetPersistent(0);
    if (m_pZombies != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pZombies);
        m_pZombies = nullptr;
    }
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    if (events->GetActiveEventID() != 0)
        events->QuitEventEpisode(events->GetActiveEventID());
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->UnloadEfx();
}

// 00230eec (00230ed0 thunk): hides the scene and the pet.
void GameplayState::Pause()
{
    if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() != nullptr) {
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetVisible(0);
        if (blSingleton<EpisodeManager>::Instance()->GetPlayer() != nullptr) {
            Pet* pet = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetActivePet();
            if (pet != nullptr)
                pet->HidePet();
        }
    }
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->UnloadEfx();
}

// 00230fb4 (00230f98 thunk): the huds back, the pet placed, the scene shown and faded in (boss music during a boss
// fight), leaving the full-screen ui when the fade ends.
void GameplayState::Resume()
{
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr) {
        defaultHud->Show();
        defaultHud->Enable(7);
    }
    if (blSingleton<ZFEventManager>::Instance()->IsAnEventActive()) {
        EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        if (eventHud != nullptr)
            eventHud->SlideIn();
    }
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideIn();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    if (episodes->GetCurrentScene() == nullptr)
        return;
    if (episodes->GetPlayer() != nullptr) {
        Pet* pet = episodes->GetPlayer()->GetActivePet();
        if (pet != nullptr) {
            pet->CheckForLoot();
            pet->Place();
        }
    }
    IGame::SetWorldObject(blSingleton<EpisodeManager>::Instance()->GetCurrentScene());
    episodes->ShowTodoHud();
    episodes->GetCurrentScene()->SetVisible(1);
    episodes->GetCurrentScene()->SetFade(1.0f);
    int boss = 0;
    if (blSingleton<zfCombatController>::Instance()->IsActive() &&
        blSingleton<zfCombatController>::Instance()->GetTargetEnemy()->GetEnemyDefinition()->bossRegen != 0)
        boss = 1;
    episodes->ChooseAmbientAudio(0, boss);
    blSingleton<blTweener>::Instance()
        ->AddTween(episodes->GetCurrentScene(), kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(0.0f)
        ->WithCallback(episodes, &EpisodeManager::ExitFullScreenUI, nullptr);
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->LoadEfx();
}

// 0023121c (002311f8 thunk): outside the full-screen ui, the events and the todo hud update, and the event hud
// catches up when asked.
void GameplayState::Update(IGame* game)
{
    bool busy = blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI() ||
                blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() != 0;
    if (busy)
        return;
    blSingleton<ZFEventManager>::Instance()->Update();
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->Update();
    if (m_updateEventHud != 0) {
        EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        if (eventHud != nullptr)
            eventHud->UpdateToLatestEventProgress(0, 1);
        m_updateEventHud = 0;
    }
}

// 002312fc (002312dc thunk)
blSceneObject* GameplayState::GetMainScene() const
{
    return blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
}

// 00231318: the event hud refreshes on the next update.
void GameplayState::TriggerEventHUDUpdate()
{
    m_updateEventHud = 1;
}
