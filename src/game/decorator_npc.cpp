#include "decorator_npc.h"
#include "Decomp.h"
#include "character_base.h"
#include "bl_func.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"

// 0017b250 (0017b2b0 deleting)
DNPC::~DNPC()
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
}

// 0017b2d0
blSceneObject* DNPC::GetSceneObject()
{
    return As<CharacterBase>(nullptr)->GetSceneObject();
}

// 0017d980
DNPC::DNPC(ICharacter* decorated)
    : CharacterWrapper(decorated)
{
    m_touches = 0;
    GetSceneObject()->AddEventCallback(100, this, &DNPC::OnTouchNPC, nullptr);
}

// 0017da00: after 40 taps the npc fades up and away for 5 seconds (with a line in english).
void DNPC::OnTouchNPC(blEvent* event)
{
    if (GetSceneObject()->GetNode()->GetNumChildren() == 0)
        m_touches++;
    if (m_touches <= 40)
        return;
    m_touches = 0;
    blSingleton<blTweener>::Instance()->AddTween(GetSceneObject(), 1250, (blTweener::ETweenProgress_Style)0)
        ->TweenAlpha(0.0f)
        ->TweenY(-768.0f);
    blSingleton<blTimer>::Instance()->AddDelay(5000, this, &DNPC::ReturnNPC, nullptr, 0);
    if (BlHash(BlGetDeviceLanguage()) != BlHash("en"))
        return;
    char text[0x20];
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "I Must go, My people need me!");
    blVec2 position = GetSceneObject()->GetFinalPosition();
    position.y = position.y + GetSceneObject()->GetHeight() / 2.0f;
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
    position.x = position.x - 2.0f;
    position.y = position.y + 2.0f;
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xffff00ff);
}

// 0017dc04
void DNPC::ReturnNPC(blEvent* event)
{
    blSingleton<blTweener>::Instance()->AddTween(GetSceneObject(), 1250, (blTweener::ETweenProgress_Style)0)
        ->TweenAlpha(1.0f)
        ->TweenY(0.0f);
}
