#include "bl_levelobject.h"

#include "bl_objcomponent.h"
#include "bl_objectmanager.h"
#include "bl_sceneobject.h"

#include <cstring>

// 000d49d0
blObjectManagerEvent::blObjectManagerEvent(u32 type, blLevelObject* levelObject)
{
    m_pLevelObject = levelObject;
    m_type = type;
}

// 000d7098
blLevelObject::blLevelObject()
{
    m_uid = 0;
    m_lootId = 0;
    m_flags = 0;
    m_pComponents = nullptr;
    m_pSceneObject = nullptr;
    if (m_pComponents == nullptr)
        InitializeComponentSystem();
}

// 000d7104 (complete), 000d7174 (deleting)
blLevelObject::~blLevelObject()
{
    ShutdownComponentSystem();
    if (m_pComponents != nullptr) {
        delete m_pComponents;
        m_pComponents = nullptr;
    }
}

// 000d7194: plain allocation is not supported.
void* blLevelObject::operator new(size_t size)
{
    return nullptr;
}

// 000d71a0: takes an object from a level object pool.
void* blLevelObject::operator new(size_t size, void* pool)
{
    blLevelObject* object = static_cast<blDynamicPool<blLevelObject, 524288>*>(pool)->Reserve();
    object->SetAllocated();
    return object;
}

// 000d71c8
void* blLevelObject::operator new(size_t size, blLevelObject* object)
{
    return object;
}

// 000d71d8: detaches the scene object (queued for deletion) and gives the object back to its metatype's pool.
void blLevelObject::operator delete(void* pointer)
{
    blLevelObject* object = static_cast<blLevelObject*>(pointer);
    if (object == nullptr)
        return;
    blSceneObject* sceneObject = object->GetSceneObject();
    if (sceneObject != nullptr && sceneObject->GetNode() != nullptr) {
        sceneObject->AttachToLevelObject(nullptr);
        if (sceneObject != nullptr)
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(sceneObject);
        object->m_pSceneObject = nullptr;
    }
    object->ClearAllocated();
    object->SetDirty();
    blDynamicPool<blLevelObject, 524288>* pool =
        blSingleton<blObjectManager>::Instance()->GetObjectPool(object->GetMetatype());
    if (pool != nullptr)
        pool->Release(object);
}

// 000dbc54
blLevelObject& blLevelObject::operator=(const blLevelObject& other)
{
    memcpy(&m_data, &other.m_data, sizeof(m_data));
    m_uid = other.m_uid;
    m_lootId = other.m_lootId;
    m_flags = other.m_flags;
    m_pComponents = other.m_pComponents;
    m_pSceneObject = other.m_pSceneObject;
    m_unknown1a4 = other.m_unknown1a4;
    m_pChatTree = other.m_pChatTree;
    memcpy(&m_chatTreeCopy, &other.m_chatTreeCopy, sizeof(m_chatTreeCopy));
    return *this;
}

// 000d7288
blSceneObject* blLevelObject::GetSceneObject()
{
    return m_pSceneObject;
}

// 000d729c
u32 blLevelObject::GetUID()
{
    return m_uid;
}

// 000d72b0
u32 blLevelObject::GetMetatype()
{
    return m_data.metatype;
}

// 000d72c4
u32 blLevelObject::GetType()
{
    return m_data.type;
}

// 000c7860
u32 blLevelObject::GetLootID()
{
    return m_lootId;
}

// 000d72d8
void blLevelObject::InitializeComponentSystem()
{
    m_pComponents = new blHashTable<blObjComponent*, 4>(5);
}

// 000d7308
void blLevelObject::ShutdownComponentSystem()
{
    if (m_pComponents != nullptr && m_pComponents->GetNumItems() != 0)
        DestroyComponents();
}

// 000d7344: one component per id.
void blLevelObject::AttachComponent(blObjComponent* component)
{
    u32 id = component->GetID();
    if (m_pComponents == nullptr)
        InitializeComponentSystem();
    if (!m_pComponents->ItemExists(id))
        m_pComponents->SetItem(id, component);
}

// 000d73a4
blObjComponent* blLevelObject::DetachComponent(blObjComponent* component)
{
    return DetachComponentByID(component->GetID());
}

