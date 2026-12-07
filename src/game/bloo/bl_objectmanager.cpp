#include "bl_objectmanager.h"

#include "bl_metatype.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "bl_sceneobject.h"
#include "bl_sceneobjectmanager.h"

#include <cstring>

// 000db194: loads the metatypes and object types, then makes each metatype's pool.
blObjectManager::blObjectManager()
{
    m_pMetatypes = nullptr;
    m_unknown4 = 0;
    m_pPools = nullptr;
    m_pTypes = nullptr;
    m_deleteQueue.Clear();
    m_pMetatypes = new blHashTable<blMetatype*, 4>(0xc);
    if (m_pMetatypes == nullptr)
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, 0x1b, false);
    m_pPools = new blHashTable<LevelObjectPool*, 4>(0x100);
    if (m_pPools == nullptr)
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, 0x22, false);
    m_pTypes = new blHashTable<bloo::SLevelObjectSerializable, 4>(0x200);
    if (m_pTypes == nullptr)
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, 0x29, false);
    blErrorCode error = SerializeInObjectMetatypes();
    if (error != kBlErrorSuccess)
        BlDebug_PushError(error, __FILE__, 0x32, false);
    error = SerializeInObjectTypes();
    if (error != kBlErrorSuccess)
        BlDebug_PushError(error, __FILE__, 0x3a, false);
    blMetatype** item = nullptr;
    u32 key = 0;
    while (m_pMetatypes->IterationHasNext(item)) {
        item = m_pMetatypes->IterationNext(item, &key);
        blMetatype* metatype = *item;
        if (metatype == nullptr) {
            BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x57, false);
            continue;
        }
        LevelObjectPool* pool = new LevelObjectPool(metatype->GetPoolSize());
        if (pool == nullptr)
            BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, 0x4c, false);
        pool->ConstructAllObjects();
        m_pPools->SetItem(key, pool);
    }
}

// 000db3a8
blObjectManager::~blObjectManager()
{
    blMetatype** item = nullptr;
    while (m_pMetatypes->IterationHasNext(item)) {
        u32 key = 0;
        item = m_pMetatypes->IterationNext(item, &key);
        blMetatype* metatype = *item;
        if (metatype != nullptr)
            DeletePool(GetObjectPool(metatype->GetID()));
        if (metatype != nullptr)
            delete metatype;
    }
    m_pPools->RemoveAll();
    m_pMetatypes->RemoveAll();
    if (m_pMetatypes != nullptr) {
        delete m_pMetatypes;
        m_pMetatypes = nullptr;
    }
    if (m_pPools != nullptr) {
        delete m_pPools;
        m_pPools = nullptr;
    }
    if (m_pTypes != nullptr) {
        delete m_pTypes;
        m_pTypes = nullptr;
    }
}

// 000db4e0
void blObjectManager::Update()
{
    while (m_deleteQueue.GetNumItems() != 0) {
        blSceneObject* object = static_cast<blSceneObject*>(*m_deleteQueue.Peek());
        m_deleteQueue.Pop();
        blSingleton<blSceneObjectManager>::Instance()->DestroySceneObject(object);
    }
}

// 000db530: a recycled object restarts the walk of its pool.
void blObjectManager::RecycleAllObjects()
{
    LevelObjectPool** item = nullptr;
    while (m_pPools->IterationHasNext(item)) {
        u32 key = 0;
        item = m_pPools->IterationNext(item, &key);
        LevelObjectPool* pool = *item;
        blLevelObject* object = nullptr;
        while (pool->IterationHasNext(object)) {
            object = pool->IterationNext(object);
            if (object->Recycle() != 0)
                object = nullptr;
        }
    }
}

// 000db5c0
void blObjectManager::DeletePool(LevelObjectPool* pool)
{
    pool->ReleaseAll();
    if (pool != nullptr)
        delete pool;
}

