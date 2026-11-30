// network reachability, from bl_networkstatus.cpp.
#pragma once

#include "bl.h"

// connection types from BlNetworkStatus_GetConnectionType. android reports only none or wifi.
enum {
    kBlConnectionNone = 0,
    kBlConnectionWifi = 2,
};

void BlNetworkStatus_Free();
int BlNetworkStatus_Init(const char* host);
int BlNetworkStatus_GetConnectionType();
