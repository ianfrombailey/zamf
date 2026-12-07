// the help state (state_help.cpp): facebook, privacy, support and licensing links, and the device id.
#pragma once

#include "bl.h"
#include "Decomp.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blEvent;
class blSceneObject;

class HelpState : public virtual blGameState, public blSingleton<HelpState> {
public:
    HelpState();
    // 0030c05c
    ~HelpState() { Cleanup(); }
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    int HandleBackKey() override;
    void HandleButtonTouch(blEvent* event);

    blSceneObject* m_pScene; // 0x04: help_menu.bl2d
};
CHECK_OFFSET(HelpState, m_pScene, 0x4);
