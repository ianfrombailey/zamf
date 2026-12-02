// keeps one loaded copy of the shared 2d scenes (characters, movement arrows) so their resources stay
// resident. the constructor and destructor are emitted in zombie_game.cpp.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"

class blSceneObject;

class ReferenceManager : public blSingleton<ReferenceManager> {
public:
    ReferenceManager();
    ~ReferenceManager();

    u32 m_count;                                // +0
    blGuardedArray<blSceneObject*, 64> m_objects; // +4
};
CHECK_SIZE(ReferenceManager, 0x104);
