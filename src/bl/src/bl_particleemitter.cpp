#include "bl_particleemitter.h"

#include "bl_debug.h"
#include "bl_func.h"
#include "bl_material.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "bl_spriterenderer.h"
#include "bl_textureatlas.h"

// 'BLPE'
static const u32 kParticlePackMagic = 0x45504c42;

// 0038d600
static const blVec2 s_zeroVec2 = {0.0f, 0.0f};
// 0038d62c
static const blUIntPoint2 s_zeroPoint = {0, 0};
// 0038d644
static const blMat2x3 s_identity = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};

// 001201e8: each channel is base + variance * rand(-1, 1), clamped and scaled to 0..1.
static blVec4 L_CalculateParticleColour(u32 colour, u32 variance)
{
    u32 r = BlColour_GetR(colour);
    u32 g = BlColour_GetG(colour);
    u32 b = BlColour_GetB(colour);
    u32 a = BlColour_GetA(colour);
    u32 vr = BlColour_GetR(variance);
    u32 vg = BlColour_GetG(variance);
    u32 vb = BlColour_GetB(variance);
    u32 va = BlColour_GetA(variance);
    blVec4 result;
    result.x = BlClamp(BlMax(0.0f, static_cast<f32>(r) + static_cast<f32>(vr) * BlRandom_NextFloat(-1.0f, 1.0f)),
                       0.0f, 255.0f) / 255.0f;
    result.y = BlClamp(BlMax(0.0f, static_cast<f32>(g) + static_cast<f32>(vg) * BlRandom_NextFloat(-1.0f, 1.0f)),
                       0.0f, 255.0f) / 255.0f;
    result.z = BlClamp(BlMax(0.0f, static_cast<f32>(b) + static_cast<f32>(vb) * BlRandom_NextFloat(-1.0f, 1.0f)),
                       0.0f, 255.0f) / 255.0f;
    result.w = BlClamp(BlMax(0.0f, static_cast<f32>(a) + static_cast<f32>(va) * BlRandom_NextFloat(-1.0f, 1.0f)),
                       0.0f, 255.0f) / 255.0f;
    return result;
}

// 001203f0
static blVec4 L_CalculateParticleDeltaColour(blVec4 start, blVec4 end, f32 life, f32 scale)
{
    blVec4 result;
    result.x = BlClamp((end.x - start.x) / life * scale, -1.0f, 1.0f);
    result.y = BlClamp((end.y - start.y) / life * scale, -1.0f, 1.0f);
    result.z = BlClamp((end.z - start.z) / life * scale, -1.0f, 1.0f);
    result.w = BlClamp((end.w - start.w) / life * scale, -1.0f, 1.0f);
    return result;
}

// 00120538: the second buffer is not used.
static blErrorCode L_LoadParticleSpriteIntoAtlas(blParticleEffect* effect, blTextureAtlas* atlas,
                                                 blStaticBuffer* staticBuffer, blStaticBuffer* spriteBuffer,
                                                 blPixelFormat format)
{
    char path[0x80];
    BlStrCpy(path, effect->spriteName, sizeof(path));
    u32 hash = BlHash(path);
    BlStrCat(path, ".blsp", sizeof(path));
    blLoadedSprite* loaded = BlResourceMgr_LoadSpriteInt(path, format, staticBuffer, __FILE__, __LINE__);
    if (loaded == nullptr)
        return kBlErrorBadData;
    blSprite sprite;
    memcpy(&sprite, &loaded->sprite, sizeof(blSprite));
    blUIntPoint2 size;
    size.x = loaded->width;
    size.y = loaded->height;
    sprite.id = hash;
    if (BlTextureAtlas_AddSprite(atlas, sprite, size, loaded->pPixels, 0.0f, 1, 0, s_zeroPoint) == nullptr) {
        BlResourceMgr_UnloadSprite(loaded);
        return kBlErrorBadOperation;
    }
    BlResourceMgr_UnloadSprite(loaded);
    return kBlErrorSuccess;
}

