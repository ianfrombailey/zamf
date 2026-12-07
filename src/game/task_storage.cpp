// the task tables: task settings loaded from a 'ZFTK' file, grouped by type.
#include "task_storage.h"
#include "Decomp.h"
#include "bl_mutablebuffer.h"
#include "bl_resourcemgr.h"
#include "zamf_utilities.h"

#include <cstdlib>
#include <cstring>

// 00410320: safe house furniture task types (static init 0029527c, after zamf_utilities.h's statics); these
// tasks get unknown124 3. 0 ends the list.
static u32 s_furnitureTypes[10000] = {
    BlHash("apartment_chair"),
    BlHash("apartment_coffeetable"),
    BlHash("apartment_couch"),
    BlHash("apartment_painting1"),
    BlHash("apartment_tv"),
    BlHash("apartment"),
    BlHash("apartment_chair"),
    BlHash("apartment_coffeetable"),
    BlHash("apartment_couch"),
    BlHash("apartment_tv"),
    BlHash("apartment_painting1"),
    BlHash("apartment_couch_party"),
    BlHash("apartment_couch_party"),
    BlHash("apartment_chair_party"),
    BlHash("penthouse_01_chair1"),
    BlHash("penthouse_01_lamp"),
    BlHash("penthouse_01_painting1"),
    BlHash("penthouse_01_patioset"),
    BlHash("penthouse_01_table"),
    BlHash("penthouse_1"),
    BlHash("penthouse_01_painting1"),
    BlHash("penthouse_01_chair1"),
    BlHash("penthouse_01_lamp"),
    BlHash("penthouse_01_table"),
    BlHash("penthouse_02_bed"),
    BlHash("penthouse_02_dresser"),
    BlHash("penthouse_02_painting2"),
    BlHash("penthouse_02_chair2"),
    BlHash("penthouse_02_coffeetable"),
    BlHash("penthouse_02_couch"),
    BlHash("penthouse_02_dresser"),
    BlHash("penthouse_02_painting2"),
    BlHash("penthouse_02_patioset2"),
    BlHash("penthouse_02_tv"),
    BlHash("penthouse_2"),
    BlHash("penthouse_02_tv"),
    BlHash("penthouse_02_couch"),
    BlHash("penthouse_02_coffeetable"),
    BlHash("penthouse_02_chair2"),
    BlHash("penthouse_02_bed"),
    BlHash("penthouse_02_dresser"),
    BlHash("penthouse_02_painting2"),
    BlHash("penthouse_02_couch_party"),
    BlHash("penthouse_02_painting2_party"),
    BlHash("mansion_kitchen_chair1"),
    BlHash("mansion_kitchen_chair2"),
    BlHash("mansion_kitchen_table"),
    BlHash("mansion_kitchen"),
    BlHash("mansion_kitchen_chair1"),
    BlHash("mansion_kitchen_chair2"),
    BlHash("mansion_kitchen_table"),
    BlHash("mansion_living_chair3"),
    BlHash("mansion_living_couch"),
    BlHash("mansion_living_piano"),
    BlHash("mansion_living_tv"),
    BlHash("mansion_living"),
    BlHash("mansion_living_couch"),
    BlHash("mansion_living_piano"),
    BlHash("mansion_living_chair3"),
    BlHash("mansion_living_tv"),
    BlHash("mansion_yard_bbq"),
    BlHash("mansion_yard_deckchair"),
    BlHash("mansion_yard_lounger"),
    BlHash("mansion_yard_umbrella"),
    BlHash("mansion_yard"),
    BlHash("mansion_yard_bbq"),
    BlHash("mansion_yard_deckchair"),
    BlHash("mansion_yard_umbrella"),
    BlHash("mansion_yard_lounger"),
    BlHash("mansion_kitchen"),
    BlHash("mansion_living_couch_party"),
    BlHash("mansion_living_piano_party"),
    BlHash("mansion_yard_bbq_party"),
    BlHash("beachhouse_chair1"),
    BlHash("beachhouse_coffeetable"),
    BlHash("beachhouse_couch"),
    BlHash("beachhouse_lamp"),
    BlHash("beachhouse_stool"),
    BlHash("beachhouse_tv"),
    BlHash("beachhouse_tv_speaker"),
    BlHash("beachhouse_couch"),
    BlHash("beachhouse_tv"),
    BlHash("beachhouse_tv_speaker"),
    BlHash("beachhouse_coffeetable"),
    BlHash("beachhouse_lamp"),
    BlHash("beachhouse_chair1"),
    BlHash("beachhouse_stool"),
    BlHash("beachhouse2_hottub"),
    BlHash("beachhouse2_ottoman"),
    BlHash("beachhouse2_patiochair"),
    BlHash("beachhouse2_patiochair"),
    BlHash("beachhouse2_ottoman"),
    BlHash("beachhouse2_hottub"),
    BlHash("beachhouse2_hottub_party"),
    BlHash("loft_01_couch"),
    BlHash("loft_01_table"),
    BlHash("loft_01_tv"),
    BlHash("loft_01_painting1"),
    BlHash("loft_01_painting2"),
    BlHash("loft_02_couch2"),
    BlHash("loft_02_table2"),
    BlHash("loft_02_painting3"),
    BlHash("loft_02_painting4"),
};

