#include "bl_emittermanager.h"

#include "bl_buffermanager.h"
#include "bl_func.h"
#include "bl_objectmanager.h"
#include "bl_particleemitter.h"
#include "bl_rendermanager.h"
#include "bl_scenenode.h"

#include "zamf_utilities.h"

// 003ff6f4
static u32 s_emitterDataBuffer = BlHash("emitter_data_buffer");

// 000ca178: 1 MB on device type 7, half that elsewhere.
blEmitterManager::blEmitterManager()
{
    m_count = 0;
    if (!blSingleton<blBufferManager>::Instance()->DoesPersistentBufferExist(s_emitterDataBuffer)) {
        if (BlGetDeviceType() == 7)
            blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(s_emitterDataBuffer, 0xf9300);
        else
            blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(s_emitterDataBuffer, 0x7c980);
    }
}

// 000ca24c
blEmitterManager::~blEmitterManager()
{
    for (u32 i = 0; i < m_count; i++) {
        blBufferManager::SPersistentBuffer* buffer =
            blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(s_emitterDataBuffer);
        BlParticleEmitter_Free(&buffer->buffer, m_emitters[i].pEmitter);
    }
    blSingleton<blBufferManager>::Instance()->ReleaseData(s_emitterDataBuffer);
    blSingleton<blBufferManager>::Instance()->ReleaseBuffer(s_emitterDataBuffer);
    m_count = 0;
}

// 000ca334: a finished one-shot effect is removed with its object; the index is not stepped back after that.
void blEmitterManager::Update(f32 milliseconds)
{
    for (u32 i = 0; i < m_count; i++) {
        void* emitter = m_emitters[i].pEmitter;
        if (emitter == nullptr)
            continue;
        if (!BlParticleEmitter_IsCurrentEffectLooping(emitter)) {
            bool finished = BlParticleEmitter_ActiveParticleCount(emitter) == 0 &&
                BlParticleEmitter_IsCurrentEffectComplete(emitter);
            if (finished) {
                blParticleEvent event(kBlEventParticleFinished, BlParticleEmitter_GetEmitterID(emitter));
                RaiseEvent(&event);
                RemoveParticleEmitter(BlParticleEmitter_GetEmitterID(emitter), 1);
                emitter = nullptr;
                if (m_count == 0)
                    return;
            }
        }
        if (m_emitters[i].pSceneObject != nullptr) {
            blSceneObject* object = m_emitters[i].pSceneObject;
            bool attached = object != nullptr && object->GetNumRegisteredParents() == 0 &&
                object->GetNode()->GetParentNode() != nullptr;
            if (attached)
                BlParticleEmitter_Move(m_emitters[i].pEmitter, object->GetPosition());
        }
        if (m_emitters[i].pEmitter != nullptr)
            BlParticleEmitter_Update(m_emitters[i].pEmitter, milliseconds);
    }
}

// 000ca4ec: the emitter takes the object's unique id.
u32 blEmitterManager::RegisterParticleEmitter(const blSceneObject::SParticleEmitterInfo* info, blSceneObject* object)
{
    if (m_count >= 32) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x6b, false);
        return 0;
    }
    SParticleEmitterInternal* entry = &m_emitters[m_count];
    entry->pEmitter = info->pEmitter;
    entry->unknown4 = info->buffer;
    entry->unknown8 = info->atlas;
    entry->pSceneObject = object;
    u32 id = object->GetUniqueID();
    BlParticleEmitter_AssignEmitterID(entry->pEmitter, id);
    m_count++;
    return id;
}

// 000ca588: 150 particles; the id is the time in ms.
u32 blEmitterManager::CreateParticleEmitter(u32 atlas, u32 material, blSceneObject* object)
{
    blRenderManager* renderManager = blSingleton<blRenderManager>::Instance();
    if (m_count >= 32) {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x89, false);
        return 0;
    }
    blTextureAtlas* textureAtlas = renderManager->GetTextureAtlas(atlas);
    blMaterial* mat = renderManager->GetMaterial(material);
    SParticleEmitterInternal* entry = &m_emitters[m_count];
    blBufferManager::SPersistentBuffer* buffer =
        blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(s_emitterDataBuffer);
    entry->pEmitter = BlParticleEmitter_Init(&buffer->buffer, 0x96);
    entry->unknown4 = atlas;
    entry->unknown8 = material;
    entry->pSceneObject = object;
    if (entry->pEmitter == nullptr)
        return 0;
    u32 id = BlGetTimeInMs(1);
    BlParticleEmitter_AssignEmitterID(entry->pEmitter, id);
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(entry->pEmitter);
    emitter->atlas = textureAtlas;
    emitter->material = mat;
    m_count++;
    return id;
}

// 000ca68c
void blEmitterManager::StopParticleEmitterEffect(u32 id)
{
    void* emitter = FindEmitterByID(id);
    if (emitter != nullptr) {
        BlParticleEmitter_Stop(emitter);
        blParticleEvent event(kBlEventParticleStopped, BlParticleEmitter_GetEmitterID(emitter));
        RaiseEvent(&event);
    }
}

