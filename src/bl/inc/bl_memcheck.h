// debug allocations with fences and a leak list, from bl_memcheck.cpp.
#pragma once

#include "bl.h"

// set by the first checked allocation.
extern int s_hasInitialized;

void BlMemCheck_Finish();
void* BlMemCheck_Alloc(u32 size, const char* file, u32 line);
void BlMemCheck_Free(void* data, const char* file, u32 line);
void BlMemCheck_BreakOnAlloc(u32 index);
int BlMemCheck_CheckForProblems();
void BlMemCheck_Memcpy(void* dst, const void* src, u32 size, const char* file, u32 line);
void BlMemCheck_RegisterFence(u32* fence, const char* file, u32 line);
