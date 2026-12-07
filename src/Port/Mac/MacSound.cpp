// mac sound: AudioToolbox decodes the apk's wav and mp3 files, the default output unit pulls the port's mixer.
#include "PortSound.h"

#include <AudioToolbox/AudioToolbox.h>
#include <unistd.h>

namespace port::sound {

namespace {

struct Source {
    int fd;
    int64_t offset;
    int64_t length;
};

OSStatus L_Read(void* data, SInt64 position, UInt32 size, void* buffer, UInt32* actual)
{
    Source* source = static_cast<Source*>(data);
    *actual = 0;
    if (position >= source->length)
        return noErr;
    if (position + size > source->length)
        size = static_cast<UInt32>(source->length - position);
    ssize_t got = pread(source->fd, buffer, size, source->offset + position);
    if (got < 0)
        return kAudioFilePositionError;
    *actual = static_cast<UInt32>(got);
    return noErr;
}

SInt64 L_Size(void* data)
{
    return static_cast<Source*>(data)->length;
}

MixFunction s_mix;
AudioUnit s_unit;

OSStatus L_Render(void*, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32, UInt32 frames,
    AudioBufferList* buffers)
{
    s_mix(static_cast<int16_t*>(buffers->mBuffers[0].mData), static_cast<int>(frames));
    return noErr;
}

AudioStreamBasicDescription L_Format()
{
    AudioStreamBasicDescription format = {};
    format.mSampleRate = kOutputRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
    format.mChannelsPerFrame = 2;
    format.mBitsPerChannel = 16;
    format.mBytesPerFrame = 4;
    format.mFramesPerPacket = 1;
    format.mBytesPerPacket = 4;
    return format;
}

}

bool Decode(int fd, int64_t offset, int64_t length, const std::shared_ptr<Sound>& sound)
{
    std::vector<int16_t>& samples = sound->samples;
    Source source = {fd, offset, length};
    AudioFileID file = nullptr;
    if (AudioFileOpenWithCallbacks(&source, L_Read, nullptr, L_Size, nullptr, 0, &file) != noErr)
        return false;
    ExtAudioFileRef ext = nullptr;
    if (ExtAudioFileWrapAudioFileID(file, false, &ext) != noErr) {
        AudioFileClose(file);
        return false;
    }
    AudioStreamBasicDescription format = L_Format();
    bool ok = ExtAudioFileSetProperty(ext, kExtAudioFileProperty_ClientDataFormat, sizeof(format), &format) == noErr;
    samples.clear();
    int16_t chunk[4096 * 2];
    while (ok) {
        AudioBufferList list;
        list.mNumberBuffers = 1;
        list.mBuffers[0].mNumberChannels = 2;
        list.mBuffers[0].mDataByteSize = sizeof(chunk);
        list.mBuffers[0].mData = chunk;
        UInt32 frames = 4096;
        if (ExtAudioFileRead(ext, &frames, &list) != noErr) {
            ok = false;
            break;
        }
        if (frames == 0)
            break;
        samples.insert(samples.end(), chunk, chunk + frames * 2);
    }
    ExtAudioFileDispose(ext);
    AudioFileClose(file);
    sound->ready = samples.size() / 2;
    return ok;
}

bool StartOutput(MixFunction mix)
{
    s_mix = mix;
    AudioComponentDescription description = {};
    description.componentType = kAudioUnitType_Output;
    description.componentSubType = kAudioUnitSubType_DefaultOutput;
    description.componentManufacturer = kAudioUnitManufacturer_Apple;
    AudioComponent component = AudioComponentFindNext(nullptr, &description);
    if (component == nullptr || AudioComponentInstanceNew(component, &s_unit) != noErr)
        return false;
    AudioStreamBasicDescription format = L_Format();
    AudioUnitSetProperty(s_unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &format, sizeof(format));
    AURenderCallbackStruct callback = {L_Render, nullptr};
    AudioUnitSetProperty(s_unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &callback,
        sizeof(callback));
    if (AudioUnitInitialize(s_unit) != noErr || AudioOutputUnitStart(s_unit) != noErr)
        return false;
    return true;
}

}
