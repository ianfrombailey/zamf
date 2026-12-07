#include "decorator_merchant.h"
#include "Decomp.h"
#include "character_base.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "inventory.h"
#include "item_components.h"
#include "location_manager.h"
#include "object_factory.h"
#include "zamf_utilities.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_timer.h"

// 001f23fc
DMerchant::DMerchant(ICharacter* decorated)
    : CharacterWrapper(decorated)
{
    m_restockHours = 24;
}

// 00176a10
void DMerchant::SetAdjustments(f32 adjustmentA, f32 adjustmentB)
{
    m_adjustmentA = adjustmentA;
    m_adjustmentB = adjustmentB;
}

// 00176a30
Inventory* DMerchant::GetInventory()
{
    return m_pInventory;
}

// 00179118 (0017919c deleting)
DMerchant::~DMerchant()
{
    CleanMerchant();
    if (m_pInventory != nullptr) {
        delete m_pInventory;
        m_pInventory = nullptr;
    }
}

// 001791bc
void DMerchant::Init()
{
    CharacterBase* base = As<CharacterBase>(nullptr);
    if (base->GetSceneObject() == nullptr)
        return;
    m_pInventory = new Inventory(base);
    base->GetSceneObject()->AddEventCallback(0x12c, base, &CharacterBase::IdleAnimationCompleteCallback, nullptr);
}

// 00179254: a tap walks the player over; the menu shows on arrival.
void DMerchant::OnTouchMerchant(blEvent* event)
{
    if (event->m_type != 100)
        return;
    if (blSingleton<EpisodeManager>::Instance()->GetPlayer()->RunToTarget((blSceneObject*)event->m_pSender) == 0)
        ShowMerchantMenu();
    else
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject()->AddEventCallback(0x12e, this,
            &DMerchant::OnReadyToShowMenu, nullptr);
}

// 001792ec
void DMerchant::OnReadyToShowMenu(blEvent* event)
{
    blSingleton<blTimer>::Instance()->AddDelay(250, this, &DMerchant::OnMerchantShowing, nullptr, 0);
    ((blSceneObject*)event->m_pSender)->RemoveEventCallback(0x12e, this, &DMerchant::OnReadyToShowMenu);
    ShowMerchantMenu();
}

// 00179374
void DMerchant::OnMerchantShowing(blEvent* event) {}

// 00179380: empty in this build.
void DMerchant::ShowMerchantMenu() {}

// 00179388
void DMerchant::ChooseIdleAnimation()
{
    CharacterWrapper::ChooseIdleAnimation();
}

// sets a stocked item's price in the entry's currency (gold, or cash for anything else).
static void L_SetPrice(blLevelObject* item, u32 currency, u32 price)
{
    if (currency == 0 || item->HasComponent(kGoodsComponent_Name) == 0)
        return;
    zamf::SGoodsComponent* goods =
        static_cast<GoodsComponent*>(item->GetComponent(kGoodsComponent_Name))->GetAttributes();
    if (currency == (u32)BlHash("gold")) {
        goods->unknown14 = price;
        goods->unknown0C = 0;
    } else {
        goods->unknown0C = price;
        goods->unknown14 = 0;
    }
}

// a stackable item is added as count stacks.
static void L_AddEntry(Inventory* inventory, blLevelObject* item, u32 count)
{
    if (!L_IsStackable(item)) {
        inventory->AddItem(item, count, 0);
    } else {
        int stack = static_cast<ItemComponent*>(item->GetComponent(kItemComponent_Name))->GetAttributes()->unknown08;
        inventory->AddItem(item, stack * count, 0);
    }
}

// 0017939c: an empty inventory is stocked by rolling every entry once.
void DMerchant::SetManifest(const char* manifest)
{
    BlStrCpy(m_manifest, manifest, 0x80);
    blMutableArray<zamf::SManifestEntry> entries;
    zamf::SMerchantHeader header;
    if (zfDeserializeMerchant(manifest, header, entries) != 0)
        return;
    m_name = header.name;
    m_restockHours = header.restockHours;
    if (m_restockHours == 0)
        m_restockHours = 8;
    SetAdjustments(header.unknownC, header.unknown8);
    m_pInventory->SetSaveData(BlHash(manifest), 1);
    if (GetInventory()->NumItems() != 0)
        return;
    m_pInventory->SetLastRestockTime((u32)BlSecondsSinceReferenceDate(0));
    for (u32 i = 0; (int)i < header.count; i++) {
        if (!(entries[i].chance > BlRandom_NextFloat(0.0f, 1.0f)))
            continue;
        blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(entries[i].id, kZAMF_TemporaryAtlas);
        if (item == nullptr)
            continue;
        L_SetPrice(item, entries[i].currency, entries[i].price);
        L_AddEntry(m_pInventory, item, entries[i].count);
    }
}

