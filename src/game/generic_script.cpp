#include "generic_script.h"

#include "episode_manager.h"
#include "zamf_utilities.h"
#include "zf_taskmanager.h"
#include "bl_2dscene.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_serializationmanager.h"

const char* GenericScript::kTaskIDs_Egg[3] = {"egg_house1", "egg_house2", "egg_house3"};
const char* GenericScript::kTaskIDs_TP[3] = {"tp_tree1", "tp_tree2", "tp_tree3"};
const char* GenericScript::kTaskIDs_Xmas[3] = {"christmas_tree1", "christmas_tree2", "christmas_tree3"};
const char* GenericScript::kTaskAnchorNames[4] = {"marker_01", "marker_02", "marker_03", "dummy_anchor"};
const char* GenericScript::kEggAnimationNames[4] = {"egg01", "egg02", "egg03", "complete"};
const char* GenericScript::kTPAnimationNames[4] = {"tp01", "tp02", "tp03", "complete"};
const char* GenericScript::kXmasTreeAnimationNames[4] = {"action01", "action02", "action03", "end"};

// 001d4204
GenericScript::GenericScript()
{
    m_sceneCount = 0;
    BlMemZero(&m_save, sizeof(m_save));
    BlMemZero(&m_scenes, sizeof(m_scenes));
    blSingleton<blSerializationManager>::Instance()->RegisterSerializationData<SSaveData, GenericScript>(
        BlHash("scripted_data"), BlHash("halloween_script"), 1, &m_save, this, &GenericScript::OnConflictingData);
}

// 001d42cc
GenericScript::~GenericScript()
{
}

// 001d432c
void GenericScript::OnConflictingData(blEvent* event)
{
}

// 001d4338
void GenericScript::ClearData(blEvent* event)
{
    BlMemZero(&m_save, sizeof(m_save));
}

// 001d4354: places the scene for the script named by the event's type at its marker.
void GenericScript::Create(blEvent* event)
{
    blSceneObject* parent = blSingleton<EpisodeManager>::Instance()->GetCurrentScene();
    u32 marker = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    SScriptData* data =
        FindOrCreateScriptData(blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash() + marker, 0);
    data->marker = marker;
    if (m_sceneCount >= 3)
        return;

    blSceneObject* scene;
    u32 animation;
    if (event->m_type == BlHash("halloween_tree_script")) {
        scene = blSceneObject::CreateAsBl2D("scary_tree.bl2d", kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
        data->type = 1;
        animation = BlHash(kTPAnimationNames[data->stage]);
    } else if (event->m_type == BlHash("halloween_egg_script")) {
        scene = blSceneObject::CreateAsBl2D("halloween_house.bl2d", kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
        data->type = 0;
        animation = BlHash(kEggAnimationNames[data->stage]);
    } else if (event->m_type == BlHash("christmas_script")) {
        scene = blSceneObject::CreateAsBl2D("christmas_tree.bl2d", kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
        data->type = 2;
        animation = BlHash(kXmasTreeAnimationNames[data->stage]);
        bl2DSceneFrame* frame = scene->GetBl2DSceneFrame(BlHash("character_marker"));
        if (frame != nullptr) {
            blVec2 dims = scene->GetDims();
            scene->SetPosition(frame->transform.tx - dims.x / 2.0f, frame->transform.ty - dims.y / 2.0f);
        }
    } else {
        return;
    }

    if (data->stage == 0)
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, BlHash("ambient"), 0);
    else
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)2, animation, 0);
    scene->SetUniqueID(data->marker);
    scene->SetRenderDepth((blSceneObject::ERenderDepth_Level)1);
    // the user data is the scene's slot
    scene->AddEventCallback(1, this, &GenericScript::OnObjectDestroyed,
        reinterpret_cast<void*>(static_cast<uintptr_t>(m_sceneCount)));
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(parent, data->marker, scene);
    m_scenes[m_sceneCount] = scene;
    m_sceneCount++;
}

// 001d4644: a known marker gets its script data, so any script name owning this callback answers.
void GenericScript::GetScriptByMarker(blEvent* event)
{
    u32 marker = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    event->m_pUserData =
        FindOrCreateScriptData(blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash() + marker, 1);
}

// 001d4684
void GenericScript::Destroy(blEvent* event)
{
}

// 001d4690: data completed more than 0x4af seconds ago starts over.
void GenericScript::Activate(blEvent* event)
{
    u32 marker = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    SScriptData* data =
        FindOrCreateScriptData(blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash() + marker, 0);
    if (data == nullptr)
        return;
    u32 now = BlSecondsSince1970(0);
    bool complete = data->complete != 0 && data->completeTime != 0;
    bool restart = complete && now - data->completeTime > 0x4af;
    if (restart) {
        data->complete = 0;
        data->activated = 0;
        data->completeTime = 0;
        data->stage = 0;
    }
    Create(event);
    data->activated = 1;
    if (!complete || restart)
        CreateTasks(GetSceneForMarker(marker), data);
}

