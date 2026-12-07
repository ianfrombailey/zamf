// the arrow shown over a level object in the tutorial (object name not known: 002c0f2c..002c10f4).
#pragma once

#include "bl.h"
#include "bloo/bl_objcomponent.h"
#include "bloo/bl_sceneobject.h"

class TutorialArrowComponent : public blObjComponent {
public:
    TutorialArrowComponent(blLevelObject* levelObject);
    ~TutorialArrowComponent();
    void Cleanup() override;
    void SetPosition(f32 x, f32 y);
    blVec2 GetPosition();
    // 0016d664
    void SetVisible(int visible) { m_pArrow->SetVisible(visible); }

    blSceneObject* m_pArrow; // 0xc
};
CHECK_OFFSET(TutorialArrowComponent, m_pArrow, 0xc);
CHECK_SIZE(TutorialArrowComponent, 0x10);
