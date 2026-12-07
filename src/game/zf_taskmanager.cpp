// the game's task manager: loads tasks.zftk, feeds task_manager.cpp and saves its state.
#include "zf_taskmanager.h"
#include "Decomp.h"
#include "bl_mutablebuffer.h"
#include "episode_manager.h"
#include "task_manager.h"
#include "task_storage.h"
#include "task_ui_manager.h"
#include "zamf_utilities.h"
#include "bloo/bl_buffermanager.h"
#include "bloo/bl_serializationmanager.h"
#include "bloo/bl_timer.h"

#include <cstdlib>

// 003febb0
static const char* s_tasksFile = "tasks.zftk";
// 00411200 / 00411204 (static init 0030b790, after zamf_utilities.h's statics).
static u32 s_taskSerializationTag = BlHash("task_serialization_tag");
static u32 s_taskShelfSerializationTag = BlHash("task_shelf_serialization_tag");

// 0030ab90
ZFTaskManager::ZFTaskManager()
{
    m_pUnknown24 = nullptr;
    m_enabled = 1;
    m_pSaveBuffer = nullptr;
    m_saveBufferSize = 0;
    m_pParents = nullptr;
    m_pShelf = nullptr;
    m_pParents = new blHashTable<blSceneObject*, 4>(6);
}

// 0030abf4
ZFTaskManager::~ZFTaskManager()
{
    CleanUp();
    if (m_pParents != nullptr) {
        delete m_pParents;
        m_pParents = nullptr;
    }
}

static void L_TaskEventCallback(TaskManagerEvent event, u32 task, u32, u32, const void* data, void*);

// 0030ac40
void ZFTaskManager::Init(DPlayer* player)
{
    blStaticBuffer* load = blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer();
    if (TaskStorage_Init(&m_storage, load, nullptr, s_tasksFile) != 0)
        return;
    m_pHandle = TaskManager_Create(0x200, player);
    m_pUnknown24 = new u32[2];
    m_pUnknown24[0] = 0;
    m_pUnknown24[1] = 0;
    TaskManager_RegisterCallback(m_pHandle, L_TaskEventCallback, this);
    m_saveBufferSize = 0xb800;
    m_pSaveBuffer = (u8*)malloc(m_saveBufferSize);
    blSingleton<blBufferManager>::Instance()->SanityCheck();
}

// 0030acf0
void ZFTaskManager::CleanUp()
{
    TaskStorage_Free(&m_storage);
    m_storage.categories = nullptr;
    m_storage.taskPtrs = nullptr;
    m_storage.numTasks = 0;
    m_storage.timedEvents = nullptr;
    TaskManager_Destroy(m_pHandle);
    m_pHandle = nullptr;
    if (m_pSaveBuffer != nullptr)
        free(m_pSaveBuffer);
    m_pSaveBuffer = nullptr;
}

// 0030ad44: drops every task's persistent timer and adds all tasks again.
void ZFTaskManager::Reset()
{
    STaskManager* manager = static_cast<STaskManager*>(m_pHandle);
    for (u32 i = 0; i < manager->numTasks; i++)
        blSingleton<blTimer>::Instance()->ClearPersistentDelay(manager->tasks[i].name);
    TaskManager_Reset(m_pHandle);
    AddTasks((u32)-1);
}

// 0030adac
void ZFTaskManager::ResetTaskUI()
{
    blSingleton<TaskUIManager>::Instance()->Reset();
}

// 0030adc4: a render callback that draws nothing (no caller left).
static int L_AltRenderingBl2DCb(void*, bl2DScene*, void*, blMaterial*, const bl2DSceneFrame&, const blSprite&, f32,
    f32)
{
    return 0;
}

// 0030add8
void ZFTaskManager::Render()
{
    if (m_enabled != 0 && blSingleton<EpisodeManager>::Instance()->GetCurrentScene() != nullptr)
        TaskManager_Update(m_pHandle);
}

