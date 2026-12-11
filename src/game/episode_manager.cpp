#include "episode_manager.h"
#include "PortFrame.h"
#include "PortSave.h"
#include "bl_func.h"
#include "state_cutscene.h"
#include "bl_resourcemgr.h"
#include "generic_script.h"
#include "bloo/bl_rendermanager.h"
#include "customization_manager.h"
#include "bl_teammanager.h"
#include "bl_playhaven.h"
#include "bl_mobileapptracking.h"
#include "bl_sessionm.h"
#include "bl_tapjoyconnect.h"
#include "bl_nanigans.h"
#include "state_inventory.h"
#include "bloo/bl_statemanager.h"
#include "state_map.h"

#include "achievement_manager.h"
#include "decorator_enemy.h"
#include "decorator_player.h"
#include "default_hud.h"
#include "object_factory.h"
#include "pet.h"
#include "safehouse.h"
#include "zamf_quests.h"
#include "bloo/bl_levelobject.h"
#include "zamf_utilities.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_app.h"
#include "bloo/bl_buffermanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_tweener.h"
#include "bloo/bl_soundmanager.h"
#include "bl_graphics.h"
#include "bl_web.h"
#include "zf_chatcontroller.h"
#include "zf_combatcontroller.h"
#include "zf_rarespawns.h"
#include "state_settings.h"
#include "script_manager.h"
#include "todo_hud.h"
#include "global.h"
#include "zombie_game.h"
#include "tutorial_arrow_component.h"
#include "character_base.h"
#include "event_hud.h"
#include "enemy_hud.h"
#include "promo_hud.h"
#include "zf_promo_manager.h"
#include "state_iap_new.h"
#include "bloo/bloo_dailyreward_controller.h"
#include "zf_taskmanager.h"
#include "inventory.h"
#include "task_ui_manager.h"
#include "bl_permdata.h"
#include "state_mainmenu.h"
#include "state_summary_new.h"
#include "loot_manager.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_scenenode.h"
#include "bl_filemgr.h"
#include "bl_http.h"
#include "bl_colour.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_emittermanager.h"
#include "state_gameplay.h"
#include "location_manager.h"
#include "zf_multiplayer.h"
#include "bloo/bl_eventmanager.h"
#include "bl_notifications.h"
#include "zf_eventmanager.h"
#include "bl_cooldownmanager.h"

// 0040e7e0
int EpisodeManager::s_autoSubmit;

// 0040e880, set by the static init 001c8178 (with the zamf_utilities.h statics).
static u32 s_saveDataName = BlHash("serialization_core_game_data");


// 001adad8
EpisodeManager::EpisodeManager()
{
    m_rewardCount = 0;
    m_unknown84 = 0;
    m_resetNPCCustomizations = 0;
    m_unknown71658 = 0;
    m_movePointSwapCount = 0;
    m_playerSwapPet = 0;
    m_pCurrentScene = nullptr;
    m_pCurrentLocationData = nullptr; // port: EnterLocation frees the last one
    m_unknown71714 = 0xffffffff;
    m_currentLocation = 0;
    m_inBetweenScenes = 1;
    m_inFullScreenUI = 0;
    m_lastTouch.x = 0;
    m_lastTouch.y = 0;
    m_scrollVelocity = 0;
    m_minScroll = 0;
    m_maxScroll = 0;
    m_pLockOnObject = nullptr;
    m_lockOnOffsetX = 0;
    m_scrolling = 0;
    m_scrollEnabled = 0;
    m_lockOn = 0;
    m_playerFlipped = 1;
    m_playerX = 0;
    m_playerUnknown71754 = 0;
    m_shaking = 0;
    m_shakeAmount = 0;
    m_shakeStep = 0;
    m_pLocationName = nullptr;
    m_pLocationSubtext = nullptr;
    m_touching = 0;
    m_unknown719a0 = 0;
    m_unknown719a4 = 0;
    m_enteringFullScreenUI = 0;
    m_enemyTouchIgnored = 0;
    m_unknown719b4 = 0;
    m_saveRequested = 0;
    m_pNPCPet = nullptr;
    m_enemyDying = 0;
    m_tutorialEpisode = 0;
    m_safeZoneEstablished = 0;
    m_playHavenActive = 1;
    m_unknown83960 = 0;
    m_firstTimeLaunch = 0;
    m_pCharacterClone = nullptr;
    m_pPlayer = nullptr;
    m_episodeCompleted = 0;
    m_unknown8399c = 0;
    m_unknown839a0 = 0;
    m_forceSave = 0;
    m_unknown85be0 = 1;
    m_refreshNPCsNextFrame = 0;
    m_safeHouseCount = 0;
    m_regenTime1 = 0xf0;
    m_regenTime2 = 0xf0;
    BlStrCpy(m_premiumManifest, "premium1.zfmm", 0x40);
    BlStrCpy(m_episodeName, "", 0x80);
    BlStrCpy(m_episodeMapFile, "", 0x80);
    BlStrCpy(m_unknown83310, "", 0x80);
    BlStrCpy(m_unknown718e4, "", 0x80);
    BlStrCpy(m_unknown71864, "", 0x80);
    BlStrCpy(m_locationSubtext, "", 0x80);
    BlStrCpy(m_locationName, "", 0x80);
    m_pQuests = nullptr;
    m_pVariables = new blHashTable<int, 4>(0x100);
    m_pLabels = new blHashTable<int, 4>(0x40);
    m_pLootObjects = new blHashTable<blLevelObject*, 4>(10);
    m_pMovePointObjects = new blHashTable<blLevelObject*, 4>(8);
    m_pUnknownBuffer716f8 = BlMutableBuffer_Create(0x628, nullptr);
    m_pMapDataBuffer = BlMutableBuffer_Create(sizeof(SEpisodeMapData), nullptr);
    m_pSceneObjects = new blHashTable<zamf::SSceneObjectInfo, 4>(0x20);
    m_pUnknown71704 = new blHashTable<u32, 4>(0x14);
    m_pUnknownEpisodes = new blMutableArray<zamf::SEpisode>();
    m_pUnknownEpisodes->EnsureCapacity(0x20);
    BlMemZero(&m_strings, sizeof(blStringTable));
    BlMemZero(&m_episodeStrings, sizeof(blStringTable));
    blSingleton<ObjectFactory>::Instance();
    m_pUnknown7170c = new blHashTable<blLevelObject*, 4>(0x20);
    SetLabel(BlHash("InitializeLocation"), 1);
    m_pEpisodes = new blMutableArray<zamf::SEpisode>();
    ReadEpisodeData();
    m_pMissions = new blMutableArray<zamf::SMission>();
    ReadMissionData();
    SerializeInMissionRewards();
    m_pLocationName = m_locationName;
    m_pLocationSubtext = m_locationSubtext;
    BlStrCpy(m_locationName, "", 0x80);
    BlStrCpy(m_locationSubtext, "", 0x80);
    m_pDropRewards = new blPool<SDropReward, 128>();
    m_pMerchants = new blHashTable<DMerchant*, 4>(5);
    m_pTutorialArrows = new blHashTable<int, 4>(10);
    DEnemy::ReadInEnemyDefs();
    BlMemZero(&m_lists, sizeof(blListManager));
    m_pMovePoints = new blHashTable<SMovePointData, 4>(8);
    CreateConfigTable();
}

// 001ae250
void EpisodeManager::Init()
{
    m_pQuests = new ZFQuests();
    InitializeSaveData();
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SSaveData, EpisodeManager>(
        kSerialization_GameDataTypeID, s_saveDataName, 7, &m_save, this, &EpisodeManager::OnConflictingSaveData);
    blSingleton<zfCombatController>::Instance()->Init();
    blSingleton<zfChatController>::Instance()->Init();
    blSingleton<ZfRareSpawn>::Instance()->LoadTables();
    BlListManager_Init(&m_lists, "lists.blls", blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer(),
        nullptr, 1);
    BlStrCpy(m_save.episodeName, (*m_pEpisodes)[0].mapName, 0x40);
    blSingleton<blSoundManager>::Instance()->SetEnabled(m_save.soundEnabled);
    m_pPurchaseAnim = blSceneObject::CreateAsBl2D("purchase_anim.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pPurchaseAnim->FlipY();
    IGame::GetGrandParent()->GetNode()->AddChild(m_pPurchaseAnim);
    m_pPurchaseAnim->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(3));
    m_pPurchaseAnim->SetPosition(BlRect_GetCenter(BlGraphics_GetScreenRect()));
    m_pPurchaseAnim->SetVisible(0);
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    m_playHavenActive = BlWeb_RemoteConstUIntVal(web, BlHash("PHKS"), m_playHavenActive == 0) == 0;
    m_firstTimeLaunch = m_save.firstLaunchTime == 0.0 ? 1 : 0;
    if (m_pCharacterClone == nullptr) {
        m_pCharacterClone = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_NPC, BlHash("respawn_npc"),
            kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0, 0, 0);
        m_pCharacterClone->SetLocked();
        m_pCharacterClone->GetSceneObject()->SetPersistent(1);
    }
    BlNotifications_ToggleNotifications(m_save.notificationsEnabled);
}

// 001ae530
EpisodeManager::~EpisodeManager()
{
    if (m_pCurrentScene != nullptr)
        CleanPreviousLocation();
    BlListManager_Free(&m_lists);
    if (m_pCharacterClone != nullptr) {
        m_pCharacterClone->ClearLocked();
        m_pCharacterClone->Recycle();
    }
    m_pUnknownEpisodes->Free();
    if (m_pNPCPet != nullptr) {
        delete m_pNPCPet;
        m_pNPCPet = nullptr;
    }
    if (m_pLabels != nullptr) {
        delete m_pLabels;
        m_pLabels = nullptr;
    }
    if (m_pVariables != nullptr) {
        delete m_pVariables;
        m_pVariables = nullptr;
    }
    if (m_pUnknown7170c != nullptr) {
        delete m_pUnknown7170c;
        m_pUnknown7170c = nullptr;
    }
    if (m_pEpisodes != nullptr) {
        delete m_pEpisodes;
        m_pEpisodes = nullptr;
    }
    if (m_pPlayer != nullptr) {
        blSingleton<blNetworkManager>::Instance()->ClearAccountIDSource();
        m_pPlayer->GetLevelObject()->ClearLocked();
        m_pPlayer->GetLevelObject()->Recycle();
    }
    m_pPlayer = nullptr;
    if (m_pTutorialArrows != nullptr) {
        delete m_pTutorialArrows;
        m_pTutorialArrows = nullptr;
    }
    if (m_pMovePointObjects != nullptr) {
        delete m_pMovePointObjects;
        m_pMovePointObjects = nullptr;
    }
    if (m_pMovePoints != nullptr) {
        delete m_pMovePoints;
        m_pMovePoints = nullptr;
    }
    if (m_pLootObjects != nullptr) {
        delete m_pLootObjects;
        m_pLootObjects = nullptr;
    }
    m_pMerchants->RemoveAll();
    if (m_pMerchants != nullptr) {
        delete m_pMerchants;
        m_pMerchants = nullptr;
    }
    if (m_pCurrentScene != nullptr) {
        IGame::GetGrandParent()->GetNode()->RemoveChild(m_pCurrentScene);
        if (m_pCurrentScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pCurrentScene);
            m_pCurrentScene = nullptr;
        }
    }
    if (m_pPurchaseAnim != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pPurchaseAnim);
        m_pPurchaseAnim = nullptr;
    }
    BlStringTable_Free(&m_strings);
    BlStringTable_Free(&m_episodeStrings);
    BlMutableBuffer_Destroy(m_pUnknownBuffer716f8);
    BlMutableBuffer_Destroy(m_pMapDataBuffer);
    if (m_pSceneObjects != nullptr) {
        delete m_pSceneObjects;
        m_pSceneObjects = nullptr;
    }
    if (m_pUnknown71704 != nullptr) {
        delete m_pUnknown71704;
        m_pUnknown71704 = nullptr;
    }
    if (m_pQuests != nullptr) {
        delete m_pQuests;
        m_pQuests = nullptr;
    }
    DEnemy::ReleaseEnemyDefs();
}

// 001ae928
void EpisodeManager::InitializeSaveData()
{
    BlMemZero(&m_save, sizeof(SSaveData));
    m_save.notificationsEnabled = 1;
    m_save.soundEnabled = 1;
    m_save.gameActive = 0;
    m_save.unknown8 = 0;
    m_save.unknown94 = 0;
    m_save.ratedVersion = 0;
    m_save.tutorialFlags = 0;
    m_save.firstLaunchTime = 0.0;
    m_save.unknown20 = 0.0;
    m_save.medKitBought = 0;
    for (u32 i = 0; i < 1; i++) {
        SPlayerSaveData& player = m_save.players[i];
        player.unknown1BC = 0;
        player.nameHash = 0;
        for (int j = 0; j < 4; j++)
            player.equipped[j] = 0;
        player.unknownD0 = 1;
        player.uuid[0] = 0;
        player.episode = 0xffffffff;
        player.enemiesKilled = 0;
        player.itemsUsed = 0;
        player.petCount = 0;
        player.boughtCash = 0;
        player.boughtSkulls = 0;
        BlMemZero(&player.unknown2FB04[0], 0x40);
        BlMemZero(&player.unknown2FAC4[0], 0x40);
        BlMemZero(player.petBonusScale, 0x14);
        BlMemZero(&player.highScores, 0x120);
        for (u32 j = 0; j < 24; j++)
            player.highScores[j].unknown8 = 7;
        player.unlockedSlots[0] = 1;
        player.unlockedSlots[2] = 1;
        BlMemZero(player.unknown31C9C, 0x20);
        for (u32 j = 0; j < 1; j++)
            ClearEpisode(&player.episodes[j]);
    }
    m_save.unknown31D78 = 0;
    for (u32 i = 0; i < 14; i++) {
        BlMemZero(&m_save.inventories[i], sizeof(Inventory::SInventoryStateSerialize));
        m_save.inventories[i].softCapacity = 8;
    }
}

// 001b0244
void EpisodeManager::CreateConfigTable()
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    BlResourceMgr_LoadBlFile("config_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    BlMemCpy(&m_configTable, BlMutableBuffer_GetData(buffer), sizeof(SConfigTable));
    BlMutableBuffer_Destroy(buffer);
}

// 001b02c0
void EpisodeManager::SetConfigTableValueToPlayer()
{
    BlMemCpy(m_pPlayer->GetSaveData()->petBonusScale, &m_configTable.values[0xb], 0x14); // 0x834e8
    m_regenTime1 = m_configTable.values[0x17]; // 0x83518
    m_regenTime2 = m_configTable.values[0x19]; // 0x83520
    m_pPlayer->SetHealthRegenRate(m_configTable.values[0x19]);
    m_pPlayer->SetEneryRegenRate(m_configTable.values[0x17]);
}

