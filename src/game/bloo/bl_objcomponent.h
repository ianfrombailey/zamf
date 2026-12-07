// components attached to a level object, keyed by id.
#pragma once

#include "bl.h"

class blLevelObject;

class blObjComponent {
public:
    blObjComponent(u32 id, blLevelObject* levelObject);
    // vtable 0x0: pure in the original (every component has its own).
    virtual void Cleanup() {}
    virtual ~blObjComponent();
    u32 GetID();
    blLevelObject* GetLevelObject();

    blLevelObject* m_pLevelObject; // 0x04
    u32 m_id;                      // 0x08
};
