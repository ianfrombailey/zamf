// the vita layer's entry, for the launcher.
#pragma once

#include <string>

namespace port::vita {

const int kScreenWidth = 960;
const int kScreenHeight = 544;

int Run();
// a line in ux0:data/zamf/log.txt and on the tty.
void Log(const char* format, ...) __attribute__((format(printf, 1, 2)));
// waits until the log is on the card.
void FlushLog();
// what the heap, the system and (once vitaGL runs) vitaGL have free.
void LogMemory(const char* when, bool graphics);
// VitaGles.cpp: a frame ended, and the draws since the last call.
void CountFrame();
unsigned TakeDraws();

// VitaInput.cpp: the front touch panel and the buttons. active is false while a system dialog has them.
void StartInput();
void ReadInput(bool active);
// the stick's pointer, in screen pixels. false while it is hidden.
bool PointerAt(float& x, float& y);
// VitaPointer.cpp: draws the pointer over the frame.
void DrawPointer();

// VitaInstall.cpp: takes the game's files out of the player's apk if they are not there yet. what went wrong, or empty.
std::string InstallGame();

// VitaTrophies.cpp: installs the trophies at start, and unlocks those the game's achievements have reached.
void StartTrophies();
void UpdateTrophies();

// VitaFriends.cpp: friend codes as files. adds the codes in the friends folder, and keeps the player's own code.
void AddFriendFiles();
void SaveFriendCode();

}
