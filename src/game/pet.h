// a pet (pet.cpp): follows the player, fetches loot on a cooldown and gives stat bonuses.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"

class blSceneObject;
class blEvent;

class Pet {
public:
    // a pet the player owns. ARM size 0x10.
    struct SSaveData {
        u32 id;       // 0x0
        u32 applied;  // 0x4: the stat bonus is on the player
        u32 fetching; // 0x8: out fetching, or back with loot to collect
        u32 item;     // 0xc: the item being fetched
    };

    // one thing a pet can fetch. ARM size 0x10.
    struct SFetchItem {
        u32 item;     // 0x0: an item hash, or "cash"
        u32 min;      // 0x4
        u32 max;      // 0x8
        u32 cooldown; // 0xc: seconds before the next fetch
    };

    // a pet_defs.zfpt record. ARM size 0xc0.
    struct SPetDefinition {
        char name[0x20];                          // 0x00
        u32 id;                                   // 0x20
        u8 m_pad24[0x8];                          // 0x24
        s32 healthBonus;                          // 0x2c
        s32 energyBonus;                          // 0x30
        s32 bonus34;                              // 0x34: attribute 2
        s32 bonus38;                              // 0x38: attribute 5
        u32 fetchCount;                           // 0x3c
        blGuardedArray<SFetchItem, 8> fetchItems; // 0x40
    };

    Pet(u32 id, blSceneObject* owner, u32 atlas);
    ~Pet();

    // 0017e990
    blSceneObject* GetSceneObject() { return m_pScene; }
    // 0017e9a0: the definition is the start of the pet.
    SPetDefinition* GetBasicData() { return &m_definition; }

    void OnCollectionIconDestroyed(blEvent* event);
    void ReAttachOwnerCBs();
    void CleanUp();
    void OnOwnerDestroyed(blEvent* event);
    void OnPlayerDied(blEvent* event);
    static int ReadInPetDefs();
    void CheckForLoot();
    static void ReleaseData();
    static SPetDefinition* GetPetDataByID(u32 id);
    static SSaveData* GetActivePetData();
    void Place();
    void OnRefreshChat(blEvent* event);
    void OnAnimComplete(blEvent* event);
    void OnAnimStart(blEvent* event);
    void OnOwnerAttacked(blEvent* event);
    void OnPlayerMoved(blEvent* event);
    void Update(blEvent* event);
    void ApplyBonus();
    void RemoveBonus();
    SSaveData GetInitialSaveData();
    void Fetch(u32* items, u32 count);
    void OnReturn(blEvent* event);
    void OnFetchReady(blEvent* event);
    void OnCollectRewards(blEvent* event);
    void OnCollectComplete(blEvent* event);
    void ShowChatBubble();
    void HideChatBubble();
    void HidePet();

private:
    SPetDefinition m_definition;  // 0x00
    blSceneObject* m_pScene;      // 0xc0
    blSceneObject* m_pOwner;      // 0xc4
    blSceneObject* m_pCollectIcon; // 0xc8: the movement_pet.bl2d marker shown when loot is back
    int m_chatHidden;             // 0xcc
};
CHECK_OFFSET(Pet::SPetDefinition, fetchItems, 0x40);
CHECK_SIZE(Pet::SPetDefinition, 0xc0);
CHECK_SIZE(Pet::SSaveData, 0x10);
