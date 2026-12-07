// the task tables (task_storage.cpp): task settings loaded from a 'ZFTK' file, grouped by type.
#pragma once

#include "bl.h"
#include "bl_staticbuffer.h"
#include "zf_taskmanager.h"

// STaskCategory and STaskStorage are in zf_taskmanager.h (ZFTaskManager holds the storage).

u32 TaskStorage_GetCategorySize(STaskStorage* storage, u32 type);
STaskSettings* TaskStorage_GetTaskInCategory(STaskStorage* storage, u32 type, u32 index);
int TaskStorage_Init(STaskStorage* storage, blStaticBuffer* loadBuffer, blStaticBuffer* buffer, const char* path);
void TaskStorage_Free(STaskStorage* storage);
void TaskStorage_AddTask(STaskStorage* storage, STaskSettings* settings);
STaskSettings* TaskStorage_GetTaskSettings(STaskStorage* storage, u32 name);
STaskSettings* TaskStorage_GetTaskAtIndex(STaskStorage* storage, u32 index);
