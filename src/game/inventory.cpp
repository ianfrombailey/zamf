// a character's inventory: up to 64 slots in a saved SInventoryStateSerialize, each holding a live loot object.
#include "inventory.h"
#include "character_base.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "item_components.h"
#include "object_factory.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"

// 001dfba4: an item whose stack holds more than one. the name is invented; the function sits before this object.
static int L_HasStackSize(blLevelObject* item)
{
    int stacks = 0;
    if (item->HasComponent(kItemComponent_Name) != 0 &&
        static_cast<ItemComponent*>(item->GetComponent(kItemComponent_Name))->GetAttributes()->unknown08 > 1)
        stacks = 1;
    return stacks;
}

// the stats block of a slot (0x24 on): equipment stats (6 words) or weapon stats (9 words).
static u32* L_Stats(Inventory::SInventoryItem* item)
{
    return reinterpret_cast<u32*>(item->unknown24);
}

// 001e1d40
Inventory::Inventory(CharacterBase* owner)
{
    m_pSaveData = nullptr;
    m_pOwner = owner;
    BlMemZero(&m_slotCosts, 0x200);
}

// 001e1d70: the slot objects go back to their pools.
Inventory::~Inventory()
{
    if (m_pSaveData == nullptr)
        return;
    for (u32 i = 0; i < m_pSaveData->count; i++) {
        if (m_pSaveData->items[i].pObject != nullptr) {
            m_pSaveData->items[i].pObject->ClearLocked();
            m_pSaveData->items[i].pObject->Recycle();
        }
    }
}

// 001e1e00
u32 Inventory::NumItems()
{
    return m_pSaveData == nullptr ? 0 : m_pSaveData->count;
}

// 001e1e1c
u32 Inventory::NumSavedItems()
{
    return m_pSaveData == nullptr ? 0 : m_pSaveData->savedCount;
}

// 001e1e38: unsaved items are dropped except the equipped ones, which stay as unsaved.
void Inventory::RemoveUnsavedItems()
{
    if (m_pSaveData->count == m_pSaveData->savedCount)
        return;
    u32 kept = 0;
    for (u32 i = m_pSaveData->savedCount; i < m_pSaveData->count; i++) {
        DPlayer* player = m_pOwner->GetHeadDecorator()->As<DPlayer>(nullptr);
        if (player->IsEquipped(m_pSaveData->items[i].pObject) == 0)
            m_pSaveData->items[i].pObject->ClearLocked();
        else
            kept++;
    }
    m_pSaveData->unsavedCount = kept;
    m_pSaveData->count = m_pSaveData->savedCount + m_pSaveData->unsavedCount;
}

// 001e1f04
Inventory::SInventoryItem* Inventory::GetItemData(blLevelObject* item)
{
    if (item == nullptr)
        return nullptr;
    u32 count = NumItems();
    for (u32 i = 0; i < count; i++) {
        if (m_pSaveData->items[i].pObject == item)
            return &m_pSaveData->items[i];
    }
    return nullptr;
}

// 001e1f6c
int Inventory::IsPlayerInventory()
{
    if (m_pOwner != nullptr &&
        m_pOwner == blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr))
        return 1;
    return 0;
}

// 001e1fb0: onto a stack with room, else into a new slot.
int Inventory::AddItem(blLevelObject* item, u32 count, int overflow)
{
    if (NumItems() == 0)
        return AppendItem(item, count, overflow);
    if (L_HasStackSize(item) != 0) {
        SInventoryItem* stack = GetFirstAvailableStack(item, overflow);
        if (stack != nullptr && StackItem(item, stack, count, overflow) != 0)
            return 1;
    }
    return AppendItem(item, count, overflow);
}

// 001e2040
int Inventory::CanAddToItemStack(blLevelObject* item, u32 count, int overflow)
{
    if (L_HasStackSize(item) != 0 &&
        (GetCurrentStackSizeForItem(item) + count <= GetTotalStackSize(item) || overflow != 0))
        return 1;
    return 0;
}

