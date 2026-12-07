#include "PortPad.h"
#include "PortGame.h"

#include "bl_eventmanager.h"
#include "bl_func.h"
#include "bl_app.h"
#include "bl_scenenode.h"
#include "bl_sceneobject.h"
#include "zombie_game.h"

namespace {

const int kIcons = static_cast<int>(port::pad::Icon::Count);

// a sprite's place the last time it was drawn
struct Drawn {
    blSceneObject* scene;
    blVec2 centre;
    unsigned frame;
};
Drawn s_drawn[kIcons];
unsigned s_frame = 1;

u32 L_Sprite(int icon)
{
    static const u32 s_sprites[kIcons] = {BlHash("inventory_btn"), BlHash("goals_btn"), BlHash("contacts_btn"),
        BlHash("premium_shop_btn"), BlHash("compass_btn"), BlHash("options_button_up")};
    return s_sprites[icon];
}

}

void PortPad_SpriteDrawn(blSceneObject* scene, u32 sprite, const blRect& rect)
{
    for (int i = 0; i < kIcons; i++) {
        if (L_Sprite(i) != sprite)
            continue;
        s_drawn[i].scene = scene;
        s_drawn[i].centre = {(rect.min.x + rect.max.x) / 2.0f, (rect.min.y + rect.max.y) / 2.0f};
        s_drawn[i].frame = s_frame;
        return;
    }
}

void PortPad_Frame()
{
    s_frame++;
}

namespace port::pad {

bool Find(Icon icon, float& x, float& y)
{
    const Drawn& drawn = s_drawn[static_cast<int>(icon)];
    if (drawn.frame != s_frame || !blSingleton<blEventManager>::Exists() || IGame::GetGrandParent() == nullptr)
        return false;
    // a touch there must land on the hud
    blEventManager* events = blSingleton<blEventManager>::Instance();
    blVec2 saved = events->m_touchPos;
    events->m_touchPos = drawn.centre;
    blSceneNode* node = events->FindChildUnderTouch(IGame::GetGrandParent()->GetNode());
    events->m_touchPos = saved;
    while (node != nullptr && node->GetObject() != drawn.scene)
        node = node->GetParentNode();
    if (node == nullptr)
        return false;
    game::LayoutToSurface(drawn.centre.x, drawn.centre.y, x, y);
    return true;
}

}
