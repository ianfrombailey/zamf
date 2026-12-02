// buttons, colour pulses, ghosts and text halos for scene objects (bl_effectmanager.cpp). ARM size 0x4444; only
// the members used so far are declared, with their arm offsets.
#pragma once

#include "bl_callbackwrapper.h"
#include "bl_guardedarray.h"
#include "bl_sceneobject.h"
#include "bl_singleton.h"
#include "bl_2dscene.h"
#include "text_halo.h"

// raised for a custom button group: 1000 pressed, 0x3e9 released, 0x3ea released (third callback).
// ARM size 0x10.
class blCustomButtonEvent : public blEvent {
public:
    // 000c3ccc
    blCustomButtonEvent(u32 type, void* userData, blGameObject* object)
    {
        m_type = type;
        m_pUserData = userData;
        m_pObject = object;
    }

    blGameObject* m_pObject; // 0x0c
};

class blEffectManager : public blSingleton<blEffectManager> {
public:
    // a button made from a 2d scene sprite (or animation), or a coloured object. ARM size 0x48.
    struct SButtonInfo {
        SButtonInfo();
        ~SButtonInfo() {}
        SButtonInfo& operator=(const SButtonInfo& other);

        blSceneObject* pObject;     // 0x00
        blSceneObject* pLinked;     // 0x04: a second object shown and hidden with the button
        u32 sprite;                 // 0x08: the up sprite, animation or colour
        u32 downSprite;             // 0x0c: the down sprite or colour
        u32 upColour;               // 0x10
        u32 downColour;             // 0x14
        blCallbackWrapper callback; // 0x18
        int isAnimation;            // 0x24
        int enabled;                // 0x28
        u32 type;                   // 0x2c: 1 sprite, 2 coloured
        u32 name;                   // 0x30: -1 also takes the plain touch down and up
        int over;                   // 0x34: set while the touch is back over the button
        u32 unknown38;              // 0x38
        u32 unknown3C;              // 0x3c
        u32 sound;                  // 0x40: played on release
        void* pUserData;            // 0x44
    };

    // ARM size 8.
    struct SGhostInfo {
        SGhostInfo() { BlMemZero(this, 8); }
        blSceneObject* pObject; // 0x00
        blSceneObject* pCopy;   // 0x04
    };

    // a group of up to four buttons. ARM size 0x158.
    struct SCustomButtonInfo {
        SCustomButtonInfo();
        ~SCustomButtonInfo() {}

        u32 count;                                  // 0x000
        blGuardedArray<SButtonInfo, 4> buttons;     // 0x004
        blCallbackWrapper callback1;                // 0x124
        blCallbackWrapper callback2;                // 0x130
        blCallbackWrapper callback3;                // 0x13c
        void* pUserData;                            // 0x148
        u32 name;                                   // 0x14c
        int hasRelease;                             // 0x150: also raises 0x3ea through callback3
        u32 unknown154;                             // 0x154
    };

    blEffectManager();
    ~blEffectManager();
    void ClearActiveButtonCB();
    void EnableButton(blSceneObject* object, u32 sprite);
    void DisableButton(blSceneObject* object, u32 sprite, int hide);
    void HideButton(blSceneObject* object, u32 sprite);
    void ShowButton(blSceneObject* object, u32 sprite);
    void HideButton(u32 name);
    void RemoveButton(blSceneObject* object, u32 sprite);
    void RemoveButton(u32 name);
    void RemoveCButton(u32 name);
    void ShowButton(u32 name);
    void OnTouchDownCustomButton(blEvent* event);
    void OnTouchUpCustomButton(blEvent* event);
    void OnTouchUpButton(blEvent* event);
    void OnTouchOverButton(blEvent* event);

    void Init(u32 atlas, u32 material);
    int compareButton(const SButtonInfo& a, const SButtonInfo& b) const;
    void OnTouchDownButton(blEvent* event);
    void OnTouchOffButton(blEvent* event);
    void OnTouchUpGrandParent(blEvent* event);
    void OnObjectDestroyed(blEvent* event);
    void EnableButton(u32 name);
    void AddGhost(blSceneObject* object);
    void OnGhostObjectDestroyed(blEvent* event);
    void Update();
    void AddColourPulse(blSceneObject* object, u32 colour);
    void OnColourPulse1(blEvent* event);
    void OnColourPulse2(blEvent* event);
    void RemoveColourPulse(blSceneObject* object);
    void AddTextHalo(const char* text, blVec2 position, u32 colour);
    void OnFlashyTextHalo(blEvent* event);
    void DisableButton(u32 name, int hide);

