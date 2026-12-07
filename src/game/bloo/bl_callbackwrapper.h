// a bound member function taking a blEvent*. the original wraps Don Clugston's FastDelegate1<blEvent*, void>; this
// keeps the object, a copy of the member pointer and a typed thunk instead (portable, same behaviour).
// the DelegateMemento members fold into this class: ctor 000c07fc and clear 000c081c are Clear, SetMementoFrom
// 000c088c is operator=, IsEqual 000c0838 is operator==, operator! 000dcc70 is !Exists.
#pragma once

#include "bl_event.h"

#include <cstring>

class blCallbackWrapper {
public:
    // 000c08f0
    blCallbackWrapper() { Clear(); }
    // 000c08ac
    ~blCallbackWrapper() { Clear(); }

    // 000dcce0
    blCallbackWrapper(const blCallbackWrapper& other) { *this = other; }

    // 000dcc9c
    bool Exists() const { return m_invoke != nullptr; }

    // 000dccbc
    bool operator==(const blCallbackWrapper& other) const
    {
        return m_pObject == other.m_pObject && m_invoke == other.m_invoke &&
            memcmp(m_method, other.m_method, sizeof(m_method)) == 0;
    }

    // 0017e4ec: a plain function.
    void Bind(void (*function)(blEvent*))
    {
        static_assert(sizeof(function) <= sizeof(m_method), "function pointer size");
        Clear();
        memcpy(m_method, &function, sizeof(function));
        m_invoke = &InvokeFunction;
    }

    // 000c0a78
    blCallbackWrapper& operator=(const blCallbackWrapper& other)
    {
        m_pObject = other.m_pObject;
        m_invoke = other.m_invoke;
        memcpy(m_method, other.m_method, sizeof(m_method));
        return *this;
    }

    // 000c08dc
    void Clear()
    {
        m_pObject = nullptr;
        m_invoke = nullptr;
        memset(m_method, 0, sizeof(m_method));
    }

    // 000c08c4
    void Call(blEvent* event) const
    {
        if (m_invoke != nullptr)
            m_invoke(m_pObject, m_method, event);
    }

    // instances: 000c389c (blTweener) and one per listener class.
    template <class T> void Bind(T* object, void (T::*method)(blEvent*))
    {
        static_assert(sizeof(method) <= sizeof(m_method), "member pointer size");
        Clear();
        m_pObject = object;
        memcpy(m_method, &method, sizeof(method));
        m_invoke = &Invoke<T>;
    }

    // instances: 000c380c (blTweener) and one per listener class.
    template <class T> int Compare(T* object, void (T::*method)(blEvent*)) const
    {
        blCallbackWrapper other;
        other.Bind(object, method);
        int same = m_pObject == other.m_pObject && m_invoke == other.m_invoke &&
            memcmp(m_method, other.m_method, sizeof(m_method)) == 0;
        other.Clear();
        return same;
    }

private:
    static void InvokeFunction(void*, const unsigned char* bytes, blEvent* event)
    {
        void (*function)(blEvent*);
        memcpy(&function, bytes, sizeof(function));
        function(event);
    }

    template <class T> static void Invoke(void* object, const unsigned char* bytes, blEvent* event)
    {
        void (T::*method)(blEvent*);
        memcpy(&method, bytes, sizeof(method));
        (static_cast<T*>(object)->*method)(event);
    }

    void* m_pObject;
    void (*m_invoke)(void* object, const unsigned char* bytes, blEvent* event);
    unsigned char m_method[16];
};
