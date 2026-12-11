#include "bl_sound.h"

#include "bl_debug.h"
#include "bl_file.h"
#include "bl_filemgr.h"
#include "bl_hashtable.h"

#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <cstdlib>

// one loaded sound file and its player.
struct SOSSound {
    SLObjectItf player; // 0x0
    SLPlayItf play; // 0x4
    SLSeekItf seek; // 0x8
    u32 unusedC; // 0xc
    char path[0x100]; // 0x10
    void* manager; // 0x110
    f32 volume; // 0x114
    u32 followSound; // 0x118: played when this one ends
    int followLoop; // 0x11c
};
CHECK_OFFSET(SOSSound, manager, 0x110);
CHECK_SIZE(SOSSound, 0x120);

struct SSound {
    BlSoundType type; // 0x0
    u32 name; // 0x4: hash of the name
    char fileName[0x100]; // 0x8
};
CHECK_SIZE(SSound, 0x108);

// a player slot. SSoundProfile in the original's signatures.
struct SSoundProfile {
    int used; // 0x0
    SOSSound* sound; // 0x4
    SSound* info; // 0x8
};
CHECK_SIZE(SSoundProfile, 0xc);

struct SNewSoundManager {
    int enabled; // 0x0
    u32 effectCount; // 0x4
    u32 musicCount; // 0x8
    u32 otherCount; // 0xc
    SSoundProfile* effectSlots; // 0x10
    SSoundProfile* musicSlots; // 0x14
    SSoundProfile* otherSlots; // 0x18
    blHashTable<SSound, 4>* sounds; // 0x1c
};
CHECK_SIZE(SNewSoundManager, 0x20);

// 00405d84
static SLObjectItf s_engineObject;
// 00405d88
static SLEngineItf s_engine;
// 00405d8c
static SLObjectItf s_outputMix;
// 00405d90: set while all sounds are paused; new sounds then start paused.
static int s_paused;

// port: the follow sound of music that has no slot yet, set when it is next played.
static u32 s_pendingMusic;
static u32 s_pendingFollow;
static int s_pendingLoop;

// 00135378
void OS_InitSoundEngine()
{
    if (s_engineObject == nullptr) {
        SLEngineOption options[1] = {{SL_ENGINEOPTION_THREADSAFE, SL_BOOLEAN_TRUE}};
        slCreateEngine(&s_engineObject, 1, options, 0, nullptr, nullptr);
        (*s_engineObject)->Realize(s_engineObject, SL_BOOLEAN_FALSE);
    }
    if (s_engine == nullptr)
        (*s_engineObject)->GetInterface(s_engineObject, SL_IID_ENGINE, &s_engine);
    if (s_outputMix == nullptr) {
        (*s_engine)->CreateOutputMix(s_engine, &s_outputMix, 0, nullptr, nullptr);
        (*s_outputMix)->Realize(s_outputMix, SL_BOOLEAN_FALSE);
    }
    s_paused = 0;
}

// 0013549c
void OS_DestroySession()
{
    if (s_outputMix != nullptr) {
        (*s_outputMix)->Destroy(s_outputMix);
        s_outputMix = nullptr;
    }
    if (s_engineObject != nullptr) {
        (*s_engineObject)->Destroy(s_engineObject);
        s_engineObject = nullptr;
        s_engine = nullptr;
    }
}

// 00135518: at the end of a sound, stops it unless it loops, then starts its follow sound.
void OS_SoundPlayCallback(SLPlayItf caller, void* context, SLuint32 event)
{
    if (event != SL_PLAYEVENT_HEADATEND)
        return;
    SOSSound* sound = static_cast<SOSSound*>(context);
    SLboolean loop = SL_BOOLEAN_FALSE;
    SLmillisecond start;
    SLmillisecond end;
    (*sound->seek)->GetLoop(sound->seek, &loop, &start, &end);
    if (loop == SL_BOOLEAN_FALSE)
        (*sound->play)->SetPlayState(sound->play, SL_PLAYSTATE_STOPPED);
    else if (s_paused != 0)
        (*sound->play)->SetPlayState(sound->play, SL_PLAYSTATE_PAUSED);
    // port: cleared first, as playing can free this sound and give its memory to the next one
    u32 follow = sound->followSound;
    sound->followSound = 0;
    if (follow != 0)
        BlNewSoundManager_PlaySound(sound->manager, follow, sound->followLoop, 0);
}

