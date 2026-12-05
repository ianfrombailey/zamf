// the task manager: the plain-function task store under ZFTaskManager.
#include "task_manager.h"
#include "Decomp.h"
#include "bl_func.h"
#include "decorator_player.h"

#include <cstdlib>
#include <cstring>

// the serialized state of one task. ARM size 0x58.
struct STaskSaveRecord {
    u32 unknown0;  // 0x00
    u32 name;      // 0x04
    u32 source;    // 0x08: the task this one was copied from
    u32 flags;     // 0x0c: 1 active root, 2 active, 4 available, 8 queued, 0x10 delayed, 0x20 to collect,
                   // 0x40 forced, 0x80 finished
    u32 child;     // 0x10: -1 for none
    u32 parent;    // 0x14: -1 for none
    u32 unknown18; // 0x18
    u8 state[0x40]; // 0x1c: the task from subtasksDone (0x5e0)
};

static STaskManager* L_Manager(void* handle)
{
    return static_cast<STaskManager*>(handle);
}

// 0028ebf0: the player's level is outside the task's range.
static int L_IsLevelLocked(DPlayer* player, STaskDefinition* task)
{
    if (task->minLevel > (u32)player->GetAttributeValue(ICharacter::kAttributeLevel) ||
        (task->maxLevel < (u32)player->GetAttributeValue(ICharacter::kAttributeLevel) && task->maxLevel != 0))
        return 1;
    return 0;
}

// 0028ec48: the lookup table keeps (name, index) pairs in the bucket name % buckets of each row.
static STaskDefinition* L_FindTask(STaskManager* manager, u32 name)
{
    u32 bucket = name % manager->buckets;
    for (u32 row = 0; row < manager->rows; row++) {
        if (manager->lookup[row][bucket * 2] == name)
            return &manager->tasks[manager->lookup[row][bucket * 2 + 1]];
    }
    return nullptr;
}

// 0028ecc8
STaskDefinition* TaskManager_GetTaskDefinition(void* handle, u32 task)
{
    return L_FindTask(L_Manager(handle), task);
}

// 0028ece4
void* TaskManager_Create(u32 maxTasks, DPlayer* player)
{
    STaskManager* manager = (STaskManager*)malloc(sizeof(STaskManager));
    if (manager == nullptr)
        return nullptr;
    manager->tasks = (STaskDefinition*)malloc(maxTasks * sizeof(STaskDefinition));
    if (manager->tasks == nullptr) {
        if (manager != nullptr)
            free(manager);
        return nullptr;
    }
    manager->pActiveRoot = nullptr;
    manager->pPlayer = player;
    for (u32 i = 0; i < 4; i++) {
        manager->callbackData[i] = nullptr;
        manager->callbacks[i] = nullptr;
    }
    manager->buckets = maxTasks >> 1;
    manager->rows = maxTasks / manager->buckets * 3;
    manager->finalized = 0;
    manager->lookup = (u32**)malloc(manager->rows * sizeof(u32*));
    for (u32 row = 0; row < manager->rows; row++) {
        manager->lookup[row] = (u32*)malloc(manager->buckets * 8);
        for (u32 i = 0; i < manager->buckets; i++) {
            manager->lookup[row][i * 2] = (u32)-1;
            manager->lookup[row][i * 2 + 1] = (u32)-1;
        }
    }
    manager->pActive = new blPool<u32, 64>();
    manager->pAvailable = new blPool<u32, 1024>();
    manager->pQueued = new blPool<u32, 1024>();
    manager->pDelayed = new blPool<u32, 1024>();
    manager->pCollect = new blPool<u32, 64>();
    manager->level = player->GetAttributeValue(ICharacter::kAttributeLevel);
    TaskManager_Reset(manager);
    return manager;
}

// 0028ef04
void TaskManager_Destroy(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    if (manager == nullptr)
        return;
    manager->pActive->ReleaseAll();
    delete manager->pActive;
    manager->pActive = nullptr;
    manager->pAvailable->ReleaseAll();
    delete manager->pAvailable;
    manager->pAvailable = nullptr;
    manager->pQueued->ReleaseAll();
    delete manager->pQueued;
    manager->pQueued = nullptr;
    manager->pDelayed->ReleaseAll();
    delete manager->pDelayed;
    manager->pDelayed = nullptr;
    manager->pCollect->ReleaseAll();
    delete manager->pCollect;
    manager->pCollect = nullptr;
    for (u32 row = 0; row < manager->rows; row++) {
        if (manager->lookup[row] != nullptr)
            free(manager->lookup[row]);
    }
    if (manager->lookup != nullptr)
        free(manager->lookup);
    if (manager->tasks != nullptr)
        free(manager->tasks);
    if (manager != nullptr)
        free(manager);
}

// 0028f044
static void L_ResetLookup(STaskManager* manager)
{
    for (u32 row = 0; row < manager->rows; row++) {
        if (manager->lookup[row] != nullptr)
            free(manager->lookup[row]);
        manager->lookup[row] = (u32*)malloc(manager->buckets * 8);
        for (u32 i = 0; i < manager->buckets; i++) {
            manager->lookup[row][i * 2] = (u32)-1;
            manager->lookup[row][i * 2 + 1] = (u32)-1;
        }
    }
}

static void L_ClearStatus(STaskManager* manager, STaskDefinition* task);
static void L_Unqueue(STaskManager* manager, STaskDefinition* task);
static void L_RaiseEvent(STaskManager* manager, TaskManagerEvent event, u32 task, u32 unknown1, u32 unknown2,
    const void* data);

