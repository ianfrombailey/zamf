#include "bl_cooldownmanager.h"

#include "bl_debug.h"
#include "bl_guardedarray.h"
#include "bl_hashtable.h"
#include "bl_mutablebuffer.h"

#include <cstdlib>

struct SCooldownManager {
    u32 cooldownCount; // 0x0
    u32 usedSlots; // 0x4: groups take 8 slots each
    blGuardedArray<blCooldown, 64> cooldowns; // 0x8
    blHashTable<blCooldownGroup, 4>* groups; // 0x808
    void* serializeBuffer; // 0x80c
};
CHECK_OFFSET(SCooldownManager, groups, 0x808);
CHECK_SIZE(SCooldownManager, 0x810);

// 00104414
static blCooldown* L_BlCooldownManager_FindCooldown(void* handle, u32 group, u32 cooldown)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    u32 first = 0;
    if (manager->groups->GetNumItems() != 0) {
        blCooldownGroup* item = manager->groups->GetItem(group);
        if (item == nullptr)
            return nullptr;
        first = item->first;
    }
    u32 count = BlCooldownManager_NumCooldownsInGroup(handle, group);
    for (u32 i = first; i < first + count; i++) {
        blCooldown* item = &manager->cooldowns[i];
        if (item != nullptr && item->group == group && item->id == cooldown)
            return item;
    }
    return nullptr;
}

// 00104604
static void L_BlCooldownManager_ResetCooldown(void* handle, blCooldown* cooldown)
{
    cooldown->state = kBlCooldownReady;
    cooldown->timeLeft = cooldown->totalTime;
}

// 001044e0
static void L_BlCooldownManager_UpdateCooldown(void* handle, blCooldown* cooldown, f32 seconds)
{
    cooldown->timeLeft = cooldown->timeLeft - seconds;
    if (cooldown->timeLeft <= 0.0f) {
        L_BlCooldownManager_ResetCooldown(handle, cooldown);
        if (cooldown->callback != nullptr)
            cooldown->callback(cooldown->group, cooldown->id, cooldown->context);
    }
}

// 00104554
static void L_BlCooldownManager_UpdateCooldownGroup(void* handle, blCooldownGroup* group, f32 seconds)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    if (group->state == kBlCooldownCooling) {
        group->timeLeft = group->timeLeft - seconds;
        if (group->timeLeft <= 0.0f) {
            group->state = kBlCooldownReady;
            group->timeLeft = group->totalTime;
        }
    }
    for (u32 i = group->first; i < group->first + group->count; i++) {
        blCooldown* cooldown = &manager->cooldowns[i];
        if (cooldown->state == kBlCooldownCooling)
            L_BlCooldownManager_UpdateCooldown(handle, cooldown, seconds);
    }
}

// 0010461c
void* BlCooldownManager_Init()
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(malloc(sizeof(SCooldownManager)));
    // zeroed before the null check.
    BlMemZero(manager, sizeof(SCooldownManager));
    if (manager == nullptr) {
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    manager->groups = new blHashTable<blCooldownGroup, 4>(8);
    if (manager->groups == nullptr) {
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        BlCooldownManager_Free(manager);
        return nullptr;
    }
    manager->serializeBuffer = BlMutableBuffer_CreateInt(0x10, __FILE__, __LINE__, nullptr);
    return manager;
}

// 001046d4
void BlCooldownManager_Free(void* handle)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    if (manager->groups != nullptr)
        delete manager->groups;
    BlMutableBuffer_Destroy(manager->serializeBuffer);
    if (manager != nullptr)
        free(manager);
}

// 00104724
void BlCooldownManager_Update(void* handle, f32 seconds)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    blCooldownGroup* group = nullptr;
    while (manager->groups->IterationHasNext(group)) {
        u32 key = 0;
        group = manager->groups->IterationNext(group, &key);
        L_BlCooldownManager_UpdateCooldownGroup(handle, group, seconds);
    }
}

// 00104788: the group limit checks the cooldown count.
bool BlCooldownManager_CreateCooldownGroup(void* handle, u32 group, f32 time)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    u32 count = manager->cooldownCount;
    if (BlCooldownManager_DoesGroupExist(handle, group) || manager->usedSlots > 56 || count >= 8)
        return false;
    blCooldownGroup item;
    item.id = group;
    item.first = manager->usedSlots;
    item.state = kBlCooldownReady;
    item.timeLeft = time;
    item.totalTime = item.timeLeft;
    item.count = 0;
    manager->groups->SetItem(group, item);
    manager->usedSlots += 8;
    return true;
}

// 00104820: the group must exist; clears 8 slots.
void BlCooldownManager_DestroyCooldownGroup(void* handle, u32 group)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    blCooldownGroup* item = manager->groups->GetItem(group);
    BlMemZero(&manager->cooldowns[item->first], 8 * sizeof(blCooldown));
    manager->groups->RemoveItem(group);
}

