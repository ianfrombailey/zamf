#include "bl_dailyreward.h"

#include "bl_func.h"
#include "bl_guardedarray.h"
#include "bl_mutablebuffer.h"
#include "bl_networkstatus.h"
#include "bl_permdata.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bl_stringtable.h"

#include <cstdio>
#include <cstdlib>

struct SDailyRewardButton {
    int disabled; // 0x0
    int unknown4; // 0x4
};

struct SDailyReward {
    blGuardedArray<blDailyRewardItem, 100> rewards; // 0x0
    u32 rewardCount; // 0x640
    blGuardedArray<blWelcomeMessage, 100> messages; // 0x644
    u32 messageCount; // 0xe14
    blGuardedArray<blRenderedRewardItem, 3> rendered; // 0xe18
    char title[0x80]; // 0xeb4
    char body[0x100]; // 0xf34
    int unknown1034; // 0x1034
    u8 unknown1038[0x398]; // 0x1038
    u32 loopIndex; // 0x13d0: where the index goes back to after 100
    u32 currentIndex; // 0x13d4
    u32 loginNum; // 0x13d8
    blStringTable strings; // 0x13dc
    u32 timeOfLastReward; // 0x13f0
    BlDailyRewardFunc callback; // 0x13f4
    void* context; // 0x13f8
    BlDailyRewardCloseFunc closeCallback; // 0x13fc
    void* closeContext; // 0x1400
    SDailyRewardButton buttons[5]; // 0x1404
    int connectState; // 0x142c
    int timeOffset; // 0x1430
    int pending; // 0x1434
};
CHECK_OFFSET(SDailyReward, strings, 0x13dc);
CHECK_OFFSET(SDailyReward, buttons, 0x1404);
CHECK_SIZE(SDailyReward, 0x1438);

static void L_ClearRendered(blRenderedRewardItem& item)
{
    item.value2 = 0;
    item.value0 = 0;
    item.value1 = 0;
    item.day = 0;
    BlStrCpy(item.label, "", sizeof(item.label));
}

// 00106204: the three rewards from the day before the next one.
static void L_RecalcCurrentRewards(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    u32 login = BlPermData_GetUInt(BlHash("daily_reward_login_num"));
    bool found = false;
    u32 next = 0;
    for (; next < rewards->rewardCount; next++) {
        if (login + 1 <= rewards->rewards[next].day) {
            found = true;
            break;
        }
    }
    if (found) {
        for (u32 i = 0; i < 3; i++) {
            blRenderedRewardItem& item = rewards->rendered[i];
            if (next + i == 0 || next + i - 1 >= rewards->rewardCount) {
                L_ClearRendered(item);
                continue;
            }
            blDailyRewardItem& reward = rewards->rewards[next + i - 1];
            item.value2 = reward.value2;
            item.value0 = reward.value0;
            item.value1 = reward.value1;
            item.day = reward.day;
            if (reward.day == login + 1)
                BlStrCpy(item.label, "Today", sizeof(item.label));
            else
                snprintf(item.label, sizeof(item.label), "Day %i", reward.day);
        }
    } else {
        for (u32 i = 0; i < 3; i++)
            L_ClearRendered(rewards->rendered[i]);
    }
}

