// the platform half of the port's sound: decoding a sound file and running the output stream. the mixing and the
// OpenSL ES objects the game sees are neutral (src/Port/Android/OpenSLES.cpp).
#pragma once

#include <cstdint>
#include <vector>

namespace port::sound {

const int kOutputRate = 44100;

// decodes the file at [offset, offset + length) of fd to interleaved 16 bit stereo at kOutputRate. the caller
// keeps and closes fd.
bool Decode(int fd, int64_t offset, int64_t length, std::vector<int16_t>& samples);

// starts the output stream; mix fills frames stereo frames and runs on the platform's audio thread.
using MixFunction = void (*)(int16_t* out, int frames);
bool StartOutput(MixFunction mix);

}