// 0028f0f8
void TaskManager_KillAllTasks(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    for (u32 i = 0; i < manager->numTasks; i++) {
        L_ClearStatus(manager, &manager->tasks[i]);
        L_Unqueue(manager, &manager->tasks[i]);
        L_RaiseEvent(manager, kTaskEventKilled, manager->tasks[i].name, 0, 0, nullptr);
    }
    manager->pActive->ReleaseAll();
    manager->pAvailable->ReleaseAll();
    manager->pQueued->ReleaseAll();
    manager->pDelayed->ReleaseAll();
    manager->pCollect->ReleaseAll();
}

// 0028f1ac
void TaskManager_Reset(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    manager->finalized = 0;
    manager->pActiveRoot = nullptr;
    manager->pActive->ReleaseAll();
    manager->pAvailable->ReleaseAll();
    manager->pDelayed->ReleaseAll();
    manager->pQueued->ReleaseAll();
    manager->pCollect->ReleaseAll();
    manager->numTasks = 0;
    manager->level = manager->pPlayer->GetAttributeValue(ICharacter::kAttributeLevel);
    manager->now = BlSecondsSinceReferenceDate(0);
    L_ResetLookup(manager);
}

// 0028f234: puts the name in the first free row of its bucket.
static bool L_AddLookup(STaskManager* manager, u32 name, u32 index)
{
    u32 bucket = name % manager->buckets;
    u32 row = 0;
    while (row < manager->rows && manager->lookup[row][bucket * 2] != (u32)-1)
        row++;
    bool added = row < manager->rows;
    if (added) {
        manager->lookup[row][bucket * 2] = name;
        manager->lookup[row][bucket * 2 + 1] = index;
        // a hash the original takes and drops.
        BlHash("tv_sitcom_good_everything_wrapped_up");
    }
    return added;
}

// 0028f2f8: takes the task out of its status pool.
static void L_ClearStatus(STaskManager* manager, STaskDefinition* task)
{
    if (task->status == 2) {
        manager->pActive->Release(task->pStatusUnit);
        task->pStatusUnit = nullptr;
    } else if (task->status == 1) {
        manager->pAvailable->Release(task->pStatusUnit);
        task->pStatusUnit = nullptr;
    } else if (task->status == 3) {
        manager->pDelayed->Release(task->pStatusUnit);
        task->pStatusUnit = nullptr;
    } else if (task->status == 4) {
        manager->pCollect->Release(task->pStatusUnit);
        task->pStatusUnit = nullptr;
    }
    task->status = 0;
}

// 0028f3ac
static void L_RaiseEvent(STaskManager* manager, TaskManagerEvent event, u32 task, u32 unknown1, u32 unknown2,
    const void* data)
{
    for (u32 i = 0; manager->callbacks[i] != nullptr; i++)
        manager->callbacks[i](event, task, unknown1, unknown2, data, manager->callbackData[i]);
}

static int L_IsInChain(STaskDefinition* chain, u32 name);

// 0028f400: drops available tasks that are neither in the active chain nor forced.
static void L_PruneAvailable(STaskManager* manager)
{
    bool removed = true;
    while (removed) {
        u32* unit = nullptr;
        if (!manager->pAvailable->IterationHasNext(nullptr))
            return;
        STaskDefinition* task = nullptr;
        while (true) {
            if (!manager->pAvailable->IterationHasNext(unit))
                goto next;
            removed = false;
            unit = manager->pAvailable->IterationNext(unit);
            task = L_FindTask(manager, *unit);
            bool drop;
            if (L_IsInChain(manager->pActiveRoot, *unit) == 0 && task->forced == 0)
                drop = true;
            else
                drop = false;
            if (drop)
                break;
        }
        L_ClearStatus(manager, task);
        L_RaiseEvent(manager, kTaskEventHidden, task->name, 0, 0, nullptr);
        removed = true;
    next:;
    }
}

// 0028f4dc
static void L_Unqueue(STaskManager* manager, STaskDefinition* task)
{
    if (task->pQueuedUnit != nullptr) {
        manager->pQueued->Release(task->pQueuedUnit);
        task->pQueuedUnit = nullptr;
    }
}

// 0028f514
static void L_Queue(STaskManager* manager, STaskDefinition* task)
{
    if (task->pQueuedUnit == nullptr) {
        task->pQueuedUnit = manager->pQueued->Reserve();
        *task->pQueuedUnit = task->name;
    }
}

// 0028f554
static void L_SetActive(STaskManager* manager, STaskDefinition* task)
{
    if (task->status == 2)
        return;
    if (task->status != 0)
        L_ClearStatus(manager, task);
    task->pStatusUnit = manager->pActive->Reserve();
    *task->pStatusUnit = task->name;
    task->status = 2;
    if (manager->finalized != 0)
        L_RaiseEvent(manager, kTaskEventActive, task->name, 0, 0, nullptr);
}

// 0028f5d8
static void L_SetCollect(STaskManager* manager, STaskDefinition* task)
{
    if (task->status == 4)
        return;
    if (task->status != 0)
        L_ClearStatus(manager, task);
    task->pStatusUnit = manager->pCollect->Reserve();
    *task->pStatusUnit = task->name;
    task->status = 4;
}