// the ARM size of a settings record in the file.
static const u32 kSettingsFileSize = 0x5dc;

// 00294cc8
static STaskCategory* L_GetTaskCategory(STaskStorage* storage, u32 type)
{
    u32 i = 0;
    while (true) {
        if (i >= storage->numCategories)
            return nullptr;
        if (storage->categories[i].type == type)
            break;
        i++;
    }
    return &storage->categories[i];
}

// 00294d20
u32 TaskStorage_GetCategorySize(STaskStorage* storage, u32 type)
{
    STaskCategory* category = L_GetTaskCategory(storage, type);
    if (category == nullptr)
        return 0;
    return category->count;
}

// 00294d4c
STaskSettings* TaskStorage_GetTaskInCategory(STaskStorage* storage, u32 type, u32 index)
{
    STaskCategory* category = L_GetTaskCategory(storage, type);
    if (category == nullptr)
        return nullptr;
    if (index < category->count)
        return category->pTasks[index];
    return nullptr;
}

// 00294d90
static int L_IsFurnitureTask(STaskSettings* settings)
{
    u32 i = 0;
    while (true) {
        if (i > 9999)
            return 0;
        if (s_furnitureTypes[i] == 0)
            break;
        if (settings->type == s_furnitureTypes[i])
            return 1;
        i++;
    }
    return 0;
}

// 0029622c: an empty check the static init calls when it is run with the wrong arguments.
static void L_InitCheckFailed()
{
}

// a 32-bit settings record from the file: the timed event index at 0xf8 becomes a pointer on the host.
static void L_ReadSettings(STaskSettings* settings, const u8* record)
{
    memcpy(settings, record, 0xf8);
    settings->timedEvents = (STaskTimedEvent*)(uintptr_t)*(const u32*)(record + 0xf8);
    memcpy(&settings->presentAfter, record + 0xfc, kSettingsFileSize - 0xfc);
}

static void* L_Alloc(blStaticBuffer* buffer, u32 size, u32 line)
{
    if (buffer == nullptr)
        return malloc(size);
    return BlStaticBuffer_AllocInt(buffer, size, __FILE__, line);
}

