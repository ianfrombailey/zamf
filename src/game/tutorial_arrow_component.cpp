#include "tutorial_arrow_component.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_scenenode.h"
#include "global.h"
#include "zamf_utilities.h"

// 002c0f2c: the arrow sits half its height above the object's middle, right way up.
TutorialArrowComponent::TutorialArrowComponent(blLevelObject* levelObject)
    : blObjComponent(kTutorialArrowComponent_Name, levelObject)
{
    m_pArrow = nullptr;
    m_pArrow = blSceneObject::CreateAsBl2D("tutorial_arrow.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    m_pArrow->HideBl2DSprite(BlHash("upsidedown"));
    blSceneObject* scene = levelObject->GetSceneObject();
    scene->GetNode()->AddChild(m_pArrow);
    m_pArrow->SetPosition(0.0f, -(scene->GetRealHeight() * 0.5f + m_pArrow->GetRealHeight() * 0.5f));
    m_pArrow->SetTouchable(0);
}

// 002c104c (002c108c deleting)
TutorialArrowComponent::~TutorialArrowComponent() {}

// 002c10ac
void TutorialArrowComponent::SetPosition(f32 x, f32 y)
{
    m_pArrow->SetPosition(x, y);
}

// 002c10d0
blVec2 TutorialArrowComponent::GetPosition()
{
    return m_pArrow->GetPosition();
}

// 002c10f4
void TutorialArrowComponent::Cleanup()
{
    if (m_pArrow != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pArrow);
        m_pArrow = nullptr;
    }
}
