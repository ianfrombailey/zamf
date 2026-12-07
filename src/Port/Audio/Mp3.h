// an mpeg 1 layer iii decoder for the game's music: 44.1 khz, mono or stereo (no intensity stereo).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace port::mp3 {

class Decoder {
public:
    // a whole file, which must outlive the decoder. false for anything this decoder does not handle.
    bool Open(const uint8_t* data, size_t size);
    // sample frames in the whole sound, without the encoder's padding.
    size_t Length() const { return m_length; }
    // decodes the next frame as 16 bit stereo, at most 1152 sample frames. 0 at the end.
    size_t Read(int16_t* out);

private:
    struct Granule {
        int part23Length;
        int bigValues;
        int globalGain;
        int scalefacCompress;
        int blockType;
        bool mixed;
        int tables[3];
        int subblockGain[3];
        int region1Start;
        int region2Start;
        bool preflag;
        int scalefacScale;
        int count1Table;
    };
    struct Header {
        size_t size;
        int channels;
        bool crc;
        bool midSide;
        bool intensity;
    };
    struct Channel {
        int longFactors[22];
        int shortFactors[13][3];
        float overlap[576];
        float v[1024];
        int vOffset;
        float spectrum[576];
    };

    static bool ReadHeader(const uint8_t* p, size_t left, Header& header);
    bool FindFrame(Header& header);
    void DecodeFrame(const Header& header);
    unsigned Bits(int count);
    int Leaf(const uint16_t* tree);
    void ReadFactors(Channel& channel, const Granule& granule, int granuleIndex, const bool* share);
    void ReadSpectrum(Channel& channel, const Granule& granule, size_t end);
    void Synthesize(Channel& channel, const Granule& granule, float* out);

    const uint8_t* m_data = nullptr;
    size_t m_size = 0;
    size_t m_at = 0;
    size_t m_length = 0;
    size_t m_skip = 0;     // decoded sample frames still to drop
    size_t m_left = 0;     // sample frames still to give
    int m_channels = 0;
    std::vector<uint8_t> m_reservoir;
    const uint8_t* m_bits = nullptr;
    size_t m_bitAt = 0;
    size_t m_bitEnd = 0;
    Channel m_state[2] = {};
    float m_pcm[2][1152] = {};
};

}
