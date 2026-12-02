// events the bloo objects raise to their listeners. ARM size 0xc.
#pragma once

#include "bl.h"

class blGameObject;

class blEvent {
public:
    // 000c07b8: only the user data is cleared.
    blEvent() { m_pUserData = nullptr; }

    // 000dcc34
    blEvent(u32 type, blGameObject* sender)
    {
        m_pSender = sender;
        m_type = type;
        m_pUserData = nullptr;
    }

    blGameObject* m_pSender; // 0x00
    u32 m_type;              // 0x04
    void* m_pUserData;       // 0x08: the listener's user data, set while it is called
};

// raised when a 2d scene object starts an animation (0x12d). ARM size 0x1c.
class blAnimationEvent : public blEvent {
public:
    // 000ed658
    blAnimationEvent(u32 type, u32 animation, u32 frame, u32 frameCount, blGameObject* sender, f32 unknown)
    {
        m_pSender = sender;
        m_animation = animation;
        m_type = type;
        m_frame = frame;
        m_frameCount = frameCount;
        m_unknown18 = unknown;
    }

    u32 m_animation;  // 0x0c
    u32 m_frame;      // 0x10
    u32 m_frameCount; // 0x14
    f32 m_unknown18;  // 0x18
};
