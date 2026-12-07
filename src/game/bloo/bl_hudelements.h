// a hud element: one scene object shown on a hud, anchored to its parent element (bl_hudelements.cpp).
#pragma once

#include "bl.h"
#include "bl_singleton.h"
#include "bl_callbackwrapper.h"

#include "bl_event.h"

class Hud;
class blSceneObject;
class blEvent;
template <class T> class CObservingHudElement;

class CHudElement {
public:
    CHudElement();
    CHudElement(const char* name, blSceneObject* object);
    CHudElement(u32 id, blSceneObject* object);
    virtual ~CHudElement();
    virtual int IsObserver();
    virtual void Update();
    virtual int Visible();
    virtual void Show();
    virtual void Hide();
    virtual void Highlight(u32 count);

    void SetAnchorPosition(bl2DAnchor anchor);
    void SetMarkerPosition(u32 marker);
    void SetPosition(blVec2 position);
    void ShowTutorialArrow(const char* name, u32 unknown, u32 atlas, u32 batch, blVec2 position, int downsideUp);
    void HideTutorialArrow();

    // 0015b23c
    blSceneObject* GetScene() { return m_pObject; }

    u32 m_id;                // 0x04
    Hud* m_pHud;             // 0x08
    blSceneObject* m_pObject; // 0x0c
    CHudElement* m_pParent;  // 0x10
    u32 m_unknown14;         // 0x14: always 4
    int m_highlight;         // 0x18: blinking
    f32 m_highlightTime;     // 0x1c
    u32 m_highlightCount;    // 0x20: blinks left, 0 for no end
    blSceneObject* m_pArrow; // 0x24: the tutorial arrow
};

// a hud's event: the type and the hud as user data, no sender. ctor 001cb1c4 (emitted in todo_hud.cpp).
class blHudEvent : public blEvent {
public:
    blHudEvent(u32 type, void* data)
    {
        m_type = type;
        m_pUserData = data;
    }
};

// a hud element that is a button: the effect manager button calls ButtonCallback, which calls the attached
// callback.
class CWrappedButtonElement : public CHudElement {
public:
    CWrappedButtonElement(u32 id, blSceneObject* object, u32 downSprite, u32 upSprite, int unknown1, int unknown2,
        u32 sound);
    ~CWrappedButtonElement() override;
    void ButtonCallback(blEvent* event);
    void Enable();
    void Disable(int hide);
    int IsEnabled();

    // instances 0019af14 (DefaultHud), 001a9e04 (EnemyHud), 001d0fcc (EventHud), 00209a18 (RepairHud), 001612cc
    // (ChatHud).
    template <class T> void AttachButtonCallback(T* object, void (T::*method)(blEvent*), void* data)
    {
        m_callback.Clear();
        m_callback.Bind(object, method);
        m_pCallbackData = data;
    }

    u32 m_sprite;                  // 0x28
    u32 m_downSprite;              // 0x2c
    blCallbackWrapper m_callback;  // 0x30
    void* m_pCallbackData;         // 0x3c
    blSceneObject* m_pButton;      // 0x40
    int m_enabled;                 // 0x44
};

// makes hud elements (members in the hud objects).
class blHudElementFactory : public blSingleton<blHudElementFactory> {
public:
    // 00161558
    blHudElementFactory() {}
    // 003161cc
    ~blHudElementFactory() {}

    CHudElement* NewHUDElement(u32 id, blSceneObject* object);
    CHudElement* NewHUDElement(const char* name, blSceneObject* object);
    CObservingHudElement<char*>* NewCharTextElement(const char* name, blSceneObject* object);
    CHudElement* NewIntElement(const char* name, blSceneObject* object);
    CHudElement* NewProgressIntElement(const char* name, blSceneObject* object);
    CHudElement* NewCounterElement(const char* name, blSceneObject* object);
    CHudElement* NewUIntElement(const char* name, blSceneObject* object);
    CHudElement* NewProgressElement(const char* name, blSceneObject* object);
    CWrappedButtonElement* NewWrappedButtonElement(const char* name, blSceneObject* object, u32 downSprite,
        u32 upSprite, int unknown1, int unknown2, u32 sound);
};
