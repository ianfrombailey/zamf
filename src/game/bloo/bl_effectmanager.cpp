#include "bl_effectmanager.h"

#include "bl_app.h"
#include "bl_scenenode.h"
#include "bl_graphics.h"
#include "bl_random.h"
#include "bl_timer.h"
#include "bl_tweener.h"
#include "bl_rendermanager.h"
#include "bl_objectmanager.h"
#include "bl_eventmanager.h"
#include "bl_soundmanager.h"

u32 blEffectManager::kDefaultButtonSound = BlHash("ZAMF_PrimaryButton.wav");

// 000c3d74
blEffectManager::SButtonInfo::SButtonInfo()
{
    BlMemZero(static_cast<void*>(this), sizeof(*this));
}

// 000c6e70
blEffectManager::SButtonInfo& blEffectManager::SButtonInfo::operator=(const SButtonInfo& other)
{
    pObject = other.pObject;
    pLinked = other.pLinked;
    sprite = other.sprite;
    downSprite = other.downSprite;
    upColour = other.upColour;
    downColour = other.downColour;
    callback = other.callback;
    isAnimation = other.isAnimation;
    enabled = other.enabled;
    type = other.type;
    name = other.name;
    over = other.over;
    unknown38 = other.unknown38;
    unknown3C = other.unknown3C;
    sound = other.sound;
    pUserData = other.pUserData;
    return *this;
}

// 000c3e30
blEffectManager::SCustomButtonInfo::SCustomButtonInfo()
{
    BlMemZero(static_cast<void*>(this), sizeof(*this));
}

// 000c4084: listens to the root's touch up and move to release buttons.
blEffectManager::blEffectManager()
{
    m_pActiveButton = nullptr;
    m_pActiveCustom = nullptr;
    m_customReleased = 0;
    m_pTextHalo = TextHalo_Create();
    m_atlas = 0;
    m_material = 0;
    m_buttonCount = 0;
    m_customButtonCount = 0;
    m_ghostCount = 0;
    IGame::GetGrandParent()->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpGrandParent);
    IGame::GetGrandParent()->AddEventCallback(0x65, this, &blEffectManager::OnTouchUpGrandParent, nullptr);
    IGame::GetGrandParent()->RemoveEventCallback(0x66, this, &blEffectManager::OnTouchOffButton);
    IGame::GetGrandParent()->AddEventCallback(0x66, this, &blEffectManager::OnTouchOffButton, nullptr);
}

// 000c4204: a custom button's linked object is looked up in the plain buttons by the group index (as in the
// original).
blEffectManager::~blEffectManager()
{
    for (u32 i = 0; i < m_buttonCount; i++) {
        m_buttons[i].pObject->RemoveEventCallback(1, this, &blEffectManager::OnObjectDestroyed);
        if (m_buttons[i].pLinked != nullptr)
            m_buttons[i].pLinked->RemoveEventCallback(1, this, &blEffectManager::OnObjectDestroyed);
    }
    m_buttonCount = 0;
    for (u32 i = 0; i < m_customButtonCount; i++) {
        for (u32 j = 0; j < m_customButtons[i].count; j++) {
            blSceneObject* object = m_customButtons[i].buttons[j].pObject;
            object->RemoveEventCallback(100, this, &blEffectManager::OnTouchDownCustomButton);
            object->RemoveEventCallback(500, this, &blEffectManager::OnTouchDownCustomButton);
            object->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton);
            object->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton);
            m_customButtons[i].buttons[j].pObject->RemoveEventCallback(1, this, &blEffectManager::OnObjectDestroyed);
            if (m_customButtons[i].buttons[j].pLinked != nullptr) {
                blSceneObject* linked = m_customButtons[i].buttons[j].pLinked;
                linked->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton);
                linked->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton);
                m_buttons[i].pLinked->RemoveEventCallback(1, this, &blEffectManager::OnObjectDestroyed);
            }
        }
    }
    m_customButtonCount = 0;
    m_pActiveButton = nullptr;
    m_pActiveCustom = nullptr;
    m_ghostCount = 0;
    IGame::GetGrandParent()->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpGrandParent);
    IGame::GetGrandParent()->RemoveEventCallback(0x66, this, &blEffectManager::OnTouchOffButton);
    TextHalo_Destroy(m_pTextHalo);
}

