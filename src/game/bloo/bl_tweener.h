// tweens scene object position, alpha, fade, scale, size, clipping and colour over time. ARM size 0x104.
#pragma once

#include "bl_callbackwrapper.h"
#include "bl_guardedarray.h"
#include "bl_singleton.h"

class blGameObject;
class blSceneObject;

// 000f5d2c
f32 BlEaseOut(f32 t);
// 000f5d7c
f32 BlEaseIn(f32 t);
// 000f5d9c
f32 BlEaseInEaseOut(f32 t);

// the event a tween raises when it finishes (0x259) or for a custom tween step. ARM size 0x20.
class blTweenEvent : public blEvent {
public:
    blTweenEvent(u32 type, blGameObject* sender, f32 progress);
    blTweenEvent(u32 type, blGameObject* sender, f32 progress, blVec2 from, blVec2 to);

    f32 m_progress; // 0x0c
    blVec2 m_from;  // 0x10
    blVec2 m_to;    // 0x18
};

class blTweener : public blSingleton<blTweener> {
public:
    enum ETween_Type {
        kTweenX,
        kTweenY,
        kTweenAlpha,
        kTweenFade,
        kTweenScaleX,
        kTweenScaleY,
        kTweenDimensions,
        kTweenClipping,
        kTweenClipRect,
        kTweenCustom,
        kTweenColour,
    };

    enum ETweenProgress_Style {
        kTweenProgressLinear,
    };

    enum ETweenEffect_Type {
        kTweenEffect0,
        kTweenEffect1,
        kTweenEffect2,
        kTweenEffect3,
        kTweenEffectNone,
    };

    // one running tween. ARM size 0xec; blCallbackWrapper is 0xc on arm, so offsets after +8 are arm only.
    class blTweenObject {
    public:
        blTweenObject(blSceneObject* object, u32 duration);
        ~blTweenObject();

        blTweenObject* SetProgressStyle(ETweenProgress_Style style);
        blTweenObject* SetEffect(ETweenEffect_Type effect);
        blTweenObject* TweenX(f32 x);
        blTweenObject* TweenY(f32 y);
        blTweenObject* TweenAlpha(f32 alpha);
        blTweenObject* TweenFade(f32 fade);
        blTweenObject* TweenScaleX(f32 scale);
        blTweenObject* TweenScaleY(f32 scale);
        blTweenObject* TweenDimensions(blVec2 dims);
        blTweenObject* TweenColour(u32 colour);
        blTweenObject* RestrictInWorld();
        blTweenObject* RestrictInScene();
        blTweenObject* WithCallback(void (*callback)(blEvent*), void* data);

        // instances: 000c7208 (blEffectManager), 000e5334 (blPopup), one per listener class.
        template <class T> blTweenObject* WithCallback(T* object, void (T::*method)(blEvent*), void* data)
        {
            m_pCallbackData = data;
            m_callback.Bind(object, method);
            return this;
        }

        // instances: 001aa3f4 (EnemyHud), 0029ac50 (TaskUIManager), one per listener class. the event's progress
        // runs from `from` to `to` (initial/final x and y).
        template <class T>
        blTweenObject* TweenCustom(T* object, void (T::*method)(blEvent*), blVec2 from, blVec2 to, void* data)
        {
            m_customTweenCb.Bind(object, method);
            m_initialX = from.x;
            m_initialY = from.y;
            m_finalX = to.x;
            m_finalY = to.y;
            AddType(kTweenCustom);
            m_pCallbackData = data;
            return this;
        }

        void Finish();

        blSceneObject* GetSceneObject();
        u32 GetStartTime();
        u32 GetEndTime();
        f32 GetFinalX();
        f32 GetFinalY();
        f32 GetFinalAlpha();
        f32 GetFinalFade();
        blVec2 GetFinalDims();
        blVec2 GetInitialClipping();
        blVec2 GetFinalClipping();
        f32 GetInitialX();
        f32 GetInitialY();
        f32 GetInitialScaleX();
        f32 GetFinalScaleX();
        f32 GetInitialScaleY();
        f32 GetFinalScaleY();
        f32 GetInitialAlpha();
        u32 GetInitialColour();
        u32 GetFinalColour();
        f32 GetInitialFade();
        blVec2 GetInitialDims();
        u32 GetNumTypes();
        void* GetCallbackData();
        int IsRestrictedInWorld();
        int IsRestrictedInScene();
        blCallbackWrapper GetCustomTweenCb();
        ETween_Type GetTypeAt(u32 index);
        ETweenProgress_Style GetProgressStyle();
        ETweenEffect_Type GetEffect();
        u32 GetDuration();

        void AddType(ETween_Type type);

        void* m_pCallbackData;            // 0x00
        blSceneObject* m_pObject;         // 0x04
        blCallbackWrapper m_callback;     // 0x08
        u32 m_startTime;                  // 0x14
        u32 m_endTime;                    // 0x18
        f32 m_initialAlpha;               // 0x1c
        f32 m_finalAlpha;                 // 0x20
        f32 m_initialFade;                // 0x24
        f32 m_finalFade;                  // 0x28
        f32 m_initialX;                   // 0x2c
        f32 m_finalX;                     // 0x30
        f32 m_unknown34;                  // 0x34
        f32 m_initialY;                   // 0x38
        f32 m_finalY;                     // 0x3c
        f32 m_initialScaleX;              // 0x40
        f32 m_finalScaleX;                // 0x44
        f32 m_initialScaleY;              // 0x48
        f32 m_finalScaleY;                // 0x4c
        blRect m_initialClipRect;         // 0x50: never set by the setters here
        blRect m_finalClipRect;           // 0x60
        blVec2 m_initialClipping;         // 0x70
        blVec2 m_finalClipping;           // 0x78
        f32 m_progressLimit;              // 0x80: 2.0; a tween past it is dropped
        blVec2 m_initialDims;             // 0x84
        blVec2 m_finalDims;               // 0x8c
        u32 m_initialColour;              // 0x94
        u32 m_finalColour;                // 0x98
        int m_restrictedInWorld;          // 0x9c
        int m_restrictedInScene;          // 0xa0
        ETweenProgress_Style m_progressStyle; // 0xa4
        ETweenEffect_Type m_effect;       // 0xa8
        blCallbackWrapper m_customTweenCb; // 0xac
        u32 m_numTypes;                   // 0xb8
        blGuardedArray<ETween_Type, 11> m_types; // 0xbc
        f32 m_progress;                   // 0xe8
    };

    blTweener();
    ~blTweener();

    blTweenObject* AddTween(blSceneObject* object, u32 duration, ETweenProgress_Style style);
    void CompareTweeen(blTweenObject* tween);
    void RemoveTween(blSceneObject* object);
    void RemoveTween(blTweenObject* tween);
    void Update();
    void ObjectDestroyed(blEvent* event);
    int IsTweening(blSceneObject* object);

    u32 m_count;                                 // 0x00
    blGuardedArray<blTweenObject*, 64> m_tweens; // 0x04
};
