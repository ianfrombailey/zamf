// a friend npc's decorator (decorator_friend.cpp): an npc that stands in for one of the player's friends.
#pragma once

#include "bl.h"
#include "character_wrapper.h"

class DFriend : public CharacterWrapper {
public:
    DFriend(ICharacter* decorated, u32 friendId);
    ~DFriend() override;
    u32 GetFriendID();

    u32 m_friendId; // 0x19c
};