// 001e20a0: room in a slot, on a matching stack, or (overflowing) up to 3 over the player's capacity.
int Inventory::CanAddItem(blLevelObject* item, u32 count, int overflow)
{
    int stacks = L_HasStackSize(item);
    if (stacks == 0 && IsAtCapacity() == 0)
        return 1;
    if (stacks != 0 && overflow != 0 && IsPlayerInventory() == 0)
        return 1;
    u32 total = GetTotalStackSize(item);
    if (stacks != 0) {
        GoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
        u32 n = NumItems();
        for (u32 i = 0; i < n; i++) {
            GoodsComponent* other =
                static_cast<GoodsComponent*>(m_pSaveData->items[i].pObject->GetComponent(kGoodsComponent_Name));
            if (goods->GetAttributes()->unknown00[0] == other->GetAttributes()->unknown00[0] &&
                m_pSaveData->items[i].count + count <= total)
                return 1;
        }
    }
    if (IsAtCapacity() == 0)
        return 1;
    u32 n = NumItems();
    u32 soft = GetSoftCapacity();
    u32 over = 0;
    if (IsPlayerInventory() != 0 && n > soft)
        over = n - soft;
    if (overflow == 0 || over > 2)
        return 0;
    return 1;
}

// 001e2248: a new slot for the item (a player's full inventory refuses unless overflowing). weapons come loaded
// and the first one is equipped; equipment starts unidentified. the stored count stays 0 when 0 is asked
// (faithful: the 1 is set after the copy).
int Inventory::AppendItem(blLevelObject* item, u32 count, int overflow)
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    if (overflow == 0 && IsPlayerInventory() != 0 && IsAtCapacity() != 0)
        return 0;
    u32 fetch = 0;
    if (IsPlayerInventory() != 0 &&
        blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(item) != 0)
        fetch = 1;
    GoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
    SInventoryItem slot;
    BlMemZero(&slot.id, 0x44);
    slot.count = count;
    slot.id = goods->GetAttributes()->unknown00[0];
    BlMemZero(&slot.durability, 4);
    slot.unknown14 = fetch;
    slot.unknown18 = fetch != 0;
    if (item->HasComponent(kItemComponent_Name) != 0)
        slot.unknown18 = 1;
    u32 index = m_pSaveData->count;
    m_pSaveData->items[index].pObject = item;
    memcpy(&m_pSaveData->items[index].id, &slot.id, 0x44);
    if (slot.count == 0)
        slot.count = 1;
    m_pSaveData->count++;
    m_pSaveData->unsavedCount++;
    if (item->HasComponent(kWeaponComponent_Name) != 0) {
        WeaponComponent* weapon = static_cast<WeaponComponent*>(item->GetComponent(kWeaponComponent_Name));
        if (weapon != nullptr) {
            m_pSaveData->items[index].ammo = weapon->GetAttributes()->unknown0C;
            DPlayer* owner = blSingleton<EpisodeManager>::Instance()->GetPlayer();
            if (m_pOwner == player && !owner->HasWeaponEquipped() &&
                blSingleton<EpisodeManager>::Instance()->IsInFullScreenUI() == 0)
                owner->EquipItem(item, 4);
        }
    }
    if (item->HasComponent(kEquipmentComponent_Name) != 0) {
        EquipmentComponent* equipment = static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name));
        equipment->GetAttributes()->unknown04 = equipment->GetAttributes()->unknown08;
        m_pSaveData->items[index].unknown3C = 0;
    }
    SaveItemData(item, &m_pSaveData->items[index]);
    item->SetLocked();
    return 1;
}

// 001e2510
u32 Inventory::GetCurrentStackSizeForItem(blLevelObject* item)
{
    SInventoryItem* data = GetItemData(item);
    return data == nullptr ? 0 : data->count;
}

// 001e253c
u32 Inventory::GetCurrentAmmoForWeapon(blLevelObject* weapon)
{
    SInventoryItem* data = GetItemData(weapon);
    return data == nullptr ? 0 : data->ammo;
}

// 001e2568
u32 Inventory::GetTotalStackSize(blLevelObject* item)
{
    if (item->HasComponent(kItemComponent_Name) == 0)
        return 1;
    return static_cast<ItemComponent*>(item->GetComponent(kItemComponent_Name))->GetAttributes()->unknown08;
}

