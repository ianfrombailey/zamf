// a decorator: a character that wraps another and passes every call on to it.
#include "character_wrapper.h"
#include "Decomp.h"
#include "character_base.h"

// 0016d26c: the newest wrapper becomes the head of the chain.
CharacterWrapper::CharacterWrapper(ICharacter* decorated)
{
    m_pDecorated = decorated;
    As<CharacterBase>(nullptr)->SetHeadDecorator(this);
}

// 0016d2c8
CharacterWrapper::~CharacterWrapper()
{
    if (m_pDecorated != nullptr)
        delete m_pDecorated;
}

// 0016d35c
void CharacterWrapper::Init()
{
    m_pDecorated->Init();
}

// 0016d380
void CharacterWrapper::Reset()
{
    m_pDecorated->Reset();
}

// 0016d3a4
void CharacterWrapper::Attack(ICharacter* target)
{
    m_pDecorated->Attack(target);
}

// 0016d3d0
void CharacterWrapper::React(u32 type, int value, u32 data)
{
    m_pDecorated->React(type, value, data);
}

// 0016d400
void CharacterWrapper::TakeHit(u32 attack, u32 damage, int critical, f32 scale)
{
    m_pDecorated->TakeHit(attack, damage, critical, scale);
}

// 0016d434
void CharacterWrapper::Die()
{
    m_pDecorated->Die();
}

// 0016d458
void CharacterWrapper::ModifyAttribute(ECharacterAttribute_Type type, int delta, int unknown)
{
    m_pDecorated->ModifyAttribute(type, delta, unknown);
}

// 0016d488
int CharacterWrapper::GetAttributeValue(ECharacterAttribute_Type type)
{
    return m_pDecorated->GetAttributeValue(type);
}

// 0016d4b8
int* CharacterWrapper::GetAttributeValuePtr(ECharacterAttribute_Type type)
{
    return m_pDecorated->GetAttributeValuePtr(type);
}

// 0016d4e8
void CharacterWrapper::SetAttribute(ECharacterAttribute_Type type, u32 value)
{
    m_pDecorated->SetAttribute(type, value);
}

// 0016d514
int* CharacterWrapper::GetAttributeTable()
{
    return m_pDecorated->GetAttributeTable();
}

// 0016d53c
void CharacterWrapper::SetFacing(int facing)
{
    m_pDecorated->SetFacing(facing);
}

// 0016d568
void CharacterWrapper::ChooseIdleAnimation()
{
    m_pDecorated->ChooseIdleAnimation();
}

// 0016d58c
int CharacterWrapper::IsAlive()
{
    return m_pDecorated->IsAlive();
}

// 0016d5b4
ICharacter* CharacterWrapper::AsHead()
{
    return As<CharacterBase>(nullptr)->GetHeadDecorator();
}