// 0028f638
static int L_IsAvailable(STaskManager* manager, STaskDefinition* task)
{
    u32* unit = nullptr;
    do {
        if (!manager->pAvailable->IterationHasNext(unit))
            return 0;
        unit = manager->pAvailable->IterationNext(unit);
    } while (*unit != task->name);
    return 1;
}

// 0028f68c: the original also tests the callback list's address against null.
static void L_SetAvailable(STaskManager* manager, STaskDefinition* task)
{
    if (task->status == 1)
        return;
    if (task->status != 0)
        L_ClearStatus(manager, task);
    task->pStatusUnit = manager->pAvailable->Reserve();
    *task->pStatusUnit = task->name;
    task->status = 1;
    if (manager->finalized != 0)
        L_RaiseEvent(manager, kTaskEventAvailable, task->name, 0, 0, task);
}

// 0028f718
static void L_SetDelayed(STaskManager* manager, STaskDefinition* task, f32 seconds, int setTime)
{
    if (task->status == 3)
        return;
    if (task->status != 0)
        L_ClearStatus(manager, task);
    if (setTime != 0)
        task->delayEnd = manager->now + (f64)seconds;
    task->pStatusUnit = manager->pDelayed->Reserve();
    *task->pStatusUnit = task->name;
    task->status = 3;
    if (manager->finalized != 0)
        L_RaiseEvent(manager, kTaskEventHidden, task->name, 0, 0, nullptr);
}

// 0028f7d8
static void L_ResetTaskState(STaskManager*, STaskDefinition* task)
{
    task->forced = 0;
    task->startTime = 0;
    task->pChild = nullptr;
    task->pParent = nullptr;
    task->pQueuedUnit = nullptr;
    task->timesCompleted = 0;
    task->delayEnd = 0;
    task->nextSpawn = 0;
    task->finished = 0;
    task->status = 0;
    task->savedStatus = 0;
    task->accumCash = 0;
    task->accumXP = 0;
    task->unknown85C = 0;
    task->progress = 0;
    task->levelLocked = 0;
    task->depsLocked = 0;
    task->pStatusUnit = nullptr;
    task->pQueuedUnit = nullptr;
}

// 0028f8d8
void TaskManager_AddTask(void* handle, STaskSettings* settings)
{
    STaskManager* manager = L_Manager(handle);
    if (L_FindTask(manager, settings->name) != nullptr)
        return;
    STaskDefinition* task = &manager->tasks[manager->numTasks];
    BlMemZero(task, sizeof(STaskDefinition));
    task->pManager = manager;
    task->numPresentDelays = 0;
    memcpy(task, settings, kTaskSettingsSize);
    task->available = 1;
    // the settings' energy cost slot holds the step count; each step costs one energy.
    task->steps = task->energyCost;
    task->energyCost = 1;
    task->numDependents = 0;
    L_AddLookup(manager, settings->name, manager->numTasks);
    task->numSubtasks = 0;
    if (task->category == 3)
        task->duration = 0.5f;
    task->sequential = 2;
    manager->numTasks++;
    task->numSubtasks = 0;
    L_ResetTaskState(manager, task);
}

// 0028f9d8
void TaskManager_MakeTaskSubtask(void* handle, u32 parent, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* child = L_FindTask(manager, task);
    STaskDefinition* owner = L_FindTask(manager, parent);
    if (child == nullptr || owner == nullptr)
        return;
    owner->sequential = 0;
    SSubTaskDesc& desc = owner->subtasks[owner->numSubtasks];
    desc.name = child->name;
    desc.done = 0;
    owner->numSubtasks++;
}

// 0028fa64
void TaskManager_OnFinishPresentTaskWithDelay(void* handle, u32 after, u32 task, f32 seconds)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* shown = L_FindTask(manager, task);
    STaskDefinition* owner = L_FindTask(manager, after);
    if (shown == nullptr || owner == nullptr)
        return;
    SPresentDelay& delay = owner->presentDelays[owner->numPresentDelays];
    delay.task = shown->name;
    delay.seconds = (u32)seconds;
    owner->numPresentDelays++;
}

// 0028faec
void TaskManager_MakeTaskDependant(void* handle, u32 parent, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* child = L_FindTask(manager, task);
    STaskDefinition* owner = L_FindTask(manager, parent);
    if (child == nullptr || owner == nullptr)
        return;
    owner->sequential = 1;
    SSubTaskDesc& desc = owner->subtasks[owner->numSubtasks];
    desc.name = child->name;
    desc.done = 0;
    child->available = 0;
    owner->numSubtasks++;
}

// 0028fb80
void TaskManager_MakeTaskBlocker(void*, u32, u32)
{
}

// 0028fb8c
static void L_EndSubtasks(STaskManager* manager, STaskDefinition* task)
{
    for (u32 i = 0; i < task->numSubtasks; i++) {
        STaskDefinition* sub = L_FindTask(manager, task->subtasks[i].name);
        sub->forced = 0;
        L_ClearStatus(manager, sub);
    }
    if (manager->finalized != 0) {
        L_RaiseEvent(manager, kTaskEventSubtasksEnded, task->name, 0, 0, nullptr);
        L_RaiseEvent(manager, kTaskEventChanged, task->name, 0, 0, task);
    }
}

static void L_Detach(STaskManager* manager, STaskDefinition* task);
static void L_EndChain(STaskManager* manager, STaskDefinition* task);
static void L_ResetSubtaskState(STaskManager* manager, STaskDefinition* task);
static void L_Refresh(STaskManager* manager);

