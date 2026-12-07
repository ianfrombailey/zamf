// a safe house: fortifying it, and its medkit and weapon repair stations.
#include "safehouse.h"

#include "Decomp.h"
#include "bl_func.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "object_factory.h"
#include "promo_hud.h"
#include "repair_hud.h"
#include "state_workshop.h"
#include "task_ui_manager.h"
#include "todo_hud.h"
#include "zamf_utilities.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "zf_taskmanager.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// 0040f5e4: set by this object's static init 0020eb28 (_INIT_46 0020ef70) after the zamf_utilities.h statics.
static u32 s_medkitTimer = BlHash("safehouse_medkit_timer");

// 001ab000: inline in the original, returns the member at 0x4.
u32 SafeHouse::GetUniqueID()
{
    return m_uniqueID;
}

// 0020c744: the house's save, or a new one in the episode save.
SafeHouse::SafeHouse(u32 id)
{
    m_pSaveData = nullptr;
    m_uniqueID = id;
    m_entered = 0;
    m_fortifyCost = 1;
    m_pRepairHud = nullptr;
    m_pSaveData = blSingleton<EpisodeManager>::Instance()->GetSafeHouseData(id);
    if (m_pSaveData == nullptr) {
        SEpisodeSaveData* episode = blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData();
        m_pSaveData = &episode->safeHouses[episode->safeHouseCount++];
    }
    m_pSaveData->pMedkit = nullptr;
    m_pSaveData->pWorkshop = nullptr;
    m_pSaveData->pMedkitButton = nullptr;
    m_pSaveData->pWorkshopButton = nullptr;
}

// 0020c7f4
SafeHouse::~SafeHouse()
{
    if (m_pRepairHud != nullptr) {
        blSingleton<blHudManager>::Instance()->UnloadHUD(m_pRepairHud->GetID());
        m_pRepairHud = nullptr;
    }
}

// 0020c82c
void SafeHouse::OnConflictingSaveData(blEvent* event)
{
}

// 0020c838: 1 when the medkit is bought; otherwise offers it for gold or cash.
int SafeHouse::TestMedKitBought()
{
    if (blSingleton<EpisodeManager>::Instance()->IsMedKitBought() != 0)
        return 1;
    blPopup::PopUpInformation info;
    BlStrPrintf(__FILE__, 0x39, info.text, 0x204,
        blSingleton<blStringManager>::Instance()->GetString(BlHash("health_buy_body_text")));
    BlStrPrintf(__FILE__, 0x3a, info.title, 0x80,
        blSingleton<blStringManager>::Instance()->GetString(BlHash("health_buy_title_text")));
    info.currency1 = BlHash("cash");
    info.cost1 = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x478 / 4];
    info.currency2 = BlHash("gold");
    info.cost2 = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x474 / 4];
    blPopup::SetOption2Callback<SafeHouse>(&info, this, &SafeHouse::TryGoldUnlock, nullptr);
    blPopup::SetOption1Callback<SafeHouse>(&info, this, &SafeHouse::TryCashUnlock, nullptr);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(3), &info);
    return 0;
}

// 0020cab8: buys the medkit for gold, or offers gold when there is not enough.
void SafeHouse::TryGoldUnlock(blEvent* event)
{
    u32 cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x474 / 4];
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player->CanSpend(0, cost) == 0) {
        blPopup::PopUpInformation info;
        BlStrPrintf(__FILE__, 0x57, info.text, 0x204,
            blSingleton<blStringManager>::Instance()->GetString(BlHash("health_buy_body_text")));
        BlStrPrintf(__FILE__, 0x58, info.title, 0x204,
            blSingleton<blStringManager>::Instance()->GetString(BlHash("health_buy_title_text")));
        info.currency1 = BlHash("gold");
        info.cost1 = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x474 / 4];
        blPopup::SetOption1Callback<SafeHouse>(&info, this, &SafeHouse::TryGoldUnlock, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xc), &info);
    } else {
        player->Spend(0, cost);
        blSingleton<EpisodeManager>::Instance()->UnlockMedKit();
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    }
}

// 0020ccf0: as TryGoldUnlock, for cash.
void SafeHouse::TryCashUnlock(blEvent* event)
{
    u32 cost = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x478 / 4];
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player->CanSpend(1, cost) == 0) {
        blPopup::PopUpInformation info;
        BlStrPrintf(__FILE__, 0x74, info.text, 0x204,
            blSingleton<blStringManager>::Instance()->GetString(BlHash("health_buy_body_text")));
        BlStrPrintf(__FILE__, 0x75, info.title, 0x204,
            blSingleton<blStringManager>::Instance()->GetString(BlHash("health_buy_title_text")));
        info.currency1 = BlHash("cash");
        info.cost1 = blSingleton<EpisodeManager>::Instance()->GetConfigTable().values[0x478 / 4];
        blPopup::SetOption1Callback<SafeHouse>(&info, this, &SafeHouse::TryCashUnlock, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xb), &info);
    } else {
        player->Spend(1, cost);
        blSingleton<EpisodeManager>::Instance()->UnlockMedKit();
        blSingleton<EpisodeManager>::Instance()->ForceSave();
    }
}

