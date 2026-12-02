// object manager: metatypes, object types and one level object pool per metatype; scene objects of deleted level
// objects are queued and destroyed on the next update.
#pragma once

#include "bl_dynamicpool.h"
#include "bl_hashtable.h"
#include "bl_levelobject.h"
#include "bl_queue.h"
#include "bl_singleton.h"

class blGameObject;
class blMetatype;

class blObjectManager : public blSingleton<blObjectManager> {
public:
    typedef blDynamicPool<blLevelObject, 524288> LevelObjectPool;

    blObjectManager();
    ~blObjectManager();
    void Update();
    void RecycleAllObjects();
    void DeletePool(LevelObjectPool* pool);
    blErrorCode SerializeInObjectTypes();
    blErrorCode SerializeInObjectMetatypes();
    LevelObjectPool* GetObjectPool(u32 metatype);
    bloo::SLevelObjectSerializable* GetItemTypeData(u32 type);
    blLevelObject* GetObjectByMetatype(u32 metatype);
    void Recycle(blLevelObject* object);
    u32 MetatypeCount();
    u32 GetNumActiveObjectsByMetatype(u32 metatype);
    u32 GetNumActiveObjects(u32 metatype, u32 type);
    blMetatype* GetMetatype(u32 metatype);
    void PrepareToDelete(blGameObject* object);
    const char* GetObjectTypeName(u32 metatype, u32 type);

    blHashTable<blMetatype*, 4>* m_pMetatypes;                    // 0x00
    u32 m_unknown4;                                               // 0x04
    blHashTable<LevelObjectPool*, 4>* m_pPools;                   // 0x08
    blHashTable<bloo::SLevelObjectSerializable, 4>* m_pTypes;     // 0x0c
    blQueue<blGameObject*, 1024> m_deleteQueue;                   // 0x10
};
