// the OpenSL ES 1.0.1 declarations the game uses. interface tables keep the khronos member order; only the
// members up to the last one used are typed, the rest are left out.
#pragma once

#include <cstdint>

typedef uint8_t SLuint8;
typedef int16_t SLint16;
typedef uint16_t SLuint16;
typedef int32_t SLint32;
typedef uint32_t SLuint32;
typedef SLuint32 SLboolean;
typedef SLint16 SLmillibel;
typedef SLuint32 SLmillisecond;
typedef SLuint32 SLresult;
typedef SLuint8 SLchar;

#define SL_BOOLEAN_FALSE ((SLboolean)0x00000000)
#define SL_BOOLEAN_TRUE ((SLboolean)0x00000001)
#define SL_RESULT_SUCCESS ((SLuint32)0x00000000)
#define SL_TIME_UNKNOWN ((SLuint32)0xFFFFFFFF)

#define SL_PLAYSTATE_STOPPED ((SLuint32)0x00000001)
#define SL_PLAYSTATE_PAUSED ((SLuint32)0x00000002)
#define SL_PLAYSTATE_PLAYING ((SLuint32)0x00000003)
#define SL_PLAYEVENT_HEADATEND ((SLuint32)0x00000001)
#define SL_SEEKMODE_FAST ((SLuint32)0x0001)
#define SL_SEEKMODE_ACCURATE ((SLuint32)0x0002)
#define SL_DATALOCATOR_OUTPUTMIX ((SLuint32)0x00000004)
#define SL_DATAFORMAT_MIME ((SLuint32)0x00000001)
#define SL_CONTAINERTYPE_UNSPECIFIED ((SLuint32)0x00000001)
#define SL_ENGINEOPTION_THREADSAFE ((SLuint32)0x00000001)

struct SLInterfaceID_ {
    SLuint32 time_low;
    SLuint16 time_mid;
    SLuint16 time_hi_and_version;
    SLuint16 clock_seq;
    SLuint8 node[6];
};
typedef const struct SLInterfaceID_* SLInterfaceID;

extern const SLInterfaceID SL_IID_ENGINE;
extern const SLInterfaceID SL_IID_PLAY;
extern const SLInterfaceID SL_IID_SEEK;
extern const SLInterfaceID SL_IID_VOLUME;

struct SLEngineOption {
    SLuint32 feature;
    SLuint32 data;
};

struct SLDataSource {
    void* pLocator;
    void* pFormat;
};

struct SLDataSink {
    void* pLocator;
    void* pFormat;
};

struct SLDataFormat_MIME {
    SLuint32 formatType;
    SLchar* mimeType;
    SLuint32 containerType;
};

struct SLDataLocator_OutputMix {
    SLuint32 locatorType;
    const struct SLObjectItf_* const* outputMix;
};

struct SLObjectItf_;
typedef const struct SLObjectItf_* const* SLObjectItf;

struct SLObjectItf_ {
    SLresult (*Realize)(SLObjectItf self, SLboolean async);
    SLresult (*Resume)(SLObjectItf self, SLboolean async);
    SLresult (*GetState)(SLObjectItf self, SLuint32* state);
    SLresult (*GetInterface)(SLObjectItf self, const SLInterfaceID iid, void* pInterface);
    SLresult (*RegisterCallback)(SLObjectItf self, void* callback, void* context);
    void (*AbortAsyncOperation)(SLObjectItf self);
    void (*Destroy)(SLObjectItf self);
};

struct SLEngineItf_;
typedef const struct SLEngineItf_* const* SLEngineItf;

struct SLEngineItf_ {
    SLresult (*CreateLEDDevice)(SLEngineItf self, SLObjectItf* device, SLuint32 id, SLuint32 count,
                                const SLInterfaceID* ids, const SLboolean* required);
    SLresult (*CreateVibraDevice)(SLEngineItf self, SLObjectItf* device, SLuint32 id, SLuint32 count,
                                  const SLInterfaceID* ids, const SLboolean* required);
    SLresult (*CreateAudioPlayer)(SLEngineItf self, SLObjectItf* player, SLDataSource* source, SLDataSink* sink,
                                  SLuint32 count, const SLInterfaceID* ids, const SLboolean* required);
    SLresult (*CreateAudioRecorder)(SLEngineItf self, SLObjectItf* recorder, SLDataSource* source,
                                    SLDataSink* sink, SLuint32 count, const SLInterfaceID* ids,
                                    const SLboolean* required);
    SLresult (*CreateMidiPlayer)(SLEngineItf self, SLObjectItf* player, SLDataSource* midi, SLDataSource* bank,
                                 SLDataSink* audio, SLDataSink* vibra, SLDataSink* led, SLuint32 count,
                                 const SLInterfaceID* ids, const SLboolean* required);
    SLresult (*CreateListener)(SLEngineItf self, SLObjectItf* listener, SLuint32 count, const SLInterfaceID* ids,
                               const SLboolean* required);
    SLresult (*Create3DGroup)(SLEngineItf self, SLObjectItf* group, SLuint32 count, const SLInterfaceID* ids,
                              const SLboolean* required);
    SLresult (*CreateOutputMix)(SLEngineItf self, SLObjectItf* mix, SLuint32 count, const SLInterfaceID* ids,
                                const SLboolean* required);
};

struct SLPlayItf_;
typedef const struct SLPlayItf_* const* SLPlayItf;
typedef void (*slPlayCallback)(SLPlayItf caller, void* context, SLuint32 event);

struct SLPlayItf_ {
    SLresult (*SetPlayState)(SLPlayItf self, SLuint32 state);
    SLresult (*GetPlayState)(SLPlayItf self, SLuint32* state);
    SLresult (*GetDuration)(SLPlayItf self, SLmillisecond* msec);
    SLresult (*GetPosition)(SLPlayItf self, SLmillisecond* msec);
    SLresult (*RegisterCallback)(SLPlayItf self, slPlayCallback callback, void* context);
    SLresult (*SetCallbackEventsMask)(SLPlayItf self, SLuint32 eventFlags);
};

struct SLSeekItf_;
typedef const struct SLSeekItf_* const* SLSeekItf;

struct SLSeekItf_ {
    SLresult (*SetPosition)(SLSeekItf self, SLmillisecond pos, SLuint32 seekMode);
    SLresult (*SetLoop)(SLSeekItf self, SLboolean loopEnable, SLmillisecond startPos, SLmillisecond endPos);
    SLresult (*GetLoop)(SLSeekItf self, SLboolean* loopEnabled, SLmillisecond* startPos, SLmillisecond* endPos);
};

SLresult slCreateEngine(SLObjectItf* engine, SLuint32 optionCount, const SLEngineOption* options,
                        SLuint32 interfaceCount, const SLInterfaceID* interfaceIds,
                        const SLboolean* interfaceRequired);
