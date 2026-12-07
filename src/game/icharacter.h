// the character interface (object name not known). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bloo/bl_eventhandler.h"
#include "bloo/bl_event.h"

class ICharacter;

class CharacterWrapper;

// walks the decorator chain for a T. instances: 000caf08 (CharacterBase), 001737d8 (DEnemy), 001e395c.
// every link is read as a CharacterWrapper, the innermost one too (faithful), so a missing T reads past it.
template <class T> T* CharacterInterface_GetCharacterDecorator(T* hint, ICharacter* character);

class ICharacter : public blEventHandler<16> {
public:
    // names from the flurry keys they are logged under (weak).
    enum ECharacterAttribute_Type {
        kAttributeMaxHealth = 0,
        kAttributeHealth = 1,
        kAttributeAttack = 2,
        kAttributeLevel = 4,
        kAttributeLuck = 5,
        kAttributeCash = 6,
        kAttributeMaxEnergy = 7,
        kAttributeEnergy = 8,
        kAttributeStatAttack = 0xb, // skill points spent on each stat
        kAttributeStatEnergy = 0xc,
        kAttributeStatHealth = 0xd,
        kAttributeStatLuck = 0xe,
    };

    ICharacter();
    // vtable 0x0 is blEventHandler<16>::Update.
    virtual ~ICharacter();
    // vtable 0xc
    virtual void Init() = 0;
    // vtable 0x10
    virtual void Reset() = 0;
    // vtable 0x14
    virtual void Attack(ICharacter* target) = 0;
    // vtable 0x18
    virtual void React(u32 type, int value, u32 data) = 0;
    // vtable 0x1c
    virtual void TakeHit(u32 attack, u32 damage, int critical, f32 scale) = 0;
    // vtable 0x20
    virtual int IsAlive() = 0;
    // vtable 0x24
    virtual void Die() = 0;
    // vtable 0x28
    virtual void ModifyAttribute(ECharacterAttribute_Type type, int delta, int unknown) = 0;
    // vtable 0x2c
    virtual int GetAttributeValue(ECharacterAttribute_Type type) = 0;
    // vtable 0x30
    virtual int* GetAttributeValuePtr(ECharacterAttribute_Type type) = 0;
    // vtable 0x34
    virtual void SetAttribute(ECharacterAttribute_Type type, u32 value) = 0;
    // vtable 0x38
    virtual int* GetAttributeTable() = 0;
    // vtable 0x3c
    virtual void SetFacing(int facing) = 0;
    // vtable 0x40
    virtual void ChooseIdleAnimation() = 0;

    // instances: 000cad24 (CharacterBase)
    template <class T> T* As(T* hint)
    {
        return CharacterInterface_GetCharacterDecorator<T>(hint, this);
    }
};

// an event about a character. ARM size 0x10.
class CharacterEvent : public blEvent {
public:
    // 0017e840
    CharacterEvent() {}

    ICharacter* m_pCharacter; // 0x0c
};

// an event raised by the player.
class PlayerEvent : public CharacterEvent {
public:
    // 0017e858
    PlayerEvent(u32 type, ICharacter* character, blGameObject* sender)
    {
        m_type = type;
        m_pSender = sender;
        m_pCharacter = character;
    }
};

// the chain walk needs CharacterWrapper.
#include "character_wrapper.h"