// 001065d0: the file holds the counts, the rewards, the messages and a string table.
void* BlDailyReward_Create(const char* path, BlDailyRewardFunc callback, void* context,
                           BlDailyRewardCloseFunc closeCallback, void* closeContext)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(malloc(sizeof(SDailyReward)));
    if (rewards == nullptr)
        return nullptr;
    BlMemZero(rewards, sizeof(SDailyReward));
    rewards->rewardCount = 0;
    rewards->messageCount = 0;
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    // the block and the buffer leak on a failed load.
    if (BlResourceMgr_LoadBlFile(path, 0x52444c42, 4, buffer, nullptr) != kBlErrorSuccess)
        return nullptr;
    u32* data = reinterpret_cast<u32*>(BlMutableBuffer_GetData(buffer));
    rewards->rewardCount = data[0];
    rewards->messageCount = data[1];
    rewards->loopIndex = data[2];
    const u8* cursor = reinterpret_cast<const u8*>(data + 3);
    for (u32 i = 0; i < rewards->rewardCount; i++) {
        BlMemCpy(&rewards->rewards[i], cursor, 0x10);
        cursor += 0x10;
    }
    for (u32 i = 0; i < rewards->messageCount; i++) {
        // 0x14 byte records with 32-bit string offsets.
        const u32* words = reinterpret_cast<const u32*>(cursor);
        blWelcomeMessage& message = rewards->messages[i];
        message.title = reinterpret_cast<const char*>(static_cast<uintptr_t>(words[0]));
        message.body = reinterpret_cast<const char*>(static_cast<uintptr_t>(words[1]));
        message.start = words[2];
        message.end = words[3];
        message.forced = words[4];
        cursor += 0x14;
    }
    BlStringTable_SerializeIntoNewData(&rewards->strings, cursor, nullptr);
    for (u32 i = 0; i < data[1]; i++) {
        blWelcomeMessage& message = rewards->messages[i];
        message.title = BlStringTable_RemapString(&rewards->strings, message.title);
        message.body = BlStringTable_RemapString(&rewards->strings, message.body);
    }
    BlMutableBuffer_Destroy(buffer);
    rewards->timeOfLastReward = BlPermData_GetUInt(BlHash("time_of_last_daily_reward"));
    u32 now = static_cast<u32>(BlSecondsSinceReferenceDate(0));
    if (rewards->timeOfLastReward == 0)
        rewards->timeOfLastReward = now - 90000;
    rewards->currentIndex = BlPermData_GetUInt(BlHash("daily_reward_current_index"));
    rewards->loginNum = BlPermData_GetUInt(BlHash("daily_reward_login_num"));
    rewards->callback = callback;
    rewards->context = context;
    rewards->closeCallback = closeCallback;
    rewards->closeContext = closeContext;
    rewards->buttons[0].unknown4 = 0;
    rewards->buttons[0].disabled = 0;
    rewards->connectState = 0;
    rewards->title[0] = '\0';
    rewards->pending = 0;
    return rewards;
}

// 001068b8: a day after the last reward.
bool BlDailyReward_IsAvailable(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr)
        return false;
    int now = static_cast<int>(BlSecondsSinceReferenceDate(0) - rewards->timeOffset);
    rewards->timeOfLastReward = BlPermData_GetUInt(BlHash("time_of_last_daily_reward"));
    int elapsed = now - static_cast<int>(rewards->timeOfLastReward);
    if (elapsed < 0)
        return false;
    return static_cast<u32>(elapsed) >= 86400;
}

// 00106964
blRenderedRewardItem* BlDailyReward_GetRenderedRewardList(void* handle, int cached)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr)
        return nullptr;
    if (cached == 0) {
        L_RecalcCurrentRewards(handle);
        rewards->pending = 1;
    }
    return &rewards->rendered[0];
}

// 001069ac: a forced message in its window, else a random one in its window (loops until one fits).
char* BlDailyReward_GetRenderedWelcomeMessage(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr)
        return nullptr;
    rewards->unknown1034 = 0;
    u32 now = static_cast<u32>(BlSecondsSinceReferenceDate(0) - rewards->timeOffset);
    for (u32 i = 0; i < rewards->messageCount; i++) {
        blWelcomeMessage& message = rewards->messages[i];
        if (message.forced != 0 && now >= message.start && message.end >= now) {
            BlStrPrintf(__FILE__, __LINE__, rewards->title, sizeof(rewards->title), "%s", message.title);
            BlStrPrintf(__FILE__, __LINE__, rewards->body, sizeof(rewards->body), "%s", message.body);
            return rewards->title;
        }
    }
    u32 index = BlRandom_NextUInt(0, rewards->messageCount - 1);
    for (;;) {
        blWelcomeMessage& message = rewards->messages[index];
        if ((message.start == 0 || message.start <= now) && (message.end == 0 || now <= message.end))
            break;
        index = BlRandom_NextUInt(0, rewards->messageCount - 1);
    }
    BlStrPrintf(__FILE__, __LINE__, rewards->title, sizeof(rewards->title), "%s", rewards->messages[index].title);
    BlStrPrintf(__FILE__, __LINE__, rewards->body, sizeof(rewards->body), "%s", rewards->messages[index].body);
    return rewards->title;
}