// 001e25c4: 0 for a slot without an item component.
u32 Inventory::GetTotalStackSize(SInventoryItem* item)
{
    if (item->pObject->HasComponent(kItemComponent_Name) == 0)
        return 0;
    return static_cast<ItemComponent*>(item->pObject->GetComponent(kItemComponent_Name))->GetAttributes()->unknown08;
}

// 001e2624
u32 Inventory::GetRemainingStackSlots(SInventoryItem* item)
{
    return GetTotalStackSize(item) - item->count;
}

// 001e2658
bool Inventory::IsStackAtCapacity(SInventoryItem* item)
{
    if (L_HasStackSize(item->pObject) == 0)
        return true;
    return GetTotalStackSize(item) <= item->count;
}

// 001e26a8: adds to a stack; what does not fit goes to a new object of the same loot (when there is room).
int Inventory::StackItem(blLevelObject* item, SInventoryItem* stack, u32 count, int overflow)
{
    int stackable = L_HasStackSize(stack->pObject);
    int itemStackable = L_HasStackSize(item);
    bool add;
    if (stackable == 0 || itemStackable == 0 ||
        (IsStackAtCapacity(stack) && (overflow == 0 || IsPlayerInventory() != 0)))
        add = false;
    else
        add = true;
    if (!add)
        return 0;
    u32 room = GetRemainingStackSlots(stack);
    if ((overflow == 0 || IsPlayerInventory() != 0) && room < count) {
        stack->count = GetTotalStackSize(stack);
        blLevelObject* rest = blSingleton<ObjectFactory>::Instance()->CreateLoot(stack->pObject->GetLootID(), 0);
        if (rest == nullptr)
            return 0;
        if (IsAtCapacity() == 0)
            return AddItem(rest, count - room, overflow);
        return 1;
    }
    stack->count = stack->count + count;
    return 1;
}

// 001e27cc: count -1 removes the slot; else the stack shrinks and the slot goes when it is empty.
void Inventory::RemoveItem(blLevelObject* item, u32 count)
{
    if (count == 0)
        return;
    u32 n = NumItems();
    for (u32 i = 0; i < n; i++) {
        SInventoryItem* slot = &m_pSaveData->items[i];
        if (slot->pObject != item)
            continue;
        if (count == (u32)-1) {
            if (i < m_pSaveData->savedCount)
                m_pSaveData->savedCount--;
            m_pSaveData->items.RemoveAt(i);
            m_pSaveData->count--;
            item->ClearLocked();
            return;
        }
        if (slot->count < count)
            return;
        slot->count = slot->count - count;
        if (slot->count != 0)
            return;
        m_pSaveData->items.RemoveAt(i);
        m_pSaveData->count--;
        item->ClearLocked();
        return;
    }
}

// 001e28b8: the player's inventory fills at its bought size, others at 64.
int Inventory::IsAtCapacity()
{
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory() == this)
        return IsAtSoftCapacity() || IsAtMaxSoftCapacity();
    return IsAtHardCapacity();
}

// 001e2910
u32 Inventory::GetCapacity()
{
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetInventory() == this)
        return GetSoftCapacity();
    return GetHardCapacity();
}

// 001e2954
bool Inventory::IsAtSoftCapacity()
{
    return m_pSaveData->softCapacity <= NumItems();
}

// 001e2978
bool Inventory::IsAtMaxSoftCapacity()
{
    return NumItems() > 0x16;
}

// 001e2998
u32 Inventory::GetMaxSoftCapacity()
{
    return 0x17;
}

// 001e29a4
u32 Inventory::GetSoftCapacity()
{
    return m_pSaveData->softCapacity;
}

// 001e29b4
bool Inventory::IsAtHardCapacity()
{
    return NumItems() > 0x3f;
}

// 001e29d4
u32 Inventory::GetHardCapacity()
{
    return 0x40;
}

// 001e29e0
void Inventory::ExpandToSize(u32 size)
{
    if (IsAtHardCapacity())
        return;
    if (size > 0x40)
        size = 0x40;
    m_pSaveData->softCapacity = size;
}

// 001e2a1c
blLevelObject* Inventory::GetItemAtIndex(u32 index)
{
    if (m_pSaveData->count == 0)
        return nullptr;
    return m_pSaveData->items[index].pObject;
}