// 00179690: weapons and equipment within one level of the player go to six candidate lists (three of each picked);
// anything else is rolled as in SetManifest. With nothing at or below the level, the roll repeats a level lower,
// down to 3.
void DMerchant::SetPremiumManifest(const char* manifest)
{
    BlStrCpy(m_manifest, manifest, 0x80);
    blMutableArray<zamf::SManifestEntry> entries;
    zamf::SMerchantHeader header;
    if (zfDeserializeMerchant(manifest, header, entries) != 0)
        return;
    m_name = header.name;
    m_restockHours = header.restockHours;
    if (m_restockHours == 0)
        m_restockHours = 24;
    SetAdjustments(header.unknownC, header.unknown8);
    m_pInventory->SetSaveData(BlHash(manifest), 1);
    if (GetInventory()->NumItems() != 0)
        return;
    m_pInventory->SetLastRestockTime((u32)BlSecondsSinceReferenceDate(0));
    blSingleton<EpisodeManager>::Instance()->SetPremiumMerchantRestockTime(BlSecondsSinceReferenceDate(0));
    u32 level = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetAttributeValue(kAttributeLevel);
    blGuardedArray<SPremiumSpawn, 25> weaponsBelow;
    blGuardedArray<SPremiumSpawn, 25> weapons;
    blGuardedArray<SPremiumSpawn, 25> weaponsAbove;
    blGuardedArray<SPremiumSpawn, 25> equipmentBelow;
    blGuardedArray<SPremiumSpawn, 25> equipment;
    blGuardedArray<SPremiumSpawn, 25> equipmentAbove;
    u32 numWeaponsBelow = 0;
    u32 numWeapons = 0;
    u32 numWeaponsAbove = 0;
    u32 numEquipmentBelow = 0;
    u32 numEquipment = 0;
    u32 numEquipmentAbove = 0;
    u32 i = 0;
    while ((int)i < header.count + 1) {
        if ((int)i == header.count) {
            if (numWeaponsAbove != 0 || numEquipment != 0 || numEquipmentAbove != 0 || numWeapons != 0 || level < 4)
                break;
            i = 0;
            numWeaponsBelow = 0;
            numWeapons = 0;
            numWeaponsAbove = 0;
            numEquipmentBelow = 0;
            numEquipment = 0;
            numEquipmentAbove = 0;
            level--;
        }
        if (entries[i].chance > BlRandom_NextFloat(0.0f, 1.0f)) {
            bool listed = false;
            u32 id = entries[i].id;
            u32 metatype = blSingleton<LocationManager>::Instance()->GetLootMetatype(id);
            blGuardedArray<SPremiumSpawn, 25>* list = nullptr;
            u32* count = nullptr;
            if (metatype == kMetatype_Weapon) {
                zamf::SWeapon info = blSingleton<LocationManager>::Instance()->GetWeaponInfo(id);
                u32 attributes[0x11];
                memcpy(attributes, &info.rest[6], 0x44);
                if (level == attributes[3]) {
                    list = &weapons;
                    count = &numWeapons;
                } else if (attributes[3] - 1 == level) {
                    list = &weaponsAbove;
                    count = &numWeaponsAbove;
                } else if (attributes[3] + 1 == level) {
                    list = &weaponsBelow;
                    count = &numWeaponsBelow;
                }
                listed = true;
            } else if (metatype == kMetatype_Equipment) {
                zamf::SEquipment info = blSingleton<LocationManager>::Instance()->GetEquipmentInfo(entries[i].id);
                u32 attributes[0x11];
                memcpy(attributes, &info.rest[6], 0x44);
                if (level == attributes[3]) {
                    list = &equipment;
                    count = &numEquipment;
                } else if (attributes[3] - 1 == level) {
                    list = &equipmentAbove;
                    count = &numEquipmentAbove;
                } else if (attributes[3] + 1 == level) {
                    list = &equipmentBelow;
                    count = &numEquipmentBelow;
                }
                listed = true;
            }
            if (list != nullptr) {
                (*list)[*count].id = id;
                (*list)[*count].currency = entries[i].currency;
                (*list)[*count].price = entries[i].price;
                (*count)++;
            }
            if (!listed) {
                blLevelObject* item = blSingleton<ObjectFactory>::Instance()->CreateLoot(id, kZAMF_SceneAtlas);
                if (item != nullptr) {
                    L_SetPrice(item, entries[i].currency, entries[i].price);
                    L_AddEntry(m_pInventory, item, entries[i].count);
                }
            }
        }
        i++;
    }
    // up to three from each list: all of a short list, else random picks (a picked slot is zeroed).
    auto pick = [this](blGuardedArray<SPremiumSpawn, 25>& list, u32 count) {
        u32 picked = 0;
        if (count < 3) {
            for (u32 j = 0; j < count; j++)
                AddPremiumItemToInventory(list[j].id, list[j].currency, list[j].price);
        } else {
            while (picked < 3) {
                u32 index = BlRandom_NextUInt(0, count - 1);
                if (list[index].id != 0) {
                    AddPremiumItemToInventory(list[index].id, list[index].currency, list[index].price);
                    list[index].id = 0;
                    picked++;
                }
            }
        }
    };
    pick(equipmentBelow, numEquipmentBelow);
    pick(equipment, numEquipment);
    pick(equipmentAbove, numEquipmentAbove);
    pick(weaponsBelow, numWeaponsBelow);
    pick(weapons, numWeapons);
    pick(weaponsAbove, numWeaponsAbove);
}