// 000c45f0
void blEffectManager::Init(u32 atlas, u32 material)
{
    m_atlas = atlas;
    m_material = material;
}

// stops listening to the pressed button's release, over and off events.
static void L_RemoveActiveCallbacks(blEffectManager* manager, blSceneObject* object)
{
    object->RemoveEventCallback(0x65, manager, &blEffectManager::OnTouchUpButton);
    object->RemoveEventCallback(0x1f5, manager, &blEffectManager::OnTouchUpButton);
    object->RemoveEventCallback(0x1f7, manager, &blEffectManager::OnTouchOverButton);
    object->RemoveEventCallback(0x1f8, manager, &blEffectManager::OnTouchOffButton);
    object->RemoveEventCallback(0x66, manager, &blEffectManager::OnTouchOverButton);
}

// 000c4608
void blEffectManager::ClearActiveButtonCB()
{
    if (m_pActiveButton == nullptr)
        return;
    if (m_pActiveButton->pObject != nullptr)
        L_RemoveActiveCallbacks(this, m_pActiveButton->pObject);
    if (m_pActiveButton->pLinked != nullptr)
        L_RemoveActiveCallbacks(this, m_pActiveButton->pLinked);
}

// 000c4e10: the first disabled button of the object with that sprite.
void blEffectManager::EnableButton(blSceneObject* object, u32 sprite)
{
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].enabled != 0)
            continue;
        if (m_buttons[i].pObject == object && m_buttons[i].sprite == sprite) {
            m_buttons[i].enabled = 1;
            ShowButton(object, sprite);
            return;
        }
    }
}

// 000c4edc: without hide only the first match is disabled, and it stays drawn.
void blEffectManager::DisableButton(blSceneObject* object, u32 sprite, int hide)
{
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].enabled == 0)
            continue;
        if (m_buttons[i].pObject == object && m_buttons[i].sprite == sprite) {
            if (m_pActiveButton == &m_buttons[i]) {
                ClearActiveButtonCB();
                m_pActiveButton = nullptr;
            }
            m_buttons[i].enabled = 0;
            if (hide == 0)
                return;
            HideButton(object, sprite);
        }
    }
}

// 000c4fec
void blEffectManager::HideButton(blSceneObject* object, u32 sprite)
{
    SButtonInfo* button = nullptr;
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].pObject == object && m_buttons[i].sprite == sprite) {
            button = &m_buttons[i];
            break;
        }
    }
    if (button == nullptr)
        return;
    if (button->isAnimation == 0) {
        button->pObject->HideBl2DSprite(button->sprite);
        button->pObject->HideBl2DSprite(button->downSprite);
    } else {
        button->pObject->SetVisible(0);
    }
}

// shows a button's up state.
static void L_ShowUp(blEffectManager::SButtonInfo* button)
{
    button->pObject->SetVisible(1);
    if (button->type == 2)
        button->pObject->SetColour(button->sprite, 0xffffffff);
    else
        button->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, button->sprite, 0);
}

// 000c50b4
void blEffectManager::ShowButton(blSceneObject* object, u32 sprite)
{
    SButtonInfo* button = nullptr;
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].pObject == object && m_buttons[i].sprite == sprite) {
            button = &m_buttons[i];
            break;
        }
    }
    if (button == nullptr)
        return;
    if (button->isAnimation == 0) {
        button->pObject->HideBl2DSprite(button->downSprite);
        button->pObject->ShowBl2DSprite(button->sprite, 0);
    } else {
        L_ShowUp(button);
    }
}

// 000c55c0: the first button with that name (none: past the end, as in the original).
void blEffectManager::EnableButton(u32 name)
{
    u32 i = 0;
    while (true) {
        if (i >= m_buttonCount)
            return;
        if (m_buttons[i].name == name)
            break;
        i++;
    }
    m_buttons[i].enabled = 1;
    ShowButton(name);
}