// 001b0348: the file holds every episode's scoring, then a second scoring block, then the ranks.
void EpisodeManager::CreateEpisodeScoreTable()
{
    const u32 rankCount = blGuardedArray<zamf::SRankData, 5>::GetCapacity();
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    BlResourceMgr_LoadBlFile("score_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    BlMemZero(&m_scoreTable.scoring, sizeof(SScoringData));
    BlMemZero(&m_scoreTable.unknown54, sizeof(SScoringData));
    BlMemZero(&m_scoreTable.ranks, rankCount * sizeof(zamf::SRankData));
    u32 episode = GetCurrentEpisode();
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    u32 count = data[0];
    u32* item = data + 1;
    for (u32 i = 0; i < count; i++) {
        if (i == episode)
            BlMemCpy(&m_scoreTable.scoring, item, sizeof(SScoringData));
        item += 0x15;
    }
    for (u32 i = 0; i < count; i++) {
        if (i == episode)
            BlMemCpy(&m_scoreTable.unknown54, item, sizeof(SScoringData));
        item += 0x15;
    }
    for (u32 i = 0; i < count; i++) {
        for (u32 rank = 0; rank < rankCount; rank++) {
            if (i == episode)
                BlMemCpy(&m_scoreTable.ranks[rank], item, sizeof(zamf::SRankData));
            item += 6;
        }
    }
    BlMutableBuffer_Destroy(buffer);
}

// 001b84ac
blMutableArray<zamf::SEpisode>* EpisodeManager::GetAvailableEpisodes()
{
    return m_pEpisodes;
}

// 001b84c0: the loop over the locations is empty in the original.
blErrorCode EpisodeManager::ParseMapData(const char* path)
{
    BlMutableBuffer_Clear(m_pMapDataBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, 0x444d465a, 0x14, m_pMapDataBuffer, nullptr);
    if (error == kBlErrorSuccess) {
        memcpy(&m_mapData, BlMutableBuffer_GetData(m_pMapDataBuffer), sizeof(SEpisodeMapData));
        for (u32 i = 0; i < m_mapData.count; i++) {
        }
        BlMutableBuffer_Clear(m_pMapDataBuffer);
    }
    return error;
}

// 001b8564: orders episodes by id.
static int L_EpisodeSortFunc(const void* a, const void* b)
{
    if (*static_cast<const u32*>(a) < *static_cast<const u32*>(b))
        return -1;
    if (*static_cast<const u32*>(b) < *static_cast<const u32*>(a))
        return 1;
    return 0;
}

// 001b859c: episodes with no unknown4 are always open, the rest need their high score unlocked.
bool EpisodeManager::HasUnlockedEp(u32 index)
{
    if (m_pEpisodes == nullptr)
        return false;
    if (index >= m_pEpisodes->GetNumItems())
        return false;
    if ((*m_pEpisodes)[index].unknown4 == 0)
        return true;
    if ((*m_pEpisodes)[index].unknown4 >= 24)
        return false;
    return m_save.players[0].highScores[(*m_pEpisodes)[index].unknown4 - 1].unlocked != 0;
}

// 001b8a14
bool EpisodeManager::HasDeathLootIn(u32 location)
{
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    SLocationSaveData* found = nullptr;
    for (u32 i = 0; i < 82 && found == nullptr; i++) {
        if (save->locations[i].location == location)
            found = &save->locations[i];
    }
    if (found == nullptr)
        return false;
    return found->deathCash != 0;
}

// 001b8aa0: finds the current location and does nothing with it, as in the original.
void EpisodeManager::AddLootToLocation(Inventory* loot)
{
    if (loot == nullptr)
        return;
    SLocationSaveData* found = nullptr;
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    for (u32 i = 0; i < 82 && found == nullptr; i++) {
        if (m_currentLocation == save->locations[i].location)
            found = &save->locations[i];
    }
}

// 001b8664
blErrorCode EpisodeManager::ReadEpisodeData()
{
    void* buffer = BlMutableBuffer_Create(0x9a80, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("eplist.zfep", 0x5045465a, 0x14, buffer, nullptr);
    // the buffer leaks when the load fails, as in the original.
    if (error != kBlErrorSuccess)
        return error;
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    u32 count = data[0];
    zamf::SEpisodeRecord* record = reinterpret_cast<zamf::SEpisodeRecord*>(data + 1);
    if (m_strings.owned != 0)
        BlStringTable_Free(&m_strings);
    BlStringTable_SerializeIntoNewData(&m_strings, reinterpret_cast<u8*>(record + count), nullptr);
    for (u32 i = 0; i < count; i++) {
        zamf::SEpisode episode;
        BlMemZero(&episode, sizeof(episode));
        episode.id = record->id;
        episode.unknown4 = record->unknown4;
        episode.name = BlStringTable_RemapString(&m_strings, reinterpret_cast<const char*>(record->strings[0]));
        for (u32 j = 0; j < 6; j++)
            episode.strings[j] =
                BlStringTable_RemapString(&m_strings, reinterpret_cast<const char*>(record->strings[j + 1]));
        episode.unknown24 = record->unknown24;
        episode.unknown65C[0] = record->unknown65C[0];
        episode.unknown65C[1] = record->unknown65C[1];
        episode.unknown65C[2] = record->unknown65C[2];
        episode.unknown65C[3] = record->unknown65C[3];
        episode.nightToggle = record->unknown65C[4];
        for (u32 j = 0; j < 10; j++)
            episode.unknown634[j] = record->unknown634[j];
        BlStrCpy(episode.mapName, record->mapName, 0x204);
        BlStrCpy(episode.unknown22C, record->unknown22C, 0x204);
        BlStrCpy(episode.unknown430, record->unknown430, 0x204);
        m_pEpisodes->PushBack(episode);
        record++;
    }
    BlMutableBuffer_Destroy(buffer);
    m_pEpisodes->Sort(L_EpisodeSortFunc);
    return kBlErrorSuccess;
}

// 001b95a4: the buffer leaks when the load fails, as in the original.
void EpisodeManager::SerializeInMissionRewards()
{
    void* buffer = BlMutableBuffer_Create(0x2238, nullptr);
    if (BlResourceMgr_LoadBlFile("mission_reward_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr) != kBlErrorSuccess)
        return;
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    if (data[0] < 31) {
        u32* record = data + 1;
        for (u32 i = 0; i < data[0]; i++) {
            memcpy(&m_missionRewards[i], record, sizeof(zamf::SMissionReward));
            record += 0x49;
        }
    }
    BlMutableBuffer_Destroy(buffer);
}

// 001b9a64
void EpisodeManager::GetMissionTheme(u32* theme, u32* unknown)
{
    *theme = m_save.missionTheme[0];
    *unknown = m_save.missionTheme[1];
}

// 001ba214: the buffer leaks when the load fails, as in the original.
blErrorCode EpisodeManager::ReadMissionData()
{
    void* buffer = BlMutableBuffer_Create(500, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("missionlist.zfep", 0x5045465a, 0x14, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    u32* record = data + 1;
    for (u32 i = 0; i < data[0]; i++) {
        zamf::SMission mission;
        BlMemZero(&mission, sizeof(mission));
        for (u32 j = 0; j < 5; j++)
            mission.values[j] = record[j];
        m_pMissions->PushBack(mission);
        record += 5;
    }
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 001bd744
void EpisodeManager::SetLabel(u32 label, int active)
{
    if (active == 0) {
        if (m_pLabels->ItemExists(label))
            m_pLabels->RemoveItem(label);
    } else {
        int value = 1;
        m_pLabels->SetItem(label, value);
    }
}

// 001bd7a4: "random" and "date_today" are built in.
int EpisodeManager::GetVariable(u32 variable)
{
    if (BlHash("random") == variable)
        return BlRandom_NextInt(0, 100);
    if (BlHash("date_today") == variable)
        return BlSecondsSince1970(0);
    int* value = m_pVariables->GetItem(variable);
    if (value == nullptr)
        return 0;
    return *value;
}

// 001b1a1c: user data 1 opens the cash store.
void EpisodeManager::OnOpenIAPCash(blEvent* event)
{
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    blEvent open;
    open.m_pUserData = reinterpret_cast<void*>(1);
    hud->OpenStore(&open);
}

// 001b1a68: user data 0 opens the gold store.
void EpisodeManager::OnOpenIAPGold(blEvent* event)
{
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    blEvent open;
    open.m_pUserData = nullptr;
    hud->OpenStore(&open);
}

// 001b1ab4
u32 EpisodeManager::GetCurrentEpisode()
{
    return m_pPlayer->GetSaveData()->episode;
}

// 001b1adc
void EpisodeManager::SetCurrentEpisode(u32 episode)
{
    SPlayerSaveData* save = m_pPlayer->GetSaveData();
    save->episode = episode;
    save->unknown1BC = 1;
    save->episodes[0].episode = episode;
}

// 001b1b28
SafeHouse* EpisodeManager::GetLastVisitedSafeHouse()
{
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    if (save == nullptr)
        return nullptr;
    return GetSafeHouse(save->lastSafeHouse);
}

// 001b1b64
void EpisodeManager::SetEpisodeFirstTime()
{
    GetActiveEpisodeSaveData()->firstTime = 1;
}

// 001b1b84
SafeHouse* EpisodeManager::GetRandomSafehouse()
{
    u32 pick = BlRandom_NextUInt(0, m_safeHouseCount - 1);
    for (u32 i = 0; i < m_safeHouseCount; i++) {
        if (pick == i)
            return m_safeHouses[i];
    }
    return nullptr;
}

// 001b1bec: safe house ids are the location hash times (episode + 1).
SafeHouse* EpisodeManager::GetSafeHouse(u32 location)
{
    u32 episode = GetActiveEpisodeSaveData()->episode;
    for (u32 i = 0; i < m_safeHouseCount; i++) {
        if (m_safeHouses[i]->GetUniqueID() == (episode + 1) * location)
            return m_safeHouses[i];
    }
    return nullptr;
}

// 001b1c7c
SafeHouse::SSaveData* EpisodeManager::GetSafeHouseData(u32 id)
{
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    for (u32 i = 0; i < save->safeHouseCount; i++) {
        if (save->safeHouses[i].id == id)
            return &save->safeHouses[i];
    }
    return nullptr;
}

// 001b1cf8
void EpisodeManager::ReloadAfterDelay(blEvent* event)
{
    ReloadLocation();
}

// 001b1d0c: during combat the reload waits for the combat to shut down.
void EpisodeManager::ReloadLocation()
{
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0) {
        blSingleton<zfCombatController>::Instance()->SetNeedsReloadScene();
        blSingleton<zfCombatController>::Instance()->RequestShutdown();
        return;
    }
    blSingleton<LootManager>::Instance()->CollectAll();
    GetCurrentScene()->RemoveEventCallback(2, this, &EpisodeManager::PreviousLocationCleaned);
    GetCurrentScene()->AddEventCallback(2, this, &EpisodeManager::PreviousLocationCleaned,
        reinterpret_cast<void*>(static_cast<intptr_t>(-1)));
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    m_pQuests->ReleaseCurrentChats();
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->ClearCalls();
    m_pPlayer->ChooseIdleAnimation();
    if (m_playerSwapPet != 0) {
        m_pPlayer->SwapPet();
        m_pPlayer->GetSceneObject()->QueueAnimation(BlHash("happy"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        m_playerSwapPet = 0;
    }
    m_playerUnknown71754 = m_save.players[0].episodes[0].unknown2EB4C;
    m_playerFlipped = GetPlayer()->GetSceneObject()->IsFlippedX();
    m_playerX = m_pPlayer->GetSceneObject()->GetPosition().x;
    CleanPreviousLocation();
}

// 001ba710
void EpisodeManager::LoadEpData()
{
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    for (u32 i = 0; i < 0x40 && save->labels[i] != 0; i++)
        SetLabel(save->labels[i], 1);
    for (u32 i = 0; i < 0x100 && save->variables[i].name != 0; i++)
        SetVariable(save->variables[i].name, save->variables[i].value, 0);
    for (u32 i = 0; i < 10 && save->tutorialArrows[i] != 0; i++) {
        int one = 1;
        m_pTutorialArrows->SetItem(save->tutorialArrows[i], one);
    }
    blSingleton<ZFTaskManager>::Instance()->LoadTasksState(m_unknown83960);
}

// 001c2b50: refreshes on the next frame, once.
void EpisodeManager::RefreshLocation()
{
    if (m_unknown719a4 != 0)
        return;
    blSingleton<blTimer>::Instance()->RemoveDelay<EpisodeManager>(this, &EpisodeManager::OnNextFrameRefreshLocation,
        nullptr);
    blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(0, this, &EpisodeManager::OnNextFrameRefreshLocation,
        nullptr, 0);
}

// 001b1f14
void EpisodeManager::ReprocessLocation()
{
    RefreshMovePoints();
    m_pSceneObjects->RemoveAll();
    u32 unknown = m_save.players[0].episodes[0].unknown2EB4C;
    CreateCommandList(m_pCurrentLocationData, m_pSceneObjects, unknown);
    ProcessCommandList(m_pSceneObjects, unknown);
    m_pSceneObjects->RemoveAll();
    RefreshLocation();
}

// 001b26d0
void EpisodeManager::KillNPCPets()
{
    if (m_pNPCPet != nullptr) {
        delete m_pNPCPet;
        m_pNPCPet = nullptr;
    }
}

// 001b4858
void EpisodeManager::OnSceneDestroyed(blEvent* event)
{
    m_pCurrentScene->RemoveEventCallback(1, this, &EpisodeManager::OnSceneDestroyed);
    m_pCurrentScene = nullptr;
}

// 001b48a8: the saved inventory for a manifest. a new one takes a free slot or replaces the one with the oldest
// time, never the premium store or the player's own.
Inventory::SInventoryStateSerialize* EpisodeManager::GetInventoryData(u32 name)
{
    Inventory::SInventoryStateSerialize* found = nullptr;
    for (u32 i = 0; i < m_save.unknown31D78; i++) {
        if (m_save.inventories[i].name == name)
            found = &m_save.inventories[i];
    }
    if (found != nullptr)
        return found;
    if (m_save.unknown31D78 >= 14) {
        u32 slot = 0;
        while (m_save.inventories[slot].name == BlHash("premium1.zlmm") ||
               m_save.inventories[slot].name ==
                   static_cast<u32>(blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->nameHash))
            slot++;
        u32 oldest = m_save.inventories[slot].time;
        for (u32 i = slot; i < m_save.unknown31D78; i++) {
            if (m_save.inventories[i].time < oldest &&
                !(m_save.inventories[i].name == BlHash("premium1.zlmm") ||
                    m_save.inventories[i].name == static_cast<u32>(
                        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSaveData()->nameHash))) {
                slot = i;
                oldest = m_save.inventories[i].time;
            }
        }
        BlMemZero(&m_save.inventories[slot], sizeof(Inventory::SInventoryStateSerialize));
        m_save.inventories[slot].name = name;
        return &m_save.inventories[slot];
    }
    m_save.inventories[m_save.unknown31D78].name = name;
    return &m_save.inventories[m_save.unknown31D78++];
}

// 001b4b04
void EpisodeManager::EnterDay()
{
    SetLabel(BlHash("day"), 1);
    SetLabel(BlHash("night"), 0);
    m_pCurrentScene->HideBl2DSprite(BlHash("night"));
    m_pCurrentScene->ShowBl2DSprite(BlHash("day"), 0);
    m_pCurrentScene->SetColour(0xffffffff, 0xffffffff);
    m_unknown71714 = 0xffffffff;
}

// 001b4be0: the map's .zfdn file lists the night sprites to show, then the ones to hide. the buffer is never
// destroyed, as in the original.
void EpisodeManager::EnterNight(const char* mapName)
{
    SetLabel(BlHash("night"), 1);
    SetLabel(BlHash("day"), 0);
    m_pCurrentScene->SetColour(0xff8a7c51, BlHash("night"));
    m_pCurrentScene->ShowBl2DSprite(BlHash("night"), 0);
    m_pCurrentScene->HideBl2DSprite(BlHash("day"));
    m_unknown71714 = 0xff8a7c51;
    void* buffer = BlMutableBuffer_Create(4, nullptr);
    char path[0x204];
    size_t length = strlen(mapName);
    strncpy(path, mapName, length - 5);
    path[length - 5] = 0;
    strcat(path, ".zfdn");
    blErrorCode error = BlResourceMgr_LoadBlFile(path, 0x4e44465a, 0x14, buffer, nullptr);
    if (error != kBlErrorSuccess) {
        BlDebug_PushError(error, __FILE__, __LINE__, false);
        return;
    }
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    u32 index = 1;
    u32 i;
    for (i = 1; i <= data[0]; i++) {
        m_pCurrentScene->ShowBl2DSprite(data[i], 0);
        m_pCurrentScene->ColourBl2DSprite(data[i], 0xffffffff);
        index++;
    }
    i = index;
    while (++i <= data[index] + index)
        m_pCurrentScene->HideBl2DSprite(data[i]);
}

// 001b3ce8: true when no restock time is set or a day boundary (since the first launch) has passed.
bool EpisodeManager::PremiumRequiresRefresh()
{
    if (BlFloatEqu(static_cast<f32>(GetPremiumMerchantRestockTime()), 0.0f, 0.1f))
        return true;
    u32 firstLaunch = GetFirstLaunchTime();
    u32 now = static_cast<u32>(BlSecondsSinceReferenceDate(0));
    u32 restock = static_cast<u32>(GetPremiumMerchantRestockTime());
    int today = (now - firstLaunch) / 86400;
    int restockDay = (restock - firstLaunch) / 86400;
    return restockDay < today;
}

// 001b3da4
void EpisodeManager::SetPremiumMerchantRestockTime(f64 time)
{
    for (u32 i = 0; i < m_save.unknown31D78; i++) {
        if (m_save.inventories[i].name == BlHash("premium1.zfmm"))
            m_save.inventories[i].time = static_cast<u32>(time);
    }
}

// 001b3e30
f64 EpisodeManager::GetPremiumMerchantRestockTime()
{
    for (u32 i = 0; i < m_save.unknown31D78; i++) {
        if (m_save.inventories[i].name == BlHash("premium1.zfmm"))
            return m_save.inventories[i].time;
    }
    return 0.0;
}

// 001b3ec8: the first character marker of the current scene that has no sprite object, 0 when all are used.
static u32 L_GetFreeCharacterMarker()
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    char name[0x80];
    for (u32 i = 1; i <= 8; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "character%u_marker", i);
        if (blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(scene->GetUniqueID(), BlHash(name)) ==
            nullptr)
            return BlHash(name);
    }
    return 0;
}

// 001b3f8c
void EpisodeManager::EstablishSafeZone()
{
    m_safeZoneEstablished = 1;
    GetActiveEpisodeSaveData()->safeZone = m_currentLocation;
}

// 001ba6ec
void EpisodeManager::PostSave()
{
    if (m_pQuests != nullptr)
        m_pQuests->CleanBuffers();
}

// 001bc868: the next regen times come from the config table.
void EpisodeManager::AfterEpisodeClear()
{
    m_firstTimeLaunch = 0;
    if (m_pPlayer != nullptr)
        m_pPlayer->SetRegenTimesAfterClear(m_regenTime1, m_regenTime2);
    m_regenTime2 = m_configTable.values[0x19]; // 0x83520
    m_regenTime1 = m_regenTime2;
}

// 001bcd78
void EpisodeManager::EndEpisodeFadeComplete(blEvent* event)
{
    blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(250, blSingleton<EpisodeManager>::Instance(),
        &EpisodeManager::EpisodeEnded, nullptr, 0);
}

// 001bcdd4
void EpisodeManager::EpisodeEnded(blEvent* event)
{
    // the attribute read is thrown away.
    blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(ICharacter::kAttributeHealth);
    u32 episode = GetActiveEpisodeSaveData()->episode;
    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("complete_episode1") + episode);
    blSingleton<blStateManager>::Instance()->ChangeState(blSingleton<SummaryStateNew>::Instance());
}

// 001bce5c
void EpisodeManager::OnPlayerWoundHealed(blEvent* event)
{
    if (m_unknown719a4 == 0 && m_inBetweenScenes == 0 && m_pCurrentScene != nullptr)
        m_pCurrentScene->SetMaterial(kZAMF_DefaultMaterial);
}

// 001c3188
SEpisodeSaveData* EpisodeManager::GetActiveEpisodeSaveData()
{
    return &m_pPlayer->GetSaveData()->episodes[0];
}

// 001c32b8
int EpisodeManager::IsLocationOutside(u32 location)
{
    SEpisodeMapData* map = blSingleton<EpisodeManager>::Instance()->GetEpisodeMapData();
    for (u32 i = 0; i < map->count; i++) {
        if (map->locations[i].location == location && map->locations[i].inside == 0)
            return 1;
    }
    return 0;
}

// 001c3880: gold is capped below 100000.
blErrorCode EpisodeManager::AddGold(u32 amount)
{
    if (m_save.gold + amount >= 100000)
        return kBlErrorBadOperation;
    m_save.gold += amount;
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (hud != nullptr)
        hud->Refresh();
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    blSingleton<AchievementManager>::Instance()->SetFlag(BlHash("collect_skulls"), m_save.gold);
    return kBlErrorSuccess;
}

// 001c392c: refreshes the hud without a null check, as in the original.
blErrorCode EpisodeManager::RemGold(u32 amount)
{
    if (m_save.gold < amount)
        return kBlErrorBadOperation;
    m_save.gold -= amount;
    static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    return kBlErrorSuccess;
}

// 001c399c
u32* EpisodeManager::GetCurrentGold()
{
    return &m_save.gold;
}

// 001c39ac
bool EpisodeManager::HasGold(u32 amount)
{
    return amount <= m_save.gold;
}

// 001c39cc
char** EpisodeManager::GetLocationNamePtr()
{
    return &m_pLocationName;
}

// 001c39e0
char** EpisodeManager::GetLocationSubtextPtr()
{
    return &m_pLocationSubtext;
}

namespace bloo {
// 001c3ef4: an empty requirement is always met, otherwise the label must be active.
int MeetsEdgeReq(u32 req)
{
    if (req == 0 || BlHash("") == req)
        return 1;
    if (blSingleton<EpisodeManager>::Instance()->IsLabelActive(req) == 0)
        return 0;
    return 1;
}
} // namespace bloo

// 001c3f50
void EpisodeManager::LockUpdate()
{
    blSingleton<blNetworkManager>::Instance()->LockUpdateMutex();
}

// 001c3f60
void EpisodeManager::UnlockUpdate()
{
    blSingleton<blNetworkManager>::Instance()->UnlockUpdateMutex();
}

// 001c46cc: the episode id for a name hash, 0 when none matches.
u32 EpisodeManager::FindEpisodeIndexByEpisodeName(u32 name)
{
    for (u32 i = 0; i < m_pEpisodes->GetNumItems(); i++) {
        if (BlHash((*m_pEpisodes)[i].name) == name)
            return (*m_pEpisodes)[i].id;
    }
    return 0;
}

// 001c4890: keeps the running episode while an event episode is played.
void EpisodeManager::ShelfCurrentEpisodeSaveData()
{
    BlMemCpy(&m_save.shelvedEpisode, &m_save.players[0].episodes[0], sizeof(SEpisodeSaveData));
}

// 001c48d4
bool EpisodeManager::RestoreShelvedEpisodeSaveData()
{
    if (BlStrLen(m_save.shelvedEpisode.location) == 0)
        return false;
    BlMemCpy(&m_save.players[0].episodes[0], &m_save.shelvedEpisode, sizeof(SEpisodeSaveData));
    m_pLabels->RemoveAll();
    m_pVariables->RemoveAll();
    LoadEpData();
    GetPlayerData()->episode = m_save.players[0].episodes[0].episode;
    BlMemZero(&m_save.shelvedEpisode, sizeof(SEpisodeSaveData));
    return true;
}

// 001c49a8
bool EpisodeManager::IsInEvent()
{
    return BlStrLen(m_save.shelvedEpisode.location) != 0;
}

// 001c49d8: packs up to the player's current episode download first.
int EpisodeManager::ShouldStartDownloadingPack(void* context, u32 pack)
{
    if (blSingleton<EpisodeManager>::Exists() != true)
        return 0;
    SPlayerSaveData* player = blSingleton<EpisodeManager>::Instance()->GetPlayerData();
    if (player == nullptr)
        return 0;
    if (player->episode == 0xffffffff)
        return 0;
    if (player->episode < pack)
        return 0;
    return 1;
}

// 001bf378
void EpisodeManager::HideTodoHud()
{
    m_pQuests->HideHud();
}

// 001bf394
void EpisodeManager::ShowTodoHud()
{
    m_pQuests->ShowHud();
}

// 001c0ce4
void EpisodeManager::OnItemTouched(blEvent* event)
{
}

// 001c0cf0
void EpisodeManager::EntityKilled(u32 entity)
{
    m_pQuests->EntityKilled(entity);
}

// 001c0d10
void EpisodeManager::EnteredLocation(u32 location)
{
    m_pQuests->EnteredLocation(location);
}

// 001c0d30
void EpisodeManager::EntityScavenged(u32 entity)
{
    m_pQuests->EntityScavenged(entity);
    m_pQuests->EntityFetched(entity);
}

// 001c2268
void EpisodeManager::OnNextFrameRefreshNPCs()
{
    m_refreshNPCsNextFrame = 1;
}

// 001c2bd8
blSceneObject* EpisodeManager::GetLootObject(u32 id)
{
    if (!m_pLootObjects->ItemExists(id))
        return nullptr;
    return (*m_pLootObjects->GetItem(id))->GetSceneObject();
}

// 001aebe8
void EpisodeManager::HandleV1ConflictingSaveData(blSerializationEvent* event)
{
    if (event != nullptr && event->m_pSection != nullptr && event->m_pSection->value2 == 1)
        blSingleton<blPopup>::Instance()->ShowOKPopup("Oops, sorry!",
            "You're game data is out of date, we weren't able to load it.");
}

// copies one member of an old save into the new layout and moves both cursors on.
#define COPY_SAVE_MEMBER(dst, src, size, dstSize) \
    do { \
        BlMemCpy(dst, src, size); \
        dst += (dstSize); \
        src += (size); \
    } while (0)

// 001aec88: version 2 saves (0x3f638) to version 4 (0x70718). the new layout's size check fails (the copied
// members add up to 0x7070c), so nothing is converted, as in the original.
void EpisodeManager::HandleV2ConflictingSaveData(blSerializationEvent* event)
{
    if (event == nullptr || event->m_pSection == nullptr)
        return;
    if (event->m_pSection->value2 != 2)
        return;
    if (event->m_pSection->size != 0x3f638) {
        printf("SERIALIZATION ERROR 4: We missed something important in our versioning");
        printf("Size of OLD %lu\n", 0x3f638ul);
        printf("Size of NEW %u\n", event->m_pSection->size);
        return;
    }
    u8 oldData[0x3f638];
    u8 newData[0x70718];
    BlMemCpy(oldData, event->m_pSection->data, sizeof(oldData));
    BlMemZero(newData, sizeof(newData));
    u8* dst = newData;
    const u8* src = oldData;
    COPY_SAVE_MEMBER(dst, src, 0x2fbd4, 0x2fbd4);
    COPY_SAVE_MEMBER(dst, src, 0x400, 0x1000);
    COPY_SAVE_MEMBER(dst, src, 0x400, 0x1000);
    COPY_SAVE_MEMBER(dst, src, 0xf258, 0xf258);
    dst += 0x2f8e0;
    if (dst != newData + sizeof(newData) || src != oldData + sizeof(oldData))
        return;
    BlMemCpy(event->m_pUserData, newData, sizeof(newData));
    event->m_pSection->value2 = 4;
    event->m_pSection->size = sizeof(newData);
    m_resetNPCCustomizations = 1;
}

// a version 3 save's player data, ARM size 0x30440.
struct SPlayerSaveDataV2 {
    u8 data[0x30440];
};

// a version 4 save's player data, ARM size 0x31c40.
struct SPlayerSaveDataV3 {
    u8 data[0x31c40];
};

// a version 4 and older save's inventory item, ARM size 0x44: SInventoryItem without its last word.
struct SInventoryItemV1 {
    u32 unknown0; // 0x0
    u32 unknown4; // 0x4
    u32 unknown8; // 0x8
    u32 unknownC; // 0xc
    u32 unknown10; // 0x10
    u32 unknown14; // 0x14
    u32 unknown18; // 0x18
    u32 unknown1C; // 0x1c
    u32 unknown20; // 0x20
    u8 unknown24[0x20]; // 0x24
};

// a version 4 and older saved inventory, ARM size 0x1118.
struct SInventoryStateSerializeV1 {
    u8 header[0x18]; // 0x0
    blGuardedArray<SInventoryItemV1, 64> items; // 0x18
};
static_assert(sizeof(SInventoryStateSerializeV1) == 0x1118, "SInventoryStateSerializeV1 size");

// 001aee90: version 3 saves (0x6ef18) to version 4 (0x70718): two 0x400 arrays of the player save grow to 0x1000.
// a version 3 section that still says the version 2 size is taken as the version 3 size.
void EpisodeManager::HandleV3ConflictingSaveData(blSerializationEvent* event)
{
    if (event == nullptr || event->m_pSection == nullptr)
        return;
    if (event->m_pSection->value2 != 3)
        return;
    if (event->m_pSection->size == 0x3f638)
        event->m_pSection->size = 0x6ef18;
    static u8 oldData[0x6ef18];
    static u8 newData[0x70718];
    BlMemZero(oldData, sizeof(oldData));
    if (event->m_pSection->size != sizeof(oldData)) {
        printf("SERIALIZATION ERROR 7: We missed something important in our versioning");
        printf("Size of OLD %lu\n", 0x6ef18ul);
        printf("Size of NEW %u\n", event->m_pSection->size);
        return;
    }
    BlMemCpy(oldData, event->m_pSection->data, sizeof(oldData));
    BlMemZero(newData, sizeof(newData));
    u8* dst = newData;
    const u8* src = oldData;
    blGuardedArray<SPlayerSaveDataV2, 1>& players = *reinterpret_cast<blGuardedArray<SPlayerSaveDataV2, 1>*>(oldData + 0x98);
    COPY_SAVE_MEMBER(dst, src, 0x98, 0x98);
    u32 size = players[0].data + 0x2fb44 - reinterpret_cast<u8*>(&players);
    COPY_SAVE_MEMBER(dst, src, size, size);
    COPY_SAVE_MEMBER(dst, src, 0x400, 0x1000);
    COPY_SAVE_MEMBER(dst, src, 0x400, 0x1000);
    size = oldData + 0x304d8 - (players[0].data + 0x30344);
    COPY_SAVE_MEMBER(dst, src, size, size);
    COPY_SAVE_MEMBER(dst, src, 0x3ea40, 0x3ea40);
    if (dst != newData + sizeof(newData) || src != oldData + sizeof(oldData))
        return;
    event->m_pSection->value2 = 4;
    event->m_pSection->size = sizeof(newData);
    BlMemCpy(event->m_pUserData, newData, sizeof(newData));
}

// 001af128: version 4 saves (0x70718) to version 5 (0x707b8). when the loaded save has uuid set the
// conversion starts from it instead of the section.
void EpisodeManager::HandleV4ConflictingSaveData(blSerializationEvent* event)
{
    if (event == nullptr || event->m_pSection == nullptr)
        return;
    if (event->m_pSection->value2 != 4)
        return;
    static u8 oldData[0x70718];
    static u8 newData[0x707b8];
    BlMemZero(oldData, sizeof(oldData));
    if (event->m_pSection->size != sizeof(oldData)) {
        printf("SERIALIZATION ERROR 10: We missed something important in our versioning");
        printf("Size of OLD %lu\n", 0x70718ul);
        printf("Size of NEW %u\n", event->m_pSection->size);
        return;
    }
    if (static_cast<SSaveData*>(event->m_pUserData)->unknown94 != 0)
        BlMemCpy(oldData, event->m_pUserData, sizeof(oldData));
    else
        BlMemCpy(oldData, event->m_pSection->data, sizeof(oldData));
    BlMemZero(newData, sizeof(newData));
    u8* dst = newData;
    const u8* src = oldData;
    blGuardedArray<SPlayerSaveDataV3, 1>& players = *reinterpret_cast<blGuardedArray<SPlayerSaveDataV3, 1>*>(oldData + 0x98);
    COPY_SAVE_MEMBER(dst, src, 0x98, 0x98);
    u32 size = players[0].data + 0x2fb44 - reinterpret_cast<u8*>(&players);
    COPY_SAVE_MEMBER(dst, src, size, size);
    size = players[0].data + 0x31b74 - (players[0].data + 0x2fb44);
    COPY_SAVE_MEMBER(dst, src, size, size);
    COPY_SAVE_MEMBER(dst, src, 0xc0, 0x120);
    size = oldData + 0x31cd8 - (players[0].data + 0x31c34);
    COPY_SAVE_MEMBER(dst, src, size, size);
    BlMemZero(dst, 0x40);
    dst += 0x40;
    COPY_SAVE_MEMBER(dst, src, 0x3ea40, 0x3ea40);
    if (dst != newData + sizeof(newData) || src != oldData + sizeof(oldData))
        return;
    BlMemCpy(event->m_pUserData, newData, sizeof(newData));
    event->m_pSection->size = sizeof(newData);
    event->m_pSection->value2 = 5;
}

// 001af400: version 5 saves (0x707b8) to version 6 (0x715b8): each saved inventory item gains a word.
void EpisodeManager::HandleV5ConflictingSaveData(blSerializationEvent* event)
{
    if (event == nullptr || event->m_pSection == nullptr)
        return;
    if (event->m_pSection->value2 != 5)
        return;
    static u8 oldData[0x707b8];
    static u8 newData[0x715b8];
    BlMemZero(oldData, sizeof(oldData));
    if (event->m_pSection->size != sizeof(oldData)) {
        printf("SERIALIZATION ERROR 13 : We missed something important in our versioning");
        printf("Size of OLD %lu\n", 0x707b8ul);
        printf("Size of NEW %u\n", event->m_pSection->size);
        return;
    }
    if (static_cast<SSaveData*>(event->m_pUserData)->unknown94 != 0)
        BlMemCpy(oldData, event->m_pUserData, sizeof(oldData));
    else
        BlMemCpy(oldData, event->m_pSection->data, sizeof(oldData));
    BlMemZero(newData, sizeof(newData));
    u8* dst = newData;
    const u8* src = oldData;
    COPY_SAVE_MEMBER(dst, src, 0x31d7c, 0x31d7c);
    Inventory::SInventoryStateSerialize* newInventory = reinterpret_cast<Inventory::SInventoryStateSerialize*>(dst);
    SInventoryStateSerializeV1* oldInventory = reinterpret_cast<SInventoryStateSerializeV1*>(const_cast<u8*>(src));
    for (u32 i = 0; i < 14; i++) {
        BlMemCpy(newInventory, oldInventory, 0x18);
        for (u32 j = 0; j < 64; j++) {
            Inventory::SInventoryItem& item = newInventory->items[j];
            SInventoryItemV1& old = oldInventory->items[j];
            // pObject is left zero and unknown14 is copied twice, as in the original.
            item.id = old.unknown4;
            item.count = old.unknown8;
            item.ammo = old.unknownC;
            BlMemCpy(&item.durability, &old.unknown10, 4);
            item.unknown14 = old.unknown14;
            item.unknown18 = old.unknown18;
            item.unknown20 = old.unknown20;
            item.unknown1C = old.unknown1C;
            item.unknown14 = old.unknown14;
            BlMemZero(item.unknown24, 0x24);
            u32 size;
            if (j == 63)
                size = reinterpret_cast<u8*>(oldInventory) + sizeof(SInventoryStateSerializeV1) - old.unknown24;
            else
                size = reinterpret_cast<u8*>(&oldInventory->items[j + 1]) - old.unknown24;
            BlMemCpy(item.unknown24, old.unknown24, size);
        }
        newInventory = reinterpret_cast<Inventory::SInventoryStateSerialize*>(
            reinterpret_cast<u8*>(newInventory) + sizeof(Inventory::SInventoryStateSerialize));
        oldInventory = reinterpret_cast<SInventoryStateSerializeV1*>(
            reinterpret_cast<u8*>(oldInventory) + sizeof(SInventoryStateSerializeV1));
    }
    dst = reinterpret_cast<u8*>(newInventory);
    src = reinterpret_cast<const u8*>(oldInventory);
    COPY_SAVE_MEMBER(dst, src, 0x2faec, 0x2faec);
    if (dst != newData + sizeof(newData) || src != oldData + sizeof(oldData))
        return;
    BlMemCpy(event->m_pUserData, newData, sizeof(newData));
    event->m_pSection->size = sizeof(newData);
    event->m_pSection->value2 = 6;
}

// 001af88c: version 6 saves (0x715b8) to version 7 (0x715c8): the mission theme words are added at the end.
void EpisodeManager::HandleV6ConflictingSaveData(blSerializationEvent* event)
{
    if (event == nullptr || event->m_pSection == nullptr)
        return;
    if (event->m_pSection->value2 != 6)
        return;
    static u8 oldData[0x715b8];
    static u8 newData[0x715c8];
    BlMemZero(oldData, sizeof(oldData));
    if (event->m_pSection->size != sizeof(oldData)) {
        printf("SERIALIZATION ERROR 16: We missed something important in our versioning");
        printf("Size of OLD %lu\n", 0x715b8ul);
        printf("Size of NEW %u\n", event->m_pSection->size);
        return;
    }
    if (static_cast<SSaveData*>(event->m_pUserData)->unknown94 != 0)
        BlMemCpy(oldData, event->m_pUserData, sizeof(oldData));
    else
        BlMemCpy(oldData, event->m_pSection->data, sizeof(oldData));
    BlMemZero(newData, sizeof(newData));
    u8* dst = newData;
    const u8* src = oldData;
    COPY_SAVE_MEMBER(dst, src, 0x715b8, 0x715b8);
    dst += 0x10;
    if (dst != newData + sizeof(newData) || src != oldData + sizeof(oldData))
        return;
    BlMemCpy(event->m_pUserData, newData, sizeof(newData));
    event->m_pSection->size = sizeof(newData);
    event->m_pSection->value2 = 7;
}

// 001afa2c
void EpisodeManager::OnConflictingSaveData(blEvent* event)
{
    HandleV1ConflictingSaveData(static_cast<blSerializationEvent*>(event));
    HandleV2ConflictingSaveData(static_cast<blSerializationEvent*>(event));
    HandleV3ConflictingSaveData(static_cast<blSerializationEvent*>(event));
    HandleV4ConflictingSaveData(static_cast<blSerializationEvent*>(event));
    HandleV5ConflictingSaveData(static_cast<blSerializationEvent*>(event));
    HandleV6ConflictingSaveData(static_cast<blSerializationEvent*>(event));
}

// 001b1fa0
void EpisodeManager::CleanPreviousLocation()
{
    RefreshMovePoints();
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    blObjectManager::LevelObjectPool* pool = blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Basic);
    blLevelObject* object = nullptr;
    while (pool->IterationHasNext(object)) {
        object = pool->IterationNext(object);
        if (object != nullptr) {
            blSingleton<blEffectManager>::Instance()->RemoveButton(object->GetSceneObject(), BlHash("ambient"));
            blSingleton<blEffectManager>::Instance()->RemoveButton(object->GetSceneObject(),
                BlHash("inactive ambient"));
        }
    }
    if (hud != nullptr) {
        hud->Disable(4, 1);
        hud->Disable(5, 1);
    }
    blSingleton<zfCombatController>::Instance()->Disable();
    m_unknown719a4 = 1;
    blSingleton<ZFTaskManager>::Instance()->ResetTaskUI();
    SafeHouse* safeHouse = GetSafeHouse(m_currentLocation);
    if (safeHouse != nullptr)
        safeHouse->Leave();
    m_pLootObjects->RemoveAll();
    blSceneObject* root = IGame::GetGrandParent();
    if (m_pCurrentScene != nullptr) {
        root->GetNode()->RemoveChild(m_pCurrentScene);
        blSingleton<blObjectManager>::Instance()->RecycleAllObjects();
        if (m_pCurrentScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pCurrentScene);
            m_pCurrentScene = nullptr;
        }
    }
    // IGame::SetWorldObject (001aac18, inline) is not declared yet.
    IGame::s_pWorldObject = nullptr;
    m_movePointSwapCount = 0;
    m_unknown719a4 = 0;
}

// 001bcb64
void EpisodeManager::ClearEpisode(SEpisodeSaveData* episode)
{
    if (episode == nullptr)
        return;
    m_episodeCompleted = 1;
    episode->safeHouseCount = 0;
    episode->firstTime = 1;
    episode->episode = 0;
    episode->locationCount = 0;
    episode->questHash = 0;
    episode->lastSafeHouse = 0;
    episode->unknown2EB40 = 0;
    episode->unknown2EB4C = 0;
    episode->unknown2EB50 = 1;
    episode->enemiesLocked = 0;
    BlMemZero(episode->unknown8, 0x80);
    BlMemZero(&episode->labels, 0x100);
    BlMemZero(&episode->variables, 0x800);
    BlMemZero(&episode->tutorialArrows, 0x28);
    for (u32 i = 0; i < 16; i++) {
        SafeHouse::SSaveData& safeHouse = episode->safeHouses[i];
        safeHouse.unknown24 = 1;
        safeHouse.unknown8 = 0;
        safeHouse.unknown4 = 0;
    }
    for (u32 i = 0; i < 82; i++) {
        SLocationSaveData& location = episode->locations[i];
        location.location = 0;
        location.spawnCount = 0;
        location.unknown788 = 0;
        for (u32 j = 0; j < 8; j++) {
            SSpawnSaveData& spawn = location.spawns[j];
            spawn.unknown14 = 1;
            spawn.unknown10 = 0;
            spawn.unknownC = 0xffffffff;
            spawn.unknown8 = 0;
            spawn.regenTime = 0;
            spawn.unknown4 = 0;
            spawn.unknown1C = 20;
            spawn.unknown20 = 1;
            spawn.enemy = 0;
        }
        for (u32 j = 0; j < 12; j++) {
            SLootItemSaveData& loot = location.loot[j];
            loot.unknown0 = 0;
            loot.unknown4 = 0;
            loot.unknown8 = 0;
        }
    }
}

// 001b7bf0: replaces the queued move point objects with new ones and empties the queue.
void EpisodeManager::RefreshMovePoints()
{
    int found = 0;
    u32 resource = 0;
    for (u32 i = 0; i < m_movePointSwapCount; i++) {
        blLevelObject* old = *m_pMovePointObjects->GetItem(m_movePointSwaps[i].location);
        if (old == nullptr)
            continue;
        found = 0;
        resource = m_movePointSwaps[i].resource;
        if (resource == 0)
            continue;
        SMovePointData* point = nullptr;
        u32 key = 0;
        while (m_pMovePoints->IterationHasNext(point)) {
            point = m_pMovePoints->IterationNext(point, &key);
            if (BlHash(point->location) == m_movePointSwaps[i].location) {
                found = 1;
                break;
            }
        }
        if (found == 0)
            continue;
        blEffectManager* effects = blSingleton<blEffectManager>::Instance();
        blLevelObject* object = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Basic, resource,
            kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
        if (object == nullptr)
            continue;
        blSceneObject* scene = object->GetSceneObject();
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, point->sprite,
            nullptr);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, point->sprite,
            object->GetSceneObject());
        scene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
        // blLevelObject::SetUID (001aaba8, inline) is not declared yet.
        object->m_uid = old->GetUID();
        effects->RemoveButton(old->GetSceneObject(), BlHash("ambient"));
        effects->RemoveButton(old->GetSceneObject(), BlHash("inactive ambient"));
        effects->MakeButton<EpisodeManager>(scene, BlHash("ambient"), BlHash("down state"), this,
            &EpisodeManager::OnTouchMovePoint, scene->GetUniqueID(),
            reinterpret_cast<void*>(static_cast<uintptr_t>(key)), 0, 0, blEffectManager::kDefaultButtonSound);
        effects->MakeButton<EpisodeManager>(scene, BlHash("inactive ambient"), BlHash("inactive ambient"), this,
            &EpisodeManager::OnTouchMovePoint, scene->GetUniqueID() + 1,
            reinterpret_cast<void*>(static_cast<uintptr_t>(key)), 0, 0, blEffectManager::kDefaultButtonSound);
        effects->DisableButton(scene, BlHash("inactive ambient"), 0);
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
        old->Recycle();
        m_pMovePointObjects->SetItem(m_movePointSwaps[i].location, object);
        CheckTutorialArrow(object);
    }
    m_movePointSwapCount = 0;
}

// 001b4e44: builds the scene objects of the location's active labels. the marker hashes in use go into
// m_pUnknown71704 (the player's marker first); errors only print into a local buffer.
void EpisodeManager::CreateCommandList(const zamf::SLocation* location, blHashTable<zamf::SSceneObjectInfo, 4>* commands,
    u32 unknown)
{
    m_pUnknown71704->RemoveAll();
    blHashTable<u32, 4>* timers = new blHashTable<u32, 4>(10);
    if (unknown != 0)
        m_pUnknown71704->SetItem(unknown, unknown);
    zamf::SSceneObjectInfo info = {};
    for (u32 i = 0; i < location->labelCount; i++) {
        char text[0x80];
        BlMemZero(text, 0x80);
        if (!IsLabelActive(BlHash(location->labels[i].label)))
            continue;
        for (u32 j = 0; j < location->labels[i].commandCount; j++) {
            zamf::SLocationCommand command = location->labels[i].commands[j];
            u32 hash = BlHash(command.name);
            switch (command.command) {
            case 4:
                SetLabel(BlHash(location->labels[i].label), 0);
                if (BlHash(command.name) != BlHash(""))
                    SetLabel(BlHash(command.name), 1);
                break;
            case 1: {
                if (m_pUnknown7170c->ItemExists(hash) && *m_pUnknown7170c->GetItem(hash) != nullptr)
                    break;
                if (commands->ItemExists(hash)) {
                    info = *commands->GetItem(BlHash(command.name));
                    if (info.type == 1)
                        break;
                    BlStrPrintf(__FILE__, 0xe5c, text, 0x80, "Trying add an item that already exists: %s",
                        command.name);
                }
                info.name = command.name;
                info.type = command.objectType;
                info.marker = command.marker;
                u32 marker = BlHash(info.marker);
                if (m_pUnknown71704->ItemExists(marker) && command.objectType != 2 && command.objectType != 0x13) {
                    if (marker == unknown)
                        BlStrPrintf(__FILE__, 0xe6d, text, 0x80,
                            "Trying to add an item (%s) to where the player is already registered (%s) because of a "
                            "move point",
                            command.name, command.marker);
                    else
                        BlStrPrintf(__FILE__, 0xe71, text, 0x80,
                            "Trying to add more than one object to the same marker! %s on %s", command.name,
                            command.marker);
                    break;
                }
                m_pUnknown71704->SetItem(marker, marker);
                info.timer = command.timer;
                for (u32 k = 0; k < 4; k++)
                    info.values[k] = command.values[k];
                commands->SetItem(BlHash(info.name), info);
                break;
            }
            case 2:
                if (m_pUnknown7170c->ItemExists(hash)) {
                    if (*m_pUnknown7170c->GetItem(hash) != nullptr) {
                        (*m_pUnknown7170c->GetItem(hash))->Recycle();
                        blLevelObject* none = nullptr;
                        m_pUnknown7170c->SetItem(hash, none);
                    }
                    if (m_pMovePoints->ItemExists(hash))
                        m_pMovePoints->RemoveItem(hash);
                }
                if (commands->ItemExists(BlHash(command.name))) {
                    info = *commands->GetItem(BlHash(command.name));
                    if (info.marker != nullptr) {
                        u32 marker = BlHash(info.marker);
                        if (m_pUnknown71704->ItemExists(marker))
                            m_pUnknown71704->RemoveItem(marker);
                    }
                }
                info.name = command.name;
                info.type = 1;
                commands->SetItem(BlHash(info.name), info);
                break;
            case 3: {
                if (command.objectType == 0xc) {
                    // a timer per location and value: its persistent delays are cleared and the next id kept.
                    char key[0x100];
                    BlStrPrintf(__FILE__, 0xeb0, key, 0x100, "%s-%s-0", GetActiveEpisodeSaveData()->location,
                        command.timer);
                    u32 keyHash = BlHash(key);
                    if (!timers->ItemExists(keyHash))
                        timers->SetItem(keyHash, keyHash);
                    u32 id = *timers->GetItem(keyHash);
                    while (blSingleton<blTimer>::Instance()->HasPersistentDelay(id)) {
                        blSingleton<blTimer>::Instance()->RemoveDelay(id);
                        blSingleton<blTimer>::Instance()->ClearPersistentDelay(id);
                    }
                    u32 next = id + 1;
                    timers->SetItem(keyHash, next);
                } else {
                    BlStrPrintf(__FILE__, 0xec2, text, 0x80, "Unknown object type: %s", command.name);
                }
                if (commands->ItemExists(hash))
                    info = *commands->GetItem(BlHash(command.name));
                info.name = command.name;
                info.type = command.objectType;
                info.marker = command.marker;
                u32 marker = BlHash(info.marker);
                if (m_pUnknown71704->ItemExists(marker) && command.objectType != 2 && command.objectType != 0x13) {
                    if (marker == unknown)
                        BlStrPrintf(__FILE__, 0xed7, text, 0x80,
                            "D_ Trying to add an item (%s) to where the player is already registered (%s) because of "
                            "a move point",
                            command.name, command.marker);
                    else
                        BlStrPrintf(__FILE__, 0xedc, text, 0x80,
                            "D_ Trying to add more than one object to the same marker! %s on %s", command.name,
                            command.marker);
                    break;
                }
                m_pUnknown71704->SetItem(marker, marker);
                info.timer = command.timer;
                for (u32 k = 0; k < 4; k++)
                    info.values[k] = command.values[k];
                commands->SetItem(BlHash(info.name), info);
                break;
            }
            default:
                break;
            }
        }
    }
    timers->RemoveAll();
    if (timers != nullptr) {
        delete timers;
        timers = nullptr;
    }
    m_pUnknown71704->RemoveAll();
}

// 001b5938: places the location's scene objects by type (players, friends, NPCs, enemies, move points, loot,
// scripts, safe house stations) and records each in m_pUnknown7170c by name. marker is the player's start marker,
// set by the player start command when still 0.
void EpisodeManager::ProcessCommandList(blHashTable<zamf::SSceneObjectInfo, 4>* commands, u32& marker)
{
    zamf::SSceneObjectInfo* info = nullptr;
    blLevelObject* object = nullptr;
    // the scene's transform with its translation moved to the top left corner.
    blMat2x3 transform = m_pCurrentScene->GetTransform();
    f32 width = m_pCurrentScene->GetRealWidth() * m_pCurrentScene->GetScaleX();
    f32 height = m_pCurrentScene->GetRealHeight() * m_pCurrentScene->GetScaleY();
    if (transform.a < 0.0f)
        width = -width;
    if (transform.d < 0.0f)
        height = -height;
    transform.tx -= width / 2.0f;
    transform.ty -= height / 2.0f;
    m_pCurrentScene->UpdateAnimation(transform);
    while (commands->IterationHasNext(info)) {
        info = commands->IterationNext(info, nullptr);
        object = nullptr;
        bool record = true;
        switch (info->type) {
        case 1: {
            // a spawn removed from the location's save.
            SLocationSaveData* save = blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData();
            for (u32 i = 0; save != nullptr && i < save->spawnCount; i++) {
                if (save->spawns[i].id == (u32)BlHash(info->name)) {
                    save->spawns.RemoveAt(i);
                    save->spawnCount--;
                    i--;
                }
            }
            break;
        }
        case 2:
            // the player start.
            if (marker == 0) {
                marker = BlHash(info->marker);
                int facing = BlHash(info->timer) == BlHash("right");
                m_pPlayer->SetFacing(facing);
                CheckTutorialArrow(m_pPlayer->GetLevelObject());
            }
            break;
        case 3:
            CreateNPC(&object, info);
            break;
        case 5:
            record = CreateFriend(object, kZAMF_ObjectType_FriendOrNothing, info) != 0;
            break;
        case 6:
            if (CreateFriend(object, kZAMF_ObjectType_FriendOrNPC, info) == 0 && CreateNPC(&object, info) == 0) {
                blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ ERROR", "D_ Couldn't create an NPC or a friend!");
                record = false;
            }
            break;
        case 7: {
            // an enemy, maybe swapped for a rare spawn.
            u32 type = BlHash(info->timer);
            u32 id = BlHash(info->values[0]);
            int count = 0;
            if (info->values[1] != nullptr)
                count = atoi(info->values[1]);
            SpawnEvent spawn(0x138a, kMetatype_Zombie, id, BlHash(info->marker), nullptr);
            SpawnObject(&spawn);
            blSceneObject* scene = static_cast<blSceneObject*>(spawn.m_pSender);
            if (scene == nullptr)
                break;
            blObjComponent* component =
                static_cast<blLevelObject*>(scene->GetLevelObject())->GetComponent(kDecoratorComponent_Name);
            CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
            DEnemy* enemy = character->GetHeadDecorator()->As<DEnemy>(nullptr);
            SSpawnSaveData* save = static_cast<SSpawnSaveData*>(spawn.m_pUserData);
            DEnemy::SEnemyDefinition* definition = DEnemy::GetEnemyDefinition(type);
            u32 rare = 0;
            if (definition != nullptr && scene != nullptr &&
                BlHash(scene->GetBl2DInfo()->name) == BlHash("zombie.bl2d")) {
                rare = blSingleton<ZfRareSpawn>::Instance()->GetEnemyRareSpawn(definition, save, GetCurrentEpisode(),
                    GetCurrentLocationHash());
                if (rare != 0 && DEnemy::GetEnemyDefinition(rare) != nullptr)
                    type = rare;
            }
            *reinterpret_cast<u32*>(reinterpret_cast<u8*>(save) + 0xe4) = type;
            save->unknown1C = count;
            character->SetSpawnData(save);
            character->GetHeadDecorator()->Init();
            static_cast<blLevelObject*>(scene->GetLevelObject())->SetUID(BlHash(info->name));
            enemy->Reset();
            if (rare == 0 && info->values[2] != nullptr && BlHash(info->values[2]) != BlHash(""))
                enemy->SetName(blSingleton<blStringManager>::Instance()->GetLocalizedString(info->values[2], 0x81));
            CheckTutorialArrow(static_cast<blLevelObject*>(scene->GetLevelObject()));
            if (character->GetAttributeValue(ICharacter::kAttributeHealth) == 0)
                character->Die();
            break;
        }
        case 11: {
            // a move point to another location.
            object = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Basic, BlHash(info->timer),
                kZAMF_DefaultMaterial, kZAMF_SceneAtlas, BlHash(info->name), 0, 0);
            if (object == nullptr) {
                record = false;
                break;
            }
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene,
                BlHash(info->marker), object->GetSceneObject());
            object->GetSceneObject()->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
            blSingleton<blEffectManager>::Instance()->AddGhost(object->GetSceneObject());
            if (info->values[0] != nullptr) {
                // fields the original leaves unset stay zero here.
                SMovePointData point;
                BlMemZero(&point, sizeof(point));
                point.id = BlHash(info->name);
                if (info->values[2] != nullptr)
                    point.flipped = BlHash("right") == BlHash(info->values[2]);
                else
                    point.flipped = 1;
                if (info->values[1] != nullptr)
                    point.marker = BlHash(info->values[1]);
                point.sprite = BlHash(info->marker);
                L_BlStrCpy(point.location, info->values[0], 0x80, __FILE__, 0xff5);
                m_pMovePointObjects->SetItem(BlHash(point.location), object);
                u32 type = BlHash(info->timer);
                if (BlHash("movement_locked") == type || BlHash("movement_left_locked") == type ||
                    BlHash("movement_right_locked") == type)
                    point.locked = 1;
                else
                    point.locked = 0;
                blEffectManager* effects = blSingleton<blEffectManager>::Instance();
                blSceneObject* scene = object->GetSceneObject();
                effects->MakeButton<EpisodeManager>(scene, BlHash("ambient"), BlHash("down state"), this,
                    &EpisodeManager::OnTouchMovePoint, scene->GetUniqueID(),
                    reinterpret_cast<void*>(static_cast<uintptr_t>(point.id)), 0, 0,
                    blEffectManager::kDefaultButtonSound);
                effects->MakeButton<EpisodeManager>(scene, BlHash("inactive ambient"), BlHash("inactive ambient"),
                    this, &EpisodeManager::OnTouchMovePoint, scene->GetUniqueID() + 1,
                    reinterpret_cast<void*>(static_cast<uintptr_t>(point.id)), 0, 0,
                    blEffectManager::kDefaultButtonSound);
                effects->DisableButton(scene, BlHash("inactive ambient"), 0);
                scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
                if (info->values[3] == nullptr)
                    point.unknownC = 1;
                else
                    point.unknownC = atoi(info->values[3]);
                m_pMovePoints->SetItem(point.id, point);
            }
            CheckTutorialArrow(object);
            break;
        }
        case 12: {
            // a loot object with its task (respawning or picked).
            u32 taskType = BlHash(info->timer);
            if (BlHash("spawner_generic") == taskType) {
                char name[0x80];
                BlStrPrintf(__FILE__, 0x106a, name, 0x80, "spawner_generic_%u", m_pPlayer->GetPlayerLevel());
                taskType = BlHash(name);
            }
            if (info->values[0] != nullptr) {
                object = blSingleton<ObjectFactory>::Instance()->Create(BlHash("Structure"), BlHash(info->values[0]),
                    kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
            } else {
                blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ CSV ERROR",
                    "D_ The loot objects in this location need to have a visual set");
            }
            if (object == nullptr) {
                record = false;
                break;
            }
            blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene,
                BlHash(info->marker), object->GetSceneObject());
            object->GetSceneObject()->SetUniqueID(BlHash(info->marker));
            blSceneObject* scene = object->GetSceneObject();
            bl2DSceneFrame* frame = scene->GetBl2DSceneFrame(BlHash("position_marker"));
            if (frame != nullptr) {
                // centres the object on its position marker.
                blVec2 dims = scene->GetDims();
                blVec2 offset;
                offset.x = frame->transform.tx - dims.x / 2.0f;
                offset.y = frame->transform.ty - dims.y / 2.0f;
                scene->SetPosition(scene->GetPosition() + offset);
            }
            char text[0x80];
            BlStrPrintf(__FILE__, 0x108b, text, 0x80, "%s-%s-0", GetActiveEpisodeSaveData()->location, info->timer);
            u32 task = BlHash(text);
            while (m_pLootObjects->ItemExists(task))
                task++;
            m_pLootObjects->SetItem(task, object);
            object->GetSceneObject()->SetRenderDepth(
                static_cast<blSceneObject::ERenderDepth_Level>(m_pCurrentScene->GetRenderDepth()));
            object->SetUID(task);
            CheckTutorialArrow(object);
            object->GetSceneObject()->SetTouchable(0);
            ZFTaskManager* tasks = blSingleton<ZFTaskManager>::Instance();
            if (tasks->TaskExists(task) == 0)
                tasks->CreateTaskCopy(taskType, task, BlHash(info->marker));
            STaskDefinition* definition = blSingleton<ZFTaskManager>::Instance()->GetTaskDefinition(task);
            if (definition != nullptr) {
                if (info->values[2] != nullptr)
                    L_BlStrCpy(definition->text, info->values[2], 0x80, __FILE__, 0x10a3);
                else
                    L_BlStrCpy(definition->text, L_GetItemTypeName(object), 0x80, __FILE__, 0x10a7);
                if (info->values[1] != nullptr)
                    definition->respawnSeconds = (f32)atoi(info->values[1]);
            }
            bool picked = definition != nullptr && definition->respawnSeconds < 0.5f && definition->timesCompleted != 0;
            if (!picked) {
                if (definition != nullptr && (f64)BlSecondsSinceReferenceDate(0) > definition->nextSpawn) {
                    // as in the original, a task that exists is started and a missing one restarted.
                    if (tasks->TaskExists(task) == 0)
                        tasks->RestartTask(static_cast<ETaskCategory>(0), task);
                    else
                        tasks->StartTask(static_cast<ETaskCategory>(0), task);
                    break;
                }
            }
            // a looted object (or one waiting to respawn) shows its used look.
            if (scene->HasAnim(BlHash("idle02")))
                scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("idle02"), 1);
            else if (scene->HasAnim(BlHash("complete")))
                scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("complete"), 1);
            else
                scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("idle"), 1);
            break;
        }
        case 15: {
            SafeHouse* house = GetSafeHouse(m_currentLocation);
            GetPlayer()->GetInventory()->SaveItems();
            if (house != nullptr)
                house->SetupFort(info);
            break;
        }
        case 16: {
            SafeHouse* house = GetSafeHouse(m_currentLocation);
            if (house != nullptr)
                house->SetupMedkitStation(info);
            break;
        }
        case 17: {
            SafeHouse* house = GetSafeHouse(m_currentLocation);
            if (house != nullptr)
                house->SetupRepairWeaponStationTask(info);
            break;
        }
        case 19: {
            // a script step.
            u32 step = BlHash(info->values[0]);
            if (step == (u32)BlHash("setup"))
                blSingleton<ScriptManager>::Instance()->Create(BlHash(info->timer), BlHash(info->marker));
            else if (BlHash(info->values[0]) == BlHash("complete"))
                blSingleton<ScriptManager>::Instance()->Complete(BlHash(info->timer), BlHash(info->marker));
            else if (BlHash(info->values[0]) == BlHash("activate"))
                blSingleton<ScriptManager>::Instance()->Activate(BlHash(info->timer), BlHash(info->marker));
            break;
        }
        case 20: {
            // a secret: the location counts once.
            SScoringData& scoring = m_save.players[0].episodes[0].scoring;
            bool found = false;
            for (u32 i = 0; i < scoring.values[3]; i++) {
                if (scoring.values[5 + i] == GetCurrentLocationHash())
                    found = true;
            }
            if (!found)
                scoring.values[5 + scoring.values[3]++] = GetCurrentLocationHash();
            break;
        }
        case 21:
            if (blSingleton<ZFEventManager>::Instance()->IsAnEventActive() == 0 ||
                CreateEventAlly(object, kZAMF_ObjectType_EventAlly, info) == 0)
                record = false;
            break;
        default:
            break;
        }
        if (!record)
            continue;
        m_pUnknown7170c->SetItem(BlHash(info->name), object);
        if (object != nullptr)
            object->GetSceneObject()->AddEventCallback(500, this, &EpisodeManager::OnItemTouched, nullptr);
    }
}