// 00120644: the memory is zeroed before the null check.
void* BlParticleEmitter_Init(blStaticBuffer* staticBuffer, u32 capacity)
{
    blParticleEmitter* emitter = reinterpret_cast<blParticleEmitter*>(
        BlStaticBuffer_AllocInt(staticBuffer, sizeof(blParticleEmitter), __FILE__, __LINE__));
    BlMemZero(emitter, sizeof(blParticleEmitter));
    if (emitter == nullptr) {
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    emitter->capacity = capacity;
    emitter->particles = reinterpret_cast<blParticle*>(
        BlStaticBuffer_AllocInt(staticBuffer, capacity * sizeof(blParticle), __FILE__, __LINE__));
    if (emitter->particles == nullptr) {
        BlParticleEmitter_Free(staticBuffer, emitter);
        BlDebug_PushError(kBlErrorOutOfMemory, __FILE__, __LINE__, false);
        return nullptr;
    }
    return emitter;
}

// 001206f4
blErrorCode BlParticleEmitter_Free(blStaticBuffer* staticBuffer, void* handle)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    if (emitter->particles != nullptr) {
        BlStaticBuffer_Release(staticBuffer, reinterpret_cast<u8*>(emitter->particles));
        emitter->particles = nullptr;
    }
    BlStaticBuffer_Release(staticBuffer, reinterpret_cast<u8*>(emitter));
    return kBlErrorSuccess;
}

// 00120734: finds the effect by id; its sprite goes into the atlas when both buffers are given.
blErrorCode BlParticleEmitter_LoadEffectFromPack(void* handle, const char* path, u32 id, blStaticBuffer* staticBuffer,
                                                 blStaticBuffer* spriteBuffer, blPixelFormat format)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    if (emitter == nullptr)
        return kBlErrorBadHandle;
    void* buffer = BlMutableBuffer_Create(0x1244, staticBuffer);
    blErrorCode error = BlResourceMgr_LoadBlFile(path, kParticlePackMagic, 3, buffer, nullptr);
    if (error != kBlErrorSuccess)
        return error;
    bool found = false;
    const u32* data = reinterpret_cast<const u32*>(BlMutableBuffer_GetData(buffer));
    const u32* record = data + 1;
    blParticleEffect effect;
    for (u32 i = 0; i < data[0]; i++) {
        BlMemCpy(&effect, record, sizeof(blParticleEffect));
        if (effect.id == id) {
            found = true;
            break;
        }
        record += sizeof(blParticleEffect) / 4;
    }
    if (!found) {
        BlMutableBuffer_Destroy(buffer);
        return kBlErrorItemNotFound;
    }
    BlParticleEmitter_SetParticleEffect(emitter, effect);
    BlMutableBuffer_Destroy(buffer);
    if (emitter->atlas != nullptr && staticBuffer != nullptr && spriteBuffer != nullptr) {
        blErrorCode spriteError =
            L_LoadParticleSpriteIntoAtlas(&emitter->effect, emitter->atlas, staticBuffer, spriteBuffer, format);
        if (spriteError != kBlErrorSuccess)
            BlDebug_PushError(spriteError, __FILE__, __LINE__, false);
    }
    emitter->sprite = BlTextureAtlas_GetSpriteByName(emitter->atlas, emitter->effect.spriteHash);
    return error;
}

