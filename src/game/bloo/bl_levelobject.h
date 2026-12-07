// level objects: pooled game objects of a metatype, with components and an optional scene object. ARM size 0x1e8.
#pragma once

#include "bl_dynamicpool.h"
#include "bl_event.h"
#include "bl_hashtable.h"
#include "bl_quests.h"

class blObjComponent;
class blSceneObject;

namespace bloo {
// an object type record (objecttypes.zflo). ARM size 0x18c.
struct SLevelObjectSerializable {
    u8 unknown0[0x80];   // 0x000
    char resource[0x80]; // 0x080: the bl2d, sprite or font to build
    char name[0x80];     // 0x100
    u32 type;            // 0x180: the type id the record is keyed by
    u32 metatype;        // 0x184
    u32 kind;            // 0x188: 1 font, 2 bl2d, 3 items-atlas sprite
};
} // namespace bloo

class blLevelObject {
public:
    // 001aabd0: with copy the tree is copied into the object.
    void SetChatTree(const blQuestChatTree* tree, int copy)
    {
        if (copy != 0) {
            memcpy(&m_chatTreeCopy, tree, sizeof(blQuestChatTree));
            m_pChatTree = &m_chatTreeCopy;
        } else {
            m_pChatTree = tree;
        }
    }
    enum {
        kFlagAllocated = 1,
        kFlagDirty = 2,
        kFlagLocked = 4,
    };

    blLevelObject();
    virtual ~blLevelObject();

    static void* operator new(size_t size);
    static void* operator new(size_t size, void* pool);
    static void* operator new(size_t size, blLevelObject* object);
    static void operator delete(void* object);
    blLevelObject& operator=(const blLevelObject& other);

    blSceneObject* GetSceneObject();
    u32 GetUID();
    u32 GetMetatype();
    u32 GetType();
    u32 GetLootID();
    // 001aaba8
    void SetUID(u32 uid) { m_uid = uid; }
    // 001aabbc
    void SetLootID(u32 id) { m_lootId = id; }
    void InitializeComponentSystem();
    void ShutdownComponentSystem();
    void AttachComponent(blObjComponent* component);
    blObjComponent* DetachComponent(blObjComponent* component);
    blObjComponent* DetachComponentByID(u32 id);
    int HasComponent(u32 id);
    int HasComponent(blObjComponent* component);
    u32 NumComponents();
    blObjComponent* GetComponent(u32 id);
    void DestroyComponents();
    int Recycle();
    void Reset();
    void SetAllocated();
    void ClearAllocated();
    void SetDirty();
    void ClearDirty();
    void SetLocked();
    void ClearLocked();
    u32 Locked();
    void OnTaskComplete();
    void SetSceneObject(blSceneObject* object);

    bloo::SLevelObjectSerializable m_data;          // 0x004
    u32 m_uid;                                      // 0x190
    u32 m_lootId;                                   // 0x194
    u32 m_flags;                                    // 0x198
    blHashTable<blObjComponent*, 4>* m_pComponents; // 0x19c
    blSceneObject* m_pSceneObject;                  // 0x1a0
    u32 m_unknown1a4;                               // 0x1a4
    const blQuestChatTree* m_pChatTree;             // 0x1a8: the tree or m_chatTreeCopy
    blQuestChatTree m_chatTreeCopy;                 // 0x1ac
};

// raised on a level object's scene object around its recycling (0x578 before, 0x579 after). ARM size 0x10.
class blObjectManagerEvent : public blEvent {
public:
    blObjectManagerEvent(u32 type, blLevelObject* levelObject);

    blLevelObject* m_pLevelObject; // 0x0c
};

inline bool BlFlag_IsSet(u32& flags, u32 flag)
{
    return (flags & flag) != 0;
}
