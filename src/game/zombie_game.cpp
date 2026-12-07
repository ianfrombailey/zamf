#include "zombie_game.h"
#include "PortFrame.h"
#include <cstdio>

#include "PortConfig.h"
#include "bl_applogger.h"
#include "bl_buffermanager.h"
#include "bl_debug.h"
#include "bl_func.h"
#include "bl_filemgr.h"
#include "bl_directory.h"
#include "bl_networkmanager.h"
#include "bl_rendermanager.h"
#include "bl_resourcemgr.h"
#include "bl_text_manager.h"
#include "episode_manager.h"
#include "bl_keyboardmanager.h"
#include "bl_objectmanager.h"
#include "bl_permdata.h"
#include "bl_random.h"
#include "bl_stringmanager.h"
#include "zamf_utilities.h"
#include "bl_timer.h"
#include "bl_serializationmanager.h"
#include "bl_eventmanager.h"
#include "bl_popup.h"
#include "bl_statemanager.h"
#include "state_settings.h"
#include "state_iap_new.h"
#include "state_gameplay.h"
#include "state_event.h"
#include "state_cutscene.h"
#include "state_help.h"
#include "state_workshop.h"
#include "state_map.h"
#include "state_mainmenu.h"
#include "state_summary_event.h"
#include "state_summary_new.h"
#include "state_customization.h"
#include "state_inventory.h"
#include "state_player_stats.h"
#include "achievement_manager.h"
#include "zf_enviromentmanager.h"
#include "loot_manager.h"
#include "pet_manager.h"
#include "zamf_dialogs.h"
#include "location_manager.h"
#include "customization_manager.h"
#include "task_ui_manager.h"
#include "zf_taskmanager.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "object_factory.h"
#include "script_manager.h"
#include "zf_multiplayer.h"
#include "zf_eventmanager.h"
#include "zf_promo_manager.h"
#include "zf_rarespawns.h"
#include "reference_manager.h"
#include "bl_teammanager.h"
#include "zamf_adcolony.h"
#include "global.h"
#include "bl_chartboost.h"
#include "default_hud.h"
#include "event_hud.h"
#include "enemy_hud.h"
#include "promo_hud.h"
#include "todo_hud.h"
#include "bloo/bl_carousel.h"
#include "bl_graphics.h"
#include "bl_playhaven.h"
#include "decorator_player.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_scenenode.h"
#include "bl_mobileapptracking.h"
#include "bl_mutablebuffer.h"
#include "bl_stringtable.h"
#include "bl_textureatlas.h"
#include "bl_serializer.h"
#include <stdlib.h>
#include <string.h>
#include "bl_mutex.h"
#include "bl_notifications.h"
#include "bl_cooldownmanager.h"
#include "bl_web.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_hudelements.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_emittermanager.h"
#include "bloo/bl_iapmanager.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_tweener.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bloo_dailyreward_controller.h"

// 004112ac: set by this object's static init 0031727c (after its copies of the zamf_utilities.h statics).
static u32 s_cooldownDataId = BlHash("serialization_cooldown_data");

// the game clock (reached through the got; the owning object is not known).
f32 ZAMF_UpdateTime;
f32 REAL_UpdateTime;
f32 ZAMF_UpdateTimeModifier;

// 0030f098
ZombieGame::ZombieGame()
{
    m_970 = 0;
    m_31c = 0;
    m_a88 = 0;
    m_a84 = 0;
    m_318 = 0;
    m_97c = 0;
    m_pCooldownBuffer = nullptr;
    BlStrCpy(m_870, "", sizeof(m_870));
    m_a9c = -1;
    m_324 = 0;
    m_keyboardParentId = 0;
    m_pKeyboardText = nullptr;
}

// 0030bf88
void* ZombieGame::GetToolTip()
{
    return m_870;
}

// 0030f168
ZombieGame::~ZombieGame()
{
}

// 0030f1c8: the engine singletons, the network manager (Blammo servers) and the app logger.
void ZombieGame::CoreStart()
{
    BlApp_CreateResourceMgr();
    blSingleton<blRenderManager>::Create();
    blSingleton<blBufferManager>::Create();
    if (BlGetDeviceType() == 7)
        blSingleton<blBufferManager>::Instance()->Init(0x800000, 0x300000, 0xa2800);
    else
        blSingleton<blBufferManager>::Instance()->Init(0x400000, 0x180000, 0xa2800);
    blSingleton<blNetworkManager>::Create();
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    network->RegisterGCLeaderboard("testLeaderboard");
    network->SetHostAddress("http://zamf.blammoservers.com/zamf");
    network->Init("510121109050325", "zamf.blammoservers.com", "k(pn.2~#G?iX>I;kmA^1@Wg8@@%t:HA&U=eM",
        "?e'MuLIr>A8SK&`ZlzvvHzbt", "Q%J!_n?}LZp4<jF=kGn+rF5n", nullptr);
    network->SetImmediatelyDownloadPackCb(EpisodeManager::ShouldStartDownloadingPack);
    network->SetShouldStartDownloadingPackCb(EpisodeManager::ShouldStartDownloadingPack);
    m_pAppLogger = BlAppLogger_Init(network->GetWebInterface(), network->GetUpdateMutex(), 0x40000, nullptr, nullptr);
    blErrorCode error = BlAppLogger_Configure(m_pAppLogger,
        "{\"app_name\":\"ZombiesAteMyFriends\",\"app_logfile\":\"zamf_unprocessed.blal\",\"API\":{\"host\":"
        "\"http://166.78.242.111\",\"route\":\"bram/rec\"},\"enabled_loglevels\":[\"information\",\"warnings\","
        "\"errors\"],\"enabled_logtypes\":[\"console\",\"blackbox\"],\"excluded_categories\":[]}");
    if (error != kBlErrorSuccess)
        BlDebug_PushError(error, __FILE__, __LINE__, false);
}

// 0030f344
void ZombieGame::CoreStop()
{
    BlAppLogger_Shutdown(m_pAppLogger);
    BlAppLogger_Free(m_pAppLogger);
    BlTextManager_FreeImmediate();
    blSingleton<blNetworkManager>::Destroy();
    blSingleton<blBufferManager>::Destroy();
    blSingleton<blRenderManager>::Destroy();
    BlApp_DestroyResourceMgr();
}

// 0030f38c: touches go to the scene only once the updater is done (state 6).
void ZombieGame::TouchDown(const blVec2& position, u32 a, u32 b)
{
    blVec2 point = position;
    if (blNetworkManager::Instance()->GetUpdaterState() == 6)
        blEventManager::Instance()->HandleTouchDown(point, a);
}

// 0030f3e0: a tap in the bottom left corner of the settings screen shows the build tag.
void ZombieGame::TouchUp(const blVec2& position, u32 a, u32 b, u32 c)
{
    char tag[0x80];
    char text[0x80];
    blVec2 point = position;
    bool inSettings = false;
    if (blSingleton<blStateManager>::Exists() != 0) {
        blGameState* settings = blSingleton<SettingsState>::Instance();
        if (blStateManager::Instance()->CurrentState() == settings)
            inSettings = true;
    }
    if (inSettings) {
        if (point.x < 75.0f && point.y > static_cast<f32>(BlGraphics_GetScreenHeight() - 75)) {
            BlGetCurrentBuildTag(tag, 0x80);
            BlStrPrintf(__FILE__, 0x10d, text, 0x80, "Build Tag:\n %s", tag);
            blPopup::Instance()->ShowOKPopup("Information", text);
        }
    }
    if (blNetworkManager::Instance()->GetUpdaterState() == 6)
        blEventManager::Instance()->HandleTouchUp(point, b);
}

// 0030f54c: at most five touches are passed on.
void ZombieGame::TouchMove(u32 count, const blVec2* positions, const u32* ids)
{
    blVec2 points[5];
    for (u32 i = 0; i < BlMin(5u, count); i++)
        points[i] = positions[i];
    if (blNetworkManager::Instance()->GetUpdaterState() == 6)
        blEventManager::Instance()->HandleTouchMove(BlMin(5u, count), points, ids);
}

// 0030f5d8: key 4 is the android back key.
void ZombieGame::KeyDown(int key)
{
    if (key == 4)
        m_970 = 1;
}

// 0030f8ac
void ZombieGame::DestroyDownloadCheck()
{
    m_31c = 0;
    blSingleton<PromoManager>::Destroy();
    blSingleton<EventState>::Destroy();
    blSingleton<CutSceneState>::Destroy();
    blSingleton<HelpState>::Destroy();
    blSingleton<SettingsState>::Destroy();
    blSingleton<WorkshopState>::Destroy();
    blSingleton<MapState>::Destroy();
    blSingleton<IAPStateNew>::Destroy();
    blSingleton<MainMenuState>::Destroy();
    blSingleton<SummaryStateEvent>::Destroy();
    blSingleton<SummaryStateNew>::Destroy();
    blSingleton<CustomizationState>::Destroy();
    blSingleton<InventoryState>::Destroy();
    blSingleton<GameplayState>::Destroy();
    blSingleton<PlayerStatusState>::Destroy();
    blSingleton<AchievementManager>::Destroy();
    blSingleton<zfEnviromentManager>::Destroy();
    blSingleton<LootManager>::Destroy();
    blSingleton<PetManager>::Destroy();
    blSingleton<ZamfDialogs>::Destroy();
    blSingleton<LocationManager>::Destroy();
    blSingleton<blPopup>::Destroy();
    blSingleton<EpisodeManager>::Destroy();
    blSingleton<CustomizationManager>::Destroy();
    blSingleton<TaskUIManager>::Destroy();
    blSingleton<ZFTaskManager>::Destroy();
    blSingleton<zfChatController>::Destroy();
    blSingleton<zfCombatController>::Destroy();
    blSingleton<ObjectFactory>::Destroy();
    blSingleton<blHudElementFactory>::Destroy();
    blSingleton<blHudManager>::Destroy();
    blSingleton<blEffectManager>::Destroy();
    blSingleton<blStateManager>::Destroy();
    blSingleton<ZFMultiplayer>::Destroy();
    ScriptManager::Destroy();
    blSingleton<ZFEventManager>::Destroy();
    blSingleton<blSerializationManager>::Destroy();
    blSingleton<ReferenceManager>::Destroy();
    blSingleton<blStringManager>::Destroy();
    blSingleton<blIapManager>::Destroy();
    blSceneObject* grandParent = IGame::GetGrandParent();
    if (grandParent != nullptr)
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(grandParent);
    blSingleton<blObjectManager>::Instance()->Update();
    blSingleton<blEmitterManager>::Destroy();
    blSingleton<blTimer>::Destroy();
    blSingleton<blTweener>::Destroy();
    blSingleton<blSoundManager>::Destroy();
    blSingleton<blObjectManager>::Destroy();
    blSingleton<blEventManager>::Destroy();
    blSingleton<blSceneObjectManager>::Destroy();
    blSingleton<blooDailyRewardController>::Destroy();
    blSingleton<ZfRareSpawn>::Destroy();
    blSingleton<blRenderManager>::Instance()->CleanupLoadedResources();
    blSingleton<blBufferManager>::Instance()->ReleaseDataInAllBuffers();
}

