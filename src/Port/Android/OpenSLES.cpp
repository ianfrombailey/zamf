// the OpenSL ES engine the game's sound code uses (engine, output mix, fd audio players with play, seek and volume),
// with a software mixer over the platform's output stream. end-of-sound callbacks run on the game thread from
// port::PumpSound, not on the audio thread as on android.
#include "SLES/OpenSLES.h"
#include "SLES/OpenSLES_Android.h"
#include "PortApp.h"
#include "PortSound.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unistd.h>
#include <vector>

static const SLInterfaceID_ s_ids[4] = {{1, 0, 0, 0, {0}}, {2, 0, 0, 0, {0}}, {3, 0, 0, 0, {0}}, {4, 0, 0, 0, {0}}};
const SLInterfaceID SL_IID_ENGINE = &s_ids[0];
const SLInterfaceID SL_IID_PLAY = &s_ids[1];
const SLInterfaceID SL_IID_SEEK = &s_ids[2];
const SLInterfaceID SL_IID_VOLUME = &s_ids[3];

namespace {

using Samples = std::shared_ptr<port::sound::Sound>;

struct Player;

struct Object {
    const SLObjectItf_* objectItf;
    Player* player; // null for the engine and the output mix
};

struct Player {
    Object object;
    const SLPlayItf_* playItf;
    const SLSeekItf_* seekItf;
    const void* volumeItf;
    Samples samples;
    size_t frame = 0; // next stereo frame
    SLuint32 state = SL_PLAYSTATE_STOPPED;
    bool loop = false;
    bool atEnd = false;
    slPlayCallback callback = nullptr;
    void* context = nullptr;
    SLuint32 eventMask = 0;
};

std::mutex s_mutex;
std::vector<Player*> s_players;
std::vector<Player*> s_ended; // players that reached their end, for PumpSound
bool s_outputStarted;

// decoded files by asset and offset; sounds are replayed often.
std::map<std::pair<std::string, int64_t>, Samples> s_cache;

Object* L_Object(SLObjectItf self)
{
    return reinterpret_cast<Object*>(const_cast<const SLObjectItf_**>(self));
}

Player* L_Player(SLPlayItf self)
{
    return reinterpret_cast<Player*>(reinterpret_cast<char*>(const_cast<const SLPlayItf_**>(self)) -
        offsetof(Player, playItf));
}

Player* L_Player(SLSeekItf self)
{
    return reinterpret_cast<Player*>(reinterpret_cast<char*>(const_cast<const SLSeekItf_**>(self)) -
        offsetof(Player, seekItf));
}

void L_Mix(int16_t* out, int frames)
{
    std::vector<int32_t> sum(static_cast<size_t>(frames) * 2, 0);
    {
        std::lock_guard<std::mutex> lock(s_mutex);
        for (Player* player : s_players) {
            if (player->state != SL_PLAYSTATE_PLAYING || player->atEnd || !player->samples)
                continue;
            const std::vector<int16_t>& data = player->samples->samples;
            size_t ready = player->samples->ready.load(std::memory_order_acquire);
            size_t total = data.size() / 2;
            if (total == 0) {
                player->atEnd = true;
                s_ended.push_back(player);
                continue;
            }
            for (int i = 0; i < frames; i++) {
                if (player->frame >= total) {
                    if (!player->loop) {
                        player->atEnd = true;
                        s_ended.push_back(player);
                        break;
                    }
                    player->frame = 0;
                }
                if (player->frame >= ready)
                    break; // still being decoded
                sum[static_cast<size_t>(i) * 2] += data[player->frame * 2];
                sum[static_cast<size_t>(i) * 2 + 1] += data[player->frame * 2 + 1];
                player->frame++;
            }
        }
    }
    for (size_t i = 0; i < sum.size(); i++)
        out[i] = static_cast<int16_t>(std::clamp(sum[i], -32768, 32767));
}

// object interface
SLresult L_Realize(SLObjectItf, SLboolean)
{
    return SL_RESULT_SUCCESS;
}

SLresult L_Resume(SLObjectItf, SLboolean)
{
    return SL_RESULT_SUCCESS;
}

SLresult L_GetState(SLObjectItf, SLuint32* state)
{
    *state = 2; // SL_OBJECT_STATE_REALIZED
    return SL_RESULT_SUCCESS;
}

SLresult L_RegisterObjectCallback(SLObjectItf, void*, void*)
{
    return SL_RESULT_SUCCESS;
}

void L_AbortAsyncOperation(SLObjectItf)
{
}

extern const SLEngineItf_ s_engineItf;
const SLEngineItf_* const s_engineItfPtr = &s_engineItf;

SLresult L_GetInterface(SLObjectItf self, const SLInterfaceID iid, void* out)
{
    Object* object = L_Object(self);
    if (iid == SL_IID_ENGINE && object->player == nullptr) {
        *static_cast<SLEngineItf*>(out) = &s_engineItfPtr;
        return SL_RESULT_SUCCESS;
    }
    Player* player = object->player;
    if (player == nullptr)
        return 12; // SL_RESULT_FEATURE_UNSUPPORTED
    if (iid == SL_IID_PLAY) {
        *static_cast<SLPlayItf*>(out) = &player->playItf;
        return SL_RESULT_SUCCESS;
    }
    if (iid == SL_IID_SEEK) {
        *static_cast<SLSeekItf*>(out) = &player->seekItf;
        return SL_RESULT_SUCCESS;
    }
    if (iid == SL_IID_VOLUME) {
        *static_cast<const void**>(out) = &player->volumeItf;
        return SL_RESULT_SUCCESS;
    }
    return 12;
}

void L_Destroy(SLObjectItf self)
{
    Object* object = L_Object(self);
    Player* player = object->player;
    if (player == nullptr)
        return; // the engine and the output mix are static
    {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_players.erase(std::remove(s_players.begin(), s_players.end(), player), s_players.end());
        s_ended.erase(std::remove(s_ended.begin(), s_ended.end(), player), s_ended.end());
    }
    delete player;
}

const SLObjectItf_ s_objectItf = {L_Realize, L_Resume, L_GetState, L_GetInterface, L_RegisterObjectCallback,
    L_AbortAsyncOperation, L_Destroy};

Object s_engineObject = {&s_objectItf, nullptr};
Object s_outputMixObject = {&s_objectItf, nullptr};

// play interface
SLresult L_SetPlayState(SLPlayItf self, SLuint32 state)
{
    Player* player = L_Player(self);
    std::lock_guard<std::mutex> lock(s_mutex);
    if (state == SL_PLAYSTATE_STOPPED) {
        player->frame = 0;
        player->atEnd = false;
    } else if (state == SL_PLAYSTATE_PLAYING && player->atEnd) {
        player->frame = 0;
        player->atEnd = false;
    }
    player->state = state;
    return SL_RESULT_SUCCESS;
}

SLresult L_GetPlayState(SLPlayItf self, SLuint32* state)
{
    Player* player = L_Player(self);
    std::lock_guard<std::mutex> lock(s_mutex);
    *state = player->state;
    return SL_RESULT_SUCCESS;
}

SLresult L_GetDuration(SLPlayItf self, SLmillisecond* msec)
{
    Player* player = L_Player(self);
    *msec = player->samples ? static_cast<SLmillisecond>(player->samples->samples.size() / 2 * 1000 / port::sound::kOutputRate)
                            : SL_TIME_UNKNOWN;
    return SL_RESULT_SUCCESS;
}

SLresult L_GetPosition(SLPlayItf self, SLmillisecond* msec)
{
    Player* player = L_Player(self);
    std::lock_guard<std::mutex> lock(s_mutex);
    *msec = static_cast<SLmillisecond>(player->frame * 1000 / port::sound::kOutputRate);
    return SL_RESULT_SUCCESS;
}

SLresult L_RegisterPlayCallback(SLPlayItf self, slPlayCallback callback, void* context)
{
    Player* player = L_Player(self);
    player->callback = callback;
    player->context = context;
    return SL_RESULT_SUCCESS;
}

SLresult L_SetCallbackEventsMask(SLPlayItf self, SLuint32 flags)
{
    L_Player(self)->eventMask = flags;
    return SL_RESULT_SUCCESS;
}

const SLPlayItf_ s_playItf = {L_SetPlayState, L_GetPlayState, L_GetDuration, L_GetPosition, L_RegisterPlayCallback,
    L_SetCallbackEventsMask};

// seek interface
SLresult L_SetPosition(SLSeekItf self, SLmillisecond pos, SLuint32)
{
    Player* player = L_Player(self);
    std::lock_guard<std::mutex> lock(s_mutex);
    player->frame = static_cast<size_t>(pos) * port::sound::kOutputRate / 1000;
    player->atEnd = false;
    return SL_RESULT_SUCCESS;
}

SLresult L_SetLoop(SLSeekItf self, SLboolean loop, SLmillisecond, SLmillisecond)
{
    Player* player = L_Player(self);
    std::lock_guard<std::mutex> lock(s_mutex);
    player->loop = loop != SL_BOOLEAN_FALSE;
    return SL_RESULT_SUCCESS;
}

SLresult L_GetLoop(SLSeekItf self, SLboolean* loop, SLmillisecond* start, SLmillisecond* end)
{
    Player* player = L_Player(self);
    std::lock_guard<std::mutex> lock(s_mutex);
    *loop = player->loop ? SL_BOOLEAN_TRUE : SL_BOOLEAN_FALSE;
    *start = 0;
    *end = SL_TIME_UNKNOWN;
    return SL_RESULT_SUCCESS;
}

const SLSeekItf_ s_seekItf = {L_SetPosition, L_SetLoop, L_GetLoop};

Samples L_Load(int fd, int64_t offset, int64_t length)
{
    auto key = std::make_pair(port::sound::DescriptorAsset(fd), offset);
    bool cacheable = !key.first.empty();
    if (cacheable) {
        auto it = s_cache.find(key);
        if (it != s_cache.end())
            return it->second;
    }
    auto samples = std::make_shared<port::sound::Sound>();
    if (!port::sound::Decode(fd, offset, length, samples))
        return nullptr;
    if (cacheable)
        s_cache[key] = samples;
    return samples;
}

// engine interface
SLresult L_CreateAudioPlayer(SLEngineItf, SLObjectItf* out, SLDataSource* source, SLDataSink*, SLuint32,
    const SLInterfaceID*, const SLboolean*)
{
    const SLDataLocator_AndroidFD* locator = static_cast<const SLDataLocator_AndroidFD*>(source->pLocator);
    if (locator == nullptr || locator->locatorType != SL_DATALOCATOR_ANDROIDFD)
        return 9; // SL_RESULT_CONTENT_UNSUPPORTED
    Samples samples = L_Load(locator->fd, locator->offset, locator->length);
    close(locator->fd);
    if (!samples)
        return 9;
    Player* player = new Player();
    player->object = {&s_objectItf, player};
    player->playItf = &s_playItf;
    player->seekItf = &s_seekItf;
    player->volumeItf = nullptr;
    player->samples = samples;
    {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_players.push_back(player);
    }
    *out = &player->object.objectItf;
    return SL_RESULT_SUCCESS;
}

SLresult L_CreateOutputMix(SLEngineItf, SLObjectItf* mix, SLuint32, const SLInterfaceID*, const SLboolean*)
{
    *mix = &s_outputMixObject.objectItf;
    return SL_RESULT_SUCCESS;
}

const SLEngineItf_ s_engineItf = {nullptr, nullptr, L_CreateAudioPlayer, nullptr, nullptr, nullptr, nullptr,
    L_CreateOutputMix};

}

SLresult slCreateEngine(SLObjectItf* engine, SLuint32, const SLEngineOption*, SLuint32, const SLInterfaceID*,
    const SLboolean*)
{
    if (!s_outputStarted)
        s_outputStarted = port::sound::StartOutput(L_Mix);
    *engine = &s_engineObject.objectItf;
    return SL_RESULT_SUCCESS;
}

namespace port {

void PumpSound()
{
    for (;;) {
        Player* player;
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            if (s_ended.empty())
                return;
            player = s_ended.front();
            s_ended.erase(s_ended.begin());
        }
        if (player->callback != nullptr && (player->eventMask & SL_PLAYEVENT_HEADATEND) != 0)
            player->callback(&player->playItf, player->context, SL_PLAYEVENT_HEADATEND);
    }
}

}