// 000c5634
void blEffectManager::DisableButton(u32 name, int hide)
{
    u32 i = 0;
    while (true) {
        if (i >= m_buttonCount)
            return;
        if (m_buttons[i].name == name)
            break;
        i++;
    }
    if (m_pActiveButton == &m_buttons[i]) {
        ClearActiveButtonCB();
        m_pActiveButton = nullptr;
    }
    m_buttons[i].enabled = 0;
    if (hide == 0)
        return;
    HideButton(name);
}

// 000c56ec: the linked object goes with it.
void blEffectManager::HideButton(u32 name)
{
    SButtonInfo* button = nullptr;
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].name == name) {
            button = &m_buttons[i];
            break;
        }
    }
    if (button == nullptr)
        return;
    if (button->isAnimation == 0) {
        button->pObject->HideBl2DSprite(button->sprite);
        button->pObject->HideBl2DSprite(button->downSprite);
        if (button->pLinked != nullptr)
            button->pLinked->HideBl2DSprite(button->downSprite);
    } else {
        button->pObject->SetVisible(0);
        if (button->pLinked != nullptr)
            button->pLinked->SetVisible(0);
    }
}

// 000c57c0
void blEffectManager::ShowButton(u32 name)
{
    SButtonInfo* button = nullptr;
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].name == name) {
            button = &m_buttons[i];
            break;
        }
    }
    if (button == nullptr)
        return;
    if (button->isAnimation == 0) {
        button->pObject->ShowBl2DSprite(button->sprite, 0);
        button->pObject->HideBl2DSprite(button->downSprite);
    } else {
        L_ShowUp(button);
    }
}

// 000dcdc0: the same button with a different callback (equal callbacks do not count).
int blEffectManager::compareButton(const SButtonInfo& a, const SButtonInfo& b) const
{
    if (a.type != b.type || a.pObject != b.pObject || a.sprite != b.sprite || a.downSprite != b.downSprite)
        return 0;
    if (a.callback == b.callback)
        return 0;
    return a.isAnimation == b.isAnimation ? 1 : 0;
}

// the sprite carried by a 2d scene sprite event (other touch events have no such field; the original reads it
// anyway).
static u32 L_EventSprite(blEvent* event)
{
    // port: read only from 2d scene sprite events; the original's read past a plain touch event gives stack
    // junk, which never matches a sprite.
    if (event->m_type < 0x1f4 || event->m_type > 0x1f8)
        return 0;
    return static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
}

// 000c60c8: presses the first enabled button of the touched object that matches; it then follows the release,
// over and off events.
void blEffectManager::OnTouchDownButton(blEvent* event)
{
    if (m_pActiveButton != nullptr || m_buttonCount == 0)
        return;
    SButtonInfo* pressed = nullptr;
    for (u32 i = 0; i < m_buttonCount; i++) {
        if (m_buttons[i].pObject != event->m_pSender || m_buttons[i].enabled == 0)
            continue;
        bool otherSprite = m_buttons[i].isAnimation == 0 && m_buttons[i].sprite != L_EventSprite(event) &&
            m_buttons[i].downSprite != L_EventSprite(event) && m_buttons[i].name != 0xffffffff;
        if (!otherSprite) {
            pressed = &m_buttons[i];
            break;
        }
    }
    if (pressed == nullptr)
        return;
    if (pressed->isAnimation == 0) {
        pressed->pObject->HideBl2DSprite(pressed->sprite);
        pressed->pObject->ShowBl2DSprite(pressed->downSprite, 0);
        if (pressed->name == 0xffffffff) {
            pressed->pObject->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpButton);
            pressed->pObject->AddEventCallback(0x65, this, &blEffectManager::OnTouchUpButton, pressed->pUserData);
        }
        pressed->pObject->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpButton);
        pressed->pObject->AddEventCallback(0x1f5, this, &blEffectManager::OnTouchUpButton, pressed->pUserData);
        pressed->pObject->RemoveEventCallback(0x1f8, this, &blEffectManager::OnTouchOffButton);
        pressed->pObject->AddEventCallback(0x1f8, this, &blEffectManager::OnTouchOffButton, pressed->pUserData);
    } else {
        if (pressed->type == 2)
            pressed->pObject->SetColour(pressed->downSprite, 0xffffffff);
        else
            pressed->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, pressed->downSprite, 0);
        pressed->pObject->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpButton);
        pressed->pObject->AddEventCallback(0x65, this, &blEffectManager::OnTouchUpButton, pressed->pUserData);
        pressed->pObject->RemoveEventCallback(0x66, this, &blEffectManager::OnTouchOverButton);
        pressed->pObject->AddEventCallback(0x66, this, &blEffectManager::OnTouchOverButton, pressed->pUserData);
    }
    m_pActiveButton = pressed;
}

