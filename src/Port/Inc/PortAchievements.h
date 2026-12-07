// the game's achievement list, for a platform with trophies of its own.
#pragma once

namespace port::achievements {

// 0 until a game is loaded.
int Count();
// by its place in achievements.zfac.
bool Done(int index);

}