// 001208fc: each particle is a square of its rounded size, rotated about its position.
void BlParticleEmitter_Render(void* handle, void* spriteRenderer)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    if (emitter->atlas == nullptr || emitter->material == nullptr || emitter->sprite == nullptr)
        return;
    blSprite sprite;
    memcpy(&sprite, emitter->sprite, sizeof(blSprite));
    BlMaterial_SetTexture(emitter->material, 0, emitter->atlas->pTexture, kBlTextureFilterLinear,
                          kBlTextureFilterLinear);
    BlSpriteRenderer_Begin(spriteRenderer, emitter->material);
    for (u32 i = 0; i < emitter->count; i++) {
        blParticle* particle = &emitter->particles[i];
        f32 size = static_cast<f32>(BlRound(particle->size));
        f32 half = size * 0.5f;
        sprite.size.x = size;
        sprite.size.y = size;
        sprite.verts[0] = -half;
        sprite.verts[1] = -half;
        sprite.verts[2] = half;
        sprite.verts[3] = -half;
        sprite.verts[4] = -half;
        sprite.verts[5] = half;
        sprite.verts[6] = half;
        sprite.verts[7] = half;
        f32 radians = BlDegToRads(particle->rotation);
        f32 c = BlCos(radians);
        f32 s = BlSin(radians);
        blMat2x3 transform = s_identity;
        transform.tx = particle->position.x;
        transform.ty = particle->position.y;
        transform.a = c;
        transform.b = -s;
        transform.c = s;
        transform.d = c;
        BlSpriteRenderer_AddSpriteWithCustomBlendFactors(spriteRenderer, sprite, transform, particle->colour, nullptr,
                                                         emitter->effect.blendSrc, emitter->effect.blendDst);
    }
    BlSpriteRenderer_End(spriteRenderer);
}

// 00120aa8: the time is in milliseconds. dead particles are replaced by the last one.
void BlParticleEmitter_Update(void* handle, f32 milliseconds)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    blParticleEffect* effect = &emitter->effect;
    f32 dt = static_cast<f32>(static_cast<f64>(milliseconds) * 0.001);
    if (emitter->active != 0 && emitter->emissionRate > 0.0f) {
        f32 interval = 1.0f / emitter->emissionRate;
        emitter->emitCounter += dt;
        for (;;) {
            bool emit = emitter->count < effect->maxParticles && emitter->emitCounter > interval;
            if (!emit)
                break;
            BlParticleEmitter_AddParticles(emitter, 1);
            emitter->emitCounter -= interval;
        }
        emitter->elapsed += dt;
        if (effect->duration > 0.0f && emitter->elapsed > effect->duration) {
            emitter->finished = 1;
            emitter->restartTimer = effect->restartDelay;
            BlParticleEmitter_Stop(emitter);
        }
    }
    if (emitter->active == 0 && emitter->finished != 0 && effect->restartDelay > 0.0f) {
        emitter->restartTimer -= dt;
        if (emitter->restartTimer <= 0.0f)
            BlParticleEmitter_Start(emitter);
    }
    emitter->updateIndex = 0;
    while (emitter->updateIndex < emitter->count) {
        blParticle* particle = &emitter->particles[emitter->updateIndex];
        particle->life -= dt;
        if (!(particle->life > 0.0f)) {
            if (emitter->updateIndex != emitter->count - 1)
                memcpy(&emitter->particles[emitter->updateIndex], &emitter->particles[emitter->count - 1],
                       sizeof(blParticle));
            emitter->count--;
            continue;
        }
        if (effect->emitterType == kBlParticleEmitterRadial) {
            particle->angle += particle->degreesPerSecond * dt;
            particle->radius -= particle->radiusDelta * dt;
            blVec2 position;
            position.x = effect->sourcePosition.x - BlCos(particle->angle) * particle->radius;
            position.y = effect->sourcePosition.y - BlSin(particle->angle) * particle->radius;
            particle->position = position;
            if (particle->radius < effect->minRadius)
                particle->life = 0.0f;
        } else {
            blVec2 radial = {0.0f, 0.0f};
            blVec2 offset = particle->startPosition - s_zeroVec2;
            particle->position = particle->position - offset;
            if (particle->position.x != 0.0f || particle->position.y != 0.0f)
                radial = BlVec2_Unit(particle->position);
            blVec2 tangential = radial;
            radial = radial * particle->radialAccel;
            f32 y = tangential.x;
            tangential.x = -tangential.y;
            tangential.y = y;
            tangential = tangential * particle->tangentialAccel;
            blVec2 accel = (radial + tangential) + effect->gravity;
            accel = accel * dt;
            particle->direction = particle->direction + accel;
            accel = particle->direction * dt;
            particle->position = (particle->position + accel) + offset;
        }
        particle->colourf.x += particle->deltaColour.x * dt;
        particle->colourf.y += particle->deltaColour.y * dt;
        particle->colourf.z += particle->deltaColour.z * dt;
        particle->colourf.w += particle->deltaColour.w * dt;
        u32 r = BlClamp(static_cast<int>(particle->colourf.x * 255.0f), 0, 0xff);
        u32 g = BlClamp(static_cast<int>(particle->colourf.y * 255.0f), 0, 0xff);
        u32 b = BlClamp(static_cast<int>(particle->colourf.z * 255.0f), 0, 0xff);
        u32 a = BlClamp(static_cast<int>(particle->colourf.w * 255.0f), 0, 0xff);
        particle->colour = BlColour_FromRGBA(r, g, b, a);
        particle->size += particle->sizeDelta * dt;
        particle->rotation += particle->rotationDelta * dt;
        emitter->updateIndex++;
    }
}

