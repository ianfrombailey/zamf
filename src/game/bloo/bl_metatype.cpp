#include "bl_metatype.h"

// 000d8464
blMetatype::blMetatype(const char* name, u32 poolSize)
{
    BlStrCpy(m_name, name, sizeof(m_name));
    m_id = BlHash(name);
    m_poolSize = poolSize;
}

// 000d84a8
blMetatype::~blMetatype()
{
}

// 000db174
u32 blMetatype::GetID()
{
    return m_id;
}

// 000db184
u32 blMetatype::GetPoolSize()
{
    return m_poolSize;
}
