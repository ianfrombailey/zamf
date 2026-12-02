#include "bl_tweener.h"

#include "bl_app.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_sceneobject.h"

#include <cmath>

// 000f5d2c
f32 BlEaseOut(f32 t)
{
    return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

// 000f5d7c
f32 BlEaseIn(f32 t)
{
    return t * t * t;
}

// 000f5d9c
f32 BlEaseInEaseOut(f32 t)
{
    f32 squared = t * t;
    return squared * t * -2.0f + squared * 3.0f;
}

// 000f5e30
blTweenEvent::blTweenEvent(u32 type, blGameObject* sender, f32 progress)
{
    m_type = type;
    m_pSender = sender;
    m_progress = progress;
}

// 000f5e60
blTweenEvent::blTweenEvent(u32 type, blGameObject* sender, f32 progress, blVec2 from, blVec2 to)
{
    m_pSender = sender;
    m_type = type;
    m_progress = progress;
    m_from = from;
    m_to = to;
}

// 000c0c94
blTweener::blTweenObject::blTweenObject(blSceneObject* object, u32 duration)
{
    m_pCallbackData = nullptr;
    m_pObject = object;
    m_startTime = BlGetTimeInMs(1);
    m_endTime = BlGetTimeInMs(1) + duration;
    m_numTypes = 0;
    m_effect = kTweenEffectNone;
    m_progressLimit = 2.0f;
    m_restrictedInWorld = 0;
    m_restrictedInScene = 0;
    m_progress = 0.0f;
    m_initialColour = object->GetColour();
    m_initialFade = object->GetFade();
    m_initialAlpha = object->GetAlpha();
    m_initialX = object->blGameObject::GetPosition().x;
    m_initialY = object->blGameObject::GetPosition().y;
    m_unknown34 = 0.0f;
    m_initialScaleX = object->GetScaleX();
    m_initialScaleY = object->GetScaleY();
    if (object->GetRenderStyle() == 2 && object->GetBl2DInfo() != nullptr) {
        m_initialDims.x = object->GetRealWidth();
        m_initialDims.y = object->GetRealHeight();
    }
    if (object->GetRenderStyle() == 5 && object->GetNinePatchInfo() != nullptr) {
        m_initialDims.x = object->GetRealWidth();
        m_initialDims.y = object->GetRealHeight();
    }
    if (object->IsClipping() == 0) {
        m_initialClipping.x = object->GetRealWidth();
        m_initialClipping.y = object->GetRealHeight();
    } else {
        m_initialClipping = object->GetClippingDims();
    }
}

// 000c0e9c
blTweener::blTweenObject* blTweener::blTweenObject::SetProgressStyle(ETweenProgress_Style style)
{
    m_progressStyle = style;
    blTweener::Instance()->CompareTweeen(this);
    return this;
}

// 0015b1c4
blTweener::blTweenObject* blTweener::blTweenObject::SetEffect(ETweenEffect_Type effect)
{
    m_effect = effect;
    return this;
}

// the tween setters all end like this.
void blTweener::blTweenObject::AddType(ETween_Type type)
{
    m_types[m_numTypes++] = type;
    blTweener::Instance()->CompareTweeen(this);
}

// 000c0ec8
blTweener::blTweenObject* blTweener::blTweenObject::TweenX(f32 x)
{
    m_finalX = x;
    AddType(kTweenX);
    return this;
}

// 000c0f14
blTweener::blTweenObject* blTweener::blTweenObject::TweenY(f32 y)
{
    m_finalY = y;
    AddType(kTweenY);
    return this;
}

// 000c0f60
blTweener::blTweenObject* blTweener::blTweenObject::TweenAlpha(f32 alpha)
{
    m_finalAlpha = alpha;
    AddType(kTweenAlpha);
    return this;
}

// 000c0fac
blTweener::blTweenObject* blTweener::blTweenObject::TweenScaleX(f32 scale)
{
    m_finalScaleX = scale;
    AddType(kTweenScaleX);
    return this;
}

// 000c0ff8
blTweener::blTweenObject* blTweener::blTweenObject::TweenScaleY(f32 scale)
{
    m_finalScaleY = scale;
    AddType(kTweenScaleY);
    return this;
}

// 000c1044
blTweener::blTweenObject* blTweener::blTweenObject::TweenFade(f32 fade)
{
    m_finalFade = fade;
    AddType(kTweenFade);
    return this;
}

// 0015b1dc
blTweener::blTweenObject* blTweener::blTweenObject::TweenDimensions(blVec2 dims)
{
    m_finalDims = dims;
    AddType(kTweenDimensions);
    return this;
}

// 000c3d24
blTweener::blTweenObject* blTweener::blTweenObject::TweenColour(u32 colour)
{
    m_finalColour = colour;
    AddType(kTweenColour);
    return this;
}

// 001eb334
blTweener::blTweenObject* blTweener::blTweenObject::RestrictInWorld()
{
    m_restrictedInWorld = 1;
    return this;
}

// 001eb348
blTweener::blTweenObject* blTweener::blTweenObject::RestrictInScene()
{
    m_restrictedInScene = 1;
    return this;
}

// 0017e818
blTweener::blTweenObject* blTweener::blTweenObject::WithCallback(void (*callback)(blEvent*), void* data)
{
    m_pCallbackData = data;
    m_callback.Bind(callback);
    return this;
}

// 000f5eac
blTweener::blTweenObject::~blTweenObject()
{
}

// 000f5edc
blSceneObject* blTweener::blTweenObject::GetSceneObject() { return m_pObject; }
// 000f5eec
u32 blTweener::blTweenObject::GetStartTime() { return m_startTime; }
// 000f5efc
u32 blTweener::blTweenObject::GetEndTime() { return m_endTime; }
// 000f5f0c
f32 blTweener::blTweenObject::GetFinalX() { return m_finalX; }
// 000f5f1c
f32 blTweener::blTweenObject::GetFinalY() { return m_finalY; }
// 000f5f2c
f32 blTweener::blTweenObject::GetFinalAlpha() { return m_finalAlpha; }
// 000f5f3c
f32 blTweener::blTweenObject::GetFinalFade() { return m_finalFade; }
// 000f5f4c
blVec2 blTweener::blTweenObject::GetFinalDims() { return m_finalDims; }
// 000f5f68
blVec2 blTweener::blTweenObject::GetInitialClipping() { return m_initialClipping; }
// 000f5f80
blVec2 blTweener::blTweenObject::GetFinalClipping() { return m_finalClipping; }
// 000f5f98
f32 blTweener::blTweenObject::GetInitialX() { return m_initialX; }
// 000f5fa8
f32 blTweener::blTweenObject::GetInitialY() { return m_initialY; }
// 000f5fb8
f32 blTweener::blTweenObject::GetInitialScaleX() { return m_initialScaleX; }
// 000f5fc8
f32 blTweener::blTweenObject::GetFinalScaleX() { return m_finalScaleX; }
// 000f5fd8
f32 blTweener::blTweenObject::GetInitialScaleY() { return m_initialScaleY; }
// 000f5fe8
f32 blTweener::blTweenObject::GetFinalScaleY() { return m_finalScaleY; }
// 000f5ff8
f32 blTweener::blTweenObject::GetInitialAlpha() { return m_initialAlpha; }
// 000f6008
u32 blTweener::blTweenObject::GetInitialColour() { return m_initialColour; }
// 000f6018
u32 blTweener::blTweenObject::GetFinalColour() { return m_finalColour; }
// 000f6028
f32 blTweener::blTweenObject::GetInitialFade() { return m_initialFade; }
// 000f6038
blVec2 blTweener::blTweenObject::GetInitialDims() { return m_initialDims; }
// 000f6054
u32 blTweener::blTweenObject::GetNumTypes() { return m_numTypes; }
// 000f6064
void* blTweener::blTweenObject::GetCallbackData() { return m_pCallbackData; }
// 000f6074
int blTweener::blTweenObject::IsRestrictedInWorld() { return m_restrictedInWorld; }
// 000f6084
int blTweener::blTweenObject::IsRestrictedInScene() { return m_restrictedInScene; }
// 000f6094
blCallbackWrapper blTweener::blTweenObject::GetCustomTweenCb() { return m_customTweenCb; }
// 000f60b0
blTweener::ETween_Type blTweener::blTweenObject::GetTypeAt(u32 index) { return m_types[index]; }
// 000f60d4
blTweener::ETweenProgress_Style blTweener::blTweenObject::GetProgressStyle() { return m_progressStyle; }
// 000f60e4
blTweener::ETweenEffect_Type blTweener::blTweenObject::GetEffect() { return m_effect; }
// 000f60f4
u32 blTweener::blTweenObject::GetDuration() { return m_endTime - m_startTime; }

// 000f6108: the same width on every device.
[[maybe_unused]] static f32 L_GetWorldMaxX()
{
    u32 device = BlGetDeviceType();
    return device - 4 <= 1 ? 2048.0f : 2048.0f;
}

// the screen's left edge in the world object, for tweens kept in the scene.
static void L_SceneEdges(blSceneObject* world, f32& minX, f32& maxX)
{
    f32 width = world->GetWidth();
    minX = (width - static_cast<f32>(BlGraphics_GetScreenWidth())) / 2.0f;
    minX = minX - static_cast<f32>(BlGraphics_GetScreenWidth() >> 1);
    minX = minX + world->GetPosition().x;
    maxX = static_cast<f32>(BlGraphics_GetScreenWidth()) + minX;
}

// sets the final x, pushed back when the object would end outside the world (or the screen). the pushes use the
// world position itself, not its distance past the edge.
static void L_FinishX(blTweener::blTweenObject* tween)
{
    if (tween->m_restrictedInWorld != 0) {
        blSceneObject* world = IGame::GetWorldObject();
        tween->m_pObject->SetX(tween->m_finalX);
        blVec2 position = tween->m_pObject->GetWorldPos(0);
        f32 width = BlAbs(world->GetWidth());
        if (position.x < 0.0f) {
            tween->m_finalX = tween->m_finalX - (position.x + position.x);
            tween->m_pObject->SetX(tween->m_finalX);
        } else if (position.x > width) {
            f32 over = width - position.x;
            tween->m_finalX = tween->m_finalX + (over + over);
            tween->m_pObject->SetX(tween->m_finalX);
        }
    } else {
        tween->m_pObject->SetX(tween->m_finalX);
    }
    if (tween->m_restrictedInScene != 0) {
        blSceneObject* world = IGame::GetWorldObject();
        tween->m_pObject->SetX(tween->m_finalX);
        blVec2 position = tween->m_pObject->GetWorldPos(0);
        f32 minX;
        f32 maxX;
        L_SceneEdges(world, minX, maxX);
        if (position.x < minX) {
            tween->m_finalX = tween->m_finalX - (position.x + position.x);
            tween->m_pObject->SetX(tween->m_finalX);
        } else if (position.x > maxX) {
            f32 over = maxX - position.x;
            tween->m_finalX = tween->m_finalX + (over + over);
            tween->m_pObject->SetX(tween->m_finalX);
        }
    } else {
        tween->m_pObject->SetX(tween->m_finalX);
    }
}

// 000f7480: jumps to the end values. effects 0, 1 and 3 end where they started.
void blTweener::blTweenObject::Finish()
{
    if (m_pObject == nullptr)
        return;
    if (GetEffect() == kTweenEffect0 || GetEffect() == kTweenEffect1 || GetEffect() == kTweenEffect3) {
        m_finalAlpha = m_initialAlpha;
        m_finalClipping = m_initialClipping;
        m_finalColour = m_initialColour;
        m_finalDims = m_initialDims;
        m_finalFade = m_initialFade;
        m_finalScaleX = m_initialScaleX;
        m_finalScaleY = m_initialScaleY;
        m_finalX = m_initialX;
        m_finalY = m_initialY;
    }
    for (u32 i = 0; i < GetNumTypes(); i++) {
        switch (GetTypeAt(i)) {
        case kTweenX:
            L_FinishX(this);
            break;
        case kTweenY:
            m_pObject->SetY(m_finalY);
            break;
        case kTweenAlpha:
            m_pObject->SetAlpha(m_finalAlpha);
            break;
        case kTweenFade:
            m_pObject->SetFade(m_finalFade);
            break;
        case kTweenScaleX:
            m_pObject->SetScale(m_finalScaleX, 0.0f);
            break;
        case kTweenScaleY:
            m_pObject->SetScale(0.0f, m_finalScaleY);
            break;
        case kTweenDimensions:
            m_pObject->SetWidth(m_finalDims.x);
            m_pObject->SetHeight(m_finalDims.y);
            break;
        case kTweenCustom: {
            blVec2 from = {GetInitialX(), GetInitialY()};
            blVec2 to = {GetFinalX(), GetFinalY()};
            blTweenEvent event(0x258, GetSceneObject(), 1.0f, from, to);
            event.m_pUserData = GetCallbackData();
            blCallbackWrapper callback = GetCustomTweenCb();
            callback.Call(&event);
            break;
        }
        case kTweenColour:
            m_pObject->SetColour(m_finalColour, 1);
            break;
        default:
            break;
        }
    }
}

// 000f6124
blTweener::blTweener()
{
    m_count = 0;
}

// 000f6140
blTweener::~blTweener()
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_tweens[i] != nullptr) {
            delete m_tweens[i];
            m_tweens[i] = nullptr;
        }
    }
    m_count = 0;
}