// 001d4778
void GenericScript::Complete(blEvent* event)
{
}

// 001d4784: returns the task's anchor sprite.
u32 GenericScript::CreateTask(blSceneObject* scene, const SScriptData* data, u32 index)
{
    ZFTaskManager* tasks = blSingleton<ZFTaskManager>::Instance();
    u32 source = 0;
    u32 anchor = BlHash(kTaskAnchorNames[index]);
    if (data->type == 0)
        source = BlHash(kTaskIDs_Egg[index]);
    else if (data->type == 1)
        source = BlHash(kTaskIDs_TP[index]);
    else if (data->type == 2)
        source = BlHash(kTaskIDs_Xmas[index]);
    u32 task = data->marker + source;
    tasks->CreateTaskCopy(source, task, data->marker);
    tasks->SetParentObject(task, scene);
    tasks->SetTaskAnchor(kTaskCategory0, task, anchor);
    tasks->RestartTask(kTaskCategory0, task);
    tasks->GetTaskDefinition(task)->marker = data->marker;
    scene->HideBl2DSprite(anchor);
    return anchor;
}

// 001d4894: creates the tasks from the current stage on and shows the current one's anchor.
void GenericScript::CreateTasks(blSceneObject* scene, const SScriptData* data)
{
    if (scene == nullptr || data->complete != 0)
        return;
    u32 anchor0 = 0;
    u32 anchor1 = 0;
    u32 anchor2 = 0;
    if (data->stage == 0)
        anchor0 = CreateTask(scene, data, 0);
    if (data->stage < 2)
        anchor1 = CreateTask(scene, data, 1);
    if (data->stage < 3)
        anchor2 = CreateTask(scene, data, 2);
    if (data->stage == 0)
        scene->ShowBl2DSprite(anchor0, 0);
    else if (data->stage == 1)
        scene->ShowBl2DSprite(anchor1, 0);
    else if (data->stage == 2)
        scene->ShowBl2DSprite(anchor2, 0);
}

// 001d4964: the event's user data is the finished task's definition; moves its script to the next stage.
void GenericScript::Update(blEvent* event)
{
    STaskDefinition* definition = static_cast<STaskDefinition*>(event->m_pUserData);
    if (definition == nullptr)
        return;
    SScriptData* data = FindOrCreateScriptData(
        blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash() + definition->marker, 0);
    if (data == nullptr || data->stage >= 3)
        return;
    const char* animation = nullptr;
    if (data->type == 0)
        animation = kEggAnimationNames[data->stage];
    else if (data->type == 1)
        animation = kTPAnimationNames[data->stage];
    else if (data->type == 2)
        animation = kXmasTreeAnimationNames[data->stage];
    u32 anchor = BlHash(kTaskAnchorNames[data->stage]);
    u32 nextAnchor = BlHash(kTaskAnchorNames[data->stage + 1]);
    blSceneObject* scene = GetSceneForMarker(data->marker);
    if (scene == nullptr)
        return;
    if (data->stage == 0 || data->stage == 1) {
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)3, BlHash(animation), 0);
        scene->HideBl2DSprite(anchor);
        scene->ShowBl2DSprite(nextAnchor, 0);
        data->stage++;
    } else if (data->stage == 2) {
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)3, BlHash(animation), 0);
        scene->HideBl2DSprite(anchor);
        data->stage++;
    }
    if (data->stage == 3) {
        data->complete = 1;
        data->completeTime = BlSecondsSince1970(0);
    }
}

// 001d4b54: the user data is the scene's slot.
void GenericScript::OnObjectDestroyed(blEvent* event)
{
    m_scenes[static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData))] = nullptr;
    m_sceneCount--;
}

// 001d4b90
GenericScript::SScriptData* GenericScript::FindOrCreateScriptData(u32 key, int findOnly)
{
    for (u32 i = 0; i < m_save.count; i++) {
        SScriptData* data = &m_save.scripts[i];
        if (data->key == key)
            return data;
    }
    if (m_save.count < 32 && findOnly == 0) {
        SScriptData* data = &m_save.scripts[m_save.count];
        BlMemZero(data, sizeof(*data));
        data->key = key;
        m_save.count++;
        return data;
    }
    return nullptr;
}

// 001d4c34
blSceneObject* GenericScript::GetSceneForMarker(u32 marker)
{
    for (u32 i = 0; i < 3; i++) {
        if (m_scenes[i] != nullptr && m_scenes[i]->GetUniqueID() == marker)
            return m_scenes[i];
    }
    return nullptr;
}
