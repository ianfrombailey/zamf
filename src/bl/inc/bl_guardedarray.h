// arrays that know their element count. blDynamicGuardedArray wraps memory it does not own; the original's index
// checks are compiled out, so operator[] does no bounds check.
#pragma once

#include "bl.h"

#ifndef NDEBUG
#include <cstdio>
#include <dlfcn.h>
// dev aid: debug builds log an index past the end (the original's checks are compiled out, so release does not).
#define BL_GUARDED_CHECK(index, count)                                                                       \
    do {                                                                                                     \
        if ((index) >= (count)) {                                                                            \
            Dl_info info_ = {};                                                                              \
            void* at_ = __builtin_return_address(0);                                                         \
            dladdr(at_, &info_);                                                                             \
            std::fprintf(stderr, "guarded: index %u of %u at +0x%lx\n", static_cast<unsigned>(index),          \
                static_cast<unsigned>(count),                                                                \
                static_cast<unsigned long>(static_cast<char*>(at_) - static_cast<char*>(info_.dli_fbase)));  \
        }                                                                                                    \
    } while (0)
#else
#define BL_GUARDED_CHECK(index, count) ((void)0)
#endif

// ARM size 8.
template <class T> class blDynamicGuardedArray {
public:
    T* m_pData;  // 0x00
    u32 m_count; // 0x04

    blDynamicGuardedArray()
    {
        m_pData = nullptr;
        m_count = 0;
    }

    blDynamicGuardedArray(void* data, u32 count)
    {
        m_pData = static_cast<T*>(data);
        m_count = count;
    }

    T* GetData() { return m_pData; }
    T& operator[](u32 index)
    {
        BL_GUARDED_CHECK(index, m_count);
        return m_pData[index];
    }
    const T& operator[](u32 index) const
    {
        BL_GUARDED_CHECK(index, m_count);
        return m_pData[index];
    }
};

// a fixed array of N items (run4). the original's index checks are compiled out.
template <class T, u32 N> class blGuardedArray {
public:
    T m_data[N]; // 0x00

    T& operator[](u32 index)
    {
        BL_GUARDED_CHECK(index, N);
        return m_data[index];
    }
    // 0018f740 (float, 16), 0018f74c (int, 16)
    T* GetData() { return m_data; }
    const T& operator[](u32 index) const
    {
        BL_GUARDED_CHECK(index, N);
        return m_data[index];
    }

    // 001c5318 (zamf::SRankData, 5)
    static u32 GetCapacity() { return N; }

    // shifts every later item down by one, to the end of the array.
    void RemoveAt(u32 index)
    {
        for (u32 next = index + 1; next < N; next++) {
            m_data[index] = m_data[next];
            index = next;
        }
    }

    // 000c3364 (blCarousel*, 6): removes the first item equal to item; 0 when there is none.
    int Remove(const T& item)
    {
        for (u32 i = 0; i < N; i++) {
            if (m_data[i] == item) {
                RemoveAt(i);
                return 1;
            }
        }
        return 0;
    }
};
