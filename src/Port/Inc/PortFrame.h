// the frame rate. the original runs at 30 fps and counts frames in places (animations step one frame, bars fill by a
// fixed amount); at 60 fps those run on the frames that are a tick, 30 a second, and motion is scaled to the frame.
#pragma once

#include "Decomp.h"

// the shortest frame in ms: 33.3 at 30 fps, 0 where the display's refresh sets the pace.
f32 PortFrame_MinMs();
// a frame starts, ms after the last one.
void PortFrame_Begin(u32 ms);
// whether this frame is one of the original's. always, at 30 fps.
bool PortFrame_Tick();
// the frame's length against the original's: 1 at 30 fps, about 0.5 at 60, never more than 1.
f32 PortFrame_Scale();
