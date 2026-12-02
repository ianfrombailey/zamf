// the observing and progress bar hud elements (header templates of the hud elements; instances live in the hud
// objects that use them, e.g. default_hud.cpp 0019ade4..). only what is used so far.
#pragma once

#include <alloca.h>
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_util.h"

#include "bloo/bl_hudelements.h"

namespace bloo {
struct CProgressBarHudElement {
    enum EProgress_Style {
        kProgressStyle0,
    };
};
} // namespace bloo

// 001951bc: 1 - (scale * t^3 + offset).
inline f32 BlEaseOutCubic(f32 t, f32 scale, f32 offset)
{
    f32 cube = t * t * t;
    return 1.0f - (scale * cube + offset);
}

// a progress bar event (0x44c): the fill fraction and the listener's data. ARM size 0x14.
class blProgressBarEvent : public blEvent {
public:
    // 001953dc
    blProgressBarEvent(u32 type, f32 progress, void* data)
    {
        m_pUserData = data;
        m_type = type;
        m_progress = progress;
    }
    f32 m_progress; // 0x0c
};

// a hud element that shows a value it points at.
template <class T> class CObservingHudElement : public CHudElement {
public:
    // 0019ae48 (int), 0019b5fc (u32), 001614bc (char*)
    CObservingHudElement() { m_pData = nullptr; }
    // 0019b698 / 0019b6e0 (int), 0019b630 / 0019b678 (u32), 001614f0 / 00161538 (char*)
    ~CObservingHudElement() override { m_pData = nullptr; }
    // 0019b1cc (int), 00161304 (char*), 0019b1bc (u32)
    void SetObservedData(const T* data) { m_pData = data; }
    // 0019b784 (int), 00161d80 (char*), 0019c4e4 (u32)
    T GetObservedData() { return *m_pData; }
    // 0019bedc (int), 0019bd3c (u32), 00161c50 (char*)
    int IsObserver() override { return 1; }
    // 0019c6f8 (int), 0019b7d4 (u32), 00161d6c (char*)
    bool HasObservedData() { return m_pData != nullptr; }
    // 0019c70c (int), 0019c4f4 (u32): moves the shown value towards the target: eased while far, else 0.4 a step,
    // snapping once the fraction runs out or it is within 0.1.
    void ProgressUpdate(f32* shown, f32* target, f32* start, f32* fraction, f32* speed)
    {
        if (!BlFloatEqu(*shown, *target, 0.1f)) {
            f32 range = *target - *start;
            bool down = range < 0.0f;
            *fraction = *fraction - *speed;
            *fraction = BlClamp(*fraction, 0.0f, 1.0f);
            if (BlAbs(range) < 15.0f || *fraction <= 0.1f) {
                if (down)
                    *shown = *shown - 0.4f;
                else
                    *shown = *shown + 0.4f;
            } else {
                f32 step = BlEaseOutCubic(*fraction, 1.0f, 0.0f) * range;
                *shown = *start + step;
            }
            if (down)
                *shown = BlClamp(*shown, *target, *start);
            else
                *shown = BlClamp(*shown, *start, *target);
        } else {
            *shown = *target;
            *start = *target;
            *fraction = 1.0f;
        }
        if (*fraction <= 0.0f || BlFloatEqu(*shown, *target, 0.1f)) {
            *shown = *target;
            *start = *target;
            *fraction = 1.0f;
        }
    }

    const T* m_pData; // 0x28
};

// a text field that follows the observed value.
template <class T> class CTextHudElement : public CObservingHudElement<T> {
public:
    // 0019ad9c (int), 0019ad54 (u32), 0016125c (char*)
    CTextHudElement()
    {
        m_pFormat = nullptr;
        m_descriptive = 0;
    }
    // 0019c264 / 0019c2a4 (int), 0019b700 / 0019b740 (u32), 00161bf0 / 00161c30 (char*)
    ~CTextHudElement() override {}
    // 0019add4 (int), 0019ad8c (u32), 00161294 (char*)
    void SetFieldLength(u32 length) { m_fieldLength = length; }
    // 0019b1dc (int)
    void SetFormatString(const char* format) { m_pFormat = format; }
    // 001d095c (u32)
    void UseDescriptiveFormat(int descriptive) { m_descriptive = descriptive; }
    // 0019b5c0 (u32), 001d0cf8 (char*): a fixed text, only while nothing is observed.
    void SetText(const char* text)
    {
        if (!this->HasObservedData())
            this->m_pObject->SetText(text, m_fieldLength, "bloo/bl_hudelements.h", 0xda);
    }
    // 0019c2c4 (int), 0019c3d4 (u32), 00161c5c (char*): prints the observed value (through the format when set).
    void Update() override
    {
        if (!this->HasObservedData())
            return;
        blSceneObject* text = this->m_pObject;
        u32 size = text->GetTextBufferSize();
        char* buffer = (char*)alloca(size);
        if (m_pFormat == nullptr)
            printFunctor<T>::printf(buffer, size, this->GetObservedData(), m_descriptive);
        else
            printFunctorFmt<T>::printf(buffer, m_pFormat, size, this->GetObservedData(), m_descriptive);
        text->SetText(buffer, size, "bloo/bl_hudelements.h", 0x102);
    }

    u32 m_fieldLength;     // 0x2c
    const char* m_pFormat; // 0x30
    int m_descriptive;     // 0x34
};

