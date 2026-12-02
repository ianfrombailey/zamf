#include "object_factory.h"
#include "Decomp.h"
#include "bl_func.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_sceneobject.h"
#include "character_base.h"
#include "decorator_enemy.h"
#include "decorator_friend.h"
#include "decorator_merchant.h"
#include "decorator_npc.h"
#include "decorator_player.h"
#include "decorator_zombie.h"
#include "global.h"
#include "item_components.h"
#include "location_manager.h"
#include "zf_multiplayer.h"

// table records keep their only pointer (name) at arm offset 0x1c; this finds the word at an arm offset in the
// host struct, where everything after the pointer sits further on.
template <class T>
static u32* L_ArmWord(T& info, u32 armOffset)
{
    if (armOffset < 0x1c)
        return reinterpret_cast<u32*>(&info) + armOffset / 4;
    return &info.rest[(armOffset - 0x20) / 4];
}

// the goods attributes are the record's first seven words and its name.
template <class T>
static zamf::SGoodsComponent L_GoodsFromRecord(const T& info)
{
    zamf::SGoodsComponent goods;
    memcpy(&goods, &info, 7 * sizeof(u32));
    goods.description = info.name;
    return goods;
}

// 001f4ac8: loads the weapon, equipment and enemy generation tables.
ObjectFactory::ObjectFactory()
{
    m_pEquipmentProperties = nullptr;
    m_pWeaponProperties = nullptr;
    m_pEnemyProperties = nullptr;
    blErrorCode error = SerializeInWeaponProperties();
    if (error != 0) {
        BlDebug_PushError(error, __FILE__, __LINE__, false);
        return;
    }
    error = SerializeInEquipmentProperties();
    if (error != 0) {
        BlDebug_PushError(error, __FILE__, __LINE__, false);
        return;
    }
    error = SerializeInEnemyProperties();
    if (error != 0)
        BlDebug_PushError(error, __FILE__, __LINE__, false);
}

// 001f4b80
ObjectFactory::~ObjectFactory()
{
    if (m_pEnemyProperties != nullptr) {
        delete m_pEnemyProperties;
        m_pEnemyProperties = nullptr;
    }
    if (m_pEquipmentProperties != nullptr) {
        delete m_pEquipmentProperties;
        m_pEquipmentProperties = nullptr;
    }
    if (m_pWeaponProperties != nullptr) {
        delete m_pWeaponProperties;
        m_pWeaponProperties = nullptr;
    }
}

