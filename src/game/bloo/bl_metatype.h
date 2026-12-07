// object metatypes (from metatypes.zfmt): a named object family with its own level object pool. ARM size 0x28.
#pragma once

#include "bl.h"

class blMetatype {
public:
    blMetatype(const char* name, u32 poolSize);
    ~blMetatype();
    u32 GetID();
    u32 GetPoolSize();

    u32 m_id;        // 0x00: hash of the name
    char m_name[32]; // 0x04
    u32 m_poolSize;  // 0x24
};
