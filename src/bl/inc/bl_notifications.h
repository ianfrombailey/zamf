// local notifications through java, from bl_notifications.cpp.
#pragma once

#include "bl.h"

// seconds since 2001 (the ios reference date) to seconds since 1970.
u32 BlReferenceDateToSince1970(f64 seconds);
void BlNotifications_ClearAllNotifications();
void BlNotifications_CancelNotification(u32 id);
blErrorCode BlNotifications_ScheduleNotification(f64 date, const char* a, const char* b, const char* c, u32 d,
                                                 u32 e);
void BlNotifications_ToggleNotifications(int enable);
void BlNotifications_ShowPromptIfFirstLaunch();
int BlNotifications_IsEnabled();
