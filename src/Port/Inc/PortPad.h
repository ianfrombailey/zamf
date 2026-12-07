// the hud icons, for a platform whose buttons press them.
#pragma once

#include "Decomp.h"

class blSceneObject;
struct blRect;

namespace port::pad {

enum class Icon {
    Backpack,
    Goals,
    Radio,
    Store,
    Map,
    Settings,
    Count,
};

// where to touch the icon, in surface pixels. false when it is not on screen or something covers it.
bool Find(Icon icon, float& x, float& y);

}

// from blRenderManager for each 2d scene sprite it draws; rect is what a touch on the sprite is checked against.
void PortPad_SpriteDrawn(blSceneObject* scene, u32 sprite, const blRect& rect);
// once per frame, before the game draws.
void PortPad_Frame();