// 00121150: adds one particle whatever the count asked.
u32 BlParticleEmitter_AddParticles(void* handle, u32 count)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    if (emitter->count == emitter->effect.maxParticles || emitter->count >= emitter->capacity)
        return 0;
    BlParticleEmitter_InitParticle(emitter, &emitter->particles[emitter->count]);
    emitter->count++;
    return 1;
}

// 001211a8: the starting colour is converted from 0..1 floats straight to bytes, so it is 0 or 1 until the
// first update.
void BlParticleEmitter_InitParticle(void* handle, blParticle* particle)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    blParticleEffect* effect = &emitter->effect;
    particle->position.x = effect->sourcePosition.x + effect->sourcePositionVariance.x * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->position.y = effect->sourcePosition.y + effect->sourcePositionVariance.y * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->startPosition.x = effect->sourcePosition.x;
    particle->startPosition.y = effect->sourcePosition.y;
    f32 angle = BlDegToRads(effect->angle + effect->angleVariance * BlRandom_NextFloat(-1.0f, 1.0f));
    blVec2 direction;
    direction.x = BlCos(angle);
    direction.y = BlSin(angle);
    f32 speed = effect->speed + effect->speedVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->direction = direction * speed;
    particle->radius = effect->maxRadius + effect->maxRadiusVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->radiusDelta = effect->maxRadius / effect->life;
    particle->angle = BlDegToRads(effect->angle + effect->angleVariance * BlRandom_NextFloat(-1.0f, 1.0f));
    particle->degreesPerSecond =
        BlDegToRads(effect->rotatePerSecond + effect->rotatePerSecondVariance * BlRandom_NextFloat(-1.0f, 1.0f));
    particle->radialAccel = effect->radialAccel;
    particle->tangentialAccel =
        effect->tangentialAccel + effect->tangentialAccelVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->life = BlMax(0.0f, effect->life + effect->lifeVariance * BlRandom_NextFloat(-1.0f, 1.0f));
    f32 startSize = effect->startSize + effect->startSizeVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    f32 endSize = effect->endSize + effect->endSizeVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->sizeDelta = (endSize - startSize) / particle->life;
    particle->size = BlMax(0.0f, startSize);
    blVec4 start = L_CalculateParticleColour(effect->startColour, effect->startColourVariance);
    particle->colourf = start;
    particle->colour = BlColour_FromRGBA(static_cast<u32>(start.x), static_cast<u32>(start.y),
                                         static_cast<u32>(start.z), static_cast<u32>(start.w));
    blVec4 end = L_CalculateParticleColour(effect->endColour, effect->endColourVariance);
    particle->deltaColour = L_CalculateParticleDeltaColour(start, end, particle->life, 1.0f);
    f32 startRotation = effect->startRotation + effect->startRotationVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    f32 endRotation = effect->endRotation + effect->endRotationVariance * BlRandom_NextFloat(-1.0f, 1.0f);
    particle->rotation = startRotation;
    particle->rotationDelta = (endRotation - startRotation) / particle->life;
}

