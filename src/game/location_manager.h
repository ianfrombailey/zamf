// the location manager (location_manager.cpp): the attack, item, weapon and equipment tables from the .zcfg files,
// and marker lookups in the current location.
#pragma once

#include "bl.h"
#include "bl_hashtable.h"
#include "bl_stringtable.h"
#include "bloo/bl_singleton.h"

struct SLocationSaveData;

class blSceneObject;

namespace zamf {
// an attack_table.zcfg record. ARM size 0x28; the file record has a string offset for the description.
struct SAttackType {
    u32 id;                  // 0x00
    const char* description; // 0x04
    u32 energyCost;          // 0x08
    u32 ammoCost;            // 0x0c
    u32 goldCost;            // 0x10
    u32 range;               // 0x14: EAttackRange
    u32 unknown18;           // 0x18
    int minDamage;           // 0x1c
    int maxDamage;           // 0x20
    int strong;              // 0x24
};
// an item_table.zcfg record. ARM size 0x4c.
struct SItem {
    u32 id;          // 0x00
    u32 type;        // 0x04: the loot object type
    u32 values[5];   // 0x08
    const char* name; // 0x1c
    u32 rest[11];    // 0x20
};
// a weapon_table.zcfg record. ARM size 0xa8; ammoType (0x84), baseDamage (0x7c), clipSize (0x88) and
// criticalChance (0x80) are tweakable.
struct SWeapon {
    u32 id;          // 0x00
    u32 type;        // 0x04
    u32 values[5];   // 0x08
    const char* name; // 0x1c
    u32 rest[34];    // 0x20
};
// an equipment_table.zcfg record. ARM size 0x7c.
struct SEquipment {
    u32 id;          // 0x00
    u32 type;        // 0x04
    u32 values[5];   // 0x08
    const char* name; // 0x1c
    u32 rest[23];    // 0x20
};
} // namespace zamf

class LocationManager : public blSingleton<LocationManager> {
public:
    LocationManager();
    ~LocationManager();
    void Init();
    blErrorCode RegisterAttackTableItem(u32 id);
    blErrorCode RegisterWeaponsTableItem(u32 id);
    blErrorCode RegisterItemTableItem(u32 id);
    blErrorCode RegisterEquipmentTableItem(u32 id);
    blErrorCode CreateAttackTable();
    blErrorCode CreateItemTable();
    blErrorCode CreateWeaponsTable();
    blErrorCode CreateEquipmentTable();
    u32 GetLootMetatype(u32 item);
    u32 GetLootObjectType(u32 item);
    static SLocationSaveData* GetActiveLocationSaveData();
    zamf::SAttackType GetAttackType(u32 id);
    zamf::SWeapon GetWeaponInfo(u32 id);
    zamf::SItem GetItemInfo(u32 id);
    zamf::SEquipment GetEquipmentInfo(u32 id);
    u32 GetClosestMarkerToTarget(blSceneObject* target);
    static bool DoesMarkerExistInLocation(blSceneObject* scene, u32 marker);

    u32 m_unknown0;                                   // 0x00
    u8 m_pad4[0x40];
    blHashTable<zamf::SAttackType, 4>* m_pAttacks;    // 0x44
    blHashTable<zamf::SWeapon, 4>* m_pWeapons;        // 0x48
    blHashTable<zamf::SItem, 4>* m_pItems;            // 0x4c
    blHashTable<zamf::SEquipment, 4>* m_pEquipment;   // 0x50
    blStringTable m_attackStrings;                    // 0x54
    blStringTable m_itemStrings;                      // 0x68
    blStringTable m_equipmentStrings;                 // 0x7c
    blStringTable m_weaponStrings;                    // 0x90
};
