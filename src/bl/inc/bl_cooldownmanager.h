// cooldown timers in up to 8 groups of 8, from bl_cooldownmanager.cpp.
#pragma once

#include "bl_serializer.h"

// cooldown and group states.
enum blCooldownState {
    kBlCooldownReady = 0,
    kBlCooldownCooling = 1,
    kBlCooldownMissing = 2,
};

// called with (group, cooldown, context) when a cooldown finishes.
typedef void (*BlCooldownFunc)(u32 group, u32 cooldown, void* context);

struct blCooldown {
    u32 id; // 0x0
    u32 group; // 0x4
    u32 state; // 0x8
    f32 totalTime; // 0xc
    f32 timeLeft; // 0x10
    u32 index; // 0x14: in the group
    BlCooldownFunc callback; // 0x18
    void* context; // 0x1c
};
CHECK_SIZE(blCooldown, 0x20);

struct blCooldownGroup {
    u32 id; // 0x0
    u32 first; // 0x4: first cooldown slot
    u32 state; // 0x8
    f32 timeLeft; // 0xc
    f32 totalTime; // 0x10
    u32 count; // 0x14
};
CHECK_SIZE(blCooldownGroup, 0x18);

void* BlCooldownManager_Init();
void BlCooldownManager_Free(void* manager);
void BlCooldownManager_Update(void* manager, f32 seconds);
bool BlCooldownManager_CreateCooldownGroup(void* manager, u32 group, f32 time);
void BlCooldownManager_DestroyCooldownGroup(void* manager, u32 group);
void BlCooldownManager_RemoveAll(void* manager);
bool BlCooldownManager_RegisterCooldown(void* manager, u32 group, u32 cooldown, f32 time);
bool BlCooldownManager_RemoveCooldown(void* manager, u32 group, u32 cooldown);
void BlCooldownManager_AttachCallback(void* manager, u32 group, u32 cooldown, BlCooldownFunc callback, void* context);
void BlCooldownManager_ClearCallback(void* manager, u32 group, u32 cooldown);
bool BlCooldownManager_DoesGroupExist(void* manager, u32 group);
u32 BlCooldownManager_NumCooldownsInGroup(void* manager, u32 group);
bool BlCooldownManager_IsGroupFull(void* manager, u32 group);
bool BlCooldownManager_DoesCooldownExist(void* manager, u32 group, u32 cooldown);
bool BlCooldownManager_IsCooldownAvailable(void* manager, u32 group, u32 cooldown);
bool BlCooldownManager_ActivateCooldown(void* manager, u32 group, u32 cooldown);
bool BlCooldownManager_IsCooling(void* manager, u32 group, u32 cooldown);
void BlCooldownManager_ResetCooldown(void* manager, u32 group, u32 cooldown);
u32 BlCooldownManager_GetCooldownState(void* manager, u32 group, u32 cooldown);
u32 BlCooldownManager_GetGroupState(void* manager, u32 group);
f32 BlCooldownManager_GetCooldownGroupTimeLeft(void* manager, u32 group);
f32 BlCooldownManager_GetCooldownTotalTime(void* manager, u32 group, u32 cooldown);
f32 BlCooldownManager_GetCooldownTimeLeft(void* manager, u32 group, u32 cooldown);
void BlCooldownManager_ResetAll(void* manager, u32 group);
blErrorCode BlCooldownManager_SerializeIn(void* manager, const blSerializeSection* section);
void* BlCooldownManager_SerializeOut(void* manager, blSerializeSection* section, u32 value);
