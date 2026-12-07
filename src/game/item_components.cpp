// the item components: each keeps one attributes struct at 0xc, set once by the object factory.
#include "item_components.h"
#include "global.h"

// 002c6aa4
WeaponComponent::WeaponComponent(blLevelObject* object) : blObjComponent(kWeaponComponent_Name, object)
{
    BlMemZero(&m_unknown0C, 0x2c);
}

// 002c6b1c (002c6b5c deleting)
WeaponComponent::~WeaponComponent() {}

// 002c6af0
void WeaponComponent::Cleanup()
{
    delete this;
}

// 002c6b7c: the type check against "Weapon" and "Player" does nothing.
void WeaponComponent::SetAttributes(zamf::SWeaponsComponent attributes)
{
    BlMemCpy(&m_unknown0C, &attributes, 0x2c);
}

// 002c6bf4
zamf::SWeaponsComponent* WeaponComponent::GetAttributes()
{
    return (zamf::SWeaponsComponent*)&m_unknown0C;
}

// 001db9fc
GoodsComponent::GoodsComponent(blLevelObject* object) : blObjComponent(kGoodsComponent_Name, object)
{
    BlMemZero(&m_attributes, sizeof(m_attributes));
}

// 001dba74 (001dbab4 deleting)
GoodsComponent::~GoodsComponent() {}

// 001dba48
void GoodsComponent::Cleanup()
{
    delete this;
}

// 001dbad4: the metatype is not used.
void GoodsComponent::SetAttributes(zamf::SGoodsComponent attributes, u32 metatype)
{
    m_attributes = attributes;
}

// 001dbb08
zamf::SGoodsComponent* GoodsComponent::GetAttributes()
{
    return &m_attributes;
}

// 001e64cc
ItemComponent::ItemComponent(blLevelObject* object) : blObjComponent(kItemComponent_Name, object)
{
    BlMemZero(&m_attributes, 0x14);
}

// 001e6544 (001e6584 deleting)
ItemComponent::~ItemComponent() {}

// 001e6518
void ItemComponent::Cleanup()
{
    delete this;
}

// 001e65a4: the type check against "Item" does nothing.
void ItemComponent::SetAttributes(zamf::SItemComponent attributes)
{
    GetLevelObject();
    BlHash("Item");
    m_attributes = attributes;
}

// 001e65ec
zamf::SItemComponent* ItemComponent::GetAttributes()
{
    return &m_attributes;
}

// 001cac64
EquipmentComponent::EquipmentComponent(blLevelObject* object) : blObjComponent(kEquipmentComponent_Name, object)
{
    BlMemZero(&m_attributes, 0x44);
}

// 001cacdc (001cad1c deleting)
EquipmentComponent::~EquipmentComponent() {}

// 001cacb0
void EquipmentComponent::Cleanup()
{
    delete this;
}

// 001cad3c
void EquipmentComponent::SetAttributes(zamf::SEquipmentComponent attributes)
{
    memcpy(&m_attributes, &attributes, 0x44);
}

// 001cad74
zamf::SEquipmentComponent* EquipmentComponent::GetAttributes()
{
    return &m_attributes;
}

// 00155828
BonusesComponent::BonusesComponent(blLevelObject* object) : blObjComponent(kBonusesComponent_Name, object)
{
    BlMemZero(&m_attributes, 0x18);
}

// 001558a0 (001558e0 deleting)
BonusesComponent::~BonusesComponent() {}

// 00155874
void BonusesComponent::Cleanup()
{
    delete this;
}

// 00155900
void BonusesComponent::SetAttributes(zamf::SBonusComponent attributes)
{
    m_attributes = attributes;
}

// 00155930
zamf::SBonusComponent* BonusesComponent::GetAttributes()
{
    return &m_attributes;
}
