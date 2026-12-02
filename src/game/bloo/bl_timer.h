// delayed callbacks: up to 256 timed objects and 256 persistent delays. ARM size 0x3818. from bl_timer.h.
#pragma once

#include "bl_callbackwrapper.h"
#include "bl_guardedarray.h"
#include "bl_singleton.h"
#include "bl_func.h"
#include "bl_mutex.h"
#include "bl_serializationmanager.h"

const char* BlGetAppName();

// raised by a persistent delay that expired while the game was not running.
class blTimerEvent : public blEvent {
public:
    // 0017e4bc: the sender is left unset.
    blTimerEvent(u32 type, f32 intervals, u32 id)
    {
        m_type = type;
        m_intervals = intervals;
        m_id = id;
    }

    f32 m_intervals; // 0x0c
    u32 m_id;        // 0x10
};

class blTimer : public blSingleton<blTimer> {
public:
    // ARM size 0x28.
    struct STimedObject {
        // 000c0908
        STimedObject() {}
        // 000c0920
        ~STimedObject() {}
        // 0030bea8
        STimedObject(const STimedObject& other)
            : callback(other.callback), expiry(other.expiry), unknown18(other.unknown18), delay(other.delay),
              id(other.id), pObject(other.pObject)
        {
        }

        // 000c0a94
        STimedObject& operator=(const STimedObject& other)
        {
            callback = other.callback;
            expiry = other.expiry;
            unknown18 = other.unknown18;
            delay = other.delay;
            id = other.id;
            pObject = other.pObject;
            return *this;
        }

        blCallbackWrapper callback; // 0x00
        f64 expiry;                 // 0x10: milliseconds since the reference date
        u32 unknown18;              // 0x18
        u32 delay;                  // 0x1c: milliseconds
        uintptr_t id;               // 0x20: the user data, pointer sized so a pointer survives on 64-bit hosts
        void* pObject;              // 0x24: the listener, for RemoveDelay(T*)
    };

    // ARM size 0x10.
    struct SPersistentData {
        u32 id;     // 0x00
        u32 unknown4;
        f64 expiry; // 0x08: seconds since the reference date
    };

    // the persistent delays as saved. ARM size 0x1008.
    struct SSaveData {
        u32 count;                                     // 0x0000
        u32 unknown4;                                  // 0x0004
        blGuardedArray<SPersistentData, 256> persistent; // 0x0008
    };

    // 000c09bc
    blTimer()
    {
        m_count = 0;
        BlMemZero(&m_save, sizeof(SSaveData));
        char name[32];
        BlStrPrintf(__FILE__, 0x34, name, 0x1f, "/timer_update_%s", BlGetAppName());
        m_pMutex = BlMutex_Create(name);
    }

    // 0030bc44
    ~blTimer() { BlMutex_Destroy(m_pMutex); }

    // 0030bc8c
    void Init()
    {
        blSingleton<blSerializationManager>::Instance()->RegisterSerializationData(BlHash("blTimer_Serialize_TypeID"),
            BlHash("blTimer_Serialize_Name"), 1, &m_save, this, &blTimer::OnConflictingSaveData);
    }

    // 0030bd08
    void OnConflictingSaveData(blEvent* event) {}

    // 0030bd18: calls back the first expired object only, once per update.
    void Update()
    {
        BlMutex_Lock(m_pMutex);
        f64 now = BlSecondsSinceReferenceDate(0) * 1000.0;
        for (u32 i = 0; i < m_count; i++) {
            STimedObject timed(m_timed[i]);
            if (timed.expiry <= now) {
                u32 id = static_cast<u32>(timed.id);
                if (id != 0)
                    ClearPersistentDelay(id);
                blTimerEvent event(800, 1.0f, 0);
                event.m_id = id;
                event.m_pUserData = reinterpret_cast<void*>(timed.id);
                event.m_intervals = (f32)((now - timed.expiry) / (f64)timed.delay + 1.0);
                m_timed.RemoveAt(i);
                m_count--;
                timed.callback.Call(&event);
                break;
            }
        }
        BlMutex_Unlock(m_pMutex);
    }

    // 002654a0
    void ClearAllPersistentDelays() { BlMemZero(&m_save, sizeof(SSaveData)); }

    // 001aaab0: the object is left unset.
    void AddDelay(u32 milliseconds, void (*callback)(blEvent*), void* userData)
    {
        if (!BlIsInMainThread())
            BlMutex_Lock(m_pMutex);
        STimedObject timed;
        timed.expiry = BlSecondsSinceReferenceDate(0) * 1000.0 + (f64)milliseconds;
        timed.callback.Bind(callback);
        timed.delay = milliseconds;
        timed.id = reinterpret_cast<uintptr_t>(userData);
        m_timed[m_count++] = timed;
        if (!BlIsInMainThread())
            BlMutex_Unlock(m_pMutex);
    }

    // 0017e504
    void ClearPersistentDelay(u32 id)
    {
        for (u32 i = 0; i < m_save.count; i++) {
            if (m_save.persistent[i].id == id) {
                m_save.persistent.RemoveAt(i);
                m_save.count--;
                return;
            }
        }
    }

    // 0017e57c: seconds.
    u32 GetPersistentTimeRemaining(u32 id)
    {
        f64 now = BlSecondsSinceReferenceDate(0);
        return BlMax(0, (int)((f64)GetPersistentTimerExpiration(id) - now));
    }

