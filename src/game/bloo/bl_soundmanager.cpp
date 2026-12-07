#include "bl_soundmanager.h"

#include "bl_func.h"
#include "bl_sound.h"

// 000f47d8
blSoundManager::blSoundManager()
{
    m_pManager = nullptr;
    m_lastUpdate = 0;
    m_fadeCount = 0;
    m_unknownAC = 0;
    BlMemZero(&m_fades, 0xa0);
}

// 000f481c
blSoundManager::~blSoundManager()
{
    if (m_pManager != nullptr)
        BlNewSoundManager_Destroy(m_pManager);
    m_fadeCount = 0;
}

// 000f4858
void blSoundManager::Initialize(u32 effectSlots, u32 otherSlots)
{
    m_pManager = BlNewSoundManager_Create(effectSlots, otherSlots);
    m_lastUpdate = BlGetTimeInMs(1);
    m_fadeCount = 0;
    m_unknownAC = 0;
}

// 000f4898
void blSoundManager::SetEnabled(int enabled)
{
    BlNewSoundManager_SetEnabled(m_pManager, enabled);
}

// 000f48b4
void blSoundManager::AddSound(const char* name, u32 type)
{
    BlNewSoundManager_AddSound(m_pManager, name, static_cast<BlSoundType>(type));
}

// 000f48d8: a sound fading out to silence counts as stopped.
int blSoundManager::IsSoundPlaying(u32 name)
{
    for (u32 i = 0; i < m_fadeCount; i++) {
        if (m_fades[i].name == name && BlFloatEqu(m_fades[i].to, 0.0f, 0.1f))
            return 0;
    }
    return BlNewSoundManager_SoundIsPlaying(m_pManager, name) ? 1 : 0;
}

// 000f496c
int blSoundManager::IsExternalMusicPlaying()
{
    return BlNewSoundManager_ExternalMusicPlaying(m_pManager);
}

// 000f4984
void blSoundManager::StopAllSounds()
{
    m_fadeCount = 0;
    BlNewSoundManager_StopAllSounds(m_pManager);
}

// sounds of priority 0 are not played over the user's own music.
static bool L_Muted(blSoundManager* manager, u32 name)
{
    return manager->IsExternalMusicPlaying() != 0 && BlNewSoundManager_GetSoundPriority(manager->m_pManager, name) == 0;
}

// 000f49a0: starts silent; a fade of the sound to the same volume already running is kept.
void blSoundManager::FadeIn(u32 name, u32 duration, f32 volume, int loop)
{
    if (L_Muted(this, name))
        return;
    BlNewSoundManager_PlaySound(m_pManager, name, loop, 0);
    BlNewSoundManager_SetSoundVolume(m_pManager, name, 0.0f);
    u32 now = BlGetTimeInMs(1);
    for (u32 i = 0; i < m_fadeCount; i++) {
        if (m_fades[i].name == name) {
            if (volume == m_fades[i].to)
                return;
            m_fades.RemoveAt(i);
            m_fadeCount--;
            break;
        }
    }
    FadeData& fade = m_fades[m_fadeCount++];
    fade.name = name;
    fade.duration = duration;
    fade.startTime = now;
    fade.from = 0.0f;
    fade.to = volume;
}

// 000f4ae8
void blSoundManager::FadeOut(u32 name, u32 duration)
{
    if (!BlNewSoundManager_SoundIsPlaying(m_pManager, name))
        return;
    f32 volume = BlNewSoundManager_GetSoundVolume(m_pManager, name);
    u32 now = BlGetTimeInMs(1);
    for (u32 i = 0; i < m_fadeCount; i++) {
        if (m_fades[i].name == name) {
            if (0.0f == m_fades[i].to)
                return;
            m_fades.RemoveAt(i);
            m_fadeCount--;
            break;
        }
    }
    FadeData& fade = m_fades[m_fadeCount++];
    fade.name = name;
    fade.duration = duration;
    fade.startTime = now;
    fade.from = volume;
    fade.to = 0.0f;
}

// 000f4c0c: a finished fade to silence stops the sound.
void blSoundManager::Update()
{
    u32 now = BlGetTimeInMs(1);
    for (u32 i = 0; i < m_fadeCount; i++) {
        FadeData fade = m_fades[i];
        f32 t = BlClamp(static_cast<f32>(now - fade.startTime) / static_cast<f32>(fade.duration), 0.0f, 1.0f);
        BlNewSoundManager_SetSoundVolume(m_pManager, fade.name, (fade.to - fade.from) * t + fade.from);
        if (BlFloatEqu(t, 1.0f, 0.01f)) {
            if (BlFloatEqu(m_fades[i].to, 0.0f, 0.1f))
                BlNewSoundManager_StopSound(m_pManager, fade.name);
            m_fades.RemoveAt(i);
            m_fadeCount--;
            i--;
        }
    }
    m_lastUpdate = now;
}

// 000f4d60
void blSoundManager::Loop(u32 name, int loop, int newInstance)
{
    if (!L_Muted(this, name))
        BlNewSoundManager_LoopSound(m_pManager, name, loop, newInstance);
}

// 000f4dac
void blSoundManager::Play(u32 name, int loop, int newInstance)
{
    if (!L_Muted(this, name))
        BlNewSoundManager_PlaySound(m_pManager, name, loop, newInstance);
}

// 000f4df8
void blSoundManager::SetVolume(u32 name, f32 volume)
{
    BlNewSoundManager_SetSoundVolume(m_pManager, name, volume);
}

// 000f4e18
void blSoundManager::PlaySoundOnFinish(u32 name, u32 nextName, int nextLoop)
{
    if (!L_Muted(this, name))
        BlNewSoundManager_PlaySoundOnSoundFinish(m_pManager, name, nextName, nextLoop);
}

// 000f4e64
void blSoundManager::Stop(u32 name)
{
    BlNewSoundManager_StopSound(m_pManager, name);
}

// 000f4e80
void blSoundManager::Pause(u32 name)
{
    BlNewSoundManager_PauseSound(m_pManager, name);
}

// 000f4e9c
void blSoundManager::Purge()
{
    BlNewSoundManager_Purge(m_pManager);
}

// 000f4eb0
void blSoundManager::PauseAllSound()
{
    BlNewSoundManager_PauseAllSounds(m_pManager);
}

// 000f4ec4
void blSoundManager::ResumeAllSound()
{
    BlNewSoundManager_ResumeAllSounds(m_pManager);
}
