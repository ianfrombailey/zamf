// the vita's controls. the front panel's first finger is the game's touch, as on a phone. the buttons drive a pointer:
// left stick and d-pad move it, cross touches, the right stick drags the screen, circle is back, and the others press
// the hud's icons.
#include "PortGame.h"
#include "PortPad.h"
#include "PortVita.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/touch.h>

namespace port::vita {

namespace {

const float kDeadZone = 0.2f;
const float kPointerSpeed = 800.0f; // pixels a second at full push
const float kPadSpeed = 150.0f;     // the same for the held d-pad
const float kPadStep = 6.0f;        // pixels for one d-pad press
const float kDragSpeed = 900.0f;
const float kDragStart = 20.0f;     // past the 15 pixels a tap may move
const float kHideSeconds = 4.0f;
const unsigned kLoggedButtons = SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_SQUARE | SCE_CTRL_TRIANGLE |
    SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER | SCE_CTRL_SELECT | SCE_CTRL_START;

// what holds the game's one touch
enum class Holder {
    None,
    Finger,
    Cross,
    Drag,
    Icon,
};

SceTouchPanelInfo s_panel;
Holder s_holder;
float s_touchX;
float s_touchY;
int s_iconFrames;
unsigned s_buttons;
float s_x = kScreenWidth / 2.0f;
float s_y = kScreenHeight / 2.0f;
bool s_shown;
float s_idle;
unsigned long long s_lastTime;

void L_Down(Holder holder, float x, float y)
{
    s_holder = holder;
    s_touchX = x;
    s_touchY = y;
    static const char* const s_names[] = {"none", "finger", "cross", "drag", "icon"};
    Log("touch: %s at %.0f, %.0f", s_names[static_cast<int>(holder)], x, y);
    game::TouchDown(x, y);
}

void L_Move(float x, float y)
{
    if (x == s_touchX && y == s_touchY)
        return;
    s_touchX = x;
    s_touchY = y;
    game::TouchMove(x, y);
}

void L_Up()
{
    if (s_holder != Holder::None)
        game::TouchUp(s_touchX, s_touchY);
    s_holder = Holder::None;
}

// a stick past its dead zone, -1 to 1 each way, with fine control near the middle.
void L_Stick(unsigned char rawX, unsigned char rawY, float& x, float& y)
{
    x = (static_cast<float>(rawX) - 127.5f) / 112.0f; // vita sticks stop short of their full range
    y = (static_cast<float>(rawY) - 127.5f) / 112.0f;
    float length = std::sqrt(x * x + y * y);
    if (length <= kDeadZone) {
        x = y = 0.0f;
        return;
    }
    float push = std::min((length - kDeadZone) / (1.0f - kDeadZone), 1.0f);
    float scale = push * push / length;
    x *= scale;
    y *= scale;
}

// dev aid: ZAMF_PAD="frame:control:frames,..." holds a control (cross, lx+, ry-, ...) for some frames.
void L_ScriptedPad(SceCtrlData& data)
{
    static const char* s_script = getenv("ZAMF_PAD");
    static unsigned s_frame;
    if (s_script == nullptr)
        return;
    s_frame++;
    static const struct {
        const char* name;
        unsigned button;
    } s_names[] = {{"cross", SCE_CTRL_CROSS}, {"circle", SCE_CTRL_CIRCLE}, {"square", SCE_CTRL_SQUARE},
        {"triangle", SCE_CTRL_TRIANGLE}, {"l", SCE_CTRL_LTRIGGER}, {"r", SCE_CTRL_RTRIGGER},
        {"select", SCE_CTRL_SELECT}, {"start", SCE_CTRL_START}, {"left", SCE_CTRL_LEFT}, {"right", SCE_CTRL_RIGHT},
        {"up", SCE_CTRL_UP}, {"down", SCE_CTRL_DOWN}};
    for (const char* entry = s_script; entry != nullptr; entry = strchr(entry, ',')) {
        if (*entry == ',')
            entry++;
        unsigned start, length;
        char name[16];
        if (sscanf(entry, "%u:%15[^:]:%u", &start, name, &length) != 3 || s_frame < start || s_frame >= start + length)
            continue;
        if (s_frame == start)
            Log("pad: %s at frame %u", name, s_frame);
        for (const auto& item : s_names) {
            if (strcmp(item.name, name) == 0)
                data.buttons |= item.button;
        }
        unsigned char value = name[0] != 0 && name[1] != 0 && name[2] == '+' ? 255 : 0;
        if (strncmp(name, "lx", 2) == 0)
            data.lx = value;
        else if (strncmp(name, "ly", 2) == 0)
            data.ly = value;
        else if (strncmp(name, "rx", 2) == 0)
            data.rx = value;
        else if (strncmp(name, "ry", 2) == 0)
            data.ry = value;
    }
}

bool L_Finger(float& x, float& y)
{
    SceTouchData touch;
    memset(&touch, 0, sizeof(touch));
    if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1) < 0 || touch.reportNum == 0)
        return false;
    x = static_cast<float>(touch.report[0].x - s_panel.minAaX) * kScreenWidth /
        static_cast<float>(s_panel.maxAaX - s_panel.minAaX + 1);
    y = static_cast<float>(touch.report[0].y - s_panel.minAaY) * kScreenHeight /
        static_cast<float>(s_panel.maxAaY - s_panel.minAaY + 1);
    return true;
}

void L_Show()
{
    s_shown = true;
    s_idle = 0.0f;
}

