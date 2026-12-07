// the task manager (object name not known). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bl_hashtable.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bl_staticbuffer.h"

// names not known.
enum ETaskCategory {
    kTaskCategory0,
};

class DPlayer;
class blSceneObject;

// a weighted list of items a task may drop. ARM size 0xac.
struct STaskLoot {
    u32 count;                      // 0x00
    blGuardedArray<u32, 20> items;  // 0x04
    blGuardedArray<u32, 20> weights; // 0x54: percent each, tried in order
    u32 amount;                     // 0xa4: 0 for no drop
    f32 chance;                     // 0xa8
};

struct STaskDefinition;
struct STaskManager;

// a subtask of a task. ARM size 0xc.
struct SSubTaskDesc {
    u32 name; // 0x0
    int done; // 0x4
    u32 unknown8; // 0x8
};

// shows a task some seconds after another finishes. ARM size 8.
struct SPresentDelay {
    u32 seconds; // 0x0
    u32 task;    // 0x4
};

// an event raised when a timed task passes the point. ARM size 0x10.
struct STaskTimedEvent {
    u32 unknown0; // 0x0
    u32 unknown4; // 0x4
    f32 time;     // 0x8: 0..1 of the duration
    u32 unknownC; // 0xc
};

// a task (scavenging, fortifying...) from the task tables. only the used members, with their arm offsets.
struct STaskDefinition {
    u32 category;           // 0x000
    u32 icon;               // 0x004: e.g. ui_marker
    u32 type;               // 0x008: e.g. kZAMF_TaskDeathLoot
    u32 name;               // 0x00c
    u32 questName;          // 0x010: completed in its place when set, and the event currency source
    char text[0x80];        // 0x014: localized
    f32 duration;           // 0x094: seconds for timed tasks
    f32 respawnSeconds;     // 0x098
    int cashMin;            // 0x09c
    int cashMax;            // 0x0a0
    f32 cashChance;         // 0x0a4
    int xpMin;              // 0x0a8
    int xpMax;              // 0x0ac
    f32 xpChance;           // 0x0b0
    int energyMin;          // 0x0b4
    int energyMax;          // 0x0b8
    f32 energyChance;       // 0x0bc
    u32 marker;             // 0x0c0: the script marker of a scripted task; StartTask spends it as cash
    u32 energyCost;         // 0x0c4: per step
    int steps;              // 0x0c8: taps to finish
    u32 skipCost;           // 0x0cc
    int available;          // 0x0d0: cleared for tasks that wait on another
    u32 minLevel;           // 0x0d4
    u32 maxLevel;           // 0x0d8: 0 for no limit
    u8 m_paddc[0xc];
    u32 unknownE8;          // 0x0e8
    u8 m_padec[0x8];
    u32 numTimedEvents;     // 0x0f4
    STaskTimedEvent* timedEvents; // 0x0f8: raised as the last step runs
    u32 presentAfter;       // 0x0fc: a task this one is shown after
    u32 numDeps;            // 0x100
    u32 deps[8];            // 0x104: names of tasks that must have finished
    u32 unknown124;         // 0x124
    blGuardedArray<STaskLoot, 7> loot; // 0x128
    // the settings end here (0x5dc); the rest is the task manager's.
    struct STaskManager* pManager; // 0x5dc
    u32 subtasksDone;       // 0x5e0: saved from here to 0x620
    u32 m_pad5e4;
    f64 delayEnd;           // 0x5e8
    int timesCompleted;     // 0x5f0: counts for the quests' looted objects
    u32 m_pad5f4;
    f64 startTime;          // 0x5f8
    f64 nextSpawn;          // 0x600: seconds since the reference date
    int partialCash;        // 0x608
    int partialXP;          // 0x60c
    f32 partialEnergy;      // 0x610
    u32 unknown614;         // 0x614
    u32 progress;           // 0x618: steps done
    u32 eventIndex;         // 0x61c
    int levelLocked;        // 0x620
    int depsLocked;         // 0x624
    int forced;             // 0x628: started by its parent in order
    int sequential;         // 0x62c: 1 subtasks run in order, 0 together, 2 none
    blGuardedArray<SSubTaskDesc, 32> subtasks; // 0x630
    u32 numSubtasks;        // 0x7b0
    blGuardedArray<SPresentDelay, 16> presentDelays; // 0x7b4
    u32 numPresentDelays;   // 0x834
    STaskDefinition* pChild;  // 0x838: the running subtask
    STaskDefinition* pParent; // 0x83c
    int finished;           // 0x840
    u32 status;             // 0x844: 0 none, 1 available, 2 active, 3 delayed, 4 to collect
    u32 savedStatus;        // 0x848
    u32* pStatusUnit;       // 0x84c: this task's unit in the status pool
    u32* pQueuedUnit;       // 0x850
    int accumXP;            // 0x854
    int accumCash;          // 0x858
    u32 unknown85C;         // 0x85c
    blGuardedArray<STaskDefinition*, 8> depTasks; // 0x860
    u32 numDependents;      // 0x880
    blGuardedArray<STaskDefinition*, 16> dependents; // 0x884
    u32 unknown8C4;         // 0x8c4
};// CreateDynamicTask takes the definition as settings (the original zeroes 0x5dc bytes of it).
using STaskSettings = STaskDefinition;

