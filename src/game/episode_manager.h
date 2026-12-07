// episode manager (episode_manager.cpp): the game's episodes, their locations and the save data.
#pragma once

#include "bl.h"
#include "pet.h"
#include "bl_guardedarray.h"
#include "bl_hashtable.h"
#include "bl_listmanager.h"
#include "bl_mutablearray.h"
#include "bl_notifications.h"
#include "bl_pool.h"
#include "bl_stringtable.h"
#include "bloo/bl_event.h"
#include "bloo/bl_graph.h"
#include "bloo/bl_singleton.h"
#include "inventory.h"
#include "safehouse.h"

class blGameState;
class CharacterBase;
struct STaskDefinition;
class blLevelObject;
struct SFriendData;
class blSerializationEvent;
struct blHttpResponseInfo;
class Pet;
class blSceneObject;
class DMerchant;
class DPlayer;
class ZFQuests;

namespace zamf {
// a command of a location label: 1 adds an object, 2 removes it, 3 adds a timed object, 4 swaps labels.
// ARM size 0x24. names invented.
struct SLocationCommand {
    u32 command; // 0x00
    const char* name; // 0x04
    const char* marker; // 0x08: left as the file's raw value for command 2
    u32 objectType; // 0x0c: 0xc is a timed object
    const char* timer; // 0x10: the timed object's timer name (the character id of an NPC)
    const char* values[4]; // 0x14
};
// the commands run while a label is active. ARM size 0xc.
struct SLocationLabel {
    const char* label; // 0x0
    u32 commandCount; // 0x4
    SLocationCommand* commands; // 0x8
};
// a location file (.zflf) as EnterLocation sets it up. ARM size 0x28.
struct SLocation {
    const char* scene; // 0x00: the bl2d scene
    const char* name; // 0x04: string id of the name
    const char* subtext; // 0x08: string id of the subtext
    u32 unknownC[2]; // 0x0c
    int safeHouse; // 0x14
    int safeZone; // 0x18: entering it establishes the safe zone (unless it is a safe house)
    u32 unknown1C; // 0x1c
    u32 labelCount; // 0x20
    SLocationLabel* labels; // 0x24
};
// the file records of a location: SLocation, SLocationLabel and SLocationCommand with 32-bit string offsets
// (the original turns them into pointers in place; the host builds the structs above from them).
struct SLocationFileCommand {
    u32 command;
    u32 name;
    u32 marker;
    u32 objectType;
    u32 strings[5];
};
struct SLocationFileLabel {
    u32 label;
    u32 commandCount;
    u32 commands; // index of the first command
};
struct SLocationFile {
    u32 scene;
    u32 name;
    u32 subtext;
    u32 unknownC[2];
    u32 safeHouse;
    u32 safeZone;
    u32 unknown1C;
    u32 labelCount;
    u32 labels;
};
// a mission reward roll: a chance to give one of a ';' list of items. ARM size 0x48.
struct SMissionRewardSlot {
    char items[0x40]; // 0x00
    u32 amount;       // 0x40
    u32 chance;       // 0x44: percent
};

// a mission_reward_table.zcfg record. ARM size 0x124.
struct SMissionReward {
    u32 level;                   // 0x00
    SMissionRewardSlot slots[4]; // 0x04
};

// a missionlist.zfep record, ARM size 0x14; values[4] is a mask of the languages it is offered in.
struct SMission {
    u32 values[5];
};

// an object a location's commands place. ARM size 0x20. names invented.
struct SSceneObjectInfo {
    const char* name; // 0x00
    const char* marker; // 0x04
    u32 type; // 0x08: the command's object type, 1 once removed
    const char* timer; // 0x0c: the timer name (the character id of an NPC)
    const char* values[4]; // 0x10: an NPC's merchant, animation mode, animation and pet
};

// an episode from eplist.zfep, ARM size 0x670. the file record has the same layout with string offsets.
struct SEpisode {
    u32 id;                     // 0x000
    u32 unknown4;               // 0x004
    const char* name;           // 0x008
    const char* strings[6];     // 0x00c
    u32 unknown24;              // 0x024
    char mapName[0x204];        // 0x028
    char unknown22C[0x204];     // 0x22c
    char unknown430[0x204];     // 0x430
    u32 unknown634[10];         // 0x634
    u32 unknown65C[4];          // 0x65c
    int nightToggle;            // 0x66c
};
CHECK_OFFSET(SEpisode, name, 0x08);
CHECK_OFFSET(SEpisode, mapName, 0x28);
CHECK_OFFSET(SEpisode, unknown634, 0x634);
CHECK_OFFSET(SEpisode, nightToggle, 0x66c);
CHECK_SIZE(SEpisode, 0x670);

// an eplist.zfep record: SEpisode with u32 string offsets.
struct SEpisodeRecord {
    u32 id;                 // 0x000
    u32 unknown4;           // 0x004
    u32 strings[7];         // 0x008
    u32 unknown24;          // 0x024
    char mapName[0x204];    // 0x028
    char unknown22C[0x204]; // 0x22c
    char unknown430[0x204]; // 0x430
    u32 unknown634[10];     // 0x634
    u32 unknown65C[5];      // 0x65c
};
static_assert(sizeof(SEpisodeRecord) == 0x670, "SEpisodeRecord size");

// a location of the episode map, ARM size 0x230.
// a point of interest of a location, ARM size 0x10.
struct SPointOfInterest {
    u32 type;    // 0x0: 1 merchant, 3 safehouse, 5 npc
    u32 npc;     // 0x4
    u32 label;   // 0x8: shown while this label is active
    u32 hideLabel; // 0xc: and this one is not
};

struct SLocationHeader {
    char name[0x20];  // 0x00
    u32 location;     // 0x20: the location hash
    u32 scene;        // 0x24: the map's scene number
    int inside;       // 0x28: 0 for outside, else the building icon (1..3)
    u32 poiCount;     // 0x2c
    blGuardedArray<SPointOfInterest, 32> pois; // 0x30
};
CHECK_OFFSET(SLocationHeader, location, 0x20);
CHECK_OFFSET(SLocationHeader, inside, 0x28);
CHECK_SIZE(SLocationHeader, 0x230);
} // namespace zamf

