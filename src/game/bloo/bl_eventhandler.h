// event listeners: up to N callbacks, each for one event type. ARM size 0x18 * N + 0x18.
#pragma once

#include "bl_callbackwrapper.h"
#include "bl_guardedarray.h"

template <u32 N> class blEventHandler {
public:
    // ARM size 0x18.
    struct SCallbackInfo {
        blCallbackWrapper callback; // 0x00
        u32 type;                   // 0x0c
        void* pUserData;            // 0x10
        int enabled;                // 0x14: callbacks added while raising wait until the raise ends

        SCallbackInfo& operator=(const SCallbackInfo& other)
        {
            callback = other.callback;
            type = other.type;
            pUserData = other.pUserData;
            enabled = other.enabled;
            return *this;
        }
    };

    // 000cddc0 (blEventHandler<40>)
    blEventHandler()
    {
        m_raiseDepth = 0;
        m_count = 0;
        m_allowDuplicates = 0;
        m_breakOnFirst = 0;
        m_consumeEvents = 1;
    }

    // 000cde18 (blEventHandler<40>)
    ~blEventHandler()
    {
        RemoveAllEventCallbacks();
        m_count = 0;
    }

    // 000cdef4 (blEventHandler<40>)
    virtual void Update() { m_breakOnFirst = 0; }

    // 000cde64 (blEventHandler<40>)
    void CreateEH()
    {
        m_count = 0;
        m_allowDuplicates = 0;
        m_breakOnFirst = 0;
        m_consumeEvents = 1;
        m_raiseDepth = 0;
    }

    // 000cde98 (blEventHandler<40>)
    void DestroyEH()
    {
        RemoveAllEventCallbacks();
        m_count = 0;
    }

    // 000cdeb0 (blEventHandler<40>)
    void RemoveAllEventCallbacks()
    {
        while (m_count != 0) {
            m_callbacks[0].callback.Clear();
            RemoveAt(0);
            m_count--;
        }
    }

    // 000e57e8 (blEventHandler<40>)
    void BreakOnFirstEvent() { m_breakOnFirst = 1; }

    // 000e58d0 (blEventHandler<40>)
    void EnableDuplicateEventListener() { m_allowDuplicates = 1; }

    // 000c2ec0 (blEventHandler<40>, blTweener): an existing listener for the same type, object and method is not
    // added twice unless duplicates are allowed.
    template <class T> void AddEventCallback(u32 type, T* object, void (T::*method)(blEvent*), void* userData)
    {
        if (m_allowDuplicates == 0) {
            for (u32 i = 0; i < m_count; i++) {
                if (m_callbacks[i].type == type && m_callbacks[i].callback.Compare(object, method) != 0)
                    return;
            }
        }
        SCallbackInfo info;
        info.callback.Bind(object, method);
        info.type = type;
        info.pUserData = userData;
        info.enabled = m_raiseDepth == 0;
        m_callbacks[m_count++] = info;
    }

    // 000c2dfc (blEventHandler<40>, blTweener)
    template <class T> void RemoveEventCallback(u32 type, T* object, void (T::*method)(blEvent*))
    {
        for (u32 i = 0; i < m_count; i++) {
            if (m_callbacks[i].type == type && m_callbacks[i].callback.Compare(object, method) != 0) {
                m_callbacks[i].callback.Clear();
                RemoveAt(i);
                m_count--;
                return;
            }
        }
    }

    // 000cd538 (blEventHandler<40>): calls each enabled listener of the event's type once, scanning again from the
    // start after each call (listeners may change the list); listeners are enabled again when the outer raise ends.
    void RaiseEvent(blEvent* event)
    {
        bool called = true;
        m_raiseDepth++;
        while (called && m_breakOnFirst == 0) {
            called = false;
            for (u32 i = 0; i < m_count; i++) {
                if (m_callbacks[i].enabled != 0 && m_callbacks[i].type == event->m_type) {
                    m_callbacks[i].enabled = 0;
                    if (m_callbacks[i].pUserData != nullptr)
                        event->m_pUserData = m_callbacks[i].pUserData;
                    m_callbacks[i].callback.Call(event);
                    called = true;
                    break;
                }
            }
        }
        m_raiseDepth--;
        if (m_raiseDepth == 0) {
            for (u32 i = 0; i < m_count; i++)
                m_callbacks[i].enabled = 1;
        }
    }

    // 0021cbec (40): later handlers stop seeing an event this one took.
    void EnableEventConsumption() { m_consumeEvents = 1; }
    // 0021cdc4 (40)
    void DisableEventConsumption() { m_consumeEvents = 0; }

protected:
    // 000c384c (blEventHandler<40>): blGuardedArray::RemoveAt shifts every later slot down, to the end of the array.
    void RemoveAt(u32 index)
    {
        for (u32 next = index + 1; next < N; next++) {
            m_callbacks[index] = m_callbacks[next];
            index = next;
        }
    }

    int m_raiseDepth;                                // 0x04
    u32 m_count;                                     // 0x08
    blGuardedArray<SCallbackInfo, N> m_callbacks;    // 0x0c
    int m_allowDuplicates;                           // 0x0c + 0x18 N
    int m_breakOnFirst;                              // + 4
    int m_consumeEvents;                             // + 8
};
