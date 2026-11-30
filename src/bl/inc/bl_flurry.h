// flurry analytics events through java, from bl_flurry.cpp.
#pragma once

#include "bl.h"

// how a parameter value is read.
enum BlFlurryValType {
    kBlFlurryValString = 0, // const char*
    kBlFlurryValInt = 1, // const int*
    kBlFlurryValFloat = 2, // const f32*
};

void BlFlurry_Init();
void BlFlurry_LogError(const char* id, const char* message);
// up to ten key/type/value parameters; a null key skips that slot.
void BlFlurry_LogEvent(const char* name, const char* key1, BlFlurryValType type1, const void* value1,
    const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
    const void* value3, const char* key4, BlFlurryValType type4, const void* value4, const char* key5,
    BlFlurryValType type5, const void* value5, const char* key6, BlFlurryValType type6, const void* value6,
    const char* key7, BlFlurryValType type7, const void* value7, const char* key8, BlFlurryValType type8,
    const void* value8, const char* key9, BlFlurryValType type9, const void* value9, const char* key10,
    BlFlurryValType type10, const void* value10);
