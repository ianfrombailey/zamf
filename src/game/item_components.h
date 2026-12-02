// the item level object components (weapon, goods, item, equipment and bonuses). their object file names are
// not known; only what other objects use so far. each keeps its attributes at 0xc.
#pragma once

#include "bl.h"
#include "Decomp.h"
#include "bloo/bl_objcomponent.h"

namespace zamf {
// an ammo type: 1 pistol, 2 assault, 3 shotgun, 4 gas, 5 energy, 6 arrow, 7 rocket.
enum EAmmo_Type {};
// weapon attributes; only the used members.
struct SWeaponsComponent {
    u32 unknown00;  // 0x00
    u32 unknown04;  // 0x04
    u32 unknown08;  // 0x08
    u32 unknown0C;  // 0x0c
    u32 unknown10;  // 0x10
    u32 unknown14;  // 0x14: the damage type hash (normal, poison, electric, fire, frost)
    u32 unknown18[5]; // 0x18
};
struct SGoodsComponent {
    u32 unknown00[3]; // 0x00
    u32 unknown0C;    // 0x0c
    u32 unknown10;    // 0x10
    u32 unknown14;    // 0x14
    u32 unknown18;    // 0x18
    const char* description; // 0x1c
};
struct SItemComponent {
    u32 unknown00; // 0x00
    u32 unknown04; // 0x04
    u32 unknown08; // 0x08
    u32 unknown0C; // 0x0c
    u32 colour;    // 0x10: the icon colour
};
struct SEquipmentComponent {
    u32 unknown00;   // 0x00
    f32 unknown04;   // 0x04
    f32 unknown08;   // 0x08
    u32 unknown0C[2]; // 0x0c
    u32 unknown14;   // 0x14
    u32 colour;      // 0x18: the icon's "cm" sprite colour
    u32 unknown1C[4]; // 0x1c
    u32 unknown2C;   // 0x2c: the required level, also shown as an event reward's value
    u32 unknown30[5]; // 0x30: required max health, max energy, attack, attribute 3, luck
};
// bonus values: ints when type is 0, floats otherwise.
struct SBonusComponent {
    u32 type;        // 0x00
    u32 values[5];   // 0x04
};
} // namespace zamf
CHECK_SIZE(zamf::SWeaponsComponent, 0x2c);
CHECK_SIZE(zamf::SGoodsComponent, 0x20);
CHECK_SIZE(zamf::SItemComponent, 0x14);
CHECK_SIZE(zamf::SEquipmentComponent, 0x44);

class WeaponComponent : public blObjComponent {
public:
    WeaponComponent(blLevelObject* object);
    ~WeaponComponent() override;
    void Cleanup() override;
    void SetAttributes(zamf::SWeaponsComponent attributes);
    zamf::SWeaponsComponent* GetAttributes();

    u32 m_unknown0C;  // 0x0c: the attributes start here (SWeaponsComponent)
    u32 m_unknown10;  // 0x10
    u32 m_ammoType;   // 0x14: 1 to 7, 0 for none
    u32 m_rest[8];    // 0x18
};
// the other components keep their attributes struct at 0xc.
class GoodsComponent : public blObjComponent {
public:
    GoodsComponent(blLevelObject* object);
    ~GoodsComponent() override;
    void Cleanup() override;
    void SetAttributes(zamf::SGoodsComponent attributes, u32 metatype);
    zamf::SGoodsComponent* GetAttributes();

    zamf::SGoodsComponent m_attributes; // 0x0c
};
class ItemComponent : public blObjComponent {
public:
    ItemComponent(blLevelObject* object);
    ~ItemComponent() override;
    void Cleanup() override;
    void SetAttributes(zamf::SItemComponent attributes);
    zamf::SItemComponent* GetAttributes();

    zamf::SItemComponent m_attributes; // 0x0c
};
class EquipmentComponent : public blObjComponent {
public:
    EquipmentComponent(blLevelObject* object);
    ~EquipmentComponent() override;
    void Cleanup() override;
    void SetAttributes(zamf::SEquipmentComponent attributes);
    zamf::SEquipmentComponent* GetAttributes();

    zamf::SEquipmentComponent m_attributes; // 0x0c
};
class BonusesComponent : public blObjComponent {
public:
    BonusesComponent(blLevelObject* object);
    ~BonusesComponent() override;
    void Cleanup() override;
    void SetAttributes(zamf::SBonusComponent attributes);
    zamf::SBonusComponent* GetAttributes();

    zamf::SBonusComponent m_attributes; // 0x0c
};
