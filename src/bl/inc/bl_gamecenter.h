// game services from bl_gamecenter.cpp: google play game services (gpgs) and amazon gamecircle (market type 1).
#pragma once

#include "bl.h"

// names made from how ASocialBlammoEnvironment.onNativeConnectToPGS sends them.
enum EGameCenterEvent {
    kGameCenterEventConnected = 1,
    kGameCenterEventConnectFailed = 2,
};

typedef void (*BlGameCenterEventFunc)(EGameCenterEvent event, void* context, void* data);
typedef void (*BlGameCenterFriendFunc)(const char* id, const char* displayName, u32 index, u32 count, void* context);
typedef void (*BlGameCenterAchievementFunc)(int ok, const char* name, void* context);

void BlGameCenter_AddGCEventCallback(void* gameCenter, BlGameCenterEventFunc callback, void* context);
bool BlGameCenter_Init(const char** a, const char** b, u32 count);
void BlGameCenter_LauchExternalApp();
void BlGameCenter_LauchExternalApp(int value);
int BlGameCenter_CheckForNeededAuth(void* gameCenter);
const char* BlGameCenter_GetPlayerIDWithPrefix(void* gameCenter);
const char* BlGameCenter_GetRawPlayerID(void* gameCenter);
const char* BlGameCenter_GetDisplayName(void* gameCenter);
blErrorCode BlGameCenter_GetFriends(void* gameCenter, BlGameCenterFriendFunc callback, void* context);
int BlGameCenter_IsConnected(void* gameCenter);
void BlGameCenter_SetAchievementProgress(void* gameCenter, const char* name, f32 progress,
    BlGameCenterAchievementFunc callback, void* context);
int BlGameCenter_IsGameCircleConnected();
blErrorCode BlGameCenter_LaunchAchievementsTab(void* gameCenter);
