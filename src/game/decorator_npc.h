// the npc decorator (decorator_npc.cpp).
#pragma once

#include "bl.h"
#include "character_wrapper.h"

class blEvent;
class blSceneObject;

class DNPC : public CharacterWrapper {
public:
    DNPC(ICharacter* decorated);
    ~DNPC() override;
    blSceneObject* GetSceneObject();
    void OnTouchNPC(blEvent* event);
    void ReturnNPC(blEvent* event);

    u32 m_touches; // +19c: taps while the npc has no children
};
CHECK_OFFSET(DNPC, m_touches, 0x19c);