// 00294dec: loads the tables and groups the tasks by type.
int TaskStorage_Init(STaskStorage* storage, blStaticBuffer* loadBuffer, blStaticBuffer* buffer, const char* path)
{
    storage->pBuffer = buffer;
    u32 capacity = loadBuffer == nullptr ? 0 : BlStaticBuffer_GetMaxPossibleAlloc(loadBuffer);
    void* file = BlMutableBuffer_Create(capacity, loadBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, 0x4b54465a, 4, file, nullptr);
    if (error != 0)
        return error;
    const u32* header = (const u32*)BlMutableBuffer_GetData(file);
    const u8* data = (const u8*)(header + 3);
    storage->numTasks = header[0];
    storage->numTimedEvents = header[1];
    storage->numCategories = header[2];
    storage->tasks = (STaskSettings*)L_Alloc(buffer, storage->numTasks * sizeof(STaskSettings), 0xae);
    for (u32 i = 0; i < storage->numTasks; i++)
        L_ReadSettings(&storage->tasks[i], data + i * kSettingsFileSize);
    u32 numTasks = storage->numTasks;
    storage->timedEvents = (STaskTimedEvent*)L_Alloc(buffer, storage->numTimedEvents * 0x10, 0xb6);
    BlMemCpy(storage->timedEvents, data + numTasks * kSettingsFileSize, storage->numTimedEvents * 0x10);
    u32 numEvents = storage->numTimedEvents;
    storage->categories = (STaskCategory*)L_Alloc(buffer, storage->numCategories * sizeof(STaskCategory), 0xbf);
    storage->taskPtrs = (STaskSettings**)L_Alloc(buffer, storage->numTasks * sizeof(STaskSettings*), 0xc0);
    const u32* categories = (const u32*)(data + numTasks * kSettingsFileSize + numEvents * 0x10);
    for (u32 i = 0; i < storage->numCategories; i++) {
        storage->categories[i].type = categories[i * 3];
        storage->categories[i].count = categories[i * 3 + 1];
    }
    u32 next = 0;
    for (u32 i = 0; i < storage->numCategories; i++) {
        storage->categories[i].pTasks = &storage->taskPtrs[next];
        for (u32 k = next; k < storage->numTasks; k++) {
            if (storage->tasks[k].type == storage->categories[i].type) {
                storage->taskPtrs[next] = &storage->tasks[k];
                next++;
            }
        }
    }
    for (u32 i = 0; i < storage->numTasks; i++) {
        storage->tasks[i].timedEvents = &storage->timedEvents[(uintptr_t)storage->tasks[i].timedEvents];
        if (L_IsFurnitureTask(&storage->tasks[i]) != 0)
            storage->tasks[i].unknown124 = 3;
    }
    BlMutableBuffer_Destroy(file);
    return 0;
}

// 00295124
void TaskStorage_Free(STaskStorage* storage)
{
    if (storage->pBuffer == nullptr) {
        if (storage->tasks != nullptr)
            free(storage->tasks);
        if (storage->timedEvents != nullptr)
            free(storage->timedEvents);
        if (storage->categories != nullptr)
            free(storage->categories);
        if (storage->taskPtrs != nullptr)
            free(storage->taskPtrs);
    } else {
        BlStaticBuffer_Release(storage->pBuffer, (u8*)storage->tasks);
        BlStaticBuffer_Release(storage->pBuffer, (u8*)storage->timedEvents);
        BlStaticBuffer_Release(storage->pBuffer, (u8*)storage->categories);
        BlStaticBuffer_Release(storage->pBuffer, (u8*)storage->taskPtrs);
    }
}

// 002951c0
void TaskStorage_AddTask(STaskStorage* storage, STaskSettings* settings)
{
    memcpy(&storage->tasks[storage->numTasks], settings, kTaskSettingsSize);
    storage->numTasks++;
}

// 002951fc
STaskSettings* TaskStorage_GetTaskSettings(STaskStorage* storage, u32 name)
{
    u32 i = 0;
    while (true) {
        if (i >= storage->numTasks)
            return nullptr;
        if (storage->tasks[i].name == name)
            break;
        i++;
    }
    return &storage->tasks[i];
}

// 00295250
STaskSettings* TaskStorage_GetTaskAtIndex(STaskStorage* storage, u32 index)
{
    if (index < storage->numTasks)
        return &storage->tasks[index];
    return nullptr;
}

static void L_Unused() __attribute__((unused));
static void L_Unused()
{
    (void)L_InitCheckFailed;
}
