// creates the game's level objects (object_factory.cpp). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bl_mutablearray.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_singleton.h"
#include "decorator_enemy.h"

class blLevelObject;
class blSceneObject;
class CharacterBase;
class DMerchant;
namespace zamf {
struct SEnemyGenerationProperties;
// a weapon level's generation values, ARM size 0x34.
struct SWeaponGenerationProperties {
    u32 level;      // 0x00
    u32 minDamage;  // 0x04
    u32 maxDamage;  // 0x08
    u32 rest[10];   // 0x0c
};
}

// an equipment level's generation values, ARM size 0x2c.
namespace zamf {
struct SEquipmentGenerationProperties {
    u32 level;       // 0x00
    u32 values[10];  // 0x04: min/max pairs of the stat bonuses and the attribute
};
}

class ICharacter;
class DPlayer;
class DZombie;

class ObjectFactory {
public:
    ObjectFactory();
    ~ObjectFactory();
    blErrorCode SerializeInWeaponProperties();
    blErrorCode SerializeInEquipmentProperties();
    blErrorCode SerializeInEnemyProperties();
    CharacterBase* CreateCharacterObject(blLevelObject* object);
    DZombie* CreateZombieObject(u32 type, blLevelObject* object);
    DPlayer* CreatePlayerObject(u32 type, blLevelObject* object);
    CharacterBase* CreateNPCObject(u32 type, blLevelObject* object, u32 friendId);
    void CreateItem(u32 id, blLevelObject* object);
    void CreateWeapon(u32 id, blLevelObject* object);
    void CreateEquipment(u32 id, blLevelObject* object);
    blSceneObject* ConstructSceneNode(bloo::SLevelObjectSerializable data, u32 material, u32 atlas, u32 loader);
    // 0030c13c
    static void Create() { blSingleton<ObjectFactory>::Create(); }
    blLevelObject* Create(u32 metatype, u32 name, u32 material, u32 atlas, u32 unknown1, u32 unknown2, u32 unknown3);
    blLevelObject* CreateLoot(u32 name, u32 unknown);
    zamf::SEnemyGenerationProperties GetEnemyPropertiesForLevel(u32 level);
    static DMerchant* ConvertNPCToMerchant(CharacterBase* npc, const char* manifest, u32 name, int unknown);
    zamf::SWeaponGenerationProperties GetWeaponPropertiesForLevel(u32 level);

    blMutableArray<zamf::SEquipmentGenerationProperties>* m_pEquipmentProperties; // 0x00: by level - 1
    blMutableArray<zamf::SWeaponGenerationProperties>* m_pWeaponProperties; // 0x04: by level - 1
    blMutableArray<zamf::SEnemyGenerationProperties>* m_pEnemyProperties;   // 0x08: by level - 1
};