// 000c643c: a release on the pressed button plays its sound and calls it (when enabled).
void blEffectManager::OnTouchUpButton(blEvent* event)
{
    if (m_pActiveButton == nullptr || m_pActiveButton->pObject != event->m_pSender)
        return;
    SButtonInfo* button = m_pActiveButton;
    if (button->isAnimation == 0) {
        if (event != nullptr && L_EventSprite(event) != button->downSprite && button->name != 0xffffffff)
            return;
        button->pObject->HideBl2DSprite(button->downSprite);
        button->pObject->ShowBl2DSprite(button->sprite, 0);
        if (button->name == 0xffffffff)
            button->pObject->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpButton);
        button->pObject->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpButton);
        button->pObject->RemoveEventCallback(0x1f8, this, &blEffectManager::OnTouchOffButton);
    } else if (button->type == 2 || button->type == 4) {
        button->pObject->SetColour(button->sprite, 0xffffffff);
    } else {
        button->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, button->sprite, 0);
    }
    event->m_pUserData = button->pUserData;
    if (button->enabled != 0) {
        if (button->sound != 0)
            blSoundManager::Instance()->Play(button->sound, 0, 0);
        button->callback.Call(event);
    }
    ClearActiveButtonCB();
    m_pActiveButton = nullptr;
}

// 000c6640: the touch came back onto the pressed button.
void blEffectManager::OnTouchOverButton(blEvent* event)
{
    if (m_pActiveButton == nullptr || m_pActiveButton->pObject != event->m_pSender)
        return;
    SButtonInfo* button = m_pActiveButton;
    button->over = 1;
    if (button->isAnimation == 0) {
        if (event == nullptr || L_EventSprite(event) == button->sprite) {
            button->pObject->RemoveEventCallback(0x1f8, this, &blEffectManager::OnTouchOffButton);
            button->pObject->AddEventCallback(0x1f8, this, &blEffectManager::OnTouchOffButton, nullptr);
            button->pObject->RemoveEventCallback(0x1f7, this, &blEffectManager::OnTouchOverButton);
            button->pObject->HideBl2DSprite(button->sprite);
            button->pObject->ShowBl2DSprite(button->downSprite, 0);
        }
    } else if (button->type == 2 || button->type == 4) {
        button->pObject->SetColour(button->downSprite, 0xffffffff);
    } else {
        button->pObject->SetAnimState(blSceneObject::kBl2DAnimState0, button->downSprite, 0);
    }
}

// 000c67d4: the touch left the pressed button; the over flag eats one off event.
void blEffectManager::OnTouchOffButton(blEvent* event)
{
    if (m_pActiveButton == nullptr)
        return;
    SButtonInfo* button = m_pActiveButton;
    if (button->over != 0) {
        button->over = 0;
        return;
    }
    if (button->isAnimation == 0) {
        if (event->m_pSender != IGame::GetGrandParent() &&
            (event == nullptr || L_EventSprite(event) == button->downSprite)) {
            button->pObject->RemoveEventCallback(0x1f8, this, &blEffectManager::OnTouchOffButton);
            button->pObject->RemoveEventCallback(0x1f7, this, &blEffectManager::OnTouchOverButton);
            button->pObject->AddEventCallback(0x1f7, this, &blEffectManager::OnTouchOverButton, nullptr);
            button->pObject->HideBl2DSprite(button->downSprite);
            button->pObject->ShowBl2DSprite(button->sprite, 0);
        }
    } else if (button->type == 2) {
        button->pObject->SetColour(button->sprite, 0xffffffff);
    } else {
        button->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, button->sprite, 0);
    }
}

