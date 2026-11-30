// growable arrays of plain items, from bl_mutablearray.h.
#pragma once

#include "bl_debug.h"

template <class T> class blMutableArray {
public:
    u32 m_capacity; // 0x0
    u32 m_count; // 0x4
    T* m_pData; // 0x8

    blMutableArray()
    {
        m_capacity = 0;
        m_count = 0;
        m_pData = nullptr;
    }

    // 001c50bc (zamf::SEpisode)
    void Free()
    {
        if (m_pData != nullptr)
            free(m_pData);
        m_pData = nullptr;
        m_capacity = 0;
        m_count = 0;
    }

    // 001c6718 (zamf::SEpisode)
    void Sort(int (*compare)(const void*, const void*)) { BlQSort(m_pData, m_count, sizeof(T), compare); }

    // 000d40ec (blIAPProduct): keeps the memory.
    void RemoveAllItems() { m_count = 0; }

    ~blMutableArray()
    {
        if (m_pData != nullptr && m_pData != nullptr)
            free(m_pData);
    }

    // doubles the capacity, or grows to the count asked if that is more.
    blErrorCode EnsureCapacity(u32 count)
    {
        if (m_capacity >= count)
            return kBlErrorSuccess;
        u32 capacity = BlMax(m_capacity * 2, count);
        T* data = static_cast<T*>(malloc(capacity * sizeof(T)));
        if (data == nullptr)
            return BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        if (m_pData != nullptr) {
            BlMemCpy(data, m_pData, m_count * sizeof(T));
            if (m_pData != nullptr)
                free(m_pData);
        }
        m_pData = data;
        m_capacity = capacity;
        return kBlErrorSuccess;
    }

    blErrorCode PushBack(const T& item)
    {
        blErrorCode error = EnsureCapacity(m_count + 1);
        if (error != kBlErrorSuccess)
            return error;
        m_pData[m_count] = item;
        m_count++;
        return kBlErrorSuccess;
    }

    u32 GetNumItems() { return m_count; }

    // grows the array to take the index, as in the original.
    T& operator[](u32 index)
    {
        EnsureCapacity(index + 1);
        m_count = BlMax(m_count, index + 1);
        return m_pData[index];
    }
};
