// 2d particle emitters in the style of cocos2d particle designer effects (gravity and radial modes), loaded from
// 'BLPE' packs. from bl_particleemitter.cpp.
#pragma once

#include "bl_graphics.h"
#include "bl_staticbuffer.h"

class blMaterial;
struct blTextureAtlas;
struct blSprite;

enum blParticleEmitterType {
    kBlParticleEmitterGravity = 0,
    kBlParticleEmitterRadial = 1,
};

// a pack record; base values with their +/- random variance.
struct blParticleEffect {
    u32 id; // 0x0
    char spriteName[0x80]; // 0x4: loaded from <name>.blsp
    u32 spriteHash; // 0x84: BlHash of the name
    f32 duration; // 0x88: 0 or less runs for ever
    f32 restartDelay; // 0x8c: restarts this long after the duration ends, when above 0
    blBlendFactor blendSrc; // 0x90
    blBlendFactor blendDst; // 0x94
    int emitterType; // 0x98: blParticleEmitterType
    u32 maxParticles; // 0x9c
    f32 angle; // 0xa0: degrees
    f32 angleVariance; // 0xa4
    f32 speed; // 0xa8
    f32 speedVariance; // 0xac
    f32 life; // 0xb0
    f32 lifeVariance; // 0xb4
    f32 startSize; // 0xb8
    f32 startSizeVariance; // 0xbc
    f32 endSize; // 0xc0
    f32 endSizeVariance; // 0xc4
    f32 startRotation; // 0xc8: degrees
    f32 startRotationVariance; // 0xcc
    f32 endRotation; // 0xd0
    f32 endRotationVariance; // 0xd4
    f32 radialAccel; // 0xd8
    f32 radialAccelVariance; // 0xdc: not used
    f32 tangentialAccel; // 0xe0
    f32 tangentialAccelVariance; // 0xe4
    blVec2 sourcePosition; // 0xe8
    blVec2 sourcePositionVariance; // 0xf0
    blVec2 gravity; // 0xf8
    f32 maxRadius; // 0x100
    f32 maxRadiusVariance; // 0x104
    f32 minRadius; // 0x108
    f32 rotatePerSecond; // 0x10c: degrees
    f32 rotatePerSecondVariance; // 0x110
    u32 startColour; // 0x114: rgba bytes
    u32 startColourVariance; // 0x118
    u32 endColour; // 0x11c
    u32 endColourVariance; // 0x120
};
CHECK_SIZE(blParticleEffect, 0x124);

struct blParticle {
    f32 size; // 0x0
    f32 sizeDelta; // 0x4: per second
    f32 life; // 0x8: seconds left
    blVec2 startPosition; // 0xc
    blVec2 position; // 0x14
    blVec2 direction; // 0x1c: velocity in gravity mode
    f32 rotation; // 0x24: degrees
    f32 rotationDelta; // 0x28
    f32 radialAccel; // 0x2c
    f32 tangentialAccel; // 0x30
    f32 radius; // 0x34
    f32 radiusDelta; // 0x38
    f32 angle; // 0x3c: radians
    f32 degreesPerSecond; // 0x40: radians, despite the name
    u32 colour; // 0x44
    blVec4 colourf; // 0x48: 0..1
    blVec4 deltaColour; // 0x58
};
CHECK_SIZE(blParticle, 0x68);

// the handle the functions take. the atlas and material are not set here.
struct blParticleEmitter {
    int active; // 0x0
    int finished; // 0x4: the duration ran out
    u32 id; // 0x8
    u32 count; // 0xc
    u32 updateIndex; // 0x10
    u32 capacity; // 0x14
    f32 elapsed; // 0x18
    f32 emissionRate; // 0x1c: particles per second
    f32 emitCounter; // 0x20
    f32 restartTimer; // 0x24
    blTextureAtlas* atlas; // 0x28
    blMaterial* material; // 0x2c
    const blSprite* sprite; // 0x30
    blParticle* particles; // 0x34
    blParticleEffect effect; // 0x38
};
CHECK_OFFSET(blParticleEmitter, effect, 0x38);
CHECK_SIZE(blParticleEmitter, 0x15c);

void* BlParticleEmitter_Init(blStaticBuffer* staticBuffer, u32 capacity);
blErrorCode BlParticleEmitter_Free(blStaticBuffer* staticBuffer, void* emitter);
blErrorCode BlParticleEmitter_LoadEffectFromPack(void* emitter, const char* path, u32 id, blStaticBuffer* staticBuffer,
                                                 blStaticBuffer* spriteBuffer, blPixelFormat format);
void BlParticleEmitter_Render(void* emitter, void* spriteRenderer);
void BlParticleEmitter_Update(void* emitter, f32 milliseconds);
u32 BlParticleEmitter_AddParticles(void* emitter, u32 count);
void BlParticleEmitter_InitParticle(void* emitter, blParticle* particle);
void BlParticleEmitter_ClearParticles(void* emitter);
void BlParticleEmitter_Start(void* emitter);
void BlParticleEmitter_Stop(void* emitter);
void BlParticleEmitter_SetParticleEffect(void* emitter, blParticleEffect effect);
void BlParticleEmitter_UpdateParticleEffect(void* emitter, blParticleEffect effect);
int BlParticleEmitter_IsActive(void* emitter);
bool BlParticleEmitter_IsCurrentEffectComplete(void* emitter);
bool BlParticleEmitter_IsCurrentEffectLooping(void* emitter);
blParticleEffect* BlParticleEmitter_GetCurrentEffect(void* emitter);
void BlParticleEmitter_Move(void* emitter, blVec2 position);
void BlParticleEmitter_Translate(void* emitter, blVec2 offset);
void BlParticleEmitter_AssignEmitterID(void* emitter, u32 id);
u32 BlParticleEmitter_GetEmitterID(void* emitter);
u32 BlParticleEmitter_ActiveParticleCount(void* emitter);