// stops a button's listening before it is removed.
static void L_ForgetButton(blEffectManager* manager, blEffectManager::SButtonInfo& button)
{
    blSceneObject* object = button.pObject;
    object->RemoveEventCallback(100, manager, &blEffectManager::OnTouchDownButton);
    object->RemoveEventCallback(500, manager, &blEffectManager::OnTouchDownButton);
    if (button.pObject != nullptr)
        button.pObject->RemoveEventCallback(1, manager, &blEffectManager::OnObjectDestroyed);
    if (button.pLinked != nullptr)
        button.pLinked->RemoveEventCallback(1, manager, &blEffectManager::OnObjectDestroyed);
}

// 000c51b0: the first button of the object with that sprite (none: past the end).
void blEffectManager::RemoveButton(blSceneObject* object, u32 sprite)
{
    u32 i = 0;
    while (true) {
        if (i >= m_buttonCount)
            return;
        if (m_buttons[i].pObject == object && m_buttons[i].sprite == sprite)
            break;
        i++;
    }
    if (m_pActiveButton == &m_buttons[i]) {
        ClearActiveButtonCB();
        m_pActiveButton = nullptr;
    }
    L_ForgetButton(this, m_buttons[i]);
    m_buttons[i].callback.Clear();
    m_buttons.RemoveAt(i);
    m_buttonCount--;
}

// 000c53b4
void blEffectManager::RemoveButton(u32 name)
{
    u32 i = 0;
    while (true) {
        if (i >= m_buttonCount)
            return;
        if (m_buttons[i].name == name)
            break;
        i++;
    }
    L_ForgetButton(this, m_buttons[i]);
    if (m_pActiveButton == &m_buttons[i]) {
        ClearActiveButtonCB();
        m_pActiveButton = nullptr;
    }
    m_buttons[i].callback.Clear();
    m_buttons.RemoveAt(i);
    m_buttonCount--;
}

// 000c58a0: every group with that name. a linked object's destroy listener is looked up in the plain buttons
// (as in the original).
void blEffectManager::RemoveCButton(u32 name)
{
    for (u32 i = 0; i < m_customButtonCount; i++) {
        if (m_customButtons[i].name != name)
            continue;
        for (u32 j = 0; j < m_customButtons[i].count; j++) {
            blSceneObject* object = m_customButtons[i].buttons[j].pObject;
            object->RemoveEventCallback(100, this, &blEffectManager::OnTouchDownCustomButton);
            object->RemoveEventCallback(500, this, &blEffectManager::OnTouchDownCustomButton);
            object->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton);
            object->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton);
            m_customButtons[i].buttons[j].pObject->RemoveEventCallback(1, this, &blEffectManager::OnObjectDestroyed);
            if (m_customButtons[i].buttons[j].pLinked != nullptr) {
                blSceneObject* linked = m_customButtons[i].buttons[j].pLinked;
                linked->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton);
                linked->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton);
                m_buttons[i].pLinked->RemoveEventCallback(1, this, &blEffectManager::OnObjectDestroyed);
            }
        }
        if (m_pActiveCustom == &m_customButtons[i])
            m_pActiveCustom = nullptr;
        m_customButtons.RemoveAt(i);
        m_customButtonCount--;
    }
}

// 000c6cc0: drops every button and group that uses the object.
void blEffectManager::OnObjectDestroyed(blEvent* event)
{
    bool removed = true;
    while (removed) {
        removed = false;
        for (u32 i = 0; i < m_buttonCount; i++) {
            if (m_buttons[i].pObject == event->m_pSender || m_buttons[i].pLinked == event->m_pSender) {
                RemoveButton(m_buttons[i].pObject, m_buttons[i].sprite);
                removed = true;
                break;
            }
        }
    }
    while (true) {
        removed = false;
        for (u32 i = 0; i < m_customButtonCount; i++) {
            for (u32 j = 0; j < m_customButtons[i].count; j++) {
                SButtonInfo& button = m_customButtons[i].buttons[j];
                if (button.pObject == event->m_pSender || button.pLinked == event->m_pSender) {
                    RemoveCButton(m_customButtons[i].name);
                    removed = true;
                    break;
                }
            }
            if (removed)
                break;
        }
        if (!removed)
            return;
    }
}

