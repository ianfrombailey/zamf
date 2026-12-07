// buffer manager: the three load buffers and up to 12 named persistent buffers. ARM size 0x160.
#pragma once

#include "bl_guardedarray.h"
#include "bl_singleton.h"
#include "bl_staticbuffer.h"

class blBufferManager : public blSingleton<blBufferManager> {
public:
    // ARM size 0x18.
    struct SPersistentBuffer {
        u32 id;                // 0x00: 0 for a free slot
        blStaticBuffer buffer; // 0x04
    };

    blBufferManager();
    ~blBufferManager();

    void Init(u32 primarySize, u32 secondarySize, u32 serializationSize);
    void CleanUp();
    u32 FindFirstAvailableBufferIndex();
    SPersistentBuffer* CreatePersistentBuffer(u32 id, u32 size);
    void ReleaseData(blStaticBuffer* buffer);
    void ReleaseData(u32 id);
    void ReleaseBuffer(u32 id);
    void ReleasePrimaryLoadBuffer();
    void ReleaseSecondaryLoadBuffer();
    void ReleaseSerializationLoadBuffer();
    void ReleaseDataInAllBuffers();
    bool DoesPersistentBufferExist(u32 id);
    SPersistentBuffer* GetPersistentBuffer(u32 id);
    u32 GetRemainingMemory(u32 id);
    u32 GetRemainingMemory(blStaticBuffer* buffer);
    void SanityCheck();
    void* GetDebugInfo();
    blStaticBuffer* GetPrimaryLoadBuffer();
    blStaticBuffer* GetSecondaryLoadBuffer();
    blStaticBuffer* GetSerializationLoadBuffer();

    blStaticBuffer m_primary;                          // +00
    blStaticBuffer m_secondary;                        // +14
    blStaticBuffer m_serialization;                    // +28
    u32 m_persistentCount;                             // +3c: slots in use up to here
    blGuardedArray<SPersistentBuffer, 12> m_persistent; // +40
};