// 001bbe14
void EpisodeManager::OnAcceptEpKick(blEvent* event)
{
    EP_KICK();
}

// 001bbe28: fades the scene out, then kicks back to the menu.
void EpisodeManager::EP_KICK()
{
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pCurrentScene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback<EpisodeManager>(this, &EpisodeManager::_epKick, nullptr);
}

// 001bbea0
void EpisodeManager::_epKick(blEvent* event)
{
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    blSingleton<ZFTaskManager>::Instance()->Reset();
    blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetTodoHud()->ClearAll(0);
    blSingleton<LootManager>::Instance()->CollectAll();
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    episodes->ClearCurrentEpisode();
    episodes->SetGameActive(0);
    episodes->GetQuestManager()->ReleaseCurrentChats();
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    blSingleton<blStateManager>::Instance()->Clear();
    blSingleton<blStateManager>::Instance()->PushState(blSingleton<MainMenuState>::Instance());
    blSingleton<MainMenuState>::Instance()->SetToStartOnEpisodes();
}

// 001bd438
void EpisodeManager::SetSounds(int enabled)
{
    m_save.soundEnabled = enabled;
    blSingleton<blSoundManager>::Instance()->SetEnabled(enabled);
}

// 001bf690
void EpisodeManager::DismissRatingPrompt(blEvent* event)
{
    LogPlayerGoalEvent("Pop_Rating", "rating_action", kBlFlurryValString, "later");
}

// 001bd1e0: an npc (the user data) finished its idle animation, pick the next one.
void EpisodeManager::NpcIdleAnimCompleteCallback(blEvent* event)
{
    blSceneObject* npc = static_cast<blSceneObject*>(event->m_pUserData);
    npc->RemoveEventCallback(300, this, &EpisodeManager::NpcIdleAnimCompleteCallback);
    ChooseNpcIdle(npc);
    npc->AddEventCallback(300, this, &EpisodeManager::NpcIdleAnimCompleteCallback, npc);
}

// 001bd25c: once idle00 plays, picks one of the idle0N animations the npc has, or idle00 again.
void EpisodeManager::ChooseNpcIdle(blSceneObject* npc)
{
    if (!npc->IsAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"))) {
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
        return;
    }
    int count = 0;
    int done = 0;
    char name[0x20];
    for (u32 i = 1; done == 0; i++) {
        BlStrPrintf(__FILE__, 0x19e6, name, 0x20, "idle0%u", i);
        if (npc->HasAnim(BlHash(name)))
            count++;
        else
            done = 1;
    }
    switch (BlRandom_NextInt(0, count)) {
    case 1:
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle01"), 1);
        break;
    case 2:
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle02"), 1);
        break;
    case 3:
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle03"), 1);
        break;
    case 4:
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle04"), 1);
        break;
    case 5:
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle05"), 1);
        break;
    default:
        npc->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 0);
        break;
    }
}

// 001bf6c4
void EpisodeManager::OpenRatingUrl(blEvent* event)
{
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    BlOpenUrl("market://details?id=com.glu.zamf1");
    LogPlayerGoalEvent("Pop_Rating", "rating_action", kBlFlurryValString, "link");
    char key[0x20];
    snprintf(key, sizeof(key), "rated_%s", BlGetAppVersion());
    BlPermData_SetUInt(BlHash(key), 1);
}

// 001c00f4
void EpisodeManager::PurchaseAnim(blVec2 position)
{
    m_pPurchaseAnim->SetPosition(position);
    m_pPurchaseAnim->SetVisible(1);
    m_pPurchaseAnim->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(0), BlHash("ambient"), 1);
    m_pPurchaseAnim->AddEventCallback(300, this, &EpisodeManager::OnPurchaseAnimComplete, nullptr);
}

// 001c0188
void EpisodeManager::OnPurchaseAnimComplete(blEvent* event)
{
    m_pPurchaseAnim->RemoveEventCallback(300, this, &EpisodeManager::OnPurchaseAnimComplete);
    m_pPurchaseAnim->SetVisible(0);
}

// 001c0c88: the camera follows the object.
void EpisodeManager::LockToObject(blSceneObject* object)
{
    m_lockOn = 1;
    m_pLockOnObject = object;
    m_lockOnOffsetX = m_pLockOnObject->blGameObject::GetPosition().x + m_pLockOnObject->GetLinearRootMotionOffset();
}



// 001c2af0
void EpisodeManager::OnTouchTutorialZombie(blEvent* event)
{
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetString(BlHash("tutorial_firstweapon_title")),
        strings->GetString(BlHash("tutorial_firstweapon_body")));
}

// 001c39f4: an arrow for this object, or else for its metatype.
void EpisodeManager::CheckTutorialArrow(blLevelObject* object)
{
    u32 metatype = object->GetMetatype();
    if (m_pTutorialArrows->ItemExists(object->GetUID())) {
        SetTutorialArrow(metatype, object->GetUID(), 1);
    } else if (m_pTutorialArrows->ItemExists(metatype)) {
        SetTutorialArrow(metatype, 0, 1);
    }
}

// 001c3a7c: "tasks" means the structures. the safehouse arrows are only hidden here, never shown.
void EpisodeManager::SetTutorialArrow(u32 metatype, u32 uid, int show)
{
    int tasks = 0;
    if (BlHash("tasks") == metatype) {
        metatype = kMetatype_Structure;
        tasks = 1;
    }
    int byUID = uid != 0;
    u32 key = metatype;
    if (uid != 0)
        key = uid;
    if (show == 0) {
        if (m_pTutorialArrows->ItemExists(key))
            m_pTutorialArrows->RemoveItem(key);
        if (BlHash("safehouse") == key) {
            for (u32 i = 0; i < m_safeHouses.GetCapacity(); i++) {
                if (m_safeHouses[i] != nullptr)
                    m_safeHouses[i]->HideTutorialArrows();
            }
        }
    } else if (!m_pTutorialArrows->ItemExists(key)) {
        int one = 1;
        m_pTutorialArrows->SetItem(key, one);
    }
    if (tasks != 0 || BlHash("safehouse") == metatype)
        return;
    if (show != 0 && metatype == kMetatype_Structure &&
        blSingleton<blObjectManager>::Instance()->GetNumActiveObjectsByMetatype(kMetatype_Zombie) != 0)
        return;
    blObjectManager::LevelObjectPool* pool = blSingleton<blObjectManager>::Instance()->GetObjectPool(metatype);
    blLevelObject* object = nullptr;
    while (pool->IterationHasNext(object)) {
        object = pool->IterationNext(object);
        if (byUID != 0 && object->GetUID() != uid)
            continue;
        if (show == 0) {
            if (object->HasComponent(kTutorialArrowComponent_Name))
                static_cast<TutorialArrowComponent*>(object->GetComponent(kTutorialArrowComponent_Name))->SetVisible(0);
            continue;
        }
        if (metatype == kMetatype_Structure &&
            !blSingleton<TaskUIManager>::Instance()->IsTaskAvailable(object->GetUID()))
            continue;
        if (GetPlayer()->GetInventory()->GetItemWithSceneObject(object->GetSceneObject()) != nullptr)
            continue;
        if (object->HasComponent(kTutorialArrowComponent_Name)) {
            static_cast<TutorialArrowComponent*>(object->GetComponent(kTutorialArrowComponent_Name))->SetVisible(1);
            continue;
        }
        TutorialArrowComponent* arrow = new TutorialArrowComponent(object);
        u32 resource = BlHash(object->GetSceneObject()->GetResourceName());
        // the trash cans get their arrow 30 lower on screen.
        if (BlHash("trash_02.bl2d") == resource || BlHash("trashcan_02.bl2d") == resource ||
            BlHash("trash_01.bl2d") == resource)
            arrow->SetPosition(arrow->GetPosition().x, arrow->GetPosition().y - 30.0f);
        object->AttachComponent(arrow);
    }
}

// 001c17dc: retries every 50 ms (user data "fail_safe") until a scene exists. sets up the location once the player
// is free: safe house, tutorial arrows, zombie facing, move point buttons, npcs, promo and daily rewards.
void EpisodeManager::OnNextFrameRefreshLocation(blEvent* event)
{
    if (m_pCurrentScene == nullptr && static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)) !=
                                          BlHash("fail_safe")) {
        blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(50, this,
            &EpisodeManager::OnNextFrameRefreshLocation,
            reinterpret_cast<void*>(static_cast<uintptr_t>(BlHash("fail_safe"))), 0);
        return;
    }
    if (blSingleton<zfChatController>::Instance()->IsActive(0) != 0)
        return;
    if (GetCurrentScene() == nullptr)
        return;
    if (m_inFullScreenUI != 0)
        return;
    GetApp();
    if (!ZombieGame::InGameplayState())
        return;
    blSingleton<LootManager>::Instance()->LoadLoot();
    blSceneObject* playerScene = GetPlayer()->GetSceneObject();
    int clear = 1;
    f32 playerX = playerScene->GetWorldPos(1).x;
    u32 zombies = blSingleton<blObjectManager>::Instance()->GetNumActiveObjectsByMetatype(kMetatype_Zombie);
    SafeHouse* safeHouse = GetSafeHouse(m_currentLocation);
    if (safeHouse != nullptr)
        safeHouse->Enter();
    if (m_currentLocation == BlHash("city2_apartment1.zflf") && !IsLabelActive(BlHash("fortify quest"))) {
        DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
        hud->SwitchLocationType(0, 0);
    }
    if (zombies == 0) {
        if (safeHouse != nullptr) {
            GetPlayer()->GetInventory()->SaveItems();
            safeHouse->Refresh();
            if (m_pTutorialArrows->ItemExists(BlHash("safehouse")))
                safeHouse->ShowTutorialArrows();
        }
        static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
        blLevelObject** structure = nullptr;
        u32 uid = 0;
        while (m_pLootObjects->IterationHasNext(structure)) {
            structure = m_pLootObjects->IterationNext(structure, &uid);
            if (m_pTutorialArrows->ItemExists(uid))
                SetTutorialArrow(kMetatype_Structure, uid, 1);
        }
        if (m_pTutorialArrows->ItemExists(kMetatype_Structure))
            SetTutorialArrow(kMetatype_Structure, 0, 1);
        blSingleton<TaskUIManager>::Instance()->ShowAll();
    } else {
        blSingleton<TaskUIManager>::Instance()->HideAll();
        clear = 0;
        blLevelObject* zombie = nullptr;
        blObjectManager::LevelObjectPool* pool =
            blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Zombie);
        while (pool->IterationHasNext(zombie)) {
            zombie = pool->IterationNext(zombie);
            blSceneObject* scene = zombie->GetSceneObject();
            f32 x = scene->GetWorldPos(1).x;
            // zombies face the player.
            if ((x < playerX && !scene->IsFlippedX()) || (x > playerX && scene->IsFlippedX()))
                scene->FlipX();
            if (GetActiveEpisodeSaveData()->enemiesLocked != 0)
                blSingleton<blEffectManager>::Instance()->DisableButton(scene, 0xffffffff, 0);
        }
    }
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blObjectManager::LevelObjectPool* basics = blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Basic);
    blLevelObject* object = nullptr;
    while (basics->IterationHasNext(object)) {
        object = basics->IterationNext(object);
        if (object == nullptr || object->GetType() == BlHash("pet_dog_1") ||
            object->GetType() == BlHash("pet_dog_2") || object->GetType() == BlHash("pet_dog_3"))
            continue;
        if (!IsMovePointReachable(object->GetSceneObject())) {
            effects->DisableButton(object->GetSceneObject(), BlHash("ambient"), 0);
            effects->EnableButton(object->GetSceneObject(), BlHash("inactive ambient"));
            object->GetSceneObject()->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1),
                BlHash("inactive ambient"), 0);
        } else {
            effects->DisableButton(object->GetSceneObject(), BlHash("inactive ambient"), 0);
            effects->EnableButton(object->GetSceneObject(), BlHash("ambient"));
            object->GetSceneObject()->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"),
                0);
        }
    }
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr) {
        todo->RefreshTracking();
        if (IsTutorialEpisode() == 0 && PremiumRequiresRefresh())
            todo->RaiseNotice(TodoHud::kNotice3);
    }
    if (m_pPlayer->GetSaveData()->unknownD0 != 0 && blSingleton<zfCombatController>::Instance()->IsActive() == 0) {
        RefreshNPCs();
        m_pPlayer->RemoveEventCallback(0x1452, this, &EpisodeManager::OnPlayerDied);
        m_pPlayer->RemoveEventCallback(0x1450, this, &EpisodeManager::OnPlayerDying);
        m_pPlayer->RemoveEventCallback(0x1454, this, &EpisodeManager::OnPlayerWounded);
        m_pPlayer->RemoveEventCallback(0x1456, this, &EpisodeManager::OnPlayerWoundHealed);
        m_pPlayer->AddEventCallback<EpisodeManager>(0x1452, this, &EpisodeManager::OnPlayerDied, nullptr);
        m_pPlayer->AddEventCallback<EpisodeManager>(0x1450, this, &EpisodeManager::OnPlayerDying, nullptr);
        m_pPlayer->AddEventCallback<EpisodeManager>(0x1454, this, &EpisodeManager::OnPlayerWounded, nullptr);
        m_pPlayer->AddEventCallback<EpisodeManager>(0x1456, this, &EpisodeManager::OnPlayerWoundHealed, nullptr);
        m_pPlayer->GetSceneObject()->RemoveEventCallback<CharacterBase>(300, m_pPlayer->As<CharacterBase>(nullptr),
            &CharacterBase::IdleAnimationCompleteCallback);
        m_pPlayer->ChooseIdleAnimation();
        m_pPlayer->GetSceneObject()->AddEventCallback<CharacterBase>(300, m_pPlayer->As<CharacterBase>(nullptr),
            &CharacterBase::IdleAnimationCompleteCallback, nullptr);
        PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
        blSingleton<PromoManager>::Instance()->FindActivePromo();
        if (blSingleton<PromoManager>::Instance()->GetActivePromo() != nullptr) {
            promo->Show();
            promo->SlideIn();
        }
    }
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 noRewards = BlWeb_RemoteConstUIntVal(web, BlHash("disable_daily_rewards"), 0) != 0;
    u32 notEnglish = BlStrCmp(BlGetDeviceLanguage(), "en") != 0;
    web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 nonEnglishRewards = BlWeb_RemoteConstUIntVal(web, BlHash("enable_non_en_daily_rewards"), 0);
    if (notEnglish == 0 || nonEnglishRewards != 0)
        notEnglish = 0;
    else
        notEnglish = 1;
    noRewards = notEnglish | noRewards;
    (void)clear;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(ICharacter::kAttributeLevel) > 5 &&
        blSingleton<zfCombatController>::Instance()->IsBusy() == 0 &&
        blSingleton<zfChatController>::Instance()->IsActive(0) == 0 &&
        blSingleton<zfChatController>::Instance()->IsLevelUpQueued() == 0 && IsInBetweenScenes() == 0 &&
        IsInFullScreenUI() == 0 && IsEnteringFullScreenUI() != true &&
        blSingleton<blPopup>::Instance()->IsActive() == 0 && noRewards == 0)
        blSingleton<blooDailyRewardController>::Instance()->ShowRewards();
}