// 000d73c8: the component system shuts down when the last one goes.
blObjComponent* blLevelObject::DetachComponentByID(u32 id)
{
    if (HasComponent(id) == 0)
        return nullptr;
    blObjComponent* component = *m_pComponents->GetItem(id);
    m_pComponents->RemoveItem(id);
    if (m_pComponents->GetNumItems() == 0)
        ShutdownComponentSystem();
    return component;
}

// 000d7444
int blLevelObject::HasComponent(u32 id)
{
    if (m_pComponents == nullptr)
        return 0;
    return m_pComponents->ItemExists(id);
}

// 000d7478
int blLevelObject::HasComponent(blObjComponent* component)
{
    return HasComponent(component->GetID());
}

// 000d749c
u32 blLevelObject::NumComponents()
{
    return m_pComponents->GetNumItems();
}

// 000d74b8
blObjComponent* blLevelObject::GetComponent(u32 id)
{
    if (HasComponent(id) == 0)
        return nullptr;
    return *m_pComponents->GetItem(id);
}

// 000d74fc: deletes every component.
void blLevelObject::DestroyComponents()
{
    if (m_pComponents == nullptr)
        return;
    blObjComponent** item = nullptr;
    while (m_pComponents->IterationHasNext(item)) {
        u32 key = 0;
        item = m_pComponents->IterationNext(item, &key);
        delete *item;
    }
    m_pComponents->RemoveAll();
}

// 000d7578: an allocated, unlocked object is deleted, its scene object told before and after.
int blLevelObject::Recycle()
{
    if (!BlFlag_IsSet(m_flags, kFlagAllocated))
        return 0;
    if (Locked() != 0)
        return 0;
    blSceneObject* sceneObject = GetSceneObject();
    if (sceneObject != nullptr) {
        sceneObject->SetPersistent(0);
        blObjectManagerEvent event(0x578, this);
        sceneObject->RaiseEvent(&event);
    }
    blLevelObject* object = this;
    delete object;
    object = nullptr;
    if (sceneObject != nullptr) {
        blObjectManagerEvent event(0x579, object);
        sceneObject->RaiseEvent(&event);
    }
    return 1;
}

// 000d7640
void blLevelObject::Reset()
{
    ClearDirty();
}

// 000d7654
void blLevelObject::SetAllocated()
{
    m_flags |= kFlagAllocated;
}

// 000d7674
void blLevelObject::ClearAllocated()
{
    m_flags &= ~kFlagAllocated;
}

// 000d7694
void blLevelObject::SetDirty()
{
    m_flags |= kFlagDirty;
}

// 000d76b4
void blLevelObject::ClearDirty()
{
    m_flags &= ~kFlagDirty;
}

// 000d76d4
void blLevelObject::SetLocked()
{
    m_flags |= kFlagLocked;
    if (m_pSceneObject != nullptr)
        m_pSceneObject->SetPersistent(1);
}

// 000d7710: also sets the scene object persistent, as in the original.
void blLevelObject::ClearLocked()
{
    m_flags &= ~kFlagLocked;
    if (m_pSceneObject != nullptr)
        m_pSceneObject->SetPersistent(1);
}

// 000d774c
u32 blLevelObject::Locked()
{
    return m_flags & kFlagLocked;
}

// 000d7764: structures go to idle02, complete or idle, then queue their activate animation.
void blLevelObject::OnTaskComplete()
{
    if (GetMetatype() != BlHash("Structure"))
        return;
    if (GetSceneObject()->HasAnim(BlHash("idle02")) != 0)
        GetSceneObject()->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("idle02"), 1);
    else if (GetSceneObject()->HasAnim(BlHash("complete")) != 0)
        GetSceneObject()->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(1), BlHash("complete"), 1);
    else
        GetSceneObject()->SetAnimState(static_cast<blSceneObject::EBl2DAnim_State>(2), BlHash("idle"), 1);
    GetSceneObject()->QueueAnimation(BlHash("activate"), 0.0f, 1, static_cast<blSceneObject::EBl2DAnim_State>(0),
        0xffffffff);
}

// 000d78b0
void blLevelObject::SetSceneObject(blSceneObject* object)
{
    m_pSceneObject = object;
}
