// the map state (state_map.cpp): the episode map, dragged and flung, with icons on each location.
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blEvent;
class blSceneObject;

class MapState : public virtual blGameState, public blSingleton<MapState> {
public:
    MapState();
    ~MapState();
    void Init() override;
    void Cleanup() override;
    void TouchDown(blEvent* event);
    void TouchMove(blEvent* event);
    void TouchUp(blEvent* event);
    void Close(blEvent* event);
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void SetupMapData();
    int HandleBackKey() override;

    blSceneObject* m_pMap;      // 0x04: the episode's map file
    blSceneObject* m_pClose;    // 0x08: close_btn.bl2d
    blSceneObject* m_pLegend;   // 0x0c: legend.bl2d
    blSceneObject* m_pTitle;    // 0x10: map_title.bl2d
    blVec2 m_touchStart;        // 0x14
    blVec2 m_lastTouch;         // 0x1c: x -1 until the first move
    f32 m_maxX;                 // 0x24
    f32 m_minX;                 // 0x28
    f32 m_maxY;                 // 0x2c
    f32 m_minY;                 // 0x30
    u32 m_unknown34;            // 0x34: cleared 250 ms after m_unknown38
    u32 m_unknown38;            // 0x38: a time (ms), not set here
    int m_flinging;             // 0x3c
    blVec2 m_velocity;          // 0x40
    int m_closing;              // 0x48
};
CHECK_OFFSET(MapState, m_velocity, 0x40);
CHECK_OFFSET(MapState, m_closing, 0x48);