// 001355bc: the player is made on the first play. the follow fields are left as malloc gave them.
void* OS_LoadSoundFile(const char* path)
{
    SOSSound* sound = static_cast<SOSSound*>(malloc(sizeof(SOSSound)));
    BlStrCpy(sound->path, path, sizeof(sound->path));
    sound->player = nullptr;
    sound->play = nullptr;
    sound->seek = nullptr;
    sound->volume = 1.0f;
    return sound;
}

// 00135614: plays with loop off, as in the original.
int OS_LoopSound(void* sound, void* manager, int loop)
{
    return OS_PlaySound(sound, manager, 0);
}

// 00135634: returns 1 on failure.
int OS_PlaySound(void* handle, void* manager, int loop)
{
    SOSSound* sound = static_cast<SOSSound*>(handle);
    SLuint32 state = SL_PLAYSTATE_PLAYING;
    if (s_paused != 0)
        state = SL_PLAYSTATE_PAUSED;
    sound->manager = manager;
    if (sound->player != nullptr) {
        if (sound->play != nullptr && sound->seek != nullptr) {
            (*sound->seek)->SetPosition(sound->seek, 0, SL_SEEKMODE_FAST);
            (*sound->seek)->SetLoop(sound->seek, loop, 0, SL_TIME_UNKNOWN);
            (*sound->play)->SetPlayState(sound->play, state);
            return 0;
        }
        OS_StopSound(sound);
    }
    int start;
    int length;
    int fd = BlFile_Android_OpenFD(sound->path, &start, &length);
    if (fd < 0)
        return 1;
    SLDataLocator_AndroidFD locator = {SL_DATALOCATOR_ANDROIDFD, fd, start, length};
    SLDataFormat_MIME format = {SL_DATAFORMAT_MIME, nullptr, SL_CONTAINERTYPE_UNSPECIFIED};
    SLDataSource source = {&locator, &format};
    SLDataLocator_OutputMix mixLocator = {SL_DATALOCATOR_OUTPUTMIX, s_outputMix};
    SLDataSink sink = {&mixLocator, nullptr};
    const SLInterfaceID ids[2] = {SL_IID_SEEK, SL_IID_VOLUME};
    const SLboolean required[2] = {SL_BOOLEAN_TRUE, SL_BOOLEAN_TRUE};
    SLresult result = (*s_engine)->CreateAudioPlayer(s_engine, &sound->player, &source, &sink, 2, ids, required);
    if (result != SL_RESULT_SUCCESS)
        return 1;
    result = (*sound->player)->Realize(sound->player, SL_BOOLEAN_FALSE);
    if (result != SL_RESULT_SUCCESS)
        return 1;
    result = (*sound->player)->GetInterface(sound->player, SL_IID_PLAY, &sound->play);
    if (result != SL_RESULT_SUCCESS)
        return 1;
    result = (*sound->player)->GetInterface(sound->player, SL_IID_SEEK, &sound->seek);
    if (result != SL_RESULT_SUCCESS)
        return 1;
    (*sound->play)->RegisterCallback(sound->play, OS_SoundPlayCallback, sound);
    result = (*sound->play)->SetCallbackEventsMask(sound->play, SL_PLAYEVENT_HEADATEND);
    if (result != SL_RESULT_SUCCESS)
        return 1;
    (*sound->seek)->SetLoop(sound->seek, loop, 0, SL_TIME_UNKNOWN);
    (*sound->play)->SetPlayState(sound->play, state);
    return 0;
}

