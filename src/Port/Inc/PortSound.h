// the platform half of the port's sound: decoding a sound file and running the output stream. the mixing and the
// OpenSL ES objects the game sees are neutral (src/Port/Android/OpenSLES.cpp).
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace port::sound {

const int kOutputRate = 44100;

// a sound as interleaved 16 bit stereo at kOutputRate. samples has its whole size before the sound is played; the
// frames before ready hold their sound, the rest may still be decoding on another thread.
struct Sound {
    std::vector<int16_t> samples;
    std::atomic<size_t> ready{0};
};

// decodes the file at [offset, offset + length) of fd, whole or (from a thread it starts) as the sound plays. the
// caller keeps and closes fd.
bool Decode(int fd, int64_t offset, int64_t length, const std::shared_ptr<Sound>& sound);

// the asset a descriptor was opened for (Asset.cpp), empty when it is not one.
std::string DescriptorAsset(int fd);

// starts the output stream; mix fills frames stereo frames and runs on the platform's audio thread.
using MixFunction = void (*)(int16_t* out, int frames);
bool StartOutput(MixFunction mix);

}
