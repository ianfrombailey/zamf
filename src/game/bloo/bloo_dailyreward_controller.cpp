#include "bloo_dailyreward_controller.h"

#include "bl_dailyreward.h"
#include "bl_func.h"
#include "bl_guardedarray.h"
#include "bl_networkmanager.h"
#include "bl_permdata.h"
#include "bl_popup.h"
#include "bl_stringmanager.h"
#include "bl_web.h"

#include "zamf_utilities.h"

// 000fa108: the server can reset the reward timer and the login count by raising these numbers.
blooDailyRewardController::blooDailyRewardController()
{
    m_pRewards = BlDailyReward_Create("daily_rewards.bldr", nullptr, nullptr, nullptr, nullptr);
    void* web = blSingleton<blNetworkManager>::Instance()->GetWebInterface();
    u32 reset = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_reset_daily_time"), 0);
    if (BlPermData_GetUInt(BlHash("zamf_reset_daily_time")) < reset) {
        BlPermData_SetUInt(BlHash("time_of_last_daily_reward"), 0);
        BlPermData_SetUInt(BlHash("zamf_reset_daily_time"), reset);
    }
    reset = BlWeb_RemoteConstUIntVal(web, BlHash("zamf_reset_daily_logins"), 0);
    if (BlPermData_GetUInt(BlHash("zamf_reset_daily_logins")) < reset) {
        BlPermData_SetUInt(BlHash("daily_reward_login_num"), 0);
        BlPermData_SetUInt(BlHash("zamf_reset_daily_logins"), reset);
    }
    m_showing = 0;
}

// 000fa24c
blooDailyRewardController::~blooDailyRewardController()
{
    if (m_pRewards != nullptr)
        BlDailyReward_Destroy(m_pRewards);
}

// 000fa280
void blooDailyRewardController::SetAwardCallback(void (*callback)(u32 type, u32 amount))
{
    m_pAwardCallback = callback;
}

// 000fa290
void blooDailyRewardController::SetIconFindCallback(blSceneObject* (*callback)(u32 category, u32 type))
{
    m_pIconFindCallback = callback;
}

// 000fa2a0: closed without collecting still counts the login.
void blooDailyRewardController::DailyRewardCloseCB(blEvent* event)
{
    u32 logins = BlPermData_GetUInt(BlHash("daily_reward_login_num"));
    BlPermData_SetUInt(BlHash("daily_reward_login_num"), logins + 1);
    BlPermData_SetUInt(BlHash("time_of_last_daily_reward"), static_cast<u32>(BlSecondsSinceReferenceDate(0)));
    blSingleton<blPopup>::Instance()->ClearDailyRewardIcons();
    m_showing = 0;
}

// 000fa328
void blooDailyRewardController::ResetRewards()
{
    BlPermData_SetUInt(BlHash("daily_reward_login_num"), 0);
    BlPermData_SetUInt(BlHash("time_of_last_daily_reward"), 0);
}

// 000fa364: awards today's item (the middle one).
void blooDailyRewardController::DailyRewardCollectCB(blEvent* event)
{
    const blGuardedArray<blRenderedRewardItem, 3>& items =
        *reinterpret_cast<blGuardedArray<blRenderedRewardItem, 3>*>(BlDailyReward_GetRenderedRewardList(m_pRewards, 1));
    m_pAwardCallback(items[1].value2, items[1].value1);
    u32 logins = BlPermData_GetUInt(BlHash("daily_reward_login_num")) + 1;
    BlPermData_SetUInt(BlHash("daily_reward_login_num"), logins);
    BlPermData_SetUInt(BlHash("time_of_last_daily_reward"), static_cast<u32>(BlSecondsSinceReferenceDate(0)));
    blSingleton<blPopup>::Instance()->ClearDailyRewardIcons();
    LogPlayerGoalEvent("Daily_Reward", "login_day", kBlFlurryValInt, &logins);
    m_showing = 0;
}

// 000fa448: yesterday, today and tomorrow's items. a last reward time in the future is pulled back to 12 minutes
// ago.
void blooDailyRewardController::ShowRewards()
{
    if (!BlDailyReward_IsAvailable(m_pRewards)) {
        if (static_cast<f64>(BlPermData_GetUInt(BlHash("time_of_last_daily_reward"))) >
            BlSecondsSinceReferenceDate(0))
            BlPermData_SetUInt(BlHash("time_of_last_daily_reward"),
                static_cast<u32>(BlSecondsSinceReferenceDate(0) - 720.0));
        return;
    }
    if (m_showing != 0)
        return;
    const blGuardedArray<blRenderedRewardItem, 3>* list =
        reinterpret_cast<blGuardedArray<blRenderedRewardItem, 3>*>(BlDailyReward_GetRenderedRewardList(m_pRewards, 0));
    if (list == nullptr || (*list)[1].value2 == 0)
        return;
    const blGuardedArray<blRenderedRewardItem, 3>& items = *list;

    blPopup::PopUpInformation info;
    char* message = BlDailyReward_GetRenderedWelcomeMessage(m_pRewards);
    u32 logins = BlPermData_GetUInt(BlHash("daily_reward_login_num"));
    info.firstLogin = logins <= 1 ? 1 : 0;
    if (logins + 1 != items[1].day) {
        info.secondsToReward = items[1].day - logins - 1;
        info.canCollect = 0;
    } else {
        info.canCollect = 1;
    }
    blStringManager* strings = blSingleton<blStringManager>::Instance();
    if (info.canCollect != 0)
        blPopup::SetOption2Callback(&info, this, &blooDailyRewardController::DailyRewardCollectCB, nullptr);
    else
        blPopup::SetCloseCallback(&info, this, &blooDailyRewardController::DailyRewardCloseCB, nullptr);
    L_BlStrCpy(info.newsTitle, strings->GetLocalizedString(message, 0x81), 0x80, __FILE__, 0x82);
    L_BlStrCpy(info.newsText, strings->GetLocalizedString(message + 0x80, 0x81), 0x100, __FILE__, 0x83);
    L_BlStrCpy(info.rewardText[0], strings->GetLocalizedString(items[0].label, 0x81), 0x20, __FILE__, 0x85);
    L_BlStrCpy(info.rewardText[1], strings->GetLocalizedString(items[1].label, 0x81), 0x20, __FILE__, 0x86);
    L_BlStrCpy(info.rewardText[2], strings->GetLocalizedString(items[2].label, 0x81), 0x20, __FILE__, 0x87);
    for (u32 i = 0; i < 3; i++) {
        if (items[i].value2 != 0)
            info.pRewardIcons[i] = m_pIconFindCallback(items[i].value0, items[i].value2);
    }
    m_showing = 1;
    blSingleton<blPopup>::Instance()->ShowPopup(static_cast<blPopup::EPopUpType>(0x14), &info);
}