// scoring values, ARM size 0x54; contents not known yet.
struct SScoringData {
    u32 values[0x15];
};
CHECK_SIZE(SScoringData, 0x54);

namespace zamf {
// a rank of the score table, ARM size 0x18. the first reward is given when the rank is first reached.
struct SRankData {
    u32 unknown0;                    // 0x00
    u32 threshold;                   // 0x04: the score that reaches this rank
    blGuardedArray<u32, 2> rewards;  // 0x08: "cash", "gold" or an item id
    blGuardedArray<u32, 2> amounts;  // 0x10
};
} // namespace zamf

// the episode's part of score_table.zcfg, ARM size 0x120.
struct SScoreTable {
    SScoringData scoring;                      // 0x00
    SScoringData unknown54;                    // 0x54
    blGuardedArray<zamf::SRankData, 5> ranks;  // 0xa8
};
CHECK_SIZE(SScoreTable, 0x120);

// config_table.zcfg, ARM size 0x4a0; contents not known yet.
struct SConfigTable {
    u32 values[0x128];
};

// the episode map file, read whole into the map data buffer.
struct SEpisodeMapData {
    u32 count; // 0x00
    blGuardedArray<zamf::SLocationHeader, 128> locations; // 0x04
};
CHECK_SIZE(SEpisodeMapData, 0x11804);

// a spawn point's saved state, ARM size 0xe8.
struct SSpawnSaveData {
    u32 id; // 0x0: the spawn's hash (marker, metatype, type, location and episode summed)
    u32 unknown4; // 0x4
    u32 unknown8; // 0x8
    u32 unknownC; // 0xc
    u32 unknown10; // 0x10
    u32 unknown14; // 0x14: 0 means the spawn is made fresh
    u32 regenTime; // 0x18: when the health was last regenerated
    u32 unknown1C; // 0x1c
    u32 unknown20; // 0x20
    u8 m_pad24[0xc];
    blGuardedArray<int, 16> attributes; // 0x30: [0] max health, [1] health
    u8 m_pad70[0x74];
    u32 enemy; // 0xe4: the enemy definition id
};
CHECK_OFFSET(SSpawnSaveData, attributes, 0x30);
CHECK_OFFSET(SSpawnSaveData, enemy, 0xe4);
CHECK_SIZE(SSpawnSaveData, 0xe8);

// a loot item left in a location, ARM size 0x20.
struct SLootItemSaveData {
    // names kept for episode_manager.cpp: unknown0/4 are the position, unknown8 the item's loot id
    f32 unknown0;     // 0x00
    f32 unknown4;     // 0x04
    u32 unknown8;     // 0x08
    u32 unknownC;     // 0x0c
    f64 expiryTime;   // 0x10: against BlSecondsSinceReferenceDate
    u32 collected;    // 0x18
    u32 unknown1C;    // 0x1c
};
CHECK_SIZE(SLootItemSaveData, 0x20);

// a location's saved state, ARM size 0x918.
struct SLocationSaveData {
    u32 location;       // 0x000: the location hash
    char name[0x40];    // 0x004
    u32 spawnCount;     // 0x044
    blGuardedArray<SSpawnSaveData, 8> spawns; // 0x048
    u32 unknown788;     // 0x788
    u8 m_pad78c[0x4];
    blGuardedArray<SLootItemSaveData, 12> loot; // 0x790
    int deathCash;      // 0x910: cash the player dropped here on dying
    u8 m_pad914[0x4];
};
CHECK_OFFSET(SLocationSaveData, spawns, 0x48);
CHECK_OFFSET(SLocationSaveData, loot, 0x790);
CHECK_OFFSET(SLocationSaveData, deathCash, 0x910);
CHECK_SIZE(SLocationSaveData, 0x918);

// a saved quest variable, ARM size 0x8.
struct SQuestVar {
    u32 name; // 0x0
    int value; // 0x4
};

// one episode's progress, ARM size 0x2f8e0.
struct SEpisodeSaveData {
    int firstTime; // 0x0
    u32 episode; // 0x4
    u8 unknown8[0x80]; // 0x8
    u32 locationCount; // 0x88
    u8 m_pad8c[0x4];
    blGuardedArray<SLocationSaveData, 82> locations; // 0x90
    char location[0x80]; // 0x2ea40: the current location's name (the shelved copy's is set while an event runs)
    u8 m_pad2eac0[0x80];
    u32 unknown2EB40; // 0x2eb40
    u32 lastSafeHouse; // 0x2eb44: the safe house's location hash
    u32 safeZone; // 0x2eb48: the location made safe
    u32 unknown2EB4C; // 0x2eb4c: passed to the command lists
    u32 unknown2EB50; // 0x2eb50
    u8 m_pad2eb54[0x4];
    u32 enemiesLocked; // 0x2eb58: DEnemy::SetLocked
    blGuardedArray<u32, 64> labels; // 0x2eb5c: the active labels, 0 ends the list
    blGuardedArray<SQuestVar, 256> variables; // 0x2ec5c: 0 ends the list
    blGuardedArray<u32, 10> tutorialArrows; // 0x2f45c: set to 1 in m_pTutorialArrows on load, 0 ends the list
    u32 safeHouseCount; // 0x2f484
    blGuardedArray<SafeHouse::SSaveData, 16> safeHouses; // 0x2f488
    SScoringData scoring; // 0x2f888
    u32 questHash; // 0x2f8dc
};
CHECK_OFFSET(SEpisodeSaveData, firstTime, 0x0);
CHECK_OFFSET(SEpisodeSaveData, episode, 0x4);
CHECK_OFFSET(SEpisodeSaveData, locations, 0x90);
CHECK_OFFSET(SEpisodeSaveData, location, 0x2ea40);
CHECK_OFFSET(SEpisodeSaveData, lastSafeHouse, 0x2eb44);
CHECK_OFFSET(SEpisodeSaveData, safeZone, 0x2eb48);
CHECK_OFFSET(SEpisodeSaveData, unknown2EB40, 0x2eb40);
CHECK_OFFSET(SEpisodeSaveData, enemiesLocked, 0x2eb58);
CHECK_OFFSET(SEpisodeSaveData, labels, 0x2eb5c);
CHECK_OFFSET(SEpisodeSaveData, variables, 0x2ec5c);
CHECK_OFFSET(SEpisodeSaveData, tutorialArrows, 0x2f45c);
CHECK_OFFSET(SEpisodeSaveData, safeHouseCount, 0x2f484);
CHECK_OFFSET(SEpisodeSaveData, scoring, 0x2f888);
CHECK_OFFSET(SEpisodeSaveData, questHash, 0x2f8dc);
CHECK_SIZE(SEpisodeSaveData, 0x2f8e0);

