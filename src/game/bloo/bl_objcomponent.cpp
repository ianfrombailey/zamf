#include "bl_objcomponent.h"

// 0015310c
blObjComponent::blObjComponent(u32 id, blLevelObject* levelObject)
{
    m_id = id;
    m_pLevelObject = levelObject;
}

// 00153140 (complete), 00153178 (deleting)
blObjComponent::~blObjComponent()
{
}

// 000d49f8
u32 blObjComponent::GetID()
{
    return m_id;
}

// 001e3e2c
blLevelObject* blObjComponent::GetLevelObject()
{
    return m_pLevelObject;
}
