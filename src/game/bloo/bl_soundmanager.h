// sound manager (no assert names its file; it sits between bl_serializationmanager.cpp and bl_stringmanager.cpp):
// the game's side of BlNewSoundManager, with volume fades. ARM size 0xb0.
#pragma once

#include "bl_guardedarray.h"
#include "bl_singleton.h"

class blSoundManager : public blSingleton<blSoundManager> {
public:
    // a volume fade. ARM size 0x14.
    struct FadeData {
        u32 name;      // 0x00
        u32 duration;  // 0x04: ms
        u32 startTime; // 0x08
        f32 from;      // 0x0c
        f32 to;        // 0x10
    };

    blSoundManager();
    ~blSoundManager();

    void Initialize(u32 effectSlots, u32 otherSlots);
    void SetEnabled(int enabled);
    void AddSound(const char* name, u32 type);
    int IsSoundPlaying(u32 name);
    int IsExternalMusicPlaying();
    void StopAllSounds();
    void FadeIn(u32 name, u32 duration, f32 volume, int loop);
    void FadeOut(u32 name, u32 duration);
    void Update();
    void Loop(u32 name, int loop, int newInstance);
    void Play(u32 name, int loop, int newInstance);
    void SetVolume(u32 name, f32 volume);
    void PlaySoundOnFinish(u32 name, u32 nextName, int nextLoop);
    void Stop(u32 name);
    void Pause(u32 name);
    void Purge();
    void PauseAllSound();
    void ResumeAllSound();

    void* m_pManager;                     // 0x00: BlNewSoundManager
    u32 m_lastUpdate;                     // 0x04
    u32 m_fadeCount;                      // 0x08
    blGuardedArray<FadeData, 8> m_fades;  // 0x0c
    u32 m_unknownAC;                      // 0xac
};
