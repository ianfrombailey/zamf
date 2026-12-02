// the event state (state_event.cpp): the full-screen event poster that scrolls and offers to join the event.
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blEvent;
class blSceneObject;

class EventState : public virtual blGameState, public blSingleton<EventState> {
public:
    EventState();
    ~EventState();
    void Init() override;
    void SetEvent(u32 id);
    void NamePlayer(blEvent* event);
    void Join(blEvent* event);
    void Close(blEvent* event);
    void TouchScene(blEvent* event);
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    int HandleBackKey() override;
    // 002ebac8
    void SetIsPreviewEvent(int preview) { m_isPreviewEvent = preview; }

    u32 m_unknown4;                     // 0x04
    blSceneObject* m_pScene;            // 0x08: event_fullscreen.bl2d
    blSceneObject* m_pTimeText;         // 0x0c
    blSceneObject* m_pRankText;         // 0x10
    blSceneObject* m_pScoreText;        // 0x14
    blSceneObject* m_pNameText;         // 0x18
    blSceneObject* m_pDescriptionText;  // 0x1c
    blSceneObject* m_pHintText;         // 0x20
    blSceneObject* m_pTopRankText;      // 0x24
    blSceneObject* m_pBountyText;       // 0x28
    blSceneObject* m_pTeamText;         // 0x2c
    int m_isPreviewEvent;               // 0x30: no joining
    u32 m_eventID;                      // 0x34
    u32 m_unknown38;                    // 0x38
    u32 m_unknown3C;                    // 0x3c
    f32 m_touchX;                       // 0x40
    f32 m_touchY;                       // 0x44: the last drag position
    int m_touching;                     // 0x48
    int m_scrolling;                    // 0x4c
    f32 m_velocity;                     // 0x50
    f32 m_minY;                         // 0x54
    f32 m_maxY;                         // 0x58
};
CHECK_OFFSET(EventState, m_isPreviewEvent, 0x30);
CHECK_OFFSET(EventState, m_maxY, 0x58);
