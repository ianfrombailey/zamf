// scripted command lists loaded from a bl file, from bl_commandbuffer.cpp.
#pragma once

#include "bl.h"

// a parameter type past the end of the list.
enum { kBlCommandParamNone = 6 };

void* BlCommandBuffer_Create(const char* name);
void BlCommandBuffer_Destroy(void* buffer);
int BlCommandBuffer_Run(void* buffer, u32 index);
void BlCommandBuffer_Update(void* buffer);
void* BlCommandBuffer_GetPendingCommand(void* buffer);
void BlCommandBuffer_ProcessNextCommand(void* buffer);
u32 BlCommandBufferCommand_GetCommandName(void* command);
u32 BlCommandBufferCommand_GetNumParams(void* command);
u32 BlCommandBufferCommand_GetParamType(void* command, u32 index);
const char* BlCommandBufferCommand_GetParamAsString(void* command, u32 index);
u32 BlCommandBufferCommand_GetParamAsStringHash(void* command, u32 index);
int BlCommandBufferCommand_GetParamAsInt(void* command, u32 index);
f32 BlCommandBufferCommand_GetParamAsFloat(void* command, u32 index);
bool BlCommandBufferCommand_GetParamAsBool(void* command, u32 index);

// 001039ac: the object is unknown (between bl_chartboost and bl_commandbuffer).
u32 BlColour_FromHexString(const char* text);
