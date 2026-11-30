// binary semaphores used as mutexes, from bl_mutex.cpp.
#pragma once

#include "bl.h"

void* BlMutex_Create(const char* name);
void BlMutex_Destroy(void* mutex);
bool BlMutex_Lock(void* mutex);
bool BlMutex_TryLock(void* mutex);
bool BlMutex_Unlock(void* mutex);