// 0030f9cc: the first boot step: strings, the download pack, the a/b group, the loading screen, managers, fonts and
// the pack directory.
void ZombieGame::DownloadCheck()
{
    char downloadName[128];
    char path[516];
    BlRandom_SeedRandomly();
    blSingleton<blStringManager>::Create();
    blSingleton<blNetworkManager>::Instance()->SetProcessingPreload(1);
    ZAMF_UpdateTime = 0.0f;
    REAL_UpdateTime = 0.0f;
    ZAMF_UpdateTimeModifier = 1.0f;
    m_a84 = 0;
    BlGetDownloadFilename(downloadName, sizeof(downloadName));
    BlResourceMgr_AddPackFile(downloadName, 0, 0);
    if (!BlPermData_VarExists(BlHash("ab_group")))
        BlPermData_SetUInt(BlHash("ab_group"), BlRandom_NextUInt(1, 0x14));
    if (BlHash(BlGetDeviceLanguage()) == BlHash("en"))
        BlLoadScreen_BeginLoad("loading_screen.bl2d", "ui.blmt", nullptr, nullptr);
    else
        BlLoadScreen_BeginLoad("loading_screen_multi.bl2d", "ui.blmt", nullptr, nullptr);
    blSingleton<blObjectManager>::Create();
    blSingleton<blKeyboardManager>::Create();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    if (BlGetDeviceType() == 7) {
        render->LoadFont("cartoon_shout_38px_medium.blfn", 0x800, 0x800);
        render->LoadFont("calibrib_56px_medium.blfn", 0x800, 0x800);
    } else {
        render->LoadFont("cartoon_shout_19px_medium.blfn", 0x800, 0x800);
        render->LoadFont("calibrib_28px_medium.blfn", 0x800, 0x800);
    }
    AddStrings();
    BlFileMgr_GetDownloadCachePath(path, sizeof(path), nullptr);
    BlStrCat(path, "/bl", sizeof(path));
    if (!BlFileMgr_DirectoryExists(path) && BlDirectory_MakeDirectory(path))
        return;
    BlStrCat(path, "/packs", sizeof(path));
    if (!BlFileMgr_DirectoryExists(path) && BlDirectory_MakeDirectory(path))
        return;
    void* directory = BlDirectory_Create(path);
    if (directory != nullptr)
        BlDirectory_Destroy(directory);
}

