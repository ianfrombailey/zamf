// the soft keyboard for the game: raises keyboard events to its listeners. from bl_keyboardmanager.cpp.
#pragma once

#include "bl_event.h"
#include "bl_eventhandler.h"
#include "bl_singleton.h"

// passed to java as the input type. values not named in the binary.
enum blKeyboardType : int {};

// the keyboard event types.
enum {
    kBlEventKeyboardShown = 0x514,
    kBlEventKeyboardDismissed = 0x515,
    kBlEventKeyboardRegisterText = 0x516,
    kBlEventKeyboardTextChanged = 0x517,
};

class blSceneObject;

class blKeyboardEvent : public blEvent {
public:
    // 000d4234: the sender is left unset.
    blKeyboardEvent(u32 type) { m_type = type; }

    char m_text[0x88];        // 0x0c
    blSceneObject* pObject;   // 0x94: with 0x516, the object whose sprite marks the text field
    u32 sprite;               // 0x98
    u32 colour;               // 0x9c
    u32 unknownA0;            // 0xa0
};

class blKeyboardManager : public blSingleton<blKeyboardManager>, public blEventHandler<32> {
public:
    blKeyboardManager();
    ~blKeyboardManager();
    void TearDown();
    void KeyboardDismissedCallback(const char* text);
    void KeyboardInputTextChangedCallback(const char* text);
    void ShowKeyboard(blKeyboardType type, u32 maxLength, const char* text, const char* hint);
    int IsKeyboardShowing();
    void HideKeyboard();
    const char* GetCurrentKeyboardText();
    const char* GetLastKeyboardText();

    void* m_pKeyboard; // 0x318
    char m_lastText[0x100]; // 0x31c
};
CHECK_OFFSET(blKeyboardManager, m_pKeyboard, 0x318);
CHECK_OFFSET(blKeyboardManager, m_lastText, 0x31c);