// 001b6e24: unreachable when a zombie stands between the player and the object.
int EpisodeManager::IsMovePointReachable(blSceneObject* object)
{
    if (blSingleton<blObjectManager>::Instance()->GetNumActiveObjectsByMetatype(kMetatype_Zombie) == 0)
        return 1;
    blVec2 player = GetPlayer()->GetSceneObject()->GetWorldPos(1);
    blVec2 target = object->GetWorldPos(1);
    int left = target.x - player.x < 0.0f;
    blLevelObject* zombie = nullptr;
    blObjectManager::LevelObjectPool* pool = blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Zombie);
    while (pool->IterationHasNext(zombie)) {
        zombie = pool->IterationNext(zombie);
        f32 x = zombie->GetSceneObject()->GetWorldPos(1).x;
        if (left == 0) {
            if (x > player.x && x < target.x)
                return 0;
        } else if (x < player.x && x > target.x) {
            return 0;
        }
    }
    return 1;
}

// 001bceb8: the injured look, except on device types 0, 2 and 4.
void EpisodeManager::OnPlayerWounded(blEvent* event)
{
    if (m_unknown719a4 != 0 || m_inBetweenScenes != 0)
        return;
    bool injured;
    if (BlGetDeviceType() == 4 || BlGetDeviceType() == 0 || BlGetDeviceType() == 2)
        injured = false;
    else
        injured = true;
    if (injured)
        m_pCurrentScene->SetMaterial(kZAMF_InjuredMaterial);
}

// 001c3f70: sends the save file with the report.
void EpisodeManager::AutoReportIssue(const char* category, const char* description, const char* email, void* data)
{
    s_autoSubmit = 1;
    PortSave_Wait();
    char path[0x204];
    BlFileMgr_GetDocumentsPath(path, 0x204, "serialization_data.sav");
    blWebRequestUserData userData;
    BlMemZero(&userData, sizeof(userData));
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    if (BlWeb_ReportIssue(web, "http://zamf.blammoservers.com/zamf/issuereporter", path, description, category, email,
            nullptr, nullptr, L_OnReportIssueResponse, userData) != 0)
        LockUpdate();
}

// 003fe87c
static const char* s_reportIssueKeys[10] = {"char_uuid", "player_level", "xp", "pet", "cash", "skulls", "bought_cash",
    "bought_skulls", "male", nullptr};

// 001c4030: sends the save file and the player's stats; times out after 7.5 s.
void EpisodeManager::ReportIssue(const char* category, const char* description, const char* email, void* data)
{
    s_autoSubmit = 0;
    PortSave_Wait();
    char path[0x204];
    BlFileMgr_GetDocumentsPath(path, 0x204, "serialization_data.sav");
    blWebRequestUserData userData;
    BlMemZero(&userData, sizeof(userData));
    const char* keys[10];
    for (int i = 0; i < 10; i++)
        keys[i] = s_reportIssueKeys[i];
    blStringTable strings;
    BlStringTable_Init(&strings, 0x4000, blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer());
    const char* values[9];
    char text[0x20];
    values[0] = BlStringTable_AddStringAndReturnString(&strings, GetPlayer()->GetSaveData()->uuid, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->attributes[4]);
    values[1] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->attributes[10]);
    values[2] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->pet);
    values[3] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->attributes[6]);
    values[4] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", m_save.gold);
    values[5] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->boughtCash);
    values[6] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->boughtSkulls);
    values[7] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", GetPlayer()->GetSaveData()->male);
    values[8] = BlStringTable_AddStringAndReturnString(&strings, text, 0);
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    if (BlWeb_ReportIssue(web, "http://zamf.blammoservers.com/zamf/issuereporter", path, description, category, email,
            keys, values, L_OnReportIssueResponse, userData) != 0) {
        blSingleton<SettingsState>::Instance()->WaitOnIssueReporter();
        blSingleton<blTimer>::Instance()->AddDelay(7500, &EpisodeManager::ReportIssueTimeOut, data);
    }
    BlStringTable_Free(&strings);
}

// 001c4464: a 200 status is a success.
void EpisodeManager::ReportIssueComplete(blHttpResponseInfo& info)
{
    if (s_autoSubmit != 0) {
        UnlockUpdate();
        if (info.status == 200)
            BlApp_ShowOSPopup(
                "We detected an issue with your game, debug information was submitted  automatically",
                "Start-up Issue");
        else
            BlApp_ShowOSPopup(
                "An issue with your game was detected, but we could not submit debug information automatically",
                "Start-up Issue");
        return;
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(&EpisodeManager::ReportIssueTimeOut);
    blSingleton<SettingsState>::Instance()->EndWaitOnIssueReporter();
    if (info.status == 200) {
        blPopup::PopUpInformation popup;
        BlStrCpy(popup.title, blSingleton<blStringManager>::Instance()->GetString(BlHash("issue_complete_title")),
            0x80);
        BlStrCpy(popup.text, blSingleton<blStringManager>::Instance()->GetString(BlHash("issue_complete_body")),
            0x204);
        blSingleton<blPopup>::Instance()->ShowPopup(blPopup::kPopUpTypeOK, &popup);
    } else {
        blPopup::PopUpInformation popup;
        BlStrCpy(popup.title, blSingleton<blStringManager>::Instance()->GetString(BlHash("issue_failed_title")),
            0x80);
        BlStrCpy(popup.text, blSingleton<blStringManager>::Instance()->GetString(BlHash("issue_failed_body")),
            0x204);
        blSingleton<blPopup>::Instance()->ShowPopup(blPopup::kPopUpTypeOK, &popup);
    }
}

// 001c4698
void EpisodeManager::ReportIssueTimeOut(blEvent* event)
{
    if (s_autoSubmit != 0)
        UnlockUpdate();
    else
        blSingleton<SettingsState>::Instance()->EndWaitOnIssueReporter();
}

// 001bc4a8
void EpisodeManager::ClearCurrentEpisode(int unused)
{
    blSingleton<ScriptManager>::Instance()->ResetAllScriptData();
    m_pQuests->ReleaseCurrentChats();
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    if (save == nullptr)
        return;
    TodoHud* hud = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (hud != nullptr) {
        hud->ClearActive();
        hud->ClearCalls();
    }
    for (u32 i = 0; i < m_safeHouseCount; i++)
        m_safeHouses[i]->ClearSaveData();
    m_safeHouseCount = 0;
    BlMemZero(&save->scoring, sizeof(SScoringData));
    blSingleton<ZFTaskManager>::Instance()->Reset();
    ClearEpisode(save);
    GetQuestManager()->ClearQuestSaveData();
    m_pVariables->RemoveAll();
    m_pLabels->RemoveAll();
    m_pPlayer->RemoveEventCallback(0x1452, this, &EpisodeManager::OnPlayerDied);
    m_pPlayer->RemoveEventCallback(0x1450, this, &EpisodeManager::OnPlayerDying);
    m_pPlayer->RemoveEventCallback(0x1454, this, &EpisodeManager::OnPlayerWounded);
    m_pPlayer->RemoveEventCallback(0x1456, this, &EpisodeManager::OnPlayerWoundHealed);
    m_pTutorialArrows->RemoveAll();
    SetPreviousRegenTime();
    SetLabel(BlHash("InitializeLocation"), 1);
}

// 001ba88c
void EpisodeManager::OnPlayerDied(blEvent* event)
{
    // filled in but never used.
    char title[0x80];
    char text[0x80];
    L_BlStrCpy(title, "", 0x80, __FILE__, 0x16d7);
    L_BlStrCpy(text, "", 0x80, __FILE__, 0x16d8);
    void* syringe = m_pPlayer->GetInventory()->GetItemWithID(BlHash("revive syringe"), 0);
    blPopup* popup = blSingleton<blPopup>::Instance();
    LogPlayerGoalEvent("Play_Death", nullptr, kBlFlurryValInt, nullptr);
    if (syringe != nullptr) {
        blPopup::PopUpInformation info;
        popup->SetOption1Callback<EpisodeManager>(&info, this, &EpisodeManager::RespawnPlayerInSafeHouse, nullptr);
        popup->SetOption2Callback<EpisodeManager>(&info, this, &EpisodeManager::TryRevivePurchase, nullptr);
        popup->ShowPopup(static_cast<blPopup::EPopUpType>(0xe), &info);
    } else {
        blPopup::PopUpInformation info;
        popup->SetOption1Callback<EpisodeManager>(&info, this, &EpisodeManager::RespawnPlayerInSafeHouse, nullptr);
        popup->SetOption2Callback<EpisodeManager>(&info, this, &EpisodeManager::TryRevivePurchase, nullptr);
        popup->SetOption3Callback<EpisodeManager>(&info, this, &EpisodeManager::TryRevivePurchase2, nullptr);
        popup->ShowPopup(static_cast<blPopup::EPopUpType>(0xf), &info);
    }
    m_pPlayer->RemoveEventCallback(0x1452, this, &EpisodeManager::OnPlayerDied);
}

// 001bcf30: the wounded callback is removed with the dying event's type, as in the original.
void EpisodeManager::OnPlayerDying(blEvent* event)
{
    m_pPlayer->RemoveEventCallback(0x1450, this, &EpisodeManager::OnPlayerWounded);
    m_pPlayer->RemoveEventCallback(0x1450, this, &EpisodeManager::OnPlayerDying);
    m_pCurrentScene->SetColour(BlColour_Modulate(m_unknown71714, 0xff0000ff), 0xffffffff);
    m_pCurrentScene->SetMaterial(kZAMF_DefaultMaterial);
    HideTodoHud();
    blSingleton<ZFTaskManager>::Instance()->Disable();
    blSingleton<zfCombatController>::Instance()->Deactivate();
}

// 001bc6c8: keeps the regen timers' remaining time, then drops the timers.
void EpisodeManager::SetPreviousRegenTime()
{
    m_regenTime1 = blSingleton<blTimer>::Instance()->GetPersistentTimeRemaining(BlHash("player_energy_regen"));
    m_regenTime2 = blSingleton<blTimer>::Instance()->GetPersistentTimeRemaining(BlHash("player_health_regen"));
    while (blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("player_energy_regen")))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(BlHash("player_energy_regen"));
    while (blSingleton<blTimer>::Instance()->GetPersistentDelay(BlHash("player_energy_regen")))
        blSingleton<blTimer>::Instance()->RemoveDelay(BlHash("player_energy_regen"));
    while (blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("player_health_regen")))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(BlHash("player_health_regen"));
    while (blSingleton<blTimer>::Instance()->GetPersistentDelay(BlHash("player_health_regen")))
        blSingleton<blTimer>::Instance()->RemoveDelay(BlHash("player_health_regen"));
}

// 001bc8cc: a revive keeps the health regen, otherwise the timer is dropped.
void EpisodeManager::OnPlayerDeathRevive(int dropRegen)
{
    if (dropRegen == 0) {
        m_pPlayer->SetHealthRegenRate(m_configTable.values[0x19]); // 0x83520
        return;
    }
    while (blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("player_health_regen")))
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(BlHash("player_health_regen"));
    while (blSingleton<blTimer>::Instance()->GetPersistentDelay(BlHash("player_health_regen")))
        blSingleton<blTimer>::Instance()->RemoveDelay(BlHash("player_health_regen"));
}

// 001c31b8: at least 3 characters, not starting with a space or '<', and no profanity.
bool EpisodeManager::IsNameValid(const char* name, u32 size)
{
    if (BlStrLen(name) < 3)
        return false;
    if (name[0] == ' ')
        return false;
    if (name[0] == '<')
        return false;
    std::vector<char> lower(size);
    BlStrToLower(lower.data(), name, size);
    return !BlListManager_ListSubstringMatches(&m_lists, BlHash("profanity:words"), lower.data());
}

// 001b8174: the user data is a move point's hash, or -1 to reload the current location.
void EpisodeManager::PreviousLocationCleaned(blEvent* event)
{
    if (event->m_pUserData == reinterpret_cast<void*>(static_cast<intptr_t>(-1))) {
        EnterLocation(GetActiveEpisodeSaveData()->location, m_playerUnknown71754, m_playerFlipped, 0);
        m_playerUnknown71754 = 0;
        return;
    }
    u32 hash = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    if (m_pMovePoints->ItemExists(hash)) {
        SMovePointData point = *m_pMovePoints->GetItem(hash);
        EnterLocation(point.location, point.marker, point.flipped, 0);
    }
}

// 001b2708: loads a location (.zflf), sets up its scene, objects, safe house and player, then fades it in.
// a reload (unknown set) of a location whose file loads only clears the world object.
void EpisodeManager::EnterLocation(const char* location, u32 marker, int facing, int unknown)
{
    SetVariable(BlHash("level"), m_pPlayer->GetAttributeValue(ICharacter::kAttributeLevel), 0);
    KillNPCPets();
    blSingleton<TaskUIManager>::Instance()->OverrideProcessing(0);
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_SceneAtlas, 1);
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_WeaponAtlas, 1);
    blSingleton<ZFTaskManager>::Instance()->ClearParentObjects();
    m_pMovePoints->RemoveAll();
    blSingleton<blSoundManager>::Instance()->Purge();
    blSingleton<zfCombatController>::Instance()->Disable();
    m_scrollEnabled = 0;
    m_safeZoneEstablished = 0;
    // 0039f250
    static const blVec2 s_origin = {0.0f, 0.0f};
    m_pPlayer->GetSceneObject()->SetPosition(s_origin);
    m_pPlayer->SetFacing(facing);
    DPlayer::UpdateWeaponText();
    m_pPlayer->ClearCombat();
    m_pMerchants->RemoveAll();
    m_pMovePointObjects->RemoveAll();
    BlMutableBuffer_Clear(m_pUnknownBuffer716f8);
    blErrorCode error = BlResourceMgr_LoadBlFile(location, 0x5045465a, 0x14, m_pUnknownBuffer716f8, nullptr);
    if (error != kBlErrorSuccess && unknown != 0) {
        IGame::SetWorldObject(nullptr);
        return;
    }
    m_inBetweenScenes = 1;
    SEpisodeSaveData* episode = GetActiveEpisodeSaveData();
    BlStrCpy(episode->location, location, 0x80);
    episode->unknown2EB40 = m_currentLocation;
    m_currentLocation = BlHash(location);
    SLocationSaveData* save = nullptr;
    for (u32 i = 0; i < episode->locationCount; i++) {
        if (episode->locations[i].location == (u32)BlHash(location)) {
            save = &episode->locations[i];
            break;
        }
    }
    if (save == nullptr) {
        while (episode->locationCount > 81) {
            episode->locations.RemoveAt(0);
            episode->locationCount--;
        }
        save = &episode->locations[episode->locationCount++];
        save->location = BlHash(location);
        save->deathCash = 0;
    }
    BlStrCpy(save->name, location, 0x40);

    // the original turns the file's string offsets into pointers in place; the host builds the structs in one
    // block instead (freed on the next location).
    const u8* data = static_cast<const u8*>(BlMutableBuffer_GetData(m_pUnknownBuffer716f8));
    m_pUnknown7170c->RemoveAll();
    const zamf::SLocationFile* file = reinterpret_cast<const zamf::SLocationFile*>(data);
    const zamf::SLocationFileLabel* fileLabels = reinterpret_cast<const zamf::SLocationFileLabel*>(file + 1);
    const zamf::SLocationFileCommand* fileCommands =
        reinterpret_cast<const zamf::SLocationFileCommand*>(fileLabels + file->labelCount);
    u32 commandCount = 0;
    for (u32 i = 0; i < file->labelCount; i++) {
        if (fileLabels[i].commands + fileLabels[i].commandCount > commandCount)
            commandCount = fileLabels[i].commands + fileLabels[i].commandCount;
    }
    free(m_pCurrentLocationData);
    u8* block = static_cast<u8*>(malloc(sizeof(zamf::SLocation) + file->labelCount * sizeof(zamf::SLocationLabel) +
        commandCount * sizeof(zamf::SLocationCommand)));
    zamf::SLocation* loc = reinterpret_cast<zamf::SLocation*>(block);
    zamf::SLocationLabel* labels = reinterpret_cast<zamf::SLocationLabel*>(loc + 1);
    zamf::SLocationCommand* commands = reinterpret_cast<zamf::SLocationCommand*>(labels + file->labelCount);
    m_pCurrentLocationData = loc;
    loc->scene = BlStringTable_RemapString(&m_episodeStrings, reinterpret_cast<const char*>((uintptr_t)file->scene));
    loc->name = BlStringTable_RemapString(&m_episodeStrings, reinterpret_cast<const char*>((uintptr_t)file->name));
    loc->subtext =
        BlStringTable_RemapString(&m_episodeStrings, reinterpret_cast<const char*>((uintptr_t)file->subtext));
    loc->unknownC[0] = file->unknownC[0];
    loc->unknownC[1] = file->unknownC[1];
    loc->safeHouse = file->safeHouse;
    loc->safeZone = file->safeZone;
    loc->unknown1C = file->unknown1C;
    loc->labelCount = file->labelCount;
    loc->labels = labels;
    for (u32 i = 0; i < loc->labelCount; i++) {
        const zamf::SLocationFileLabel& fileLabel = fileLabels[i];
        zamf::SLocationLabel& label = labels[i];
        label.label =
            BlStringTable_RemapString(&m_episodeStrings, reinterpret_cast<const char*>((uintptr_t)fileLabel.label));
        label.commandCount = fileLabel.commandCount;
        label.commands = commands + fileLabel.commands;
        for (u32 j = 0; j < label.commandCount; j++) {
            const zamf::SLocationFileCommand& fileCommand = fileCommands[fileLabel.commands + j];
            zamf::SLocationCommand& command = label.commands[j];
            command.command = fileCommand.command;
            command.objectType = fileCommand.objectType;
            command.name = BlStringTable_RemapString(&m_episodeStrings,
                reinterpret_cast<const char*>((uintptr_t)fileCommand.name));
            command.marker = reinterpret_cast<const char*>((uintptr_t)fileCommand.marker);
            command.timer = reinterpret_cast<const char*>((uintptr_t)fileCommand.strings[0]);
            for (u32 k = 0; k < 4; k++)
                command.values[k] = reinterpret_cast<const char*>((uintptr_t)fileCommand.strings[k + 1]);
            if (command.command == 2)
                continue;
            command.marker = BlStringTable_RemapString(&m_episodeStrings, command.marker);
            if (command.timer != nullptr)
                command.timer = BlStringTable_RemapString(&m_episodeStrings, command.timer);
            for (u32 k = 0; k < 4; k++) {
                if (command.values[k] != nullptr)
                    command.values[k] = BlStringTable_RemapString(&m_episodeStrings, command.values[k]);
            }
        }
    }

    if (loc->safeZone != 0 && loc->safeHouse == 0) {
        m_safeZoneEstablished = 1;
        GetActiveEpisodeSaveData()->safeZone = BlHash(location);
    }
    m_pCurrentScene = blSceneObject::CreateAsBl2D(loc->scene, kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
    IGame::SetWorldObject(m_pCurrentScene);
    m_pCurrentScene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    m_pCurrentScene->AddEventCallback(1, this, &EpisodeManager::OnSceneDestroyed, nullptr);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pCurrentScene);
    BlTexture_FillRadialPixels(blSingleton<blRenderManager>::Instance()->GetTextureAtlas(kZAMF_SceneAtlas)->pTexture);
    if (GetEpisodeNightToggle() == 0)
        EnterDay();
    else
        EnterNight(loc->scene);
    for (u32 i = 0; i < 10; i++) {
        if (GetEpisodeData(GetCurrentEpisode())->unknown634[i] != 0)
            m_pCurrentScene->HideBl2DSprite(GetEpisodeData(GetCurrentEpisode())->unknown634[i]);
    }
    ChooseAmbientAudio(0, 0);
    m_unknown839a0 = 0;
    int showFriend = GetVariable(BlHash("shouldDisplayFriendInSafehouse")) == 1;
    if (showFriend == 0 || loc->safeHouse == 0)
        m_unknown8399c = 0;
    else
        m_unknown8399c = 1;
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    m_pSceneObjects->RemoveAll();
    if (loc->safeHouse != 0 && GetSafeHouse(BlHash(location)) == nullptr) {
        GetActiveEpisodeSaveData()->lastSafeHouse = BlHash(location);
        u32 id = BlHash(location) * (GetActiveEpisodeSaveData()->episode + 1);
        m_safeHouses[m_safeHouseCount] = new SafeHouse(id);
        m_safeHouseCount++;
    }
    CreateCommandList(m_pCurrentLocationData, m_pSceneObjects, marker);
    ProcessCommandList(m_pSceneObjects, marker);
    if (loc->safeHouse == 0) {
        BlStrCpy(m_pLocationName, blSingleton<blStringManager>::Instance()->GetLocalizedString(loc->name, 0x81),
            0x80);
        BlStrCpy(m_pLocationSubtext,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(loc->subtext, 0x81), 0x80);
        hud->SwitchLocationType(0, 0);
    } else {
        SafeHouse* safeHouse = GetSafeHouse(BlHash(location));
        if (safeHouse != nullptr) {
            int fortified = safeHouse->GetSaveData()->unknown4;
            BlStrCpy(m_locationName, blSingleton<blStringManager>::Instance()->GetLocalizedString("Safehouse", 0x81),
                0x80);
            if (fortified == 0) {
                BlStrPrintf(__FILE__, 0xb23, m_locationSubtext, 0x80,
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Fortify for %u", 0x81),
                    safeHouse->GetFortifyCost());
                AddRichTextIcon(m_locationSubtext, 0x80, kZAMF_FontIcon_EnergyCurrency, 0);
            } else {
                EstablishSafeZone();
            }
            char text[0x80];
            for (u32 i = 0; i < 4; i++) {
                static const char* const kKinds[2][2] = {
                    {"fort_door%u_marker", "fortification_anim_door.bl2d"},
                    {"fort_window%u_marker", "fortification_anim_windows.bl2d"},
                };
                for (u32 kind = 0; kind < 2; kind++) {
                    BlStrPrintf(__FILE__, kind == 0 ? 0xb2a : 0xb3d, text, 0x80, kKinds[kind][0], i);
                    u32 fortMarker = BlHash(text);
                    if (m_pCurrentScene->GetBl2DSceneFrame(fortMarker) == nullptr)
                        continue;
                    blSceneObject* anim =
                        blSceneObject::CreateAsBl2D(kKinds[kind][1], kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
                    if (anim == nullptr)
                        continue;
                    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene,
                        fortMarker, anim);
                    anim->SetVisible(0);
                    anim->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("animation"), 1);
                    if (fortified != 0) {
                        anim->SetVisible(1);
                        anim->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("ambient"), 1);
                    }
                }
            }
            hud->SwitchLocationType(1, fortified);
        }
    }
    hud->SetLocationHasSubText(BlStrLen(m_pLocationSubtext) != 0);
    m_pCurrentScene->AddEventCallback(0x1f5, this, &EpisodeManager::OnItemTouched, nullptr);
    SetupScrollTarget();
    PlacePlayer(marker);
    episode = GetActiveEpisodeSaveData();
    episode->unknown2EB4C = marker;
    episode->unknown2EB50 = m_pPlayer->GetSceneObject()->IsFlippedX();
    EnteredLocation(m_currentLocation);
    m_pSceneObjects->RemoveAll();
    SetGameActive(1);
    m_save.unknown8 = 1;
    blSingleton<EpisodeManager>::Instance()->GetCurrentScene()->SetFade(1.0f);
    IGame::GetGrandParent()->SetTouchable(1);
    blSingleton<blTweener>::Instance()
        ->AddTween(blSingleton<EpisodeManager>::Instance()->GetCurrentScene(), kZAMF_LocationFadeDurationMS,
            static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(0.0f)
        ->WithCallback<EpisodeManager>(this, &EpisodeManager::OnSceneEntered, nullptr);
    bool fortifyTutorial = false;
    if (m_currentLocation == (u32)BlHash("city2_apartment1.zflf") && IsLabelActive(BlHash("fortify quest")) == 0)
        fortifyTutorial = true;
    if (fortifyTutorial)
        hud->SwitchLocationType(0, 0);
    hud->Enable(7);
    int health = m_pPlayer->GetAttributeValue(ICharacter::kAttributeHealth);
    int maxHealth = m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxHealth);
    f32 energy = (f32)m_pPlayer->GetAttributeValue(ICharacter::kAttributeEnergy);
    f32 maxEnergy = (f32)m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxEnergy);
    DPlayer* player = GetPlayer();
    m_pCurrentScene->SetColour(m_unknown71714, BlHash("night"));
    if ((f32)health / (f32)maxHealth < 0.25f) {
        PlayerEvent event(0x1454, player, player->GetSceneObject());
        player->RaiseEvent(&event);
    }
    if (energy / maxEnergy < 0.25f) {
        PlayerEvent event(0x1457, player, player->GetSceneObject());
        player->RaiseEvent(&event);
    }
    blSingleton<LocationManager>::Instance();
    u32 locationName = BlHash(blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData()->name);
    m_graph.m_pStart = nullptr;
    for (u32 i = 0; i < m_graph.m_nodes.GetNumItems(); i++) {
        if (m_graph.m_nodes[i].name == locationName)
            m_graph.m_pStart = &m_graph.m_nodes[i];
    }
    if (m_pPlayer->GetActivePet() != nullptr)
        m_pPlayer->GetActivePet()->Place();

    // the death loot: the cash the player dropped here waits on a free loot marker (or the one nearest the player).
    int nearest = 0;
    if (save->deathCash != 0) {
        u32 lootMarker = 0;
        char text[0x80];
        for (int i = 1; i < 5; i++) {
            BlStrPrintf(__FILE__, 0xbc6, text, 0x80, "%s%i%s", "loot_object_0", i, "_marker");
            lootMarker = BlHash(text);
            if (blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(m_pCurrentScene->GetUniqueID(),
                    lootMarker) == nullptr)
                break;
            lootMarker = 0;
        }
        if (lootMarker == 0) {
            u32 closest =
                blSingleton<LocationManager>::Instance()->GetClosestMarkerToTarget(m_pPlayer->GetSceneObject());
            if (closest != 0) {
                nearest = 1;
                lootMarker = closest;
            }
        }
        if (lootMarker != 0) {
            u32 type = BlHash("recovery_pack");
            blLevelObject* pack = blSingleton<ObjectFactory>::Instance()->Create(BlHash("Structure"), type,
                kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
            if (pack != nullptr) {
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, lootMarker,
                    pack->GetSceneObject());
                if (nearest != 0)
                    pack->GetSceneObject()->SetPosition(0.0f, 175.0f);
                pack->GetSceneObject()->SetUniqueID(lootMarker);
                char name[0x80];
                BlStrPrintf(__FILE__, 0xbe7, name, 0x80, "Recover pack");
                STaskSettings task;
                BlMemZero(&task, sizeof(task));
                task.type = kZAMF_TaskDeathLoot;
                task.icon = BlHash("ui_marker");
                task.name = BlHash(name);
                BlStrCpy(task.text, blSingleton<blStringManager>::Instance()->GetLocalizedString(name, 0x81), 0x80);
                task.respawnSeconds = -1.0f;
                task.duration = 1.0f;
                task.category = 3;
                task.unknown124 = 0xc;
                ZFTaskManager* tasks = blSingleton<ZFTaskManager>::Instance();
                task.cashMin = save->deathCash;
                task.cashMax = save->deathCash;
                task.cashChance = 1.0f;
                tasks->SetParentObject(task.name, pack->GetSceneObject());
                m_pCurrentScene->ShowBl2DSprite(lootMarker, 0);
                tasks->CreateDynamicTask(&task);
                tasks->RestartTask(static_cast<ETaskCategory>(0), task.name);
                m_pLootObjects->SetItem(task.name, pack);
            }
        }
    }
    EpisodeEvent event(0x151a, GetActiveEpisodeSaveData()->episode);
    GetApp()->RaiseEvent(&event);
    RefreshLocation();
    if (m_pCurrentScene != nullptr)
        blSingleton<LootManager>::Instance()->CreateLootContainer(m_pCurrentScene);
    bool tutorialZombie = false;
    if (GetActiveEpisodeSaveData()->enemiesLocked != 0 && m_currentLocation == (u32)BlHash("city2.zflf") &&
        GetVariable(BlHash("red_help")) == 1)
        tutorialZombie = true;
    if (tutorialZombie)
        HandleTutorialZombie(1);
    DEnemy::CheckAggroEnemies();
    m_pPlayer->ValidateTimers();
    m_resetNPCCustomizations = 0;
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}