// 001e2a50: the skip-th object with the id.
blLevelObject* Inventory::GetItemWithID(u32 id, u32 skip)
{
    u32 n = NumItems();
    for (u32 i = 0; i < n; i++) {
        if (m_pSaveData->items[i].pObject->GetUID() == id && skip-- == 0)
            return m_pSaveData->items[i].pObject;
    }
    return nullptr;
}

// 001e2ae4
blLevelObject* Inventory::GetItemWithLootID(u32 id, u32 skip)
{
    u32 n = NumItems();
    for (u32 i = 0; i < n; i++) {
        if (m_pSaveData->items[i].pObject->GetLootID() == id && skip-- == 0)
            return m_pSaveData->items[i].pObject;
    }
    return nullptr;
}

// 001e2b78: stacks count their size.
u32 Inventory::GetNumItemsWithLootID(u32 loot)
{
    u32 total = 0;
    u32 n = NumItems();
    for (u32 i = 0; i < n; i++) {
        if (m_pSaveData->items[i].pObject->GetLootID() != loot)
            continue;
        if (L_HasStackSize(m_pSaveData->items[i].pObject) == 0)
            total++;
        else
            total += GetCurrentStackSizeForItem(m_pSaveData->items[i].pObject);
    }
    return total;
}

// 001e2c3c
blLevelObject* Inventory::GetItemWithSceneObject(const blSceneObject* sceneObject)
{
    u32 n = NumItems();
    for (u32 i = 0; i < n; i++) {
        blLevelObject* object = m_pSaveData->items[i].pObject;
        if (object->GetSceneObject() == sceneObject)
            return object;
    }
    return nullptr;
}

// 001e2cac: the first stack of the same goods with room left (any stack when `stack` is set outside the player's
// inventory). the player's fetch quest targets skip stacks whose +0x14 is clear.
Inventory::SInventoryItem* Inventory::GetFirstAvailableStack(blLevelObject* item, int stack)
{
    bool fetch;
    if (IsPlayerInventory() != 0 &&
        blSingleton<EpisodeManager>::Instance()->GetQuestManager()->IsFetchTarget(item) != 0)
        fetch = true;
    else
        fetch = false;
    u32 total = GetTotalStackSize(item);
    u32 count = NumItems();
    for (u32 i = 0; i < count; i++) {
        blLevelObject* other = m_pSaveData->items[i].pObject;
        GoodsComponent* goods = static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name));
        GoodsComponent* otherGoods = static_cast<GoodsComponent*>(other->GetComponent(kGoodsComponent_Name));
        u32 id = goods->GetAttributes()->unknown00[0];
        if (id != otherGoods->GetAttributes()->unknown00[0])
            continue;
        bool skip;
        if (fetch && m_pSaveData->items[i].unknown14 == 0)
            skip = true;
        else
            skip = false;
        if (skip)
            continue;
        bool room;
        if ((stack == 0 || IsPlayerInventory() != 0) && m_pSaveData->items[i].count >= total)
            room = false;
        else
            room = true;
        if (room)
            return &m_pSaveData->items[i];
    }
    return nullptr;
}

// 001e2e1c
void Inventory::SaveItems()
{
    m_pSaveData->savedCount = m_pSaveData->count;
    m_pSaveData->unsavedCount = 0;
}

// 001e2e38: required level, four bonuses and the max durability.
void Inventory::SaveEquipmentStats(blLevelObject* item, u32* stats)
{
    if (item->HasComponent(kEquipmentComponent_Name) == 0)
        return;
    zamf::SBonusComponent* bonuses =
        static_cast<BonusesComponent*>(item->GetComponent(kBonusesComponent_Name))->GetAttributes();
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    stats[0] = equipment->unknown14;
    stats[1] = bonuses->values[1];
    stats[2] = bonuses->values[4];
    stats[3] = bonuses->values[0];
    stats[4] = bonuses->values[3];
    stats[5] = (u32)equipment->unknown08;
}

// 001e2ef8: the required level is capped by the level stat.
void Inventory::SetEquipmentStats(blLevelObject* item, const u32* stats)
{
    if (item->HasComponent(kEquipmentComponent_Name) == 0)
        return;
    zamf::SBonusComponent* bonuses =
        static_cast<BonusesComponent*>(item->GetComponent(kBonusesComponent_Name))->GetAttributes();
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    equipment->unknown14 = stats[0];
    bonuses->values[1] = stats[1];
    bonuses->values[4] = stats[2];
    bonuses->values[0] = stats[3];
    bonuses->values[3] = stats[4];
    equipment->unknown08 = (f32)stats[5];
    if (equipment->unknown14 < equipment->unknown2C)
        equipment->unknown2C = equipment->unknown14;
}

