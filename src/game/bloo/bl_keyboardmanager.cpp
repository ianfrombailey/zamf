#include "bl_keyboardmanager.h"

#include "bl_keyboardinput.h"

// 000d4254
static void L_KeyboardDismissed(const char* text, void* context)
{
    static_cast<blKeyboardManager*>(context)->KeyboardDismissedCallback(text);
}

// 000d4270
static void L_KeyboardInputTextChanged(const char* text, void* context)
{
    static_cast<blKeyboardManager*>(context)->KeyboardInputTextChangedCallback(text);
}

// 000d428c
blKeyboardManager::blKeyboardManager()
{
    m_pKeyboard = nullptr;
    m_pKeyboard = BlKeyboardManager_Create(L_KeyboardDismissed, L_KeyboardInputTextChanged, this);
    BlMemZero(m_lastText, sizeof(m_lastText));
}

// 000d4320
blKeyboardManager::~blKeyboardManager() {}

// 000d4360
void blKeyboardManager::TearDown()
{
    if (m_pKeyboard != nullptr) {
        BlKeyboardManager_Free(m_pKeyboard);
        m_pKeyboard = nullptr;
    }
}

// 000d4390
void blKeyboardManager::KeyboardDismissedCallback(const char* text)
{
    BlMemZero(m_lastText, sizeof(m_lastText));
    BlStrCpy(m_lastText, text, sizeof(m_lastText));
    blKeyboardEvent event(kBlEventKeyboardDismissed);
    RaiseEvent(&event);
}

// 000d4410
void blKeyboardManager::KeyboardInputTextChangedCallback(const char* text)
{
    BlMemZero(m_lastText, sizeof(m_lastText));
    BlStrCpy(m_lastText, text, sizeof(m_lastText));
    blKeyboardEvent event(kBlEventKeyboardTextChanged);
    RaiseEvent(&event);
}

// 000d4490: 0 and null mean 0x100 and "".
void blKeyboardManager::ShowKeyboard(blKeyboardType type, u32 maxLength, const char* text, const char* hint)
{
    u32 length = 0x100;
    const char* shownText = "";
    const char* shownHint = "";
    if (maxLength != 0)
        length = maxLength;
    if (text != nullptr)
        shownText = text;
    if (hint != nullptr)
        shownHint = hint;
    BlKeyboardManager_RequestInput(m_pKeyboard, shownText, type, static_cast<int>(length), shownHint);
    blKeyboardEvent event(kBlEventKeyboardShown);
    RaiseEvent(&event);
}

// 000d4544
int blKeyboardManager::IsKeyboardShowing()
{
    return BlKeyboardManager_IsKeyboardVisible(m_pKeyboard);
}

// 000d4560
void blKeyboardManager::HideKeyboard()
{
    BlKeyboardManager_Dismiss(m_pKeyboard);
    blKeyboardEvent event(kBlEventKeyboardDismissed);
    RaiseEvent(&event);
}

// 000d45b8
const char* blKeyboardManager::GetCurrentKeyboardText()
{
    return BlKeyboardManager_Contents(m_pKeyboard);
}

// 000d45d4
const char* blKeyboardManager::GetLastKeyboardText()
{
    return m_lastText;
}