// a number that counts towards the observed value.
template <class T> class CCounterHudElement : public CTextHudElement<T> {
public:
    // 0019ae7c (u32)
    CCounterHudElement()
    {
        m_speed = 0.01f;
        m_fraction = 1.0f;
        m_target = 0.0f;
        m_start = m_target;
        m_shown = m_start;
    }
    // 0019bcdc / 0019bd1c (u32)
    ~CCounterHudElement() override {}
    // 0019bd48 (u32)
    void Update() override
    {
        if (!this->HasObservedData())
            return;
        m_target = (f32)this->GetObservedData();
        this->ProgressUpdate(&m_shown, &m_target, &m_start, &m_fraction, &m_speed);
        char* buffer = (char*)alloca(this->m_fieldLength);
        printFunctor<T>::printf(buffer, this->m_fieldLength, (T)m_shown, 0);
        this->m_pObject->SetText(buffer, this->m_fieldLength, "bloo/bl_hudelements.h", 0x24a);
    }

    f32 m_fraction; // 0x38
    f32 m_start;    // 0x3c
    f32 m_target;   // 0x40
    f32 m_shown;    // 0x44
    f32 m_speed;    // 0x48
};

// a cropped sprite that follows the observed value.
template <class T> class CProgressBarHudElement : public CObservingHudElement<T> {
public:
    // 0019ade4 (int), 001d0878 (u32)
    CProgressBarHudElement()
    {
        m_style = 4;
        m_size = blVec2{0.0f, 0.0f};
        m_offset = blVec2{0.0f, 0.0f};
    }
    // 0019be64 / 0019bebc (int), 001d176c / 001d17c4 (u32)
    ~CProgressBarHudElement() override {}
    // 0019af88 (int), 001d1004 (u32)
    void SetUpProgress(bloo::CProgressBarHudElement::EProgress_Style style, blRect bounds, T* data, T max)
    {
        blSceneObject* scene = this->GetScene();
        m_pCallbackData = nullptr;
        static const blVec2 kZero = {0.0f, 0.0f};
        if (!BlVec2_Equ(kZero, m_unknown58, 0.001f)) {
            m_offset.x = 0.0f;
            m_offset.y = 0.0f;
        }
        m_style = style;
        m_max = (f32)max;
        m_speed = 0.03f;
        m_fraction = 1.0f;
        m_size = BlRect_GetDimensions(bounds);
        m_size.x = (f32)BlFloatCeiling(m_size.x);
        m_size.y = (f32)BlFloatCeiling(m_size.y);
        if (scene->GetRenderStyle() == 2)
            scene->SetClippingDims(m_size.x, m_size.y);
        this->SetObservedData(data);
        if (data != nullptr) {
            m_target = (f32)this->GetObservedData();
            m_start = m_target;
            m_shown = m_start;
        }
    }
    // 0019b0c0 (int, DefaultHud)
    template <class L> void AttachPercentageCallback(L* object, void (L::*method)(blEvent*), void* data)
    {
        m_callback.Clear();
        m_callback.Bind(object, method);
        m_pCallbackData = data;
    }
    // 0019b350 (int)
    void RemovePercentageCallback() { m_callback.Clear(); }
    // 0019bee8 (int), 001d17e4 (u32): crops the sprite to the fraction (style 0 sideways, 2 upwards; a render style 4
    // sprite is stretched instead) and reports it.
    void Update() override
    {
        if (!this->HasObservedData())
            return;
        blSceneObject* scene = this->GetScene();
        m_target = (f32)this->GetObservedData();
        this->ProgressUpdate(&m_shown, &m_target, &m_start, &m_fraction, &m_speed);
        if (m_max == 0.0f)
            m_max = 1.0f;
        blVec2 position = {0.0f, 0.0f};
        blVec2 clip = {0.0f, 0.0f};
        f32 progress = BlClamp(m_shown / m_max, 0.0f, 1.0f);
        if (m_callback.Exists()) {
            blProgressBarEvent event(0x44c, progress, m_pCallbackData);
            m_callback.Call(&event);
        }
        if (scene->GetRenderStyle() == 4) {
            if (progress > 0.0f) {
                scene->SetWidth((m_size.x - 25.0f) * progress + 25.0f);
                scene->SetVisible(1);
            } else {
                scene->SetVisible(0);
            }
        } else if (m_style == 0) {
            f32 half = (f32)BlRound(BlAbs(m_size.x - scene->GetWidth()) * 0.5f);
            clip.x = half;
            position.x = position.x - half;
            f32 size = m_size.x;
            f32 filled = (f32)BlFloatCeiling(progress * size);
            f32 empty = size - filled;
            position.x = position.x - (m_offset.x + empty);
            clip.x = clip.x + empty;
            clip.y = clip.y + m_offset.y;
        } else if (m_style == 2) {
            f32 half = (f32)BlRound(BlAbs(m_size.y - scene->GetHeight()) * 0.5f);
            clip.y = clip.y - half;
            position.y = position.y - half;
            f32 size = m_size.y;
            f32 filled = (f32)BlFloatCeiling(progress * size);
            f32 empty = size - filled;
            position.y = position.y + (m_offset.y + empty);
            clip.x = clip.x + m_offset.x;
            clip.y = clip.y + empty;
        }
        scene->SetClippingOffset(clip.x, clip.y);
        scene->SetPosition(position);
    }

    u32 m_style;               // 0x2c: EProgress_Style
    f32 m_fraction;            // 0x30
    f32 m_start;               // 0x34
    f32 m_target;              // 0x38
    f32 m_shown;               // 0x3c
    f32 m_max;                 // 0x40
    f32 m_speed;               // 0x44
    blVec2 m_size;             // 0x48: the full bar
    blVec2 m_offset;           // 0x50
    blVec2 m_unknown58;        // 0x58
    blCallbackWrapper m_callback; // 0x60
    void* m_pCallbackData;     // 0x6c
};