// a custom group member back to its up state.
static void L_CustomUp(blEffectManager::SButtonInfo* button)
{
    if (button->isAnimation == 0) {
        if (button->type == 3) {
            button->pObject->ColourBl2DSprite(button->sprite, button->upColour);
        } else {
            button->pObject->HideBl2DSprite(button->downSprite);
            button->pObject->ShowBl2DSprite(button->sprite, 0);
        }
    } else if (button->pLinked == nullptr) {
        if (button->type == 2 || button->type == 4)
            button->pObject->SetColour(button->upColour, 0xffffffff);
        else
            button->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, button->sprite, 0);
    } else {
        button->pLinked->SetVisible(0);
        button->pObject->SetVisible(1);
    }
}

// 000c696c: a release anywhere lets go of the pressed button (without calling it) or of the pressed group (whose
// members are all called).
void blEffectManager::OnTouchUpGrandParent(blEvent* event)
{
    if (m_pActiveButton == nullptr || m_pActiveButton->type == 0) {
        if (m_pActiveCustom != nullptr) {
            for (u32 i = 0; i < m_pActiveCustom->count; i++) {
                SButtonInfo* button = &m_pActiveCustom->buttons[i];
                button->pObject->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton);
                button->pObject->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton);
                L_CustomUp(button);
                if (button->enabled != 0)
                    button->callback.Call(event);
            }
            blCustomButtonEvent released(0x3e9, m_pActiveCustom->pUserData, nullptr);
            m_pActiveCustom->callback2.Call(&released);
            m_pActiveCustom = nullptr;
        }
    } else {
        ClearActiveButtonCB();
        SButtonInfo* button = m_pActiveButton;
        if (button->isAnimation == 0) {
            if (button->name == 0xffffffff) {
                button->pObject->RemoveEventCallback(100, this, &blEffectManager::OnTouchDownButton);
                button->pObject->AddEventCallback(100, this, &blEffectManager::OnTouchDownButton, nullptr);
            }
            button->pObject->RemoveEventCallback(500, this, &blEffectManager::OnTouchDownButton);
            button->pObject->AddEventCallback(500, this, &blEffectManager::OnTouchDownButton, nullptr);
            button->pObject->HideBl2DSprite(button->downSprite);
            button->pObject->ShowBl2DSprite(button->sprite, 0);
        } else if (button->type == 2 || button->type == 4) {
            button->pObject->SetColour(button->sprite, 0xffffffff);
        } else {
            button->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, button->sprite, 0);
        }
        m_pActiveButton = nullptr;
    }
    m_pActiveButton = nullptr;
}