// 001bd830: stores a quest variable. goal_completed also records the free energy app version; some variables feed
// the episode score; and story steps are logged as goals (unless quiet).
void EpisodeManager::SetVariable(u32 variable, int value, int quiet)
{
    struct SGoalStep {
        u32 episode;
        const char* variable;
        int value;
        const char* goal;
    };
    static const SGoalStep kGoalSteps[] = {
            {0, "intro", 1, "Ep1_FirstChat"},
            {0, "red_help", 1, "Ep1_ChopperDave"},
            {0, "first_scene", 1, "Ep1_City2"},
            {0, "Pickup Bat", 1, "Ep1_FirstKill"},
            {0, "Pickup Bat", 2, "Ep1_Weapon"},
            {0, "tut_zombies_kill", 1, "Ep1_SecondKill"},
            {0, "Safe", 1, "Ep1_Safehouse"},
            {0, "Safe", 2, "Ep1_VioletChat"},
            {0, "Scavenge", 1, "Ep1_Fortify"},
            {0, "Scavenge", 2, "Ep1_VioletChat2"},
            {0, "prog_back_outside", 1, "Ep1_Outside"},
            {0, "prog_scavenge", 1, "Ep1_Scavenge"},
            {0, "Talk", 2, "Ep1_VioletCall"},
            {0, "prog_survivor1", 1, "Ep1_Survivor1"},
            {0, "prog_survivor2", 1, "Ep1_Survivor2"},
            {0, "Rescued", 5, "Ep1_BackToChopper"},
            {0, "Lies", 10, "Ep1_KilledZombieDave"},
            {1, "Supplies", 1, "Ep2_VioletChat"},
            {1, "Supplies", 2, "Ep2_SecurePerimeter"},
            {1, "look_for_supplies", 1, "Ep2_VioletSupplies"},
            {1, "have_violet_supplies", 3, "Ep2_VioletSupplies2"},
            {1, "raider", 2, "Ep2_Option_Raider"},
            {1, "paid_raider", 1, "Ep2_Option_RaiderPaid"},
            {1, "prog_paulie", 1, "Ep2_Option_RaiderPaulie"},
            {1, "have_map", 1, "Ep2_Option_RaiderMap"},
            {1, "prog_map", 1, "Ep2_Option_RaiderBack"},
            {1, "dead", 1, "Ep2_FindMechanic"},
            {1, "dead", 3, "Ep2_FindMechanicSister"},
            {1, "blitz", 2, "Ep2_MeetBlitz"},
            {1, "blitz", 3, "Ep2_BlitzBatteries"},
            {1, "chopper", 1, "Ep2_Prog_09"},
            {1, "chopper", 2, "Ep2_Prog_10"},
            {1, "chopper", 4, "Ep2_Prog_11"},
            {1, "chopper", 5, "Ep2_Prog_12"},
            {1, "blitz", 4, "Ep2_Prog_13"},
            {1, "have_fuel", 1, "Ep2_Prog_14"},
            {2, "blitz_find_scientist", 1, "Ep3_Prog_1"},
            {2, "violet_camp", 1, "Ep3_Prog_2"},
            {2, "ep2_survivor1", 1, "Ep3_Prog_3"},
            {2, "violet_camp", 3, "Ep3_Prog_4"},
            {2, "violet_camp", 4, "Ep3_Prog_5"},
            {2, "ep2big_boy", 1, "Ep3_Prog_6"},
            {2, "left_behind", 1, "Ep3_Prog_7"},
            {2, "batts_found", 1, "Ep3_Prog_8"},
            {2, "violet_save", 1, "Ep3_Prog_9"},
            {2, "violet_save", 2, "Ep3_Prog_10"},
            {2, "violet_save", 3, "Ep3_Prog_11"},
            {2, "violet_save", 6, "Ep3_Prog_12"},
            {2, "violet_save", 7, "Ep3_Prog_13"},
            {2, "violet_save", 8, "Ep3_Prog_14"},
            {2, "violet_save", 10, "Ep3_Prog_15"},
            {2, "violet_save", 11, "Ep3_Prog_16"},
            {3, "ep3_zombieflesh", 1, "Ep4_Prog_1"},
            {3, "ep3_zombieflesh", 2, "Ep4_Prog_2"},
            {3, "darin_cleared", 1, "Ep4_Prog_3"},
            {3, "found_fleshlight", 3, "Ep4_Prog_4"},
            {3, "found_fleshlight", 4, "Ep4_Prog_5"},
            {3, "ep3_red", 2, "Ep4_Prog_6"},
            {3, "ep3_red", 3, "Ep4_Prog_7"},
            {3, "ep3_redammo", 2, "Ep4_Prog_8"},
            {3, "ep3_red", 4, "Ep4_Prog_9"},
            {3, "police_cleared", 1, "Ep4_Prog_10"},
            {3, "police_cleared", 3, "Ep4_Prog_11"},
            {3, "police_cleared", 4, "Ep4_Prog_12"},
            {3, "police_cleared", 5, "Ep4_Prog_13"},
            {3, "new_camp", 1, "Ep4_Prog_14"},
            {3, "did_tag", 1, "Ep4_Prog_15"},
            {3, "found_steeles_supply", 1, "Ep4_Prog_16"},
            {3, "found_steeles_supply", 2, "Ep4_Prog_17"},
            {3, "third_tag", 1, "Ep4_Prog_18"},
            {3, "ep3missing_found", 1, "Ep4_Prog_19"},
            {3, "red_back_camp", 1, "Ep4_Prog_20"},
            {3, "lisa_water_got", 1, "Ep4_Prog_21"},
            {3, "ep3_booze", 1, "Ep4_Prog_22"},
            {3, "ep3_booze", 2, "Ep4_Prog_23"},
            {3, "ep3_booze", 3, "Ep4_Prog_24"},
            {3, "ep3_horde", 1, "Ep4_Prog_25"},
            {3, "ep3_horde", 2, "Ep4_Prog_26"},
            {3, "ep3_horde", 3, "Ep4_Prog_27"},
            {3, "ep3_finale", 1, "Ep4_Prog_28"},
            {3, "ep3_finale", 2, "Ep4_Prog_29"},
            {3, "ep3_have_keycard", 2, "Ep4_Prog_30"},
            {3, "ep3_have_keycard", 3, "Ep4_Prog_31"},
            {3, "ep3_have_keycard", 4, "Ep4_Prog_32"},
            {3, "ep3_done", 1, "Ep4_Prog_33"},
            {4, "ep4_scientist", 1, "Ep5_Prog_1"},
            {4, "ep4_scientist", 2, "Ep5_Prog_2"},
            {4, "ep4_scientist", 3, "Ep5_Prog_3"},
            {4, "ep4blitz_call", 1, "Ep5_Prog_4"},
            {4, "ep4_scientist", 4, "Ep5_Prog_5"},
            {4, "ep4_scientist", 5, "Ep5_Prog_6"},
            {4, "ep4_scientist", 6, "Ep5_Prog_7"},
            {4, "ep4_scientist", 7, "Ep5_Prog_8"},
            {4, "ep4var", 1, "Ep5_Prog_9"},
            {4, "ep4_nosurprise", 1, "Ep5_Option_9a"},
            {4, "ep4_surprise", 2, "Ep5_Option_9b"},
            {4, "ep4_surprise", 3, "Ep5_Option_9b2"},
            {4, "ep4dr_simon", 1, "Ep5_Prog_13"},
            {4, "ep4test_subjects_killed", 1, "Ep5_Prog_14"},
            {4, "ep4have_doc", 1, "Ep5_Prog_15"},
            {4, "preraider_gang", 1, "Ep5_Prog_16"},
            {4, "found_steeles_supply", 1, "Ep5_Prog_17"},
            {4, "raider_gang", 2, "Ep5_Prog_18"},
            {4, "raider_gang", 3, "Ep5_Prog_19"},
            {4, "raider_gang", 4, "Ep5_Prog_20"},
            {4, "ep4have_junk", 1, "Ep5_Prog_21"},
            {4, "ep4have_junk", 2, "Ep5_Prog_22"},
            {4, "sos_survivor", 1, "Ep5_Prog_23"},
            {4, "sos_survivor", 2, "Ep5_Prog_24"},
            {4, "sos_survivor", 3, "Ep5_Prog_25"},
            {4, "sos_survivor", 4, "Ep5_Prog_26"},
            {4, "raider_gang", 5, "Ep5_Prog_27"},
            {4, "raider_gang", 6, "Ep5_Prog_28"},
            {4, "raider_gang", 7, "Ep5_Prog_29"},
            {4, "raider_gang", 8, "Ep5_Prog_30"},
            {4, "raider_gang", 10, "Ep5_Prog_31"},
        };
    if (BlHash("goal_completed") == variable) {
        if (value == 2) {
            BlPermData_SetUInt(BlHash("given_free_energy"), BlHash(BlGetAppVersion()));
        } else if (m_save.ratedVersion == 0 || (value == 1 && (u32)BlHash(BlGetAppVersion()) == m_save.ratedVersion)) {
            BlPermData_SetUInt(BlHash("given_free_energy"), BlHash(BlGetAppVersion()));
            return;
        }
    }
    m_pVariables->SetItem(variable, value);
    if (BlHash("rating_prompt") == variable && value == 1)
        OpenRatingPrompt(1);
    SScoringData& scoring = m_save.players[0].episodes[0].scoring;
    if (BlHash("deaths") == variable)
        scoring.values[4] = value;
    else if (BlHash("quests") == variable)
        scoring.values[0] = value;
    else if (BlHash("kills") == variable)
        scoring.values[2] = value;
    else if (BlHash("secrets") == variable)
        scoring.values[3] = value;
    else if (BlHash("scavenges") == variable)
        scoring.values[1] = value;
    // the original tests each step in turn (the first match in the episode wins).
    const char* goal = nullptr;
    u32 episode = GetActiveEpisodeSaveData()->episode;
    for (const SGoalStep& step : kGoalSteps) {
        if (step.episode == episode && BlHash(step.variable) == variable && step.value == value) {
            goal = step.goal;
            break;
        }
    }
    if (goal != nullptr && quiet == 0)
        LogPlayerGoalEvent(goal, nullptr, static_cast<BlFlurryValType>(1), nullptr);
}

// 001b2180: drops a fifth of the cash where the player died (none below (level - 1) * 5), revives at 3/4 health,
// refills the spawns and goes back to the safe zone, else the first location.
void EpisodeManager::RespawnPlayerInSafeHouse(blEvent* event)
{
    LogPlayerGoalEvent("Play_Respawn", nullptr, kBlFlurryValInt, nullptr);
    u32 current = BlHash(blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->location);
    SLocationSaveData* here = nullptr;
    blGuardedArray<SLocationSaveData, 82>& locations =
        blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->locations;
    for (u32 i = 0; i < 82 && here == nullptr; i++) {
        if (locations[i].location == current)
            here = &locations[i];
    }
    int lost = m_pPlayer->GetAttributeValue(ICharacter::kAttributeCash) / 5;
    if (lost < (m_pPlayer->GetAttributeValue(ICharacter::kAttributeLevel) - 1) * 5)
        lost = 0;
    m_pPlayer->ModifyAttribute(ICharacter::kAttributeCash, -lost, 0);
    here->deathCash += lost;
    m_pPlayer->Revive();
    m_pPlayer->SetAttribute(ICharacter::kAttributeHealth,
        static_cast<u32>(static_cast<f32>(m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxHealth)) * 0.75f));
    m_pPlayer->ChooseIdleAnimation();
    m_pPlayer->GetSceneObject()->AddEventCallback<CharacterBase>(300, m_pPlayer->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback, nullptr);
    m_save.players[0].episodes[0].scoring.values[4]++;
    ShowTodoHud();
    blSingleton<ZFTaskManager>::Instance()->Enable();
    for (u32 i = 0; i < m_save.players[0].episodes[0].locationCount; i++) {
        for (u32 j = 0; j < m_save.players[0].episodes[0].locations[i].spawnCount; j++) {
            if (m_save.players[0].episodes[0].locations[i].spawns[j].unknown8 != 0) {
                m_save.players[0].episodes[0].locations[i].spawns[j].unknown20 = 1;
                m_save.players[0].episodes[0].locations[i].spawns[j].unknown14 = 1;
            }
        }
    }
    bool found = false;
    if (blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->safeZone != 0) {
        for (u32 i = 0; i < locations.GetCapacity(); i++) {
            if (locations[i].location == GetActiveEpisodeSaveData()->safeZone && strlen(locations[i].name) > 4) {
                found = true;
                L_BlStrCpy(GetActiveEpisodeSaveData()->location, locations[i].name, 0x80, __FILE__, 0x9ff);
            }
        }
    }
    if (!found && strlen(locations[0].name) > 4)
        L_BlStrCpy(GetActiveEpisodeSaveData()->location, locations[0].name, 0x80, __FILE__, 0xa0a);
    if (m_pCurrentScene == nullptr) {
        blSingleton<EpisodeManager>::Instance()->EnterLocation(GetActiveEpisodeSaveData()->location, 0, 1, 0);
    } else {
        blEvent reload;
        reload.m_pUserData = reinterpret_cast<void*>(static_cast<intptr_t>(-1));
        EnterLocationAfterFade(&reload);
    }
}

// 001bad68: revives with a syringe from the inventory, else for 25 gold; without either it opens the store popup.
void EpisodeManager::TryRevivePurchase(blEvent* event)
{
    blLevelObject* syringe =
        static_cast<blLevelObject*>(m_pPlayer->GetInventory()->GetItemWithID(BlHash("revive syringe"), 0));
    if (!HasGold(25) && syringe == nullptr) {
        blSingleton<IAPStateNew>::Instance()->SetPurchaseCallback<EpisodeManager>(0, 25, this,
            &EpisodeManager::OnPlayerDied, nullptr);
        blPopup::PopUpInformation info;
        blSingleton<blPopup>::Instance()->SetCloseCallback<EpisodeManager>(&info, this, &EpisodeManager::OnPlayerDied,
            nullptr);
        blSingleton<blPopup>::Instance()->SetOption1Callback<EpisodeManager>(&info, this,
            &EpisodeManager::OpenInAppStore, nullptr);
        blSingleton<blPopup>::Instance()->SetOption2Callback<EpisodeManager>(&info, this,
            &EpisodeManager::OpenInAppStore, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xc), &info);
        return;
    }
    m_pPlayer->Revive();
    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("user_serum"));
    m_pQuests->ChatEventFired(BlHash("serum used"));
    // finds the current location's save data and never uses it.
    u32 current = BlHash(blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->location);
    SLocationSaveData* here = nullptr;
    SEpisodeSaveData* active = blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData();
    for (u32 i = 0; i < 82 && here == nullptr; i++) {
        if (active->locations[i].location == current)
            here = &active->locations[i];
    }
    if (m_pCurrentScene != nullptr) {
        m_pCurrentScene->SetColour(m_unknown71714, BlHash("Night"));
        m_pCurrentScene->SetMaterial(kZAMF_DefaultMaterial);
    }
    if (syringe == nullptr) {
        m_pPlayer->ModifyAttribute(ICharacter::kAttributeHealth,
            m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxHealth), 0);
        m_pPlayer->ModifyAttribute(ICharacter::kAttributeEnergy,
            m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxEnergy), 0);
        m_pPlayer->GetSceneObject()->QueueAnimation(BlHash("heal"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        m_pPlayer->GetSceneObject()->QueueAnimation(BlHash("energy"), 0, 1, blSceneObject::kBl2DAnimState0,
            0xffffffff);
        RemGold(25);
        LogPlayerGoalEvent("Play_Revive_Buy", nullptr, kBlFlurryValInt, nullptr);
    } else {
        LogPlayerGoalEvent("Play_Revive_Free", nullptr, kBlFlurryValInt, nullptr);
        m_pPlayer->UseItem(syringe);
    }
    m_pPlayer->As<CharacterBase>(nullptr)->GetSceneObject()->SetAnimState(
        static_cast<blSceneObject::EBl2DAnim_State>(0), BlHash("idle00"), 1);
    m_pPlayer->GetSceneObject()->AddEventCallback<CharacterBase>(300, m_pPlayer->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback, nullptr);
    ShowTodoHud();
    blSingleton<ZFTaskManager>::Instance()->Enable();
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1450, this, &EpisodeManager::OnPlayerDying, nullptr);
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1452, this, &EpisodeManager::OnPlayerDied, nullptr);
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1454, this, &EpisodeManager::OnPlayerWounded, nullptr);
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1456, this, &EpisodeManager::OnPlayerWoundHealed, nullptr);
    GetApp()->FlagDirty();
}

// 001bb3d4: revives for 50 gold and adds a syringe, dropped as loot when the inventory is full.
void EpisodeManager::TryRevivePurchase2(blEvent* event)
{
    if (!HasGold(50)) {
        blSingleton<IAPStateNew>::Instance()->SetPurchaseCallback<EpisodeManager>(0, 50, this,
            &EpisodeManager::OnPlayerDied, nullptr);
        blPopup::PopUpInformation info;
        blSingleton<blPopup>::Instance()->SetCloseCallback<EpisodeManager>(&info, this, &EpisodeManager::OnPlayerDied,
            nullptr);
        blSingleton<blPopup>::Instance()->SetOption1Callback<EpisodeManager>(&info, this,
            &EpisodeManager::OpenInAppStore, nullptr);
        blSingleton<blPopup>::Instance()->SetOption2Callback<EpisodeManager>(&info, this,
            &EpisodeManager::OpenInAppStore, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0xc), &info);
        return;
    }
    m_pPlayer->Revive();
    blSingleton<AchievementManager>::Instance()->RaiseFlag(BlHash("user_serum"));
    m_pQuests->ChatEventFired(BlHash("serum used"));
    // finds the current location's save data and never uses it.
    u32 current = BlHash(blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData()->location);
    SLocationSaveData* here = nullptr;
    SEpisodeSaveData* active = blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData();
    for (u32 i = 0; i < 82 && here == nullptr; i++) {
        if (active->locations[i].location == current)
            here = &active->locations[i];
    }
    if (m_pCurrentScene != nullptr) {
        m_pCurrentScene->SetColour(m_unknown71714, BlHash("Night"));
        m_pCurrentScene->SetMaterial(kZAMF_DefaultMaterial);
    }
    {
        m_pPlayer->ModifyAttribute(ICharacter::kAttributeHealth,
            m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxHealth), 0);
        m_pPlayer->ModifyAttribute(ICharacter::kAttributeEnergy,
            m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxEnergy), 0);
        m_pPlayer->GetSceneObject()->QueueAnimation(BlHash("heal"), 0, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
        m_pPlayer->GetSceneObject()->QueueAnimation(BlHash("energy"), 0, 1, blSceneObject::kBl2DAnimState0,
            0xffffffff);
    }
    RemGold(50);
    LogPlayerGoalEvent("Play_Revive_Buy3", nullptr, kBlFlurryValInt, nullptr);
    blLevelObject* syringe = blSingleton<ObjectFactory>::Instance()->CreateLoot(BlHash("revive syringe"), 0);
    if (syringe == nullptr || !m_pPlayer->GetInventory()->CanAddItem(syringe, 2, 1) ||
        !m_pPlayer->GetInventory()->AddItem(syringe, 2, 1)) {
        if (syringe != nullptr)
            syringe->Recycle();
        LootManager::SLoot* loot =
            blSingleton<LootManager>::Instance()->CreateLootContainer(m_pPlayer->GetSceneObject());
        blSingleton<LootManager>::Instance()->AddLootItem(loot, BlHash("revive syringe"), 1, 1, 1,
            m_pPlayer->GetSceneObject()->GetWorldPos(1).x, 0);
        blSingleton<LootManager>::Instance()->AddLootItem(loot, BlHash("revive syringe"), 1, 1, 1,
            m_pPlayer->GetSceneObject()->GetWorldPos(1).x, 0);
    }
    m_pPlayer->As<CharacterBase>(nullptr)->GetSceneObject()->SetAnimState(
        static_cast<blSceneObject::EBl2DAnim_State>(0), BlHash("idle00"), 1);
    m_pPlayer->GetSceneObject()->AddEventCallback<CharacterBase>(300, m_pPlayer->As<CharacterBase>(nullptr),
        &CharacterBase::IdleAnimationCompleteCallback, nullptr);
    ShowTodoHud();
    blSingleton<ZFTaskManager>::Instance()->Enable();
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1450, this, &EpisodeManager::OnPlayerDying, nullptr);
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1452, this, &EpisodeManager::OnPlayerDied, nullptr);
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1454, this, &EpisodeManager::OnPlayerWounded, nullptr);
    m_pPlayer->AddEventCallback<EpisodeManager>(0x1456, this, &EpisodeManager::OnPlayerWoundHealed, nullptr);
    GetApp()->FlagDirty();
}

// 001b47a0
void EpisodeManager::OnSceneEntered(blEvent* event)
{
    m_inBetweenScenes = 0;
    DPlayer* player = GetPlayer();
    PlayerEvent entered(0x1453, player, player->GetSceneObject());
    player->RaiseEvent(&entered);
    m_scrollEnabled = 1;
    blSingleton<zfCombatController>::Instance()->Enable();
    if (m_pPlayer != nullptr && m_pPlayer->GetActivePet() != nullptr)
        m_pPlayer->GetActivePet()->CheckForLoot();
    BlPermData_SetUInt(BlHash("fail_launch"), 0);
}

// 001b6dbc: the user data is the task's object id.
void EpisodeManager::OnTaskReady(blEvent* event)
{
    u32 id = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    if (!m_pLootObjects->ItemExists(id))
        return;
    blSingleton<ZFTaskManager>::Instance()->RestartTask(kTaskCategory0, id);
    if (DEnemy::GetNumEnemies() != 0)
        blSingleton<TaskUIManager>::Instance()->HideAll();
}

// 001b6fb4: enters a location by name at character3_marker, through a "forced move point".
void EpisodeManager::ForceLocation(const char* location)
{
    blSingleton<LootManager>::Instance()->CollectAll();
    SMovePointData point;
    L_BlStrCpy(point.location, location, 0x80, __FILE__, 0x1171);
    point.marker = BlHash("character3_marker");
    u32 hash = BlHash("forced move point");
    m_pMovePoints->SetItem(hash, point);
    m_inBetweenScenes = 1;
    if (GetCurrentScene() != nullptr) {
        blSingleton<blTweener>::Instance()
            ->AddTween(GetCurrentScene(), kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(1.0f)
            ->WithCallback<EpisodeManager>(this, &EpisodeManager::EnterLocationAfterFade,
                reinterpret_cast<void*>(static_cast<uintptr_t>(hash)));
    } else {
        blEvent event;
        event.m_pUserData = reinterpret_cast<void*>(static_cast<uintptr_t>(hash));
        EnterLocationAfterFade(&event);
    }
}

// 001b7fcc: the user data (a move point hash or -1) is handed on to PreviousLocationCleaned.
void EpisodeManager::EnterLocationAfterFade(blEvent* event)
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr) {
        EnterLocation(GetActiveEpisodeSaveData()->location, 0, 1, 0);
        return;
    }
    m_pQuests->ReleaseCurrentChats();
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->ClearCalls();
    CleanPreviousLocation();
    scene->RemoveEventCallback(2, this, &EpisodeManager::PreviousLocationCleaned);
    scene->AddEventCallback(2, this, &EpisodeManager::PreviousLocationCleaned, event->m_pUserData);
}

// 001b80b8
void EpisodeManager::OnReadyToChangeLocation(blEvent* event)
{
    GetPlayer()->GetSceneObject()->RemoveEventCallback(302, this, &EpisodeManager::OnReadyToChangeLocation);
    blSingleton<blTweener>::Instance()
        ->AddTween(GetCurrentScene(), kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback<EpisodeManager>(this, &EpisodeManager::EnterLocationAfterFade, event->m_pUserData);
}

// 001b050c: retries every 3 s until the player is free, level 7+, with energy under 11 and two goals done.
void EpisodeManager::LaunchRatingTimerCB(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay<EpisodeManager>(this, &EpisodeManager::LaunchRatingTimerCB, nullptr);
    bool retry = true;
    if (blSingleton<zfCombatController>::Instance()->IsActive() == 0 &&
        blSingleton<zfChatController>::Instance()->IsActive(0) == 0 && !IsEnteringFullScreenUI() &&
        IsInFullScreenUI() == 0) {
        GetApp();
        if (ZombieGame::InGameplayState() && m_pPlayer->GetAttributeValue(ICharacter::kAttributeEnergy) < 11 &&
            GetPlayer()->GetAttributeValue(ICharacter::kAttributeLevel) > 6 &&
            m_pVariables->ItemExists(BlHash("goal_completed")) &&
            *m_pVariables->GetItem(BlHash("goal_completed")) > 1)
            retry = false;
    }
    if (retry) {
        blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(3000, this, &EpisodeManager::LaunchRatingTimerCB,
            nullptr, 0);
    } else if (IsTutorialEpisode() == 0) {
        blSingleton<EpisodeManager>::Instance()->OpenRatingPrompt(0);
    }
}

// 001bf3b0: once set, shows the prompt only once per app version; never on market type 2.
void EpisodeManager::OpenRatingPrompt(int once)
{
    if (once != 0 && m_save.ratedVersion != 0)
        return;
    char key[0x20];
    snprintf(key, sizeof(key), "rated_%s", BlGetAppVersion());
    if (BlPermData_GetUInt(BlHash(key)) == 1 || BlGetCurrentMarketType() == 2)
        return;
    blPopup::PopUpInformation info;
    blSingleton<blPopup>::Instance()->SetOption1Callback<EpisodeManager>(&info, this, &EpisodeManager::OpenRatingUrl,
        nullptr);
    blSingleton<blPopup>::Instance()->SetOption2Callback<EpisodeManager>(&info, this,
        &EpisodeManager::DismissRatingPrompt, nullptr);
    blSingleton<blPopup>::Instance()->SetCloseCallback<EpisodeManager>(&info, this,
        &EpisodeManager::DismissRatingPrompt, nullptr);
    BlStrCpy(info.title, blSingleton<blStringManager>::Instance()->GetLocalizedString("ENJOYING THE GAME?", 0x81),
        0x80);
    BlStrCpy(info.text,
        blSingleton<blStringManager>::Instance()->GetLocalizedString(
            "Having fun? Please rate the game so that we can keep free updates and episodes coming!", 0x81),
        0x204);
    BlStrCpy(info.option1Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("RATE NOW", 0x81), 0x80);
    BlStrCpy(info.option2Text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Maybe Later", 0x81),
        0x80);
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(1), &info);
    // the original calls IGame::GetAppVersion (000d86f0, not declared yet), which returns BlGetAppVersion().
    GetApp();
    m_save.ratedVersion = BlHash(BlGetAppVersion());
}

// 001c0bfc
int EpisodeManager::CanHandleMessage()
{
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo == nullptr)
        return 0;
    GetApp();
    if (!ZombieGame::InGameplayState())
        return 0;
    if (blSingleton<zfCombatController>::Instance()->IsActive() != 0 ||
        blSingleton<zfChatController>::Instance()->IsActive(0) != 0 || todo->IsBusy() != 0 || todo->IsOpen() != 0)
        return 0;
    return 1;
}

// 001b70f4
void EpisodeManager::OnTouchMovePoint(blEvent* event)
{
    if (m_pCurrentScene->GetFade() > 0.0f || IsInBetweenScenes() || IsInFullScreenUI())
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() ||
        blSingleton<zfChatController>::Instance()->IsActive(0) || blSingleton<blPopup>::Instance()->IsActive() ||
        blSingleton<TaskUIManager>::Instance()->IsProcessing())
        return;
    if (GetPlayer()->GetSaveData()->unknownD0 == 0)
        return;
    if (GetPlayer()->GetSceneObject()->IsAnimationQueued() || m_enemyDying != 0 ||
        !m_pMovePoints->ItemExists(reinterpret_cast<uintptr_t>(event->m_pUserData)))
        return;
    blSceneObject* object = static_cast<blSceneObject*>(event->m_pSender);
    SMovePointData point;
    memcpy(&point, m_pMovePoints->GetItem(reinterpret_cast<uintptr_t>(event->m_pUserData)), sizeof(point));
    if (point.locked != 0 && m_unknown85be0 != 0) {
        if (!IsMovePointReachable(object))
            object->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("inactive ambient"), 0);
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("AREA LOCKED", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "This area is locked. Try completing more quests to unlock it.", 0x81));
        return;
    }
    if (!IsMovePointReachable(object) && m_unknown85be0 != 0) {
        object->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("inactive ambient"), 0);
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("DANGER", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You can not enter this location because a zombie is in the way.", 0x81));
        return;
    }
    blSingleton<LootManager>::Instance()->CollectAll();
    m_pQuests->MovePointTouched(m_currentLocation, point.id);
    if (BlHash(point.location) == BlHash("none"))
        return;
    m_inBetweenScenes = 1;
    TodoHud* hud = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (hud != nullptr)
        hud->DismissCall();
    blSingleton<blTweener>::Instance()
        ->AddTween(GetCurrentScene(), 250, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback<EpisodeManager>(this, &EpisodeManager::EnterLocationAfterFade, event->m_pUserData);
    IGame::GetGrandParent()->SetTouchable(0);
}

// 001bab78: the event's user data names the store items. fades to the store, pushing it, or changing to it from
// another full screen ui.
void EpisodeManager::OpenInAppStore(blEvent* event)
{
    if (IsEnteringFullScreenUI() || m_inBetweenScenes != 0)
        return;
    SetEnteringFullScreenUI(1);
    blSingleton<IAPStateNew>::Instance()->SetTargetItems(
        static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)));
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (hud != nullptr)
        hud->SlideHudOut(1);
    TodoHud* todo = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (todo != nullptr)
        todo->SlideHudOut();
    EventHud* eventHud = static_cast<EventHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud));
    if (eventHud != nullptr)
        eventHud->SlideOut();
    EnemyHud* enemy = static_cast<EnemyHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud));
    if (enemy != nullptr)
        enemy->SlideHudOut();
    PromoHud* promo = static_cast<PromoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud));
    if (promo != nullptr)
        promo->SlideOut();
    if (m_inFullScreenUI == 0) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pCurrentScene, 250, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::PushTransitionCallback,
                static_cast<blGameState*>(blSingleton<IAPStateNew>::Instance()));
    } else {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_pCurrentScene, 250, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(1.0f)
            ->WithCallback(&blStateManager::ChangeTransitionCallback,
                static_cast<blGameState*>(blSingleton<IAPStateNew>::Instance()));
    }
    m_inFullScreenUI = 1;
}

// main: blLevelObject::SetChatTree 001aabd0 (inline: copy != 0 copies 0x3c bytes into +0x1ac, then +0x1a8 points at