// 001358ec
int OS_PauseSound(void* handle)
{
    SOSSound* sound = static_cast<SOSSound*>(handle);
    if (sound->play != nullptr) {
        SLuint32 state = SL_PLAYSTATE_STOPPED;
        (*sound->play)->GetPlayState(sound->play, &state);
        if (state == SL_PLAYSTATE_PLAYING || state == SL_PLAYSTATE_PAUSED)
            (*sound->play)->SetPlayState(sound->play, SL_PLAYSTATE_PAUSED);
    }
    return 0;
}

// 0013593c
int OS_ResumeSound(void* handle)
{
    SOSSound* sound = static_cast<SOSSound*>(handle);
    if (sound->play != nullptr) {
        SLuint32 state = SL_PLAYSTATE_STOPPED;
        (*sound->play)->GetPlayState(sound->play, &state);
        if (state == SL_PLAYSTATE_PAUSED)
            (*sound->play)->SetPlayState(sound->play, SL_PLAYSTATE_PLAYING);
    }
    return 0;
}

// 00135988: the sound stops looping so that it can end.
int OS_SetFollowSound(void* handle, u32 nextSound, int nextLoop)
{
    SOSSound* sound = static_cast<SOSSound*>(handle);
    sound->followLoop = nextLoop;
    sound->followSound = nextSound;
    if (sound->seek != nullptr)
        (*sound->seek)->SetLoop(sound->seek, SL_BOOLEAN_FALSE, 0, SL_TIME_UNKNOWN);
    return 0;
}

// 001359d4: destroys the player; the next play makes a new one.
int OS_StopSound(void* handle)
{
    SOSSound* sound = static_cast<SOSSound*>(handle);
    if (sound->player != nullptr) {
        SLObjectItf player = sound->player;
        sound->player = nullptr;
        sound->play = nullptr;
        sound->seek = nullptr;
        (*player)->Destroy(player);
    }
    return 0;
}

// 00135a14
void OS_FreeSound(void* sound)
{
    OS_StopSound(sound);
    free(sound);
}

// 00135a34: not supported on android.
int OS_SetSoundVolume(void* sound, f32 volume)
{
    return 0;
}

// 00135a44: an unsigned conversion, so anything below full volume gives 0.
u16 SLES_Volume_To_Attenuation(f32 volume)
{
    f32 millibels = volume * 4000.0f - 4000.0f;
    if (!(millibels > 0.0f))
        return 0;
    return static_cast<u16>(static_cast<u32>(millibels));
}

// 00135a74
f32 SLES_Attenuation_To_Volume(u16 attenuation)
{
    return static_cast<f32>(static_cast<int>(attenuation)) + 1.0f;
}

// 00135aa4
f32 OS_GetSoundVolume(void* sound)
{
    return 1.0f;
}

// 00135ab4
bool OS_SoundIsPlaying(void* handle)
{
    SOSSound* sound = static_cast<SOSSound*>(handle);
    if (sound->play == nullptr)
        return false;
    SLuint32 state = SL_PLAYSTATE_STOPPED;
    (*sound->play)->GetPlayState(sound->play, &state);
    return state == SL_PLAYSTATE_PLAYING;
}

// 00135af0
int OS_IsExternalMusicActive()
{
    return 0;
}

// 00135af8
SSound* L_BlNewSoundManager_GetSoundFromName(const SNewSoundManager* manager, u32 name)
{
    if (!manager->sounds->ItemExists(name))
        return nullptr;
    return manager->sounds->GetItem(name);
}

// the slot array and count for a type.
static SSoundProfile* L_Slots(const SNewSoundManager* manager, BlSoundType type, u32* count)
{
    if (type == kBlSoundTypeMusic) {
        *count = manager->musicCount;
        return manager->musicSlots;
    }
    if (type == kBlSoundTypeEffect) {
        *count = manager->effectCount;
        return manager->effectSlots;
    }
    *count = manager->otherCount;
    return manager->otherSlots;
}

