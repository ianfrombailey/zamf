// particle emitters owned by the scene objects: up to 32, in the "emitter_data_buffer" persistent buffer.
// from bl_emittermanager.cpp. ARM size 0x39c.
#pragma once

#include "bl_event.h"
#include "bl_eventhandler.h"
#include "bl_guardedarray.h"
#include "bl_sceneobject.h"
#include "bl_singleton.h"

// the particle event types.
enum {
    kBlEventParticleStarted = 0x4b0,
    kBlEventParticleStopped = 0x4b1,
    kBlEventParticleFinished = 0x4b2,
};

class blParticleEvent : public blEvent {
public:
    // 000c7810: the sender is left unset.
    blParticleEvent(u32 type, u32 emitterId)
    {
        m_type = type;
        m_emitterId = emitterId;
    }

    u32 m_emitterId; // 0x0c
};

class blEmitterManager : public blSingleton<blEmitterManager>, public blEventHandler<16> {
public:
    // ARM size 0x10.
    struct SParticleEmitterInternal {
        void* pEmitter;              // 0x00
        u32 unknown4;                // 0x04: the info's buffer id, or the atlas id from CreateParticleEmitter
        u32 unknown8;                // 0x08: the info's atlas id, or the material id
        blSceneObject* pSceneObject; // 0x0c
    };

    blEmitterManager();
    ~blEmitterManager();
    void Update(f32 milliseconds);
    u32 RegisterParticleEmitter(const blSceneObject::SParticleEmitterInfo* info, blSceneObject* object);
    u32 CreateParticleEmitter(u32 atlas, u32 material, blSceneObject* object);
    void StopParticleEmitterEffect(u32 id);
    void StartParticleEmitterEffect(u32 id);
    void* GetParticleEmitter(u32 id);
    void SetParticleEmitterEffect(const char* path, u32 id, u32 effect, int unused, f32 unused2);
    void RemoveParticleEmitter(u32 id, int deleteObject);
    void SetEmitterPosition(u32 id, blVec2 position);
    void TranslationTest(blVec2 offset);
    void SetEmitterTranslation(u32 id, blVec2 offset);
    void* FindEmitterByID(u32 id);
    SParticleEmitterInternal* FindEmitterInternalByID(u32 id);
    u32 FindEmitterIndexByID(u32 id);
    u32 NumParticleEmitters();

    blGuardedArray<SParticleEmitterInternal, 32> m_emitters; // 0x198
    u32 m_count;                                             // 0x398
};