// 000c1090
blTweener::blTweenObject* blTweener::AddTween(blSceneObject* object, u32 duration, ETweenProgress_Style style)
{
    blTweenObject* tween = new blTweenObject(object, duration);
    tween->SetProgressStyle(style);
    object->RemoveEventCallback(1, this, &blTweener::ObjectDestroyed);
    object->AddEventCallback(1, this, &blTweener::ObjectDestroyed, nullptr);
    m_tweens[m_count++] = tween;
    return tween;
}

// 000c1150
void blTweener::CompareTweeen(blTweenObject*)
{
}

// 000f61d8: starts over after each removal.
void blTweener::RemoveTween(blSceneObject* object)
{
    if (object == nullptr)
        return;
    bool removed = true;
    while (removed) {
        removed = false;
        for (u32 i = 0; i < m_count; i++) {
            if (m_tweens[i]->GetSceneObject() == object) {
                removed = true;
                blTweenObject* tween = m_tweens[i];
                m_tweens.RemoveAt(i);
                m_count--;
                delete tween;
                break;
            }
        }
    }
}

// 000f62a0
void blTweener::RemoveTween(blTweenObject* tween)
{
    if (tween == nullptr)
        return;
    for (u32 i = 0; i < m_count; i++) {
        if (m_tweens[i] == tween) {
            blTweenObject* found = m_tweens[i];
            m_tweens.RemoveAt(i);
            m_count--;
            delete found;
            return;
        }
    }
}

