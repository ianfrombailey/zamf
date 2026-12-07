// fixed ring queues of N items, from bl_queue.h.
#pragma once

#include "bl.h"

template <class T, u32 N> class blQueue {
public:
    u32 m_head; // 0x0
    T m_items[N]; // 0x8 for 8 byte aligned items
    u32 m_count;

    // 0029a750 (one instance): head and count start at zero.
    blQueue()
    {
        m_head = 0;
        m_count = 0;
    }

    u32 GetNumItems() { return m_count; }

    // free slots.
    u32 Capacity() { return N - m_count; }

    void Clear()
    {
        m_head = 0;
        m_count = 0;
    }

    T* Peek()
    {
        if (GetNumItems() == 0)
            return nullptr;
        return &m_items[m_head];
    }

    // does not check for a full queue.
    void Push(T item)
    {
        BlMemCpy(&m_items[(m_head + m_count) % N], &item, sizeof(T));
        m_count++;
    }

    void Pop()
    {
        m_head = (m_head + 1) % N;
        m_count--;
    }

    void Pop(T& item)
    {
        BlMemCpy(&item, &m_items[m_head], sizeof(T));
        m_head = (m_head + 1) % N;
        m_count--;
    }

    // moves the head item to the back.
    void CycleHead()
    {
        if (GetNumItems() > 1) {
            T item;
            Pop(item);
            Push(item);
        }
    }
};