// 0030ae18: -1 adds every task, otherwise the tasks of one type.
void ZFTaskManager::AddTasks(u32 category)
{
    u32 i = 0;
    STaskSettings* settings;
    if (category == (u32)-1) {
        while ((settings = TaskStorage_GetTaskAtIndex(&m_storage, i)) != nullptr) {
            TaskManager_AddTask(m_pHandle, settings);
            i++;
        }
    } else {
        while ((settings = TaskStorage_GetTaskInCategory(&m_storage, category, i)) != nullptr) {
            TaskManager_AddTask(m_pHandle, settings);
            i++;
        }
    }
    TaskManager_Finalize(m_pHandle);
}

// 0030aea0
void ZFTaskManager::RestartTask(ETaskCategory category, u32 task)
{
    TaskManager_ResetTaskStatus(m_pHandle, task);
    StartTask(category, task);
}

// 0030aecc
void ZFTaskManager::ResetTask(ETaskCategory, u32 task)
{
    TaskManager_ResetTaskStatus(m_pHandle, task);
}

// 0030aee8: shows the task's bar.
void ZFTaskManager::StartTask(ETaskCategory, u32 task)
{
    STaskDefinition* definition = TaskManager_GetTaskDefinition(m_pHandle, task);
    if (definition != nullptr)
        blSingleton<TaskUIManager>::Instance()->Add(definition);
}

// 0030af24
void ZFTaskManager::CancelTask(ETaskCategory, u32 task)
{
    TaskManager_CancelTask(m_pHandle, task);
}

// 0030af40
void ZFTaskManager::HideTask(ETaskCategory, u32 task)
{
    blSingleton<TaskUIManager>::Instance()->Hide(task);
}

// 0030af60
void ZFTaskManager::ShowTask(ETaskCategory, u32 task)
{
    blSingleton<TaskUIManager>::Instance()->Show(task);
}

// 0030af80
void ZFTaskManager::KillTask(ETaskCategory, u32 task)
{
    blSingleton<TaskUIManager>::Instance()->Remove(task);
}

// 0030afa0
void ZFTaskManager::CompleteTask(u32 task)
{
    TaskManager_FinishTask(m_pHandle, task);
}

// 0030afbc
void ZFTaskManager::SetTaskAnchor(ETaskCategory, u32 task, u32 anchor)
{
    STaskDefinition* definition = TaskManager_GetTaskDefinition(m_pHandle, task);
    if (definition != nullptr)
        definition->icon = anchor;
}

// 0030aff0
STaskDefinition* ZFTaskManager::GetTaskDefinition(u32 task)
{
    return TaskManager_GetTaskDefinition(m_pHandle, task);
}

// 0030b010
int ZFTaskManager::TaskExists(u32 task)
{
    return TaskManager_GetTaskDefinition(m_pHandle, task) != nullptr;
}

// 0030b034: a new task with the source's settings under another name (the marker is unused).
void ZFTaskManager::CreateTaskCopy(u32 source, u32 task, u32)
{
    STaskDefinition* definition = TaskManager_GetTaskDefinition(m_pHandle, source);
    bool skip;
    if (definition == nullptr || TaskManager_GetTaskDefinition(m_pHandle, task) != nullptr)
        skip = true;
    else
        skip = false;
    if (skip)
        return;
    STaskSettings settings;
    BlMemCpy(&settings, definition, kTaskSettingsSize);
    settings.name = task;
    settings.questName = source;
    settings.icon = BlHash("ui_marker");
    // AddTask moves the step count from the energy cost slot again.
    settings.energyCost = settings.steps;
    TaskManager_AddTask(m_pHandle, &settings);
}

// 0030b134
void ZFTaskManager::CreateDynamicTask(STaskSettings* settings)
{
    TaskManager_AddTask(m_pHandle, settings);
}

// 0030b150
void ZFTaskManager::Finalize()
{
    TaskManager_Finalize(m_pHandle);
}

