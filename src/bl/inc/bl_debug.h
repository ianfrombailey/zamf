// error reporting from bl_debug.cpp.
#pragma once

#include "bl.h"

// 00100024: empty in this build (an inline whose out of line copy sits in bl_2dscene).
inline void BlAckBox_Record(const char* text)
{
}

blErrorCode BlDebug_PushError(blErrorCode error, const char* file, u32 line, bool fatal);

void BlDebug_Watch(void* address, const void* desired, u32 size);
void BlDebug_FuncBody(const char* function, const char* file, u32 line);
void BlDebug_BreakOnFunctionNumber(u32 number, bool enable);