// 00135b34: frees the first slot that is not playing. music falls back to its first slot.
SSoundProfile* L_BlNewSoundManager_FreeSlotForPriority(SNewSoundManager* manager, BlSoundType type)
{
    u32 count;
    SSoundProfile* slots = L_Slots(manager, type, &count);
    for (u32 i = 0; i < count; i++) {
        if (!OS_SoundIsPlaying(slots[i].sound)) {
            OS_FreeSound(slots[i].sound);
            slots[i].sound = nullptr;
            slots[i].used = 0;
            return &slots[i];
        }
    }
    if (type != kBlSoundTypeMusic)
        return nullptr;
    if (manager->musicCount == 0)
        return nullptr;
    OS_FreeSound(manager->musicSlots[0].sound);
    manager->musicSlots[0].sound = nullptr;
    manager->musicSlots[0].used = 0;
    return manager->musicSlots;
}

// 00135d40
SSoundProfile* L_BlNewSoundManager_GetAvailableSlotForPriority(SNewSoundManager* manager, BlSoundType type)
{
    u32 count;
    SSoundProfile* slots = L_Slots(manager, type, &count);
    for (u32 i = 0; i < count; i++) {
        if (slots[i].used == 0)
            return &slots[i];
    }
    return L_BlNewSoundManager_FreeSlotForPriority(manager, type);
}

// 00135e58: with newInstance set, a playing copy is skipped (music ignores it).
SSoundProfile* L_BlNewSoundManager_GetSlotContainingSound(const SNewSoundManager* manager, const SSound* sound,
                                                          int newInstance)
{
    u32 count;
    SSoundProfile* slots = L_Slots(manager, sound->type, &count);
    for (u32 i = 0; i < count; i++) {
        if (slots[i].used != 1 || slots[i].info->name != sound->name)
            continue;
        if (sound->type == kBlSoundTypeMusic || newInstance == 0 || !OS_SoundIsPlaying(slots[i].sound))
            return &slots[i];
    }
    return nullptr;
}

// 00136000
blErrorCode L_BlNewSoundManager_LoadSound(SNewSoundManager* manager, u32 name, SSoundProfile& profile)
{
    char path[0x204];
    if (manager == nullptr)
        return kBlErrorBadHandle;
    SSound* sound = L_BlNewSoundManager_GetSoundFromName(manager, name);
    if (sound == nullptr)
        return kBlErrorBadHandle;
    if (BlFileMgr_FindFilePath(path, sizeof(path), sound->fileName) != kBlErrorSuccess)
        return kBlErrorFileNotFound;
    SSoundProfile* slot = L_BlNewSoundManager_GetAvailableSlotForPriority(manager, sound->type);
    if (slot == nullptr)
        return kBlErrorOutOfSpace;
    slot->sound = static_cast<SOSSound*>(OS_LoadSoundFile(path));
    slot->used = 1;
    slot->info = sound;
    profile = *slot;
    return kBlErrorSuccess;
}

// 001360dc
void* BlNewSoundManager_Create(u32 effectSlots, u32 otherSlots)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(malloc(sizeof(SNewSoundManager)));
    manager->sounds = new blHashTable<SSound, 4>(0x100);
    manager->effectCount = effectSlots;
    manager->otherCount = otherSlots;
    manager->musicCount = 2;
    manager->effectSlots = static_cast<SSoundProfile*>(malloc(manager->effectCount * sizeof(SSoundProfile)));
    manager->otherSlots = static_cast<SSoundProfile*>(malloc(manager->otherCount * sizeof(SSoundProfile)));
    manager->musicSlots = static_cast<SSoundProfile*>(malloc(manager->musicCount * sizeof(SSoundProfile)));
    for (u32 i = 0; i < manager->effectCount; i++)
        manager->effectSlots[i].used = 0;
    for (u32 i = 0; i < manager->otherCount; i++)
        manager->otherSlots[i].used = 0;
    for (u32 i = 0; i < manager->musicCount; i++)
        manager->musicSlots[i].used = 0;
    manager->enabled = 1;
    OS_InitSoundEngine();
    return manager;
}