// 0017a438
void DMerchant::AddPremiumItemToInventory(u32 item, u32 currency, u32 price)
{
    blLevelObject* object = blSingleton<ObjectFactory>::Instance()->CreateLoot(item, kZAMF_SceneAtlas);
    if (object == nullptr)
        return;
    L_SetPrice(object, currency, price);
    m_pInventory->AddItem(object, 1, 0);
}

// 0017a514: a .zfmm file: the header, then count entries of 0x14 bytes.
int zfDeserializeMerchant(const char* manifest, zamf::SMerchantHeader& header,
    blMutableArray<zamf::SManifestEntry>& entries)
{
    void* buffer = BlMutableBuffer_CreateInt(0x294, __FILE__, __LINE__, nullptr);
    int error = BlResourceMgr_LoadBlFile(manifest, 0x4d4d465a, 2, buffer, nullptr);
    if (error != 0)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    header.count = (int)data[0];
    memcpy(&header.unknownC, &data[3], 4);
    memcpy(&header.unknown8, &data[2], 4);
    header.name = data[1];
    header.restockHours = data[4];
    u32* cursor = data + 5;
    for (int i = 0; i < header.count; i++) {
        zamf::SManifestEntry entry;
        entry.id = cursor[0];
        entry.count = cursor[1];
        memcpy(&entry.chance, &cursor[2], 4);
        entry.currency = cursor[3];
        entry.price = cursor[4];
        entries.PushBack(entry);
        cursor += 5;
    }
    BlMutableBuffer_Destroy(buffer);
    return 0;
}

// 0017a61c: restocks once a restock period (hours) has started since the last restock, counted from the first
// launch; a zero restock time always restocks.
void DMerchant::RefreshMerchant(int premium)
{
    u32 first = blSingleton<EpisodeManager>::Instance()->GetFirstLaunchTime();
    u32 now = (u32)BlSecondsSinceReferenceDate(0);
    u32 last = m_pInventory->GetLastRestockTime();
    bool restock = true;
    if (!BlFloatEqu((f32)last, 0.0f, 1.0f)) {
        if ((now - first) / (m_restockHours * 3600) <= (last - first) / (m_restockHours * 3600))
            restock = false;
    }
    if (!restock)
        return;
    ClearInventory();
    if (premium == 0)
        SetManifest(m_manifest);
    else
        SetPremiumManifest(m_manifest);
}

// 0017a718
void DMerchant::CleanMerchant()
{
    As<CharacterBase>(nullptr)->GetLevelObject()->ClearLocked();
    As<CharacterBase>(nullptr)->GetSceneObject()->RemoveAllEventCallbacks();
    for (u32 i = 0; i < m_pInventory->NumItems(); i++)
        m_pInventory->GetItemAtIndex(i)->ClearLocked();
}

// 0017a79c
void DMerchant::ClearInventory()
{
    while (m_pInventory->GetItemAtIndex(0) != nullptr) {
        blLevelObject* item = m_pInventory->GetItemAtIndex(0);
        m_pInventory->RemoveItem(item, (u32)-1);
        item->Recycle();
    }
}