// the eased progress of a tween at time now.
static f32 L_Progress(blTweener::blTweenObject* tween, u32 now)
{
    u32 start = tween->GetStartTime();
    f32 duration = static_cast<f32>(tween->GetDuration());
    f32 t = 0.0f;
    if (start <= now)
        t = static_cast<f32>(now - start) / duration;
    switch (tween->GetProgressStyle()) {
    case 0:
        t = BlClamp(t, 0.0f, 1.0f);
        break;
    case 1:
        t = t * (t * t);
        t = BlClamp(t, 0.0f, 1.0f);
        break;
    case 2:
        t = BlEaseIn(t);
        break;
    case 3:
        t = BlEaseOut(t);
        break;
    case 4:
        t = BlEaseInEaseOut(t);
        break;
    default:
        t = 0.0f;
        break;
    }
    switch (tween->GetEffect()) {
    case blTweener::kTweenEffect0:
        t = static_cast<f32>(sin(static_cast<double>(t * 360.0f * 0.017453292f)));
        break;
    case blTweener::kTweenEffect1:
        t = static_cast<f32>(sin(static_cast<double>(t * 180.0f * 0.017453292f)));
        break;
    case blTweener::kTweenEffect2: {
        // a bounce.
        f32 base;
        if (t < 0.36363637f) {
            base = 0.0f;
        } else if (t < 0.72727275f) {
            t = t - 0.54545456f;
            base = 0.75f;
        } else if (t < 0.90909094f) {
            t = t - 0.8181818f;
            base = 0.9375f;
        } else {
            t = t - 0.95454544f;
            base = 0.984375f;
        }
        t = 7.5625f * t * t + base;
        break;
    }
    case blTweener::kTweenEffect3:
        // there and back.
        if (t <= 0.5f)
            t = t + t;
        else
            t = (1.0f - t) + (1.0f - t);
        break;
    default:
        break;
    }
    return t;
}

