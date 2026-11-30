// the android soft keyboard, from bl_keyboardinput.cpp.
#pragma once

#include "bl.h"

typedef void (*BlKeyboardTextFunc)(const char* text, void* context);

void* BlKeyboardManager_Create(BlKeyboardTextFunc onDismiss, BlKeyboardTextFunc onChanged, void* context);
blErrorCode BlKeyboardManager_Free(void* manager);
blErrorCode BlKeyboardManager_RequestInput(void* manager, const char* text, int inputType, int maxLength,
                                           const char* hint);
const char* BlKeyboardManager_Contents(void* manager);
void BlKeyboardManager_Dismiss(void* manager);
int BlKeyboardManager_IsKeyboardVisible(void* manager);