// a high score, ARM size 0xc.
struct SHighScore {
    u32 unknown0; // 0x0
    int unlocked; // 0x4
    u32 unknown8; // 0x8
};

// the player's save data. the size past the high scores is not known (weak).
struct SPlayerSaveData {
    char name[0x80]; // 0x0
    u32 nameHash; // 0x80
    u32 equipped[4]; // 0x84: item ids in the equipment slots
    char uuid[0x3c]; // 0x94: a string (weak)
    int unknownD0; // 0xd0
    u8 m_padd4[0x8];
    int unknownDC; // 0xdc
    u8 m_pade0[0xc];
    blGuardedArray<int, 16> attributes; // 0xec: by ICharacter attribute type
    u8 m_pad12c[0x4];
    u32 male; // 0x130
    u8 m_pad134[0x70];
    f32 petBonusScale[5]; // 0x1a4: from the config table, scales a pet's bonuses
    u32 episode; // 0x1b8: -1 for none
    int unknown1BC; // 0x1bc
    u32 skillPoints; // 0x1c0: unspent
    u8 m_pad1c4[0x4];
    blGuardedArray<SEpisodeSaveData, 1> episodes; // 0x1c8
    u32 enemiesKilled; // 0x2faa8
    u32 itemsUsed; // 0x2faac
    u32 unknown2FAB0; // 0x2fab0: set when a playhaven launch placement may be shown
    blGuardedArray<int, 4> unlockedSlots; // 0x2fab4
    blGuardedArray<int, 16> unknown2FAC4; // 0x2fac4
    blGuardedArray<f32, 16> unknown2FB04; // 0x2fb04
    blGuardedArray<u32, 1024> purchasedCustomizations; // 0x2fb44
    blGuardedArray<u32, 1024> newCustomizations; // 0x30b44: not seen yet
    u32 numPurchasedCustomizations; // 0x31b44
    u32 numNewCustomizations; // 0x31b48: nonzero shows the customize notice
    u32 pet; // 0x31b4c
    u32 petCount; // 0x31b50
    blGuardedArray<Pet::SSaveData, 2> pets; // 0x31b54
    blGuardedArray<SHighScore, 24> highScores; // 0x31b74: one per episode, by the episode's unknown4 - 1
    u32 boughtCash; // 0x31c94
    u32 boughtSkulls; // 0x31c98
    u8 unknown31C9C[0x20]; // 0x31c9c
    u8 m_pad31cbc[0x24]; // weak: the size is at most 0x31ce0
};
CHECK_OFFSET(SPlayerSaveData, episode, 0x1b8);
CHECK_OFFSET(SPlayerSaveData, unknown1BC, 0x1bc);
CHECK_OFFSET(SPlayerSaveData, episodes, 0x1c8);
CHECK_OFFSET(SPlayerSaveData, highScores, 0x31b74);
CHECK_OFFSET(SPlayerSaveData, unknownD0, 0xd0);
CHECK_OFFSET(SPlayerSaveData, petBonusScale, 0x1a4);
CHECK_OFFSET(SPlayerSaveData, unlockedSlots, 0x2fab4);
CHECK_OFFSET(SPlayerSaveData, unknown2FB04, 0x2fb04);
CHECK_OFFSET(SPlayerSaveData, petCount, 0x31b50);
CHECK_OFFSET(SPlayerSaveData, attributes, 0xec);
CHECK_OFFSET(SPlayerSaveData, male, 0x130);
CHECK_OFFSET(SPlayerSaveData, pet, 0x31b4c);
CHECK_OFFSET(SPlayerSaveData, boughtSkulls, 0x31c98);
CHECK_OFFSET(SPlayerSaveData, unknown31C9C, 0x31c9c);

// raised to spawn a saved enemy; SpawnObject puts the new object in the sender. ARM size 0x1c.
class SpawnEvent : public blEvent {
public:
    // 001aae20
    SpawnEvent(u32 type, u32 metatype, u32 unknown14, u32 unknownC, SSpawnSaveData* save)
    {
        m_type = type;
        m_metatype = metatype;
        m_unknown14 = unknown14;
        m_unknownC = unknownC;
        m_pSave = save;
        m_pSender = nullptr;
    }

    u32 m_unknownC; // 0xc
    u32 m_metatype; // 0x10
    u32 m_unknown14; // 0x14
    SSpawnSaveData* m_pSave; // 0x18
};

// an episode event with one value. ARM size 0x10.
class EpisodeEvent : public blEvent {
public:
    // 001aae60
    EpisodeEvent(u32 type, u32 value)
    {
        m_type = type;
        m_value = value;
    }

    u32 m_value; // 0xc
};

class EpisodeManager : public blSingleton<EpisodeManager> {
public:
    struct QueuedReward {
        u32 item;  // 0x0
        int count; // 0x4
    };
    // ARM size 0x10, contents not known yet.
    struct SDropReward {
        u8 m_unknown[0x10];
    };
    // ARM size 0x98.
    // a move point object to swap for another resource on the next refresh. names invented.
    struct MovePointSwappedData {
        u32 resource; // 0x0: the new object's name
        u32 location; // 0x4: hash of the move point's location
    };
    struct SMovePointData {
        u32 id; // 0x0: passed to the quests when touched
        u32 marker; // 0x4: the marker hash
        u32 sprite; // 0x8: the sprite in the scene the object replaces
        int unknownC; // 0xc
        int flipped; // 0x10
        int locked; // 0x14
        char location[0x80]; // 0x18: "none" for no location
    };