// 001f4c08: weapon_generation_table.zcfg, one 0x34 record per level.
blErrorCode ObjectFactory::SerializeInWeaponProperties()
{
    m_pWeaponProperties = new blMutableArray<zamf::SWeaponGenerationProperties>;
    if (m_pWeaponProperties == nullptr)
        BlDebug_PushError((blErrorCode)2, __FILE__, __LINE__, false);
    void* buffer = BlMutableBuffer_CreateInt(0x34, __FILE__, __LINE__, nullptr);
    BlResourceMgr_LoadBlFile("weapon_generation_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    zamf::SWeaponGenerationProperties* record = (zamf::SWeaponGenerationProperties*)(data + 1);
    for (u32 i = 0; i < data[0]; i++) {
        blErrorCode error = m_pWeaponProperties->PushBack(*record);
        if (error != 0)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        record++;
    }
    BlMutableBuffer_Destroy(buffer);
    return (blErrorCode)0;
}

// 001f4cf0: equipment_generation_table.zcfg, one 0x2c record per level.
blErrorCode ObjectFactory::SerializeInEquipmentProperties()
{
    m_pEquipmentProperties = new blMutableArray<zamf::SEquipmentGenerationProperties>;
    if (m_pEquipmentProperties == nullptr)
        BlDebug_PushError((blErrorCode)2, __FILE__, __LINE__, false);
    void* buffer = BlMutableBuffer_CreateInt(0x2c, __FILE__, __LINE__, nullptr);
    BlResourceMgr_LoadBlFile("equipment_generation_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    zamf::SEquipmentGenerationProperties* record = (zamf::SEquipmentGenerationProperties*)(data + 1);
    for (u32 i = 0; i < data[0]; i++) {
        blErrorCode error = m_pEquipmentProperties->PushBack(*record);
        if (error != 0)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        record++;
    }
    BlMutableBuffer_Destroy(buffer);
    return (blErrorCode)0;
}

// 001f4dd8: enemy_generation_table.zcfg, one 0x594 record per level.
blErrorCode ObjectFactory::SerializeInEnemyProperties()
{
    m_pEnemyProperties = new blMutableArray<zamf::SEnemyGenerationProperties>;
    if (m_pEnemyProperties == nullptr)
        BlDebug_PushError((blErrorCode)2, __FILE__, __LINE__, false);
    void* buffer = BlMutableBuffer_CreateInt(0x34, __FILE__, __LINE__, nullptr);
    BlResourceMgr_LoadBlFile("enemy_generation_table.zcfg", 0x4746435a, 0x1d, buffer, nullptr);
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    zamf::SEnemyGenerationProperties* record = (zamf::SEnemyGenerationProperties*)(data + 1);
    for (u32 i = 0; i < data[0]; i++) {
        blErrorCode error = m_pEnemyProperties->PushBack(*record);
        if (error != 0)
            return BlDebug_PushError(error, __FILE__, __LINE__, false);
        record++;
    }
    BlMutableBuffer_Destroy(buffer);
    return (blErrorCode)0;
}

// 001f4ec4: a loot object by its id; weapons and equipment use the default material, the rest the ui one.
blLevelObject* ObjectFactory::CreateLoot(u32 name, u32 atlas)
{
    u32 metatype = blSingleton<LocationManager>::Instance()->GetLootMetatype(name);
    u32 type = blSingleton<LocationManager>::Instance()->GetLootObjectType(name);
    if (metatype == 0 && type == 0)
        return nullptr;
    u32 material;
    if (metatype == kMetatype_Weapon || metatype == kMetatype_Equipment)
        material = kZAMF_DefaultMaterial;
    else
        material = kZAMF_UIMaterial;
    if (atlas == 0)
        atlas = kZAMF_SceneAtlas;
    return Create(metatype, type, material, atlas, name, 0, 0);
}

// 001f4f88: a pooled level object of the metatype with the type's record, its scene node and its decorators
// (weapons always use the weapon atlas).
blLevelObject* ObjectFactory::Create(u32 metatype, u32 type, u32 material, u32 atlas, u32 uid, u32 sceneId,
    u32 friendId)
{
    blObjectManager* objects = blSingleton<blObjectManager>::Instance();
    bloo::SLevelObjectSerializable* data = objects->GetItemTypeData(type);
    if (data == nullptr)
        return nullptr;
    blLevelObject* object = objects->GetObjectByMetatype(metatype);
    memcpy(&object->m_data, data, 0x18c);
    if (metatype == kMetatype_Weapon)
        atlas = kZAMF_WeaponAtlas;
    blSceneObject* scene = ConstructSceneNode(object->m_data, material, atlas, 0);
    if (scene == nullptr) {
        object->Recycle();
        return nullptr;
    }
    scene->AttachToLevelObject(object);
    if (object->GetSceneObject() != nullptr)
        object->GetSceneObject()->SetPersistent(1);
    if (sceneId != 0)
        scene->SetUniqueID(sceneId);
    if (metatype == kMetatype_NPC) {
        CreateNPCObject(type, object, friendId);
    } else if (metatype != kMetatype_Basic) {
        if (metatype == kMetatype_Player)
            CreatePlayerObject(type, object);
        else if (metatype == kMetatype_Item)
            CreateItem(uid, object);
        else if (metatype == kMetatype_Equipment)
            CreateEquipment(uid, object);
        else if (metatype == kMetatype_Weapon)
            CreateWeapon(uid, object);
        else if (metatype == kMetatype_Zombie)
            CreateZombieObject(type, object);
    }
    object->SetUID(uid);
    if (sceneId == 0) {
        if (uid != 0)
            scene->SetUniqueID(uid);
    } else {
        scene->SetUniqueID(sceneId);
    }
    object->SetLootID(uid);
    return object;
}

// 001f51a8: the character base decorated by the rest, with a unique scene id.
CharacterBase* ObjectFactory::CreateCharacterObject(blLevelObject* object)
{
    blSceneObject* scene = object->GetSceneObject();
    scene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    CharacterBase* character = new CharacterBase(scene, object);
    scene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    object->AttachComponent(character != nullptr ? static_cast<blObjComponent*>(character) : nullptr);
    scene->SetUniqueID(object->GetMetatype() + object->GetType() + BlGetTimeInMicro());
    return character;
}

// 001f5248
DZombie* ObjectFactory::CreateZombieObject(u32 type, blLevelObject* object)
{
    ICharacter* base = CreateCharacterObject(object);
    DEnemy* enemy = new DEnemy(base);
    DZombie* zombie = new DZombie(enemy);
    object->GetSceneObject()->AddEventCallback(0x579, enemy, &DEnemy::OnRecycled, nullptr);
    zombie->As<CharacterBase>(nullptr)->BaseZombieComponents();
    BlHash("icecream");
    return zombie;
}

// 001f531c: the default type and the rest get the same components (faithful).
DPlayer* ObjectFactory::CreatePlayerObject(u32 type, blLevelObject* object)
{
    ICharacter* base = CreateCharacterObject(object);
    DPlayer* player = new DPlayer(base, nullptr);
    CharacterBase* character = player->As<CharacterBase>(nullptr);
    player->Reset();
    if (BlHash("default") == type) {
        character->BaseCharacterComponents();
        character->ShowBaseClothing();
    } else {
        character->BaseCharacterComponents();
        character->ShowBaseClothing();
    }
    return player;
}

// 001f53c4: without an object a "test_npc" is built. friend-or-npc types become a friend when friends are
// available; the Hobo and premium npcs lose a chain. the colours are cleared (twice, faithful).
CharacterBase* ObjectFactory::CreateNPCObject(u32 type, blLevelObject* object, u32 friendId)
{
    blLevelObject* npc = object;
    if (object == nullptr) {
        blObjectManager* objects = blSingleton<blObjectManager>::Instance();
        npc = objects->GetObjectByMetatype(kMetatype_NPC);
        memcpy(&npc->m_data, objects->GetItemTypeData(BlHash("test_npc")), 0x18c);
        blSceneObject* scene = ConstructSceneNode(npc->m_data, kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
        scene->AttachToLevelObject(npc);
        npc->GetSceneObject()->SetPersistent(1);
    }
    ICharacter* character = CreateCharacterObject(npc);
    DNPC* decorated = new DNPC(character);
    character = decorated->As<CharacterBase>(nullptr);
    bool makeFriend = false;
    if ((type == kZAMF_ObjectType_FriendOrNPC || type == kZAMF_ObjectType_FriendOrNothing ||
            type == kZAMF_ObjectType_EventAlly) &&
        blSingleton<ZFMultiplayer>::Instance()->NumAvailableFriends() != 0)
        makeFriend = true;
    if (makeFriend) {
        DFriend* friendNpc = new DFriend(character, friendId);
        character = friendNpc->As<CharacterBase>(nullptr);
    } else if (BlHash("Hobo") == type) {
        npc->GetSceneObject()->HideBl2DSprite(BlHash("chain_gold"));
    } else if (BlHash("premium") == type) {
        npc->GetSceneObject()->HideBl2DSprite(BlHash("chain_silver"));
    }
    CharacterBase* base = static_cast<CharacterBase*>(character);
    base->BaseCharacterComponents();
    base->ShowBaseClothing();
    base->m_pData->customization.colours[1] = (u32)-1;
    base->m_pData->customization.colours[2] = (u32)-1;
    base->m_pData->customization.colours[0] = (u32)-1;
    base->m_pData->customization.colours[2] = (u32)-1;
    base->m_pData->customization.colours[1] = (u32)-1;
    base->m_pData->customization.colours[0] = (u32)-1;
    return base;
}

// 001f5698: an item's item, bonus and goods components; the goods are given the weapon metatype (faithful).
void ObjectFactory::CreateItem(u32 id, blLevelObject* object)
{
    zamf::SItem info = blSingleton<LocationManager>::Instance()->GetItemInfo(id);
    ItemComponent* item = new ItemComponent(object);
    zamf::SItemComponent itemAttributes;
    memcpy(&itemAttributes, &info.rest[0], 0x14);
    item->SetAttributes(itemAttributes);
    BonusesComponent* bonuses = new BonusesComponent(object);
    zamf::SBonusComponent bonusAttributes;
    memcpy(&bonusAttributes, &info.rest[5], 0x18);
    bonuses->SetAttributes(bonusAttributes);
    GoodsComponent* goods = new GoodsComponent(object);
    zamf::SGoodsComponent goodsAttributes;
    goodsAttributes = L_GoodsFromRecord(info);
    goods->SetAttributes(goodsAttributes, kMetatype_Weapon);
    object->GetSceneObject()->SetColour(itemAttributes.colour, 0xffffffff);
    object->AttachComponent(item);
    object->AttachComponent(bonuses);
    object->AttachComponent(goods);
}

// 001f57d4: a weapon at a random level of its range: up to four bonus rolls (each chance from the table) raise
// random stats, then damage and the float stat are rolled and the value and sell price worked out.
void ObjectFactory::CreateWeapon(u32 id, blLevelObject* object)
{
    zamf::SWeapon info = blSingleton<LocationManager>::Instance()->GetWeaponInfo(id);
    (*L_ArmWord(info, 0x4c)) = BlRandom_NextUInt((*L_ArmWord(info, 0x44)), (*L_ArmWord(info, 0x48)));
    zamf::SWeaponGenerationProperties properties;
    memcpy(&properties, &(*m_pWeaponProperties)[(*L_ArmWord(info, 0x4c)) - 1], 0x34);
    u32* p = (u32*)&properties;
    if ((*L_ArmWord(info, 0x64)) == 0)
        (*L_ArmWord(info, 0x64)) = (*L_ArmWord(info, 0x4c));
    f32 chance = 0.0f;
    u32 rolls = 0;
    for (u32 i = 0; i < 4; i++) {
        f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
        memcpy(&chance, &(*L_ArmWord(info, 0x54 + i * 4)), 4);
        if (roll < chance)
            rolls = i + 1;
    }
    int picked[4];
    BlMemZero(picked, 0x10);
    while (rolls != 0) {
        int stat = BlRandom_NextInt(0, 3);
        if (picked[stat] != 0)
            continue;
        switch (stat) {
        case 0:
            (*L_ArmWord(info, 0x28)) += BlRandom_NextUInt(p[0xc / 4], p[0x10 / 4]);
            break;
        case 1:
            (*L_ArmWord(info, 0x34)) += BlRandom_NextUInt(p[0x24 / 4], p[0x28 / 4]);
            break;
        case 2:
            (*L_ArmWord(info, 0x24)) += BlRandom_NextUInt(p[0x1c / 4], p[0x20 / 4]);
            break;
        case 3:
            (*L_ArmWord(info, 0x30)) += BlRandom_NextUInt(p[0x14 / 4], p[0x18 / 4]);
            break;
        }
        picked[stat] = 1;
        rolls--;
    }
    (*L_ArmWord(info, 0x7c)) += BlRandom_NextUInt(p[1], p[2]);
    f32 stat40;
    memcpy(&stat40, L_ArmWord(info, 0x40), 4);
    stat40 = stat40 + (f32)BlRandom_NextUInt(p[0x2c / 4], p[0x30 / 4]);
    memcpy(L_ArmWord(info, 0x40), &stat40, 4);
    (*L_ArmWord(info, 0xc)) = 25 + (*L_ArmWord(info, 0x28)) * 20 + (*L_ArmWord(info, 0x30)) * 20 + (*L_ArmWord(info, 0x34)) * 20 + (*L_ArmWord(info, 0x24)) * 20 + (*L_ArmWord(info, 0x7c)) * 6;
    (*L_ArmWord(info, 0x10)) = (*L_ArmWord(info, 0x4c)) * 3 + (*L_ArmWord(info, 0x28)) * 2 + (*L_ArmWord(info, 0x30)) * 2 + (*L_ArmWord(info, 0x34)) * 2 + (*L_ArmWord(info, 0x24)) * 2 +
                  (*L_ArmWord(info, 0x7c)) / 5;
    WeaponComponent* weapon = new WeaponComponent(object);
    zamf::SWeaponsComponent weaponAttributes;
    memcpy(&weaponAttributes, L_ArmWord(info, 0x7c), 0x2c);
    weapon->SetAttributes(weaponAttributes);
    EquipmentComponent* equipment = new EquipmentComponent(object);
    zamf::SEquipmentComponent equipmentAttributes;
    memcpy(&equipmentAttributes, L_ArmWord(info, 0x38), 0x44);
    equipment->SetAttributes(equipmentAttributes);
    zamf::SEquipmentComponent* attributes = equipment->GetAttributes();
    attributes->unknown04 = equipment->GetAttributes()->unknown08;
    BonusesComponent* bonuses = new BonusesComponent(object);
    zamf::SBonusComponent bonusAttributes;
    memcpy(&bonusAttributes, L_ArmWord(info, 0x20), 0x18);
    bonuses->SetAttributes(bonusAttributes);
    GoodsComponent* goods = new GoodsComponent(object);
    zamf::SGoodsComponent goodsAttributes;
    goodsAttributes = L_GoodsFromRecord(info);
    goods->SetAttributes(goodsAttributes, kMetatype_Weapon);
    object->GetSceneObject()->ColourBl2DSprite(BlHash("cm"), (*L_ArmWord(info, 0x50)));
    object->AttachComponent(weapon);
    object->AttachComponent(equipment);
    object->AttachComponent(bonuses);
    object->AttachComponent(goods);
}

// 001f5c38: equipment at a random level of its range, rolled like a weapon without the damage.
void ObjectFactory::CreateEquipment(u32 id, blLevelObject* object)
{
    zamf::SEquipment info = blSingleton<LocationManager>::Instance()->GetEquipmentInfo(id);
    (*L_ArmWord(info, 0x4c)) = BlRandom_NextUInt((*L_ArmWord(info, 0x44)), (*L_ArmWord(info, 0x48)));
    zamf::SEquipmentGenerationProperties properties;
    memcpy(&properties, &(*m_pEquipmentProperties)[(*L_ArmWord(info, 0x4c)) - 1], 0x2c);
    u32* q = (u32*)&properties;
    if ((*L_ArmWord(info, 0x64)) == 0)
        (*L_ArmWord(info, 0x64)) = (*L_ArmWord(info, 0x4c));
    f32 chance = 0.0f;
    u32 rolls = 0;
    for (u32 i = 0; i < 4; i++) {
        f32 roll = BlRandom_NextFloat(0.0f, 1.0f);
        memcpy(&chance, &(*L_ArmWord(info, 0x54 + i * 4)), 4);
        if (roll < chance)
            rolls = i + 1;
    }
    int picked[4];
    BlMemZero(picked, 0x10);
    while (rolls != 0) {
        int stat = BlRandom_NextInt(0, 3);
        if (picked[stat] != 0)
            continue;
        switch (stat) {
        case 0:
            (*L_ArmWord(info, 0x28)) += BlRandom_NextUInt(q[1], q[2]);
            break;
        case 1:
            (*L_ArmWord(info, 0x34)) += BlRandom_NextUInt(q[0x1c / 4], q[0x20 / 4]);
            break;
        case 2:
            (*L_ArmWord(info, 0x24)) += BlRandom_NextUInt(q[0x14 / 4], q[0x18 / 4]);
            break;
        case 3:
            (*L_ArmWord(info, 0x30)) += BlRandom_NextUInt(q[0xc / 4], q[0x10 / 4]);
            break;
        }
        picked[stat] = 1;
        rolls--;
    }
    (*L_ArmWord(info, 0xc)) = 25 + (*L_ArmWord(info, 0x28)) * 20 + (*L_ArmWord(info, 0x30)) * 20 + (*L_ArmWord(info, 0x24)) * 20 + (*L_ArmWord(info, 0x34)) * 20;
    (*L_ArmWord(info, 0x10)) = (*L_ArmWord(info, 0x4c)) * 3 + (*L_ArmWord(info, 0x28)) * 2 + (*L_ArmWord(info, 0x30)) * 2 + (*L_ArmWord(info, 0x24)) * 2;
    f32 stat40;
    memcpy(&stat40, L_ArmWord(info, 0x40), 4);
    stat40 = stat40 + (f32)BlRandom_NextUInt(q[0x24 / 4], q[0x28 / 4]);
    memcpy(L_ArmWord(info, 0x40), &stat40, 4);
    EquipmentComponent* equipment = new EquipmentComponent(object);
    zamf::SEquipmentComponent equipmentAttributes;
    memcpy(&equipmentAttributes, L_ArmWord(info, 0x38), 0x44);
    equipment->SetAttributes(equipmentAttributes);
    zamf::SEquipmentComponent* attributes = equipment->GetAttributes();
    attributes->unknown04 = equipment->GetAttributes()->unknown08;
    BonusesComponent* bonuses = new BonusesComponent(object);
    zamf::SBonusComponent bonusAttributes;
    memcpy(&bonusAttributes, L_ArmWord(info, 0x20), 0x18);
    bonuses->SetAttributes(bonusAttributes);
    GoodsComponent* goods = new GoodsComponent(object);
    zamf::SGoodsComponent goodsAttributes;
    goodsAttributes = L_GoodsFromRecord(info);
    goods->SetAttributes(goodsAttributes, kMetatype_Equipment);
    object->AttachComponent(equipment);
    object->AttachComponent(bonuses);
    object->AttachComponent(goods);
}

// 001f5fd4: a merchant decorator on an npc, with its (premium) manifest.
DMerchant* ObjectFactory::ConvertNPCToMerchant(CharacterBase* npc, const char* manifest, u32 name, int premium)
{
    DMerchant* merchant = new DMerchant(npc);
    merchant->Init();
    if (premium == 0)
        merchant->SetManifest(manifest);
    else
        merchant->SetPremiumManifest(manifest);
    return merchant;
}

// 001f603c: kind 2 a bl2d scene, 3 a sprite of the items atlas, 1 a placeholder font.
blSceneObject* ObjectFactory::ConstructSceneNode(bloo::SLevelObjectSerializable data, u32 material, u32 atlas,
    u32 loader)
{
    blSceneObject* scene;
    if (data.kind == 2) {
        scene = blSceneObject::CreateAsBl2D(data.resource, material, atlas, loader);
        if (scene != nullptr)
            scene->EnableAutomaticReload();
    } else if (data.kind == 3) {
        scene = blSceneObject::CreateAsSprite(BlHash(data.resource), material, GetAtlasForDevice(kZAMF_ItemsAtlasName));
        scene->SetRenderDepth((blSceneObject::ERenderDepth_Level)3);
        scene->FlipY();
        scene->EnableAutomaticReload();
    } else if (data.kind == 1) {
        scene = blSceneObject::CreateAsFont(BlHash("generic_font_id"), "...??...", GetDefaultFontForDevice(), material,
            0x20, (blTextAlign)2, 0, __FILE__, __LINE__);
    } else {
        scene = nullptr;
    }
    return scene;
}

// 001f6148
zamf::SEnemyGenerationProperties ObjectFactory::GetEnemyPropertiesForLevel(u32 level)
{
    zamf::SEnemyGenerationProperties properties;
    memcpy(&properties, &(*m_pEnemyProperties)[level - 1], 0x594);
    return properties;
}

// 001f6180
zamf::SWeaponGenerationProperties ObjectFactory::GetWeaponPropertiesForLevel(u32 level)
{
    zamf::SWeaponGenerationProperties properties;
    memcpy(&properties, &(*m_pWeaponProperties)[level - 1], 0x34);
    return properties;
}