// 001c227c
void EpisodeManager::RefreshNPCs()
{
    if (m_unknown719a4 != 0)
        return;
    GetApp();
    if (!ZombieGame::InGameplayState() || blSingleton<zfChatController>::Instance()->IsActive(0))
        return;
    blSceneObject* playerScene = GetPlayer()->GetSceneObject();
    blVec2 playerPos = playerScene->GetWorldPos(1);
    u32 zombies = blSingleton<blObjectManager>::Instance()->GetNumActiveObjectsByMetatype(kMetatype_Zombie);
    m_pQuests->ReleaseCurrentChats();
    blDynamicPool<blLevelObject, 524288>* pool = static_cast<blDynamicPool<blLevelObject, 524288>*>(
        blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_NPC));
    blLevelObject* npc = nullptr;
    while (pool->IterationHasNext(npc)) {
        npc = pool->IterationNext(npc);
        blSceneObject* scene = npc->GetSceneObject();
        scene->SetVisible(zombies == 0);
        bool special = npc->GetUID() == BlHash("HurtNPC") || npc->GetUID() == BlHash("Sister");
        if (special || zombies != 0)
            continue;
        // face the player
        bool flip = (scene->GetWorldPos(1).x < playerPos.x && !scene->IsFlippedX()) ||
                    (scene->GetWorldPos(1).x > playerPos.x && scene->IsFlippedX());
        if (flip) {
            GetApp();
            if (ZombieGame::InGameplayState())
                scene->FlipX();
        }
        u32 uid = npc->GetUID();
        if (uid != 0) {
            const blQuestChatTree* tree = m_pQuests->GetChatForNPC(m_currentLocation, uid, 0, scene, nullptr);
            if (tree != nullptr) {
                npc->SetChatTree(tree, 0);
            } else if (m_pMerchants->ItemExists(npc->GetUID())) {
                tree = m_pQuests->GetChatForNPC(BlHash("NO_LOC"), npc->GetUID(), npc->GetUID(), scene, nullptr);
                if (tree != nullptr) {
                    npc->SetChatTree(tree, 0);
                } else {
                    tree = m_pQuests->GetChatForNPC(m_currentLocation, BlHash("MERCHANT"), npc->GetUID(), scene, nullptr);
                    if (tree != nullptr) {
                        npc->SetChatTree(tree, 0);
                    } else {
                        tree = m_pQuests->GetChatForNPC(BlHash("NO_LOC"), BlHash("MERCHANT"), npc->GetUID(), scene,
                            nullptr);
                        if (tree != nullptr)
                            npc->SetChatTree(tree, 0);
                    }
                }
            } else if (m_pNPCPet != nullptr) {
                tree = m_pQuests->GetChatForNPC(BlHash("NO_LOC"), npc->GetUID(), npc->GetUID(), scene, nullptr);
                if (tree != nullptr)
                    npc->SetChatTree(tree, 0);
            }
        } else if (npc->GetType() == kZAMF_ObjectType_FriendOrNothing) {
            const blQuestChatTree* tree =
                m_pQuests->GetChatForNPC(BlHash("NO_LOC"), BlHash("%friendname%"), npc->GetUID(), scene, nullptr);
            if (tree != nullptr) {
                blSingleton<blStringManager>::Instance()->RemoveString(BlHash("friendname"));
                SHelpFriendSaveData* help = blSingleton<ZFMultiplayer>::Instance()->GetHelpFriendSaveData();
                blSingleton<blStringManager>::Instance()->AddString(BlHash("friendname"), help->name, 0);
                npc->SetChatTree(tree, 0);
            }
        } else if (npc->GetType() == kZAMF_ObjectType_EventAlly) {
            const blQuestChatTree* tree =
                m_pQuests->GetChatForNPC(BlHash("NO_LOC"), BlHash("%allyname%"), npc->GetUID(), scene, nullptr);
            if (tree != nullptr && GetVariable(BlHash("collectFromAlly")) == 1) {
                ZFEventManager::SEvent* active = blSingleton<ZFEventManager>::Instance()->GetActiveEventData();
                if (active == nullptr)
                    return;
                blSingleton<blStringManager>::Instance()->RemoveString(BlHash("event_currency_name"));
                blSingleton<blStringManager>::Instance()->AddString(BlHash("event_currency_name"),
                    active->currency.name, 0);
                npc->SetChatTree(tree, 0);
            }
        }
    }
    TodoHud* hud = static_cast<TodoHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud));
    if (hud == nullptr)
        return;
    hud->ClearCalls();
    blLevelObject* player = GetPlayer()->GetLevelObject();
    u32 radio = BlHash("Walkie Talkie");
    const blQuestChatTree* tree = m_pQuests->GetChatForRadio(m_currentLocation, radio, 0, playerScene);
    if (tree != nullptr) {
        player->SetChatTree(tree, 0);
    } else {
        tree = m_pQuests->GetChatForRadio(BlHash("NO_LOC"), radio, 0, playerScene);
        if (tree != nullptr)
            player->SetChatTree(tree, 0);
    }
    EpisodeEvent event(0x151b, GetActiveEpisodeSaveData()->episode);
    GetApp()->RaiseEvent(&event);
}

// 003a19c4: the shake's first offset, in pixels
static const int s_shakeStart = 24;
// 003a19c8: taken off the offset each full shake
static const int s_shakeDecay = 4;
// 003a19cc: the shake stops at this offset
static const int s_shakeMin = 10;

// 001c01e0
void EpisodeManager::Shake()
{
    if (m_shaking != 0) {
        // undo the current shake offset first
        blVec2 position = m_pCurrentScene->blGameObject::GetPosition();
        switch (m_shakeStep) {
        case 1:
        case 3:
            break;
        case 2:
            position.x -= static_cast<f32>(m_shakeAmount);
            break;
        case 4:
            position.x += static_cast<f32>(m_shakeAmount);
            break;
        }
        m_pCurrentScene->SetPosition(position);
    }
    m_shakeStep = 1;
    m_shakeAmount = s_shakeStart;
    m_shaking = 1;
}

// 001c0474
void EpisodeManager::Update()
{
    m_save.lastUpdateTime = static_cast<u32>(BlSecondsSinceReferenceDate(0));
    if (m_rewardCount != 0) {
        for (u32 i = 0; i < m_rewardCount; i++) {
            if (BlHash("gold") == m_rewards[i].item) {
                AddGold(m_rewards[i].count);
            } else if (BlHash("cash") == m_rewards[i].item) {
                GetPlayer()->Reward(DPlayer::kPlayerRewardCash, m_rewards[i].count, nullptr);
            } else if (BlHash("energy") == m_rewards[i].item) {
                DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
                int count = m_rewards[i].count;
                int maxEnergy = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(
                    ICharacter::kAttributeMaxEnergy);
                player->Reward(DPlayer::kPlayerRewardEnergy, count * maxEnergy, nullptr);
            }
        }
        m_rewardCount = 0;
    }
    if (m_saveRequested != 0) {
        m_saveRequested = 0;
        OnSaveNeeded(nullptr);
    }
    if (m_forceSave != 0) {
        GetApp()->SaveGame(m_forceSave);
        m_unknown719b4 = static_cast<u32>(BlSecondsSinceReferenceDate(0));
        m_forceSave = 0;
    }
    GetApp();
    if (!ZombieGame::InGameplayState())
        return;

    // the scene's scroll momentum
    if (m_pCurrentScene != nullptr && m_scrolling != 0 && m_touching == 0 && m_pLockOnObject == nullptr) {
        if (m_scrollVelocity > 0.0f)
            m_scrollVelocity = BlMax(m_scrollVelocity - 5.0f * PortFrame_Scale(), 0.0f);
        else
            m_scrollVelocity = BlMin(m_scrollVelocity + 5.0f * PortFrame_Scale(), 0.0f);
        f32 x = m_pCurrentScene->GetPosition().x + m_scrollVelocity * PortFrame_Scale();
        if (m_maxScroll < x) {
            x = m_maxScroll;
            m_scrollVelocity = 0.0f;
        } else if (m_minScroll > x) {
            x = m_minScroll;
            m_scrollVelocity = 0.0f;
        }
        m_pCurrentScene->SetX(x);
        blVec2 offset = {0.0f, 0.0f};
        offset.x = m_scrollVelocity * PortFrame_Scale();
        blSingleton<blEmitterManager>::Instance()->TranslationTest(offset);
        if (m_scrollVelocity == 0.0f)
            m_scrolling = 0;
    }

    // the camera follows the locked on object
    if (m_pCurrentScene != nullptr && m_lockOn != 0 && m_pLockOnObject != nullptr) {
        blSingleton<zfCombatController>::Instance()->UpdateHud(nullptr);
        f32 scale = m_pCurrentScene->GetScaleX();
        f32 target = m_pLockOnObject->blGameObject::GetPosition().x;
        target = target + m_pLockOnObject->GetLinearRootMotionOffset();
        if (!(m_lockOnOffsetX == target)) {
            f32 x = m_pCurrentScene->GetPosition().x + (m_lockOnOffsetX - target);
            m_lockOnOffsetX = target;
            if (m_maxScroll * scale < x) {
                x = m_maxScroll * scale;
            } else if (m_minScroll * scale -
                           static_cast<f32>(BlGraphics_GetScreenWidth()) * (scale - 1.0f) > x) {
                x = m_minScroll * scale - static_cast<f32>(BlGraphics_GetScreenWidth()) * (scale - 1.0f);
            }
            m_pCurrentScene->SetX(x);
            blVec2 offset = {0.0f, 0.0f};
            offset.x = m_scrollVelocity;
            blSingleton<blEmitterManager>::Instance()->TranslationTest(offset);
        }
    }

    // the shake started by Shake: right, left, left, right, smaller each round
    if (PortFrame_Tick() && m_pCurrentScene != nullptr && m_shaking != 0) {
        blVec2 position = m_pCurrentScene->blGameObject::GetPosition();
        if (m_shakeAmount <= s_shakeMin) {
            m_shaking = 0;
        } else {
            switch (m_shakeStep) {
            case 1:
                position.x += static_cast<f32>(m_shakeAmount);
                m_shakeStep++;
                break;
            case 2:
                position.x -= static_cast<f32>(m_shakeAmount);
                m_shakeStep++;
                break;
            case 3:
                position.x -= static_cast<f32>(m_shakeAmount);
                m_shakeStep++;
                break;
            case 4:
                position.x += static_cast<f32>(m_shakeAmount);
                m_shakeStep = 1;
                m_shakeAmount -= s_shakeDecay;
                break;
            }
            m_pCurrentScene->SetPosition(position);
        }
    }
    if (PortFrame_Tick())
        m_pQuests->Update();
    if (m_refreshNPCsNextFrame != 0 && CanHandleMessage()) {
        RefreshNPCs();
        m_refreshNPCsNextFrame = 0;
    }
    m_pPlayer->CheckNewSkillPoints();
}

// 001b3fc0
void EpisodeManager::ProcessOutOfFocustime(u32 seconds)
{
    f32 ms = static_cast<f32>(seconds * 1000);
    BlCooldownManager_Update(GetApp()->GetGlobalCooldownManager(), ms);
    if (m_pCurrentScene == nullptr)
        return;
    if (m_tutorialEpisode != 0 || seconds < 60) {
        RefreshLocation();
        return;
    }
    m_pCurrentScene->SetFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pCurrentScene, 250, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(0.0f);
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    SLocationSaveData* location = blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData();
    for (u32 i = 0; i < location->spawnCount; i++) {
        SSpawnSaveData* spawn = &location->spawns[i];
        if (spawn->unknown14 == 0) {
            // respawn the saved enemy
            SpawnEvent event(0x138a, kMetatype_Zombie, spawn->unknownC, spawn->unknown10, spawn);
            blSingleton<EpisodeManager>::Instance()->SpawnObject(&event);
            blSceneObject* object = static_cast<blSceneObject*>(event.m_pSender);
            if (object != nullptr) {
                blObjComponent* component = static_cast<blLevelObject*>(object->GetLevelObject())->GetComponent(kDecoratorComponent_Name);
                CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
                character->SetSpawnData(spawn);
                character->GetHeadDecorator()->Init();
                CheckTutorialArrow(static_cast<blLevelObject*>(object->GetLevelObject()));
                if (character->GetAttributeValue(ICharacter::kAttributeHealth) == 0)
                    character->Die();
            }
        } else {
            // bosses regenerate a tenth of their health per BossRegenOverride minutes away
            u32 elapsed = static_cast<u32>(BlSecondsSinceReferenceDate(0) - static_cast<f64>(spawn->regenTime));
            DEnemy::SEnemyDefinition* definition = DEnemy::GetEnemyDefinition(spawn->enemy);
            if (definition != nullptr && definition->bossRegen != 0) {
                u32 health = spawn->attributes[1];
                u32 maxHealth = spawn->attributes[0];
                if (health < maxHealth) {
                    u32 minutes = BlWeb_RemoteConstUIntVal(
                        blSingleton<blNetworkManager>::Instance()->GetWebInterface(), BlHash("BossRegenOverride"), 18);
                    int regen = static_cast<int>(static_cast<f64>(maxHealth) / 10.0 *
                        (static_cast<f64>(elapsed) / (static_cast<f64>(minutes) * 60.0)));
                    if (regen > 1) {
                        spawn->attributes[1] = BlMin(maxHealth, static_cast<u32>(regen) + health);
                        spawn->regenTime = static_cast<u32>(BlSecondsSinceReferenceDate(0));
                    }
                }
            }
        }
    }
    RefreshLocation();
}

// 001b4338
void EpisodeManager::FireNotifications()
{
    char text[0x100];
    BlNotifications_ClearAllNotifications();
    if (m_save.notificationsEnabled == 0)
        return;
    blSingleton<ZFEventManager>::Instance()->CreateEventLocalNotifications();
    for (u32 i = 0; i < m_pQuests->GetNumActiveTodoGroups(); i++) {
        const blQuestTodoGroup* group = m_pQuests->GetTodoGroupAtIndex(i);
        u32 seconds = BlQuests_SecondsUntilExpiry(m_pQuests->GetQuestHandle(), group);
        if (seconds == 0xffffffff || seconds <= 5400)
            continue;
        BlStrPrintf(__FILE__, __LINE__, text, 0x100,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "You only have 1 hour left to finish \"%s\"!", 0x100),
            group->title);
        if (group->unknown64 == 0) {
            BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + static_cast<f64>(seconds - 3600),
                text, blSingleton<blStringManager>::Instance()->GetLocalizedString("Play ZAMF", 0x81), nullptr, 0, 0);
        }
    }
    if (m_pPlayer->GetAttributeValue(ICharacter::kAttributeLevel) < 7) {
        BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + 86400.0,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "There are zombies everywhere! Violet needs your help!", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Head back", 0x81), nullptr, 0, 0);
    } else {
        BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + 86400.0,
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "Your health & energy are full! Come smack some zombies!", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Play ZAMF", 0x81), nullptr, 0, 0);
    }
    BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + 172800.0,
        blSingleton<blStringManager>::Instance()->GetLocalizedString(
            "Don\u2019t let zombies eat your friends! Come back soon!", 0x81),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Play ZAMF", 0x81), nullptr, 0, 0);
    BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + 604800.0,
        blSingleton<blStringManager>::Instance()->GetLocalizedString(
            "Violet says you\u2019re a coward. You gonna take that?", 0x81),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("Play ZAMF", 0x81), nullptr, 0, 0);
    int missing = m_pPlayer->GetAttributeValue(ICharacter::kAttributeMaxEnergy) -
                  m_pPlayer->GetAttributeValue(ICharacter::kAttributeEnergy);
    if (missing > 0) {
        u32 seconds = m_pPlayer->GetEnergyRegenRate() * missing;
        if (seconds > 600) {
            BlNotifications_ScheduleNotification(BlSecondsSinceReferenceDate(1) + static_cast<f64>(seconds),
                blSingleton<blStringManager>::Instance()->GetLocalizedString(
                    "Your energy is full! Come smash zombies and find more stuff", 0x81),
                blSingleton<blStringManager>::Instance()->GetLocalizedString("Lets Go!", 0x81), nullptr, 0, 0);
        }
    }
}

// 001ba4c4
void EpisodeManager::SaveEpState()
{
    SEpisodeSaveData* save = GetActiveEpisodeSaveData();
    if (save == nullptr) {
        m_pQuests->SaveQuests();
        return;
    }
    int* value = nullptr;
    u32 key = 0;
    u32 count = 0;
    while (m_pLabels->IterationHasNext(value)) {
        value = m_pLabels->IterationNext(value, &key);
        if (m_pLabels->GetItem(key) != nullptr)
            save->labels[count++] = key;
    }
    if (count < 64)
        save->labels[count] = 0;

    value = nullptr;
    key = 0;
    count = 0;
    while (m_pVariables->IterationHasNext(value)) {
        value = m_pVariables->IterationNext(value, &key);
        save->variables[count].name = key;
        save->variables[count].value = *value;
        count++;
    }
    if (count < 256) {
        save->variables[count].name = 0;
        save->variables[count].value = 0;
    }

    value = nullptr;
    key = 0;
    count = 0;
    while (m_pTutorialArrows->IterationHasNext(value)) {
        value = m_pTutorialArrows->IterationNext(value, &key);
        if (m_pTutorialArrows->GetItem(key) != nullptr)
            save->tutorialArrows[count++] = key;
    }
    if (count < 10)
        save->tutorialArrows[count] = 0;
    m_pQuests->SaveQuests();
}

// 001ba300
void EpisodeManager::OnSaveNeeded(blEvent* event)
{
    blGameState* gameplay = blSingleton<GameplayState>::Instance();
    if (blSingleton<blStateManager>::Instance()->CurrentState() != gameplay)
        return;
    u32 elapsed = static_cast<u32>(BlSecondsSinceReferenceDate(0) - static_cast<f64>(m_unknown719b4));
    blSingleton<blTimer>::Instance()->RemoveDelay<EpisodeManager>(this, &EpisodeManager::OnSaveNeeded, nullptr);
    if (elapsed < 5) {
        // at most one save every 5 seconds
        blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(5000 - elapsed * 1000, this,
            &EpisodeManager::OnSaveNeeded, nullptr, 0);
    } else if (GetApp()->m_97c != 0) {
        blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(10, this, &EpisodeManager::OnSaveNeeded, nullptr, 0);
    } else {
        GetApp()->SaveGame(0);
        m_forceSave = 0;
        m_unknown719b4 = static_cast<u32>(BlSecondsSinceReferenceDate(0));
        blSingleton<blTimer>::Instance()->AddDelay<EpisodeManager>(30000, this, &EpisodeManager::OnSaveNeeded,
            nullptr, 0);
    }
}

// 001c2c28: places a saved spawn (its save record found or made by a summed id), unless it is the safe house's
// zombie event and the safe house is held. Dead spawns respawn after their timer; living bosses regenerate a tenth
// of their health per 10 minutes away. The scene object and save record go back in the event.
void EpisodeManager::SpawnObject(blEvent* event)
{
    SpawnEvent* spawn = static_cast<SpawnEvent*>(event);
    SPlayerSaveData* player = m_pPlayer->GetSaveData();
    if (player == nullptr)
        return;
    SafeHouse* house = GetSafeHouse(m_currentLocation);
    if (event->m_type == 0x138a && house != nullptr && house->GetSaveData()->unknown4 != 0)
        return;
    blSingleton<LocationManager>::Instance();
    SLocationSaveData* location = blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData();
    if (location == nullptr)
        return;
    u32 id = spawn->m_metatype + spawn->m_unknown14 + spawn->m_unknownC + location->location + player->episode;
    SSpawnSaveData* save = nullptr;
    for (u32 i = 0; i < location->spawnCount; i++) {
        SSpawnSaveData& entry = location->spawns[i];
        if (entry.id != id)
            continue;
        if (entry.unknown14 == 0) {
            if ((intptr_t)spawn->m_pSave != -1) {
                if (entry.unknown8 == 0) {
                    location->spawns.RemoveAt(i);
                    location->spawnCount--;
                    return;
                }
                if ((f64)entry.unknown8 > BlSecondsSinceReferenceDate(0))
                    return;
                if (entry.unknown1C == 0)
                    return;
            }
            entry.unknown20 = 1;
            entry.unknown14 = 1;
            entry.regenTime = entry.unknown8;
            entry.unknown8 = 0;
            entry.unknown4 = 0;
        } else {
            u32 away = (u32)(BlSecondsSinceReferenceDate(0) - (f64)entry.regenTime);
            DEnemy::SEnemyDefinition* definition = DEnemy::GetEnemyDefinition(entry.enemy);
            if (definition != nullptr && definition->bossRegen != 0) {
                u32 health = entry.attributes[1];
                u32 maxHealth = entry.attributes[0];
                if (health < maxHealth) {
                    int gained = (int)(((f64)maxHealth / 10.0) * ((f64)away / 600.0));
                    if (gained > 1)
                        entry.attributes[1] = BlMin(maxHealth, (u32)gained + health);
                }
            }
        }
        entry.regenTime = (u32)BlSecondsSinceReferenceDate(0);
        save = &entry;
        break;
    }
    if (save == nullptr) {
        save = &location->spawns[location->spawnCount++];
        save->unknown14 = 1;
        save->unknown10 = spawn->m_unknownC;
        save->unknownC = spawn->m_unknown14;
        save->id = id;
        save->regenTime = (u32)BlSecondsSinceReferenceDate(0);
        save->unknown4 = 0;
    }
    u32 atlas = kZAMF_SceneAtlas;
    if (event->m_type == 0x138a) {
        // the safe house zombie is not made again while it is in the zombie pool.
        blObjectManager::LevelObjectPool* pool = blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Zombie);
        blLevelObject* object = nullptr;
        while (pool->IterationHasNext(object)) {
            object = pool->IterationNext(object);
            if (object->GetLootID() == id)
                return;
        }
    }
    blLevelObject* object = blSingleton<ObjectFactory>::Instance()->Create(spawn->m_metatype, spawn->m_unknown14,
        kZAMF_DefaultMaterial, atlas, id, 0, 0);
    if (object == nullptr)
        return;
    object->SetLootID(id);
    blSceneObject* scene = object->GetSceneObject();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, spawn->m_unknownC, scene);
    event->m_pSender = scene;
    event->m_pUserData = save;
}

// 001c297c
void EpisodeManager::HandleTutorialZombie(int enable)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blLevelObject* zombie = nullptr;
    blDynamicPool<blLevelObject, 524288>* pool = static_cast<blDynamicPool<blLevelObject, 524288>*>(
        blSingleton<blObjectManager>::Instance()->GetObjectPool(kMetatype_Zombie));
    while (pool->IterationHasNext(zombie)) {
        zombie = pool->IterationNext(zombie);
        blSceneObject* scene = zombie->GetSceneObject();
        if (enable == 0) {
            effects->RemoveButton(scene, 0xfffffffe);
            blObjComponent* component =
                static_cast<blLevelObject*>(scene->GetLevelObject())->GetComponent(kDecoratorComponent_Name);
            CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
            character->GetHeadDecorator()->As<DEnemy>(nullptr)->Init();
            SetVariable(BlHash("red_help"), 2, 0);
        } else {
            effects->RemoveButton(scene, 0xffffffff);
            effects->MakeButtonColoured<EpisodeManager>(scene, 0xfffffffe, 0xfffffffe, this,
                &EpisodeManager::OnTouchTutorialZombie, BlHash("tutorial_zombie"), nullptr, 0);
        }
    }
}

// 001b5710
SFriendData* EpisodeManager::SelectFriendForScene()
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    u32 count = multiplayer->NumAvailableFriends();
    void* cooldowns = GetApp()->GetGlobalCooldownManager();
    SFriendData* chosen = nullptr;
    blMutableArray<u32> ready;
    blMutableArray<u32> waiting;
    if (count == 0)
        return nullptr;
    for (u32 i = 0; i < count; i++) {
        SFriendData* data = multiplayer->GetAvailableFriendData(i);
        u32 hash = BlHash(data->name);
        if (!BlCooldownManager_DoesCooldownExist(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID, hash))
            ready.PushBack(i);
        else if (!BlCooldownManager_IsCooldownAvailable(cooldowns, ZFMultiplayer::kFriendHelpRequestCooldownGroupID,
                     hash))
            waiting.PushBack(i);
        else
            ready.PushBack(i);
    }
    u32 readyCount = ready.GetNumItems();
    if (readyCount != 0 && readyCount <= count) {
        u32 index = ready[BlRandom_NextUInt(0, readyCount - 1)];
        chosen = multiplayer->GetFriendData(index);
    } else {
        // everyone is cooling down: take the one ready soonest
        u32 waitingCount = waiting.GetNumItems();
        if (waitingCount != 0) {
            f32 best = 3.4028235e38f;
            u32 bestIndex = count;
            for (u32 i = 0; i < waitingCount; i++) {
                u32 index = waiting[i];
                SFriendData* data = multiplayer->GetFriendData(index);
                f32 left = BlCooldownManager_GetCooldownTimeLeft(cooldowns,
                    ZFMultiplayer::kFriendHelpRequestCooldownGroupID, BlHash(data->id));
                if (left < best) {
                    best = left;
                    bestIndex = index;
                }
            }
            chosen = multiplayer->GetFriendData(bestIndex);
        }
    }
    return chosen;
}

// 001b7500: the quest object id for a move point sprite.
static u32 L_GetQuestObjectIDFromObjHash(u32 hash)
{
    if (BlHash("movement_left") == hash)
        return BlHash("movement_quest_left");
    if (BlHash("movement_right") == hash)
        return BlHash("movement_quest_right");
    if (BlHash("movement_up") == hash)
        return BlHash("movement_quest_up");
    if (BlHash("movement_down") == hash)
        return BlHash("movement_quest_down");
    if (BlHash("movement_exit_left") == hash)
        return BlHash("movement_quest_left");
    if (BlHash("movement_exit_right") == hash)
        return BlHash("movement_quest_right");
    if (BlHash("movement_enter") == hash || BlHash("movement_safehouse") == hash ||
        BlHash("movement_merchant") == hash || BlHash("movement_medstation") == hash ||
        BlHash("movement_workshop") == hash || BlHash("movement_unknown") == hash)
        return BlHash("movement_quest_enter");
    return 0;
}

// 001b7784: swaps the move point at a location for its quest highlight object.
void EpisodeManager::HighlightMovePoint(u32 location)
{
    int found = 0;
    blLevelObject* old = nullptr;
    if (m_pMovePointObjects->ItemExists(location))
        old = *m_pMovePointObjects->GetItem(location);
    if (old == nullptr)
        return;
    u32 type = old->GetType();
    u32 resource = L_GetQuestObjectIDFromObjHash(type);
    if (resource == 0)
        return;
    m_movePointSwaps[m_movePointSwapCount].location = location;
    m_movePointSwaps[m_movePointSwapCount++].resource = type;
    SMovePointData* point = nullptr;
    u32 key = 0;
    while (m_pMovePoints->IterationHasNext(point)) {
        point = m_pMovePoints->IterationNext(point, &key);
        if (BlHash(point->location) == location) {
            found = 1;
            break;
        }
    }
    if (found == 0) {
        m_movePointSwapCount--;
        return;
    }
    blLevelObject* object = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Basic, resource,
        kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, 0);
    if (object == nullptr) {
        m_movePointSwapCount--;
        return;
    }
    blSceneObject* scene = object->GetSceneObject();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, point->sprite, nullptr);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, point->sprite,
        object->GetSceneObject());
    scene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    // blLevelObject::SetUID (001aaba8, inline) is not declared yet.
    object->m_uid = old->GetUID();
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->RemoveButton(old->GetSceneObject(), BlHash("ambient"));
    effects->RemoveButton(old->GetSceneObject(), BlHash("inactive ambient"));
    effects->MakeButton<EpisodeManager>(scene, BlHash("ambient"), BlHash("down state"), this,
        &EpisodeManager::OnTouchMovePoint, scene->GetUniqueID(), reinterpret_cast<void*>(static_cast<uintptr_t>(key)),
        0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<EpisodeManager>(scene, BlHash("inactive ambient"), BlHash("inactive ambient"), this,
        &EpisodeManager::OnTouchMovePoint, scene->GetUniqueID() + 1,
        reinterpret_cast<void*>(static_cast<uintptr_t>(key)), 0, 0, blEffectManager::kDefaultButtonSound);
    effects->DisableButton(scene, BlHash("inactive ambient"), 0);
    scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("ambient"), 0);
    old->Recycle();
    m_pMovePointObjects->SetItem(location, object);
    if (!IsMovePointReachable(object->GetSceneObject())) {
        effects->DisableButton(scene, BlHash("ambient"), 0);
        effects->EnableButton(scene, BlHash("inactive ambient"));
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("inactive ambient"), 0);
    }
    CheckTutorialArrow(object);
}

// 003988c0: how far off the marker the player runs in from
static const int s_runInOffset = 122;

// 001b8244: puts the player on a marker sprite and scrolls the scene to it.
void EpisodeManager::PlacePlayer(u32 marker)
{
    blSceneObject* player = m_pPlayer->GetSceneObject();
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pCurrentScene, marker, player);
    blRect bounds = m_pCurrentScene->GetSpriteBounds(marker, kZAMF_SceneAtlas);
    if (!BlFloatEqu(m_playerX, 0.0f, 0.1f)) {
        // kept over a reload
        m_pPlayer->GetSceneObject()->SetPosition(m_playerX, 0.0f);
    } else if (!player->IsAnimationQueued()) {
        // run in from the side
        player->SetX(static_cast<f32>(-s_runInOffset * (player->IsFlippedX() ? 1 : -1)));
        player->QueueAnimation(kPlayer_EndRunAnimation,
            static_cast<f32>((player->IsFlippedX() ? 1 : -1) * s_runInOffset), 1,
            static_cast<blSceneObject::EBl2DAnim_State>(0), 0xffffffff);
    }
    m_playerX = 0.0f;
    f32 x = m_maxScroll - (player->GetPosition().x + bounds.min.x + (bounds.max.x - bounds.min.x) / 2.0f) +
            m_pCurrentScene->GetWidth() * 0.375f;
    if (m_maxScroll < x)
        x = m_maxScroll;
    else if (m_minScroll > x)
        x = m_minScroll;
    m_pCurrentScene->SetX(x);
    static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud))->Refresh();
}

