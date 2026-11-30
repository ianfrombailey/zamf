#include "bl_friend_manager.h"

#include "bl_debug.h"
#include "bl_facebook.h"
#include "bl_func.h"
#include "bl_gamecenter.h"
#include "bl_mutex.h"

#include <cstdio>
#include <pthread.h>
#include <unistd.h>

struct SFriendManager {
    void* gameCenter; // 0x0
    void* facebook; // 0x4
    u32 pendingCount; // 0x8
    blFriendDesc* pending; // 0xc: the list being filled
    u32 count; // 0x10
    blFriendDesc* friends; // 0x14: the last finished list
    u32 nextUpdate; // 0x18: seconds since 1970
    u32 capacity; // 0x1c
    u32 updateInterval; // 0x20: seconds
    void* mutex; // 0x24
    pthread_t thread; // 0x28
    int running; // 0x2c
    int requestsPending; // 0x30
};
CHECK_OFFSET(SFriendManager, updateInterval, 0x20);
CHECK_SIZE(SFriendManager, 0x34);

// 003fe748: indexed by EBlFriendType
static const char* kFriendTypePrefixes[] = {"gp_", "fb_"};

// 0010f3c0
static void L_PublishFriends(SFriendManager* manager)
{
    manager->count = manager->pendingCount;
    memcpy(manager->friends, manager->pending, manager->pendingCount * sizeof(blFriendDesc));
}

// 0010f3f8: drops the pending friends of one type, moving the last one into each hole.
static void L_RemoveFriendsOfType(SFriendManager* manager, int type)
{
    u32 i = 0;
    BlMutex_Lock(manager->mutex);
    while (i < manager->pendingCount) {
        if (manager->pending[i].type == type) {
            memcpy(&manager->pending[i], &manager->pending[manager->pendingCount - 1], sizeof(blFriendDesc));
            manager->pendingCount--;
        } else {
            i++;
        }
    }
    BlMutex_Unlock(manager->mutex);
}

// 0010f4a0
static void L_AddFriend(SFriendManager* manager, const char* id, const char* name, int type)
{
    if (manager->pendingCount >= manager->capacity)
        return;
    blFriendDesc* desc = &manager->pending[manager->pendingCount];
    snprintf(desc->id, sizeof(desc->id), "%s%s", kFriendTypePrefixes[type], id);
    BlStrCpy(desc->name, name, sizeof(desc->name));
    desc->type = type;
    manager->pendingCount++;
}

// 0010f538
static void L_RequestDone(SFriendManager* manager)
{
    manager->requestsPending--;
    if (manager->requestsPending == 0)
        L_PublishFriends(manager);
}

// 0010f55c
static void L_OnFacebookFriend(const char* id, const char* name, u32 index, u32 count, void* context)
{
    SFriendManager* manager = static_cast<SFriendManager*>(context);
    BlMutex_Lock(manager->mutex);
    if (count != 0)
        L_AddFriend(manager, id, name, kBlFriendTypeFacebook);
    if (count - 1 == index || count == 0)
        L_RequestDone(manager);
    BlMutex_Unlock(manager->mutex);
}

// 0010f5b4
static void L_OnGameCenterFriend(const char* id, const char* name, u32 index, u32 count, void* context)
{
    SFriendManager* manager = static_cast<SFriendManager*>(context);
    if (manager == nullptr || manager->pending == nullptr)
        return;
    BlMutex_Lock(manager->mutex);
    if (count != 0)
        L_AddFriend(manager, id, name, kBlFriendTypeGameCenter);
    if (count - 1 == index || count == 0)
        L_RequestDone(manager);
    BlMutex_Unlock(manager->mutex);
}

// 0010f620
static int L_RequestFriends(SFriendManager* manager)
{
    if (BlGameCenter_IsConnected(manager->gameCenter)) {
        manager->requestsPending++;
        L_RemoveFriendsOfType(manager, kBlFriendTypeGameCenter);
        BlGameCenter_GetFriends(manager->gameCenter, L_OnGameCenterFriend, manager);
    }
    if (BlFacebook_IsConnected(manager->facebook)) {
        manager->requestsPending++;
        L_RemoveFriendsOfType(manager, kBlFriendTypeFacebook);
        BlFacebook_GetFriends(manager->facebook, L_OnFacebookFriend, manager);
    }
    return 1;
}