// 0013621c
blErrorCode BlNewSoundManager_Destroy(void* handle)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    for (u32 i = 0; i < manager->effectCount; i++) {
        if (manager->effectSlots[i].used != 0)
            OS_FreeSound(manager->effectSlots[i].sound);
    }
    for (u32 i = 0; i < manager->otherCount; i++) {
        if (manager->otherSlots[i].used != 0)
            OS_FreeSound(manager->otherSlots[i].sound);
    }
    for (u32 i = 0; i < manager->musicCount; i++) {
        if (manager->musicSlots[i].used != 0)
            OS_FreeSound(manager->musicSlots[i].sound);
    }
    OS_DestroySession();
    delete manager->sounds;
    if (manager->effectSlots != nullptr)
        free(manager->effectSlots);
    if (manager->otherSlots != nullptr)
        free(manager->otherSlots);
    if (manager->musicSlots != nullptr)
        free(manager->musicSlots);
    if (manager != nullptr)
        free(manager);
    return kBlErrorSuccess;
}

// finds or loads the sound's slot; shared by LoopSound and PlaySound.
static blErrorCode L_GetProfile(SNewSoundManager* manager, u32 name, int newInstance, SSoundProfile& profile,
                                bool& loadFailed)
{
    SSound* sound = L_BlNewSoundManager_GetSoundFromName(manager, name);
    loadFailed = false;
    if (sound == nullptr)
        return kBlErrorBadHandle;
    SSoundProfile* slot = L_BlNewSoundManager_GetSlotContainingSound(manager, sound, newInstance);
    if (slot != nullptr) {
        profile = *slot;
        return kBlErrorSuccess;
    }
    blErrorCode error = L_BlNewSoundManager_LoadSound(manager, name, profile);
    loadFailed = error != kBlErrorSuccess;
    return error;
}

// 00136394
blErrorCode BlNewSoundManager_LoopSound(void* handle, u32 name, int loop, int newInstance)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (manager->enabled == 0)
        return kBlErrorSuccess;
    if (name == 0)
        return kBlErrorSuccess;
    SSoundProfile profile;
    bool loadFailed;
    blErrorCode error = L_GetProfile(manager, name, newInstance, profile, loadFailed);
    if (loadFailed)
        return BlDebug_PushError(error, __FILE__, __LINE__, true);
    if (error != kBlErrorSuccess)
        return error;
    OS_LoopSound(profile.sound, manager, loop);
    return kBlErrorSuccess;
}

// 0013648c
blErrorCode BlNewSoundManager_PlaySound(void* handle, u32 name, int loop, int newInstance)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (manager->enabled == 0)
        return kBlErrorSuccess;
    if (name == 0)
        return kBlErrorSuccess;
    SSoundProfile profile;
    bool loadFailed;
    blErrorCode error = L_GetProfile(manager, name, newInstance, profile, loadFailed);
    if (loadFailed)
        return BlDebug_PushError(error, __FILE__, __LINE__, true);
    if (error != kBlErrorSuccess)
        return error;
    OS_PlaySound(profile.sound, manager, loop);
    if (s_pendingMusic == name) {
        s_pendingMusic = 0;
        OS_SetFollowSound(profile.sound, s_pendingFollow, s_pendingLoop);
    }
    return kBlErrorSuccess;
}

// the playing slot of a named sound for the single sound calls; error is set when the name is unknown.
static SSoundProfile* L_FindSlot(SNewSoundManager* manager, u32 name, bool& unknown)
{
    SSound* sound = L_BlNewSoundManager_GetSoundFromName(manager, name);
    unknown = sound == nullptr;
    if (sound == nullptr)
        return nullptr;
    return L_BlNewSoundManager_GetSlotContainingSound(manager, sound, 0);
}

