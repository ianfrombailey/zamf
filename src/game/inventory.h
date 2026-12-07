// a character's inventory (object name not known). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"

class blEvent;
class blSceneObject;
class blLevelObject;

namespace zamf {
// the cost of a slot: cash, then gold. ARM size 8 (slot_cost_table.zcfg rows).
struct SSlotCost {
    u32 values[2];
};
} // namespace zamf

class CharacterBase;

class Inventory {
public:
    Inventory(CharacterBase* owner);
    ~Inventory();
    // an inventory slot, saved with the inventory (the object pointer is only valid at run time). ARM size 0x48.
    struct SInventoryItem {
        blLevelObject* pObject; // 0x00
        u32 id;                 // 0x04: the loot id
        u32 count;              // 0x08: the stack size
        u32 ammo;               // 0x0c: a weapon's loaded ammo
        f32 durability;         // 0x10: a weapon's durability
        u32 unknown14;          // 0x14: set for a fetch quest's items
        u32 unknown18;          // 0x18: set once the item was seen
        u32 unknown1C;          // 0x1c
        u32 unknown20;          // 0x20
        u8 unknown24[0x14];     // 0x24
        u32 maxDurability;      // 0x38
        u32 unknown3C;          // 0x3c: the identified flag
        u8 unknown40[8];        // 0x40
    };
    // a saved inventory, ARM size 0x1218.
    struct SInventoryStateSerialize {
        u32 name; // 0x0: the manifest name hash
        u32 unsavedCount;  // 0x04: items added since the last save
        u32 savedCount;    // 0x08
        u32 count;         // 0x0c
        u32 softCapacity;  // 0x10: bought slots (8 to 64)
        u32 time; // 0x14: the restock time; the oldest is replaced first
        blGuardedArray<SInventoryItem, 64> items; // 0x18
    };
    u32 NumItems();
    u32 NumSavedItems();
    void RemoveUnsavedItems();
    SInventoryItem* GetItemData(blLevelObject* item);
    int IsPlayerInventory();
    int AddItem(blLevelObject* item, u32 count, int overflow);
    int CanAddToItemStack(blLevelObject* item, u32 count, int overflow);
    int CanAddItem(blLevelObject* item, u32 count, int overflow);
    int AppendItem(blLevelObject* item, u32 count, int overflow);
    u32 GetCurrentStackSizeForItem(blLevelObject* item);
    u32 GetCurrentAmmoForWeapon(blLevelObject* weapon);
    u32 GetTotalStackSize(blLevelObject* item);
    u32 GetTotalStackSize(SInventoryItem* item);
    u32 GetRemainingStackSlots(SInventoryItem* item);
    bool IsStackAtCapacity(SInventoryItem* item);
    int StackItem(blLevelObject* item, SInventoryItem* stack, u32 count, int overflow);
    void RemoveItem(blLevelObject* item, u32 count);
    int IsAtCapacity();
    u32 GetCapacity();
    bool IsAtSoftCapacity();
    bool IsAtMaxSoftCapacity();
    static u32 GetMaxSoftCapacity();
    u32 GetSoftCapacity();
    bool IsAtHardCapacity();
    static u32 GetHardCapacity();
    void ExpandToSize(u32 size);
    blLevelObject* GetItemAtIndex(u32 index);
    blLevelObject* GetItemWithID(u32 id, u32 skip);
    blLevelObject* GetItemWithLootID(u32 id, u32 skip);
    u32 GetNumItemsWithLootID(u32 loot);
    blLevelObject* GetItemWithSceneObject(const blSceneObject* sceneObject);
    SInventoryItem* GetFirstAvailableStack(blLevelObject* item, int stack);
    void SaveItems();
    void SaveEquipmentStats(blLevelObject* item, u32* stats);
    void SetEquipmentStats(blLevelObject* item, const u32* stats);
    void SaveWeaponStats(blLevelObject* item, u32* stats);
    void SetWeaponStats(blLevelObject* item, const u32* stats);
    void SetSaveData(u32 owner, int unused);
    void SetItemData(blLevelObject* item, SInventoryItem* data);
    void SaveItemData(blLevelObject* item, SInventoryItem* data);
    void SetInventorySlotCosts(blGuardedArray<zamf::SSlotCost, 64>* costs);
    zamf::SSlotCost GetInventorySlotCost();
    bool IsInPremiumOverCount();
    void OnConflictingSaveData(blEvent* event);
    int TransferItem(Inventory* to, blLevelObject* item, u32 count, int stack);
    int IsIdentified(blLevelObject* item);
    void Identify(blLevelObject* object);
    // 00176a44
    void SetLastRestockTime(u32 time) { m_pSaveData->time = time; }
    // 00176a58
    u32 GetLastRestockTime() { return m_pSaveData->time; }

    SInventoryStateSerialize* m_pSaveData; // +0
    CharacterBase* m_pOwner;               // +4
    blGuardedArray<zamf::SSlotCost, 64> m_slotCosts; // +8: by soft capacity (23 used)
};
CHECK_SIZE(Inventory::SInventoryItem, 0x48);
CHECK_SIZE(Inventory::SInventoryStateSerialize, 0x1218);