// 0030fc60
void ZombieGame::Create(u32 width, u32 height, blErrorCode (*callback)(void*))
{
    BlRandom_SeedRandomly();
    // the launch failure report below is switched off by this local.
    int skipFailReport = 1;
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 capRate = BlWeb_RemoteConstUIntVal(web, BlHash("auto_submit_cap_rate"), 0x15180);
    if (BlPermData_GetUInt(BlHash("fail_launch")) != 0 && skipFailReport == 0) {
        f64 now = BlSecondsSinceReferenceDate(0);
        // the original compares the hash with the cap rate inside the call.
        if (now - (f64)BlPermData_GetUInt(capRate < BlHash("auto_save_submit")) != 0.0) {
            EpisodeManager::AutoReportIssue("nvanderploeg@blammogames.com",
                "Automated Save Submission: Failed to Launch", "Launch Failure", nullptr);
            while (!BlMutex_TryLock(blSingleton<blNetworkManager>::Instance()->GetUpdateMutex()))
                callback(nullptr);
            u32 key = BlHash("auto_save_submit");
            BlPermData_SetUInt(key, (u32)BlSecondsSinceReferenceDate(0));
        }
    }
    BlPermData_SetUInt(BlHash("fail_launch"), 1);

    blSingleton<blSoundManager>::Create();
    blSingleton<blTweener>::Create();
    blSingleton<blIapManager>::Create();
    blSingleton<blStringManager>::Create();
    blSingleton<blEmitterManager>::Create();
    blSingleton<blNetworkManager>::Instance()->SetProcessingPreload(0);
    ZAMF_UpdateTime = 0.0f;
    REAL_UpdateTime = 0.0f;
    ZAMF_UpdateTimeModifier = 1.0f;
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    m_a84 = 0;
    char downloadName[128];
    BlGetDownloadFilename(downloadName, sizeof(downloadName));
    if (BlResourceMgr_AddPackFile(downloadName, 0, 0) != 0)
        return;
    LoadPackFiles();
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    render->LoadMaterial("test.blmt");
    render->LoadMaterial("ui.blmt");
    render->LoadMaterial("fontmat.blmt");
    render->LoadMaterial("injured.blmt");
    if (BlGetDeviceType() == 7) {
        render->LoadFont("cartoon_shout_38px_medium.blfn", 0x800, 0x800);
        render->LoadFont("calibrib_56px_medium.blfn", 0x800, 0x800);
    } else {
        render->LoadFont("cartoon_shout_19px_medium.blfn", 0x800, 0x800);
        render->LoadFont("calibrib_28px_medium.blfn", 0x800, 0x800);
    }
    AddStrings();
    m_320 = 1;
    if (!BlPermData_VarExists(BlHash("ab_group")))
        BlPermData_SetUInt(BlHash("ab_group"), BlRandom_NextUInt(1, 0x14));
    if (BlHash(BlGetDeviceLanguage()) == BlHash("en"))
        BlLoadScreen_BeginLoad("loading_screen.bl2d", "ui.blmt", nullptr, nullptr);
    else
        BlLoadScreen_BeginLoad("loading_screen_multi.bl2d", "ui.blmt", nullptr, nullptr);
    LoadToolTip();
    for (int i = 0; i < 14; i++)
        callback(nullptr);

    blSingleton<blSoundManager>::Instance()->Initialize(5, 10);
    AddSounds();
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<blSceneObjectManager>::Create();
    IGame::s_pGrandParent = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("grand_parent"));
    IGame::s_pGrandParent->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    BlNotifications_ClearAllNotifications();
    for (int i = 0; i < 10; i++)
        callback(nullptr);

    web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 sceneSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_scene_buffer"), 0x1ccccc);
    u32 charSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_char_buffer"), 0x480000);
    u32 petSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_pet_buffer"), 0x96000);
    u32 custSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_cust_buffer"), 0);
    u32 weaponSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_weapon_buffer"), 0x180000);
    u32 uiSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_ui_buffer"), 0x8000);
    u32 itemSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_item_buffer"), 0x8000);
    u32 hudSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_hud_buffer"), 0x166666);
    u32 tempSize = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_temp_buffer"), 0x180000);
    if (BlGetDeviceType() == 7) {
        // 2x: double buffers and textures, except the weapon buffer (as in the original).
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_SceneAtlas, sceneSize * 2);
        BlResourceMgr_CreatePermanentTextureSlot(0x1000, 0x1000, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_SceneAtlas, {0x1000, 0x1000}, kBlPixelFormatRGBA4444, 0x400);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_CharacterAtlas, charSize * 2);
        BlResourceMgr_CreatePermanentTextureSlot(0x1000, 0x1000, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_CharacterAtlas, {0x1000, 0x1000}, kBlPixelFormatRGBA4444, 0x400);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_PetAtlas, petSize * 2);
        BlResourceMgr_CreatePermanentTextureSlot(0x400, 0x200, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_PetAtlas, {0x400, 0x200}, kBlPixelFormatRGBA4444, 0x400);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_CustomizationAtlas, custSize * 2);
        BlResourceMgr_CreatePermanentTextureSlot(0x800, 0x800, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_CustomizationAtlas, {0x800, 0x800}, kBlPixelFormatRGBA4444, 0x800);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_WeaponAtlas, weaponSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x1000, 0x1000, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_WeaponAtlas, {0x1000, 0x1000}, kBlPixelFormatRGBA4444, 0x800);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_UIAtlas_2x, uiSize * 2);
        render->LoadTextureAtlas(kZAMF_UIAtlasName_2x);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_ItemsAtlas_2x, itemSize * 2);
        render->LoadTextureAtlas(kZAMF_ItemsAtlasName_2x);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_HUDBatchLoaderName_2x, hudSize * 2);
        BlResourceMgr_CreatePermanentTextureSlot(0x1000, 0x1000, kBlPixelFormatRGBA4444);
        render->CreateBlBatch2D(kZAMF_HUDAtlasName_2x, {0x1000, 0x1000}, 0x1000, kBlPixelFormatRGBA4444);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_TemporaryAtlas, tempSize * 2);
        BlResourceMgr_CreatePermanentTextureSlot(0x1000, 0x1000, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_TemporaryAtlas, {0x1000, 0x1000}, kBlPixelFormatRGBA4444, 0x400);
    } else {
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_SceneAtlas, sceneSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x800, 0x800, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_SceneAtlas, {0x800, 0x800}, kBlPixelFormatRGBA4444, 0x400);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_CharacterAtlas, charSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x800, 0x400, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_CharacterAtlas, {0x800, 0x400}, kBlPixelFormatRGBA4444, 0x400);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_PetAtlas, petSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x200, 0x100, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_PetAtlas, {0x200, 0x100}, kBlPixelFormatRGBA4444, 0x400);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_CustomizationAtlas, custSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x400, 0x400, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_CustomizationAtlas, {0x400, 0x400}, kBlPixelFormatRGBA4444, 0x800);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_WeaponAtlas, weaponSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x800, 0x400, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_WeaponAtlas, {0x800, 0x400}, kBlPixelFormatRGBA4444, 0x800);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_UIAtlas, uiSize);
        render->LoadTextureAtlas(kZAMF_UIAtlasName);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_ItemsAtlas, itemSize);
        render->LoadTextureAtlas(kZAMF_ItemsAtlasName);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_HUDBatchLoaderName, hudSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x800, 0x800, kBlPixelFormatRGBA4444);
        render->CreateBlBatch2D(kZAMF_HUDAtlasName, {0x800, 0x800}, 0x1000, kBlPixelFormatRGBA4444);
        blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(kZAMF_TemporaryAtlas, tempSize);
        BlResourceMgr_CreatePermanentTextureSlot(0x800, 0x800, kBlPixelFormatRGBA4444);
        render->CreateTextureAtlas(kZAMF_TemporaryAtlas, {0x800, 0x800}, kBlPixelFormatRGBA4444, 0x400);
    }
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    render->ResetFontIconSource(GetAtlasForDevice("ui.blta"), kZAMF_UIMaterial);
    blVec2 iconScale;
    if (BlGetDeviceType() == 7) {
        iconScale.x = 0.5f;
        iconScale.y = 0.5f;
    } else {
        iconScale.x = 1.0f;
        iconScale.y = 1.0f;
    }
    render->RegisterFontIcon(kZAMF_FontIcon_EnergyCurrency, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Gold, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_XP, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Cash, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Health, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Infinity, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Arrow, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_EnergyAmmo, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Gas, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Assault, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Pistol, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Rocket, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Shotgun, iconScale);
    render->RegisterFontIcon(BlHash("task_check_box"), iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Unarmed, iconScale);
    render->RegisterFontIcon(kZAMF_FontIcon_Melee, iconScale);
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<ReferenceManager>::Create();
    blSingleton<blSerializationManager>::Create();
    m_pCooldownManager = BlCooldownManager_Init();
    for (int i = 0; i < 5; i++)
        callback(nullptr);
    LoadGlobalCooldowns();
    for (int i = 0; i < 10; i++)
        callback(nullptr);

    blSingleton<blTimer>::Create();
    ScriptManager::Create();
    blSingleton<ZFMultiplayer>::Create();
    blSingleton<ZFEventManager>::Create();
    blSingleton<blStateManager>::Create();
    blSingleton<blStateManager>::Instance()->Init();
    blSingleton<blEffectManager>::Create();
    blSingleton<blEffectManager>::Instance()->Init(GetTitleFontForDevice(), kZAMF_DefaultFontMaterial);
    blSingleton<ZamfAdColony>::Create();
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<blHudManager>::Create();
    blSingleton<blHudElementFactory>::Create();
    ObjectFactory::Create();
    blSingleton<zfCombatController>::Create();
    blSingleton<zfChatController>::Create();
    blSingleton<EpisodeManager>::Create();
    blSingleton<EpisodeManager>::Instance();
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<blObjectManager>::Create();
    blSingleton<blObjectManager>::Instance();
    blSingleton<blEventManager>::Create();
    blSingleton<blPopup>::Create();
    blPopup* popup = blSingleton<blPopup>::Instance();
    u32 material = kZAMF_DefaultMaterial;
    u32 titleFont = GetTitleFontForDevice();
    u32 font = GetDefaultFontForDevice();
    u32 font2 = GetDefaultFontForDevice();
    u32 fontMaterial = kZAMF_DefaultFontMaterial;
    popup->Init("pop_up_window.bl2d", "pop_up_btns.bl2d", material, 0, titleFont, font, font2, fontMaterial,
        GetHudSceneBatchLoaderForDevice());
    blSingleton<PromoManager>::Create();
    blSingleton<PromoManager>::Instance()->Init();
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<CustomizationManager>::Create();
    blSingleton<CustomizationManager>::Instance()->Init();
    blSingleton<LocationManager>::Create();
    blSingleton<LocationManager>::Instance()->Init();
    blSingleton<blTeamManager>::Create();
    blSingleton<ZfRareSpawn>::Create();
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<ZamfDialogs>::Create();
    blSingleton<ZamfDialogs>::Instance();
    ZamfDialogs::Init();
    blSingleton<PetManager>::Create();
    blSingleton<PetManager>::Instance();
    PetManager::Init();
    m_318 = 1;
    blSingleton<blIapManager>::Instance()->Init(this);
    m_a80 = 0;
    for (int i = 0; i < 5; i++)
        callback(nullptr);

    blSingleton<ZFTaskManager>::Create();
    blSingleton<LootManager>::Create();
    blSingleton<zfEnviromentManager>::Create();
    blSingleton<AchievementManager>::Create();
    blSingleton<TaskUIManager>::Create();
    blSingleton<GameplayState>::Create();
    blSingleton<InventoryState>::Create();
    blSingleton<CustomizationState>::Create();
    blSingleton<SummaryStateEvent>::Create();
    blSingleton<SummaryStateNew>::Create();
    blSingleton<MainMenuState>::Create();
    blSingleton<IAPStateNew>::Create();
    blSingleton<MapState>::Create();
    blSingleton<WorkshopState>::Create();
    blSingleton<SettingsState>::Create();
    blSingleton<HelpState>::Create();
    blSingleton<EventState>::Create();
    blSingleton<CutSceneState>::Create();
    blSingleton<PlayerStatusState>::Create();
    blSingleton<blooDailyRewardController>::Create();
    blSingleton<blTimer>::Instance()->AddDelay(0, this, &ZombieGame::OnAppUpdateReady, nullptr, 0);
    for (int i = 0; i < 5; i++)
        callback(nullptr);
}

// 00311450
void ZombieGame::Destroy()
{
    if (m_pKeyboardText != nullptr) {
        UnregisterKeyboardText();
        if (m_pKeyboardText != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pKeyboardText);
            m_pKeyboardText = nullptr;
        }
        // the register text callback (0x516) is left in place, as in the original.
        blSingleton<blKeyboardManager>::Instance()->RemoveEventCallback(kBlEventKeyboardShown, this, &ZombieGame::ShowKeyboardText);
        blSingleton<blKeyboardManager>::Instance()->RemoveEventCallback(kBlEventKeyboardDismissed, this, &ZombieGame::HideKeyboardText);
    }
    m_31c = 0;
    if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive() != 0)
        BlPlayHaven_RemoveNotificationView(BlGetPlayHavenInstance(), "more_games");
    blSingleton<blIapManager>::Instance()->TearDown();
    BlCooldownManager_Free(m_pCooldownManager);
    blSingleton<blStateManager>::Instance()->Cleanup();
    blSingleton<PromoManager>::Destroy();
    blSingleton<blTeamManager>::Destroy();
    blSingleton<EventState>::Destroy();
    blSingleton<CutSceneState>::Destroy();
    blSingleton<HelpState>::Destroy();
    blSingleton<SettingsState>::Destroy();
    blSingleton<WorkshopState>::Destroy();
    blSingleton<MapState>::Destroy();
    blSingleton<IAPStateNew>::Destroy();
    blSingleton<MainMenuState>::Destroy();
    blSingleton<SummaryStateEvent>::Destroy();
    blSingleton<SummaryStateNew>::Destroy();
    blSingleton<CustomizationState>::Destroy();
    blSingleton<InventoryState>::Destroy();
    blSingleton<GameplayState>::Destroy();
    blSingleton<PlayerStatusState>::Destroy();
    blSingleton<ZamfAdColony>::Destroy();
    blSingleton<AchievementManager>::Destroy();
    blSingleton<zfEnviromentManager>::Destroy();
    blSingleton<LootManager>::Destroy();
    blSingleton<PetManager>::Destroy();
    blSingleton<ZamfDialogs>::Destroy();
    blSingleton<LocationManager>::Destroy();
    blSingleton<blPopup>::Destroy();
    blSingleton<EpisodeManager>::Destroy();
    blSingleton<CustomizationManager>::Destroy();
    blSingleton<TaskUIManager>::Destroy();
    blSingleton<ZFTaskManager>::Destroy();
    blSingleton<zfChatController>::Destroy();
    blSingleton<zfCombatController>::Instance()->TearDown();
    blSingleton<ObjectFactory>::Destroy();
    blSingleton<blHudElementFactory>::Destroy();
    blSingleton<blHudManager>::Destroy();
    blSingleton<blEffectManager>::Destroy();
    blSingleton<blStateManager>::Destroy();
    blSingleton<ZFMultiplayer>::Destroy();
    ScriptManager::Destroy();
    blSingleton<ZFEventManager>::Destroy();
    blSingleton<blSerializationManager>::Destroy();
    blSingleton<ReferenceManager>::Destroy();
    blSingleton<blStringManager>::Destroy();
    blSingleton<blIapManager>::Destroy();
    blSceneObject* grandParent = IGame::GetGrandParent();
    if (grandParent != nullptr)
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(grandParent);
    blSingleton<blObjectManager>::Instance()->Update();
    blSingleton<blEmitterManager>::Destroy();
    blSingleton<blTimer>::Destroy();
    blSingleton<blTweener>::Destroy();
    blSingleton<blSoundManager>::Destroy();
    blSingleton<blObjectManager>::Destroy();
    blSingleton<zfCombatController>::Destroy();
    blSingleton<blEventManager>::Destroy();
    blSingleton<blSceneObjectManager>::Destroy();
    blSingleton<blooDailyRewardController>::Destroy();
    blSingleton<ZfRareSpawn>::Destroy();
    blSingleton<blRenderManager>::Instance()->CleanupLoadedResources();
    ReleaseBuffers();
}

