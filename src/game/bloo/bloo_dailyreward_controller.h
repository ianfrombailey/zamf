// shows the daily login reward popup from daily_rewards.bldr (bloo_dailyreward_controller.cpp). ARM size 0x14.
#pragma once

#include "bl_event.h"
#include "bl_singleton.h"

class blSceneObject;

class blooDailyRewardController : public blSingleton<blooDailyRewardController> {
public:
    blooDailyRewardController();
    ~blooDailyRewardController();
    void SetAwardCallback(void (*callback)(u32 type, u32 amount));
    void SetIconFindCallback(blSceneObject* (*callback)(u32 category, u32 type));
    void DailyRewardCloseCB(blEvent* event);
    void ResetRewards();
    void DailyRewardCollectCB(blEvent* event);
    void ShowRewards();

    void* m_pRewards;                                     // 0x00: BlDailyReward
    u32 m_unknown4;                                       // 0x04
    void (*m_pAwardCallback)(u32 type, u32 amount);       // 0x08
    blSceneObject* (*m_pIconFindCallback)(u32 category, u32 type); // 0x0c
    int m_showing;                                        // 0x10
};
