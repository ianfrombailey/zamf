#include "decorator_friend.h"
#include "Decomp.h"

// 0017651c
DFriend::DFriend(ICharacter* decorated, u32 friendId) : CharacterWrapper(decorated)
{
    m_friendId = friendId;
}

// 0017655c (0017659c deleting)
DFriend::~DFriend() {}

// 001765bc
u32 DFriend::GetFriendID()
{
    return m_friendId;
}