    // ARM size 0x715c8, serialization version 7.
    struct SSaveData {
        int soundEnabled; // 0x0
        int notificationsEnabled; // 0x4
        int unknown8; // 0x8
        int gameActive; // 0xc
        u32 lastUpdateTime; // 0x10: seconds since the reference date
        u8 m_pad14[0x4];
        f64 firstLaunchTime; // 0x18
        f64 unknown20; // 0x20
        u8 m_pad28[0x28];
        char episodeName[0x40]; // 0x50
        u32 gold; // 0x90
        u32 unknown94; // 0x94
        blGuardedArray<SPlayerSaveData, 1> players; // 0x98
        u32 unknown31D78; // 0x31d78
        blGuardedArray<Inventory::SInventoryStateSerialize, 14> inventories; // 0x31d7c
        u32 ratedVersion; // 0x41acc: hash of the app version the rating prompt was last shown for
        u32 tutorialFlags; // 0x41ad0
        char unknown41AD4[0x204]; // 0x41ad4: one of two config strings, picked by the OS version (7.0.0)
        SEpisodeSaveData shelvedEpisode; // 0x41cd8
        int medKitBought; // 0x715b8
        u32 missionTheme[2]; // 0x715bc
        u8 m_pad715c4[0x4];
    };

    EpisodeManager();
    ~EpisodeManager();
    void Init();
    void InitializeSaveData();
    void OnConflictingSaveData(blEvent* event);
    void HandleV1ConflictingSaveData(blSerializationEvent* event);
    void HandleV2ConflictingSaveData(blSerializationEvent* event);
    void HandleV3ConflictingSaveData(blSerializationEvent* event);
    void HandleV4ConflictingSaveData(blSerializationEvent* event);
    void HandleV5ConflictingSaveData(blSerializationEvent* event);
    void HandleV6ConflictingSaveData(blSerializationEvent* event);
    void CleanPreviousLocation();
    void PreviousLocationCleaned(blEvent* event);
    void ClearEpisode(SEpisodeSaveData* episode);
    void SetConfigTableValueToPlayer();
    void OnSceneDestroyed(blEvent* event);
    void EnterDay();
    void OnAcceptEpKick(blEvent* event);
    void EP_KICK();
    void _epKick(blEvent* event);
    void SetSounds(int enabled);
    void DismissRatingPrompt(blEvent* event);
    void NpcIdleAnimCompleteCallback(blEvent* event);
    void ChooseNpcIdle(blSceneObject* npc);
    void OpenRatingUrl(blEvent* event);
    void LaunchRatingTimerCB(blEvent* event);
    void OpenRatingPrompt(int once);
    int CanHandleMessage();
    void PurchaseAnim(blVec2 position);
    void OnPurchaseAnimComplete(blEvent* event);
    void LockToObject(blSceneObject* object);
    void ClearCurrentEpisode(int unused = 0);
    void OnPlayerDied(blEvent* event);
    void OnSceneEntered(blEvent* event);
    void ForceLocation(const char* location);
    void EnterLocationAfterFade(blEvent* event);
    void OnReadyToChangeLocation(blEvent* event);
    void OnTaskReady(blEvent* event);
    void OnTouchMovePoint(blEvent* event);
    int IsMovePointReachable(blSceneObject* object);
    void RefreshNPCs();
    void RespawnPlayerInSafeHouse(blEvent* event);
    void TryRevivePurchase(blEvent* event);
    void TryRevivePurchase2(blEvent* event);
    void OnPlayerDying(blEvent* event);
    void SetPreviousRegenTime();
    void OnPlayerDeathRevive(int dropRegen);
    bool IsNameValid(const char* name, u32 size);
    void OnTouchTutorialZombie(blEvent* event);
    void CheckTutorialArrow(blLevelObject* object);
    int CreateNPC(blLevelObject** object, const zamf::SSceneObjectInfo* info);
    void SetTutorialArrow(u32 metatype, u32 uid, int show);
    void OnNextFrameRefreshLocation(blEvent* event);
    void OnPlayerWounded(blEvent* event);
    static void AutoReportIssue(const char* category, const char* description, const char* email, void* data);
    void ReportIssue(const char* category, const char* description, const char* email, void* data);
    static void ReportIssueComplete(blHttpResponseInfo& info);
    static void ReportIssueTimeOut(blEvent* event);