// 0028fc38
void TaskManager_CancelTask(void* handle, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* definition = L_FindTask(manager, task);
    L_SetAvailable(manager, definition);
    L_Detach(manager, definition);
    L_EndChain(manager, definition);
    L_ResetSubtaskState(manager, definition);
    L_Refresh(manager);
}

// 0028fc90
static void L_CollectAll(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    bool collected = true;
    while (collected && manager->pCollect->IterationHasNext(nullptr)) {
        collected = false;
        if (manager->pCollect->IterationHasNext(nullptr)) {
            TaskManager_CollectTaskRewards(handle, *manager->pCollect->IterationNext(nullptr));
            collected = true;
        }
    }
}

// 0028fd18
STaskDefinition* TaskManager_GetActiveRootTask(void* handle)
{
    return L_Manager(handle)->pActiveRoot;
}

// 0028fd2c
bool TaskManager_AbortActiveTasks(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    L_CollectAll(handle);
    bool active = manager->pActiveRoot != nullptr;
    if (active)
        TaskManager_CancelTask(handle, manager->pActiveRoot->name);
    return active;
}

// 0028fd64
static void L_Detach(STaskManager* manager, STaskDefinition* task)
{
    if (task->pParent == nullptr)
        manager->pActiveRoot = nullptr;
    else
        task->pParent->pChild = nullptr;
}

// 0028fd94
static void L_ClearSubtasks(STaskManager* manager, STaskDefinition* task)
{
    for (u32 i = 0; i < task->numSubtasks; i++) {
        STaskDefinition* sub = L_FindTask(manager, task->subtasks[i].name);
        L_ClearSubtasks(manager, sub);
        L_ClearStatus(manager, sub);
        if (manager->finalized != 0)
            L_RaiseEvent(manager, kTaskEventHidden, sub->name, 0, 0, nullptr);
    }
}

// 0028fe28
static void L_RaiseRefresh(STaskManager* manager, STaskDefinition* task)
{
    L_RaiseEvent(manager, kTaskEventRefresh, task->name, 0, 0, nullptr);
    for (u32 i = 0; i < task->numSubtasks; i++)
        L_RaiseRefresh(manager, L_FindTask(manager, task->subtasks[i].name));
}

// 0028fe9c: a finished subtask adds its rewards to its parent and marks itself done there.
static void L_AddToParent(STaskManager* manager, STaskDefinition* task)
{
    STaskDefinition* parent = task->pParent;
    parent->partialXP += task->xpMax + task->partialXP;
    parent->partialCash += task->cashMax + task->partialCash;
    parent->partialEnergy = parent->partialEnergy + ((f32)task->energyMax + task->partialEnergy);
    L_RaiseRefresh(manager, manager->pActiveRoot);
    u32 i = 0;
    while (true) {
        if (i >= task->pParent->numSubtasks)
            return;
        if (task->pParent->subtasks[i].name == task->name)
            break;
        i++;
    }
    task->pParent->subtasks[i].done = 1;
    task->pParent->subtasksDone++;
}

static void L_UpdateTaskState(STaskManager* manager, STaskDefinition* task);

// 0028ffd4
static void L_CheckTaskDeps(STaskManager* manager, STaskDefinition* task)
{
    int locked = 0;
    for (u32 i = 0; i < task->numDeps; i++) {
        if (task->depTasks[i]->timesCompleted == 0)
            locked = 1;
    }
    int old = task->depsLocked;
    task->depsLocked = locked;
    if (old != locked)
        L_UpdateTaskState(manager, task);
}

// 00290064
static void L_CheckDependents(STaskManager* manager, STaskDefinition* task)
{
    for (u32 i = 0; i < task->numDependents; i++)
        L_CheckTaskDeps(manager, task->dependents[i]);
}

static void L_RefreshChain(STaskManager* manager);
static void L_OnTaskFinished(STaskManager* manager, STaskDefinition* task);

// 002900b8: one step done; the last one finishes the task.
static void L_StepTask(STaskManager* manager, STaskDefinition* task)
{
    task->progress++;
    L_RaiseEvent(manager, kTaskEventStep, task->name, 0, 0, task);
    L_Detach(manager, task);
    L_EndChain(manager, task);
    if (manager->pActiveRoot != nullptr)
        L_RefreshChain(manager);
    if (task->progress < (u32)task->steps) {
        L_ClearStatus(manager, task);
        L_Refresh(manager);
        return;
    }
    L_SetCollect(manager, task);
    L_Unqueue(manager, task);
    task->timesCompleted++;
    task->finished = 1;
    task->nextSpawn = BlSecondsSinceReferenceDate(0) + (f64)task->respawnSeconds;
    L_OnTaskFinished(manager, task);
    if (task->pParent != nullptr)
        L_AddToParent(manager, task);
    L_RaiseEvent(manager, kTaskEventFinished, task->name, 0, 0, task);
    L_RaiseEvent(manager, kTaskEventChanged, task->name, 0, 0, task);
    if (task->pParent != nullptr)
        L_RaiseEvent(manager, kTaskEventSubtaskFinished, task->pParent->name, task->name,
            manager->pActiveRoot->name, nullptr);
    task->forced = 0;
}

static void L_PresentDelayed(STaskManager* manager, STaskDefinition* task);

