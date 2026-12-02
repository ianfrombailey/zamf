#include "bl_sceneobjectmanager.h"

#include "bl_scenenode.h"
#include "bl_sceneobject.h"

// 000f2d98: every slot gets its node and object once.
blSceneObjectManager::blSceneObjectManager()
{
    m_pPool = new blPool<SObjectData, 2048>();
    while (m_pPool->CanReserve()) {
        SObjectData* data = m_pPool->Reserve();
        data->pNode = new blSceneNode();
        data->pObject = new blSceneObject();
    }
    m_pPool->ReleaseAll();
}

// 000f2e4c: the pool itself is not deleted, as in the original.
blSceneObjectManager::~blSceneObjectManager()
{
    m_pPool->ReleaseAll();
    while (m_pPool->CanReserve()) {
        SObjectData* data = m_pPool->Reserve();
        if (data->pNode != nullptr) {
            delete data->pNode;
            data->pNode = nullptr;
        }
        if (data->pObject != nullptr) {
            delete data->pObject;
            data->pObject = nullptr;
        }
    }
    m_pPool->ReleaseAll();
}

// 000f2ef4
blSceneObject* blSceneObjectManager::CreateSceneObject(u32 id)
{
    if (!m_pPool->CanReserve())
        return nullptr;
    SObjectData* data = m_pPool->Reserve();
    data->pObject->Create(id, data->pNode);
    return data->pObject;
}

// 000f2f44
void blSceneObjectManager::DestroySceneObject(blSceneObject* object)
{
    SObjectData* data = nullptr;
    do {
        if (!m_pPool->IterationHasNext(data))
            return;
        data = m_pPool->IterationNext(data);
    } while (data->pObject != object);
    data->pObject->Destroy();
    m_pPool->Release(data);
}