// 000c5b6c: presses every member of the first group with an enabled member under the touch.
void blEffectManager::OnTouchDownCustomButton(blEvent* event)
{
    if (m_pActiveButton != nullptr || m_pActiveCustom != nullptr || m_customButtonCount == 0)
        return;
    m_customReleased = 0;
    SCustomButtonInfo* group = nullptr;
    for (u32 i = 0; i < m_customButtonCount; i++) {
        for (u32 j = 0; j < m_customButtons[i].count; j++) {
            SButtonInfo& button = m_customButtons[i].buttons[j];
            if (button.pObject == event->m_pSender && button.enabled != 0 &&
                (button.isAnimation != 0 || event == nullptr || L_EventSprite(event) == button.sprite)) {
                group = &m_customButtons[i];
                i = m_customButtonCount;
                break;
            }
        }
    }
    if (group == nullptr)
        return;
    m_pActiveCustom = group;
    for (u32 i = 0; i < group->count; i++) {
        SButtonInfo* button = &group->buttons[i];
        if (button->isAnimation == 0) {
            if (button->type == 3) {
                button->pObject->ColourBl2DSprite(button->sprite, button->downColour);
            } else {
                button->pObject->HideBl2DSprite(button->sprite);
                button->pObject->ShowBl2DSprite(button->downSprite, 0);
            }
            button->pObject->RemoveEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton);
            button->pObject->AddEventCallback(0x1f5, this, &blEffectManager::OnTouchUpCustomButton, event->m_pUserData);
        } else {
            if (button->pLinked == nullptr) {
                if (button->type == 2 || button->type == 4)
                    button->pObject->SetColour(button->downColour, 0xffffffff);
                else
                    button->pObject->SetAnimState(blSceneObject::kBl2DAnimState1, button->downSprite, 0);
            } else {
                button->pObject->SetVisible(0);
                button->pLinked->SetVisible(1);
            }
            button->pObject->RemoveEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton);
            button->pObject->AddEventCallback(0x65, this, &blEffectManager::OnTouchUpCustomButton, event->m_pUserData);
        }
    }
    blCustomButtonEvent pressed(1000, m_pActiveCustom->pUserData, nullptr);
    m_pActiveCustom->callback1.Call(&pressed);
}

// 000c5e68: a release on a member of the pressed group calls every member, then the group.
void blEffectManager::OnTouchUpCustomButton(blEvent* event)
{
    if (m_pActiveCustom == nullptr || m_customReleased != 0)
        return;
    SButtonInfo* hit = nullptr;
    for (u32 i = 0; i < m_pActiveCustom->count && hit == nullptr; i++) {
        SButtonInfo* button = &m_pActiveCustom->buttons[i];
        if (button->isAnimation == 0) {
            if (event != nullptr && L_EventSprite(event) == button->downSprite)
                hit = button;
        } else if (button->pLinked == nullptr) {
            if (button->pObject == event->m_pSender)
                hit = button;
        } else if (button->pLinked == event->m_pSender) {
            hit = button;
        }
    }
    if (hit == nullptr)
        return;
    for (u32 i = 0; i < m_pActiveCustom->count; i++) {
        SButtonInfo* button = &m_pActiveCustom->buttons[i];
        L_CustomUp(button);
        if (button->enabled != 0)
            button->callback.Call(event);
    }
    blCustomButtonEvent released(0x3e9, m_pActiveCustom->pUserData, nullptr);
    m_pActiveCustom->callback2.Call(&released);
    if (m_pActiveCustom->hasRelease != 0) {
        blCustomButtonEvent third(0x3ea, m_pActiveCustom->pUserData, nullptr);
        released = third;
        m_pActiveCustom->callback3.Call(&released);
    }
    m_customReleased = 1;
}

// 000c4820: a faint copy of the object in the world, kept until the object goes.
void blEffectManager::AddGhost(blSceneObject* object)
{
    SGhostInfo ghost;
    ghost.pObject = object;
    blSceneObject* copy = object->Duplicate();
    ghost.pCopy = copy;
    copy->SetAlpha(0.25f);
    copy->SetTouchable(0);
    copy->SetPersistent(1);
    IGame::GetWorldObject()->GetNode()->AddChild(copy);
    m_ghosts[m_ghostCount++] = ghost;
    object->AddEventCallback(1, this, &blEffectManager::OnGhostObjectDestroyed, nullptr);
}

// 000c48ec
void blEffectManager::OnGhostObjectDestroyed(blEvent* event)
{
    u32 i = 0;
    while (true) {
        if (i >= m_ghostCount)
            return;
        if (m_ghosts[i].pObject == event->m_pSender)
            break;
        i++;
    }
    if (m_ghosts[i].pCopy != nullptr) {
        blObjectManager::Instance()->PrepareToDelete(m_ghosts[i].pCopy);
        m_ghosts[i].pCopy = nullptr;
    }
    m_ghosts.RemoveAt(i);
    m_ghostCount--;
}