    static int s_autoSubmit; // 0040e7e0
    void EnterNight(const char* mapName);
    Inventory::SInventoryStateSerialize* GetInventoryData(u32 name);
    SafeHouse::SSaveData* GetSafeHouseData(u32 id);
    void ReprocessLocation();
    bool PremiumRequiresRefresh();
    void SetPremiumMerchantRestockTime(f64 time);
    f64 GetPremiumMerchantRestockTime();
    void RefreshMovePoints();
    void CreateCommandList(const zamf::SLocation* location, blHashTable<zamf::SSceneObjectInfo, 4>* commands,
        u32 unknown);
    void ProcessCommandList(blHashTable<zamf::SSceneObjectInfo, 4>* commands, u32& unknown);
    void SetLabel(u32 label, int active);
    void SetVariable(u32 variable, int value, int unknown);
    void EnterLocation(const char* location, u32 marker, int flipped, int unknown);
    blErrorCode ReadEpisodeData();
    void SerializeInMissionRewards();
    void CreateConfigTable();
    void CreateEpisodeScoreTable();
    int GetVariable(u32 variable);
    blMutableArray<zamf::SEpisode>* GetAvailableEpisodes();
    blErrorCode ParseMapData(const char* path);
    bool HasUnlockedEp(u32 index);
    bool HasDeathLootIn(u32 location);
    void AddLootToLocation(Inventory* loot);
    void HideTodoHud();
    void OnOpenIAPCash(blEvent* event);
    void OpenInAppStore(blEvent* event);
    void OnOpenIAPGold(blEvent* event);
    void OnShowMOTD(blEvent* event);
    void EstablishSafeZone();
    void KillNPCPets();
    void PostSave();
    void AfterEpisodeClear();
    static void EndEpisodeFadeComplete(blEvent* event);
    void EndEpisode(blEvent* event);
    void ResetGameData();
    void EpisodeStart();
    void CheckTutorialFlag(u32 flag);
    void GenerateRandomTheme();
    int HasValidMission();
    void GenerateMissionRewards();
    void StartRandomMission();
    void ChooseAmbientAudio(int merchant, int action);
    void TaskCompleted(u32 object, u32 task, u32 unknown, STaskDefinition* definition);
    int CreateEventAlly(blLevelObject* object, u32 type, zamf::SSceneObjectInfo* info);
    int CreateFriend(blLevelObject* object, u32 type, zamf::SSceneObjectInfo* info);
    void ResetCurrentEpisode();
    CharacterBase* CreatePlayer();
    void EpisodeEnded(blEvent* event);
    void OnPlayerWoundHealed(blEvent* event);
    void ShowTodoHud();
    void OnItemTouched(blEvent* event);
    void EntityKilled(u32 entity);
    void EnteredLocation(u32 location);
    void EntityScavenged(u32 entity);
    void OnNextFrameRefreshNPCs();
    blSceneObject* GetLootObject(u32 id);
    blErrorCode ReadMissionData();
    void GetMissionTheme(u32* theme, u32* unknown);

    u32 GetCurrentEpisode();
    void SetCurrentEpisode(u32 episode);
    SafeHouse* GetLastVisitedSafeHouse();
    void SetEpisodeFirstTime();
    SafeHouse* GetRandomSafehouse();
    SafeHouse* GetSafeHouse(u32 location);
    void ReloadAfterDelay(blEvent* event);
    void ReloadLocation();
    void RefreshLocation();
    void LoadEpData();
    SEpisodeSaveData* GetActiveEpisodeSaveData();
    void SaveEpState();
    int IsLocationOutside(u32 location);
    blErrorCode AddGold(u32 amount);
    blErrorCode RemGold(u32 amount);
    u32* GetCurrentGold();
    bool HasGold(u32 amount);
    char** GetLocationNamePtr();
    char** GetLocationSubtextPtr();
    static void LockUpdate();
    static void UnlockUpdate();
    u32 FindEpisodeIndexByEpisodeName(u32 name);
    void ShelfCurrentEpisodeSaveData();
    bool RestoreShelvedEpisodeSaveData();
    bool IsInEvent();
    static int ShouldStartDownloadingPack(void* context, u32 pack);

    // 000c7aac
    ZFQuests* GetQuestManager() { return m_pQuests; }
    // 000c7ac0
    DPlayer* GetPlayer() { return m_pPlayer; }
    // 000c7ad4
    int IsEpisodeCompleted() { return m_episodeCompleted; }
    // 0014795c
    blSceneObject* GetCurrentScene() { return m_pCurrentScene; }
    // 0014e0c0
    void ForceSave() { m_forceSave = 1; }
    // 00195604
    f32 GetMinScroll() { return m_minScroll; }
    // 001955f0
    f32 GetMaxScroll() { return m_maxScroll; }
    // 00155f10
    int ShouldResetNPCCustomizationsAfterVersionUpdate() { return m_resetNPCCustomizations; }
    // 0016d680
    u32 GetCurrentLocationHash() { return m_currentLocation; }
    // 0016d694
    int IsEnemyTouchIgnored() { return m_enemyTouchIgnored; }
    // 0016d6a8
    void SetEnemyDying(int dying) { m_enemyDying = dying; }
    // 00176a68
    u32 GetFirstLaunchTime() { return (u32)m_save.firstLaunchTime; }
    // 0017ea24
    u32 IsTutorialFlagSet(u32 flag) { return m_save.tutorialFlags & flag; }
    // 0017e9fc
    SConfigTable GetConfigTable() { return m_configTable; }
    // 00190a08
    SScoringData* GetScoringData() { return &m_save.players[0].episodes[0].scoring; }
    // 0019559c
    char* GetEpisodeMapFile() { return m_episodeMapFile; }
    // 001955b0
    bool IsInSafeHouse()
    {
        if (GetCurrentScene() == nullptr)
            return false;
        return GetSafeHouse(m_currentLocation) != nullptr;
    }
    // 00195618
    int IsInBetweenScenes() { return m_inBetweenScenes; }
    // 0019562c
    int IsInFullScreenUI() { return m_inFullScreenUI; }
    // 0019ca74
    blLevelObject* GetCharacterClone() { return m_pCharacterClone; }
    // 0019ca88
    int IsTutorialEpisode() { return m_tutorialEpisode; }
    // 001ab120
    int IsPlayHavenActive() { return m_playHavenActive; }
    // 001ab134
    int GetEpisodeNightToggle() { return GetEpisodeData(GetCurrentEpisode())->nightToggle; }
    // 001ab160
    int IsLabelActive(u32 label)
    {
        if (!m_pLabels->ItemExists(label))
            return 0;
        return *m_pLabels->GetItem(label);
    }
    // 001ab1a0
    void SetGameActive(int active) { m_save.gameActive = active; }
    // 001ab1b4: the last episode when none has the id.
    zamf::SEpisode* GetEpisodeData(u32 id)
    {
        u32 index = 0;
        zamf::SEpisode* episode = &(*m_pEpisodes)[0];
        while (episode->id != id) {
            index++;
            if (index >= m_pEpisodes->GetNumItems())
                break;
            episode = &(*m_pEpisodes)[index];
        }
        return episode;
    }
    // 001ab230
    SEpisodeMapData* GetEpisodeMapData() { return &m_mapData; }
    // 001ab244
    void EnterFullScreenUI() { m_inFullScreenUI = 1; }
    // 001ab258
    bool IsEnteringFullScreenUI() { return m_enteringFullScreenUI != 0; }
    // 001ab274
    void SetEnteringFullScreenUI(int entering) { m_enteringFullScreenUI = entering; }
    // 001ab28c
    SPlayerSaveData* GetPlayerData() { return &m_save.players[0]; }
    // 0020a08c
    int IsMedKitBought() { return m_save.medKitBought; }
    // 0020a0a0
    void UnlockMedKit() { m_save.medKitBought = 1; }
    // 00212a54
    int IsGameActive() { return m_save.gameActive; }
    // 00212a68
    void Update();
    blGameState* QuitCurrentEpisode(int force);
    void OpenMap();
    void OpenShopMenu(u32 merchant, u32 action);
    void OpenSettings();
    void Shake();
    void Fortify();
    void SetupScrollTarget();
    void PlacePlayer(u32 marker);
    void HighlightMovePoint(u32 location);
    SFriendData* SelectFriendForScene();
    void HandleTutorialZombie(int enable);
    void OnSaveNeeded(blEvent* event);
    void FireNotifications();
    void ProcessOutOfFocustime(u32 seconds);
    int GetIsFirstTimeLaunch(int fromSave)
    {
        if (fromSave == 0)
            return m_firstTimeLaunch;
        return m_save.firstLaunchTime == 0.0 ? 0 : 1;
    }
    // 00224dc4
    blStringTable* GetEpisodeStrings() { return &m_episodeStrings; }
    // 0022e3fc
    char* GetEpisodeName() { return m_episodeName; }
    // 0022e410
    void ExitFullScreenUI(blEvent* event)
    {
        m_inFullScreenUI = 0;
        SetEnteringFullScreenUI(0);
        RefreshLocation();
    }
    // 0023c48c
    char* GetPremiumManifest() { return m_premiumManifest; }
    // 00265560
    int IsSoundEnabled() { return m_save.soundEnabled; }
    // 00265570
    int AreNotificationsEnabled() { return m_save.notificationsEnabled; }
    // 00265580
    void SetNotifications(int enabled)
    {
        m_save.notificationsEnabled = enabled;
        BlNotifications_ToggleNotifications(enabled);
    }
    // 00276c88
    SScoreTable GetScoreTable() { return m_scoreTable; }
    // 0029b4b8
    u32 GetCurrentQuestHash() { return m_save.players[0].episodes[0].questHash; }
    // 0029b4ec
    void SetCurrentQuestHash(u32 quest) { m_save.players[0].episodes[0].questHash = quest; }
    // 0029b524
    bloo::BlGraph* GetGraph() { return &m_graph; }
    // 002cdf6c
    void PlayerSwapPet() { m_playerSwapPet = 1; }
    // 002cdf80
    void SetInBetweenScenes() { m_inBetweenScenes = 1; }
    // 002e38ac
    void ClearLockOn()
    {
        m_lockOn = 0;
        m_pLockOnObject = nullptr;
    }
    // 0030c0e8
    void QueueReward(u32 item, int count)
    {
        QueuedReward& reward = m_rewards[m_rewardCount++];
        reward.item = item;
        reward.count = count;
    }
    // 0030c118
    void RequestSave() { m_saveRequested = 1; }