// 00290244: a category 1 task finishes at once.
static void L_FinishInstant(STaskManager* manager, STaskDefinition* task)
{
    task->timesCompleted++;
    task->finished = 1;
    L_OnTaskFinished(manager, task);
    L_PresentDelayed(manager, task);
    L_RaiseEvent(manager, kTaskEventFinished, task->name, 0, 0, task);
    if (task->pParent != nullptr)
        L_RaiseEvent(manager, kTaskEventSubtaskFinished, task->pParent->name, task->name, 0, nullptr);
    L_Unqueue(manager, task);
    L_ClearStatus(manager, task);
    L_RaiseEvent(manager, kTaskEventHidden, task->name, 0, 0, nullptr);
    task->forced = 0;
}

// 00290308
void TaskManager_FinishTask(void* handle, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* definition = L_FindTask(manager, task);
    if (definition == nullptr) {
        BlDebug_PushError((blErrorCode)1, __FILE__, __LINE__, false);
        return;
    }
    if (definition->category == 1)
        L_FinishInstant(manager, definition);
    else
        L_StepTask(manager, definition);
    L_Refresh(manager);
}

// 00290378: the skip cost of the task and its unfinished subtasks.
int TaskManager_GetSkipCost(void* handle, STaskDefinition* task)
{
    STaskManager* manager = L_Manager(handle);
    int cost = 0;
    for (u32 i = 0; i < task->numSubtasks; i++)
        cost += TaskManager_GetSkipCost(handle, L_FindTask(manager, task->subtasks[i].name));
    if (task->finished == 0)
        cost = task->skipCost + cost;
    return cost;
}

// 00290404: finishes the task and all its subtasks (no caller left in the binary).
static void L_SkipTree(STaskManager* manager, STaskDefinition* task)
{
    for (u32 i = 0; i < task->numSubtasks; i++) {
        STaskDefinition* sub = L_FindTask(manager, task->subtasks[i].name);
        sub->pParent = task;
        L_SkipTree(manager, sub);
    }
    L_StepTask(manager, task);
}

// 0029047c: skipping is switched off.
int TaskManager_SkipTask(void*, u32)
{
    return 0;
}

// 0029048c
static int L_IsInChain(STaskDefinition* chain, u32 name)
{
    if (chain == nullptr)
        return 0;
    if (chain->name == name)
        return 1;
    return L_IsInChain(chain->pChild, name);
}

// 002904c8
static void L_EndChain(STaskManager* manager, STaskDefinition* task)
{
    if (task->pChild != nullptr)
        L_EndChain(manager, task->pChild);
    L_EndSubtasks(manager, task);
    task->pChild = nullptr;
}

// 00290508: puts a collected task back as it was (delayed or available) and folds its subtasks' rewards in.
static void L_RestoreTask(STaskManager* manager, STaskDefinition* task, STaskDefinition*)
{
    if (task->forced != 0) {
        if (task->savedStatus == 3)
            L_SetDelayed(manager, task, (f32)(task->delayEnd - manager->now), 1);
        else if (task->savedStatus == 1)
            L_SetAvailable(manager, task);
    }
    task->partialXP = 0;
    task->partialCash = 0;
    task->partialEnergy = 0;
    task->partialEnergy = 0;
    task->progress = 0;
    for (u32 i = 0; i < task->numSubtasks; i++) {
        STaskDefinition* sub = L_FindTask(manager, task->subtasks[i].name);
        task->subtasks[i].done = 0;
        L_RestoreTask(manager, sub, task);
        task->accumCash += sub->accumCash + sub->cashMax;
        task->accumXP += sub->accumXP + sub->xpMax;
        sub->accumCash = 0;
        sub->accumXP = 0;
        sub->unknown85C = 0;
    }
}

// 00290688
static void L_PresentDelayed(STaskManager* manager, STaskDefinition* task)
{
    for (u32 i = 0; i < task->numPresentDelays; i++) {
        STaskDefinition* shown = L_FindTask(manager, task->presentDelays[i].task);
        L_SetDelayed(manager, shown, (f32)task->presentDelays[i].seconds, 1);
    }
}

// 0029070c
void TaskManager_CollectTaskRewards(void* handle, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* definition = L_FindTask(manager, task);
    if (definition->pParent == nullptr) {
        if (manager->finalized != 0)
            L_RaiseEvent(manager, kTaskEventCollect, definition->name, 0, 0, definition);
        L_RestoreTask(manager, definition, nullptr);
    }
    L_ClearStatus(manager, definition);
    L_PresentDelayed(manager, definition);
    L_Refresh(manager);
}

// 00290794
static void L_OnTaskFinished(STaskManager* manager, STaskDefinition* task)
{
    L_CheckDependents(manager, task);
}

// 002907ac
static void L_MakeAvailable(STaskManager* manager, STaskDefinition* task)
{
    L_SetAvailable(manager, task);
}

// 002907c4: with no active chain, the first queued task and every other unlocked one become available.
static void L_RefreshQueued(STaskManager* manager)
{
    u32* unit = manager->pQueued->IterationNext(nullptr);
    if (unit == nullptr)
        return;
    L_MakeAvailable(manager, L_FindTask(manager, *unit));
    while (manager->pQueued->IterationHasNext(unit)) {
        unit = manager->pQueued->IterationNext(unit);
        STaskDefinition* task = L_FindTask(manager, *unit);
        if (L_IsLevelLocked(manager->pPlayer, task) == 0)
            L_MakeAvailable(manager, task);
    }
}