// 0020cf28
void SafeHouse::Fortify()
{
    m_pSaveData->unknown4 = 1;
    if (m_pSaveData->pMedkit != nullptr)
        blSingleton<EpisodeManager>::Instance()->ReloadLocation();
    Refresh();
}

// 0020cf58
void SafeHouse::Refresh()
{
    if (m_pSaveData->unknown4 != 0)
        blSingleton<EpisodeManager>::Instance()->EstablishSafeZone();
    static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
    GetApp()->FlagDirty();
}

// 0020cfb8: a fortified house opens the repair hud.
void SafeHouse::Enter()
{
    m_pSaveData->id = m_uniqueID;
    if (m_pSaveData->unknown4 == 0) {
        Refresh();
        DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        if (hud != nullptr)
            hud->SwitchLocationType(1, 0);
    } else {
        m_entered = 1;
        DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        if (hud != nullptr)
            hud->SwitchLocationType(1, 1);
        if (m_pRepairHud == nullptr) {
            m_pRepairHud = new RepairHud(nullptr);
            blSingleton<blHudManager>::Instance()->InitializeHUD(m_pRepairHud);
            if (m_pSaveData->pWorkshopButton != nullptr && m_pRepairHud != nullptr)
                m_pRepairHud->SetTarget(m_pSaveData->pWorkshopButton, 1);
        }
    }
    Refresh();
}

// 0020d0b4: the command's marker word is the fortify cost.
void SafeHouse::SetupFort(const void* info)
{
    m_fortifyCost = atoi(static_cast<const zamf::SSceneObjectInfo*>(info)->marker);
    Enter();
}

// 0020d0e0
void SafeHouse::Leave()
{
    GetApp()->FlagDirty();
    m_entered = 0;
    if (m_pRepairHud != nullptr) {
        blSingleton<blHudManager>::Instance()->UnloadHUD(m_pRepairHud->GetID());
        m_pRepairHud = nullptr;
    }
    blSingleton<blEffectManager>::Instance()->RemoveButton(m_pSaveData->pMedkitButton, BlHash("ambient"));
    m_pSaveData->pMedkit = nullptr;
    m_pSaveData->pWorkshop = nullptr;
    m_pSaveData->pMedkitButton = nullptr;
    m_pSaveData->pWorkshopButton = nullptr;
}

// 0020d174
void SafeHouse::ClearSaveData()
{
    blSingleton<blTimer>::Instance()->ClearPersistentDelay(m_uniqueID);
    blSingleton<blTimer>::Instance()->ClearPersistentDelay(BlHash("medkit_timer") + m_pSaveData->medkitTask);
    BlMemZero(m_pSaveData, sizeof(SSaveData));
}

// 0020d1c8
void SafeHouse::ShowTutorialArrows()
{
    DisplayArrows();
}

// 0020d1dc
void SafeHouse::HideTutorialArrows()
{
    Hud* hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    static_cast<CHudElement*>(hud->GetElement(BlHash("locationui_plate")))->HideTutorialArrow();
}

// 0020d230
void SafeHouse::DisplayArrows()
{
    Hud* hud = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    CHudElement* plate = static_cast<CHudElement*>(hud->GetElement(BlHash("locationui_plate")));
    blVec2 position = {-35.0f, -140.0f};
    plate->ShowTutorialArrow("tutorial_arrow.bl2d", kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice(),
        position, 1);
}

// builds a station: its structure on the command's marker, a hidden button over it, and the repair task until
// it is fixed. shared by the medkit and workshop stations (two copies in the original).
static blSceneObject* L_CreateStationButton(blSceneObject* station, const char* movement, SafeHouse* house,
    void (SafeHouse::*method)(blEvent*))
{
    blLevelObject* button = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Basic, BlHash(movement),
        kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
    if (button == nullptr)
        return nullptr;
    blSceneObject* scene = button->GetSceneObject();
    blSingleton<blEffectManager>::Instance()->MakeButton<SafeHouse>(scene, BlHash("ambient"), BlHash("down state"),
        house, method, 0, nullptr, 0, 0, 0);
    scene->SetVisible(0);
    scene->SetPosition(scene->GetRealWidth() * -0.5f, scene->GetRealHeight() * -0.5f);
    return scene;
}