// 0010487c: clears only the first two cooldowns.
void BlCooldownManager_RemoveAll(void* handle)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    manager->groups->RemoveAll();
    BlMemZero(&manager->cooldowns, 2 * sizeof(blCooldown));
    manager->cooldownCount = 0;
    manager->usedSlots = 0;
}

// 001048b4
bool BlCooldownManager_RegisterCooldown(void* handle, u32 group, u32 cooldown, f32 time)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    if (BlCooldownManager_IsGroupFull(handle, group))
        return false;
    if (!manager->groups->ItemExists(group))
        return false;
    if (BlCooldownManager_DoesCooldownExist(handle, group, cooldown))
        return false;
    blCooldownGroup* item = manager->groups->GetItem(group);
    u32 index = item->count;
    blCooldown* slot = &manager->cooldowns[manager->groups->GetItem(group)->first + index];
    slot->id = cooldown;
    slot->group = group;
    slot->state = kBlCooldownReady;
    slot->totalTime = time;
    slot->timeLeft = time;
    slot->index = index;
    slot->callback = nullptr;
    slot->context = nullptr;
    manager->cooldownCount++;
    item->count++;
    return true;
}

// 001049c8: moves cooldowns[count] (not the group's last) into the gap.
bool BlCooldownManager_RemoveCooldown(void* handle, u32 group, u32 cooldown)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    blCooldown* item = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (item == nullptr)
        return false;
    blCooldownGroup* groupItem = manager->groups->GetItem(group);
    u32 index = item->index;
    u32 count = BlCooldownManager_NumCooldownsInGroup(handle, group);
    if (count - 1 != index)
        manager->cooldowns[groupItem->first + index] = manager->cooldowns[count];
    BlMemZero(item, sizeof(blCooldown));
    groupItem->count--;
    manager->cooldownCount--;
    return true;
}

// 00104a90
void BlCooldownManager_AttachCallback(void* handle, u32 group, u32 cooldown, BlCooldownFunc callback, void* context)
{
    blCooldown* item = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (item != nullptr) {
        item->callback = callback;
        item->context = context;
    }
}

// 00104acc
void BlCooldownManager_ClearCallback(void* handle, u32 group, u32 cooldown)
{
    blCooldown* item = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (item != nullptr) {
        item->callback = nullptr;
        item->context = nullptr;
    }
}

// 00104b04
bool BlCooldownManager_DoesGroupExist(void* handle, u32 group)
{
    return static_cast<SCooldownManager*>(handle)->groups->ItemExists(group);
}

// 00104b2c
u32 BlCooldownManager_NumCooldownsInGroup(void* handle, u32 group)
{
    if (!BlCooldownManager_DoesGroupExist(handle, group))
        return 0;
    return static_cast<SCooldownManager*>(handle)->groups->GetItem(group)->count;
}

// 00104b78: checks the group count, not the group.
bool BlCooldownManager_IsGroupFull(void* handle, u32 group)
{
    return static_cast<SCooldownManager*>(handle)->groups->GetNumItems() == 8;
}

// 00104bb0
bool BlCooldownManager_DoesCooldownExist(void* handle, u32 group, u32 cooldown)
{
    return L_BlCooldownManager_FindCooldown(handle, group, cooldown) != nullptr;
}

// 00104bdc: cooldown 0 means the group.
bool BlCooldownManager_IsCooldownAvailable(void* handle, u32 group, u32 cooldown)
{
    if (!BlCooldownManager_DoesGroupExist(handle, group))
        return false;
    blCooldownGroup* item = static_cast<SCooldownManager*>(handle)->groups->GetItem(group);
    if (cooldown == 0)
        return item->state == kBlCooldownReady;
    if (item->state != kBlCooldownReady)
        return false;
    blCooldown* found = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (found == nullptr)
        return false;
    return found->state == kBlCooldownReady;
}

// 00104c60
bool BlCooldownManager_ActivateCooldown(void* handle, u32 group, u32 cooldown)
{
    if (!BlCooldownManager_DoesGroupExist(handle, group))
        return false;
    blCooldownGroup* item = static_cast<SCooldownManager*>(handle)->groups->GetItem(group);
    if (cooldown == 0) {
        item->state = kBlCooldownCooling;
        return true;
    }
    blCooldown* found = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (found != nullptr && item->state == kBlCooldownReady) {
        found->state = kBlCooldownCooling;
        return true;
    }
    return false;
}

// 00104ce4
bool BlCooldownManager_IsCooling(void* handle, u32 group, u32 cooldown)
{
    if (BlCooldownManager_GetGroupState(handle, group) == kBlCooldownCooling)
        return true;
    return BlCooldownManager_GetCooldownState(handle, group, cooldown) == kBlCooldownCooling;
}

// 00104d34
void BlCooldownManager_ResetCooldown(void* handle, u32 group, u32 cooldown)
{
    if (cooldown == 0 && BlCooldownManager_DoesGroupExist(handle, group)) {
        blCooldownGroup* item = static_cast<SCooldownManager*>(handle)->groups->GetItem(group);
        item->timeLeft = item->totalTime;
        item->state = kBlCooldownReady;
    }
    blCooldown* found = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (found != nullptr)
        L_BlCooldownManager_ResetCooldown(handle, found);
}

