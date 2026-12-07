#include "PortFrame.h"

#include <algorithm>
#include <cstdlib>

static const f32 kOriginalMs = 1000.0f / 30.0f;

static bool s_tick = true;
static f32 s_scale = 1.0f;
static f32 s_waited; // ms toward the next tick

// the vita runs at 60 fps. dev aid: ZAMF_60FPS=1 does the same elsewhere, ZAMF_60FPS=0 turns it off.
static bool L_Sixty()
{
    static const bool s_sixty = [] {
        const char* env = getenv("ZAMF_60FPS");
        if (env != nullptr)
            return env[0] == '1';
#ifdef __vita__
        return true;
#else
        return false;
#endif
    }();
    return s_sixty;
}

f32 PortFrame_MinMs()
{
    return L_Sixty() ? 0.0f : kOriginalMs;
}

void PortFrame_Begin(u32 ms)
{
    if (!L_Sixty())
        return;
    s_scale = static_cast<f32>(ms) / kOriginalMs;
    s_scale = std::clamp(s_scale, 0.1f, 1.0f);
    s_waited += static_cast<f32>(ms);
    // a few ms early is on time, or a tick would slip a whole frame whenever two frames measure 33 ms
    s_tick = s_waited >= kOriginalMs - 5.0f;
    if (!s_tick)
        return;
    s_waited -= kOriginalMs;
    // a long frame is one tick, as in the original
    if (s_waited > kOriginalMs)
        s_waited = 0.0f;
}

bool PortFrame_Tick()
{
    return s_tick;
}

f32 PortFrame_Scale()
{
    return s_scale;
}