// 0030b164: a finished task pays out and tells the episode.
static void L_TaskEventCallback(TaskManagerEvent event, u32 task, u32, u32, const void* data, void*)
{
    if (event != kTaskEventFinished)
        return;
    STaskDefinition* definition = (STaskDefinition*)data;
    TaskManager_CollectTaskRewards(definition->pManager, task);
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    episodes->TaskCompleted(task, definition->type, blSingleton<EpisodeManager>::Instance()->GetCurrentLocationHash(),
        definition);
}

// 0030b1c0
void ZFTaskManager::ShelfTaskState()
{
    if (TaskManager_CreateSerializeOutData(m_pHandle, m_pSaveBuffer) != 0)
        return;
    u32 size = TaskManager_CalcSerializeDataSize(m_pHandle);
    if (m_pShelf == nullptr)
        m_pShelf = BlMutableBuffer_Create(size, nullptr);
    else
        BlMutableBuffer_Clear(m_pShelf);
    if (m_pShelf != nullptr)
        BlMutableBuffer_AppendData(m_pShelf, m_pSaveBuffer, size);
}

// 0030b250
void ZFTaskManager::LoadShelvedTaskState()
{
    if (m_pShelf == nullptr)
        return;
    Reset();
    if (BlMutableBuffer_GetSize(m_pShelf) > 4)
        TaskManager_SerializeInTaskDefinitions(m_pHandle, (u8*)BlMutableBuffer_GetData(m_pShelf));
    BlMutableBuffer_Clear(m_pShelf);
    BlMutableBuffer_Destroy(m_pShelf);
    m_pShelf = nullptr;
}

// 0030b2b4
void ZFTaskManager::SaveTasksState()
{
    u32 size = TaskManager_CalcSerializeDataSize(m_pHandle);
    if (TaskManager_CreateSerializeOutData(m_pHandle, m_pSaveBuffer) != 0)
        return;
    blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(s_taskSerializationTag, 1, size, m_pSaveBuffer);
    if (m_pShelf != nullptr) {
        u32 shelfSize = BlMutableBuffer_GetSize(m_pShelf);
        blSingleton<blSerializationManager>::Instance()->AddLastMinuteData(s_taskShelfSerializationTag, 1, shelfSize,
            (const u8*)BlMutableBuffer_GetData(m_pShelf));
    }
}

// 0030b354
void ZFTaskManager::LoadTasksState(int shelved)
{
    u32 size = blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(s_taskSerializationTag);
    void* data = malloc(size);
    if (blSingleton<blSerializationManager>::Instance()->GetLastMinuteData(s_taskSerializationTag, 1, data, this,
            &ZFTaskManager::OnVersionConflict) == 0 &&
        data != nullptr)
        free(data);
    if (m_pShelf == nullptr &&
        blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(s_taskShelfSerializationTag) != 0) {
        u32 shelfSize =
            blSingleton<blSerializationManager>::Instance()->GetLastMinuteDataSize(s_taskShelfSerializationTag);
        m_pShelf = BlMutableBuffer_Create(shelfSize, nullptr);
        void* shelf = malloc(shelfSize);
        blSingleton<blSerializationManager>::Instance()->GetLastMinuteData(s_taskShelfSerializationTag, 1, shelf, this,
            &ZFTaskManager::OnVersionConflict);
        BlMutableBuffer_AppendData(m_pShelf, (const u8*)shelf, shelfSize);
        if (shelf != nullptr)
            free(shelf);
    }
    if (shelved == 0) {
        // a failed read frees the buffer above and still reads it here, as in the original.
        if (size != 0) {
            TaskManager_SerializeInTaskDefinitions(m_pHandle, (u8*)data);
            if (data != nullptr)
                free(data);
        }
    } else {
        LoadShelvedTaskState();
    }
}

// 0030b504
void ZFTaskManager::OnVersionConflict(blEvent*)
{
}

static void L_Unused() __attribute__((unused));
static void L_Unused()
{
    (void)L_AltRenderingBl2DCb;
}
