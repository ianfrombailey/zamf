#include "tut_flee_script.h"

#include "character_base.h"
#include "decorator_player.h"
#include "global.h"
#include "object_factory.h"
#include "zamf_utilities.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_popup.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_timer.h"

// 002bd66c
TutFleeScript::TutFleeScript()
{
    m_pScene = nullptr;
    m_pZombies[0] = nullptr;
    m_pZombies[1] = nullptr;
    m_pZombies[2] = nullptr;
}

// 002bd690: the player runs left across the scene and three zombies wait at their markers.
void TutFleeScript::Create(blEvent* event)
{
    if (event->m_pUserData == nullptr) {
        m_done = 1;
        return;
    }
    m_pScene = static_cast<blGameObject*>(event->m_pUserData);
    m_done = 0;

    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    player->SetPosition(-200.0f, 0.0f);
    player->QueueAnimation(kPlayer_StartRunAnimation, (f32)122, 1, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
    player->QueueAnimation(kPlayer_LoopRunAnimation, (f32)244, (u32)(m_pScene->GetWidth() / (f32)244 - 2.0f),
        (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
    player->QueueAnimation(kPlayer_EndRunAnimation, (f32)122, 1, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
    player->AddEventCallback(0x12e, this, &TutFleeScript::OnPlayerRunComplete, nullptr);

    m_pZombies[0] = nullptr;
    m_pZombies[1] = nullptr;
    m_pZombies[2] = nullptr;
    const u32 atlas = kZAMF_CharacterAtlas;
    static const char* const types[3] = {"generic1_zombie", "generic1a_zombie", "generic2_zombie"};
    static const char* const names[3] = {"tutZombie1", "tutZombie2", "tutZombie3"};
    static const char* const markers[3] = {"npc2_marker", "npc3_marker", "npc4_marker"};
    for (int i = 0; i < 3; i++) {
        blLevelObject* zombie = blSingleton<ObjectFactory>::Instance()->Create(
            kMetatype_Zombie, BlHash(types[i]), kZAMF_DefaultMaterial, atlas, BlHash(names[i]), 0, 0);
        if (zombie == nullptr)
            continue;
        m_pZombies[i] = zombie;
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(
            static_cast<blSceneObject*>(m_pScene), BlHash(markers[i]), zombie->GetSceneObject());
        m_pZombies[i]->GetSceneObject()->SetPosition(-550.0f, 0.0f);
        // faithful: every zombie flips the first one
        m_pZombies[0]->GetSceneObject()->FlipX();
        m_spawns[i].enemy = BlHash(types[i]);
        m_spawns[i].unknown20 = 1;
        blObjComponent* component = m_pZombies[i]->GetComponent(kDecoratorComponent_Name);
        CharacterBase* character = component != nullptr ? static_cast<CharacterBase*>(component) : nullptr;
        character->SetSpawnData(&m_spawns[i]);
    }
}

// 002bdb88
void TutFleeScript::Destroy(blEvent* event)
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    player->RemoveEventCallback(0x12e, this, &TutFleeScript::OnPlayerRunComplete);
    player->RemoveEventCallback(0x12e, this, &TutFleeScript::OnZombieChaseComplete);
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    m_pZombies[0]->Recycle();
    m_pZombies[1]->Recycle();
    m_pZombies[2]->Recycle();
    m_pScene = nullptr;
}

// 002bdc44
void TutFleeScript::Activate(blEvent* event)
{
}

// 002bdc50
void TutFleeScript::Complete(blEvent* event)
{
    m_done = 0;
}

// 002bdc60: the user data points at the cutscene's done flag.
void TutFleeScript::Update(blEvent* event)
{
    *static_cast<u32*>(event->m_pUserData) = m_done;
}

// 002bdc78
void TutFleeScript::OnObjectDestroyed(blEvent* event)
{
}

// 002bdc84: the player is tired; the zombies turn and start walking one after another.
void TutFleeScript::OnPlayerRunComplete(blEvent* event)
{
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    player->RemoveEventCallback(0x12e, this, &TutFleeScript::OnPlayerRunComplete);
    player->QueueAnimation(BlHash("tired"), 0.0f, 2, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
    player->AddEventCallback(0x12e, this, &TutFleeScript::OnZombieChaseComplete, nullptr);
    if (m_pZombies[0] == nullptr || m_pZombies[1] == nullptr || m_pZombies[2] == nullptr) {
        blSingleton<blPopup>::Instance()->ShowDebugPopup(
            "D_ Crash Avoided", "D_ This would have crashed: OnPlayerRunComplete() in tut_flee_script.cpp.");
        return;
    }
    for (int i = 0; i < 3; i++) {
        if (m_pZombies[i] != nullptr && !m_pZombies[i]->GetSceneObject()->IsFlippedX())
            m_pZombies[i]->GetSceneObject()->FlipX();
    }
    static const u32 delays[3] = {800, 110, 1200};
    for (int i = 0; i < 3; i++) {
        blSingleton<blTimer>::Instance()->AddDelay(
            delays[i], this, &TutFleeScript::StartZombieWalk, m_pZombies[i]->GetSceneObject(), 0);
    }
}

// 002bdef0
void TutFleeScript::OnZombieChaseComplete(blEvent* event)
{
    m_done = 1;
    blSceneObject* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->GetSceneObject();
    player->RemoveEventCallback(0x12e, this, &TutFleeScript::OnZombieChaseComplete);
    player->QueueAnimation(kPlayer_StartRunAnimation, (f32)122, 1, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
    player->QueueAnimation(kPlayer_LoopRunAnimation, (f32)244, 4, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
}

// 002bdfb8: the timer's user data is the zombie's scene object.
void TutFleeScript::StartZombieWalk(blEvent* event)
{
    blSceneObject* zombie = static_cast<blSceneObject*>(event->m_pUserData);
    zombie->QueueAnimation(BlHash("walk_start"), 122.0f, 1, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
    zombie->QueueAnimation(BlHash("walk_cycle"), 244.0f, 10, (blSceneObject::EBl2DAnim_State)0, 0xffffffff);
}

// 0020efa0 (emitted in another object)
void TutFleeScript::GetScriptByMarker(blEvent* event)
{
    event->m_pUserData = nullptr;
}