// 00121630
void BlParticleEmitter_ClearParticles(void* handle)
{
    static_cast<blParticleEmitter*>(handle)->count = 0;
}

// 00121644
void BlParticleEmitter_Start(void* handle)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    emitter->elapsed = 0.0f;
    emitter->active = 1;
    emitter->finished = 0;
}

// 00121668
void BlParticleEmitter_Stop(void* handle)
{
    static_cast<blParticleEmitter*>(handle)->active = 0;
}

// 0012167c
void BlParticleEmitter_SetParticleEffect(void* handle, blParticleEffect effect)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    BlParticleEmitter_UpdateParticleEffect(emitter, effect);
    emitter->active = 0;
    emitter->finished = 0;
    emitter->count = 0;
    emitter->elapsed = 0.0f;
    emitter->restartTimer = 0.0f;
}

// 001216ec: the particles are dropped when the count or life changes.
void BlParticleEmitter_UpdateParticleEffect(void* handle, blParticleEffect effect)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    bool reset = false;
    if (emitter->effect.maxParticles != effect.maxParticles || emitter->effect.life != effect.life ||
        emitter->effect.lifeVariance != effect.lifeVariance)
        reset = true;
    if (effect.maxParticles > emitter->capacity)
        effect.maxParticles = emitter->capacity;
    BlMemCpy(&emitter->effect, &effect, sizeof(blParticleEffect));
    emitter->emissionRate = static_cast<f32>(effect.maxParticles) / effect.life;
    if (reset) {
        emitter->count = 0;
        emitter->emitCounter = 0.0f;
        emitter->restartTimer = 0.0f;
    }
}

// 001217e0
int BlParticleEmitter_IsActive(void* handle)
{
    return static_cast<blParticleEmitter*>(handle)->active;
}

// 001217f4: only an effect with no duration counts, though only a timed one sets finished.
bool BlParticleEmitter_IsCurrentEffectComplete(void* handle)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    return emitter->finished != 0 && emitter->effect.duration <= 0.0f;
}

// 0012183c: tests the duration, not the restart delay.
bool BlParticleEmitter_IsCurrentEffectLooping(void* handle)
{
    return static_cast<blParticleEmitter*>(handle)->effect.duration > 0.0f;
}

// 00121878
blParticleEffect* BlParticleEmitter_GetCurrentEffect(void* handle)
{
    return &static_cast<blParticleEmitter*>(handle)->effect;
}

// 0012188c
void BlParticleEmitter_Move(void* handle, blVec2 position)
{
    static_cast<blParticleEmitter*>(handle)->effect.sourcePosition = position;
}

// 001218b0
void BlParticleEmitter_Translate(void* handle, blVec2 offset)
{
    blParticleEmitter* emitter = static_cast<blParticleEmitter*>(handle);
    emitter->effect.sourcePosition.x += offset.x;
    emitter->effect.sourcePosition.y += offset.y;
    for (u32 i = 0; i < emitter->count; i++)
        emitter->particles[i].position = emitter->particles[i].position + offset;
}

// 00121928
void BlParticleEmitter_AssignEmitterID(void* handle, u32 id)
{
    static_cast<blParticleEmitter*>(handle)->id = id;
}

// 0012193c
u32 BlParticleEmitter_GetEmitterID(void* handle)
{
    return static_cast<blParticleEmitter*>(handle)->id;
}

// 00121950
u32 BlParticleEmitter_ActiveParticleCount(void* handle)
{
    return static_cast<blParticleEmitter*>(handle)->count;
}
