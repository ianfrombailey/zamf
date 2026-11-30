// stacks of up to N items on the heap, from bl_stack.h.
#pragma once

#include "bl_debug.h"

#include <cstdlib>

template <class T, u32 N> class blStack {
public:
    T* m_pData; // 0x0
    int m_top; // 0x4: -1 when empty
    int m_capacity; // 0x8

    blStack()
    {
        T* data = static_cast<T*>(malloc(N * sizeof(T)));
        if (data == nullptr) {
            BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
            return;
        }
        m_pData = data;
        m_capacity = N;
        m_top = -1;
    }

    ~blStack()
    {
        if (m_pData != nullptr)
            free(m_pData);
        m_pData = nullptr;
        m_capacity = 0;
        m_top = -1;
    }

    bool IsEmpty() { return m_top < 0; }

    bool IsFull() { return m_top >= m_capacity - 1; }

    void Push(T item)
    {
        if (IsFull()) {
            BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, __LINE__, false);
            return;
        }
        m_top++;
        m_pData[m_top] = item;
    }

    T Pop()
    {
        if (IsEmpty()) {
            BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
            return T();
        }
        T item = m_pData[m_top];
        m_top--;
        return item;
    }

    T Top()
    {
        if (IsEmpty()) {
            BlDebug_PushError(kBlErrorBadOperation, __FILE__, __LINE__, false);
            return T();
        }
        return m_pData[m_top];
    }
};