// 0010f6b8
blErrorCode BlFriendManager_TriggerUpdate(void* handle)
{
    SFriendManager* manager = static_cast<SFriendManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    manager->nextUpdate = BlSecondsSince1970(1);
    return kBlErrorSuccess;
}

// 0010f6f8
static void* L_UpdateThread(void* context)
{
    SFriendManager* manager = static_cast<SFriendManager*>(context);
    while (manager->running != 0) {
        bool due = manager->requestsPending == 0 && manager->nextUpdate < BlSecondsSince1970(1);
        if (due) {
            L_RequestFriends(manager);
            manager->nextUpdate = BlSecondsSince1970(1) + manager->updateInterval;
        } else {
            usleep(200000);
        }
    }
    return nullptr;
}

// 0010f768
static void L_OnGameCenterEvent(EGameCenterEvent event, void* context, void* data)
{
    if (event == kGameCenterEventConnected)
        BlFriendManager_TriggerUpdate(context);
}

// 0010f788: the error paths free the manager before reading its lists (the host reads them first); the mutex leaks.
void* BlFriendManager_Create(void* gameCenter, void* facebook, u32 capacity, u32 updateIntervalMs)
{
    SFriendManager* manager = static_cast<SFriendManager*>(malloc(sizeof(SFriendManager)));
    BlMemZero(manager, sizeof(SFriendManager));
    manager->capacity = capacity;
    manager->pending = static_cast<blFriendDesc*>(malloc(manager->capacity * sizeof(blFriendDesc)));
    BlMemZero(manager->pending, manager->capacity * sizeof(blFriendDesc));
    if (manager->pending == nullptr) {
        free(manager);
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    manager->friends = static_cast<blFriendDesc*>(malloc(manager->capacity * sizeof(blFriendDesc)));
    BlMemZero(manager->friends, manager->capacity * sizeof(blFriendDesc));
    if (manager->friends == nullptr) {
        blFriendDesc* pending = manager->pending;
        free(manager);
        if (pending != nullptr)
            free(pending);
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    manager->updateInterval = updateIntervalMs / 1000;
    manager->pendingCount = 0;
    manager->count = manager->pendingCount;
    manager->gameCenter = gameCenter;
    manager->facebook = facebook;
    manager->nextUpdate = BlSecondsSince1970(1) + 60;
    manager->mutex = BlMutex_Create("/bl/zamf/fmgr");
    manager->running = 1;
    manager->requestsPending = 0;
    BlGameCenter_AddGCEventCallback(manager->gameCenter, L_OnGameCenterEvent, manager);
    if (pthread_create(&manager->thread, nullptr, L_UpdateThread, manager) != 0) {
        blFriendDesc* pending = manager->pending;
        blFriendDesc* friends = manager->friends;
        free(manager);
        if (pending != nullptr)
            free(pending);
        if (friends != nullptr)
            free(friends);
        BlDebug_PushError(kBlErrorUnknown, __FILE__, __LINE__, false);
        return nullptr;
    }
    return manager;
}

// 0010f98c: a bad handle gives the error code as the count.
u32 BlFriendManager_GetCount(void* handle)
{
    SFriendManager* manager = static_cast<SFriendManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    return manager->count;
}

// 0010f9c8: the id includes the type prefix.
const blFriendDesc* BlFriendManager_GetFriendDescFromId(void* handle, const char* id)
{
    SFriendManager* manager = static_cast<SFriendManager*>(handle);
    if (manager == nullptr)
        return nullptr;
    for (u32 i = 0; i < manager->count; i++) {
        if (BlStrCmp(id, manager->friends[i].id) == 0)
            return &manager->friends[i];
    }
    return nullptr;
}

// 0010fa48
const blFriendDesc* BlFriendManager_GetFriendDesc(void* handle, u32 index)
{
    SFriendManager* manager = static_cast<SFriendManager*>(handle);
    if (manager == nullptr)
        return nullptr;
    if (index < manager->count)
        return &manager->friends[index];
    return nullptr;
}

// 0010fa84: the mutex is not destroyed.
blErrorCode BlFriendManager_Destroy(void* handle)
{
    SFriendManager* manager = static_cast<SFriendManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    manager->running = 0;
    pthread_join(manager->thread, nullptr);
    if (manager->pending != nullptr)
        free(manager->pending);
    if (manager->friends != nullptr)
        free(manager->friends);
    if (manager != nullptr)
        free(manager);
    return kBlErrorSuccess;
}
