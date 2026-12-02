// the tutorial's fleeing scene: the player runs from three zombies (tut_flee_script.cpp, object name not known).
#pragma once

#include "bl.h"
#include "episode_manager.h"

class blEvent;
class blLevelObject;
class blGameObject;

// ARM size 0x2cc.
class TutFleeScript {
public:
    TutFleeScript();
    void Create(blEvent* event);
    void Destroy(blEvent* event);
    void Activate(blEvent* event);
    void Complete(blEvent* event);
    void Update(blEvent* event);
    void OnObjectDestroyed(blEvent* event);
    void OnPlayerRunComplete(blEvent* event);
    void OnZombieChaseComplete(blEvent* event);
    void StartZombieWalk(blEvent* event);
    void GetScriptByMarker(blEvent* event);

    u32 m_done;                    // 0x000: read back through Update
    blGameObject* m_pScene;        // 0x004: the cutscene's scene (the create event's user data)
    blLevelObject* m_pZombies[3];  // 0x008
    SSpawnSaveData m_spawns[3];    // 0x014
};