// 00136584
blErrorCode BlNewSoundManager_StopSound(void* handle, u32 name)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (manager->enabled == 0)
        return kBlErrorSuccess;
    bool unknown;
    SSoundProfile* slot = L_FindSlot(manager, name, unknown);
    if (unknown)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    if (slot == nullptr)
        return kBlErrorBadOperation;
    OS_StopSound(slot->sound);
    return kBlErrorSuccess;
}

// 00136624
blErrorCode BlNewSoundManager_PauseSound(void* handle, u32 name)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (manager->enabled == 0)
        return kBlErrorSuccess;
    bool unknown;
    SSoundProfile* slot = L_FindSlot(manager, name, unknown);
    if (unknown)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    if (slot == nullptr)
        return kBlErrorBadOperation;
    OS_PauseSound(slot->sound);
    return kBlErrorSuccess;
}

// 001366c4
blErrorCode BlNewSoundManager_SetSoundVolume(void* handle, u32 name, f32 volume)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false);
    if (manager->enabled == 0)
        return kBlErrorSuccess;
    bool unknown;
    SSoundProfile* slot = L_FindSlot(manager, name, unknown);
    if (unknown)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    if (slot == nullptr)
        return kBlErrorBadOperation;
    OS_SetSoundVolume(slot->sound, volume);
    return kBlErrorSuccess;
}

// 0013676c: errors come back as their code in a float, as in the original.
f32 BlNewSoundManager_GetSoundVolume(void* handle, u32 name)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return static_cast<f32>(static_cast<u32>(BlDebug_PushError(kBlErrorBadHandle, __FILE__, __LINE__, false)));
    if (manager->enabled == 0)
        return 0.0f;
    bool unknown;
    SSoundProfile* slot = L_FindSlot(manager, name, unknown);
    if (unknown)
        return static_cast<f32>(static_cast<u32>(BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false)));
    if (slot == nullptr)
        return 4.0f;
    return OS_GetSoundVolume(slot->sound);
}

// 00136828
bool BlNewSoundManager_SoundIsPlaying(void* handle, u32 name)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    SSound* sound = L_BlNewSoundManager_GetSoundFromName(manager, name);
    if (sound == nullptr)
        return false;
    SSoundProfile* slot = L_BlNewSoundManager_GetSlotContainingSound(manager, sound, 0);
    if (slot == nullptr)
        return false;
    return OS_SoundIsPlaying(slot->sound);
}

// 0013687c
int BlNewSoundManager_ExternalMusicPlaying(void* manager)
{
    return OS_IsExternalMusicActive();
}

// 00136890
blErrorCode BlNewSoundManager_RemoveFollowSound(void* manager, u32 name)
{
    return BlNewSoundManager_PlaySoundOnSoundFinish(manager, name, 0, 0);
}

// 001368b0: the original drops the follow sound when the first one has no slot, which ends the outdoor music after two
// songs. port: kept for music until it plays.
blErrorCode BlNewSoundManager_PlaySoundOnSoundFinish(void* handle, u32 name, u32 nextName, int nextLoop)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager->enabled == 0)
        return kBlErrorSuccess;
    SSound* sound = L_BlNewSoundManager_GetSoundFromName(manager, name);
    if (sound == nullptr)
        return BlDebug_PushError(kBlErrorItemNotFound, __FILE__, __LINE__, false);
    SSoundProfile* slot = L_BlNewSoundManager_GetSlotContainingSound(manager, sound, 0);
    if (slot == nullptr || slot->sound == nullptr) {
        if (sound->type == kBlSoundTypeMusic) {
            s_pendingMusic = name;
            s_pendingFollow = nextName;
            s_pendingLoop = nextLoop;
        }
        return kBlErrorBadHandle;
    }
    if (s_pendingMusic == name)
        s_pendingMusic = 0;
    OS_SetFollowSound(slot->sound, nextName, nextLoop);
    return kBlErrorSuccess;
}