// the right stick's drag: pushing right shows more of the right, so the touch goes left. at the screen's edge the
// touch lets go and starts over.
void L_Drag(float stickX, float stickY, float seconds)
{
    if (s_holder == Holder::None) {
        float x = s_shown ? s_x : kScreenWidth / 2.0f;
        float y = s_shown ? s_y : kScreenHeight / 2.0f;
        float length = std::sqrt(stickX * stickX + stickY * stickY);
        L_Down(Holder::Drag, x, y);
        L_Move(x - stickX / length * kDragStart, y - stickY / length * kDragStart);
        return;
    }
    float x = s_touchX - stickX * kDragSpeed * seconds;
    float y = s_touchY - stickY * kDragSpeed * seconds;
    L_Move(std::clamp(x, 0.0f, kScreenWidth - 1.0f), std::clamp(y, 0.0f, kScreenHeight - 1.0f));
    if (x != s_touchX || y != s_touchY)
        L_Up();
}

void L_PressIcons(unsigned pressed)
{
    static const struct {
        unsigned button;
        pad::Icon icon;
    } s_icons[] = {{SCE_CTRL_SQUARE, pad::Icon::Backpack}, {SCE_CTRL_TRIANGLE, pad::Icon::Goals},
        {SCE_CTRL_LTRIGGER, pad::Icon::Radio}, {SCE_CTRL_RTRIGGER, pad::Icon::Store},
        {SCE_CTRL_SELECT, pad::Icon::Map}, {SCE_CTRL_START, pad::Icon::Settings}};
    for (const auto& item : s_icons) {
        float x, y;
        if ((pressed & item.button) != 0 && pad::Find(item.icon, x, y)) {
            L_Down(Holder::Icon, x, y);
            s_iconFrames = 2;
            return;
        }
    }
}

}

void StartInput()
{
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    sceTouchGetPanelInfo(SCE_TOUCH_PORT_FRONT, &s_panel);
}

void ReadInput(bool active)
{
    unsigned long long now = sceKernelGetProcessTimeWide();
    float seconds = std::min(static_cast<float>(now - s_lastTime) / 1000000.0f, 0.1f);
    s_lastTime = now;

    SceCtrlData data;
    memset(&data, 0, sizeof(data));
    data.lx = data.ly = data.rx = data.ry = 128;
    sceCtrlPeekBufferPositive(0, &data, 1);
    L_ScriptedPad(data);
    unsigned pressed = data.buttons & ~s_buttons;
    s_buttons = data.buttons;

    if ((pressed & kLoggedButtons) != 0)
        Log("buttons: 0x%04x", pressed & kLoggedButtons);

    float x, y;
    bool finger = L_Finger(x, y);
    if (!active) {
        L_Up();
        return;
    }
    if (finger) {
        s_shown = false;
        if (s_holder != Holder::Finger) {
            L_Up();
            L_Down(Holder::Finger, x, y);
        } else {
            L_Move(x, y);
        }
        return;
    }
    if (s_holder == Holder::Finger)
        L_Up();
    if (s_holder == Holder::Icon && --s_iconFrames <= 0)
        L_Up();

    float moveX, moveY, dragX, dragY;
    L_Stick(data.lx, data.ly, moveX, moveY);
    L_Stick(data.rx, data.ry, dragX, dragY);
    moveX *= kPointerSpeed * seconds;
    moveY *= kPointerSpeed * seconds;
    static const struct {
        unsigned button;
        float x;
        float y;
    } s_pad[] = {{SCE_CTRL_LEFT, -1.0f, 0.0f}, {SCE_CTRL_RIGHT, 1.0f, 0.0f}, {SCE_CTRL_UP, 0.0f, -1.0f},
        {SCE_CTRL_DOWN, 0.0f, 1.0f}};
    for (const auto& item : s_pad) {
        float step = (pressed & item.button) != 0 ? kPadStep : (data.buttons & item.button) != 0 ? kPadSpeed * seconds
                                                                                                 : 0.0f;
        moveX += item.x * step;
        moveY += item.y * step;
    }
    s_idle += seconds;
    if (moveX != 0.0f || moveY != 0.0f || s_holder == Holder::Cross)
        L_Show();
    else if (s_idle > kHideSeconds)
        s_shown = false;
    s_x = std::clamp(s_x + moveX, 0.0f, kScreenWidth - 1.0f);
    s_y = std::clamp(s_y + moveY, 0.0f, kScreenHeight - 1.0f);

    if (s_holder == Holder::Cross) {
        L_Move(s_x, s_y);
        if ((data.buttons & SCE_CTRL_CROSS) == 0)
            L_Up();
    } else if (s_holder == Holder::None && (pressed & SCE_CTRL_CROSS) != 0) {
        // a hidden pointer is only shown: where it would touch cannot be seen
        if (s_shown)
            L_Down(Holder::Cross, s_x, s_y);
        L_Show();
    }
    bool dragging = dragX != 0.0f || dragY != 0.0f;
    if (s_holder == Holder::Drag && !dragging)
        L_Up();
    else if (dragging && (s_holder == Holder::None || s_holder == Holder::Drag))
        L_Drag(dragX, dragY, seconds);
    if (s_holder == Holder::None)
        L_PressIcons(pressed);
    if ((pressed & SCE_CTRL_CIRCLE) != 0)
        game::Key(4); // android's back key
}

bool PointerAt(float& x, float& y)
{
    x = s_x;
    y = s_y;
    return s_shown;
}

}
