// a pool of count units of {value, next, prev} in one malloc'd block. maxBytes is only checked with an error.
#pragma once

#include "bl_debug.h"

#include <cstdlib>
#include <new>

template <class T, u32 maxBytes> class blDynamicPool {
public:
    struct blPoolUnit {
        T value;
        blPoolUnit* pNext;
        blPoolUnit* pPrev;
    };

    blPoolUnit* m_pFree;  // 0x00
    blPoolUnit* m_pHead;  // 0x04
    blPoolUnit* m_pUnits; // 0x08
    u32 m_count;          // 0x0c
    u32 m_unknown10;      // 0x10: never set

    // every unit but the last gets a default value assigned (over zeroed memory), as in the original.
    blDynamicPool(u32 count)
    {
        if (count * sizeof(blPoolUnit) > maxBytes)
            BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
        m_pUnits = static_cast<blPoolUnit*>(malloc(count * sizeof(blPoolUnit)));
        m_pFree = m_pUnits;
        m_pHead = nullptr;
        BlMemZero(m_pUnits, count * sizeof(blPoolUnit));
        for (u32 i = 0; i < count - 1; i++) {
            m_pUnits[i].value = T();
            m_pUnits[i].pNext = &m_pUnits[i + 1];
        }
        m_count = 0;
    }

    // destroys only the values on the free list, as in the original.
    ~blDynamicPool()
    {
        for (blPoolUnit* unit = m_pFree; unit != nullptr; unit = unit->pNext)
            unit->value.~T();
        if (m_pUnits != nullptr)
            free(m_pUnits);
    }

    static blPoolUnit* GetPoolUnitFromValue(T* value) { return reinterpret_cast<blPoolUnit*>(value); }

    // builds a fresh value in every free unit.
    void ConstructAllObjects()
    {
        for (blPoolUnit* unit = m_pFree; unit != nullptr; unit = unit->pNext)
            unit->value = *new (&unit->value) T();
    }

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
        m_count++;
        return &unit->value;
    }

    // reserves a unit and copies value into it (no check, like Reserve()). 001267c0 (bl_quests' instance).
    T* Reserve(const T& value)
    {
        T* unit = Reserve();
        *unit = value;
        return unit;
    }

    void Release(T* value)
    {
        blPoolUnit* unit = GetPoolUnitFromValue(value);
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

    void ReleaseAll()
    {
        blPoolUnit* unit = m_pHead;
        while (unit != nullptr) {
            blPoolUnit* next = unit->pNext;
            unit->pNext = m_pFree;
            m_pFree = unit;
            unit = next;
        }
        m_pHead = nullptr;
        m_count = 0;
    }

    bool IterationHasNext(T* value)
    {
        if (value == nullptr)
            return m_pHead != nullptr;
        return GetPoolUnitFromValue(value)->pNext != nullptr;
    }

    T* IterationNext(T* value)
    {
        blPoolUnit* unit = value == nullptr ? m_pHead : GetPoolUnitFromValue(value)->pNext;
        return unit != nullptr ? &unit->value : nullptr;
    }
};
