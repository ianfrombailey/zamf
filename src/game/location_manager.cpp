// the location manager: the game's loot tables and the current location's markers.
#include "location_manager.h"

#include "Decomp.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "bl_tweaker.h"
#include "bl_func.h"
#include "bl_2dscene.h"
#include "episode_manager.h"
#include "global.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"

// 001e90f4
LocationManager::LocationManager()
{
    m_unknown0 = 0;
    m_pAttacks = nullptr;
    m_pWeapons = nullptr;
    m_pItems = nullptr;
    m_pEquipment = nullptr;
    m_pAttacks = new blHashTable<zamf::SAttackType, 4>(0x100);
    m_pWeapons = new blHashTable<zamf::SWeapon, 4>(0x400);
    m_pItems = new blHashTable<zamf::SItem, 4>(0x80);
    m_pEquipment = new blHashTable<zamf::SEquipment, 4>(0x200);
    BlMemZero(&m_itemStrings, sizeof(m_itemStrings));
    BlMemZero(&m_weaponStrings, sizeof(m_weaponStrings));
    BlMemZero(&m_equipmentStrings, sizeof(m_equipmentStrings));
    BlMemZero(&m_attackStrings, sizeof(m_attackStrings));
}

// 001e91e8
LocationManager::~LocationManager()
{
    if (m_pAttacks != nullptr) {
        delete m_pAttacks;
        m_pAttacks = nullptr;
    }
    if (m_pWeapons != nullptr) {
        delete m_pWeapons;
        m_pWeapons = nullptr;
    }
    if (m_pItems != nullptr) {
        delete m_pItems;
        m_pItems = nullptr;
    }
    if (m_pEquipment != nullptr) {
        delete m_pEquipment;
        m_pEquipment = nullptr;
    }
    BlStringTable_Free(&m_itemStrings);
    BlStringTable_Free(&m_weaponStrings);
    BlStringTable_Free(&m_equipmentStrings);
    BlStringTable_Free(&m_attackStrings);
}

// 001e92bc
void LocationManager::Init()
{
    m_unknown0 = 0;
    CreateAttackTable();
    CreateItemTable();
    CreateWeaponsTable();
    CreateEquipmentTable();
}

// 001e92ec
blErrorCode LocationManager::RegisterAttackTableItem(u32 id)
{
    zamf::SAttackType* attack = m_pAttacks->GetItem(id);
    if (attack == nullptr)
        return static_cast<blErrorCode>(0xd);
    BlTweaker_RegisterTweakable(&attack->description, kBlTweakableString, "Attack Description");
    BlTweaker_RegisterTweakable(&attack->ammoCost, kBlTweakableUInt, "Ammo Cost");
    BlTweaker_RegisterTweakable(&attack->minDamage, kBlTweakableInt, "Min Damage");
    BlTweaker_RegisterTweakable(&attack->maxDamage, kBlTweakableInt, "Max Damage");
    BlTweaker_RegisterTweakable(&attack->energyCost, kBlTweakableUInt, "Energy Cost");
    BlTweaker_RegisterTweakable(&attack->goldCost, kBlTweakableUInt, "Gold Cost");
    BlTweaker_RegisterTweakable(&attack->range, kBlTweakableUInt, "Attack range(see EAttackRange)");
    BlTweaker_RegisterTweakable(&attack->strong, kBlTweakableBool, "Strong attack ?");
    return kBlErrorSuccess;
}

// 001e93d8
blErrorCode LocationManager::RegisterWeaponsTableItem(u32 id)
{
    zamf::SWeapon* weapon = m_pWeapons->GetItem(id);
    if (weapon == nullptr)
        return static_cast<blErrorCode>(0xd);
    // rest[] starts at ARM 0x20.
    BlTweaker_RegisterTweakable(&weapon->rest[(0x84 - 0x20) / 4], kBlTweakableUInt, "Weapon Ammo type(EAmmoType)");
    BlTweaker_RegisterTweakable(&weapon->rest[(0x7c - 0x20) / 4], kBlTweakableUInt, "Weapon Base Damage");
    BlTweaker_RegisterTweakable(&weapon->rest[(0x88 - 0x20) / 4], kBlTweakableUInt, "Clip Size");
    BlTweaker_RegisterTweakable(&weapon->rest[(0x80 - 0x20) / 4], kBlTweakableInt, "Critical chance");
    return kBlErrorSuccess;
}

// 001e9464
blErrorCode LocationManager::RegisterItemTableItem(u32 id)
{
    if (m_pItems->GetItem(id) == nullptr)
        return static_cast<blErrorCode>(0xd);
    return kBlErrorSuccess;
}