// 003119a0
void ZombieGame::FlagDirty()
{
    EpisodeManager::Instance()->RequestSave();
}

// 003119b8: saves every system, reports the save to the platform, then frees the cooldown copy.
void ZombieGame::SaveGame(int force)
{
    m_97c = 1;
    blSingleton<ZFTaskManager>::Instance()->SaveTasksState();
    blSingleton<EpisodeManager>::Instance()->SaveEpState();
    SaveGlobalCooldownData();
    blSingleton<ZFEventManager>::Instance()->SerializeOutEventStateData();
    blSingleton<blSerializationManager>::Instance()->SerializeOut(force);
    u32 level = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetPlayerLevel();
    u32 value0 = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetExpendableValue(0);
    u32 value1 = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetExpendableValue(1);
    u32 value2 = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetExpendableValue(2);
    BlSaveComplete(level, value0, value1, value2);
    blSingleton<EpisodeManager>::Instance()->PostSave();
    CleanGlobalCooldownBuffers();
    m_97c = 0;
}

// 00311af0
void ZombieGame::Update(const blVec3& a)
{
    // every frame counts as 33 ms.
    u32 elapsed = 33;
    m_a80 = BlGetTimeInMs(1);
    const bool tick = PortFrame_Tick(); // port: what counts frames runs on ticks only
    if (tick) {
        REAL_UpdateTime = (f32)((f64)REAL_UpdateTime + (f64)elapsed * 0.001);
        ZAMF_UpdateTime = (f32)((f64)ZAMF_UpdateTime + (f64)elapsed * 0.001 * (f64)ZAMF_UpdateTimeModifier);
    }
    if ((f64)REAL_UpdateTime > 0.1)
        REAL_UpdateTime = 0.034f;
    if ((f64)ZAMF_UpdateTime > 0.1)
        ZAMF_UpdateTime = 0.034f;
    blSingleton<blNetworkManager>::Instance()->LockUpdateMutex();
    blSingleton<blNetworkManager>::Instance()->Update();
    if (blSingleton<blNetworkManager>::Instance()->ShouldPreventAppUpdate()) {
        blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
        return;
    }
    if (!IsReady() || !blSingleton<blSerializationManager>::Instance()->HasLoadedSaveFile()) {
        blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
        DoLoadingCheck();
        return;
    }
    if (blSingleton<ZamfAdColony>::Instance()->IsPlayingVideo()) {
        blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
        return;
    }
    if (m_a8c != 0) {
        GainFocus_Internal();
        m_a8c = 0;
    }
    blSingleton<blTimer>::Instance()->Update();
    if (m_320 != 0)
        LoadPackFiles();
    blSingleton<blEventManager>::Instance()->ClearNodeList();
    if (m_970 != 0) {
        // the back key goes to the popup, the state, then the todo, event and enemy huds; else it asks to quit.
        int handled = blSingleton<blPopup>::Instance()->HandleBackKey(0);
        if (handled == 0) {
            blGameState* state = blSingleton<blStateManager>::Instance()->CurrentState();
            if (state != nullptr)
                handled = state->HandleBackKey();
        }
        if (handled == 0) {
            TodoHud* hud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
            if (hud != nullptr)
                handled = hud->HandleBackKey();
        }
        if (handled == 0) {
            EventHud* hud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
            if (hud != nullptr)
                handled = hud->HandleBackKey();
        }
        if (handled == 0) {
            EnemyHud* hud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
            if (hud != nullptr)
                handled = hud->HandleBackKey();
        }
        if (handled == 0)
            blSingleton<blPopup>::Instance()->HandleBackKey(1);
        m_970 = 0;
    }
    blChartboost_HasMoreApps();
    blSingleton<blPopup>::Instance()->Update();
    blSingleton<blObjectManager>::Instance()->Update();
    if (tick)
        blSingleton<blStateManager>::Instance()->Update();
    blSingleton<blTweener>::Instance()->Update();
    blSingleton<EpisodeManager>::Instance()->Update();
    if (tick)
        blSingleton<blHudManager>::Instance()->Update();
    blCarousel::UpdateCarousels();
    blSingleton<LootManager>::Instance()->Update();
    blSingleton<AchievementManager>::Instance()->Update();
    blSingleton<blEmitterManager>::Instance()->Update((f32)elapsed * PortFrame_Scale());
    blSingleton<blSoundManager>::Instance()->Update();
    if (tick && (((ZombieGame*)GetApp())->HasEnteredGameplay() ||
        blSingleton<EpisodeManager>::Instance()->GetIsFirstTimeLaunch(1))) {
        DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
        if (defaultHud != nullptr)
            defaultHud->UpdateEnergyTimer((f32)elapsed);
        EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
        if (eventHud != nullptr)
            eventHud->UpdateEventTimer((f32)elapsed);
        PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
        if (promoHud != nullptr)
            promoHud->UpdatePromoTimer((f32)elapsed);
    }
    if (tick)
        BlCooldownManager_Update(m_pCooldownManager, (f32)elapsed);
    m_pKeyboardText->SetText(blSingleton<blKeyboardManager>::Instance()->GetCurrentKeyboardText(), 0x100, __FILE__,
        __LINE__);
    blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
}

// 00312278
void ZombieGame::Render()
{
    blSingleton<blRenderManager>::Instance()->Render();
    // each frame uses up 33 ms of the clocks.
    if (PortFrame_Tick() && (f64)ZAMF_UpdateTime > 0.033)
        ZAMF_UpdateTime = (f32)((f64)ZAMF_UpdateTime - 0.033);
    if (PortFrame_Tick() && (f64)REAL_UpdateTime > 0.033)
        REAL_UpdateTime = (f32)((f64)REAL_UpdateTime - 0.033);
    if (InGameplayState())
        blSingleton<ZFTaskManager>::Instance()->Render();
    blSingleton<blEffectManager>::Instance()->Update();
}

// 00312398
void ZombieGame::LoseFocus()
{
    if (m_318 == 0)
        return;
    if (blSingleton<blEventManager>::Instance()->m_touchId != 0)
        blSingleton<blEventManager>::Instance()->m_touchId = 0;
    if (!blSingleton<blNetworkManager>::Instance()->ShouldPreventAppUpdate())
        BlMobileAppTracking_EnterBackground();
    if (InGameplayState()) {
        blSingleton<EpisodeManager>::Instance()->FireNotifications();
        m_a84 = (u32)BlSecondsSinceReferenceDate(1);
        ProcessLocationNotificationQueue();
    }
}

// 00312434: the time spent out of focus goes to the episode.
void ZombieGame::GainFocus_Internal()
{
    blSingleton<blNetworkManager>::Instance()->CheckFacebookToken();
    BlNotifications_ClearAllNotifications();
    if (InGameplayState() && m_a84 != 0) {
        u32 seconds = (u32)(BlSecondsSinceReferenceDate(1) - (f64)m_a84);
        blSingleton<EpisodeManager>::Instance()->ProcessOutOfFocustime(seconds);
    }
}

// 003124c4
void ZombieGame::GainFocus(int a)
{
    if (m_318 == 0)
        return;
    if (blSingleton<blEventManager>::Instance()->m_touchId != 0)
        blSingleton<blEventManager>::Instance()->m_touchId = 0;
    blSingleton<blNetworkManager>::Instance()->TriggerUpdater();
    m_a8c = 1;
    if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive())
        BlPlayHaven_RecordGameOpen(BlGetPlayHavenInstance());
    bool showLaunch = false;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer() != nullptr &&
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->unknown2FAB0 != 0 &&
        blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive())
        showLaunch = true;
    if (showLaunch) {
        void* playhaven = BlGetPlayHavenInstance();
        BlPlayHaven_RequestContentForPlacement(playhaven,
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->HasMadeDecentPurchase() ? "game_launch_paid"
                                                                                           : "game_launch");
    }
    if (!blSingleton<blNetworkManager>::Instance()->ShouldPreventAppUpdate())
        BlMobileAppTracking_EnterForeground();
}

// 003125e4
void ZombieGame::OSStringMessage(EOSMEssageType type, const char* message)
{
    if (m_31c == 0)
        return;
    if (blSingleton<blEventManager>::Instance()->m_touchId != 0)
        blSingleton<blEventManager>::Instance()->m_touchId = 0;
    blNetworkManager* network = blSingleton<blNetworkManager>::Instance();
    if (type != 0)
        return;
    // a facebook login url: the token runs from access_token= to the next '&'.
    char url[0x800];
    BlStrCpy(url, message, sizeof(url));
    char* token = strstr(url, "access_token=");
    if (token == nullptr)
        return;
    token += 13;
    if (*token == '\0')
        return;
    char* end = strchr(token, '&');
    if (end != nullptr)
        *end = '\0';
    network->ValidateFacebookToken(token, 0);
}

// 003126d4: drops the touch being followed.
void ZombieGame::ReceivedNotification()
{
    if (blEventManager::Instance()->m_touchId != 0)
        blEventManager::Instance()->m_touchId = 0;
}

