// the loot manager (loot_manager.cpp): queued rewards and items that bounce out of a container scene object.
#pragma once

#include "bl.h"
#include "bl_queue.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "decorator_player.h"

class blSceneObject;
class blEvent;
class blLevelObject;

class LootManager : public blSingleton<LootManager> {
public:
    // a reward or item waiting to spawn. ARM size 0x14.
    struct SLootData {
        u8 isReward;      // 0x00: a reward (1) or a loot item (0)
        u32 id;           // 0x04: the reward type or the item's loot id
        u32 amount;       // 0x08
        u32 unknown0C;    // 0x0c: AddLootItem's second flag (unset for rewards)
        f32 x;            // 0x10
    };
    // a spawned reward. ARM size 0x18.
    struct SReward {
        u32 type;                 // 0x00: 4 for an item
        blSceneObject* pObject;   // 0x04
        blSceneObject* pShadow;   // 0x08
        blSceneObject* pSmoke;    // 0x0c: made for items, never shown
        u32 amount;               // 0x10
        u32 id;                   // 0x14: the reward type or the item's loot id
    };
    // a reward saved until it is collected. ARM size 8.
    struct SSavedReward {
        u32 type;   // 0x0: 4 for an item
        u32 amount; // 0x4: the loot id of an item
    };
    // ARM size 8.
    struct SSummaryLoot {
        u32 unknown0; // 0x0
        u32 unknown4; // 0x4
    };
    // the saved rewards. ARM size 0x408.
    struct SLootSaveData {
        u32 locked;                                 // 0x000: SetLootLock
        u32 count;                                  // 0x004
        blGuardedArray<SSavedReward, 128> rewards;  // 0x008
    };
    // the container the loot bounces out of. ARM size 0x1618.
    struct SLoot {
        SLoot();
        ~SLoot();
        blSceneObject* pContainer;          // 0x0000: the scene the root is constrained to
        blSceneObject* pRoot;               // 0x0004: the persistent loot_container object
        u32 rewardCount;                    // 0x0008
        blGuardedArray<SReward, 128> rewards; // 0x000c
        blQueue<SLootData, 128> queue;      // 0x0c0c
        u32 nextSpawnTime;                  // 0x1614: the queue waits until this time (ms)
    };

    LootManager();
    ~LootManager();
    void Init();
    void OnConflictingSaveData(blEvent* event);
    void OnContainerDestroyed(blEvent* event);
    SLoot* CreateLootContainer(blSceneObject* object);
    void AddReward(SLoot* loot, DPlayer::EPlayerReward_Type type, u32 amount, int save, f32 x, u32 delay);
    void SpawnReward(SLoot* loot, DPlayer::EPlayerReward_Type type, u32 amount, f32 x);
    void OnShadowDestroyed(blEvent* event);
    void OnObjectDestroyed(blEvent* event);
    void AddDirectToSummaryLoot(u32 unknown0, u32 unknown4);
    void AddLootItem(SLoot* loot, u32 item, u32 count, int save, int unknown, f32 x, u32 delay);
    blLevelObject* SpawnLootItem(SLoot* loot, u32 item, u32 count, int bounce, f32 x);
    void OnReadyToBounce(blEvent* event);
    void Update();
    void RemoveSavedLoot(DPlayer::EPlayerReward_Type type, u32 amount);
    void SetLootLock(int locked);
    void DropSavedLoot();
    void LoadLoot();
    void AddLootToMarker(u32 item, u32 unused, blVec2 position);
    void OnBounce(blSceneObject* object);
    void OnBounceLand(blSceneObject* object);
    void CollectAll();
    // 0026adec
    void ClearSummaryWorkAround() { m_inScene = 0; }
    void OnCollectAllComplete(blEvent* event);
    void OnCleanUpFinalAnim(blEvent* event);
    void OnTouchReward(blEvent* event);
    void SetUpRewardForCollection(blSceneObject* object, int unknown);
    void OnRewardCollected(blEvent* event);
    void GenerateLootForFriend(class DFriend* character);
    void GenerateLootItemForFriend(class DFriend* character, SLoot* loot);
    void SpawnSummaryLoot();

    u32 m_bounceCount;                          // 0x000: bounces of the last object (names invented)
    blSceneObject* m_pBounceObject;             // 0x004
    SLootSaveData m_save;                       // 0x008
    u32 m_summaryCount;                         // 0x410
    blGuardedArray<SSummaryLoot, 4> m_summary;  // 0x414
    SLoot* m_pLoot;                             // 0x434
    u32 m_inScene;                              // 0x438: the container is a bouncingicons_marker scene, not the current one
};
CHECK_SIZE(LootManager::SLootData, 0x14);
CHECK_SIZE(LootManager::SReward, 0x18);
CHECK_SIZE(LootManager::SLoot, 0x1618);
CHECK_OFFSET(LootManager::SLoot, nextSpawnTime, 0x1614);
CHECK_OFFSET(LootManager, m_pLoot, 0x434);