// 000db5f0: objecttypes.zflo is a count then 0x18c byte records keyed by type id.
blErrorCode blObjectManager::SerializeInObjectTypes()
{
    void* buffer = BlMutableBuffer_CreateInt(0x31800, __FILE__, 0xc4, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("objecttypes.zflo", 0x4f4c465a, 2, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u8* data = static_cast<const u8*>(BlMutableBuffer_GetData(buffer));
    u32 count;
    memcpy(&count, data, 4);
    const u8* record = data + 4;
    for (u32 i = 0; i < count; i++) {
        bloo::SLevelObjectSerializable type;
        memcpy(&type, record, sizeof(type));
        m_pTypes->SetItem(type.type, type);
        record += sizeof(type);
    }
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 000db6ec: metatypes.zfmt is a count then 36 byte records (a 32 byte name and a pool size). a failed insert
// returns without freeing the buffer, as in the original.
blErrorCode blObjectManager::SerializeInObjectMetatypes()
{
    void* buffer = BlMutableBuffer_CreateInt(0x1b0, __FILE__, 0xe1, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("metatypes.zfmt", 0x544d465a, 2, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    const u8* data = static_cast<const u8*>(BlMutableBuffer_GetData(buffer));
    u32 count;
    memcpy(&count, data, 4);
    const u8* record = data + 4;
    for (u32 i = 0; i < count; i++) {
        u32 poolSize;
        memcpy(&poolSize, record + 32, 4);
        blMetatype* metatype = new blMetatype(reinterpret_cast<const char*>(record), poolSize);
        if (m_pMetatypes->SetItem(metatype->GetID(), metatype) == nullptr)
            return kBlErrorOutOfSpace;
        record += 36;
    }
    BlMutableBuffer_Destroy(buffer);
    return kBlErrorSuccess;
}

// 000db7e0: a missing pool is reported, then read anyway, as in the original.
blObjectManager::LevelObjectPool* blObjectManager::GetObjectPool(u32 metatype)
{
    if (m_pPools->GetItem(metatype) == nullptr)
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x106, false);
    return *m_pPools->GetItem(metatype);
}

// 000db838
bloo::SLevelObjectSerializable* blObjectManager::GetItemTypeData(u32 type)
{
    return m_pTypes->GetItem(type);
}

// 000db864
blLevelObject* blObjectManager::GetObjectByMetatype(u32 metatype)
{
    LevelObjectPool* pool = GetObjectPool(metatype);
    blLevelObject* object = nullptr;
    if (!pool->CanReserve()) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x149, false);
    } else {
        object = pool->Reserve();
        object->SetAllocated();
        object->Reset();
    }
    return object;
}

// 000db8d8
void blObjectManager::Recycle(blLevelObject* object)
{
    object->Recycle();
}

// 000db8ec
u32 blObjectManager::MetatypeCount()
{
    return m_pMetatypes->GetNumItems();
}

// 000db904
u32 blObjectManager::GetNumActiveObjectsByMetatype(u32 metatype)
{
    LevelObjectPool* pool = GetObjectPool(metatype);
    if (pool == nullptr)
        return 0;
    return pool->GetNumItems();
}

// 000db938
u32 blObjectManager::GetNumActiveObjects(u32 metatype, u32 type)
{
    u32 count = 0;
    LevelObjectPool* pool = GetObjectPool(metatype);
    if (pool == nullptr)
        return 0;
    blLevelObject* object = nullptr;
    while (pool->IterationHasNext(object)) {
        object = pool->IterationNext(object);
        if (object->GetType() == type)
            count++;
    }
    return count;
}

// 000db9b8
blMetatype* blObjectManager::GetMetatype(u32 metatype)
{
    return *m_pMetatypes->GetItem(metatype);
}

// 000db9dc: cleaned up now, destroyed on the next update.
void blObjectManager::PrepareToDelete(blGameObject* object)
{
    if (object == nullptr)
        return;
    if (object != nullptr)
        static_cast<blSceneObject*>(object)->CleanUp();
    m_deleteQueue.Push(object);
}

// 000dba14: the metatype is not used.
const char* blObjectManager::GetObjectTypeName(u32 metatype, u32 type)
{
    return m_pTypes->GetItem(type)->name;
}