// 0029086c
void TaskManager_RefreshTaskStatus(void* handle)
{
    L_RefreshQueued(L_Manager(handle));
}

// 00290884
static void L_Refresh(STaskManager* manager)
{
    if (manager->pActiveRoot == nullptr)
        L_RefreshQueued(manager);
    else
        L_RefreshChain(manager);
}

// 002908a8: offers the subtasks of the deepest active task (all of them, or the next one in order).
static void L_RefreshChain(STaskManager* manager)
{
    STaskDefinition* task = manager->pActiveRoot;
    if (task == nullptr)
        return;
    for (; task->pChild != nullptr; task = task->pChild) {
    }
    if (task->sequential == 0) {
        for (u32 i = 0; i < task->numSubtasks; i++) {
            if (task->subtasks[i].done != 0)
                continue;
            STaskDefinition* sub = L_FindTask(manager, task->subtasks[i].name);
            if (L_IsLevelLocked(manager->pPlayer, sub) == 0)
                L_SetAvailable(manager, sub);
        }
    } else if (task->subtasksDone < task->numSubtasks) {
        STaskDefinition* sub = L_FindTask(manager, task->subtasks[task->subtasksDone].name);
        sub->forced = 1;
        if (L_IsLevelLocked(manager->pPlayer, sub) == 0)
            L_SetAvailable(manager, sub);
    }
}

// 002909e8: the started task joins the end of the active chain.
static void L_PushActive(STaskManager* manager, STaskDefinition* task)
{
    STaskDefinition* last = manager->pActiveRoot;
    if (last == nullptr) {
        manager->pActiveRoot = task;
    } else {
        for (; last->pChild != nullptr; last = last->pChild) {
        }
        task->pParent = last;
        last->pChild = task;
    }
    task->eventIndex = 0;
    L_ResetSubtaskState(manager, task);
    L_RefreshChain(manager);
    task->startTime = manager->now;
    L_SetActive(manager, task);
}

// 00290a78: hands out what is left of the task's partial rewards a bit at a time.
void TaskManager_GetPartialRewards(void* handle, u32 task, u32* cash, u32* xp)
{
    STaskDefinition* definition = TaskManager_GetTaskDefinition(handle, task);
    if (definition->partialCash <= 0 && definition->partialXP <= 0)
        return;
    if (definition->partialCash < definition->partialXP && definition->partialXP > 0) {
        definition->partialXP--;
        *xp = 1;
    } else if (definition->partialCash > 2) {
        *cash = 2;
        definition->partialCash -= 2;
    }
}

// 00290b10: the first step pays the cash and energy cost and sets the partial rewards. 0 when it started.
int TaskManager_StartTask(void* handle, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* definition = L_FindTask(manager, task);
    int result;
    if (definition->progress == 0) {
        manager->pPlayer->Spend(1, definition->marker);
        manager->pPlayer->Spend(2, definition->energyCost);
        result = 0;
        definition->partialXP = definition->xpMax;
        definition->partialCash = definition->cashMax;
        definition->partialEnergy = (f32)definition->energyMax;
    } else {
        result = manager->pPlayer->Spend(2, definition->energyCost);
    }
    if (result == 0) {
        L_PushActive(manager, definition);
        L_PruneAvailable(manager);
        if (definition->unknownE8 != 0)
            BlHash("");
    }
    return result;
}

// 00290c00: a sort compare nothing uses.
static int L_CompareTasks(const void* a, const void* b)
{
    return ((const u32*)a)[1] - ((const u32*)b)[1];
}

// 00290c18: hides a locked or delayed task; otherwise queues it and, with nothing active, offers it.
static void L_UpdateTaskState(STaskManager* manager, STaskDefinition* task)
{
    if (task->available == 0 || task->levelLocked != 0 || task->depsLocked != 0 || task->status == 3) {
        L_Unqueue(manager, task);
        L_ClearStatus(manager, task);
        L_RaiseEvent(manager, kTaskEventHidden, task->name, 0, 0, nullptr);
    } else {
        L_Queue(manager, task);
        if (manager->finalized != 0 && manager->pActiveRoot == nullptr) {
            L_RestoreTask(manager, task, nullptr);
            L_SetAvailable(manager, task);
            L_RaiseEvent(manager, kTaskEventAvailable, task->name, 0, 0, task);
        }
    }
}

// 00290ce8: follows the present-after links (at most 100 deep).
static STaskDefinition* L_FindPresentRoot(STaskManager* manager, STaskDefinition* task, u32 depth)
{
    if (depth > 100)
        return nullptr;
    STaskDefinition* after = L_FindTask(manager, task->presentAfter);
    if (after != nullptr)
        task = L_FindPresentRoot(manager, after, depth + 1);
    return task;
}

