// the vita layer's entry, for the launcher.
#pragma once

namespace port::vita {

const int kScreenWidth = 960;
const int kScreenHeight = 544;

int Run();
// a line in ux0:data/zamf/log.txt and on the tty.
void Log(const char* format, ...) __attribute__((format(printf, 1, 2)));
// what free main memory, cdram and the newlib heap hold, in one log line.
void LogMemory(const char* when);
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

// VitaFriends.cpp: friend codes as files. adds the codes in the friends folder, and keeps the player's own code.
void AddFriendFiles();
void SaveFriendCode();

}
