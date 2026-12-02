// the safe house repair hud (repair_hud.cpp): four option plates (repair, upgrade, scrap, cancel) that fan out
// by the target.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_hud.h"

class blEvent;
class blSceneObject;

class RepairHud : public Hud {
public:
    // the target is unused; SetTarget places the hud.
    RepairHud(blSceneObject* target);
    ~RepairHud() override;
    void Init() override;
    void UpdatePosition();
    void Clear();
    void SetTarget(blSceneObject* target, int show);
    void OnCancelTouch(blEvent* event);
    void OnButtonTouch(blEvent* event);
    void HideOptions();
    void CustomRollOutCallback(blEvent* event);
    void CustomRollInCallback(blEvent* event);
    void RollOut();
    void RollIn();
    void OnRollOut(blEvent* event);
    void OnRollIn(blEvent* event);
    // 002de890
    int IsActive() { return m_open != 0; }

    blSceneObject* m_pTarget;                  // 0x18
    u32 m_unknown1C;                           // 0x1c
    int m_rolling;                             // 0x20
    u32 m_count;                               // 0x24: 4
    blGuardedArray<blSceneObject*, 4> m_plates; // 0x28
    blSceneObject* m_owned[4];                 // 0x38: the same plates, deleted in the destructor
    u8 m_pad48[0x4];
    f32 m_yOffset;                             // 0x4c
    u8 m_pad50[0x4];
    int m_direction;                           // 0x54: 1 or -1
    int m_open;                                // 0x58
};
