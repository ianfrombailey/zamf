// one friend list merged from game services and facebook, refreshed on a thread. from bl_friend_manager.cpp.
#pragma once

#include "bl.h"

// where a friend came from; also the index of its id prefix.
enum EBlFriendType {
    kBlFriendTypeGameCenter = 0,
    kBlFriendTypeFacebook = 1,
};

struct blFriendDesc {
    int type; // 0x0: EBlFriendType
    char id[0x80]; // 0x4: with the type prefix ("gp_" or "fb_")
    char name[0x80]; // 0x84
    u8 unknown104[0x80]; // 0x104: never written here
};
CHECK_OFFSET(blFriendDesc, name, 0x84);
CHECK_SIZE(blFriendDesc, 0x184);

blErrorCode BlFriendManager_TriggerUpdate(void* manager);
void* BlFriendManager_Create(void* gameCenter, void* facebook, u32 capacity, u32 updateIntervalMs);
u32 BlFriendManager_GetCount(void* manager);
const blFriendDesc* BlFriendManager_GetFriendDescFromId(void* manager, const char* id);
const blFriendDesc* BlFriendManager_GetFriendDesc(void* manager, u32 index);
blErrorCode BlFriendManager_Destroy(void* manager);
