// hash tables keyed by a u32 (usually a BlHash), with 1 << bits buckets and entries from a dynamic pool.
#pragma once

#include "bl_dynamicpool.h"

#include <cstddef>

template <class T, int bits> class blHashTable {
public:
    struct blHashTableEntry {
        blHashTableEntry* pNext; // 0x00
        u32 key;                 // 0x04
        T value;                 // 0x08
    };

    blDynamicPool<blHashTableEntry, 0xffffffff>* m_pPool; // 0x00
    blHashTableEntry* m_buckets[1 << bits];               // 0x04

    blHashTable(u32 count)
    {
        m_pPool = new blDynamicPool<blHashTableEntry, 0xffffffff>(count);
        for (u32 i = 0; i < (1u << bits); i++)
            m_buckets[i] = nullptr;
    }

    ~blHashTable()
    {
        m_pPool->ReleaseAll();
        delete m_pPool;
        m_pPool = nullptr;
    }

    static blHashTableEntry* L_GetHashTableEntryFromValue(T* value)
    {
        return reinterpret_cast<blHashTableEntry*>(reinterpret_cast<u8*>(value) - offsetof(blHashTableEntry, value));
    }

    u32 GetNumItems() { return m_pPool->GetNumItems(); }

    bool ItemExists(u32 key)
    {
        for (blHashTableEntry* entry = m_buckets[key & ((1 << bits) - 1)]; entry != nullptr; entry = entry->pNext) {
            if (entry->key == key)
                return true;
        }
        return false;
    }

    T* GetItem(u32 key)
    {
        for (blHashTableEntry* entry = m_buckets[key & ((1 << bits) - 1)]; entry != nullptr; entry = entry->pNext) {
            if (entry->key == key)
                return &entry->value;
        }
        return nullptr;
    }

    // replaces the value of an existing key; null when the pool is full.
    T* SetItem(u32 key, const T& value)
    {
        u32 bucket = key & ((1 << bits) - 1);
        for (blHashTableEntry* entry = m_buckets[bucket]; entry != nullptr; entry = entry->pNext) {
            if (entry->key == key) {
                entry->value = value;
                return &entry->value;
            }
        }
        if (!m_pPool->CanReserve())
            return nullptr;
        blHashTableEntry* entry = m_pPool->Reserve();
        if (entry == nullptr)
            return nullptr;
        entry->pNext = m_buckets[bucket];
        entry->key = key;
        entry->value = value;
        m_buckets[bucket] = entry;
        return &entry->value;
    }

    // keeps walking the bucket after a match, as in the original.
    void RemoveItem(u32 key)
    {
        u32 bucket = key & ((1 << bits) - 1);
        if (m_buckets[bucket] == nullptr)
            return;
        if (m_buckets[bucket]->key == key) {
            m_pPool->Release(m_buckets[bucket]);
            m_buckets[bucket] = m_buckets[bucket]->pNext;
            return;
        }
        blHashTableEntry* prev = nullptr;
        for (blHashTableEntry* entry = m_buckets[bucket]; entry != nullptr; entry = entry->pNext) {
            if (entry->key == key) {
                m_pPool->Release(entry);
                prev->pNext = entry->pNext;
            }
            prev = entry;
        }
    }

    void RemoveAll()
    {
        for (u32 i = 0; i < (1u << bits); i++)
            m_buckets[i] = nullptr;
        m_pPool->ReleaseAll();
    }

    bool IterationHasNext(T* value)
    {
        if (value == nullptr)
            return m_pPool->IterationHasNext(nullptr);
        return m_pPool->IterationHasNext(L_GetHashTableEntryFromValue(value));
    }

    T* IterationNext(T* value, u32* key)
    {
        blHashTableEntry* entry;
        if (value == nullptr)
            entry = m_pPool->IterationNext(nullptr);
        else
            entry = m_pPool->IterationNext(L_GetHashTableEntryFromValue(value));
        if (entry == nullptr)
            return nullptr;
        if (key != nullptr)
            *key = entry->key;
        return &entry->value;
    }
};