// 001e2fd8: the equipment stats plus the weapon's first word, the damage type and the number of set attack slots.
void Inventory::SaveWeaponStats(blLevelObject* item, u32* stats)
{
    if (item->HasComponent(kWeaponComponent_Name) == 0)
        return;
    u32* weapon = reinterpret_cast<u32*>(
        static_cast<WeaponComponent*>(item->GetComponent(kWeaponComponent_Name))->GetAttributes());
    zamf::SBonusComponent* bonuses =
        static_cast<BonusesComponent*>(item->GetComponent(kBonusesComponent_Name))->GetAttributes();
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    stats[0] = equipment->unknown14;
    stats[6] = weapon[0];
    stats[1] = bonuses->values[1];
    stats[2] = bonuses->values[4];
    stats[3] = bonuses->values[0];
    stats[4] = bonuses->values[3];
    stats[5] = (u32)equipment->unknown08;
    stats[8] = weapon[5];
    u32 slots = 0;
    while (slots < 5 && weapon[slots + 6] != 0)
        slots++;
    stats[7] = slots;
}

// 001e3100: the attack slots past the saved count are cleared.
void Inventory::SetWeaponStats(blLevelObject* item, const u32* stats)
{
    if (item->HasComponent(kWeaponComponent_Name) == 0)
        return;
    u32* weapon = reinterpret_cast<u32*>(
        static_cast<WeaponComponent*>(item->GetComponent(kWeaponComponent_Name))->GetAttributes());
    zamf::SBonusComponent* bonuses =
        static_cast<BonusesComponent*>(item->GetComponent(kBonusesComponent_Name))->GetAttributes();
    zamf::SEquipmentComponent* equipment =
        static_cast<EquipmentComponent*>(item->GetComponent(kEquipmentComponent_Name))->GetAttributes();
    equipment->unknown14 = stats[0];
    weapon[0] = stats[6];
    bonuses->values[1] = stats[1];
    bonuses->values[4] = stats[2];
    bonuses->values[0] = stats[3];
    bonuses->values[3] = stats[4];
    equipment->unknown08 = (f32)stats[5];
    weapon[5] = stats[8];
    if (equipment->unknown14 < equipment->unknown2C)
        equipment->unknown2C = equipment->unknown14;
    for (u32 i = 0; i < 5 - stats[7]; i++)
        weapon[10 - i] = 0;
}

// 001e3248: binds the saved inventory and rebuilds its objects (persistent unless asked not to); equipment
// durability comes back from the saved wear. at least 8 slots.
void Inventory::SetSaveData(u32 owner, int unused)
{
    m_pSaveData = blSingleton<EpisodeManager>::Instance()->GetInventoryData(owner);
    u32 count = m_pSaveData->count;
    for (u32 i = 0; i < count; i++) {
        blLevelObject* object =
            blSingleton<ObjectFactory>::Instance()->CreateLoot(m_pSaveData->items[i].id, kZAMF_SceneAtlas);
        if (object == nullptr)
            continue;
        object->SetLocked();
        if (object->GetSceneObject() != nullptr)
            object->GetSceneObject()->SetPersistent(unused == 0);
        SetItemData(object, &m_pSaveData->items[i]);
        m_pSaveData->items[i].pObject = object;
        if (object->HasComponent(kEquipmentComponent_Name) != 0) {
            EquipmentComponent* equipment =
                static_cast<EquipmentComponent*>(object->GetComponent(kEquipmentComponent_Name));
            equipment->GetAttributes()->unknown04 =
                equipment->GetAttributes()->unknown08 - m_pSaveData->items[i].durability;
        }
    }
    if (m_pSaveData->softCapacity < 8)
        m_pSaveData->softCapacity = 8;
}