CHECK_OFFSET(STaskDefinition, loot, 0x128);
CHECK_OFFSET(STaskDefinition, steps, 0x0c8);
CHECK_OFFSET(STaskDefinition, progress, 0x618);
CHECK_OFFSET(STaskDefinition, pManager, 0x5dc);
// the settings part on this host (0x5dc on ARM).
static const size_t kTaskSettingsSize = offsetof(STaskDefinition, pManager);
CHECK_OFFSET(STaskDefinition, subtasks, 0x630);
CHECK_OFFSET(STaskDefinition, status, 0x844);
CHECK_OFFSET(STaskDefinition, dependents, 0x884);
CHECK_SIZE(STaskDefinition, 0x8c8);

// the tasks of one type. ARM size 0xc.
struct STaskCategory {
    u32 type;                // 0x0
    u32 count;               // 0x4
    STaskSettings** pTasks;  // 0x8: into the storage's task pointer list
};

// ARM size 0x20.
struct STaskStorage {
    blStaticBuffer* pBuffer;     // 0x00: null when the arrays are malloc'd
    u32 numTasks;                // 0x04
    u32 numTimedEvents;          // 0x08
    u32 numCategories;           // 0x0c
    STaskSettings* tasks;        // 0x10: ARM records are 0x5dc apart
    STaskTimedEvent* timedEvents; // 0x14
    STaskCategory* categories;   // 0x18
    STaskSettings** taskPtrs;    // 0x1c
};

class TaskUIManager;
class blEvent;

// 0030ab90..0030b504: owns the task storage and the task_manager.cpp handle. ARM size 0x3c.
class ZFTaskManager : public blSingleton<ZFTaskManager> {
public:
    ZFTaskManager();
    ~ZFTaskManager();
    void Init(DPlayer* player);
    void CleanUp();
    void Reset();
    static void ResetTaskUI();
    void Render();
    void AddTasks(u32 category);
    void RestartTask(ETaskCategory category, u32 task);
    void ResetTask(ETaskCategory category, u32 task);
    void StartTask(ETaskCategory category, u32 task);
    void CancelTask(ETaskCategory category, u32 task);
    void HideTask(ETaskCategory category, u32 task);
    void ShowTask(ETaskCategory category, u32 task);
    void KillTask(ETaskCategory category, u32 task);
    void CompleteTask(u32 task);
    void SetTaskAnchor(ETaskCategory category, u32 task, u32 anchor);
    STaskDefinition* GetTaskDefinition(u32 task);
    int TaskExists(u32 task);
    void CreateTaskCopy(u32 source, u32 task, u32 marker);
    void CreateDynamicTask(STaskSettings* settings);
    void Finalize();
    void ShelfTaskState();
    void LoadShelvedTaskState();
    void SaveTasksState();
    void LoadTasksState(int shelved);
    void OnVersionConflict(blEvent* event);

    // 002962e8
    void* GetHandle() { return m_pHandle; }
    // 002962f8
    blSceneObject* GetParentObject(u32 task)
    {
        if (m_pParents->ItemExists(task) == 0)
            return nullptr;
        return *m_pParents->GetItem(task);
    }
    // 001ab0cc
    void Disable() { m_enabled = 0; }
    // 001ab0dc
    void Enable() { m_enabled = 1; }
    // 001ab0ec
    void SetParentObject(u32 task, blSceneObject* parent) { m_pParents->SetItem(task, parent); }
    // 001ab10c
    void ClearParentObjects() { m_pParents->RemoveAll(); }

    void* m_pHandle;                            // +00: the task_manager.cpp handle
    STaskStorage m_storage;                     // +04
    u32* m_pUnknown24;                          // +24: 8 zeroed bytes, otherwise unused
    int m_enabled;                              // +28
    u8* m_pSaveBuffer;                          // +2c
    u32 m_saveBufferSize;                       // +30
    blHashTable<blSceneObject*, 4>* m_pParents; // +34: the scene object each task sits on
    void* m_pShelf;                             // +38: the shelved task state
};
