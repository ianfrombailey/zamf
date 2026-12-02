// touch routing (bl_eventmanager.cpp): finds the scene object under a touch and raises the touch events up its
// branch of the scene tree. ARM size 0x3c.
#pragma once

#include "bl_event.h"
#include "bl_mutablearray.h"
#include "bl_singleton.h"
#include "bl_stack.h"

class bl2DScene;
class blSceneNode;
class blSceneObject;
struct blSprite;

// touch event types (names invented).
enum {
    kBlEventTouchDown = 100,
    kBlEventTouchUp = 0x65,
    kBlEventTouchMove = 0x66,
    kBlEventTap = 0x67,
    kBlEventSwipeLeft = 0x68,
    kBlEventSwipeRight = 0x69,
    kBlEventSwipeDown = 0x6a,
    kBlEventSwipeUp = 0x6b,
    kBlEventSpriteTouchDown = 500,
    kBlEventSpriteTouchUp = 0x1f5,
    kBlEventSpriteTouchMove = 0x1f6,
};

// ARM size 0x14.
class blTouchEvent : public blEvent {
public:
    // 000cb5fc
    blTouchEvent() {}
    // 000cb614
    blTouchEvent(u32 type, blVec2 position, blGameObject* sender)
    {
        m_pSender = sender;
        m_type = type;
        m_position = position;
    }

    blVec2 m_position; // 0x0c
};

// a touch on one sprite of a 2d scene. ARM size 0x18.
class bl2dSceneSpriteEvent : public blTouchEvent {
public:
    // 000dcc58
    bl2dSceneSpriteEvent() {}
    // 000cb64c
    bl2dSceneSpriteEvent(u32 type, blGameObject* sender, u32 sprite, blVec2 position)
    {
        m_pSender = sender;
        m_type = type;
        m_sprite = sprite;
        m_position = position;
    }

    u32 m_sprite; // 0x14
};

class blEventManager : public blSingleton<blEventManager> {
public:
    blEventManager();
    ~blEventManager();

    void ResetActiveTargets();
    blVec2 GetTouchPos();
    blVec2 GetLastTouchPos();
    blSceneObject* GetActiveDownTarget();
    blSceneObject* GetActiveUpTarget();
    void HandleTouchDown(blVec2 position, u32 touchId);
    void HandleTouchUp(blVec2 position, u32 touchId);
    void HandleTouchMove(u32 count, const blVec2* positions, const u32* touchIds);
    void OnObjectDestroyed(blEvent* event);
    blSceneNode* FindChildUnderTouch(blSceneNode* node);
    blSceneNode* FindTopChild(blSceneNode* a, blSceneNode* b);
    void ClearNodeList();
    void RenderManager_TouchDownCheck(blSceneObject* object, blSceneObject* scene, blSceneObject* replacement,
        const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect);
    void RenderManager_TouchUpCheck(blSceneObject* object, blSceneObject* scene, blSceneObject* replacement,
        const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect);
    void RenderManager_TouchDown(blSceneObject* object, blSceneObject* scene, blSceneObject* replacement,
        const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect);
    void RenderManager_TouchUp(blSceneObject* object, blSceneObject* scene, blSceneObject* replacement,
        const bl2DScene* bl2DScene, const blSprite& sprite, int check, blRect& rect);
    void PushExclusivetouch(u32 id);
    void PopExclusivetouch();

    blSceneObject* m_pActiveDown;            // 0x00
    blSceneObject* m_pActiveUp;              // 0x04
    blVec2 m_touchPos;                       // 0x08
    blVec2 m_downPos;                        // 0x10
    u32 m_downTime;                          // 0x18
    blVec2 m_lastTouchPos;                   // 0x1c
    u32 m_unknown24;                         // 0x24
    blStack<u32, 3> m_exclusive;             // 0x28: only this object's branch takes touches
    blMutableArray<blSceneNode*>* m_pNodes;  // 0x34: parents of the sprite replacements touched
    u32 m_touchId;                           // 0x38: the touch being followed, 0 for none
};