// 0020d2d0
void SafeHouse::SetupMedkitStation(const void* data)
{
    const zamf::SSceneObjectInfo* info = static_cast<const zamf::SSceneObjectInfo*>(data);
    if (m_pSaveData->pMedkit != nullptr)
        return;
    blLevelObject* station = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Structure,
        BlHash("health_station"), kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
    if (station == nullptr)
        return;
    blSceneObject* scene = station->GetSceneObject();
    scene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), BlHash(info->marker), scene);
    scene->SetUniqueID(BlHash(info->marker));
    m_pSaveData->pMedkit = scene;
    blSingleton<ZFTaskManager>::Instance()->SetParentObject(BlHash(info->name), scene);
    blSceneObject* button = L_CreateStationButton(scene, "movement_medstation", this, &SafeHouse::UseMedkitStation);
    if (button == nullptr) {
        station->Recycle();
        m_pSaveData->pMedkit = nullptr;
        return;
    }
    m_pSaveData->pMedkitButton = button;
    if (m_pSaveData->medkitFixed != 0) {
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("fixed"), 0);
        RepairMedkitStation(0);
        return;
    }
    if (m_pSaveData->unknown4 == 0)
        return;
    STaskSettings task;
    BlMemZero(&task, sizeof(task));
    BlStrCpy(task.text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Repair", 0x81), 0x80);
    task.type = kZAMF_TaskRepairMedkitVendor;
    task.icon = BlHash("repair_marker");
    task.name = BlHash(info->name);
    task.marker = strtol(info->timer, nullptr, 10);
    task.respawnSeconds = -1.0f;
    task.duration = 1.0f;
    task.category = 3;
    task.unknown124 = 0xc;
    m_pSaveData->medkitCost = task.marker;
    m_pSaveData->medkitIcon = task.icon;
    m_pSaveData->medkitTask = task.name;
    blSingleton<TaskUIManager>::Instance()->Remove(task.name);
    blSingleton<ZFTaskManager>::Instance()->CreateDynamicTask(&task);
    blSingleton<ZFTaskManager>::Instance()->RestartTask(static_cast<ETaskCategory>(0), task.name);
    m_pSaveData->unknown24 = 1;
}

// 0020d764: the medkit timer ran out.
void SafeHouse::RefreshMedkit(blEvent* event)
{
    m_pSaveData->unknown24 = 1;
    RepairMedkitStation(0);
}

// 0020d784: a used medkit waits an hour; a ready one shows its button.
void SafeHouse::RepairMedkitStation(int animate)
{
    if (animate != 0)
        m_pSaveData->pMedkit->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("fix"), 0);
    m_pSaveData->medkitFixed = 1;
    if (m_pSaveData->unknown24 == 0) {
        blSingleton<blTimer>::Instance()->AddPersistentDelay<SafeHouse>(m_pSaveData->medkitTask + s_medkitTimer,
            0xe10, this, &SafeHouse::RefreshMedkit, 0);
        return;
    }
    m_pSaveData->unknown24 = 1;
    if (m_pSaveData->unknown4 != 0) {
        blSingleton<TaskUIManager>::Instance()->Remove(m_pSaveData->medkitTask);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pSaveData->pMedkit,
            BlHash("repair_marker"), m_pSaveData->pMedkitButton);
        if (m_pSaveData->pMedkitButton != nullptr)
            m_pSaveData->pMedkitButton->SetVisible(1);
    }
}

