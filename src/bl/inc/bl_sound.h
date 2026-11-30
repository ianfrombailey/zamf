// sound effects and music through OpenSL ES, from bl_sound.cpp.
#pragma once

#include "bl.h"

// the slot group a sound plays in. only the numbers are known: 0 has two slots, 2 and 1 get the counts given to
// BlNewSoundManager_Create.
enum BlSoundType {
    kBlSoundTypeMusic = 0,
    kBlSoundTypeOther = 1,
    kBlSoundTypeEffect = 2,
};

void OS_InitSoundEngine();
void OS_DestroySession();
void* OS_LoadSoundFile(const char* path);
int OS_LoopSound(void* sound, void* manager, int loop);
int OS_PlaySound(void* sound, void* manager, int loop);
int OS_PauseSound(void* sound);
int OS_ResumeSound(void* sound);
int OS_SetFollowSound(void* sound, u32 nextSound, int nextLoop);
int OS_StopSound(void* sound);
void OS_FreeSound(void* sound);
int OS_SetSoundVolume(void* sound, f32 volume);
u16 SLES_Volume_To_Attenuation(f32 volume);
f32 SLES_Attenuation_To_Volume(u16 attenuation);
f32 OS_GetSoundVolume(void* sound);
bool OS_SoundIsPlaying(void* sound);
int OS_IsExternalMusicActive();

void* BlNewSoundManager_Create(u32 effectSlots, u32 otherSlots);
blErrorCode BlNewSoundManager_Destroy(void* manager);
blErrorCode BlNewSoundManager_LoopSound(void* manager, u32 name, int loop, int newInstance);
blErrorCode BlNewSoundManager_PlaySound(void* manager, u32 name, int loop, int newInstance);
blErrorCode BlNewSoundManager_StopSound(void* manager, u32 name);
blErrorCode BlNewSoundManager_PauseSound(void* manager, u32 name);
blErrorCode BlNewSoundManager_SetSoundVolume(void* manager, u32 name, f32 volume);
f32 BlNewSoundManager_GetSoundVolume(void* manager, u32 name);
bool BlNewSoundManager_SoundIsPlaying(void* manager, u32 name);
int BlNewSoundManager_ExternalMusicPlaying(void* manager);
blErrorCode BlNewSoundManager_RemoveFollowSound(void* manager, u32 name);
blErrorCode BlNewSoundManager_PlaySoundOnSoundFinish(void* manager, u32 name, u32 nextName, int nextLoop);
void BlNewSoundManager_StopAllSounds(void* manager);
void BlNewSoundManager_Purge(void* manager);
blErrorCode BlNewSoundManager_AddSound(void* manager, const char* name, BlSoundType type);
void BlNewSoundManager_SetEnabled(void* manager, int enabled);
BlSoundType BlNewSoundManager_GetSoundPriority(void* manager, u32 name);
void BlNewSoundManager_PauseAllSounds(void* manager);
void BlNewSoundManager_ResumeAllSounds(void* manager);