// 001e33c8: the goods' two saved words and the equipment or weapon stats.
void Inventory::SetItemData(blLevelObject* item, SInventoryItem* data)
{
    if (item->HasComponent(kGoodsComponent_Name) != 0) {
        zamf::SGoodsComponent* goods =
            static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name))->GetAttributes();
        goods->unknown14 = data->unknown1C;
        goods->unknown0C = data->unknown20;
    }
    if (item->GetMetatype() == kMetatype_Equipment)
        SetEquipmentStats(item, L_Stats(data));
    else if (item->GetMetatype() == kMetatype_Weapon)
        SetWeaponStats(item, L_Stats(data));
}

// 001e34b4
void Inventory::SaveItemData(blLevelObject* item, SInventoryItem* data)
{
    if (item->HasComponent(kGoodsComponent_Name) != 0) {
        zamf::SGoodsComponent* goods =
            static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name))->GetAttributes();
        data->unknown1C = goods->unknown14;
        data->unknown20 = goods->unknown0C;
    }
    if (item->GetMetatype() == kMetatype_Equipment)
        SaveEquipmentStats(item, L_Stats(data));
    else if (item->GetMetatype() == kMetatype_Weapon)
        SaveWeaponStats(item, L_Stats(data));
}

// 001e3584
void Inventory::SetInventorySlotCosts(blGuardedArray<zamf::SSlotCost, 64>* costs)
{
    BlMemCpy(&m_slotCosts, costs, 0x200);
}

// 001e35a8: the next slot's price, by the bought size (23 at most).
zamf::SSlotCost Inventory::GetInventorySlotCost()
{
    u32 index = m_pSaveData->softCapacity;
    if (index > 0x16)
        index = 0x17;
    return m_slotCosts[index];
}

// 001e35e8: more items than the capacity.
bool Inventory::IsInPremiumOverCount()
{
    u32 capacity = GetCapacity();
    u32 count = NumItems();
    u32 over = count < capacity ? 0 : count - capacity;
    return (int)over > 0;
}

// 001e362c
void Inventory::OnConflictingSaveData(blEvent* event) {}

// 001e3638: moves count of the item into the other inventory: the whole item when it is a single full stack,
// otherwise onto a free stack there or as a new loot object.
int Inventory::TransferItem(Inventory* to, blLevelObject* item, u32 count, int stack)
{
    if (to->CanAddItem(item, count, stack) == 0)
        return 0;
    u32 current = GetCurrentStackSizeForItem(item);
    u32 total = GetTotalStackSize(item);
    u32 capacity = to->GetCapacity();
    u32 used = to->NumItems();
    u32 over = (used < capacity || stack == 0) ? 0 : used - capacity;
    int result;
    if (current == count && total == 1) {
        if (stack == 0)
            RemoveItem(item, count);
        result = to->AddItem(item, count, 0);
        if (result != 0) {
            to->Identify(item);
            L_MarkItemSeen(item, to);
        }
        return result;
    }
    RemoveItem(item, count);
    SInventoryItem* data = to->GetFirstAvailableStack(item, stack);
    if (data != nullptr && (stack != 0 || data->count + count <= total)) {
        result = to->AddItem(item, count, stack);
        if (result != 0) {
            to->Identify(item);
            L_MarkItemSeen(data->pObject, to);
        }
        return result;
    }
    if (over >= 3)
        return 0;
    blLevelObject* loot = blSingleton<ObjectFactory>::Instance()->CreateLoot(item->GetLootID(), 0);
    if (loot == nullptr)
        return 0;
    to->Identify(loot);
    result = to->AddItem(loot, count, stack);
    if (result == 0) {
        loot->Recycle();
    } else {
        to->Identify(loot);
        if (to->GetItemData(loot) == nullptr)
            loot->Recycle();
        else
            L_MarkItemSeen(loot, to);
    }
    return result;
}

// 001e3828: equipment's identified flag.
int Inventory::IsIdentified(blLevelObject* item)
{
    SInventoryItem* data = GetItemData(item);
    if (data != nullptr && item->GetMetatype() == kMetatype_Equipment)
        return data->unknown3C;
    return 0;
}

// 001e3880
void Inventory::Identify(blLevelObject* object)
{
    if (object->GetMetatype() != kMetatype_Equipment)
        return;
    SInventoryItem* data = GetItemData(object);
    if (data != nullptr)
        data->unknown3C = 1;
}