// 0020d890: heals by the configured share of the max health, then waits for the medkit timer.
void SafeHouse::UseMedkitStation(blEvent* event)
{
    if (TestMedKitBought() == 0)
        return;
    SConfigTable config = blSingleton<EpisodeManager>::Instance()->GetConfigTable();
    m_pSaveData->pMedkitButton->SetVisible(0);
    m_pSaveData->unknown24 = 0;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    f32 share;
    memcpy(&share, &config.values[0x47c / 4], sizeof(share));
    player->ModifyAttribute(ICharacter::kAttributeHealth,
        (int)((f32)player->GetAttributeValue(ICharacter::kAttributeMaxHealth) * share), 0);
    blSingleton<TaskUIManager>::Instance()->Remove(m_pSaveData->medkitTask);
    player->GetSceneObject()->QueueAnimation(BlHash("heal"), 0.0f, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    blSingleton<blTimer>::Instance()->AddPersistentDelay<SafeHouse>(BlHash("medkit_timer") + m_pSaveData->medkitTask,
        config.values[0x480 / 4], this, &SafeHouse::RefreshMedkit, 0);
}

// 0020da44
void SafeHouse::SetupRepairWeaponStationTask(const void* data)
{
    const zamf::SSceneObjectInfo* info = static_cast<const zamf::SSceneObjectInfo*>(data);
    if (m_pSaveData->pWorkshop != nullptr)
        return;
    blLevelObject* station = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Structure,
        BlHash("repair_station"), kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
    if (station == nullptr)
        return;
    blSceneObject* scene = station->GetSceneObject();
    scene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), BlHash(info->marker), scene);
    scene->SetUniqueID(BlHash(info->marker));
    m_pSaveData->pWorkshop = scene;
    blSingleton<ZFTaskManager>::Instance()->SetParentObject(BlHash(info->name), scene);
    blSceneObject* button =
        L_CreateStationButton(scene, "movement_workshop", this, &SafeHouse::OpenRepairWeaponStation);
    if (button == nullptr) {
        station->Recycle();
        m_pSaveData->pWorkshop = nullptr;
        return;
    }
    m_pSaveData->pWorkshopButton = button;
    if (m_pSaveData->workshopFixed != 0) {
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("fixed"), 0);
        RepairWeaponStation(0);
        return;
    }
    STaskSettings task;
    BlMemZero(&task, sizeof(task));
    BlStrCpy(task.text, blSingleton<blStringManager>::Instance()->GetLocalizedString(info->name, 0x81), 0x80);
    task.type = kZAMF_TaskRepairWeaponStation;
    task.icon = BlHash("repair_marker");
    task.name = BlHash(info->name);
    task.marker = strtol(info->timer, nullptr, 10);
    task.respawnSeconds = -1.0f;
    task.duration = 1.0f;
    task.category = 3;
    task.unknown124 = 0xc;
    m_pSaveData->workshopIcon = task.icon;
    m_pSaveData->workshopCost = task.marker;
    m_pSaveData->workshopTask = task.name;
    blSingleton<TaskUIManager>::Instance()->Remove(task.name);
    blSingleton<ZFTaskManager>::Instance()->CreateDynamicTask(&task);
    blSingleton<ZFTaskManager>::Instance()->RestartTask(static_cast<ETaskCategory>(0), task.name);
    if (m_pRepairHud != nullptr)
        m_pRepairHud->SetTarget(m_pSaveData->pWorkshopButton, 1);
}

// 0020ded8
void SafeHouse::RepairWeaponStation(int animate)
{
    if (animate != 0) {
        LogPlayerGoalEvent("Workshop_Built", "Scene name", static_cast<BlFlurryValType>(0),
            blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->location);
        m_pSaveData->pWorkshop->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("fix"), 0);
    }
    m_pSaveData->unknown8 = 1;
    m_pSaveData->workshopFixed = 1;
    blSingleton<TaskUIManager>::Instance()->Remove(m_pSaveData->workshopTask);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pSaveData->pWorkshop,
        BlHash("repair_marker"), m_pSaveData->pWorkshopButton);
    m_pSaveData->pWorkshopButton->SetVisible(1);
}

// 0020dfa4: opens the workshop state over the scene when nothing else is running.
void SafeHouse::OpenRepairWeaponStation(blEvent* event)
{
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0 ||
        blSingleton<zfCombatController>::Instance()->IsActive() != 0)
        return;
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    if (episode->IsInBetweenScenes() != 0 || episode->IsInFullScreenUI() != 0 || episode->IsEnteringFullScreenUI() != 0)
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0 ||
        blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        return;
    episode->EnterFullScreenUI();
    episode->SetEnteringFullScreenUI(1);
    blSingleton<WorkshopState>::Instance()->ChangeMode(0);
    blHudManager* huds = blSingleton<blHudManager>::Instance();
    DefaultHud* defaultHud = static_cast<DefaultHud*>(huds->GetHUD(kZAMF_DefaultHud));
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(1);
    TodoHud* todoHud = static_cast<TodoHud*>(huds->GetHUD(kZAMF_TodoHud));
    if (todoHud != nullptr)
        todoHud->SlideHudOut();
    EventHud* eventHud = static_cast<EventHud*>(huds->GetHUD(kZAMF_EventHud));
    if (eventHud != nullptr)
        eventHud->SlideOut();
    EnemyHud* enemyHud = static_cast<EnemyHud*>(huds->GetHUD(kZAMF_EnemyHud));
    if (enemyHud != nullptr)
        enemyHud->SlideHudOut();
    PromoHud* promoHud = static_cast<PromoHud*>(huds->GetHUD(kZAMF_PromoHud));
    if (promoHud != nullptr)
        promoHud->SlideOut();
    LogPlayerGoalEvent("Workshop_Repair", "Scene name", static_cast<BlFlurryValType>(0),
        blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->location);
    blSingleton<blTweener>::Instance()
        ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), 500,
            static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(0.0f)
        ->WithCallback(blStateManager::PushTransitionCallback, blSingleton<WorkshopState>::Instance());
    RepairWeaponStation(0);
}