// 001bfbb8: the scene scrolls by touch between the screen's right edge and its left edge.
void EpisodeManager::SetupScrollTarget()
{
    m_pCurrentScene->AddEventCallback<EpisodeManager>(100, this, &EpisodeManager::TouchScene, nullptr);
    m_pCurrentScene->AddEventCallback<EpisodeManager>(102, this, &EpisodeManager::TouchScene, nullptr);
    IGame::GetGrandParent()->AddEventCallback<EpisodeManager>(101, this, &EpisodeManager::TouchScene, nullptr);
    m_pCurrentScene->SetPosition(m_pCurrentScene->GetWidth() / 2.0f, m_pCurrentScene->GetRealHeight() / 2.0f);
    m_maxScroll = m_pCurrentScene->GetWidth() * 0.5f;
    m_minScroll = static_cast<f32>(BlGraphics_GetScreenWidth()) - m_pCurrentScene->GetWidth() * 0.5f;
    m_pCurrentScene->FlipY();
    m_touching = 0;
    m_scrolling = 0;
}

// 001bfd50: drags the scene; the drag feeds the scroll momentum Update runs down.
void EpisodeManager::TouchScene(blEvent* event)
{
    if (m_pCurrentScene == nullptr || m_scrollEnabled == 0)
        return;
    blTouchEvent* touch = static_cast<blTouchEvent*>(event);
    if (event->m_type == 101) {
        m_touching = 0;
        m_enemyTouchIgnored = 0;
    } else if (event->m_type == 102) {
        if (blSingleton<zfCombatController>::Instance()->IsActive() ||
            blSingleton<zfChatController>::Instance()->IsActive(0))
            return;
        if (BlVec2_DistanceBetweenPointsSq(m_lastTouch, touch->m_position) >= 100.0f)
            m_enemyTouchIgnored = 1;
        f32 delta = touch->m_position.x - m_lastTouch.x;
        if (!(static_cast<f32>(200) < delta) && !(-delta > static_cast<f32>(200))) {
            m_lastTouch.x = touch->m_position.x;
            f32 x = m_pCurrentScene->GetPosition().x + delta;
            f32 moved = delta;
            if (m_maxScroll < x) {
                x = m_maxScroll;
                moved = 0.0f;
            } else if (m_minScroll > x) {
                x = m_minScroll;
                moved = 0.0f;
            }
            m_pCurrentScene->SetX(x);
            blVec2 offset = {0.0f, 0.0f};
            offset.x = moved;
            blSingleton<blEmitterManager>::Instance()->TranslationTest(offset);
            m_scrollVelocity = m_scrollVelocity * 0.72f + 0.42f * delta / PortFrame_Scale();
            if (m_scrollVelocity > static_cast<f32>(120))
                m_scrollVelocity = static_cast<f32>(120);
            else if (m_scrollVelocity < static_cast<f32>(-120))
                m_scrollVelocity = static_cast<f32>(-120);
            m_scrolling = 1;
            return;
        }
        // a jump this big is a new finger
        m_lastTouch.x = touch->m_position.x;
    } else if (event->m_type == 100) {
        if (blSingleton<zfCombatController>::Instance()->IsActive() ||
            blSingleton<zfChatController>::Instance()->IsActive(0) || m_touching != 0)
            return;
        m_touching = 1;
        m_lastTouch = touch->m_position;
    }
}

// 001c02c0: in a safe house, shows the four fortified doors and windows and makes the location safe.
void EpisodeManager::Fortify()
{
    char name[0x80];
    if (!IsInSafeHouse())
        return;
    BlStrCpy(m_pLocationSubtext, "", 0x80);
    for (u32 i = 0; i < 4; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "fort_door%u_marker", i);
        blSceneObject* sprite = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(
            m_pCurrentScene->GetUniqueID(), BlHash(name));
        if (sprite != nullptr) {
            sprite->SetVisible(1);
            sprite->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("animation"), 1);
        }
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "fort_window%u_marker", i);
        sprite = blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(m_pCurrentScene->GetUniqueID(),
            BlHash(name));
        if (sprite != nullptr) {
            sprite->SetVisible(1);
            sprite->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), BlHash("animation"), 1);
        }
    }
    EstablishSafeZone();
}

// 001c474c: closes the episode and returns the state to go to: the gameplay state when a shelved episode was
// restored after an event episode (unless forced), else the main menu.
blGameState* EpisodeManager::QuitCurrentEpisode(int force)
{
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    blSingleton<ZFTaskManager>::Instance()->Reset();
    m_pQuests->GetTodoHud()->ClearAll(0);
    blSingleton<LootManager>::Instance()->CollectAll();
    ClearCurrentEpisode();
    DEnemy::SetLocked(0);
    SetGameActive(0);
    m_pQuests->ReleaseCurrentChats();
    blSingleton<EpisodeManager>::Instance()->ForceSave();
    u32 event = blSingleton<ZFEventManager>::Instance()->GetEventByEpisodeName(BlHash(m_episodeName));
    if (event != 0 && force == 0 && RestoreShelvedEpisodeSaveData()) {
        SetCurrentEpisode(m_save.players[0].episodes[0].episode);
        SetGameActive(1);
        m_unknown83960 = 1;
        return blSingleton<GameplayState>::Instance();
    }
    return blSingleton<MainMenuState>::Instance();
}

// 001bf9d8: fades to the map when nothing else is up and the player is alive.
void EpisodeManager::OpenMap()
{
    if (blSingleton<zfChatController>::Instance()->IsActive(0))
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive() || m_episodeCompleted != 0 || m_inBetweenScenes != 0 ||
        m_inFullScreenUI != 0 || IsEnteringFullScreenUI())
        return;
    if (!GetPlayer()->IsAlive())
        return;
    SetEnteringFullScreenUI(1);
    m_inFullScreenUI = 1;
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(0);
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudOut();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideOut();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideOut();
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(m_pCurrentScene, 250,
        static_cast<blTweener::ETweenProgress_Style>(0));
    tween = tween->TweenFade(1.0f);
    tween->WithCallback(blStateManager::PushTransitionCallback, blSingleton<MapState>::Instance());
}

// slides the huds out for a full screen ui (the original repeats this in each caller).
static void L_SlideOutHuds(int defaultInstant)
{
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(defaultInstant);
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudOut();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideOut();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideOut();
}

// 001bd018: a merchant's "open" action fades to the inventory state with that merchant.
void EpisodeManager::OpenShopMenu(u32 merchant, u32 action)
{
    InventoryState* inventory = blSingleton<InventoryState>::Instance();
    DMerchant* shop = *m_pMerchants->GetItem(merchant);
    if (BlHash("open") != action || m_inFullScreenUI != 0 || m_inBetweenScenes != 0 || IsEnteringFullScreenUI())
        return;
    SetEnteringFullScreenUI(1);
    m_inFullScreenUI = 1;
    inventory->SetMerchant(shop, 0);
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(GetCurrentScene(), 250,
        static_cast<blTweener::ETweenProgress_Style>(0));
    tween = tween->TweenFade(1.0f);
    tween->WithCallback(blStateManager::PushTransitionCallback, inventory);
    blSingleton<zfChatController>::Instance()->StateSwitched();
    L_SlideOutHuds(1);
}

// 001bf764: from gameplay the settings are pushed; from another full screen ui they replace it.
void EpisodeManager::OpenSettings()
{
    if (m_episodeCompleted != 0 || m_inBetweenScenes != 0 || IsEnteringFullScreenUI())
        return;
    if (blSingleton<zfCombatController>::Instance()->IsActive())
        return;
    if (blSingleton<zfChatController>::Instance()->IsActive(0))
        return;
    if (!GetPlayer()->IsAlive())
        return;
    SetEnteringFullScreenUI(1);
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudOut(0);
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr) {
        todoHud->CloseTodoOrSocial();
        todoHud->SlideHudOut();
    }
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideOut();
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->SlideHudOut();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideOut();
    if (m_inFullScreenUI == 0) {
        blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(m_pCurrentScene, 250,
            static_cast<blTweener::ETweenProgress_Style>(0));
        tween = tween->TweenFade(1.0f);
        tween->WithCallback(blStateManager::PushTransitionCallback, blSingleton<SettingsState>::Instance());
    } else {
        blSceneObject* scene = blSingleton<blStateManager>::Instance()->CurrentState()->GetMainScene();
        blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(scene, 250,
            static_cast<blTweener::ETweenProgress_Style>(0));
        tween = tween->TweenFade(1.0f);
        tween->WithCallback(blStateManager::ChangeTransitionCallback, blSingleton<SettingsState>::Instance());
    }
    m_inFullScreenUI = 1;
}

// the character decorator of a level object (its component sits 0x198 into the character on ARM).
static CharacterBase* L_GetCharacter(blLevelObject* object)
{
    blObjComponent* component = object->GetComponent(kDecoratorComponent_Name);
    if (component == nullptr)
        return nullptr;
    return static_cast<CharacterBase*>(component);
}

// 001afa84: makes the player character once, from its save or (a new game) from the config table's starting
// values, then loads the slot costs, tasks and customizations. Returns the character.
CharacterBase* EpisodeManager::CreatePlayer()
{
    if (m_pPlayer != nullptr)
        return m_pPlayer->As<CharacterBase>(nullptr);
    blLevelObject* object = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_Player, BlHash("default"),
        kZAMF_DefaultMaterial, kZAMF_CharacterAtlas, 0, 0, 0);
    CharacterBase* character = L_GetCharacter(object);
    m_pPlayer = static_cast<DPlayer*>(character->GetHeadDecorator());
    object->GetSceneObject()->SetTouchable(0);
    SPlayerSaveData* save = nullptr;
    if (m_save.unknown94 != 0)
        save = &m_save.players[0];
    if (save == nullptr) {
        save = &m_save.players[m_save.unknown94++];
        save->unknownD0 = 1;
        save->unknownDC = 1;
        save->unknown2FAB0 = 0;
        m_unknown719a0 = 1;
        blSingleton<blNetworkManager>::Instance()->GetGameCenterName();
        BlStrCpy(save->name, "", sizeof(save->name));
        save->nameHash = BlHash(save->name);
        save->male = 1;
    } else {
        m_unknown719a0 = 0;
    }
    m_unknown71658 = save->nameHash;
    m_pPlayer->SetSaveData(save);
    // CharacterWrapper::AsHead (0016d5b4): the head decorator of the character.
    m_pPlayer->As<CharacterBase>(nullptr)->GetHeadDecorator()->Init();
    object->SetLocked();
    const u8* config = reinterpret_cast<const u8*>(&m_configTable);
    if (BlCompareVersionStrings(BlGetOSVersion(), "7.0.0") < 0)
        BlMemCpy(m_save.unknown41AD4, config + 0x6c, 0x204);
    else
        BlMemCpy(m_save.unknown41AD4, config + 0x270, 0x204);
    if (m_unknown719a0 != 0) {
        // a new player starts with the config table's values.
        character->SetAttribute(ICharacter::kAttributeHealth, m_configTable.values[0]);
        character->SetAttribute(ICharacter::kAttributeMaxHealth, m_configTable.values[0]);
        character->SetAttribute(ICharacter::kAttributeEnergy, m_configTable.values[1]);
        character->SetAttribute(ICharacter::kAttributeMaxEnergy, m_configTable.values[1]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(2), m_configTable.values[2]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(3), m_configTable.values[3]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(5), m_configTable.values[4]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(10), m_configTable.values[5]);
        save->boughtCash = BlPermData_GetUInt(BlHash("boughtCash"));
        character->SetAttribute(ICharacter::kAttributeCash,
            save->boughtCash < m_configTable.values[6] ? m_configTable.values[6] : save->boughtCash);
        save->boughtSkulls = BlPermData_GetUInt(BlHash("boughtGold"));
        m_save.gold = save->boughtSkulls;
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xb), m_configTable.values[7]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xc), m_configTable.values[8]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xd), m_configTable.values[9]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xe), m_configTable.values[10]);
        BlMemCpy(save->petBonusScale, &m_configTable.values[0xb], 0x14);
        m_pPlayer->SetPlayerLevel(1);
        m_pPlayer->GenerateUUID();
        if (!BlPermData_VarExists(BlHash("boughtCash")))
            BlNanigans_TrackInstall(save->uuid);
    }
    blSingleton<blNetworkManager>::Instance()->SetAccountIDSource(m_pPlayer->GetUUID());
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    BlResourceMgr_LoadBlFile("slot_cost_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    const u32* row = (const u32*)BlMutableBuffer_GetData(buffer);
    blGuardedArray<zamf::SSlotCost, 2> equipmentCosts;
    for (u32 i = 0; i < 2; i++) {
        equipmentCosts[i].values[0] = row[0];
        equipmentCosts[i].values[1] = row[1];
        row += 2;
    }
    m_pPlayer->SetEquipmentSlotCosts(&equipmentCosts);
    blGuardedArray<zamf::SSlotCost, 64> inventoryCosts;
    for (u32 i = 0; i < 0x17; i++) {
        inventoryCosts[i].values[0] = row[0];
        inventoryCosts[i].values[1] = row[1];
        row += 2;
    }
    m_pPlayer->GetInventory()->SetInventorySlotCosts(&inventoryCosts);
    if (m_unknown719a0 != 0) {
        // a new player gets the free slots (the leading rows with no cost).
        u32 free = 0;
        for (u32 i = 0; i < 0x17; i++) {
            if (inventoryCosts[i].values[1] != 0 || inventoryCosts[i].values[0] != 0)
                break;
            free++;
        }
        m_pPlayer->GetInventory()->ExpandToSize(free);
    }
    BlMutableBuffer_Destroy(buffer);
    blSingleton<ZFTaskManager>::Instance()->Init(m_pPlayer);
    blSingleton<ZFTaskManager>::Instance()->AddTasks(0xffffffff);
    blSingleton<blStringManager>::Instance()->AddString(BlHash("playername"), m_pPlayer->GetName(), 0);
    blSingleton<CustomizationManager>::Instance()->MarkAllNonPremiumCustomizationsAsPurchased();
    if (m_pPlayer->GetSaveData()->unknown2FAB0 != 0 && blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive()) {
        void* playhaven = BlGetPlayHavenInstance();
        BlPlayHaven_RequestContentForPlacement(playhaven,
            m_pPlayer->HasMadeDecentPurchase() ? "game_launch_paid" : "game_launch");
    }
    m_pPlayer->SetEneryRegenRate(m_configTable.values[0x17]);
    m_pPlayer->SetHealthRegenRate(m_configTable.values[0x19]);
    if (m_unknown84 != 0) {
        blSingleton<CustomizationManager>::Instance()->Customize(character);
        m_unknown84 = 0;
    }
    m_pPlayer->SetMaxSkill(m_configTable.values[0x16]);
    m_pPlayer->SetSkillBaseResetCost(m_configTable.values[0x15]);
    return character;
}

// 001acd18: deletes the episode's quest and task save files; nothing on android.
static void L_DeleteEpisodeFiles(const char* quests, const char* tasks, int unknown)
{
}

// 001bc998: a new game: wipes achievements, daily rewards, the episode files, events, team and player, then makes
// a new player.
void EpisodeManager::ResetGameData()
{
    char quests[0x80];
    char tasks[0x80];
    blSingleton<AchievementManager>::Instance()->Reset();
    blSingleton<blooDailyRewardController>::Instance()->ResetRewards();
    u32 name = BlHash((const char*)GetActiveEpisodeSaveData()->unknown8);
    BlStrPrintf(__FILE__, __LINE__, quests, sizeof(quests), "quests-%u.sav", name);
    BlStrPrintf(__FILE__, __LINE__, tasks, sizeof(tasks), "tasks-%u.sav", name);
    L_DeleteEpisodeFiles(quests, tasks, 0);
    m_pPlayer->EmptyPlayerInventory();
    ClearCurrentEpisode();
    blSingleton<ZFEventManager>::Instance()->WipeData();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SetActiveEvent(0);
    blSingleton<blTeamManager>::Instance()->LeaveTeam(1);
    blSingleton<blStringManager>::Instance()->RemoveString(BlHash("playername"));
    blLevelObject* object = m_pPlayer->GetLevelObject();
    object->ClearLocked();
    object->Recycle();
    m_pPlayer = nullptr;
    blSingleton<blNetworkManager>::Instance()->ClearAccountIDSource();
    InitializeSaveData();
    CreatePlayer();
    BlCooldownManager_RemoveAll(GetApp()->GetGlobalCooldownManager());
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->Refresh();
    blSingleton<EpisodeManager>::Instance()->ForceSave();
}

// 001bbb50: logs the end, finishes the tutorial (first episode) extras, then fades to the summary.
void EpisodeManager::EndEpisode(blEvent* event)
{
    char name[0x20];
    blSingleton<zfCombatController>::Instance()->FastDeactivate();
    blSingleton<zfChatController>::Instance()->InstantCloseChat();
    u32 score = GetQuestManager()->GetCompletionPercent();
    LogPlayerStatsEvent("Ep_Complete", "Episode ID", static_cast<BlFlurryValType>(1), &GetActiveEpisodeSaveData()->episode,
        "score", static_cast<BlFlurryValType>(1), &score, nullptr, static_cast<BlFlurryValType>(1), nullptr);
    BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "Ep%u_End", GetActiveEpisodeSaveData()->episode + 1);
    LogPlayerGoalEvent(name, nullptr, static_cast<BlFlurryValType>(1), nullptr);
    if (m_tutorialEpisode != 0) {
        if (blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive()) {
            void* playhaven = BlGetPlayHavenInstance();
            BlPlayHaven_RequestContentForPlacement(playhaven,
                blSingleton<EpisodeManager>::Instance()->GetPlayer()->HasMadeDecentPurchase() ? "tutorial_end_paid"
                                                                                              : "tutorial_end");
        }
        BlMobileAppTracking_LogCustomEvent("tutorial_complete");
        BlNanigans_TrackTutorial(GetPlayerData()->uuid);
        BlTapjoyConnect_ActionComplete("8fe30bc6-c11b-4e4a-a044-a52289ee75d8");
        blSingleton<AchievementManager>::Instance()->SetGCAchievementProgress("ZAMF_INTRO", 1.0f);
        BlSessionM_LogAction("ZAMF_INTRO");
    }
    blSingleton<LootManager>::Instance()->CollectAll();
    m_pQuests->ClearQuestItems();
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(m_pCurrentScene, 250,
        static_cast<blTweener::ETweenProgress_Style>(0));
    tween = tween->TweenFade(1.0f);
    tween->WithCallback(EndEpisodeFadeComplete, blSingleton<SummaryStateNew>::Instance());
    m_episodeCompleted = 1;
    m_inBetweenScenes = 1;
    if (m_pPlayer != nullptr)
        m_pPlayer->GetSaveData()->unknown2FAB0 = 1;
    Hud* todo = blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todo != nullptr)
        todo->Hide();
    SetGameActive(0);
    if (blSingleton<ZFEventManager>::Instance()->GetEventByEpisodeName(BlHash(m_episodeName)) != 0)
        RestoreShelvedEpisodeSaveData();
}

// 001bd460: the first time a flag is seen its tutorial popup shows.
void EpisodeManager::CheckTutorialFlag(u32 flag)
{
    static const struct {
        u32 flag;
        const char* title;
        const char* body;
    } kTutorials[] = {
        {2, "tutorial_inventory_title", "tutorial_inventory_firstopen"},
        {1, "tutorial_map_title", "tutorial_map_firstopen"},
        {4, "tutorial_friends_title", "tutorial_friends_firstopen"},
        {8, "tutorial_goals_title", "tutorial_goals_firstopen"},
        {0x10, "tutorial_merchant_title", "tutorial_merchant_firstopen"},
        {0x20, "tutorial_fullInventory_title", "tutorial_pickupFullInventory_firstopen"},
        {0x400, "tutorial_event_title", "tutorial_event_body"},
    };
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if ((m_save.tutorialFlags & flag) != 0)
        return;
    m_save.tutorialFlags |= flag;
    // the original tests each flag in turn.
    for (const auto& tutorial : kTutorials) {
        if (tutorial.flag == flag) {
            blPopup* popup = blSingleton<blPopup>::Instance();
            const char* title = strings->GetString(BlHash(tutorial.title));
            popup->ShowOKPopup(title, strings->GetString(BlHash(tutorial.body)));
            return;
        }
    }
    if (flag == 0x800) {
        blPopup* popup = blSingleton<blPopup>::Instance();
        const char* title = strings->GetString(BlHash("tutorial_mission_title"));
        popup->ShowMissionPopup(title, strings->GetString(BlHash("tutorial_mission_body")));
    }
}

// a random damage type (the original repeats this switch twice).
static u32 L_RandomDamageType(u32 current)
{
    switch (BlRandom_NextUInt(0, 4)) {
    case 0:
        return s_damageNormal;
    case 1:
        return s_damageFire;
    case 2:
        return s_damageFrost;
    case 3:
        return s_damageElectric;
    case 4:
        return s_damagePoison;
    }
    return current;
}

// 001b9918: two different damage types for the mission.
void EpisodeManager::GenerateRandomTheme()
{
    m_save.missionTheme[1] = L_RandomDamageType(m_save.missionTheme[1]);
    m_save.missionTheme[0] = m_save.missionTheme[1];
    while (m_save.missionTheme[1] == m_save.missionTheme[0])
        m_save.missionTheme[0] = L_RandomDamageType(m_save.missionTheme[0]);
}

// 001b9a8c: a mission offered in the device language (bit order en de es fr it ja ko pt ru zh-Hans zh-Hant).
int EpisodeManager::HasValidMission()
{
    static const char* const kLanguages[] = {"en", "de", "es", "fr", "it", "ja", "ko", "pt", "ru", "zh-Hans",
        "zh-Hant"};
    if (m_pMissions->GetNumItems() == 0)
        return 0;
    for (u32 i = 0; i < m_pMissions->GetNumItems(); i++) {
        zamf::SMission& mission = (*m_pMissions)[i];
        for (u32 j = 0; j < 11; j++) {
            if (BlStrCmp(BlGetDeviceLanguage(), kLanguages[j]) == 0 && (mission.values[4] & (1u << j)) != 0)
                return 1;
        }
    }
    return 0;
}

// 001b9688: for the player's level, each of the four slots may give one random item of its list.
void EpisodeManager::GenerateMissionRewards()
{
    u32 level = GetPlayer()->GetPlayerLevel();
    LootManager::SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(GetPlayer()->GetSceneObject());
    u32 row = 0;
    for (;; row++) {
        if (row > 0x1d)
            return;
        if (m_missionRewards[row].level == level)
            break;
    }
    for (u32 slot = 0; slot < 4; slot++) {
        if (BlRandom_NextUInt(0, 99) >= m_missionRewards[row].slots[slot].chance)
            continue;
        char list[0x100];
        u32 items[0x14];
        u32 count = 0;
        BlStrCpy(list, m_missionRewards[row].slots[slot].items, sizeof(list));
        char* start = list;
        char* at = list;
        BlMemZero(items, 0x50);
        while (*at != '\0') {
            if (*at == ';') {
                *at = '\0';
                items[count++] = BlHash(start);
                start = at + 1;
                at = start;
            } else {
                at++;
            }
        }
        items[count] = BlHash(start);
        if (count != 0xffffffff) {
            u32 pick = BlRandom_NextUInt(0, count);
            u32 amount = m_missionRewards[row].slots[slot].amount;
            blVec2 position = GetPlayer()->GetSceneObject()->GetWorldPos(0);
            blSingleton<LootManager>::Instance()->AddLootItem(loot, items[pick], amount, 1, 1, position.x, 0);
            LogPlayerGoalEvent("mission_end", "reward_id", static_cast<BlFlurryValType>(1), &items[pick]);
        }
    }
}

// 001bbf70: clears the episode's progress (keeping the first location), then sets the starting labels and
// variables from the player and pets.
void EpisodeManager::ResetCurrentEpisode()
{
    blSingleton<ScriptManager>::Instance()->ResetAllScriptData();
    m_pQuests->ReleaseCurrentChats();
    SEpisodeSaveData* episode = GetActiveEpisodeSaveData();
    if (episode == nullptr)
        return;
    TodoHud* todo = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todo != nullptr) {
        todo->ClearActive();
        todo->ClearCalls();
    }
    GetQuestManager()->ResetQuestData();
    for (u32 i = 0; i < m_safeHouseCount; i++)
        m_safeHouses[i]->ClearSaveData();
    m_safeHouseCount = 0;
    BlMemZero(&episode->scoring, 0x54);
    blSingleton<ZFTaskManager>::Instance()->Reset();
    for (u32 i = 0; i < 16; i++) {
        SafeHouse::SSaveData& house = episode->safeHouses[i];
        house.unknown24 = 1;
        house.unknown8 = 0;
        house.unknown4 = 0;
    }
    for (u32 i = 1; i < 0x52; i++) {
        SLocationSaveData& location = episode->locations[i];
        location.location = 0;
        location.spawnCount = 0;
        location.unknown788 = 0;
        for (u32 j = 0; j < 8; j++) {
            SSpawnSaveData& spawn = location.spawns[j];
            spawn.unknown14 = 1;
            spawn.unknown10 = 0;
            spawn.unknownC = 0xffffffff;
            spawn.unknown8 = 0;
            spawn.regenTime = 0;
            spawn.unknown4 = 0;
            spawn.unknown1C = 0x14;
            spawn.unknown20 = 1;
            spawn.enemy = 0;
        }
        for (u32 j = 0; j < 12; j++) {
            SLootItemSaveData& loot = location.loot[j];
            loot.unknown0 = 0;
            loot.unknown4 = 0;
            loot.unknown8 = 0;
        }
    }
    m_pVariables->RemoveAll();
    m_pLabels->RemoveAll();
    SetLabel(BlHash("InitializeLocation"), 1);
    SetVariable(BlHash("player_level"), m_pPlayer->GetAttributeValue(ICharacter::kAttributeLevel), 0);
    u32 male = BlHash("player_male");
    SetVariable(male, m_pPlayer->As<CharacterBase>(nullptr)->GetGender() == 1, 0);
    // a new app version takes back the free energy goal.
    if ((u32)BlHash(BlGetAppVersion()) != BlPermData_GetUInt(BlHash("given_free_energy"))) {
        BlPermData_SetUInt(BlHash("given_free_energy"), 0);
        SetVariable(BlHash("goal_completed"), 0, 0);
    }
    SPlayerSaveData* save = m_pPlayer->GetSaveData();
    if (save == nullptr || GetPlayer()->GetSaveData()->petCount == 0 || Pet::GetActivePetData() == nullptr)
        return;
    u32 active = Pet::GetActivePetData()->id;
    u32 first = save->pets[0].id;
    u32 second = save->pets[1].id;
    if (first != 0)
        SetVariable(first, 1, 0);
    if (second != 0)
        SetVariable(second, 1, 0);
    if (active != 0) {
        SetVariable(BlHash("active_pet"), 1, 0);
        const char* name = GetPlayer()->GetActivePet()->GetBasicData()->name;
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("active_pet"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("active_pet"), name, 0);
    }
    if (GetPlayer()->GetSaveData()->petCount > 1) {
        // the reserve pet is the one that is not active.
        u32 reserve = first;
        if (first == active)
            reserve = second;
        SetVariable(BlHash("reserve_pet"), 1, 0);
        const Pet::SPetDefinition* reserveData = Pet::GetPetDataByID(reserve);
        if (reserveData != nullptr) {
            blSingleton<blStringManager>::Instance()->RemoveString(BlHash("reserve_pet"));
            blSingleton<blStringManager>::Instance()->AddString(BlHash("reserve_pet"), reserveData->name, 0);
        }
    }
}

// 001b9d28: restarts the episode keeping the current location, then picks a mission offered in the device language
// (random picks first, then in order after ten tries).
void EpisodeManager::StartRandomMission()
{
    static const char* const kLanguages[] = {"en", "de", "es", "fr", "it", "ja", "ko", "pt", "ru", "zh-Hans",
        "zh-Hant"};
    if (!HasValidMission()) {
        blSingleton<blPopup>::Instance()->ShowOKPopup(
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Missions", 0x81),
            blSingleton<blStringManager>::Instance()->GetLocalizedString(
                "There are currently no missions available to play, Please try again later", 0x81));
    }
    // an empty loop over the missions is left in the original.
    for (u32 i = 0; i < m_pMissions->GetNumItems(); i++) {
    }
    blSingleton<LocationManager>::Instance();
    static SLocationSaveData s_location; // a stack copy in the original
    memcpy(&s_location, blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData(), sizeof(s_location));
    ResetCurrentEpisode();
    SLocationSaveData* first = &GetActiveEpisodeSaveData()->locations[0];
    if (first != &s_location)
        memcpy(first, &s_location, sizeof(SLocationSaveData));
    GetActiveEpisodeSaveData()->locationCount = 1;
    u32 ordered = 0;
    u32 tries = 0;
    zamf::SMission* mission;
    for (;;) {
        u32 index = BlRandom_NextUInt(0, m_pMissions->GetNumItems() - 1);
        tries++;
        if (tries > 10) {
            if (ordered >= m_pMissions->GetNumItems()) {
                blSingleton<blPopup>::Instance()->ShowOKPopup(
                    blSingleton<blStringManager>::Instance()->GetLocalizedString("Missions", 0x81),
                    blSingleton<blStringManager>::Instance()->GetLocalizedString(
                        "There are currently no missions available to play, Please try again later", 0x81));
                return;
            }
            index = ordered++;
        }
        mission = &(*m_pMissions)[index];
        // retried while the device language is one the mission is not offered in.
        bool skip = false;
        for (u32 j = 0; j < 11 && !skip; j++) {
            if (BlStrCmp(BlGetDeviceLanguage(), kLanguages[j]) == 0 && (mission->values[4] & (1u << j)) == 0)
                skip = true;
        }
        if (!skip)
            break;
    }
    SetLabel(mission->values[0], 1);
    SetVariable(mission->values[1], 1, 0);
    SetVariable(BlHash("quest_given"), 1, 0);
    GenerateRandomTheme();
    SetVariable(BlHash("theme_active"), 1, 0);
    LogPlayerGoalEvent("mission_start", "quest_id", static_cast<BlFlurryValType>(1), &mission->values[1]);
}

