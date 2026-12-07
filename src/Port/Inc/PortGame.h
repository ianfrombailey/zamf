// the neutral driver that stands in for BlammoOpenGLES20SurfaceView and BlammoRenderer's frame loop. platform
// layers call these on the gl thread.
#pragma once

#include <string>

namespace port::game {

struct StartInfo {
    int width; // surface pixels
    int height;
    std::string language; // ios style, as AJTDeviceInfo.GetiOSCompatibleDeviceLanguage gave it
};

void Start(const StartInfo& info);
// one onDrawFrame: queued touches, update, render. the platform presents after it.
void Frame();
void Pause();
void Resume();
void Destroy();

// a single pointer in surface pixels, y down. the touch rules are BlammoOpenGLES20SurfaceView's.
void TouchDown(float x, float y);
void TouchMove(float x, float y);
void TouchUp(float x, float y);
// the game's layout (1280 or 768 units across the tighter side, y up) to surface pixels.
void LayoutToSurface(float layoutX, float layoutY, float& x, float& y);
// android key codes go to the game as AndroidEvent (4 is back).
void Key(int androidKeyCode);

}