    // 0017e5d8: the timed object's delay in seconds.
    u32 GetPersistentDelay(u32 id)
    {
        for (u32 i = 0; i < m_count; i++) {
            if (m_timed[i].id == id)
                return m_timed[i].delay / 1000;
        }
        return 0;
    }

    // 0017e64c
    int HasPersistentDelay(u32 id)
    {
        for (u32 i = 0; i < m_save.count; i++) {
            if (m_save.persistent[i].id == id)
                return 1;
        }
        return 0;
    }

    // 0017e6ac: the first timed object and the first persistent delay with the id.
    void RemoveDelay(u32 id)
    {
        u32 i;
        for (i = 0; i < m_count; i++) {
            if (m_timed[i].id == id)
                break;
        }
        if (i >= m_count)
            return;
        m_timed.RemoveAt(i);
        m_count--;
        for (i = 0; i < m_save.count; i++) {
            if (m_save.persistent[i].id == id)
                break;
        }
        if (i >= m_save.count)
            return;
        m_save.persistent.RemoveAt(i);
        m_save.count--;
    }

    // 0017e784
    u32 GetPersistentTimerExpiration(u32 id)
    {
        for (u32 i = 0; i < m_save.count; i++) {
            if (m_save.persistent[i].id == id)
                return (u32)m_save.persistent[i].expiry;
        }
        return 0;
    }

    // instances: 000c34f0 (blCarousel), 000c7240 (blEffectManager), one per listener class. a non-zero delay
    // replaces milliseconds as the stored delay.
    template <class T>
    void AddDelay(u32 milliseconds, T* object, void (T::*method)(blEvent*), void* userData, u32 delay)
    {
        if (!BlIsInMainThread())
            BlMutex_Lock(m_pMutex);
        STimedObject timed;
        timed.expiry = BlSecondsSinceReferenceDate(0) * 1000.0 + (f64)milliseconds;
        timed.callback.Bind(object, method);
        timed.pObject = object;
        timed.id = reinterpret_cast<uintptr_t>(userData);
        timed.delay = milliseconds;
        if (delay != 0)
            timed.delay = delay;
        m_timed[m_count++] = timed;
        if (!BlIsInMainThread())
            BlMutex_Unlock(m_pMutex);
    }

    // instances: 000f2220 (blSceneObject), 00173130 (DEnemy), 0017dc5c (DNPC), 0018ee80 (DPlayer).
    // 001c71cc (void (blEvent*)) compares the function against the object field, which AddDelay(fn) leaves unset.
    template <class T> void RemoveDelay(T* object)
    {
        for (u32 i = 0; i < m_count; i++) {
            if (m_timed[i].pObject == reinterpret_cast<void*>(object)) {
                m_timed.RemoveAt(i);
                m_count--;
                i--;
            }
        }
    }

    // instances: 0018ffd8 (DPlayer), 001523e8 (blTeamManager), 0018f4cc (EpisodeManager). removes the first match;
    // a null user data matches any id.
    template <class T> void RemoveDelay(T* object, void (T::*method)(blEvent*), void* userData)
    {
        for (u32 i = 0; i < m_count; i++) {
            if (m_timed[i].pObject == object && m_timed[i].callback.Compare(object, method)) {
                bool keep = userData != nullptr && m_timed[i].id != reinterpret_cast<uintptr_t>(userData);
                if (!keep) {
                    m_timed.RemoveAt(i);
                    m_count--;
                    return;
                }
            }
        }
    }

    // instances: 0018f908 (DPlayer), 001c5568 (EpisodeManager). a delay that survives restarts: an expired one
    // calls back at once with the number of intervals passed, a pending one is re-added for the time left.
    template <class T>
    void AddPersistentDelay(u32 id, u32 seconds, T* object, void (T::*method)(blEvent*), u32 interval)
    {
        if (seconds == 0)
            return;
        f64 expiry = (f64)GetPersistentTimerExpiration(id);
        if (expiry != 0.0) {
            blCallbackWrapper callback;
            callback.Bind(object, method);
            if (BlSecondsSinceReferenceDate(0) > expiry) {
                ClearPersistentDelay(id);
                f64 passed = BlSecondsSinceReferenceDate(0) - expiry;
                blTimerEvent event(0x321, (f32)(passed / (f64)(f32)seconds + 1.0), id);
                callback.Call(&event);
            } else {
                RemoveDelay(object, method, nullptr);
                u32 left = (u32)((expiry - BlSecondsSinceReferenceDate(0)) * 1000.0);
                AddDelay(left, object, method, (void*)(uintptr_t)id, seconds * 1000);
            }
            return;
        }
        if (interval == 0)
            interval = seconds;
        AddDelay(seconds * 1000, object, method, (void*)(uintptr_t)id, interval * 1000);
        SPersistentData data;
        data.id = id;
        data.expiry = BlSecondsSinceReferenceDate(0) + (f64)seconds;
        memcpy(&m_save.persistent[m_save.count++], &data, sizeof(data));
    }

    u32 m_count;                                  // 0x0000
    u32 m_unknown4;                               // 0x0004
    blGuardedArray<STimedObject, 256> m_timed;    // 0x0008: the host callback wrapper is larger, so no offset checks
    void* m_pMutex;                               // 0x2808
    u32 m_unknown280c;                            // 0x280c
    SSaveData m_save;                             // 0x2810: the serialized part
};