// 000ca6e0
void blEmitterManager::StartParticleEmitterEffect(u32 id)
{
    void* emitter = FindEmitterByID(id);
    if (emitter != nullptr) {
        BlParticleEmitter_Start(emitter);
        blParticleEvent event(kBlEventParticleStarted, BlParticleEmitter_GetEmitterID(emitter));
        RaiseEvent(&event);
    }
}

// 000ca730
void* blEmitterManager::GetParticleEmitter(u32 id)
{
    return FindEmitterByID(id);
}

// 000ca74c: the sprites load into the persistent buffer named by the entry's word 4.
void blEmitterManager::SetParticleEmitterEffect(const char* path, u32 id, u32 effect, int unused, f32 unused2)
{
    blBufferManager* bufferManager = blSingleton<blBufferManager>::Instance();
    u32 index = FindEmitterIndexByID(id);
    SParticleEmitterInternal* entry = &m_emitters[index];
    if (entry == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0xe4, false);
        return;
    }
    blStaticBuffer* loadBuffer = bufferManager->GetPrimaryLoadBuffer();
    blBufferManager::SPersistentBuffer* buffer = bufferManager->GetPersistentBuffer(m_emitters[index].unknown4);
    blErrorCode error = BlParticleEmitter_LoadEffectFromPack(entry->pEmitter, path, effect, loadBuffer, &buffer->buffer,
                                                             (blPixelFormat)5);
    if (error != 0)
        BlDebug_PushError(error, __FILE__, 0xde, false);
}

// 000ca810: the last entry moves into the freed slot.
void blEmitterManager::RemoveParticleEmitter(u32 id, int deleteObject)
{
    u32 index = FindEmitterIndexByID(id);
    if (m_emitters[index].pEmitter == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x119, false);
        return;
    }
    blBufferManager::SPersistentBuffer* buffer =
        blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(s_emitterDataBuffer);
    BlParticleEmitter_Free(&buffer->buffer, m_emitters[index].pEmitter);
    if (m_emitters[index].pSceneObject != nullptr) {
        blSceneNode* parent = nullptr;
        if (m_emitters[index].pSceneObject->GetNode() != nullptr)
            parent = m_emitters[index].pSceneObject->GetNode()->GetParentNode();
        if (parent != nullptr)
            parent->RemoveChild(m_emitters[index].pSceneObject);
        if (deleteObject != 0 && m_emitters[index].pSceneObject != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_emitters[index].pSceneObject);
            m_emitters[index].pSceneObject = nullptr;
        }
        m_emitters[index].pSceneObject = nullptr;
    }
    if (m_count != 0) {
        m_emitters[index] = m_emitters[m_count - 1];
        m_emitters[m_count - 1].pSceneObject = nullptr;
        m_emitters[m_count - 1].pEmitter = nullptr;
        m_emitters[m_count - 1].unknown8 = 0;
        m_emitters[m_count - 1].unknown4 = 0;
        m_count--;
    }
}

// 000caaa0
void blEmitterManager::SetEmitterPosition(u32 id, blVec2 position)
{
    u32 index = FindEmitterIndexByID(id);
    if (m_emitters[index].pEmitter == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x12a, false);
        return;
    }
    BlParticleEmitter_Move(m_emitters[index].pEmitter, position);
}

// 000cab24
void blEmitterManager::TranslationTest(blVec2 offset)
{
    for (u32 i = 0; i < m_count; i++)
        BlParticleEmitter_Translate(m_emitters[i].pEmitter, offset);
}

// 000cab7c
void blEmitterManager::SetEmitterTranslation(u32 id, blVec2 offset)
{
    u32 index = FindEmitterIndexByID(id);
    if (m_emitters[index].pEmitter == nullptr) {
        BlDebug_PushError(kBlErrorBadHandle, __FILE__, 0x146, false);
        return;
    }
    BlParticleEmitter_Translate(m_emitters[index].pEmitter, offset);
}

// 000cac00: no null check on a missing id.
void* blEmitterManager::FindEmitterByID(u32 id)
{
    return FindEmitterInternalByID(id)->pEmitter;
}

// 000cac20
blEmitterManager::SParticleEmitterInternal* blEmitterManager::FindEmitterInternalByID(u32 id)
{
    u32 index = FindEmitterIndexByID(id);
    if (index < m_count)
        return &m_emitters[index];
    return nullptr;
}

// 000cac64: the count when not found.
u32 blEmitterManager::FindEmitterIndexByID(u32 id)
{
    for (u32 i = 0; i < m_count; i++) {
        if (BlParticleEmitter_GetEmitterID(m_emitters[i].pEmitter) == id)
            return i;
    }
    return m_count;
}

// 000cacc8
u32 blEmitterManager::NumParticleEmitters()
{
    return m_count;
}