// sets x part way, pushed back like L_FinishX.
static void L_UpdateX(blTweener::blTweenObject* tween, blSceneObject* object, f32 t)
{
    f32 initial = tween->GetInitialX();
    f32 delta = (tween->GetFinalX() - initial) * t;
    if (tween->IsRestrictedInWorld() != 0) {
        blSceneObject* world = IGame::GetWorldObject();
        object->SetX(initial + delta);
        blVec2 position = object->GetWorldPos(0);
        f32 width = BlAbs(world->GetWidth());
        if (position.x < 0.0f) {
            delta = delta - (position.x + position.x);
            object->SetX(initial + delta);
        } else if (position.x > width) {
            f32 over = width - position.x;
            delta = delta + (over + over);
            object->SetX(initial + delta);
        }
    } else {
        object->SetX(initial + delta);
    }
    if (tween->IsRestrictedInScene() != 0) {
        blSceneObject* world = IGame::GetWorldObject();
        object->SetX(initial + delta);
        blVec2 position = object->GetWorldPos(0);
        f32 minX;
        f32 maxX;
        L_SceneEdges(world, minX, maxX);
        if (position.x < minX) {
            delta = delta - (position.x + position.x);
            object->SetX(initial + delta);
        } else if (position.x > maxX) {
            f32 over = maxX - position.x;
            delta = delta + (over + over);
            object->SetX(initial + delta);
        }
    } else {
        object->SetX(initial + delta);
    }
}