// 001e9490: pops a category it never pushed, as in the original.
blErrorCode LocationManager::RegisterEquipmentTableItem(u32 id)
{
    if (m_pEquipment->GetItem(id) == nullptr)
        return static_cast<blErrorCode>(0xd);
    BlTweaker_PopCategory();
    return kBlErrorSuccess;
}

// the tables share a layout: a count, the records (u32 words, a string offset at word 1 or 7), then the strings.
// the pointer field is aligned as the host struct aligns it (64-bit hosts pad before it).
template <class T>
static void L_ReadRecord(T& out, const u32* record, u32 words, u32 stringWord, blStringTable* strings)
{
    u8* base = reinterpret_cast<u8*>(&out);
    u8* dst = base;
    for (u32 i = 0; i < words; i++) {
        if (i == stringWord) {
            const char* text = BlStringTable_RemapString(strings, reinterpret_cast<const char*>((uintptr_t)record[i]));
            size_t offset = static_cast<size_t>(dst - base);
            dst = base + (offset + alignof(const char*) - 1) / alignof(const char*) * alignof(const char*);
            memcpy(dst, &text, sizeof(text));
            dst += sizeof(text);
        } else {
            memcpy(dst, &record[i], 4);
            dst += 4;
        }
    }
}

// 001e94c0
blErrorCode LocationManager::CreateAttackTable()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, 0x125, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("attack_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u32* record = data + 1;
    BlStringTable_SerializeIntoNewData(&m_attackStrings, (u8*)(record + data[0] * 10), nullptr);
    BlTweaker_PushCategory("Attack Table", 0);
    for (u32 i = 0; i < data[0]; i++) {
        zamf::SAttackType attack;
        BlMemZero(&attack, sizeof(attack));
        L_ReadRecord(attack, record, 10, 1, &m_attackStrings);
        m_pAttacks->SetItem(attack.id, attack);
        record += 10;
    }
    BlTweaker_PopCategory();
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 001e961c
blErrorCode LocationManager::CreateItemTable()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, 0x15a, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("item_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u32* record = data + 1;
    BlStringTable_SerializeIntoNewData(&m_itemStrings, (u8*)(record + data[0] * 0x13), nullptr);
    BlTweaker_PushCategory("Item Table", 0);
    for (u32 i = 0; i < data[0]; i++) {
        zamf::SItem item;
        BlMemZero(&item, sizeof(item));
        L_ReadRecord(item, record, 0x13, 7, &m_itemStrings);
        m_pItems->SetItem(item.id, item);
        record += 0x13;
    }
    BlTweaker_PopCategory();
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 001e9780
blErrorCode LocationManager::CreateWeaponsTable()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, 0x191, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("weapon_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u32* record = data + 1;
    BlStringTable_SerializeIntoNewData(&m_weaponStrings, (u8*)(record + data[0] * 0x2a), nullptr);
    BlTweaker_PushCategory("Weapon Table", 0);
    for (u32 i = 0; i < data[0]; i++) {
        zamf::SWeapon weapon;
        BlMemZero(&weapon, sizeof(weapon));
        L_ReadRecord(weapon, record, 0x2a, 7, &m_weaponStrings);
        m_pWeapons->SetItem(weapon.id, weapon);
        record += 0x2a;
    }
    BlTweaker_PopCategory();
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 001e9908
blErrorCode LocationManager::CreateEquipmentTable()
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, 0x1c9, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("equipment_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u32* record = data + 1;
    BlStringTable_SerializeIntoNewData(&m_equipmentStrings, (u8*)(record + data[0] * 0x1f), nullptr);
    BlTweaker_PushCategory("Equipment Table", 0);
    for (u32 i = 0; i < data[0]; i++) {
        zamf::SEquipment equipment;
        BlMemZero(&equipment, sizeof(equipment));
        L_ReadRecord(equipment, record, 0x1f, 7, &m_equipmentStrings);
        m_pEquipment->SetItem(equipment.id, equipment);
        RegisterEquipmentTableItem(equipment.id);
        record += 0x1f;
    }
    BlTweaker_PopCategory();
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 001e9a88
u32 LocationManager::GetLootMetatype(u32 item)
{
    if (m_pWeapons->ItemExists(item))
        return kMetatype_Weapon;
    if (m_pEquipment->ItemExists(item))
        return kMetatype_Equipment;
    if (m_pItems->ItemExists(item))
        return kMetatype_Item;
    return 0;
}

// 001e9b14
u32 LocationManager::GetLootObjectType(u32 item)
{
    if (m_pWeapons->ItemExists(item))
        return m_pWeapons->GetItem(item)->type;
    if (m_pEquipment->ItemExists(item))
        return m_pEquipment->GetItem(item)->type;
    if (m_pItems->ItemExists(item))
        return m_pItems->GetItem(item)->type;
    return 0;
}

// 001e9bb0: the save of the episode's current location.
SLocationSaveData* LocationManager::GetActiveLocationSaveData()
{
    SEpisodeSaveData* episode = blSingleton<EpisodeManager>::Instance()->GetActiveEpisodeSaveData();
    if (episode == nullptr)
        return nullptr;
    for (u32 i = 0; i < episode->locationCount; i++) {
        if (episode->locations[i].location == (u32)BlHash(episode->location))
            return &episode->locations[i];
    }
    return nullptr;
}

// 001e9c40: an unknown id gives an uninitialised record in the original; zeroed here.
zamf::SAttackType LocationManager::GetAttackType(u32 id)
{
    zamf::SAttackType empty;
    BlMemZero(&empty, sizeof(empty));
    zamf::SAttackType* attack = m_pAttacks->GetItem(id);
    return attack != nullptr ? *attack : empty;
}

// 001e9c94 (as GetAttackType)
zamf::SWeapon LocationManager::GetWeaponInfo(u32 id)
{
    zamf::SWeapon empty;
    BlMemZero(&empty, sizeof(empty));
    zamf::SWeapon* weapon = m_pWeapons->GetItem(id);
    return weapon != nullptr ? *weapon : empty;
}

// 001e9ce8 (as GetAttackType)
zamf::SItem LocationManager::GetItemInfo(u32 id)
{
    zamf::SItem empty;
    BlMemZero(&empty, sizeof(empty));
    zamf::SItem* item = m_pItems->GetItem(id);
    return item != nullptr ? *item : empty;
}

// 001e9d3c (as GetAttackType)
zamf::SEquipment LocationManager::GetEquipmentInfo(u32 id)
{
    zamf::SEquipment empty;
    BlMemZero(&empty, sizeof(empty));
    zamf::SEquipment* equipment = m_pEquipment->GetItem(id);
    return equipment != nullptr ? *equipment : empty;
}

// 001e9d90: a free character marker near the target (the one after its own, or the one before when it faces
// left), 0 when none.
u32 LocationManager::GetClosestMarkerToTarget(blSceneObject* target)
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    if (scene == nullptr)
        return 0;
    u32 index = 1;
    u32 found = 0xffffffff;
    blSceneObject* object = target;
    if (target->IsSubRendered(0) != 0)
        object = target->GetNode()->GetParentNode()->GetObject();
    // the first test hashes a buffer the original never set; it starts empty here.
    char name[0x20] = "";
    blRenderManager* render;
    do {
        render = blSingleton<blRenderManager>::Instance();
        if (render->GetBl2DSpriteSceneObject(scene->GetUniqueID(), BlHash(name)) == object)
            break;
        BlStrPrintf(__FILE__, 0x2a3, name, 0x20, "character%u_marker", index);
        render = blSingleton<blRenderManager>::Instance();
        if (render->GetBl2DSpriteSceneObject(scene->GetUniqueID(), BlHash(name)) == nullptr)
            found = BlHash(name);
        index++;
    } while (index != 20);
    if (index == 20)
        return 0;
    BlStrPrintf(__FILE__, 0x2af, name, 0x20, "character%u_marker", index + 1);
    if (index + 1 < 8 &&
        blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(scene->GetUniqueID(), BlHash(name)) == nullptr)
        found = BlHash(name);
    if (!target->IsFlippedX()) {
        BlStrPrintf(__FILE__, 0x2b5, name, 0x20, "character%u_marker", index);
        bl2DScene* bl2d = scene->GetBl2DInfo()->pScene;
        if (Bl2DScene_GetNodeFrameByName(bl2d, BlHash(name), nullptr, 0) != nullptr &&
            blSingleton<blRenderManager>::Instance()->GetBl2DSpriteSceneObject(scene->GetUniqueID(), BlHash(name)) ==
                nullptr)
            found = BlHash(name);
    }
    return found;
}

// 001e9ff8: the marker's sprite has bounds in the scene.
bool LocationManager::DoesMarkerExistInLocation(blSceneObject* scene, u32 marker)
{
    if (marker == 0)
        return false;
    // 003a4d6c
    static const blVec2 s_zero = {0.0f, 0.0f};
    blRect bounds = scene->GetSpriteBounds(marker, 0);
    return bounds.min != s_zero || bounds.max != s_zero;
}