    // instances: 000e4f68 (blPopup), one per listener class. a sprite with an animation of that id is animated
    // instead of swapped.
    template <class T>
    void MakeButton(blSceneObject* object, u32 sprite, u32 downSprite, T* listener, void (T::*method)(blEvent*),
        u32 name, void* userData, u32 upColour, u32 downColour, u32 sound)
    {
        blSceneObject::SBl2DInfo* info = object->GetBl2DInfo();
        if (m_buttonCount == 0xa4)
            return;
        object->SetTouchable(1);
        SButtonInfo button;
        button.type = 1;
        button.pObject = object;
        button.pLinked = nullptr;
        button.sprite = sprite;
        button.downSprite = downSprite;
        button.callback.Clear();
        button.callback.Bind(listener, method);
        button.enabled = 1;
        button.isAnimation = 0;
        button.name = name;
        button.pUserData = userData;
        button.unknown38 = 0;
        button.unknown3C = 0;
        button.sound = sound;
        if (upColour != 0) {
            button.upColour = upColour;
            object->ColourBl2DSprite(sprite, upColour);
        }
        if (downColour != 0) {
            button.downColour = downColour;
            object->ColourBl2DSprite(downSprite, downColour);
        }
        for (u32 i = 0; i < m_buttonCount; i++) {
            compareButton(m_buttons[i], button);
            if (compareButton(m_buttons[i], button) != 0)
                return;
        }
        if (Bl2DScene_GetAnimationIndexFromId(info->pScene, sprite) != 0xffffffff) {
            object->EnableDuplicateEventListener();
            object->AddEventCallback(100, this, &blEffectManager::OnTouchDownButton, userData);
            button.isAnimation = 1;
            object->SetAnimState(blSceneObject::kBl2DAnimState1, sprite, 0);
        } else {
            object->EnableDuplicateEventListener();
            if (name == 0xffffffff)
                object->AddEventCallback(100, this, &blEffectManager::OnTouchDownButton, nullptr);
            object->AddEventCallback(500, this, &blEffectManager::OnTouchDownButton, userData);
            button.isAnimation = 0;
            object->HideBl2DSprite(downSprite);
            object->ShowBl2DSprite(sprite, 0);
        }
        m_buttons[m_buttonCount++] = button;
        object->AddEventCallback(1, this, &blEffectManager::OnObjectDestroyed, nullptr);
    }

    // instances: 00160e0c (CWrappedButtonElement), one per listener class. the whole object takes the colours.
    template <class T>
    void MakeButtonColoured(blSceneObject* object, u32 colour, u32 downColour, T* listener,
        void (T::*method)(blEvent*), u32 name, void* userData, u32 sound)
    {
        if (m_buttonCount == 0xa4)
            return;
        SButtonInfo button;
        button.type = 2;
        button.pObject = object;
        button.pLinked = nullptr;
        button.sprite = colour;
        button.downSprite = downColour;
        button.callback.Clear();
        button.callback.Bind(listener, method);
        button.enabled = 1;
        button.isAnimation = 1;
        button.name = name;
        button.pUserData = userData;
        button.unknown38 = 0;
        button.unknown3C = 0;
        button.sound = sound;
        object->SetColour(colour, 0xffffffff);
        // the original compares against every button and ignores the result.
        for (u32 i = 0; i < m_buttonCount; i++)
            compareButton(m_buttons[i], button);
        m_buttons[m_buttonCount++] = button;
        object->SetTouchable(1);
        object->AddEventCallback(100, this, &blEffectManager::OnTouchDownButton, nullptr);
        object->AddEventCallback(1, this, &blEffectManager::OnObjectDestroyed, nullptr);
    }

    // 000c7608 (static init): BlHash("ZAMF_PrimaryButton.wav").
    static u32 kDefaultButtonSound;

    u32 m_atlas;                                 // 0x00
    u32 m_material;                              // 0x04
    u32 m_ghostCount;                            // 0x08
    blGuardedArray<SGhostInfo, 16> m_ghosts;     // 0x0c
    STextHalo* m_pTextHalo;                      // 0x8c
    u32 m_buttonCount;                           // 0x90
    blGuardedArray<SButtonInfo, 164> m_buttons;  // 0x94
    u32 m_customButtonCount;                     // 0x2eb4
    blGuardedArray<SCustomButtonInfo, 16> m_customButtons; // 0x2eb8
    SButtonInfo* m_pActiveButton;                // 0x4438: the button being pressed
    SCustomButtonInfo* m_pActiveCustom;          // 0x443c: the custom group being pressed
    int m_customReleased;                        // 0x4440
    char m_flashyText[0x80];                     // 0x4444
};