// 000f6344: steps every tween. a progress that passes the limit (only possible with an effect) drops the tween with
// 0x25a and ends this update; tweens past their end time are finished, removed and raise 0x259.
void blTweener::Update()
{
    u32 now = BlGetTimeInMs(1);
    blGuardedArray<blTweenObject*, 64> unused;
    BlMemZero(&unused, sizeof(unused));
    for (u32 i = 0; i < m_count; i++) {
        blTweenObject* tween = m_tweens[i];
        blSceneObject* object = tween->GetSceneObject();
        f32 t = L_Progress(tween, now);
        if (m_tweens[i]->m_progress != 0.0f && t > 1.0f)
            t = 0.0f;
        t = BlClamp(t, -2.0f, 2.0f);
        m_tweens[i]->m_progress = t;
        for (u32 j = 0; j < tween->GetNumTypes(); j++) {
            switch (tween->GetTypeAt(j)) {
            case kTweenX:
                L_UpdateX(tween, object, t);
                break;
            case kTweenY: {
                f32 initial = tween->GetInitialY();
                object->SetY((tween->GetFinalY() - initial) * t + initial);
                break;
            }
            case kTweenFade: {
                f32 initial = tween->GetInitialFade();
                object->SetFade((tween->GetFinalFade() - initial) * t + initial);
                break;
            }
            case kTweenAlpha: {
                f32 initial = tween->GetInitialAlpha();
                object->SetAlpha((tween->GetFinalAlpha() - initial) * t + initial);
                break;
            }
            case kTweenScaleX: {
                f32 initial = tween->GetInitialScaleX();
                object->SetScale((tween->GetFinalScaleX() - initial) * t + initial, 0.0f);
                break;
            }
            case kTweenScaleY: {
                f32 initial = tween->GetInitialScaleY();
                object->SetScale(0.0f, (tween->GetFinalScaleY() - initial) * t + initial);
                break;
            }
            case kTweenDimensions: {
                blVec2 initial = tween->GetInitialDims();
                f32 width = tween->GetFinalDims().x - initial.x;
                f32 height = tween->GetFinalDims().y - tween->GetInitialDims().y;
                tween->GetSceneObject()->SetWidth(width * t + initial.x);
                tween->GetSceneObject()->SetHeight(height * t + tween->GetInitialDims().y);
                break;
            }
            case kTweenClipRect: {
                blRect rect;
                rect.min.x = (tween->m_finalClipRect.min.x - tween->m_initialClipRect.min.x) * t +
                    tween->m_initialClipRect.min.x;
                rect.min.y = (tween->m_finalClipRect.min.y - tween->m_initialClipRect.min.y) * t +
                    tween->m_initialClipRect.min.y;
                rect.max.x = (tween->m_finalClipRect.max.x - tween->m_initialClipRect.max.x) * t +
                    tween->m_initialClipRect.max.x;
                rect.max.y = (tween->m_finalClipRect.max.y - tween->m_initialClipRect.max.y) * t +
                    tween->m_initialClipRect.max.y;
                rect = BlRect_MakeValid(rect);
                blVec2 centre = BlRect_GetCenter(rect);
                blVec2 dims = BlRect_GetDimensions(rect);
                object->SetClippingOffset(-centre.x / 4.0f, -centre.y / 4.0f);
                object->SetClippingDims(dims.x, dims.y);
                break;
            }
            case kTweenClipping: {
                blVec2 initial = tween->GetInitialClipping();
                f32 width = tween->GetFinalClipping().x - initial.x;
                f32 height = tween->GetFinalClipping().y - tween->GetInitialClipping().y;
                object->SetClippingDims(width * t + initial.x, height * t + tween->GetInitialClipping().y);
                break;
            }
            case kTweenCustom: {
                blVec2 from = {tween->GetInitialX(), tween->GetInitialY()};
                blVec2 to = {tween->GetFinalX(), tween->GetFinalY()};
                blTweenEvent event(0x258, tween->GetSceneObject(), t, from, to);
                event.m_pUserData = tween->GetCallbackData();
                blCallbackWrapper callback = tween->GetCustomTweenCb();
                callback.Call(&event);
                break;
            }
            case kTweenColour: {
                const u32 redBlue = 0xff00ff;
                const u32 green = 0xff00;
                t = BlClamp(t, 0.0f, 1.0f);
                u32 amount = static_cast<u32>(t * 255.0f);
                u32 rest = 0xff - amount;
                u32 from = tween->GetInitialColour();
                u32 to = tween->GetFinalColour();
                u32 colour = (((from & redBlue) * rest + (to & redBlue) * amount) >> 8 & redBlue) |
                    (((from & green) * rest + (to & green) * amount) >> 8 & green) | 0xff000000;
                object->SetColour(colour, 0xffffffff);
                break;
            }
            default:
                break;
            }
        }
        if (tween->m_progress >= tween->m_progressLimit) {
            if (tween->m_callback.Exists()) {
                blTweenEvent event(0x25a, tween->m_pObject, tween->m_progress);
                event.m_pUserData = tween->m_pCallbackData;
                tween->m_callback.Call(&event);
            }
            RemoveTween(tween);
            return;
        }
    }
    bool removed = true;
    while (removed) {
        removed = false;
        for (u32 i = 0; i < m_count; i++) {
            blTweenObject* tween = m_tweens[i];
            if (now < tween->GetEndTime())
                continue;
            tween->Finish();
            blTweenObject copy(*tween);
            RemoveTween(tween);
            if (copy.m_callback.Exists()) {
                blTweenEvent event(0x259, copy.m_pObject, 1.0f);
                event.m_pUserData = copy.m_pCallbackData;
                copy.m_callback.Call(&event);
            }
            removed = true;
            break;
        }
    }
}

// 000f7464
void blTweener::ObjectDestroyed(blEvent* event)
{
    RemoveTween(static_cast<blSceneObject*>(event->m_pSender));
}

// 000f79a8
int blTweener::IsTweening(blSceneObject* object)
{
    for (u32 i = 0; i < m_count; i++) {
        if (m_tweens[i]->GetSceneObject() == object)
            return 1;
    }
    return 0;
}
