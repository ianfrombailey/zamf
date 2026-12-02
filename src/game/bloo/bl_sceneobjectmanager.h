// scene object manager: 2048 scene objects and nodes made up front and handed out from a pool.
#pragma once

#include "bl_pool.h"
#include "bl_singleton.h"

class blSceneNode;
class blSceneObject;

class blSceneObjectManager : public blSingleton<blSceneObjectManager> {
public:
    // ARM size 8.
    struct SObjectData {
        blSceneObject* pObject; // 0x00
        blSceneNode* pNode;     // 0x04
    };

    blSceneObjectManager();
    ~blSceneObjectManager();
    blSceneObject* CreateSceneObject(u32 id);
    void DestroySceneObject(blSceneObject* object);

    blPool<SObjectData, 2048>* m_pPool; // 0x00
};