// 00290d34: once every task is added: level locks, present delays, dependency links, then the first offers.
void TaskManager_Finalize(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    u32* unit = nullptr;
    for (u32 i = 0; i < manager->numTasks; i++) {
        STaskDefinition* task = L_FindTask(manager, manager->tasks[i].name);
        task->levelLocked = L_IsLevelLocked(manager->pPlayer, task);
        bool after;
        if (task->presentAfter == 0 || task->presentAfter == (u32)BlHash(""))
            after = false;
        else
            after = true;
        if (after) {
            TaskManager_OnFinishPresentTaskWithDelay(handle, task->presentAfter, task->name, 1.0f);
            task->available = 0;
            STaskDefinition* root = L_FindPresentRoot(manager, task, 0);
            if (root != nullptr && root->name != task->name && task->respawnSeconds > 0.0f && root != nullptr)
                TaskManager_OnFinishPresentTaskWithDelay(handle, task->name, root->name, task->respawnSeconds);
        } else if (task->respawnSeconds > 0.0f) {
            TaskManager_OnFinishPresentTaskWithDelay(handle, task->name, task->name, task->respawnSeconds);
        }
    }
    for (u32 i = 0; i < manager->numTasks; i++) {
        STaskDefinition* task = L_FindTask(manager, manager->tasks[i].name);
        for (u32 k = 0; k < task->numDeps; k++) {
            task->depTasks[k] = TaskManager_GetTaskDefinition(handle, task->deps[k]);
            if (task->depTasks[k] == nullptr) {
                task->numDeps--;
            } else {
                STaskDefinition* dep = task->depTasks[k];
                dep->dependents[dep->numDependents] = task;
                task->depTasks[k]->numDependents++;
            }
        }
    }
    for (u32 i = 0; i < manager->numTasks; i++)
        L_CheckTaskDeps(manager, L_FindTask(manager, manager->tasks[i].name));
    for (u32 i = 0; i < manager->numTasks; i++) {
        STaskDefinition* task = L_FindTask(manager, manager->tasks[i].name);
        if (task->available != 0)
            L_UpdateTaskState(manager, task);
    }
    while (manager->pQueued->IterationHasNext(unit)) {
        unit = manager->pQueued->IterationNext(unit);
        L_RestoreTask(manager, L_FindTask(manager, *unit), nullptr);
    }
    L_Refresh(manager);
    manager->finalized = 1;
}

// 002910ac
static void L_RaiseTimedEvent(STaskManager* manager, STaskDefinition*, const STaskTimedEvent* event)
{
    L_RaiseEvent(manager, kTaskEventTimed, 0, 0, 0, event);
}

// 002910d8: timed tasks step when their time is up; delayed tasks come back when their delay ends.
void TaskManager_Update(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    if (manager->finalized == 0)
        return;
    manager->now = BlSecondsSinceReferenceDate(0);
    u32* unit = nullptr;
    if ((u32)manager->pPlayer->GetAttributeValue(ICharacter::kAttributeLevel) != manager->level)
        TaskManager_LevelChanged(handle);
    STaskDefinition* task;
    while (true) {
        if (!manager->pActive->IterationHasNext(unit))
            goto delayed;
        unit = manager->pActive->IterationNext(unit);
        task = L_FindTask(manager, *unit);
        if (task->category == 0 || (task->category == 3 && task->numSubtasks == 0)) {
            f32 done = (f32)((manager->now - task->startTime) / (f64)task->duration);
            while (true) {
                bool reached;
                if (task->eventIndex < task->numTimedEvents && task->timedEvents[task->eventIndex].time <= done)
                    reached = true;
                else
                    reached = false;
                if (!reached)
                    break;
                if (task->progress + 1 == (u32)task->steps)
                    L_RaiseTimedEvent(manager, task, &task->timedEvents[task->eventIndex]);
                task->eventIndex++;
            }
            if (done >= 1.0f) {
                L_StepTask(manager, task);
                goto delayed;
            }
        }
        if (task->numSubtasks != 0 && task->sequential == 1 && task->subtasksDone == task->numSubtasks)
            break;
    }
    L_StepTask(manager, task);
delayed:
    unit = nullptr;
    STaskDefinition* delayed;
    do {
        if (!manager->pDelayed->IterationHasNext(unit))
            return;
        unit = manager->pDelayed->IterationNext(unit);
        delayed = L_FindTask(manager, *unit);
    } while (!(manager->now > delayed->delayEnd) || manager->pActiveRoot != nullptr);
    L_ClearStatus(manager, delayed);
    delayed->available = 1;
    L_UpdateTaskState(manager, delayed);
}

// 00291384
void TaskManager_RegisterCallback(void* handle, TaskManagerCallback callback, void* context)
{
    STaskManager* manager = L_Manager(handle);
    u32 i = 0;
    while (manager->callbacks[i] != nullptr)
        i++;
    manager->callbacks[i] = callback;
    manager->callbackData[i] = context;
}

// 002913cc
bool TaskManager_TaskIsAvailable(void* handle, u32 task)
{
    STaskDefinition* definition = L_FindTask(L_Manager(handle), task);
    if (definition == nullptr)
        return false;
    return definition->status == 1;
}

// 00291408
static void L_ResetSubtaskState(STaskManager* manager, STaskDefinition* task)
{
    task->unknown614 = 0;
    task->finished = 0;
    task->subtasksDone = 0;
    for (u32 i = 0; i < task->numSubtasks; i++) {
        STaskDefinition* sub = L_FindTask(manager, task->subtasks[i].name);
        sub->savedStatus = sub->status;
        task->subtasks[i].done = 0;
        L_ResetSubtaskState(manager, sub);
    }
}

// 002914b8
void TaskManager_ResetTaskStatus(void* handle, u32 task)
{
    STaskManager* manager = L_Manager(handle);
    STaskDefinition* definition = L_FindTask(manager, task);
    if (definition == nullptr)
        return;
    definition->nextSpawn = 0;
    L_ClearStatus(manager, definition);
    L_Unqueue(manager, definition);
    L_UpdateTaskState(manager, definition);
}