    u32 m_rewardCount; // 0x0
    blGuardedArray<QueuedReward, 16> m_rewards; // 0x4
    int m_unknown84; // 0x84
    int m_resetNPCCustomizations; // 0x88: ShouldResetNPCCustomizationsAfterVersionUpdate
    u8 m_pad8c[0x4];
    SSaveData m_save; // 0x90: registered as one serialization block
    int m_unknown71658; // 0x71658
    char m_premiumManifest[0x40]; // 0x7165c
    blHashTable<int, 4>* m_pTutorialArrows; // 0x7169c
    ZFQuests* m_pQuests; // 0x716a0
    blHashTable<int, 4>* m_pLabels; // 0x716a4: active labels
    blHashTable<int, 4>* m_pVariables; // 0x716a8
    blHashTable<blLevelObject*, 4>* m_pLootObjects; // 0x716ac
    blHashTable<blLevelObject*, 4>* m_pMovePointObjects; // 0x716b0: by location hash
    blHashTable<SMovePointData, 4>* m_pMovePoints; // 0x716b4
    u32 m_movePointSwapCount; // 0x716b8
    blGuardedArray<MovePointSwappedData, 6> m_movePointSwaps; // 0x716bc
    int m_playerSwapPet; // 0x716ec
    blMutableArray<zamf::SEpisode>* m_pEpisodes; // 0x716f0
    blMutableArray<zamf::SMission>* m_pMissions; // 0x716f4
    void* m_pUnknownBuffer716f8; // 0x716f8
    void* m_pMapDataBuffer; // 0x716fc
    blHashTable<zamf::SSceneObjectInfo, 4>* m_pSceneObjects; // 0x71700
    blHashTable<u32, 4>* m_pUnknown71704; // 0x71704
    zamf::SLocation* m_pCurrentLocationData; // 0x71708
    blHashTable<blLevelObject*, 4>* m_pUnknown7170c; // 0x7170c
    blSceneObject* m_pCurrentScene; // 0x71710
    u32 m_unknown71714; // 0x71714
    u32 m_currentLocation; // 0x71718
    int m_inBetweenScenes; // 0x7171c
    int m_inFullScreenUI; // 0x71720
    blVec2 m_lastTouch; // 0x71724
    f32 m_scrollVelocity; // 0x7172c: eases to 0 by 5 a frame
    f32 m_minScroll; // 0x71730
    f32 m_maxScroll; // 0x71734
    blSceneObject* m_pLockOnObject; // 0x71738
    f32 m_lockOnOffsetX; // 0x7173c
    int m_scrolling; // 0x71740
    int m_scrollEnabled; // 0x71744
    int m_lockOn; // 0x71748
    int m_playerFlipped; // 0x7174c: kept over a location reload
    f32 m_playerX; // 0x71750
    u32 m_playerUnknown71754; // 0x71754: the episode save's unknown2EB4C
    int m_shaking; // 0x71758
    int m_shakeAmount; // 0x7175c
    u32 m_shakeStep; // 0x71760: 1..4, the side the scene moves to
    char m_locationName[0x80]; // 0x71764
    char m_locationSubtext[0x80]; // 0x717e4
    char m_unknown71864[0x80]; // 0x71864
    char m_unknown718e4[0x80]; // 0x718e4
    char* m_pLocationName; // 0x71964
    char* m_pLocationSubtext; // 0x71968
    blMutableArray<zamf::SEpisode>* m_pUnknownEpisodes; // 0x7196c
    int m_touching; // 0x71970
    blStringTable m_strings; // 0x71974: eplist.zfep strings
    blStringTable m_episodeStrings; // 0x71988
    blPool<SDropReward, 128>* m_pDropRewards; // 0x7199c
    int m_unknown719a0; // 0x719a0
    int m_unknown719a4; // 0x719a4
    int m_enteringFullScreenUI; // 0x719a8
    int m_enemyTouchIgnored; // 0x719ac: set when a touch drags the scene
    blHashTable<DMerchant*, 4>* m_pMerchants; // 0x719b0
    int m_unknown719b4; // 0x719b4
    int m_saveRequested; // 0x719b8
    Pet* m_pNPCPet; // 0x719bc
    blSceneObject* m_pPurchaseAnim; // 0x719c0
    bloo::BlGraph m_graph; // 0x719c4
    SEpisodeMapData m_mapData; // 0x71a0c
    char m_episodeMapFile[0x80]; // 0x83210
    char m_episodeName[0x80]; // 0x83290
    char m_unknown83310[0x80]; // 0x83310
    int m_enemyDying; // 0x83390
    int m_tutorialEpisode; // 0x83394
    int m_safeZoneEstablished; // 0x83398
    SScoreTable m_scoreTable; // 0x8339c
    SConfigTable m_configTable; // 0x834bc
    int m_playHavenActive; // 0x8395c
    int m_unknown83960; // 0x83960
    int m_firstTimeLaunch; // 0x83964
    blListManager m_lists; // 0x83968
    blLevelObject* m_pCharacterClone; // 0x83990
    DPlayer* m_pPlayer; // 0x83994
    int m_episodeCompleted; // 0x83998
    int m_unknown8399c; // 0x8399c
    int m_unknown839a0; // 0x839a0
    int m_forceSave; // 0x839a4
    blGuardedArray<zamf::SMissionReward, 30> m_missionRewards; // 0x839a8
    int m_unknown85be0; // 0x85be0
    int m_refreshNPCsNextFrame; // 0x85be4
    blGuardedArray<SafeHouse*, 16> m_safeHouses; // 0x85be8
    u32 m_safeHouseCount; // 0x85c28
    int m_unknown85c2c; // 0x85c2c
    u32 m_regenTime1; // 0x85c30
    u32 m_regenTime2; // 0x85c34
    void SpawnObject(blEvent* event);
    void TouchScene(blEvent* event);
};
CHECK_OFFSET(EpisodeManager::SSaveData, soundEnabled, 0x0);
CHECK_OFFSET(EpisodeManager::SSaveData, notificationsEnabled, 0x4);
CHECK_OFFSET(EpisodeManager::SSaveData, gameActive, 0xc);
CHECK_OFFSET(EpisodeManager::SSaveData, firstLaunchTime, 0x18);
CHECK_OFFSET(EpisodeManager::SSaveData, episodeName, 0x50);
CHECK_OFFSET(EpisodeManager::SSaveData, gold, 0x90);
CHECK_OFFSET(EpisodeManager::SSaveData, players, 0x98);
CHECK_OFFSET(EpisodeManager::SSaveData, unknown31D78, 0x31d78);
CHECK_OFFSET(EpisodeManager::SSaveData, inventories, 0x31d7c);
CHECK_OFFSET(EpisodeManager::SSaveData, ratedVersion, 0x41acc);
CHECK_OFFSET(EpisodeManager::SSaveData, tutorialFlags, 0x41ad0);
CHECK_OFFSET(EpisodeManager::SSaveData, shelvedEpisode, 0x41cd8);
CHECK_OFFSET(EpisodeManager::SSaveData, medKitBought, 0x715b8);
CHECK_SIZE(EpisodeManager::SSaveData, 0x715c8);
CHECK_OFFSET(EpisodeManager, m_rewardCount, 0x0);
CHECK_OFFSET(EpisodeManager, m_rewards, 0x4);
CHECK_OFFSET(EpisodeManager, m_unknown84, 0x84);
CHECK_OFFSET(EpisodeManager, m_resetNPCCustomizations, 0x88);
CHECK_OFFSET(EpisodeManager, m_save, 0x90);
CHECK_OFFSET(EpisodeManager, m_unknown71658, 0x71658);
CHECK_OFFSET(EpisodeManager, m_premiumManifest, 0x7165c);
CHECK_OFFSET(EpisodeManager, m_pTutorialArrows, 0x7169c);
CHECK_OFFSET(EpisodeManager, m_pQuests, 0x716a0);
CHECK_OFFSET(EpisodeManager, m_pLabels, 0x716a4);
CHECK_OFFSET(EpisodeManager, m_pVariables, 0x716a8);
CHECK_OFFSET(EpisodeManager, m_pLootObjects, 0x716ac);
CHECK_OFFSET(EpisodeManager, m_pMovePointObjects, 0x716b0);
CHECK_OFFSET(EpisodeManager, m_pMovePoints, 0x716b4);
CHECK_OFFSET(EpisodeManager, m_movePointSwapCount, 0x716b8);
CHECK_OFFSET(EpisodeManager, m_movePointSwaps, 0x716bc);
CHECK_OFFSET(EpisodeManager, m_playerSwapPet, 0x716ec);
CHECK_OFFSET(EpisodeManager, m_pEpisodes, 0x716f0);
CHECK_OFFSET(EpisodeManager, m_pMissions, 0x716f4);
CHECK_OFFSET(EpisodeManager, m_pUnknownBuffer716f8, 0x716f8);
CHECK_OFFSET(EpisodeManager, m_pMapDataBuffer, 0x716fc);
CHECK_OFFSET(EpisodeManager, m_pSceneObjects, 0x71700);
CHECK_OFFSET(EpisodeManager, m_pUnknown71704, 0x71704);
CHECK_OFFSET(EpisodeManager, m_pUnknown7170c, 0x7170c);
CHECK_OFFSET(EpisodeManager, m_pCurrentScene, 0x71710);
CHECK_OFFSET(EpisodeManager, m_unknown71714, 0x71714);
CHECK_OFFSET(EpisodeManager, m_currentLocation, 0x71718);
CHECK_OFFSET(EpisodeManager, m_inBetweenScenes, 0x7171c);
CHECK_OFFSET(EpisodeManager, m_inFullScreenUI, 0x71720);
CHECK_OFFSET(EpisodeManager, m_lastTouch, 0x71724);
CHECK_OFFSET(EpisodeManager, m_pLockOnObject, 0x71738);
CHECK_OFFSET(EpisodeManager, m_lockOnOffsetX, 0x7173c);
CHECK_OFFSET(EpisodeManager, m_lockOn, 0x71748);
CHECK_OFFSET(EpisodeManager, m_playerFlipped, 0x7174c);
CHECK_OFFSET(EpisodeManager, m_playerX, 0x71750);
CHECK_OFFSET(EpisodeManager, m_playerUnknown71754, 0x71754);
CHECK_OFFSET(EpisodeManager, m_shakeStep, 0x71760);
CHECK_OFFSET(EpisodeManager, m_scrollVelocity, 0x7172c);
CHECK_OFFSET(EpisodeManager, m_locationName, 0x71764);
CHECK_OFFSET(EpisodeManager, m_locationSubtext, 0x717e4);
CHECK_OFFSET(EpisodeManager, m_unknown71864, 0x71864);
CHECK_OFFSET(EpisodeManager, m_unknown718e4, 0x718e4);
CHECK_OFFSET(EpisodeManager, m_pLocationName, 0x71964);
CHECK_OFFSET(EpisodeManager, m_pLocationSubtext, 0x71968);
CHECK_OFFSET(EpisodeManager, m_pUnknownEpisodes, 0x7196c);
CHECK_OFFSET(EpisodeManager, m_touching, 0x71970);
CHECK_OFFSET(EpisodeManager, m_strings, 0x71974);
CHECK_OFFSET(EpisodeManager, m_episodeStrings, 0x71988);
CHECK_OFFSET(EpisodeManager, m_pDropRewards, 0x7199c);
CHECK_OFFSET(EpisodeManager, m_unknown719a0, 0x719a0);
CHECK_OFFSET(EpisodeManager, m_unknown719a4, 0x719a4);
CHECK_OFFSET(EpisodeManager, m_enteringFullScreenUI, 0x719a8);
CHECK_OFFSET(EpisodeManager, m_enemyTouchIgnored, 0x719ac);
CHECK_OFFSET(EpisodeManager, m_pMerchants, 0x719b0);
CHECK_OFFSET(EpisodeManager, m_unknown719b4, 0x719b4);
CHECK_OFFSET(EpisodeManager, m_saveRequested, 0x719b8);
CHECK_OFFSET(EpisodeManager, m_pNPCPet, 0x719bc);
CHECK_OFFSET(EpisodeManager, m_pPurchaseAnim, 0x719c0);
CHECK_OFFSET(EpisodeManager, m_graph, 0x719c4);
CHECK_OFFSET(EpisodeManager, m_mapData, 0x71a0c);
CHECK_OFFSET(EpisodeManager, m_episodeMapFile, 0x83210);
CHECK_OFFSET(EpisodeManager, m_episodeName, 0x83290);
CHECK_OFFSET(EpisodeManager, m_unknown83310, 0x83310);
CHECK_OFFSET(EpisodeManager, m_enemyDying, 0x83390);
CHECK_OFFSET(EpisodeManager, m_tutorialEpisode, 0x83394);
CHECK_OFFSET(EpisodeManager, m_safeZoneEstablished, 0x83398);
CHECK_OFFSET(EpisodeManager, m_scoreTable, 0x8339c);
CHECK_OFFSET(EpisodeManager, m_configTable, 0x834bc);
CHECK_OFFSET(EpisodeManager, m_playHavenActive, 0x8395c);
CHECK_OFFSET(EpisodeManager, m_unknown83960, 0x83960);
CHECK_OFFSET(EpisodeManager, m_firstTimeLaunch, 0x83964);
CHECK_OFFSET(EpisodeManager, m_lists, 0x83968);
CHECK_OFFSET(EpisodeManager, m_pCharacterClone, 0x83990);
CHECK_OFFSET(EpisodeManager, m_pPlayer, 0x83994);
CHECK_OFFSET(EpisodeManager, m_episodeCompleted, 0x83998);
CHECK_OFFSET(EpisodeManager, m_unknown8399c, 0x8399c);
CHECK_OFFSET(EpisodeManager, m_unknown839a0, 0x839a0);
CHECK_OFFSET(EpisodeManager, m_forceSave, 0x839a4);
CHECK_OFFSET(EpisodeManager, m_missionRewards, 0x839a8);
CHECK_OFFSET(EpisodeManager, m_unknown85be0, 0x85be0);
CHECK_OFFSET(EpisodeManager, m_refreshNPCsNextFrame, 0x85be4);
CHECK_OFFSET(EpisodeManager, m_safeHouses, 0x85be8);
CHECK_OFFSET(EpisodeManager, m_safeHouseCount, 0x85c28);
CHECK_OFFSET(EpisodeManager, m_unknown85c2c, 0x85c2c);
CHECK_OFFSET(EpisodeManager, m_regenTime1, 0x85c30);
CHECK_OFFSET(EpisodeManager, m_regenTime2, 0x85c34);
CHECK_SIZE(EpisodeManager, 0x85c38);