// 00104db4
u32 BlCooldownManager_GetCooldownState(void* handle, u32 group, u32 cooldown)
{
    if (BlCooldownManager_GetGroupState(handle, group) == kBlCooldownCooling)
        return kBlCooldownCooling;
    blCooldown* found = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (found == nullptr)
        return kBlCooldownMissing;
    return found->state;
}

// 00104e08
u32 BlCooldownManager_GetGroupState(void* handle, u32 group)
{
    if (!BlCooldownManager_DoesGroupExist(handle, group))
        return kBlCooldownMissing;
    return static_cast<SCooldownManager*>(handle)->groups->GetItem(group)->state;
}

// 00104e54
f32 BlCooldownManager_GetCooldownGroupTimeLeft(void* handle, u32 group)
{
    if (!BlCooldownManager_DoesGroupExist(handle, group))
        return 0.0f;
    return static_cast<SCooldownManager*>(handle)->groups->GetItem(group)->timeLeft;
}

// 00104ea8
f32 BlCooldownManager_GetCooldownTotalTime(void* handle, u32 group, u32 cooldown)
{
    blCooldown* found = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (found == nullptr)
        return 0.0f;
    return found->totalTime;
}

// 00104ee4
f32 BlCooldownManager_GetCooldownTimeLeft(void* handle, u32 group, u32 cooldown)
{
    blCooldown* found = L_BlCooldownManager_FindCooldown(handle, group, cooldown);
    if (found == nullptr)
        return 0.0f;
    return found->timeLeft;
}

// 00104f20: the inner loop tests first + count against 0, so it only ends for an empty first group.
void BlCooldownManager_ResetAll(void* handle, u32 group)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    blCooldownGroup* item = nullptr;
    while (manager->groups->IterationHasNext(item)) {
        u32 key = 0;
        item = manager->groups->IterationNext(item, &key);
        item->timeLeft = item->totalTime;
        item->state = kBlCooldownReady;
        u32 count = BlCooldownManager_NumCooldownsInGroup(handle, group);
        for (u32 i = 0; item->first + count != 0; i++)
            L_BlCooldownManager_ResetCooldown(handle, &manager->cooldowns[i]);
    }
}

// 00104fd0: the counts are read as bytes.
blErrorCode BlCooldownManager_SerializeIn(void* handle, const blSerializeSection* section)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    if (manager == nullptr || section == nullptr)
        return kBlErrorBadHandle;
    if (section->id != 0x44434c42)
        return kBlErrorBadDataCode;
    if (section->value2 == 0)
        return kBlErrorBadVersion;
    if (manager->cooldownCount != 0)
        BlCooldownManager_RemoveAll(handle);
    manager->cooldownCount = section->data[0];
    manager->usedSlots = section->data[4];
    u8 groupCount = section->data[8];
    u32 offset = 0xc;
    for (u32 i = 0; i < groupCount; i++) {
        const blCooldownGroup* item = reinterpret_cast<const blCooldownGroup*>(section->data + offset);
        manager->groups->SetItem(item->id, *item);
        offset += sizeof(blCooldownGroup);
    }
    // the cooldowns are saved raw, callback pointers included.
    BlMemCpy(&manager->cooldowns, section->data + offset, sizeof(manager->cooldowns));
    return kBlErrorSuccess;
}

// 001050d4: returns the buffer the section points into.
void* BlCooldownManager_SerializeOut(void* handle, blSerializeSection* section, u32 value)
{
    SCooldownManager* manager = static_cast<SCooldownManager*>(handle);
    BlMutableBuffer_Clear(manager->serializeBuffer);
    u32 groupCount = manager->groups->GetNumItems();
    BlMutableBuffer_AppendData(manager->serializeBuffer, reinterpret_cast<const u8*>(&manager->cooldownCount), 4);
    BlMutableBuffer_AppendData(manager->serializeBuffer, reinterpret_cast<const u8*>(&manager->usedSlots), 4);
    BlMutableBuffer_AppendData(manager->serializeBuffer, reinterpret_cast<const u8*>(&groupCount), 4);
    blCooldownGroup* item = nullptr;
    while (manager->groups->IterationHasNext(item)) {
        u32 key = 0;
        item = manager->groups->IterationNext(item, &key);
        BlMutableBuffer_AppendData(manager->serializeBuffer, reinterpret_cast<const u8*>(item),
                                   sizeof(blCooldownGroup));
    }
    BlMutableBuffer_AppendData(manager->serializeBuffer, reinterpret_cast<const u8*>(&manager->cooldowns[0]),
                               sizeof(manager->cooldowns));
    section->id = 0x44434c42;
    section->value1 = value;
    section->value2 = 1;
    section->size = BlMutableBuffer_GetSize(manager->serializeBuffer);
    section->data = BlMutableBuffer_GetData(manager->serializeBuffer);
    return manager->serializeBuffer;
}