// 00291520
void TaskManager_LevelChanged(void* handle)
{
    STaskManager* manager = L_Manager(handle);
    for (u32 i = 0; i < manager->numTasks; i++) {
        int old = manager->tasks[i].levelLocked;
        manager->tasks[i].levelLocked = L_IsLevelLocked(manager->pPlayer, &manager->tasks[i]);
        if (manager->tasks[i].levelLocked != old)
            L_UpdateTaskState(manager, &manager->tasks[i]);
    }
    manager->level = manager->pPlayer->GetAttributeValue(ICharacter::kAttributeLevel);
}

// 002915dc
u32 TaskManager_CalcSerializeDataSize(void* handle)
{
    return L_Manager(handle)->numTasks * sizeof(STaskSaveRecord) + 4;
}

static int L_PoolHas(blPool<u32, 64>* pool, u32 name)
{
    u32* unit = nullptr;
    do {
        if (!pool->IterationHasNext(unit))
            return 0;
        unit = pool->IterationNext(unit);
    } while (*unit != name);
    return 1;
}

static int L_PoolHas(blPool<u32, 1024>* pool, u32 name)
{
    u32* unit = nullptr;
    do {
        if (!pool->IterationHasNext(unit))
            return 0;
        unit = pool->IterationNext(unit);
    } while (*unit != name);
    return 1;
}

// 002915f4
int TaskManager_CreateSerializeOutData(void* handle, u8* data)
{
    STaskManager* manager = L_Manager(handle);
    *(u32*)data = manager->numTasks;
    STaskSaveRecord* records = (STaskSaveRecord*)(data + 4);
    for (u32 i = 0; i < manager->numTasks; i++) {
        STaskDefinition* task = &manager->tasks[i];
        STaskSaveRecord& record = records[i];
        memcpy(record.state, &task->subtasksDone, 0x40);
        record.name = task->name;
        record.source = task->questName;
        for (u32 k = 0; k < i; k++) {
        }
        record.flags = 0;
        record.child = (u32)-1;
        if (task->pChild != nullptr)
            record.child = task->pChild->name;
        record.parent = (u32)-1;
        if (task->pParent != nullptr)
            record.parent = task->pParent->name;
        if (manager->pActiveRoot != nullptr && manager->pActiveRoot->name == task->name)
            record.flags |= 1;
        if (task->forced != 0)
            record.flags |= 0x40;
        if (task->finished != 0)
            record.flags |= 0x80;
        if (L_PoolHas(manager->pActive, task->name))
            record.flags |= 2;
        if (L_PoolHas(manager->pAvailable, task->name))
            record.flags |= 4;
        if (L_PoolHas(manager->pQueued, task->name))
            record.flags |= 8;
        if (L_PoolHas(manager->pDelayed, task->name))
            record.flags |= 0x10;
        if (L_PoolHas(manager->pCollect, task->name))
            record.flags |= 0x20;
    }
    return 0;
}

// 00291968: a saved task that no longer exists is rebuilt from the task it was copied from.
int TaskManager_SerializeInTaskDefinitions(void* handle, u8* data)
{
    STaskManager* manager = L_Manager(handle);
    manager->level = manager->pPlayer->GetAttributeValue(ICharacter::kAttributeLevel);
    manager->pActiveRoot = nullptr;
    STaskSaveRecord* records = (STaskSaveRecord*)(data + 4);
    for (u32 i = 0; i < *(u32*)data; i++) {
        STaskSaveRecord& record = records[i];
        STaskDefinition* task = TaskManager_GetTaskDefinition(handle, record.name);
        if (task == nullptr) {
            STaskDefinition* source = TaskManager_GetTaskDefinition(handle, record.source);
            if (source == nullptr)
                continue;
            L_AddLookup(manager, record.name, manager->numTasks);
            manager->numTasks++;
            task = TaskManager_GetTaskDefinition(handle, record.name);
            BlMemCpy(task, source, sizeof(STaskDefinition));
            task->questName = record.source;
            task->status = 0;
            task->pStatusUnit = nullptr;
            task->pQueuedUnit = nullptr;
        }
        memcpy(&task->subtasksDone, record.state, 0x40);
        task->name = record.name;
        for (u32 k = 0; k < i; k++) {
        }
        task->pChild = nullptr;
        if (record.child != (u32)-1)
            task->pChild = L_FindTask(manager, record.child);
        task->pParent = nullptr;
        if (record.parent != (u32)-1)
            task->pParent = L_FindTask(manager, record.parent);
        if ((record.flags & 1) != 0)
            manager->pActiveRoot = task;
        task->forced = record.flags & 0x40;
        task->finished = record.flags & 0x80;
        L_ClearStatus(manager, task);
        L_Unqueue(manager, task);
        if ((record.flags & 2) != 0)
            L_SetActive(manager, task);
        if ((record.flags & 4) != 0)
            L_SetAvailable(manager, task);
        if ((record.flags & 8) != 0)
            L_Queue(manager, task);
        if ((record.flags & 0x10) != 0)
            L_SetDelayed(manager, task, 0.0f, 0);
        if ((record.flags & 0x20) != 0)
            L_SetCollect(manager, task);
    }
    return 0;
}

// keep the unused statics referenced (they are emitted in the original).
static void L_Unused() __attribute__((unused));
static void L_Unused()
{
    (void)L_IsAvailable;
    (void)L_SkipTree;
    (void)L_CompareTasks;
    (void)L_ClearSubtasks;
}
