// the generic scripts (halloween house and tree, christmas tree) placed by markers (generic_script.cpp, object name
// not known). each placed script keeps its state per location in the save.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"

class blEvent;
class blSceneObject;

// ARM size 0x398.
class GenericScript : public blSingleton<GenericScript> {
public:
    // ARM size 0x1c.
    struct SScriptData {
        u32 completeTime; // 0x00: seconds since 1970 when the last task finished
        u32 key;          // 0x04: location hash + marker
        u32 complete;     // 0x08
        u32 activated;    // 0x0c
        u32 marker;       // 0x10
        u32 stage;        // 0x14: tasks done (0..3)
        u32 type;         // 0x18: 0 egg house, 1 tp tree, 2 christmas tree
    };
    // ARM size 0x384.
    struct SSaveData {
        blGuardedArray<SScriptData, 32> scripts; // 0x000
        u32 count;                               // 0x380
    };

    static const char* kTaskIDs_Egg[3];           // 003fe8a8
    static const char* kTaskIDs_TP[3];            // 003fe8b4
    static const char* kTaskIDs_Xmas[3];          // 003fe8c0
    static const char* kTaskAnchorNames[4];       // 003fe8cc
    static const char* kEggAnimationNames[4];     // 003fe8dc
    static const char* kTPAnimationNames[4];      // 003fe8ec
    static const char* kXmasTreeAnimationNames[4]; // 003fe8fc

    GenericScript();
    virtual ~GenericScript();
    void OnConflictingData(blEvent* event);
    void ClearData(blEvent* event);
    void Create(blEvent* event);
    void GetScriptByMarker(blEvent* event);
    void Destroy(blEvent* event);
    void Activate(blEvent* event);
    void Complete(blEvent* event);
    u32 CreateTask(blSceneObject* scene, const SScriptData* data, u32 index);
    void CreateTasks(blSceneObject* scene, const SScriptData* data);
    void Update(blEvent* event);
    void OnObjectDestroyed(blEvent* event);
    SScriptData* FindOrCreateScriptData(u32 key, int findOnly);
    blSceneObject* GetSceneForMarker(u32 marker);

    SSaveData m_save;                          // 0x004
    blGuardedArray<blSceneObject*, 3> m_scenes; // 0x388
    u32 m_sceneCount;                          // 0x394
};
