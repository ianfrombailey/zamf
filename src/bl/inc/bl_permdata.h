// permanent data from bl_permdata.cpp.
#pragma once

#include "bl.h"

void BlPermData_ReleaseHashTable();
u32 BlPermData_GetUInt(u32 key);
int BlPermData_GetInt(u32 key);
f32 BlPermData_GetFloat(u32 key);
void BlPermData_SetUInt(u32 key, u32 value);
void BlPermData_SetInt(u32 key, int value);
void BlPermData_SetFloat(u32 key, f32 value);
bool BlPermData_VarExists(u32 key);