// 003126fc
void ZombieGame::AddCurrency(u32 type, u32 amount)
{
    EpisodeManager* episode = blSingleton<EpisodeManager>::Instance();
    if (episode->GetPlayer() == nullptr) {
        blSingleton<EpisodeManager>::Instance()->QueueReward(type, amount);
        return;
    }
    if (BlHash("gold") == type) {
        blSingleton<EpisodeManager>::Instance()->AddGold(amount);
    } else if (BlHash("cash") == type) {
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->Reward(DPlayer::kPlayerRewardCash, amount, nullptr);
    } else if (BlHash("energy") == type) {
        // energy comes in full bars.
        DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
        int maxEnergy = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(
            ICharacter::kAttributeMaxEnergy);
        player->Reward(DPlayer::kPlayerRewardEnergy, amount * maxEnergy, nullptr);
    } else if (BlHash("event") == type) {
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->Reward(DPlayer::kPlayerRewardEvent, amount, nullptr);
    }
}

// 0031284c
bool ZombieGame::RemoveCurrency(u32 type, u32 amount)
{
    if (BlHash("gold") == type) {
        if (!blSingleton<EpisodeManager>::Instance()->HasGold(amount))
            return false;
        blSingleton<EpisodeManager>::Instance()->RemGold(amount);
        return true;
    }
    if (BlHash("cash") == type) {
        if (!blSingleton<EpisodeManager>::Instance()->GetPlayer()->CanSpend(1, amount))
            return false;
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->Spend(1, amount);
        return true;
    }
    if (BlHash("energy") == type) {
        if (!blSingleton<EpisodeManager>::Instance()->GetPlayer()->CanSpend(2, amount))
            return false;
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->Spend(2, amount);
        return true;
    }
    return false;
}

// 003158e8
void ZombieGame::LogLargeEvent(const char* event, const char* key, BlFlurryValType type, const void* value)
{
    LogPlayerGoalEvent(event, key, type, value);
}

// 00315904
void ZombieGame::LogReducedEvent(const char* event, const char* key1, BlFlurryValType type1, const void* value1,
    const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
    const void* value3, const char* key4, BlFlurryValType type4, const void* value4, const char* key5,
    BlFlurryValType type5, const void* value5)
{
    LogPlayerMoneyEvent(event, key1, type1, value1, key2, type2, value2, key3, type3, value3, key4, type4, value4,
        key5, type5, value5);
}

// 00311a98
bool ZombieGame::ShouldRestart()
{
    if (blNetworkManager::Instance()->GetUpdaterState() == 6 && blNetworkManager::Instance()->NewAssetsDownloaded() != 0)
        return true;
    return false;
}

// 0030f5f4: adds every downloaded pack in <download cache>/bl/packs, skipping language packs (name.<lang>.blpk)
// for other languages.
void ZombieGame::LoadPackFiles()
{
    char directoryPath[516];
    char packPath[516];
    char name[516];
    BlFileMgr_GetDownloadCachePath(directoryPath, sizeof(directoryPath), nullptr);
    BlStrCat(directoryPath, "/bl", sizeof(directoryPath));
    if (!BlFileMgr_DirectoryExists(directoryPath) && BlDirectory_MakeDirectory(directoryPath))
        return;
    BlStrCat(directoryPath, "/packs", sizeof(directoryPath));
    if (!BlFileMgr_DirectoryExists(directoryPath) && BlDirectory_MakeDirectory(directoryPath))
        return;
    void* directory = BlDirectory_Create(directoryPath);
    if (directory == nullptr)
        return;
    u32 count = BlDirectory_GetNumEntries(directory);
    for (u32 i = 0; i < count; i++) {
        if (BlStrCmp(BlDirectory_GetEntryPath(directory, i), ".") == 0)
            continue;
        if (BlStrCmp(BlDirectory_GetEntryPath(directory, i), "..") == 0)
            continue;
        BlStrCpy(packPath, "bl/packs/", sizeof(packPath));
        BlStrCat(packPath, BlDirectory_GetEntryPath(directory, i), sizeof(packPath));
        BlStrCpy(name, BlDirectory_GetEntryPath(directory, i), sizeof(name));
        if (BlStrCmp(".blpk", BlStrGetExtension(name)) != 0)
            continue;
        const char* language = BlGetDeviceLanguage();
        BlStrCpy(name, BlDirectory_GetEntryPath(directory, i), sizeof(name));
        char* dot = BlStrGetLastCharOccurrence(name, '.');
        if (dot == nullptr)
            continue;
        *dot = '\0';
        if (BlStrGetLastCharOccurrence(name, '.') == nullptr)
            BlResourceMgr_AddPackFile(packPath, 0, 0);
        else if (BlStrCmp(language, BlStrGetExtension(name) + 1) == 0)
            BlResourceMgr_AddPackFile(packPath, 0, 0);
    }
    BlDirectory_Destroy(directory);
    m_320 = 0;
}