// 000c49b0: draws the text halos and keeps each ghost on its object (in world space, 2.5 off).
void blEffectManager::Update()
{
    blRenderManager* renderManager = blRenderManager::Instance();
    blVec2 origin = {0.0f, 0.0f};
    TextHalo_Update(m_pTextHalo, origin);
    TextHalo_Render(m_pTextHalo, renderManager->GetFontRenderer(), renderManager->GetSpriteRenderer(),
        renderManager->GetFont(m_atlas), renderManager->GetMaterial(m_material), nullptr, nullptr, 0.0f);
    blSceneObject* world = IGame::GetWorldObject();
    if (world == nullptr)
        return;
    blVec2 half = {world->GetRealWidth() * 0.5f, BlAbs(world->GetRealHeight()) * 0.5f};
    for (u32 i = 0; i < m_ghostCount; i++) {
        blVec2 position = m_ghosts[i].pObject->GetWorldPos(1);
        position.x = position.x - half.x;
        position.y = position.y - half.y;
        position.x = position.x + 2.5f;
        position.y = position.y + 2.5f;
        m_ghosts[i].pCopy->SetPosition(position.x, position.y);
    }
}

// 000c4b44: tweens to the colour and back to white, forever.
void blEffectManager::AddColourPulse(blSceneObject* object, u32 colour)
{
    if (object == nullptr)
        return;
    blTweener::Instance()
        ->AddTween(object, 500, blTweener::kTweenProgressLinear)
        ->TweenColour(colour)
        ->WithCallback(this, &blEffectManager::OnColourPulse1, reinterpret_cast<void*>(static_cast<uintptr_t>(colour)))
        ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(2));
}

// 000c4bc0
void blEffectManager::OnColourPulse1(blEvent* event)
{
    blTweener::Instance()
        ->AddTween(static_cast<blSceneObject*>(event->m_pSender), 500, blTweener::kTweenProgressLinear)
        ->TweenColour(0xffffffff)
        ->WithCallback(this, &blEffectManager::OnColourPulse2, event->m_pUserData)
        ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(3));
}

// 000c4c3c: the pulse colour rides along as the tween's user data.
void blEffectManager::OnColourPulse2(blEvent* event)
{
    u32 colour = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData));
    blTweener::Instance()
        ->AddTween(static_cast<blSceneObject*>(event->m_pSender), 500, blTweener::kTweenProgressLinear)
        ->TweenColour(colour)
        ->WithCallback(this, &blEffectManager::OnColourPulse1, event->m_pUserData)
        ->SetProgressStyle(static_cast<blTweener::ETweenProgress_Style>(2));
}

// 000c4cb4
void blEffectManager::RemoveColourPulse(blSceneObject* object)
{
    if (object != nullptr)
        blTweener::Instance()->RemoveTween(object);
}

// 000c4cdc
void blEffectManager::AddTextHalo(const char* text, blVec2 position, u32 colour)
{
    TextHalo_AddText(m_pTextHalo, text, position, static_cast<ETextHaloAnchor>(0), colour, nullptr);
}

// 000c4d0c: twenty copies of the flashy text in random colours and places, one every 100 ms (the count rides in
// the delay's user data).
void blEffectManager::OnFlashyTextHalo(blEvent* event)
{
    u32 colour = BlRandom_NextUInt(0, 0xffffffff);
    BlColour_SetA(colour, BlRandom_NextUInt(100, 0xff));
    blRect screen = BlGraphics_GetScreenRect();
    blVec2 position;
    position.x = BlRandom_NextFloat(screen.min.x, screen.max.x);
    position.y = BlRandom_NextFloat(screen.min.y + 100.0f, screen.max.y - 100.0f);
    TextHalo_AddText(m_pTextHalo, m_flashyText, position, static_cast<ETextHaloAnchor>(0), colour, nullptr);
    u32 count = static_cast<u32>(reinterpret_cast<uintptr_t>(event->m_pUserData)) + 1;
    if (count < 0x14)
        blTimer::Instance()->AddDelay(100, this, &blEffectManager::OnFlashyTextHalo,
            reinterpret_cast<void*>(static_cast<uintptr_t>(count)), 0);
}
