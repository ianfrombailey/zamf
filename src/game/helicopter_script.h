// the broken helicopter repaired over three tasks (helicopter_script.cpp, object name not known).
#pragma once

#include "bl.h"

class blEvent;
class blSceneObject;

// ARM size 0x28.
class HelicopterScript {
public:
    // ARM size 0x18.
    struct SSaveData {
        u32 complete;  // 0x00
        u32 created;   // 0x04
        u32 marker;    // 0x08
        u32 repaired1; // 0x0c
        u32 repaired2; // 0x10
        u32 repaired3; // 0x14
    };

    HelicopterScript();
    void OnConflictingData(blEvent* event);
    void ClearData(blEvent* event);
    void Create(blEvent* event);
    void Destroy(blEvent* event);
    void Activate(blEvent* event);
    void Complete(blEvent* event);
    void CreateTasks();
    void Update(blEvent* event);
    void OnObjectDestroyed(blEvent* event);
    void GetScriptByMarker(blEvent* event);

    SSaveData m_save;            // 0x00
    blSceneObject* m_pHelicopter; // 0x18
    blSceneObject* m_pFire1;      // 0x1c
    blSceneObject* m_pFire3;      // 0x20
    blSceneObject* m_pSparks;     // 0x24
};