// 00106c48
blErrorCode BlDailyReward_Destroy(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr)
        return kBlErrorBadHandle;
    BlStringTable_Free(&rewards->strings);
    if (rewards != nullptr)
        free(rewards);
    return kBlErrorSuccess;
}

// 00106c84: collect needs a connection (types 2 and 3); returns 1 collected, 2 offline, 0 otherwise.
int BlDailyReward_ClickedButton(void* handle, blDailyRewardsButtonType button)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr)
        return 0;
    int now = static_cast<int>(BlSecondsSinceReferenceDate(0) - rewards->timeOffset);
    if (button != kBlDailyRewardsButtonCollect) {
        rewards->closeCallback(rewards->closeContext);
        return 0;
    }
    if (rewards->buttons[0].disabled != 0) {
        rewards->pending = 0;
        rewards->closeCallback(rewards->closeContext);
        return 0;
    }
    int connection = BlNetworkStatus_GetConnectionType();
    if (connection != 2 && connection != 3) {
        rewards->pending = 0;
        rewards->closeCallback(rewards->closeContext);
        return 2;
    }
    rewards->callback(rewards->rendered[0].value0, rewards->rendered[0].value1, rewards->context);
    rewards->currentIndex++;
    if (rewards->currentIndex == 100)
        rewards->currentIndex = rewards->loopIndex;
    rewards->title[0] = '\0';
    rewards->timeOfLastReward = now;
    BlPermData_SetInt(BlHash("time_of_last_daily_reward"), now);
    BlPermData_SetInt(BlHash("daily_reward_current_index"), rewards->currentIndex);
    rewards->pending = 0;
    return 1;
}

// 00106e38
int BlDailyReward_IsButtonDisabled(void* handle, blDailyRewardsButtonType button)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr || static_cast<u32>(button) > 4)
        return 0;
    return rewards->buttons[button].disabled;
}

// 00106eb8
void BlDailyReward_DisableButton(void* handle, blDailyRewardsButtonType button)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr || static_cast<u32>(button) > 4)
        return;
    rewards->buttons[button].disabled = 1;
}

// 00106f40
void BlDailyReward_EnableButton(void* handle, blDailyRewardsButtonType button)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr || static_cast<u32>(button) > 4)
        return;
    rewards->buttons[button].disabled = 0;
}

// 00106fc8: -1 outside the second day after the last reward.
int BlDailyReward_GetTimeRemainingForReward(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr)
        return -1;
    u32 now = static_cast<u32>(static_cast<int>(BlSecondsSinceReferenceDate(0) - rewards->timeOffset));
    if (rewards->timeOfLastReward + 86400 < now && now < rewards->timeOfLastReward + 172800)
        return static_cast<int>(rewards->timeOfLastReward - now + 172800);
    return -1;
}

// 00107064
u32 BlDailyReward_GetTimeOfLastReward(void* handle)
{
    return static_cast<SDailyReward*>(handle)->timeOfLastReward;
}

// 0010707c
int BlDailyReward_GetConnectState(void* handle)
{
    return static_cast<SDailyReward*>(handle)->connectState;
}

// 00107094
char* BlDailyRewards_GetCurrentMsg(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    if (rewards == nullptr || rewards->title[0] == '\0')
        return nullptr;
    return rewards->title;
}

// 001070c4
int BlDailyRewards_IsPending(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    return rewards == nullptr ? 0 : rewards->pending;
}

// 001070e8
int BlDailyRewards_GetConnectState(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    return rewards == nullptr ? 0 : rewards->connectState;
}

// 0010710c
int BlDailyRewards_GetTimeOffset(void* handle)
{
    SDailyReward* rewards = static_cast<SDailyReward*>(handle);
    return rewards == nullptr ? 0 : rewards->timeOffset;
}
