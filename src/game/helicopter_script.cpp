#include "helicopter_script.h"

#include "episode_manager.h"
#include "zamf_utilities.h"
#include "zf_taskmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_soundmanager.h"

// 001df1c8: the file's static init (with the zamf_utilities.h statics).
static u32 s_repairTask1 = BlHash("repair_helicopter_1"); // 0040ef34
static u32 s_repairTask2 = BlHash("repair_helicopter_2"); // 0040ef38
static u32 s_repairTask3 = BlHash("repair_helicopter_3"); // 0040ef3c
static u32 s_repairAnchor1 = BlHash("repair_01");          // 0040ef40
static u32 s_repairAnchor2 = BlHash("repair_02");          // 0040ef44
static u32 s_repairAnchor3 = BlHash("repair_03");          // 0040ef48

// 001de5e8
HelicopterScript::HelicopterScript()
{
    m_pHelicopter = nullptr;
    m_pFire1 = nullptr;
    m_pFire3 = nullptr;
    m_pSparks = nullptr;
    BlMemZero(&m_save, sizeof(m_save));
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SSaveData, HelicopterScript>(
        BlHash("scripted_data"), BlHash("helicopter_script"), 1, &m_save, this,
        &HelicopterScript::OnConflictingData);
}

// 001de684
void HelicopterScript::OnConflictingData(blEvent* event)
{
}

// 001de690
void HelicopterScript::ClearData(blEvent* event)
{
    BlMemZero(&m_save, sizeof(m_save));
}

// 001de6a8: the damaged helicopter with its fires and sparks.
void HelicopterScript::Create(blEvent* event)
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    m_save.marker = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    if (m_pHelicopter == nullptr) {
        m_pHelicopter = blSceneObject::CreateAsBl2D("helicopter.bl2d", kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
        m_pHelicopter->AddEventCallback(1, this, &HelicopterScript::OnObjectDestroyed, nullptr);
        m_pHelicopter->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
        m_pHelicopter->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("damaged"), 0);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, m_save.marker, m_pHelicopter);
    }
    m_pHelicopter->ShowBl2DSprite(BlHash("damage_01"), 0);
    m_pHelicopter->ShowBl2DSprite(BlHash("damage_02"), 0);
    m_pHelicopter->ShowBl2DSprite(BlHash("damage_03"), 0);
    if (m_pFire1 == nullptr)
        m_pFire1 = AddSmoke(m_pHelicopter, 1, BlHash("fire_01"), 0);
    if (m_pFire3 == nullptr)
        m_pFire3 = AddSmoke(m_pHelicopter, 1, BlHash("fire_03"), 0);
    if (m_pSparks == nullptr)
        m_pSparks = AddHelicopterSparks(m_pHelicopter, BlHash("fire_02"));
    m_pHelicopter->ShowBl2DSprite(BlHash("fire_01"), 0);
    m_pHelicopter->ShowBl2DSprite(BlHash("fire_02"), 0);
    m_pHelicopter->ShowBl2DSprite(BlHash("fire_03"), 0);
}

// 001de8c0
void HelicopterScript::Destroy(blEvent* event)
{
}

// 001de8cc
void HelicopterScript::Activate(blEvent* event)
{
    if (m_save.complete == 0) {
        m_save.created = 1;
        Create(event);
        CreateTasks();
    } else {
        Complete(event);
    }
}

// 001de908: the repaired helicopter.
void HelicopterScript::Complete(blEvent* event)
{
    blSceneObject* scene = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    m_save.marker = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    if (m_pHelicopter == nullptr) {
        m_pHelicopter = blSceneObject::CreateAsBl2D("helicopter.bl2d", kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
        m_pHelicopter->AddEventCallback(1, this, &HelicopterScript::OnObjectDestroyed, nullptr);
        m_pHelicopter->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("working"), 0);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(scene, m_save.marker, m_pHelicopter);
    }
    m_pHelicopter->HideBl2DSprite(BlHash("damage_01"));
    m_pHelicopter->HideBl2DSprite(BlHash("damage_02"));
    m_pHelicopter->HideBl2DSprite(BlHash("damage_03"));
    m_pHelicopter->HideBl2DSprite(BlHash("fire_01"));
    m_pHelicopter->HideBl2DSprite(BlHash("fire_02"));
    m_pHelicopter->HideBl2DSprite(BlHash("fire_03"));
    blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_Helicopter.wav"), 1, 0);
}

// 001deaa0: starts each repair task not done yet; a done one hides its damage and fire.
void HelicopterScript::CreateTasks()
{
    if (m_pHelicopter == nullptr || m_save.complete != 0)
        return;
    ZFTaskManager* tasks = blSingleton<ZFTaskManager>::Instance();
    const u32 task[3] = {s_repairTask1, s_repairTask2, s_repairTask3};
    const u32 anchor[3] = {s_repairAnchor1, s_repairAnchor2, s_repairAnchor3};
    const u32* repaired[3] = {&m_save.repaired1, &m_save.repaired2, &m_save.repaired3};
    static const char* const damage[3] = {"damage_01", "damage_02", "damage_03"};
    static const char* const fire[3] = {"fire_01", "fire_02", "fire_03"};
    for (int i = 0; i < 3; i++) {
        if (*repaired[i] == 0) {
            tasks->SetParentObject(task[i], m_pHelicopter);
            tasks->SetTaskAnchor(kTaskCategory0, task[i], anchor[i]);
            tasks->RestartTask(kTaskCategory0, task[i]);
            tasks->GetTaskDefinition(task[i])->marker = m_save.marker;
        } else {
            m_pHelicopter->HideBl2DSprite(BlHash(damage[i]));
            m_pHelicopter->HideBl2DSprite(BlHash(fire[i]));
        }
    }
}

// 001dece4: the event's user data is the finished task's definition.
void HelicopterScript::Update(blEvent* event)
{
    STaskDefinition* definition = static_cast<STaskDefinition*>(event->m_pUserData);
    if (definition->name == s_repairTask1) {
        m_pHelicopter->HideBl2DSprite(BlHash("damage_01"));
        m_pFire1->StopParticleEffect();
        m_save.repaired1 = 1;
    } else if (definition->name == s_repairTask2) {
        m_pHelicopter->HideBl2DSprite(BlHash("damage_02"));
        m_pSparks->StopParticleEffect();
        m_save.repaired2 = 1;
    } else if (definition->name == s_repairTask3) {
        m_pHelicopter->HideBl2DSprite(BlHash("damage_03"));
        m_pFire3->StopParticleEffect();
        m_save.repaired3 = 1;
    }
    if (m_save.repaired1 != 0 && m_save.repaired2 != 0 && m_save.repaired3 != 0)
        m_save.complete = 1;
}

// 001dedd4
void HelicopterScript::OnObjectDestroyed(blEvent* event)
{
    m_pHelicopter = nullptr;
    m_pFire1 = nullptr;
    m_pFire3 = nullptr;
    m_pSparks = nullptr;
    blSingleton<blSoundManager>::Instance()->Stop(BlHash("ZAMF_Helicopter.wav"));
}

// 0020ef84 (emitted in another object)
void HelicopterScript::GetScriptByMarker(blEvent* event)
{
    if (m_save.marker == static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)))
        event->m_pUserData = this;
}
