#include "bl_buffermanager.h"

// 000c7838
blBufferManager::blBufferManager()
{
    m_persistentCount = 0;
}

// 000c0134
blBufferManager::~blBufferManager()
{
    CleanUp();
}

// 000c0160
void blBufferManager::Init(u32 primarySize, u32 secondarySize, u32 serializationSize)
{
    BlMemZero(&m_persistent, sizeof(m_persistent));
    BlStaticBuffer_Init(&m_primary, primarySize);
    BlStaticBuffer_Init(&m_secondary, secondarySize);
    BlStaticBuffer_Init(&m_serialization, serializationSize);
}

// 000c01bc
void blBufferManager::CleanUp()
{
    BlStaticBuffer_Free(&m_primary);
    BlStaticBuffer_Free(&m_secondary);
    BlStaticBuffer_Free(&m_serialization);
    for (u32 i = 0; i < m_persistentCount; i++)
        BlStaticBuffer_Free(&m_persistent[i].buffer);
    m_persistentCount = 0;
}

// 000c0220: 12 when every slot is taken.
u32 blBufferManager::FindFirstAvailableBufferIndex()
{
    for (u32 i = 0; i < 12; i++) {
        if (m_persistent[i].id == 0)
            return i;
    }
    return 12;
}

// 000c026c: the buffer is made before a slot is looked for (and leaks when there is none), as in the original.
blBufferManager::SPersistentBuffer* blBufferManager::CreatePersistentBuffer(u32 id, u32 size)
{
    blStaticBuffer buffer;
    if (BlStaticBuffer_Init(&buffer, size) != kBlErrorSuccess)
        return nullptr;
    u32 index = FindFirstAvailableBufferIndex();
    if (index >= 12)
        return nullptr;
    m_persistent[index].id = id;
    m_persistent[index].buffer = buffer;
    if (m_persistentCount == index)
        m_persistentCount++;
    return &m_persistent[index];
}

// 000c02f8
void blBufferManager::ReleaseData(blStaticBuffer* buffer)
{
    BlStaticBuffer_ReleaseAll(buffer);
}

// 000c030c
void blBufferManager::ReleaseData(u32 id)
{
    for (u32 i = 0; i < m_persistentCount; i++) {
        if (m_persistent[i].id == id) {
            if (BlStaticBuffer_HasAllocations(&m_persistent[i].buffer))
                BlStaticBuffer_ReleaseAll(&m_persistent[i].buffer);
            return;
        }
    }
}

// 000c03a0
void blBufferManager::ReleaseBuffer(u32 id)
{
    for (u32 i = 0; i < m_persistentCount; i++) {
        if (m_persistent[i].id == id) {
            m_persistent[i].id = 0;
            BlStaticBuffer_Free(&m_persistent[i].buffer);
            BlMemZero(&m_persistent[i], sizeof(SPersistentBuffer));
            return;
        }
    }
}

// 000c0438
void blBufferManager::ReleasePrimaryLoadBuffer()
{
    BlStaticBuffer_Free(&m_primary);
    BlMemZero(&m_primary, sizeof(m_primary));
}

// 000c0454
void blBufferManager::ReleaseSecondaryLoadBuffer()
{
    BlStaticBuffer_Free(&m_secondary);
    BlMemZero(&m_secondary, sizeof(m_secondary));
}

// 000c0474
void blBufferManager::ReleaseSerializationLoadBuffer()
{
    BlStaticBuffer_Free(&m_serialization);
    BlMemZero(&m_serialization, sizeof(m_serialization));
}

// 000c0494
void blBufferManager::ReleaseDataInAllBuffers()
{
    for (u32 i = 0; i < m_persistentCount; i++)
        ReleaseData(m_persistent[i].id);
    BlStaticBuffer_ReleaseAll(&m_primary);
    BlStaticBuffer_ReleaseAll(&m_secondary);
    BlStaticBuffer_ReleaseAll(&m_serialization);
}

// 000c04f8
bool blBufferManager::DoesPersistentBufferExist(u32 id)
{
    for (u32 i = 0; i < m_persistentCount; i++) {
        if (m_persistent[i].id == id)
            return true;
    }
    return false;
}

// 000c054c: searches all 12 slots.
blBufferManager::SPersistentBuffer* blBufferManager::GetPersistentBuffer(u32 id)
{
    for (u32 i = 0; i < 12; i++) {
        if (m_persistent[i].id == id)
            return &m_persistent[i];
    }
    return nullptr;
}

// 000c05b0
u32 blBufferManager::GetRemainingMemory(u32 id)
{
    for (u32 i = 0; i < m_persistentCount; i++) {
        if (m_persistent[i].id == id)
            return BlStaticBuffer_GetMaxPossibleAlloc(&m_persistent[i].buffer) -
                BlStaticBuffer_GetTotalAllocSize(&m_persistent[i].buffer);
    }
    return 0;
}

// 000c0644
u32 blBufferManager::GetRemainingMemory(blStaticBuffer* buffer)
{
    return BlStaticBuffer_GetMaxPossibleAlloc(buffer) - BlStaticBuffer_GetTotalAllocSize(buffer);
}

// 000c0670
void blBufferManager::SanityCheck()
{
}

// 000c0678
void* blBufferManager::GetDebugInfo()
{
    return nullptr;
}

// 000c7854
blStaticBuffer* blBufferManager::GetPrimaryLoadBuffer()
{
    return &m_primary;
}

// 000e6430
blStaticBuffer* blBufferManager::GetSecondaryLoadBuffer()
{
    return &m_secondary;
}

// 000f3354
blStaticBuffer* blBufferManager::GetSerializationLoadBuffer()
{
    return &m_serialization;
}
