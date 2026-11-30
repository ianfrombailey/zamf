// fixed size pools: N units of {value, next, prev} with a free list and a used list. the used list's newest unit is
// m_pHead; iteration walks from it. the original keeps the value at the start of the unit, so a value pointer is a
// unit pointer.
#pragma once

#include "bl.h"

template <class T, u32 N> class blPool {
public:
    struct blPoolUnit {
        T value;
        blPoolUnit* pNext;
        blPoolUnit* pPrev;
    };

    // ARM: 0x10 + N * (sizeof(T) + 8)
    blPoolUnit* m_pFree;   // 0x00
    blPoolUnit* m_pHead;   // 0x04
    blPoolUnit* m_pTail;   // 0x08: the oldest used unit
    blPoolUnit m_units[N]; // 0x0c
    u32 m_count;

    // only sizeof(T) * N bytes are zeroed, as in the original, which leaves the end of the units as they were.
    blPool()
    {
        m_pFree = &m_units[0];
        m_pHead = nullptr;
        m_pTail = nullptr;
        BlMemZero(m_units, sizeof(T) * N);
        for (u32 i = 0; i < N - 1; i++)
            m_units[i].pNext = &m_units[i + 1];
        m_units[N - 1].pNext = nullptr;
        m_count = 0;
    }

    ~blPool() {}

    static blPoolUnit* GetPoolUnitFromValue(T* value) { return reinterpret_cast<blPoolUnit*>(value); }

    bool CanReserve() { return m_pFree != nullptr; }

    u32 GetNumItems() { return m_count; }

    // no check for an empty free list (callers use CanReserve).
    T* Reserve()
    {
        blPoolUnit* unit = m_pFree;
        m_pFree = m_pFree->pNext;
        unit->pPrev = nullptr;
        unit->pNext = m_pHead;
        if (m_pHead != nullptr)
            m_pHead->pPrev = unit;
        m_pHead = unit;
        if (m_pTail == nullptr)
            m_pTail = unit;
        m_count++;
        return &unit->value;
    }

    void Release(T* value)
    {
        blPoolUnit* unit = GetPoolUnitFromValue(value);
        if (m_pTail == unit)
            m_pTail = m_pTail->pPrev;
        blPoolUnit* prev = unit->pPrev;
        blPoolUnit* next = unit->pNext;
        if (prev == nullptr) {
            m_pHead = next;
            if (next != nullptr)
                next->pPrev = nullptr;
        } else {
            prev->pNext = next;
            if (next != nullptr)
                next->pPrev = prev;
        }
        unit->pNext = m_pFree;
        m_pFree = unit;
        m_count--;
    }

    // callback sees each used value before it goes back on the free list.
    void ReleaseAll(int (*callback)(T* value, void* context), void* context)
    {
        blPoolUnit* unit = m_pHead;
        while (unit != nullptr) {
            if (callback != nullptr)
                callback(&unit->value, context);
            blPoolUnit* next = unit->pNext;
            unit->pNext = m_pFree;
            m_pFree = unit;
            unit = next;
        }
        m_pHead = nullptr;
        m_pTail = nullptr;
        m_count = 0;
    }

    void ReleaseAll() { ReleaseAll(nullptr, nullptr); }

    // value is null to start.
    bool IterationHasNext(T* value)
    {
        if (value == nullptr)
            return m_pHead != nullptr;
        return GetPoolUnitFromValue(value)->pNext != nullptr;
    }

    T* IterationNext(T* value)
    {
        blPoolUnit* unit;
        if (value == nullptr)
            unit = m_pHead;
        else
            unit = GetPoolUnitFromValue(value)->pNext;
        return unit != nullptr ? &unit->value : nullptr;
    }
};