// the game's own strings, added in this order (the key is hashed, the text is localized first).
struct SGameString {
    const char* key;
    const char* text;
};
static const SGameString s_gameStrings1[] = {
    {"not_enough_currency_title",
        "NOT ENOUGH "},
    {"not_enough_currency_body",
        "You don't have enough %s for this. Do you want to get more?"},
    {"failed_iap_title",
        "PURCHASE NOT COMPLETED"},
    {"failed_iap_body",
        "Your purchase did not go through.  Please try again later! "},
    {"no_energy_title",
        "YOU'RE TOO TIRED"},
    {"no_energy_body",
        "You need more energy to do this. Do you want to get more?"},
    {"death_no_serum_title",
        "YOU HAVE BEEN DEFEATED"},
    {"death_no_serum_option1_text1",
        "Return with 75%% health"},
    {"death_no_serum_option1_text2",
        "Some cash will be left behind"},
    {"death_no_serum_option2_text1",
        "Buy & use revive serum"},
    {"death_no_serum_option2_text2",
        "Revive on the spot with full health & energy!"},
    {"death_no_serum_option3_text1",
        "Buy 3 and use 1 revive serum"},
    {"death_no_serum_option3_text2",
        "Revive on the spot with full health & energy!"},
    {"death_serum_button_buy1",
        "Buy"},
    {"death_serum_button_buy3",
        "Buy 3"},
    {"death_serum_title",
        "YOU HAVE BEEN DEFEATED"},
    {"death_serum_option1_text1",
        "Return with 75%% health"},
    {"death_serum_option1_text2",
        "Some cash will be left behind"},
    {"death_serum_option2_text1",
        "Revive on the spot with full health & energy!"},
    {"death_serum_option2_text2",
        "Uses 1 revive serum"},
    {"death_serum_button_revive",
        "Revive Now!"},
    {"death_serum_button_safehouse",
        "Back to safe house"},
    {"health_buy_body_text",
        "Health Kit Buy body Text"},
    {"health_buy_title_text",
        "HI MOM!"},
    {"quit_episode_title",
        "QUIT THIS EPISODE?"},
    {"quit_episode_body",
        "You will lose your progress in any quests and return to the title screen, where you can start another episode or restart this one. Your level and items will be saved."},
    {"quit_episode_button",
        "QUIT"},
    {"reset_game_title",
        "WARNING!"},
    {"reset_game_body",
        "Are you sure you want to restart your game? All of your character and episode progress will be DELETED. Resetting CANNOT BE UNDONE."},
    {"reset_game_button",
        "RESET GAME"},
    {"locked_area_title",
        "AREA LOCKED"},
    {"locked_area_body",
        "This area is locked. Try completing more quests to unlock it."},
    {"cant_use_title",
        "YOU CAN'T USE THIS"},
    {"cant_use_body",
        "This item requires that you are level %level% to use it."},
    {"use_item_title",
        "USE THIS ITEM?"},
    {"use_item_body",
        "Do you want to use this item? (%item_description%)"},
    {"use_item_button",
        "USE NOW"},
    {"delete_item_title",
        "TRASH THIS ITEM?"},
    {"delete_item_body",
        "This will permanently delete the item you have selected. Trashing cannot be undone."},
    {"delete_item_title_failed",
        "CAN'T TRASH THIS!"},
    {"delete_item_quest",
        "This item is needed for a quest, you can't delete this item."},
    {"delete_item_button",
        "TRASH"},
    {"delete_item_equiped_title",
        "CAN'T TRASH THIS!"},
    {"delete_item_equiped_failed",
        "Sorry! You're using this item, so it can't be trashed. Please remove the item from use and try again. (To stop using it, flip the item back, then tap the item's picture.)"},
    {"item_broken_title",
        "YOUR WEAPON IS BROKEN"},
    {"item_broken_body",
        "The weapon you're using is broken. Find a workbench in a safe house to fix it, or use gold skulls to fix it now."},
    {"item_broken_button",
        "FIX NOW"},
    {"item_broken_cancel",
        "UNEQUIP"},
    {"inventory_slot_title",
        "UNLOCK EXTRA INVENTORY SLOT?"},
    {"inventory_slot_body",
        "You can unlock this slot to permanently have more room in your inventory."},
    {"inventory_button",
        "UNLOCK"},
    {"inventory_button_cancel",
        "CANCEL"},
    {"inventory_full_title",
        "YOUR PACK IS FULL!"},
    {"inventory_full_body",
        "Try selling an item to the merchant to make room, or unlocking more room in your pack. You cannot sell items to the gold merchant, but buying gold items will temporarily make room."},
    {"equipment_slot_title",
        "UNLOCK ADDITIONAL WEAPON ABILITY?"},
    {"equipment_slot_1_body",
        "Unlock the ability to use two weapons at once: choose attacks from both during combat, and get any stat bonuses from both as well!"},
    {"equipment_slot_2_body",
        "Unlock the ability to equip and get bonuses from two different pieces of equipment at once!"},
    {"equipment_slot_button",
        "UNLOCK"},
    {"not_enough_title",
        "YOU DON'T HAVE ENOUGH"},
    {"not_enough_body",
        "Sorry, you don't have enough to do that."},
    {"locked_premium_title",
        "DAILY SPECIAL MERCHANT"},
    {"locked_premium_body",
        "This special store isn't available until Episode 2. Keep playing!"},
    {"sell_item_title",
        "SELL ITEM?"},
    {"sell_item_title_failed",
        "YOU CAN'T SELL THIS"},
    {"sell_item_body_premium",
        "Are you sure you want to sell this item?"},
    {"sell_item_body_equipped",
        "This item is currently equipped. You must unequip this item before selling it."},
    {"sell_item_body_quest",
        "This item is needed for a quest, you can't sell it."},
    {"sell_item_button",
        "SELL"},
    {"purchase_option_currencyselection",
        "Spend Gold or Cash?"},
    {"purchase_option_unlock",
        "Unlock"},
    {"purchase_option_buy",
        "Buy"},
    {"purchase_option_spend",
        "Spend"},
    {"purchase_option_buyitem",
        "Buy Item"},
    {"purchase_option_buyequipment",
        "Buy Equipment"},
    {"purchase_option_buyweapon",
        "Buy Weapon"},
    {"repair_item_shop_title",
        "Repair your weapons"},
    {"repair_item_title_no",
        "CANNOT REPAIR"},
    {"repair_item_body_no",
        "You can't repair this item!"},
    {"repair_item_title",
        "PROBABLY SHOULDNT REPAIR"},
    {"repair_item_unnessicary",
        "This item is highly durable, would you like to repair anyway?"},
    {"equip_item_title",
        "EQUIP THIS ITEM?"},
    {"equip_item_body",
        "Do you want to equip this item?"},
    {"unequip_item_title",
        "UNEQUIP THIS ITEM?"},
    {"unequip_item_body",
        "Do you want to unequip this item?"},
    {"purchase_customization_title",
        "PURCHASE CUSTOMIZATION?"},
    {"purchase_customization_body",
        "Do you want to spend skulls to unlock this customization?"},
    {"purchase_customization_title_locked",
        "CUSTOMIZAION IS LOCKED"},
    {"purchase_customization_body_locked",
        "You don't meet the level requirement to purchase this customization."},
    {"tutorial_inventory_title",
        "INVENTORY"},
    {"tutorial_inventory_firstopen",
        "Here you can see your weapons and items. Choose which weapons to equip, check your ammunition, and use medical items to heal yourself."},
    {"tutorial_goals_title",
        "GOALS"},
    {"tutorial_goals_firstopen",
        "Use your goal notebook to see what to do next.  Tap on a goal to track it in the map and on-screen (yellow, top-left)."},
    {"tutorial_map_title",
        "MAP"},
    {"tutorial_map_firstopen",
        "Use this map to find your way around each episode, including safe houses, merchants, and your goals."},
    {"tutorial_friends_title",
        "FRIENDS"},
};
static const SGameString s_gameStrings2[] = {
    {"tutorial_merchant_title",
        "DAILY SPECIAL MERCHANT"},
    {"tutorial_merchant_firstopen",
        "This special merchant will sell you powerful and valuable items whenever you want. New items are re-stocked daily. You can speak to merchants or scavenge to find common items."},
    {"tutorial_firstweapon_title",
        "YOU FOUND A WEAPON!"},
    {"tutorial_firstweapon_body",
        "The zombie you beat dropped a weapon! Tap it to pick it up, and use it to beat the next one."},
    {"tutorial_fullInventory_title",
        "YOUR PACK IS FULL!"},
    {"tutorial_pickupFullInventory_firstopen",
        "You will need to DELETE ITEMS or UNLOCK MORE ROOM in your pack. Press \\\"?\\\" then the red TRASH icon on an item to delete it. Use the UNLOCK buttons to permanently add more room to your pack."},
    {"tutorial_event_title",
        "LIMITED-TIME EVENT!"},
    {"tutorial_event_body",
        "Join now to start earning limited-time event rewards! Your current episode is saved for when the event ends (or you exit the event)."},
    {"tutorial_mission_title",
        "Mission Mode Unlocked!"},
    {"tutorial_mission_body",
        "You can now access Mission Mode from the EPISODE SELECTION screen. Team up with Blitz, earn awesome rewards, and help people around town."},
    {"multi_textmsg_title",
        "MESSAGE SENT!"},
    {"multi_textmsg_body",
        "Your message was sent to %friendname%. It may take a few moments."},
    {"multi_helpmsg_title",
        "MESSAGE SENT!"},
    {"multi_helpmsg_body",
        "Your request for help was sent to %friendname%. It may take a few moments."},
    {"event_tier_complete_title",
        "Collection Reward!"},
    {"event_tier_complete_body",
        "Claim it and keep collecting to get the next one!"},
    {"event_tier_complete_button",
        "Claim Reward"},
    {"event_complete_title",
        "Congratulations!"},
    {"event_complete_body",
        "%event_name% has finished. Claim your rewards!"},
    {"event_complete_button",
        "Accept"},
    {"event_hud_rewardtext",
        "reward in:"},
    {"event_fullscreen_unranked",
        "Play to rank"},
    {"event_over_popup_body",
        "event_over_popup_body"},
    {"event_over_popup_title",
        "Event Over"},
    {"event_over_button",
        "OK"},
    {"event_notification_eventbegun",
        "The new %event_name% episode has begun! Play for limited-time rewards!"},
    {"event_notification_dayleft",
        "Just one day left in the %event_name% event!"},
    {"event_notification_endssoon",
        "%event_name% ends soon! Play while you can!"},
    {"skill_point_title_lvlup",
        "Set your skill points"},
    {"skill_point_title",
        "Reset your points"},
    {"skill_point_body",
        "Would you like to reset your points and reassign them?"},
    {"skill_point_confirm",
        "RESET"},
    {"skill_point_reset",
        "Reset Points"},
    {"skill_point_damage",
        "damage"},
    {"skill_point_health",
        "health"},
    {"skill_point_luck",
        "luck"},
    {"skill_point_energy",
        "energy"},
    {"skill_point_no_reset_title",
        "No Skill Points"},
    {"skill_point_no_reset_body",
        "No skill points to reset."},
    {"skill_point_available_btn",
        "Okay"},
    {"skill_point_available_btn_later",
        "Later"},
    {"skill_point_available_title",
        "Skill Points Available!"},
    {"skill_point_available_body",
        "You have unspent skills point which can be used to upgrade your stats!"},
    {"issue_complete_title",
        "Issue Reporter"},
    {"issue_complete_body",
        "Thanks for letting us know about your problem.  We will check it out and contact you if necessary."},
    {"issue_failed_title",
        "Issue Reporter"},
    {"issue_failed_body",
        "Something went wrong with your submission. Please try again later."},
    {"create_team_popup_title",
        "Create Your Team"},
    {"create_team_popup_teamname",
        "Team Name:"},
    {"create_team_popup_symbol",
        "Create your team symbol"},
    {"create_team_popup_create_button",
        "Create Team"},
    {"create_team_popup_open",
        "Open"},
    {"create_team_popup_invite",
        "Invite Only"},
    {"create_team_popup_closed",
        "Closed"},
    {"dailyrewards_welcome",
        "Welcome"},
    {"dailyrewards_welcome_back",
        "Welcome Back"},
    {"dailyrewards_your_rewards",
        "Your Daily Rewards"},
    {"dailyrewards_time_remaining",
        "%u Days Left"},
    {"dailyrewards_collect",
        "Collect Reward"},
    {"customization_unlocked_title",
        "Customization Unlocked"},
    {"customization_unlocked_message",
        "You've unlocked a new clothing item! Tap the backpack then the customization menu to see it."},
    {"team_invites_invite_sent_title",
        "Invite Sent"},
    {"team_invites_invite_sent_body",
        "Your team invitation was sent!"},
};

// loads a language font when its file exists.
static bool L_LoadLanguageFont(blRenderManager* render, const char* font)
{
    if (!BlResourceMgr_BlFileExists(font))
        return false;
    render->LoadFont(font, 0x800, 0x800);
    return true;
}

// 00313160: picks the language (with its font), then adds the game strings.
void ZombieGame::AddStrings()
{
    m_a9c = BlHash(BlGetDeviceLanguage());
    if (m_a9c == BlHash("pt-PT"))
        m_a9c = BlHash("en");
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    bool retina = BlGetDeviceType() == 7;
    if (m_a9c == BlHash("ko") && L_LoadLanguageFont(render, retina ? "ko_45.blfn" : "ko_24.blfn")) {
    } else if (m_a9c == BlHash("ja") && L_LoadLanguageFont(render, retina ? "ja_45.blfn" : "ja_24.blfn")) {
    } else if (m_a9c == BlHash("zh-Hans") &&
               L_LoadLanguageFont(render, retina ? "zh-Hans_45.blfn" : "zh-Hans_24.blfn")) {
    } else if (m_a9c == BlHash("zh-Hant") &&
               L_LoadLanguageFont(render, retina ? "zh-Hant_45.blfn" : "zh-Hant_24.blfn")) {
    } else if ((m_a9c == BlHash("fr") || m_a9c == BlHash("ru") || m_a9c == BlHash("pt") || m_a9c == BlHash("it") ||
                   m_a9c == BlHash("de") || m_a9c == BlHash("es")) &&
               L_LoadLanguageFont(render, retina ? "ncjk_45.blfn" : "ncjk_24.blfn")) {
    } else {
        // no font for the language: english.
        m_a9c = BlHash("en");
    }
    SetDeviceLanguage(m_a9c);
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    strings->Init(0x200, 0xc0000, kZAMF_LocalizedStringBufferName, m_a9c);
    for (const SGameString& entry : s_gameStrings1)
        strings->AddString(BlHash(entry.key), strings->GetLocalizedString(entry.text, 0x81), 0);
    // google play builds name google+ where the ios text says game center; market 1 drops it.
    char* text = (char*)strings->GetLocalizedString("See which of your Facebook or Game Center friends are playing. Invite friends to have them help you out and get more supplies.",
        0x81);
    char* replaced;
    if (BlGetCurrentMarketType() == 1) {
        text = BlReplaceSubstring(text, " or Game Center ", " ");
        text = BlReplaceSubstring(text, " Game Center ", " ");
        replaced = BlReplaceSubstring(text, " GameCenter ", " ");
    } else {
        text = BlReplaceSubstring(text, "Game Center", "Google+");
        replaced = BlReplaceSubstring(text, "GameCenter", "Google+");
    }
    // the in-between copies leak (as in the original).
    if (const char* portText = PortConfig_FriendsIntroText())
        strings->AddString(BlHash("tutorial_friends_firstopen"), portText, 0);
    else
        strings->AddString(BlHash("tutorial_friends_firstopen"), replaced, 0);
    free(replaced);
    for (const SGameString& entry : s_gameStrings2)
        strings->AddString(BlHash(entry.key), strings->GetLocalizedString(entry.text, 0x81), 0);
}

