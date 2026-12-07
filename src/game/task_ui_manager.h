// the task ui manager (task_ui_manager.cpp): the tap-to-progress bar shown on each running task.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_queue.h"
#include "bloo/bl_singleton.h"

class blEvent;
class blGameObject;
class blSceneObject;
struct STaskDefinition;

class TaskUIManager : public blSingleton<TaskUIManager> {
public:
    // one task bar. ARM size 0x1c.
    struct STaskUI {
        // 002989f8 / 00298a10
        STaskUI() {}
        ~STaskUI() {}

        blQueue<STaskDefinition*, 3> tasks; // 0x00: the first is the one shown
        blSceneObject* pBar;                // 0x14: task_tab_anim.bl2d
        blSceneObject* pProgressBar;        // 0x18: the three patch bar in the progress_bar_marker
    };

    TaskUIManager();
    ~TaskUIManager();

    void Reset();
    void Add(STaskDefinition* task);
    void Remove(u32 uid);
    void RemoveAll();
    void Show(u32 uid);
    void Hide(u32 uid);
    void ShowAll();
    void HideAll();
    blVec2 GetTaskPosition(u32 uid);
    int IsTaskActive(u32 uid);
    int IsTaskAvailable(u32 uid);

    void OnOpenTask(blEvent* event);
    void OnOpenComplete(blEvent* event);
    void OnProgressExtenderBar(blEvent* event);
    void OnProgressTask(blEvent* event);
    void OnUpdateTaskProgress(blEvent* event);
    void OnProgressComplete(blEvent* event);
    void OnReadyToRemove(blEvent* event);
    void OnCloseTask(blEvent* event);
    void OnProgressExtenderBarClose(blEvent* event);
    void OnCloseComplete(blEvent* event);

    STaskUI* GetTaskUI(u32 uid);
    STaskUI* GetTaskUIByObject(blGameObject* object);

    // 001ab0a4
    int IsProcessing() { return m_processing; }
    // 001ab0b8
    void OverrideProcessing(int processing) { m_processing = processing; }

private:
    u32 m_count;                          // 0x000
    blGuardedArray<STaskUI, 16> m_tasks;  // 0x004
    blSceneObject* m_pTemplate;           // 0x1c4: made in the constructor and never shown
    int m_processing;                     // 0x1c8: a bar is opening or a step is running
};
