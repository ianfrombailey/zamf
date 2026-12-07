// a decorator: a character that wraps another and passes every call on to it.
#pragma once

#include "icharacter.h"

class CharacterWrapper : public ICharacter {
public:
    CharacterWrapper(ICharacter* decorated);
    ~CharacterWrapper() override;
    void Init() override;
    void Reset() override;
    void Attack(ICharacter* target) override;
    void React(u32 type, int value, u32 data) override;
    void TakeHit(u32 attack, u32 damage, int critical, f32 scale) override;
    int IsAlive() override;
    void Die() override;
    void ModifyAttribute(ECharacterAttribute_Type type, int delta, int unknown) override;
    int GetAttributeValue(ECharacterAttribute_Type type) override;
    int* GetAttributeValuePtr(ECharacterAttribute_Type type) override;
    void SetAttribute(ECharacterAttribute_Type type, u32 value) override;
    int* GetAttributeTable() override;
    void SetFacing(int facing) override;
    void ChooseIdleAnimation() override;
    ICharacter* AsHead();
    // 000c7a50
    ICharacter* GetDecorator() { return m_pDecorated; }

    ICharacter* m_pDecorated; // 0x198
};

template <class T> T* CharacterInterface_GetCharacterDecorator(T* hint, ICharacter* character)
{
    CharacterWrapper* link = (CharacterWrapper*)character;
    T* found = character != nullptr ? dynamic_cast<T*>(character) : nullptr;
    while (found == nullptr && link != nullptr) {
        ICharacter* next = link->GetDecorator();
        found = next != nullptr ? dynamic_cast<T*>(next) : nullptr;
        link = (CharacterWrapper*)link->GetDecorator();
    }
    return found;
}
