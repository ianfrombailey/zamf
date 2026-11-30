// daily login rewards and welcome messages, from bl_dailyreward.cpp.
#pragma once

#include "bl.h"

enum blDailyRewardsButtonType {
    kBlDailyRewardsButtonCollect = 0,
};

// called with the first rendered reward's two values and the context.
typedef void (*BlDailyRewardFunc)(u32 a, u32 b, void* context);
typedef void (*BlDailyRewardCloseFunc)(void* context);

struct blDailyRewardItem {
    u32 value0; // 0x0
    u32 value1; // 0x4
    u32 value2; // 0x8
    u32 day; // 0xc: login number
};

struct blRenderedRewardItem {
    u32 unknown0; // 0x0
    char label[0x20]; // 0x4
    u32 value0; // 0x24
    u32 value1; // 0x28
    u32 value2; // 0x2c
    u32 day; // 0x30
};

struct blWelcomeMessage {
    const char* title; // 0x0: a string table offset in the file
    const char* body; // 0x4
    u32 start; // 0x8: seconds since the reference date, 0 for none
    u32 end; // 0xc
    u32 forced; // 0x10
};

void* BlDailyReward_Create(const char* path, BlDailyRewardFunc callback, void* context,
                           BlDailyRewardCloseFunc closeCallback, void* closeContext);
blErrorCode BlDailyReward_Destroy(void* rewards);
bool BlDailyReward_IsAvailable(void* rewards);
blRenderedRewardItem* BlDailyReward_GetRenderedRewardList(void* rewards, int cached);
char* BlDailyReward_GetRenderedWelcomeMessage(void* rewards);
int BlDailyReward_ClickedButton(void* rewards, blDailyRewardsButtonType button);
int BlDailyReward_IsButtonDisabled(void* rewards, blDailyRewardsButtonType button);
void BlDailyReward_DisableButton(void* rewards, blDailyRewardsButtonType button);
void BlDailyReward_EnableButton(void* rewards, blDailyRewardsButtonType button);
int BlDailyReward_GetTimeRemainingForReward(void* rewards);
u32 BlDailyReward_GetTimeOfLastReward(void* rewards);
int BlDailyReward_GetConnectState(void* rewards);
char* BlDailyRewards_GetCurrentMsg(void* rewards);
int BlDailyRewards_IsPending(void* rewards);
int BlDailyRewards_GetConnectState(void* rewards);
int BlDailyRewards_GetTimeOffset(void* rewards);
