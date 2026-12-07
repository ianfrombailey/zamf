// port policy switches the decompiled game code asks. the android build behaves as if each one returned true.
#pragma once

// the real money store (gold and cash packs, free offers): off on the ports, which are earn-only. energy bought
// with earned gold stays.
bool PortConfig_RealMoneyStore();

// the friends page intro text, or nullptr for the original facebook / google+ text. the ports have friend codes
// and the local network instead.
const char* PortConfig_FriendsIntroText();

// the friends page text while the friend list is empty, or nullptr for the original "Refreshing Friends ...".
const char* PortConfig_EmptyFriendsText();

// the facebook buttons (friends page sign in, settings log in, help page link): off on the ports, which have no
// facebook.
bool PortConfig_Facebook();

// the settings "More Games" button (glu cross promotion): off on the ports.
bool PortConfig_MoreGames();