// 0030f380
void ZombieGame::TouchScene(blEvent* event) {}

// 003112a8: starts the game once the save file is loaded.
void ZombieGame::DoLoadingCheck()
{
    if (blSerializationManager::Instance()->HasLoadedSaveFile() != 0)
        Init();
    else
        blSerializationManager::Instance()->CheckForSaveFile();
}

// 003112e0: logged once a day (the timer is persistent).
void ZombieGame::OnDailyLaunch(blEvent* event)
{
    LogPlayerGoalEvent("Daily_Launch", nullptr, static_cast<BlFlurryValType>(1), nullptr);
    blTimer::Instance()->AddPersistentDelay(BlHash("daily_launch_timer"), 86400, this, &ZombieGame::OnDailyLaunch, 0);
}

// 00311ad8
void ZombieGame::RegisterPackFileAdded()
{
    m_320 = 1;
}

// 00312010
void* ZombieGame::GetGlobalCooldownManager()
{
    return m_pCooldownManager;
}

// 003121ec
void ZombieGame::OnConflictingCooldownSaveData(blEvent* event) {}

// 003121f8
bool ZombieGame::InGameplayState()
{
    blGameState* gameplay = blSingleton<GameplayState>::Instance();
    return gameplay == blStateManager::Instance()->CurrentState();
}

// 00312238
bool ZombieGame::InIAPState()
{
    blGameState* store = blSingleton<IAPStateNew>::Instance();
    return store == blStateManager::Instance()->CurrentState();
}

// 00312988: the flag is set when entered is 0 (as in the original).
void ZombieGame::EnteredGameplay(int entered)
{
    if (entered == 0)
        m_a88 = 1;
    else
        m_a88 = 0;
}

// 003129b0
int ZombieGame::HasEnteredGameplay()
{
    return m_a88;
}

// 00310e88: the daily reward drops its loot at the player.
static void L_DailyRewardCollect(u32 type, u32 amount)
{
    LootManager* loot = blSingleton<LootManager>::Instance();
    LootManager::SLoot* container =
        loot->CreateLootContainer(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject());
    blVec2 position = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->GetWorldPos(1);
    blSingleton<LootManager>::Instance()->AddLootItem(container, type, amount, 1, 1, position.x, 0);
}

// 00310f08: the icon for a daily reward; consumables are centred.
static blSceneObject* L_DailyRewardIconFind(u32 category, u32 type)
{
    blLevelObject* level = blSingleton<ObjectFactory>::Instance()->CreateLoot(type, kZAMF_SceneAtlas);
    if (level == nullptr)
        return nullptr;
    blSceneObject* object = level->GetSceneObject();
    if (BlHash("consumable") == category) {
        f32 x = object->GetWidth() * 0.5f;
        object->SetPosition(x, -object->GetHeight() * 0.5f);
    }
    return object;
}

// 00310fc4: runs once the save is loaded: first state, the keyboard text and the daily reward callbacks.
void ZombieGame::Init()
{
    blSingleton<blTimer>::PostLoad();
    blSingleton<ZFMultiplayer>::PostLoad();
    blSingleton<EpisodeManager>::PostLoad();
    blSingleton<AchievementManager>::PostLoad();
    blSingleton<ScriptManager>::PostLoad();
    blSingleton<LootManager>::PostLoad();
    blSingleton<ZFEventManager>::PostLoad();
    blSingleton<blTeamManager>::PostLoad();
    if (blSingleton<EpisodeManager>::Instance()->IsGameActive() == 0)
        blSingleton<blStateManager>::Instance()->PushState(blSingleton<MainMenuState>::Instance());
    else
        blSingleton<blStateManager>::Instance()->PushState(blSingleton<GameplayState>::Instance());
    if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive() != 0)
        BlPlayHaven_RecordGameOpen(BlGetPlayHavenInstance());
    m_keyboardTextX = 0.0f;
    m_keyboardTextY = (f32)BlGraphics_GetScreenHeight() - 135.0f;
    m_pKeyboardText = blSceneObject::CreateAsFont(BlHash("ZombieGame:GenericKeyboardText"), "",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x100, static_cast<blTextAlign>(0), 1, __FILE__,
        __LINE__);
    m_pKeyboardText->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_pKeyboardText->SetPosition(m_keyboardTextX, m_keyboardTextY);
    m_pKeyboardText->SetPersistent(1);
    m_pKeyboardText->SetAnchor(static_cast<bl2DAnchor>(3));
    m_pKeyboardText->SetColour(0xff0000ff, 0xffffffff);
    m_pKeyboardText->SetVisible(0);
    m_pKeyboardText->SetWidth((f32)BlGraphics_GetScreenWidth() * 0.5f);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pKeyboardText);
    blSingleton<blKeyboardManager>::Instance()->AddEventCallback(kBlEventKeyboardRegisterText, this,
        &ZombieGame::RegisterKeyboardTextEvent, nullptr);
    blSingleton<blKeyboardManager>::Instance()->AddEventCallback(kBlEventKeyboardShown, this,
        &ZombieGame::ShowKeyboardText, nullptr);
    blSingleton<blKeyboardManager>::Instance()->AddEventCallback(kBlEventKeyboardDismissed, this,
        &ZombieGame::HideKeyboardText, nullptr);
    blSingleton<blooDailyRewardController>::Instance()->SetAwardCallback(L_DailyRewardCollect);
    blSingleton<blooDailyRewardController>::Instance()->SetIconFindCallback(L_DailyRewardIconFind);
    m_31c = 1;
}

// 00312d10
void ZombieGame::RegisterKeyboardText(blSceneObject* object, u32 sprite)
{
    blSceneNode* parent = m_pKeyboardText->GetNode()->GetParentNode();
    if (parent != nullptr)
        parent->RemoveChild(m_pKeyboardText);
    if (object != nullptr && m_keyboardParentId == 0) {
        m_keyboardParentId = object->GetUniqueID();
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(object, sprite, m_pKeyboardText);
        m_pKeyboardText->SetPosition(0.0f, 0.0f);
    }
}

// 00312da8: puts the text back under the grand parent.
void ZombieGame::UnregisterKeyboardText()
{
    if (m_pKeyboardText == nullptr)
        return;
    blSceneNode* parent = m_pKeyboardText->GetNode()->GetParentNode();
    if (IGame::s_pGrandParent->GetNode() == parent)
        return;
    if (parent != nullptr)
        parent->RemoveChild(m_pKeyboardText);
    if (m_keyboardParentId != 0) {
        u32 parentId = m_keyboardParentId;
        blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(parentId,
            m_pKeyboardText->GetUniqueID());
        m_keyboardParentId = 0;
    }
    m_pKeyboardText->SetColour(0xff0000ff, 0xffffffff);
    m_pKeyboardText->SetPosition(m_keyboardTextX, m_keyboardTextY);
    m_pKeyboardText->SetAnchor(static_cast<bl2DAnchor>(3));
    IGame::s_pGrandParent->GetNode()->AddChild(m_pKeyboardText);
}

// 00312ec0
void ZombieGame::RegisterKeyboardTextEvent(blEvent* event)
{
    blKeyboardEvent* keyboard = static_cast<blKeyboardEvent*>(event);
    blSceneObject* object = keyboard->pObject;
    u32 sprite = keyboard->sprite;
    m_pKeyboardText->SetAnchor(static_cast<bl2DAnchor>(keyboard->unknownA0));
    SetKeyboardTextColour(keyboard->colour);
    RegisterKeyboardText(object, sprite);
}

// 00312f18
void ZombieGame::SetKeyboardTextColour(u32 colour)
{
    m_pKeyboardText->SetColour(colour, 0xffffffff);
}

// 00312f40
void ZombieGame::ShowKeyboardText(blEvent* event)
{
    m_pKeyboardText->SetVisible(1);
}

// 00312f60
void ZombieGame::HideKeyboardText(blEvent* event)
{
    UnregisterKeyboardText();
    m_pKeyboardText->SetVisible(0);
}

