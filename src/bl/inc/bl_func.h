// general engine functions from bl_func.cpp: strings, threads, pixel formats.
#pragma once

#include "bl.h"

void BlSetMainThread();
u32 BlGetTimeInMs(int a);
const char* BlGetErrorDesc(blErrorCode error);
int BlStrPrintf(const char* file, u32 line, char* dst, u32 size, const char* format, ...);