// 00136940
void BlNewSoundManager_StopAllSounds(void* handle)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    for (u32 i = 0; i < manager->effectCount; i++) {
        if (manager->effectSlots[i].used != 0)
            OS_StopSound(manager->effectSlots[i].sound);
    }
    for (u32 i = 0; i < manager->otherCount; i++) {
        if (manager->otherSlots[i].used != 0)
            OS_StopSound(manager->otherSlots[i].sound);
    }
    for (u32 i = 0; i < manager->musicCount; i++) {
        if (manager->musicSlots[i].used != 0)
            OS_StopSound(manager->musicSlots[i].sound);
    }
}

// frees the later copies of each sound in one slot array.
static void L_PurgeSlots(SSoundProfile* slots, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        if (slots[i].used == 0)
            continue;
        u32 name = slots[i].info->name;
        for (u32 j = i + 1; j < count; j++) {
            if (slots[j].used != 0 && slots[j].info->name == name) {
                OS_StopSound(slots[j].sound);
                OS_FreeSound(slots[j].sound);
                slots[j].sound = nullptr;
                slots[j].used = 0;
            }
        }
    }
}

// 00136a34: music slots are left alone.
void BlNewSoundManager_Purge(void* handle)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    L_PurgeSlots(manager->effectSlots, manager->effectCount);
    L_PurgeSlots(manager->otherSlots, manager->otherCount);
}

// 00136c28
blErrorCode BlNewSoundManager_AddSound(void* handle, const char* name, BlSoundType type)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr)
        return kBlErrorBadHandle;
    u32 hash = BlHash(name);
    if (manager->sounds->ItemExists(hash))
        return kBlErrorDuplicate;
    SSound sound;
    BlStrCpy(sound.fileName, name, sizeof(sound.fileName));
    sound.type = type;
    sound.name = hash;
    manager->sounds->SetItem(hash, sound);
    return kBlErrorSuccess;
}

// 00136ce8
void BlNewSoundManager_SetEnabled(void* handle, int enabled)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    manager->enabled = enabled;
    if (enabled == 0)
        BlNewSoundManager_StopAllSounds(manager);
}

// 00136d0c
BlSoundType BlNewSoundManager_GetSoundPriority(void* handle, u32 name)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    if (manager == nullptr || !manager->sounds->ItemExists(name))
        return kBlSoundTypeMusic;
    return manager->sounds->GetItem(name)->type;
}

// 00136d58: sets the pause flag even without a manager.
void BlNewSoundManager_PauseAllSounds(void* handle)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    s_paused = 1;
    if (manager == nullptr)
        return;
    for (u32 i = 0; i < manager->effectCount; i++) {
        if (manager->effectSlots[i].used != 0)
            OS_PauseSound(manager->effectSlots[i].sound);
    }
    for (u32 i = 0; i < manager->otherCount; i++) {
        if (manager->otherSlots[i].used != 0)
            OS_PauseSound(manager->otherSlots[i].sound);
    }
    for (u32 i = 0; i < manager->musicCount; i++) {
        if (manager->musicSlots[i].used != 0)
            OS_PauseSound(manager->musicSlots[i].sound);
    }
}

// 00136e60
void BlNewSoundManager_ResumeAllSounds(void* handle)
{
    SNewSoundManager* manager = static_cast<SNewSoundManager*>(handle);
    s_paused = 0;
    for (u32 i = 0; i < manager->effectCount; i++) {
        if (manager->effectSlots[i].used != 0)
            OS_ResumeSound(manager->effectSlots[i].sound);
    }
    for (u32 i = 0; i < manager->otherCount; i++) {
        if (manager->otherSlots[i].used != 0)
            OS_ResumeSound(manager->otherSlots[i].sound);
    }
    for (u32 i = 0; i < manager->musicCount; i++) {
        if (manager->musicSlots[i].used != 0)
            OS_ResumeSound(manager->musicSlots[i].sound);
    }
}