// 00311680
void ZombieGame::ReleaseBuffers()
{
    blBufferManager* buffers = blSingleton<blBufferManager>::Instance();
    buffers->ReleaseDataInAllBuffers();
    buffers->ReleaseBuffer(kZAMF_SceneAtlas);
    buffers->ReleaseBuffer(kZAMF_CharacterAtlas);
    buffers->ReleaseBuffer(kZAMF_PetAtlas);
    buffers->ReleaseBuffer(kZAMF_CustomizationAtlas);
    buffers->ReleaseBuffer(kZAMF_WeaponAtlas);
    buffers->ReleaseBuffer(kZAMF_TemporaryAtlas);
    if (BlGetDeviceType() == 7) {
        buffers->ReleaseBuffer(kZAMF_UIAtlas_2x);
        buffers->ReleaseBuffer(kZAMF_ItemsAtlas_2x);
        buffers->ReleaseBuffer(kZAMF_HUDBatchLoaderName_2x);
    } else {
        buffers->ReleaseBuffer(kZAMF_UIAtlas);
        buffers->ReleaseBuffer(kZAMF_ItemsAtlas);
        buffers->ReleaseBuffer(kZAMF_HUDBatchLoaderName);
    }
}

// 00311358: waits for the player, then starts the daily launch timer.
void ZombieGame::OnAppUpdateReady(blEvent* event)
{
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer() == nullptr) {
        blSingleton<blTimer>::Instance()->AddDelay(0, this, &ZombieGame::OnAppUpdateReady, nullptr, 0);
        return;
    }
    BlMobileAppTracking_EnterForeground();
    if (!blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("daily_launch_timer")))
        LogPlayerGoalEvent("Daily_Launch", nullptr, static_cast<BlFlurryValType>(1), nullptr);
    blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("daily_launch_timer"), 86400, this,
        &ZombieGame::OnDailyLaunch, 0);
}

// 003117a8: sound_table.zcfg is a count, then {name offset, type} pairs, then the string table.
void ZombieGame::AddSounds()
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    if (BlResourceMgr_LoadBlFile("sound_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr) != 0)
        return;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32* entry = data + 1;
    blStringTable strings;
    BlMemZero(&strings, sizeof(strings));
    BlStringTable_SerializeIntoNewData(&strings, (const u8*)(entry + data[0] * 2), nullptr);
    blSoundManager* sound = blSingleton<blSoundManager>::Instance();
    for (u32 i = 0; i < data[0]; i++) {
        sound->AddSound(BlStringTable_RemapString(&strings, (const char*)(uintptr_t)entry[0]), entry[1]);
        entry += 2;
    }
    BlMutableBuffer_Destroy(buffer);
    BlStringTable_Free(&strings);
}

// 003118a0: picks a random loading tip (a count, then string offsets, then the string table).
void ZombieGame::LoadToolTip()
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    if (BlResourceMgr_LoadBlFile("zamf_loading_tips.zcfg", 0x4746435a, 0x1d, buffer, nullptr) != 0)
        return;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32* offsets = data + 1;
    blStringTable strings;
    BlMemZero(&strings, sizeof(strings));
    BlStringTable_SerializeIntoNewData(&strings, (const u8*)(offsets + data[0]), nullptr);
    int index = BlRandom_NextInt(0, data[0] - 1);
    u32 offset;
    BlMemCpy(&offset, offsets + index, 4);
    BlStrCpy(m_870, BlStringTable_RemapString(&strings, (const char*)(uintptr_t)offset), sizeof(m_870));
    BlMutableBuffer_Destroy(buffer);
    BlStringTable_Free(&strings);
}

// 00312024
void ZombieGame::SaveGlobalCooldownData()
{
    if (m_pCooldownManager == nullptr)
        return;
    blSerializeSection section;
    m_pCooldownBuffer = BlCooldownManager_SerializeOut(m_pCooldownManager, &section, s_cooldownDataId);
    blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(section.value1, section.value2, section.size,
        section.data);
}

// 0031208c
void ZombieGame::LoadGlobalCooldowns()
{
    if (blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(s_cooldownDataId) == 0)
        return;
    blSerializeSection section;
    section.id = 0x44434c42;
    section.value1 = s_cooldownDataId;
    section.value2 = 1;
    section.size = blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(s_cooldownDataId);
    u8* data = (u8*)malloc(section.size);
    if (blSingleton<blSerializationManager>::Instance()->GetLastMinuteData(s_cooldownDataId, 1, data, this,
            &ZombieGame::OnConflictingCooldownSaveData) == 0) {
        if (data != nullptr)
            free(data);
        return;
    }
    section.data = data;
    BlCooldownManager_SerializeIn(m_pCooldownManager, &section);
    if (data != nullptr)
        free(data);
}

// 0031219c
void ZombieGame::CleanGlobalCooldownBuffers()
{
    if (m_pCooldownManager != nullptr && m_pCooldownBuffer != nullptr && BlMutableBuffer_GetSize(m_pCooldownBuffer) != 0)
        BlMutableBuffer_Clear(m_pCooldownBuffer);
}

// 0030e8bc
ReferenceManager::ReferenceManager()
{
    static const char* const kHudScenes[] = {
        "task_tab_anim.bl2d",
        "movement_locked.bl2d",
        "movement_left.bl2d",
        "movement_right.bl2d",
        "movement_up.bl2d",
        "movement_down.bl2d",
        "movement_enter.bl2d",
        "movement_exit_left.bl2d",
        "movement_exit_right.bl2d",
        "movement_unknown.bl2d",
        "movement_quest_enter.bl2d",
        "movement_quest_left.bl2d",
        "movement_quest_right.bl2d",
        "movement_quest_up.bl2d",
        "movement_quest_down.bl2d",
        "movement_medstation.bl2d",
        "movement_workshop.bl2d",
        "movement_safehouse.bl2d",
        "movement_merchant.bl2d",
        "movement_left_locked.bl2d",
        "movement_right_locked.bl2d",
        "smoke_anim.bl2d",
        "new_item_card.bl2d",
    };
    m_count = 0;
    m_objects[m_count++] = blSceneObject::CreateAsBl2D("boy.bl2d", kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0);
    m_objects[m_count++] = blSceneObject::CreateAsBl2D("zombie.bl2d", kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0);
    blTextureAtlas* atlas = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(kZAMF_CharacterAtlas);
    if (atlas != nullptr)
        BlTexture_FillRadialPixels(atlas->pTexture);
    m_objects[m_count++] =
        blSceneObject::CreateAsBl2D("expression_icon.bl2d", kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0);
    // the original repeats this call for each scene.
    for (const char* name : kHudScenes) {
        u32 material = kZAMF_DefaultMaterial;
        m_objects[m_count++] = blSceneObject::CreateAsBl2D(name, material, 0, GetHudSceneBatchLoaderForDevice());
    }
}

// 0030efc8
ReferenceManager::~ReferenceManager()
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_objects[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_objects[i]);
            m_objects[i] = nullptr;
        }
    }
    m_count = 0;
}

// 0030f060: an empty two argument function with no caller and no pointer to it anywhere. name invented.
[[maybe_unused]] static void L_Empty(void* a, u32 b)
{
}

// 00312f88
void ZombieGame::QueueLocationNotification(u32 id, const char* title, const char* text, u32 delay)
{
    SLocalNotificationData data;
    data.id = id;
    BlStrCpy(data.title, title, sizeof(data.title));
    BlStrCpy(data.text, text, sizeof(data.text));
    data.delay = delay;
    m_notifications[m_324++] = data;
}

// 00313048
void ZombieGame::AbortLocalNotification(u32 id)
{
    for (u32 i = 0; i < m_324; i++) {
        if (m_notifications[i].id == id) {
            m_notifications.RemoveAt(i);
            m_324--;
            return;
        }
    }
}

// 003130c0: schedules the queued notifications from now.
void ZombieGame::ProcessLocationNotificationQueue()
{
    for (u32 i = 0; i < m_324; i++) {
        SLocalNotificationData& data = m_notifications[i];
        BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + (f64)data.delay, data.text, data.title,
            nullptr, data.id, 0);
    }
    m_324 = 0;
}

// 003129c4: opens the store on a tab, unless a scene change, chat, busy combat or (when not forced) another full
// screen ui is in the way.
void ZombieGame::OpenStore(u32 tab, int force)
{
    if (blSingleton<EpisodeManager>::Instance()->IsInBetweenScenes())
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsEnteringFullScreenUI())
        return;
    if (blSingleton<zfChatController>::Instance()->IsActive(0))
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() && blSingleton<zfCombatController>::Instance()->IsBusy())
        return;
    if (blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() && force == 0)
        return;
    if (blSingleton<blPopup>::Instance()->IsActive())
        blSingleton<blPopup>::Instance()->ClearPopupQueue();
    blSingleton<EpisodeManager>::Instance()->EnterFullScreenUI();
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(1);
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudOut();
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->SlideHudOut();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideOut();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideOut();
    blSingleton<IAPStateNew>::Instance()->SetTargetItems(tab);
    if (tab == 1)
        LogPlayerGoalEvent("HUD_AddCurrency", "Type", static_cast<BlFlurryValType>(0), "Cash");
    else if (tab == 0)
        LogPlayerGoalEvent("HUD_AddCurrency", "Type", static_cast<BlFlurryValType>(0), "Gold");
    else if (tab == IAPStateNew::kIAPTab_Energy)
        LogPlayerGoalEvent("HUD_GetEnergy", nullptr, static_cast<BlFlurryValType>(1), nullptr);
    blSingleton<zfCombatController>::Instance()->EnterStore();
    if (blSingleton<EpisodeManager>::Instance()->GetCurrentScene() == nullptr)
        return;
    // the scene fades out, then the store state is pushed (or swapped in when forced).
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(
        blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), kZAMF_LocationFadeDurationMS,
        static_cast<blTweener::ETweenProgress_Style>(0));
    tween = tween->TweenFade(1.0f);
    if (force != 0)
        tween->WithCallback(blStateManager::ChangeTransitionCallback, blSingleton<IAPStateNew>::Instance());
    else
        tween->WithCallback(blStateManager::PushTransitionCallback, blSingleton<IAPStateNew>::Instance());
}