// 001c3338: the merchant music, the action music, or the ambience of the location (outside: city music and zombie
// ambience in turn; inside: the safe house hub then the second ambience).
void EpisodeManager::ChooseAmbientAudio(int merchant, int action)
{
    blSoundManager* sound = blSingleton<blSoundManager>::Instance();
    static u32 s_city = BlHash("ZAMF_Ambient_City_Music.mp3"); // 0040e89c
    static u32 s_ambience1 = BlHash("ZAMF_ZombieAmbience1.mp3"); // 0040e8a0
    static u32 s_hub = BlHash("ZAMF_Safehouse_NPChub.mp3"); // 0040e8a4
    static u32 s_ambience2 = BlHash("ZAMF_ZombieAmbience2.mp3"); // 0040e8a8
    static u32 s_action = BlHash("ZAMF_InGameAction.mp3"); // 0040e8ac
    static u32 s_merchant = BlHash("ZAMF_MerchantShop.mp3"); // 0040e8b0
    if (merchant != 0) {
        sound->FadeOut(s_city, 1500);
        sound->FadeOut(s_ambience1, 1500);
        sound->FadeOut(s_hub, 1500);
        sound->FadeOut(s_ambience2, 1500);
        sound->FadeOut(s_action, 1500);
        sound->FadeIn(s_merchant, 3000, 1.0f, 1);
    } else if (action != 0) {
        sound->FadeOut(s_city, 1500);
        sound->FadeOut(s_ambience1, 1500);
        sound->FadeOut(s_hub, 1500);
        sound->FadeOut(s_ambience2, 1500);
        sound->FadeOut(s_merchant, 1500);
        sound->FadeIn(s_action, 3000, 1.0f, 1);
    } else if (IsLocationOutside(m_currentLocation)) {
        if (!sound->IsSoundPlaying(s_city) && !sound->IsSoundPlaying(s_ambience1)) {
            sound->FadeOut(s_hub, 1500);
            sound->FadeOut(s_ambience2, 1500);
            sound->FadeOut(s_action, 1500);
            sound->FadeOut(s_merchant, 1500);
            sound->FadeIn(s_ambience1, 3500, 1.0f, 0);
            sound->PlaySoundOnFinish(s_ambience1, s_city, 0);
            sound->PlaySoundOnFinish(s_city, s_ambience1, 1);
        }
    } else {
        if (!sound->IsSoundPlaying(s_hub) && !sound->IsSoundPlaying(s_ambience2)) {
            sound->FadeOut(s_city, 1500);
            sound->FadeOut(s_ambience1, 1500);
            sound->FadeOut(s_merchant, 1500);
            sound->FadeOut(s_action, 1500);
            sound->FadeIn(s_hub, 3500, 1.0f, 0);
            sound->PlaySoundOnFinish(s_hub, s_ambience2, 1);
        }
    }
}


// 001b8b20: the team mate with the most score to collect appears as an ally (1 when there is none).
int EpisodeManager::CreateEventAlly(blLevelObject* object, u32 type, zamf::SSceneObjectInfo* info)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    ZFEventManager::STeamAllyData* ally = events->GetMaximumCollectableTeamAllyData();
    if (ally == nullptr)
        return 1;
    u32 id = BlHash(ally->playerID);
    SHelpFriendSaveData* player = multiplayer->GetCachedPlayer(id);
    if (player == nullptr)
        return 1;
    blLevelObject* created = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_NPC, kZAMF_ObjectType_EventAlly,
        kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0, 0, id);
    if (created == nullptr)
        return 1;
    if (player != nullptr) {
        CharacterBase* character = L_GetCharacter(created);
        if (blSingleton<CustomizationManager>::Instance()->IsValid(&player->customization)) {
            character->SetCustomization(&player->customization);
            blSingleton<CustomizationManager>::Instance()->UpdateCustomizations(character, 0, 0);
        }
        blSingleton<blStringManager>::Instance()->RemoveString(BlHash("allyname"));
        blSingleton<blStringManager>::Instance()->AddString(BlHash("allyname"), player->name, 0);
    }
    SetVariable(BlHash("collectFromAlly"), 1, 0);
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* scene = m_pCurrentScene;
    render->RegisterBl2DSpriteReplacement(scene, BlHash(info->marker), created->GetSceneObject());
    return 0;
}

// 001b8cec: a friend helping in this episode (while under its friend limit) appears with their look and stats.
int EpisodeManager::CreateFriend(blLevelObject* object, u32 type, zamf::SSceneObjectInfo* info)
{
    ZFMultiplayer* multiplayer = blSingleton<ZFMultiplayer>::Instance();
    bool helping = multiplayer->NumAvailableFriends() != 0 && m_unknown8399c != 0 &&
        (u32)m_unknown839a0 < (u32)m_unknown8399c;
    SHelpFriendSaveData* data = nullptr;
    CharacterBase::SCustomization* customization = nullptr;
    blLevelObject* created = object;
    bool failed;
    if (helping) {
        data = multiplayer->GetHelpFriendSaveData();
        if (data->valid == 0 && data->level != 0)
            data = blSingleton<ZFMultiplayer>::Instance()->GetCachedPlayer(BlHash(data->uuid));
        if (data == nullptr || data->valid == 0 || data->level == 0) {
            failed = true;
        } else {
            customization = &data->customization;
            created = blSingleton<ObjectFactory>::Instance()->Create(kMetatype_NPC, type, kZAMF_DefaultMaterial,
                kZAMF_SceneAtlas, 0, 0, BlHash(data->id));
            failed = created == nullptr;
        }
    } else {
        failed = true;
    }
    if (failed)
        return 0;
    CharacterBase* character = L_GetCharacter(created);
    if (helping) {
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xb), data->attributes[0]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xc), data->attributes[1]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xd), data->attributes[2]);
        character->SetAttribute(static_cast<ICharacter::ECharacterAttribute_Type>(0xe), data->attributes[3]);
        character->SetAttribute(ICharacter::kAttributeLevel, data->level);
        if (data->level == 0)
            character->SetAttribute(ICharacter::kAttributeLevel, 1);
        if (data->level > 0x1e)
            character->SetAttribute(ICharacter::kAttributeLevel, 0x1e);
        if (!blSingleton<CustomizationManager>::Instance()->IsValid(customization)) {
            character->SetGender(1);
        } else {
            character->SetCustomization(customization);
            blSingleton<CustomizationManager>::Instance()->UpdateCustomizations(character, 0, 0);
            m_unknown839a0++;
        }
    }
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blSceneObject* scene = m_pCurrentScene;
    render->RegisterBl2DSpriteReplacement(scene, BlHash(info->marker), created->GetSceneObject());
    return 1;
}

// 001b15a8: the remote message of the day ("0" for none), as a store popup (dialog 1) or an OK popup; it comes back
// after its delay (a day by default).
void EpisodeManager::OnShowMOTD(blEvent* event)
{
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    const char* message = BlWeb_RemoteConstStringVal(web, BlHash("general_motd"), "0");
    web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    const char* title = BlWeb_RemoteConstStringVal(web, BlHash("general_motd_title"), "Message of the Day");
    if (BlHash(message) == BlHash("0"))
        return;
    web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 dialog = BlWeb_RemoteConstUIntVal(web, BlHash("general_motd_dialog"), 0);
    web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 delay = BlWeb_RemoteConstUIntVal(web, BlHash("general_motd_delay"), 86400);
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (dialog == 1) {
        blPopup::PopUpInformation info;
        BlStrCpy(info.title, strings->GetLocalizedString(title, 0x81), sizeof(info.title));
        BlStrCpy(info.text, strings->GetLocalizedString(message, 0x81), sizeof(info.text));
        BlStrCpy(info.option1Text, strings->GetLocalizedString("Cash", 0x81), sizeof(info.option1Text));
        BlStrCpy(info.option2Text, strings->GetLocalizedString("Gold", 0x81), sizeof(info.option2Text));
        info.currency1 = BlHash("gold");
        info.cost1 = 0;
        info.currency2 = BlHash("cash");
        info.cost2 = 0;
        blPopup::SetOption1Callback(&info, this, &EpisodeManager::OnOpenIAPCash, nullptr);
        blPopup::SetOption2Callback(&info, this, &EpisodeManager::OnOpenIAPGold, nullptr);
        blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(3), &info);
    } else {
        blSingleton<blPopup>::Instance()->ShowOKPopup(strings->GetLocalizedString(title, 0x81),
            strings->GetLocalizedString(message, 0x81));
    }
    blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("general_motd"), delay, this, &EpisodeManager::OnShowMOTD,
        0);
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &EpisodeManager::OnShowMOTD,
        (void*)(uintptr_t)BlHash("general_motd"));
}

// 001c0d60: a task on an object finished: completes its quest tasks, runs safe house and script tasks, recovers
// the death pack, or drops the object's loot (currencies by chance, a rare spawn, event currency, scavenge goal
// items and the task's weighted loot), then schedules the task to come back.
void EpisodeManager::TaskCompleted(u32 object, u32 task, u32 unknown, STaskDefinition* definition)
{
    m_pQuests->TaskCompleted(object, unknown);
    m_pQuests->TaskCompleted(task, unknown);
    if (definition->questName == 0)
        m_pQuests->TaskCompleted(definition->name, unknown);
    else
        m_pQuests->TaskCompleted(definition->questName, unknown);
    SetTutorialArrow(kMetatype_Structure, object, 0);
    SafeHouse* house = GetSafeHouse(m_currentLocation);
    if (house != nullptr) {
        if (task == kZAMF_TaskFortification)
            return;
        if (task == kZAMF_TaskRepairMedkitVendor) {
            house->RepairMedkitStation(1);
            return;
        }
        if (task == kZAMF_TaskRepairWeaponStation) {
            house->RepairWeaponStation(1);
            return;
        }
        if (task == kZAMF_TaskMedkitVendor) {
            house->UseMedkitStation(nullptr);
            return;
        }
        if (task == kZAMF_TaskOpenWeaponStation) {
            house->OpenRepairWeaponStation(nullptr);
            return;
        }
    }
    blGameObject* scene = nullptr;
    if (task == kZAMF_TaskScripted) {
        u32 marker = definition->marker;
        u32 script = blSingleton<ScriptManager>::Instance()->ScriptNameByMarker(marker);
        if (script != 0) {
            blSingleton<ScriptManager>::Instance()->Update(script, definition);
            if (BlHash("helicopter_script") == script)
                return;
            if (BlHash("halloween_script") == script || BlHash("christmas_script") == script)
                scene = blSingleton<GenericScript>::Instance()->GetSceneForMarker(marker);
        }
    }
    if (BlHash("deathloot") == task) {
        char name[0x80];
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "Recover pack");
        if (definition->name == BlHash(name)) {
            SLocationSaveData* location = nullptr;
            SEpisodeSaveData* episode = GetActiveEpisodeSaveData();
            for (u32 i = 0; i < 0x52 && location == nullptr; i++) {
                if (m_currentLocation == episode->locations[i].location)
                    location = &episode->locations[i];
            }
            location->deathCash = 0;
            blSceneObject* pack = (*m_pLootObjects->GetItem(object))->GetSceneObject();
            LootManager* loot = blSingleton<LootManager>::Instance();
            LootManager::SLoot* container = loot->CreateLootContainer(m_pPlayer->GetSceneObject());
            int amount = BlRandom_NextInt(definition->cashMin, definition->cashMax);
            blVec2 position = pack->GetWorldPos(1);
            blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardCash, amount, 1, position.x, 0);
            blSingleton<ZFTaskManager>::Instance()->KillTask(static_cast<ETaskCategory>(0), definition->name);
            return;
        }
    }
    if (m_pLootObjects == nullptr || m_pLootObjects->GetNumItems() == 0)
        return;
    m_save.players[0].episodes[0].scoring.values[1]++;
    blLevelObject** entry = m_pLootObjects->GetItem(object);
    blLevelObject* level = nullptr;
    if (entry == nullptr && scene == nullptr)
        return;
    if (entry != nullptr && scene == nullptr) {
        level = *entry;
        scene = level->GetSceneObject();
    }
    if (definition->timesCompleted == 1)
        m_pQuests->ObjectLooted();
    scene->SetTouchable(0);
    LootManager::SLoot* container = blSingleton<LootManager>::Instance()->CreateLootContainer((blSceneObject*)scene);
    blVec2 position = ((blSceneObject*)scene)->GetWorldPos(1);
    if (definition->cashChance >= BlRandom_NextFloat(0.0f, 1.0f)) {
        int amount = BlRandom_NextInt(definition->cashMin, definition->cashMax);
        blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardCash, amount, 1, position.x, 0);
    }
    if (definition->energyChance >= BlRandom_NextFloat(0.0f, 1.0f)) {
        int amount = BlRandom_NextInt(definition->energyMin, definition->energyMax);
        blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardEnergy, amount, 1, position.x,
            0);
    }
    if (definition->xpChance >= BlRandom_NextFloat(0.0f, 1.0f)) {
        int amount = BlRandom_NextInt(definition->xpMin, definition->xpMax);
        blSingleton<LootManager>::Instance()->AddReward(container, DPlayer::kPlayerRewardXP, amount, 1, position.x, 0);
    }
    u32 rare = blSingleton<ZfRareSpawn>::Instance()->GetDropRareSpawn(nullptr,
        blSingleton<EpisodeManager>::Instance()->GetCurrentEpisode(),
        blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash());
    if (rare != 0) {
        blVec2 at = ((blSceneObject*)scene)->GetWorldPos(1);
        blSingleton<LootManager>::Instance()->AddLootItem(container, rare, 1, 1, 1, at.x, 0);
    }
    ZFEventCurrencyEvent drop;
    drop.m_pSender = nullptr;
    drop.m_type = 0x1771;
    drop.pObject = container;
    drop.unknown10 = position.x;
    drop.source = definition->questName;
    blSingleton<ZFEventManager>::Instance()->RaiseEvent(&drop);
    blGuardedArray<ZFQuests::SScavengeGoalObject, 4>* goals = m_pQuests->GetScavengeGoals();
    u32 found[8];
    BlMemZero(found, 0x10);
    u32 count = 0;
    for (u32 i = 0; i < 4; i++) {
        if ((*goals)[i].item != 0 && (u32)BlRandom_NextInt(0, 99) < (*goals)[i].chance) {
            found[count * 2] = (*goals)[i].item;
            found[count * 2 + 1] = (*goals)[i].chance;
            count++;
        }
    }
    for (u32 i = 0, given = 0; i < 7; i++) {
        if (given < count) {
            blVec2 at = ((blSceneObject*)scene)->GetWorldPos(1);
            blSingleton<LootManager>::Instance()->AddLootItem(container, found[given * 2], 1, 1, 1, at.x, 0);
            given++;
        }
    }
    for (u32 i = 0; i < 7; i++) {
        f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
        STaskLoot& loot = definition->loot[i];
        if (loot.amount == 0 || !(loot.chance > roll))
            continue;
        u32 amount = 1;
        u32 item = 0;
        u32 pick = BlRandom_NextInt(0, 99);
        for (u32 j = 0; j < loot.count; j++) {
            if (pick < loot.weights[j]) {
                item = loot.items[j];
                amount = loot.amount;
                break;
            }
            pick -= loot.weights[j];
        }
        if (item == 0)
            continue;
        u32 metatype = blSingleton<LocationManager>::Instance()->GetLootMetatype(item);
        blVec2 at = ((blSceneObject*)scene)->GetWorldPos(1);
        if (metatype == kMetatype_Weapon || metatype == kMetatype_Equipment)
            blSingleton<LootManager>::Instance()->AddLootItem(container, item, 1, 1, 1, at.x, 0);
        else
            blSingleton<LootManager>::Instance()->AddLootItem(container, item, amount, 1, 1, at.x, 0);
    }
    if (definition->respawnSeconds > 0.0f)
        blSingleton<blTimer>::Instance()->AddPersistentDelay(definition->name, (u32)definition->respawnSeconds, this,
            &EpisodeManager::OnTaskReady, 0);
    if (level != nullptr) {
        level->OnTaskComplete();
        m_pLootObjects->RemoveItem(level->GetType());
    }
}

// 001b0690: starts the active episode: loads its quests, graph, map and strings, drops locations no longer in the
// map, enters the saved (or first) location, sets the huds, the rating and free energy checks, the score table,
// then the intro cut scene on a first start or the message of the day otherwise.
void EpisodeManager::EpisodeStart()
{
    if (m_pPlayer == nullptr)
        CreatePlayer();
    SetConfigTableValueToPlayer();
    SetVariable(BlHash("player_level"), m_pPlayer->GetAttributeValue(ICharacter::kAttributeLevel), 0);
    u32 male = BlHash("player_male");
    SetVariable(male, m_pPlayer->As<CharacterBase>(nullptr)->GetGender() == 1, 0);
    m_episodeCompleted = 0;
    SPlayerSaveData* player = m_pPlayer->GetSaveData();
    BlNanigans_TrackAppOpen(player->uuid);
    blSingleton<LootManager>::Instance();
    for (u32 i = 0; i < m_pEpisodes->GetNumItems(); i++) {
        zamf::SEpisode& episode = (*m_pEpisodes)[i];
        if (episode.id != player->episode)
            continue;
        m_pQuests->LoadNewQuestsFile((*m_pEpisodes)[i].unknown22C);
        m_pQuests->SetCompletionTargets((*m_pEpisodes)[i].unknown65C[0], (*m_pEpisodes)[i].unknown65C[1],
            (*m_pEpisodes)[i].unknown65C[2]);
        (*m_pEpisodes)[i];
        m_graph.ParseGraph((*m_pEpisodes)[i].unknown430);
        m_unknown85c2c = 0;
        ParseMapData((*m_pEpisodes)[i].strings[4]);
        BlStrCpy(m_episodeMapFile, (*m_pEpisodes)[i].strings[3], sizeof(m_episodeMapFile));
        BlStrCpy(m_episodeName, (*m_pEpisodes)[i].name, sizeof(m_episodeName));
        BlStrCpy(m_premiumManifest, (*m_pEpisodes)[i].strings[5], sizeof(m_premiumManifest));
        if (*(u32*)&m_episodeStrings != 0)
            BlStringTable_Free(&m_episodeStrings);
        char name[0x80];
        BlStrCpy(name, (*m_pEpisodes)[i].strings[4], sizeof(name));
        *BlStrGetLastCharOccurrence(name, '.') = '\0';
        BlStrCat(name, ".zfes", sizeof(name));
        // the strings buffer is kept (it holds the table's data).
        void* buffer = BlMutableBuffer_Create(0, nullptr);
        BlResourceMgr_LoadBlFile(name, 0x5345465a, 0x14, buffer, nullptr);
        u8* data = (u8*)BlMutableBuffer_GetData(buffer);
        BlStringTable_SerializeIntoNewData(&m_episodeStrings, data + 4, nullptr);
        break;
    }
    m_tutorialEpisode = 0;
    if (BlHash(m_episodeName) == BlHash("Episode 1"))
        m_tutorialEpisode = 1;
    LoadEpData();
    m_graph.m_pStart = nullptr;
    m_pQuests->LoadQuests(m_unknown83960);
    m_pQuests->GetTodoHud()->RegisterForEvents(reinterpret_cast<blQuestsController*>(m_pQuests));
    blSingleton<zfCombatController>::Instance()->SetCurrentPlayer(m_pPlayer);
    blSingleton<zfCombatController>::Instance()->SetZoomFactor(1.25f);
    m_pPlayer->GetSceneObject()->ClearAnimationQueue();
    blSingleton<blObjectManager>::Instance()->RecycleAllObjects();
    // saved locations that are no longer in the map are dropped.
    SEpisodeSaveData* episode = GetActiveEpisodeSaveData();
    for (u32 i = 0; i < episode->locationCount; i++) {
        bool found = false;
        for (u32 j = 0; !found && j < 0x80; j++) {
            if (m_mapData.locations[j].location == episode->locations[i].location)
                found = true;
        }
        if (!found) {
            episode->locations.RemoveAt(i);
            i--;
            episode->locationCount--;
        }
    }
    if (episode->firstTime == 0) {
        TodoHud* todo = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
        if (todo != nullptr)
            todo->RefreshActiveHud();
        if (m_pPlayer->GetSaveData()->unknownD0 == 0) {
            // the player was dead when the game was left.
            m_pPlayer->Die();
            m_pPlayer->AddEventCallback(0x1452, this, &EpisodeManager::OnPlayerDied, nullptr);
        }
        blSingleton<LocationManager>::Instance();
        if (blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData() == nullptr) {
            for (u32 i = 0; i < m_pEpisodes->GetNumItems(); i++) {
                if ((*m_pEpisodes)[i].id == player->episode)
                    EnterLocation((*m_pEpisodes)[i].mapName, 0, 1, 0);
            }
        } else {
            blSingleton<LocationManager>::Instance();
            SLocationSaveData* location = blSingleton<LocationManager>::Instance()->GetActiveLocationSaveData();
            EnterLocation(location->name, episode->unknown2EB4C, episode->unknown2EB50, 0);
        }
    } else {
        for (u32 i = 0; i < m_pEpisodes->GetNumItems(); i++) {
            if ((*m_pEpisodes)[i].id == player->episode) {
                episode->firstTime = 0;
                EnterLocation((*m_pEpisodes)[i].mapName, 0, 1, 0);
                m_save.lastUpdateTime = 0;
                break;
            }
        }
    }
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    bool intro = m_save.firstLaunchTime == 0.0 && m_tutorialEpisode != 0 && GetCurrentLocationHash() == BlHash("city1.zflf");
    if (intro) {
        if (defaultHud != nullptr)
            defaultHud->SlideHudOut(0);
        if (todoHud != nullptr)
            todoHud->SlideHudOut();
        if (eventHud != nullptr)
            eventHud->SlideOut();
        if (enemyHud != nullptr)
            enemyHud->SlideHudOut();
        if (promoHud != nullptr)
            promoHud->SlideOut();
    } else {
        if (defaultHud != nullptr)
            defaultHud->SlideHudIn();
        if (todoHud != nullptr)
            todoHud->SlideHudIn();
        if (eventHud != nullptr && eventHud->Visible())
            eventHud->SlideIn();
        if (enemyHud != nullptr && blSingleton<zfCombatController>::Instance()->IsActive())
            enemyHud->SlideHudIn();
    }
    if (m_save.firstLaunchTime != 0.0) {
        m_firstTimeLaunch = 0;
    } else {
        m_firstTimeLaunch = 1;
        m_save.firstLaunchTime = BlSecondsSinceReferenceDate(0);
    }
    u32 lastUpdate = m_save.lastUpdateTime;
    if (lastUpdate != 0)
        ProcessOutOfFocustime((u32)BlSecondsSinceReferenceDate(0) - lastUpdate);
    blSingleton<LootManager>::Instance()->DropSavedLoot();
    GetQuestManager()->GetTodoHud()->SpawnPendingCollectables();
    blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showHelpRequestAccepted"), 0, 0);
    blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showHelpRequestRejected"), 0, 0);
    blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showTextMessage"), 0, 0);
    blSingleton<EpisodeManager>::Instance()->SetVariable(BlHash("showHelpRequest"), 0, 0);
    m_inFullScreenUI = 0;
    if (m_tutorialEpisode == 0) {
        if ((u32)BlHash(BlGetAppVersion()) != m_save.ratedVersion) {
            blSingleton<blTimer>::Instance()->RemoveDelay(this, &EpisodeManager::LaunchRatingTimerCB, nullptr);
            blSingleton<blTimer>::Instance()->AddDelay(45000, this, &EpisodeManager::LaunchRatingTimerCB, nullptr, 0);
        }
        if ((u32)BlHash(BlGetAppVersion()) != BlPermData_GetUInt(BlHash("given_free_energy"))) {
            BlPermData_SetUInt(BlHash("given_free_energy"), 0);
            SetVariable(BlHash("goal_completed"), 0, 0);
        }
    }
    blSingleton<LootManager>::Instance()->SpawnSummaryLoot();
    CreateEpisodeScoreTable();
    blSingleton<ZFEventManager>::Instance()->ResetPromoIfActive();
    if (lastUpdate == 0) {
        // a fresh episode: the intro cut scene.
        if (defaultHud != nullptr)
            defaultHud->Hide();
        if (todoHud != nullptr)
            todoHud->Hide();
        if (eventHud != nullptr)
            eventHud->Hide();
        OnSceneEntered(nullptr);
        blSingleton<blTweener>::Instance()->RemoveTween(m_pCurrentScene);
        EnterFullScreenUI();
        SetEnteringFullScreenUI(1);
        blSingleton<blTimer>::Instance()->AddDelay(10, blStateManager::PushTransitionCallback,
            blSingleton<CutSceneState>::Instance());
    } else {
        if (!blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("general_motd"))) {
            OnShowMOTD(nullptr);
        } else {
            u32 id = BlHash("general_motd");
            void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
            u32 delay = BlWeb_RemoteConstUIntVal(web, BlHash("general_motd_delay"), 86400);
            blSingleton<blTimer>::Instance()->AddPersistentDelay(id, delay, this, &EpisodeManager::OnShowMOTD, 0);
            blSingleton<blTimer>::Instance()->RemoveDelay(this, &EpisodeManager::OnShowMOTD,
                (void*)(uintptr_t)BlHash("general_motd"));
        }
        if (HasUnlockedEp(3))
            CheckTutorialFlag(0x800);
    }
    SPlayerSaveData* save = GetPlayer()->GetSaveData();
    if (save->petCount != 0 && Pet::GetActivePetData() != nullptr) {
        u32 active = Pet::GetActivePetData()->id;
        u32 first = player->pets[0].id;
        u32 second = player->pets[1].id;
        if (first != 0)
            SetVariable(first, 1, 0);
        if (second != 0)
            SetVariable(second, 1, 0);
        if (active != 0) {
            SetVariable(BlHash("active_pet"), 1, 0);
            const char* name = GetPlayer()->GetActivePet()->GetBasicData()->name;
            blSingleton<blStringManager>::Instance()->RemoveString(BlHash("active_pet"));
            blSingleton<blStringManager>::Instance()->AddString(BlHash("active_pet"), name, 0);
        }
        if (GetPlayer()->GetSaveData()->petCount > 1) {
            u32 reserve = first;
            if (first == active)
                reserve = second;
            SetVariable(BlHash("reserve_pet"), 1, 0);
            const Pet::SPetDefinition* reserveData = Pet::GetPetDataByID(reserve);
            if (reserveData != nullptr) {
                blSingleton<blStringManager>::Instance()->RemoveString(BlHash("reserve_pet"));
                blSingleton<blStringManager>::Instance()->AddString(BlHash("reserve_pet"), reserveData->name, 0);
            }
        }
    }
    blSingleton<ZFMultiplayer>::Instance()->SendCharacterState(nullptr);
    m_unknown83960 = 0;
    ForceSave();
}

// 001b8fa8: spawns a location's NPC (the info's timer is its character id), with its pet, merchant stock and
// animation (values: merchant manifest, animation mode, animation, pet).
int EpisodeManager::CreateNPC(blLevelObject** object, const zamf::SSceneObjectInfo* info)
{
    u32 id = BlHash(info->timer);
    const char* merchant = info->values[0];
    u32 animMode = 0;
    u32 anim = 0;
    if (info->values[1] != nullptr && info->values[2] != nullptr) {
        animMode = BlHash(info->values[1]);
        anim = BlHash(info->values[2]);
    }
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    SpawnEvent spawn(0x138b, kMetatype_NPC, id, BlHash(info->marker), nullptr);
    SpawnObject(&spawn);
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    blSceneObject* scene = static_cast<blSceneObject*>(spawn.m_pSender);
    if (scene == nullptr)
        return 0;
    blObjComponent* component =
        static_cast<blLevelObject*>(scene->GetLevelObject())->GetComponent(kDecoratorComponent_Name);
    CharacterBase* npc = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
    SSpawnSaveData* save = static_cast<SSpawnSaveData*>(spawn.m_pUserData);
    if (save == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ Failed NPC", "D_ Failed to create npc");
        static_cast<blLevelObject*>(scene->GetLevelObject())->Recycle();
        return 0;
    }
    if (info->values[3] != nullptr) {
        if (GetVariable(BlHash("pet_dog_1")) == 2)
            SetVariable(BlHash("pet_dog_1"), 0, 0);
        if (GetVariable(BlHash("pet_dog_2")) == 2)
            SetVariable(BlHash("pet_dog_2"), 0, 0);
        bool other = m_pPlayer->GetActivePet() == nullptr ||
            m_pPlayer->GetActivePet()->GetBasicData()->id != (u32)BlHash(info->values[3]);
        u32 petId = 0;
        bool create = false;
        if (other) {
            // the NPC brings its own pet.
            SetVariable(BlHash(info->values[3]), 2, 0);
            petId = BlHash(info->values[3]);
            create = true;
        } else if (m_pPlayer->GetSaveData()->petCount > 1) {
            // the player has the NPC's pet: the NPC gets the player's other one.
            u32 active = m_pPlayer->GetActivePet()->GetBasicData()->id;
            u32 first = m_pPlayer->GetSaveData()->pets[0].id;
            u32 second = m_pPlayer->GetSaveData()->pets[1].id;
            petId = active != first ? first : second;
            create = true;
        }
        if (create) {
            m_pNPCPet = new Pet(petId, scene, kZAMF_SceneAtlas);
            if (m_pNPCPet->GetSceneObject() == nullptr) {
                if (m_pNPCPet != nullptr) {
                    delete m_pNPCPet;
                    m_pNPCPet = nullptr;
                }
            } else {
                m_pNPCPet->Place();
            }
        }
    }
    save->unknown14 = 1;
    save->unknown1C = 1;
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(save) + 0xe4) = 0;
    blSingleton<blBufferManager>::Instance()->SanityCheck();
    npc->SetSpawnData(save);
    npc->GetHeadDecorator()->Init();
    static_cast<blLevelObject*>(scene->GetLevelObject())->SetUID(id);
    if (merchant != nullptr) {
        DMerchant* shop = ObjectFactory::ConvertNPCToMerchant(npc, info->values[0], BlHash(info->name), 0);
        if (shop != nullptr)
            m_pMerchants->SetItem(BlHash(info->name), shop);
    }
    *object = static_cast<blLevelObject*>(scene->GetLevelObject());
    CheckTutorialArrow(*object);
    if (BlHash("end") == animMode) {
        scene->ClearAnimationQueue();
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(3), anim, 0);
    } else if (BlHash("loop") == animMode) {
        scene->ClearAnimationQueue();
        scene->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), anim, 0);
    } else if (BlHash("override") == animMode) {
        scene->QueueAnimation(anim, 0.0f, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    } else {
        scene->AddEventCallback(300, this, &EpisodeManager::NpcIdleAnimCompleteCallback, scene);
    }
    if (info->timer != nullptr && BlHash(info->timer) != BlHash(""))
        npc->SetName(blSingleton<blStringManager>::Instance()->GetLocalizedString(info->name, 0x81));
    else
        npc->SetName(blSingleton<blStringManager>::Instance()->GetLocalizedString("NPC", 0x81));
    return 1;
}
