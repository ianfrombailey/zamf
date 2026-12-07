// vita sound: pcm wav files are read here, mp3 files go through Mp3.cpp on a thread of their own while they play, and a bgm port pulls the port's mixer from its own thread.
#include "Mp3.h"
#include "PortSound.h"
#include "PortVita.h"

#include <cstring>
#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <thread>
#include <unistd.h>

namespace port::sound {

namespace {

const int kGrain = 512; // frames per output, about 12 ms

MixFunction s_mix;
int s_port = -1;

int L_OutputThread(SceSize, void*)
{
    static int16_t s_buffers[2][kGrain * 2];
    int side = 0;
    unsigned late = 0;
    for (unsigned count = 0;; count++) {
        unsigned long long start = sceKernelGetProcessTimeWide();
        s_mix(s_buffers[side], kGrain);
        // a mix slower than the sound it makes is heard as a gap
        if (sceKernelGetProcessTimeWide() - start > kGrain * 1000000ull / kOutputRate && late++ < 20)
            vita::Log("sound: a late mix, %.1f ms", (sceKernelGetProcessTimeWide() - start) / 1000.0);
        if (count == 0)
            vita::Log("sound: playing");
        // blocks until the port can take more, which paces the thread
        sceAudioOutOutput(s_port, s_buffers[side]);
        side ^= 1;
    }
    return 0;
}

uint32_t L_Word(const uint8_t* p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24;
}

// mono or stereo, 8 or 16 bit, at any rate.
bool L_DecodeWav(const std::vector<uint8_t>& file, std::vector<int16_t>& samples)
{
    int channels = 0, bits = 0;
    uint32_t rate = 0;
    size_t at = 12;
    while (at + 8 <= file.size()) {
        const uint8_t* chunk = &file[at];
        size_t size = L_Word(chunk + 4);
        size_t left = file.size() - at - 8;
        if (size > left)
            size = left;
        if (memcmp(chunk, "fmt ", 4) == 0 && size >= 16) {
            if ((chunk[8] | chunk[9] << 8) != 1)
                return false;
            channels = chunk[10] | chunk[11] << 8;
            rate = L_Word(chunk + 12);
            bits = chunk[22] | chunk[23] << 8;
        } else if (memcmp(chunk, "data", 4) == 0) {
            if ((channels != 1 && channels != 2) || (bits != 8 && bits != 16) || rate == 0)
                return false;
            const uint8_t* data = chunk + 8;
            size_t frameSize = static_cast<size_t>(channels * bits / 8);
            size_t count = size / frameSize;
            auto sample = [&](size_t frame, int channel) -> int {
                const uint8_t* p = data + frame * frameSize + (channels == 2 ? channel : 0) * bits / 8;
                return bits == 8 ? (p[0] - 128) * 256 : static_cast<int16_t>(p[0] | p[1] << 8);
            };
            // nearly every file: no resampling, so no divisions
            if (rate == kOutputRate && channels == 1 && bits == 8) {
                samples.resize(count * 2);
                int16_t* to = samples.data();
                for (size_t i = 0; i < count; i++, to += 2)
                    to[0] = to[1] = static_cast<int16_t>((data[i] - 128) * 256);
                return true;
            }
            size_t out = static_cast<size_t>(static_cast<uint64_t>(count) * kOutputRate / rate);
            samples.resize(out * 2);
            for (size_t i = 0; i < out; i++) {
                uint64_t position = static_cast<uint64_t>(i) * rate * 256 / kOutputRate;
                size_t frame = static_cast<size_t>(position >> 8);
                int fraction = static_cast<int>(position & 0xff);
                size_t next = frame + 1 < count ? frame + 1 : frame;
                for (int channel = 0; channel < 2; channel++) {
                    int a = sample(frame, channel);
                    int b = sample(next, channel);
                    samples[i * 2 + static_cast<size_t>(channel)] = static_cast<int16_t>(a + (b - a) * fraction / 256);
                }
            }
            return true;
        }
        at += 8 + size + (size & 1);
    }
    return false;
}

bool L_DecodeMp3(std::vector<uint8_t>&& contents, const std::shared_ptr<Sound>& sound)
{
    struct Job {
        std::vector<uint8_t> file;
        mp3::Decoder decoder;
        std::shared_ptr<Sound> sound;
    };
    auto job = std::make_shared<Job>();
    job->file = std::move(contents);
    job->sound = sound;
    if (!job->decoder.Open(job->file.data(), job->file.size()))
        return false;
    sound->samples.resize(job->decoder.Length() * 2);
    std::thread([job] {
        // below the game's priority, on the cores it does not use
        sceKernelChangeThreadPriority(sceKernelGetThreadId(), 0x10000100 + 20);
        sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(),
            SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2);
        unsigned long long start = sceKernelGetProcessTimeWide();
        std::vector<int16_t> chunk(1152 * 2);
        size_t at = 0;
        while (size_t count = job->decoder.Read(chunk.data())) {
            memcpy(&job->sound->samples[at * 2], chunk.data(), count * 4);
            at += count;
            job->sound->ready.store(at, std::memory_order_release);
        }
        vita::Log("sound: a %.1f s song decoded in %.1f s", static_cast<double>(at) / kOutputRate,
            (sceKernelGetProcessTimeWide() - start) / 1000000.0);
    }).detach();
    return true;
}

}

static bool L_Decode(int fd, int64_t offset, int64_t length, const std::shared_ptr<Sound>& sound)
{
    std::vector<uint8_t> file(static_cast<size_t>(length));
    size_t got = 0;
    if (lseek(fd, static_cast<off_t>(offset), SEEK_SET) < 0)
        return false;
    while (got < file.size()) {
        ssize_t count = read(fd, &file[got], file.size() - got);
        if (count <= 0)
            break;
        got += static_cast<size_t>(count);
    }
    file.resize(got);
    if (file.size() > 12 && memcmp(&file[0], "RIFF", 4) == 0) {
        bool ok = L_DecodeWav(file, sound->samples);
        sound->ready = sound->samples.size() / 2;
        return ok;
    }
    return L_DecodeMp3(std::move(file), sound);
}

bool Decode(int fd, int64_t offset, int64_t length, const std::shared_ptr<Sound>& sound)
{
    unsigned long long start = sceKernelGetProcessTimeWide();
    bool ok = L_Decode(fd, offset, length, sound);
    vita::Log("sound: %s %s in %.0f ms", DescriptorAsset(fd).c_str(), ok ? "loaded" : "FAILED",
        (sceKernelGetProcessTimeWide() - start) / 1000.0);
    return ok;
}

bool StartOutput(MixFunction mix)
{
    s_mix = mix;
    s_port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, kGrain, kOutputRate, SCE_AUDIO_OUT_MODE_STEREO);
    if (s_port < 0) {
        vita::Log("sound: sceAudioOutOpenPort failed (0x%08x)", s_port);
        return false;
    }
    // above the game's priority, on a core the game thread does not use
    SceUID thread = sceKernelCreateThread("audio", L_OutputThread, 0x10000100 - 10, 64 * 1024, 0,
        SCE_KERNEL_CPU_MASK_USER_1, nullptr);
    return thread >= 0 && sceKernelStartThread(thread, 0, nullptr) >= 0;
}

}
