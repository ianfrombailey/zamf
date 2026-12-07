// the task manager (task_manager.cpp): the plain-function task store under ZFTaskManager. tasks move between
// status pools (available, active, delayed, to collect) and report changes through registered callbacks.
#pragma once

#include "bl.h"
#include "bl_pool.h"
#include "zf_taskmanager.h"

class DPlayer;

enum TaskManagerEvent {
    kTaskEventFinished = 0,
    kTaskEventStep = 1,
    kTaskEventAvailable = 2,
    kTaskEventHidden = 3,
    kTaskEventActive = 4,
    kTaskEventSubtasksEnded = 5,
    kTaskEventCollect = 6,
    kTaskEventKilled = 7,
    kTaskEventSubtaskFinished = 8,
    kTaskEventTimed = 10,
    kTaskEventChanged = 11,
    kTaskEventRefresh = 12,
};

typedef void (*TaskManagerCallback)(TaskManagerEvent event, u32 task, u32 unknown1, u32 unknown2, const void* data,
    void* context);

// ARM size 0x60.
struct STaskManager {
    STaskDefinition* tasks;           // 0x00
    u32 numTasks;                     // 0x04
    u32 buckets;                      // 0x08: the lookup table's width (tasks / 2)
    u32 rows;                         // 0x0c
    u32** lookup;                     // 0x10: rows of (name, index) pairs
    DPlayer* pPlayer;                 // 0x14
    u32 level;                        // 0x18
    STaskDefinition* pActiveRoot;     // 0x1c
    TaskManagerCallback callbacks[4]; // 0x20: null ends the list
    void* callbackData[4];            // 0x30
    blPool<u32, 64>* pActive;         // 0x40
    blPool<u32, 1024>* pAvailable;    // 0x44
    blPool<u32, 1024>* pQueued;       // 0x48
    blPool<u32, 1024>* pDelayed;      // 0x4c
    blPool<u32, 64>* pCollect;        // 0x50
    int finalized;                    // 0x54
    f64 now;                          // 0x58
};

STaskDefinition* TaskManager_GetTaskDefinition(void* handle, u32 task);
void* TaskManager_Create(u32 maxTasks, DPlayer* player);
void TaskManager_Destroy(void* handle);
void TaskManager_KillAllTasks(void* handle);
void TaskManager_Reset(void* handle);
void TaskManager_AddTask(void* handle, STaskSettings* settings);
void TaskManager_MakeTaskSubtask(void* handle, u32 parent, u32 task);
void TaskManager_OnFinishPresentTaskWithDelay(void* handle, u32 after, u32 task, f32 seconds);
void TaskManager_MakeTaskDependant(void* handle, u32 parent, u32 task);
void TaskManager_MakeTaskBlocker(void* handle, u32 parent, u32 task);
void TaskManager_CancelTask(void* handle, u32 task);
STaskDefinition* TaskManager_GetActiveRootTask(void* handle);
bool TaskManager_AbortActiveTasks(void* handle);
void TaskManager_FinishTask(void* handle, u32 task);
int TaskManager_GetSkipCost(void* handle, STaskDefinition* task);
int TaskManager_SkipTask(void* handle, u32 task);
void TaskManager_CollectTaskRewards(void* handle, u32 task);
void TaskManager_RefreshTaskStatus(void* handle);
void TaskManager_GetPartialRewards(void* handle, u32 task, u32* cash, u32* xp);
int TaskManager_StartTask(void* handle, u32 task);
void TaskManager_Finalize(void* handle);
void TaskManager_Update(void* handle);
void TaskManager_RegisterCallback(void* handle, TaskManagerCallback callback, void* context);
bool TaskManager_TaskIsAvailable(void* handle, u32 task);
void TaskManager_ResetTaskStatus(void* handle, u32 task);
void TaskManager_LevelChanged(void* handle);
u32 TaskManager_CalcSerializeDataSize(void* handle);
int TaskManager_CreateSerializeOutData(void* handle, u8* data);
int TaskManager_SerializeInTaskDefinitions(void* handle, u8* data);
