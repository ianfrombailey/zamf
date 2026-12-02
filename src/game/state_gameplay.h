// the gameplay state (state_gameplay.cpp): the episode's play, with the huds and event updates.
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blSceneObject;

class GameplayState : public virtual blGameState, public blSingleton<GameplayState> {
public:
    GameplayState();
    // 0030c0ac
    ~GameplayState() {}
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void TriggerEventHUDUpdate();

    u32 m_unknown4;           // 0x04
    u32 m_unknown8;           // 0x08
    blSceneObject* m_pZombies; // 0x0c: zombie.bl2d, kept loaded while playing
    int m_updateEventHud;     // 0x10
};
CHECK_OFFSET(GameplayState, m_updateEventHud, 0x10);
