#include "Mp3.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace port::mp3 {

namespace {

#include "Mp3Tables.inc"

const size_t kFrameSamples = 1152;
// what the decoder itself delays the sound by
const size_t kDecoderDelay = 529;

// the huffman tables by their number: a tree and how many extra bits a value of 15 has.
struct Table {
    const uint16_t* tree;
    int extraBits;
};
const Table kTables[32] = {{nullptr, 0}, {kTree1, 0}, {kTree2, 0}, {kTree3, 0}, {nullptr, 0}, {kTree5, 0}, {kTree6, 0},
    {kTree7, 0}, {kTree8, 0}, {kTree9, 0}, {kTree10, 0}, {kTree11, 0}, {kTree12, 0}, {kTree13, 0}, {nullptr, 0},
    {kTree15, 0}, {kTree16, 1}, {kTree16, 2}, {kTree16, 3}, {kTree16, 4}, {kTree16, 6}, {kTree16, 8}, {kTree16, 10},
    {kTree16, 13}, {kTree24, 4}, {kTree24, 5}, {kTree24, 6}, {kTree24, 7}, {kTree24, 8}, {kTree24, 9}, {kTree24, 11},
    {kTree24, 13}};

// the scalefactor bands at 44.1 khz
const int kLongBands[23] = {0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 52, 62, 74, 90, 110, 134, 162, 196, 238, 288, 342, 418,
    576};
const int kShortBands[14] = {0, 4, 8, 12, 16, 22, 30, 40, 52, 66, 84, 106, 136, 192};
const int kPretab[22] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 2, 0};
const int kFactorBits[2][16] = {{0, 0, 0, 0, 3, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4},
    {0, 1, 2, 3, 0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 2, 3}};

struct Constants {
    float power43[8207];   // n to the 4/3
    float gain[512];       // 2 to the (n - 400) / 4
    float aliasSelf[8];
    float aliasOther[8];
    float longCos[36][18]; // the 36 point imdct
    float shortCos[12][6];
    float window[4][36];
    float synthesis[512];
    float dct[6][16];      // the dct's half secants, for sizes 2 to 32

    Constants()
    {
        for (int i = 0; i < 8207; i++)
            power43[i] = std::pow(static_cast<float>(i), 4.0f / 3.0f);
        for (int i = 0; i < 512; i++)
            gain[i] = std::pow(2.0f, static_cast<float>(i - 400) / 4.0f);
        const double alias[8] = {-0.6, -0.535, -0.33, -0.185, -0.095, -0.041, -0.0142, -0.0037};
        for (int i = 0; i < 8; i++) {
            aliasSelf[i] = static_cast<float>(1.0 / std::sqrt(1.0 + alias[i] * alias[i]));
            aliasOther[i] = static_cast<float>(alias[i] / std::sqrt(1.0 + alias[i] * alias[i]));
        }
        const double pi = 3.14159265358979323846;
        for (int i = 0; i < 36; i++) {
            for (int k = 0; k < 18; k++)
                longCos[i][k] = static_cast<float>(std::cos(pi / 72.0 * (2 * i + 19) * (2 * k + 1)));
        }
        for (int i = 0; i < 12; i++) {
            for (int k = 0; k < 6; k++)
                shortCos[i][k] = static_cast<float>(std::cos(pi / 24.0 * (2 * i + 7) * (2 * k + 1)));
        }
        for (int i = 0; i < 36; i++) {
            float full = static_cast<float>(std::sin(pi / 36.0 * (i + 0.5)));
            window[0][i] = full;
            window[1][i] = i < 18 ? full : i < 24 ? 1.0f : i < 30 ? static_cast<float>(std::sin(pi / 12.0 * (i - 18 + 0.5)))
                                                                  : 0.0f;
            window[2][i] = i < 12 ? static_cast<float>(std::sin(pi / 12.0 * (i + 0.5))) : 0.0f;
            window[3][i] = i < 6 ? 0.0f : i < 12 ? static_cast<float>(std::sin(pi / 12.0 * (i - 6 + 0.5)))
                                : i < 18         ? 1.0f
                                                 : full;
        }
        // the window's second half mirrors the first; every other 64 entries change sign
        for (int i = 0; i < 512; i++) {
            int value = kWindow[i <= 256 ? i : 512 - i];
            synthesis[i] = static_cast<float>(value) / 65536.0f * ((i / 64) % 2 != 0 ? -1.0f : 1.0f);
        }
        for (int size = 1; size < 6; size++) {
            int n = 1 << size;
            for (int i = 0; i < n / 2; i++)
                dct[size][i] = static_cast<float>(0.5 / std::cos(pi * (2 * i + 1) / (2 * n)));
        }
    }
};

const Constants& L_Constants()
{
    static const Constants s_constants;
    return s_constants;
}

// a dct-ii of 2 to the Size values, in place.
template <int Size>
struct Dct {
    static void Run(const Constants& c, float* x)
    {
        const int n = 1 << Size;
        float sum[n / 2], difference[n / 2];
        for (int i = 0; i < n / 2; i++) {
            sum[i] = x[i] + x[n - 1 - i];
            difference[i] = (x[i] - x[n - 1 - i]) * c.dct[Size][i];
        }
        Dct<Size - 1>::Run(c, sum);
        Dct<Size - 1>::Run(c, difference);
        for (int i = 0; i < n / 2 - 1; i++) {
            x[2 * i] = sum[i];
            x[2 * i + 1] = difference[i] + difference[i + 1];
        }
        x[n - 2] = sum[n / 2 - 1];
        x[n - 1] = difference[n / 2 - 1];
    }
};
template <>
struct Dct<0> {
    static void Run(const Constants&, float*) {}
};

// one sample of every subband to 32 samples of sound.
void L_Polyphase(const Constants& c, float* v, int& offset, float* bands, float* out)
{
    Dct<5>::Run(c, bands);
    offset = (offset - 64) & 1023;
    float* at = v + offset;
    for (int i = 0; i < 16; i++)
        at[i] = bands[16 + i];
    at[16] = 0.0f;
    for (int i = 17; i < 49; i++)
        at[i] = -bands[48 - i];
    for (int i = 49; i < 64; i++)
        at[i] = -bands[i - 48];
    for (int j = 0; j < 32; j++)
        out[j] = 0.0f;
    for (int i = 0; i < 8; i++) {
        const float* first = v + ((offset + 128 * i) & 1023);
        const float* second = v + ((offset + 128 * i + 96) & 1023);
        const float* window = c.synthesis + 64 * i;
        for (int j = 0; j < 32; j++)
            out[j] += first[j] * window[j] + second[j] * window[32 + j];
    }
}

}

bool Decoder::ReadHeader(const uint8_t* p, size_t left, Header& header)
{
    static const int s_rates[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
    // mpeg 1, layer iii, 44.1 khz
    if (left < 4 || p[0] != 0xff || (p[1] & 0xfe) != 0xfa || (p[2] & 0x0c) != 0)
        return false;
    int rate = s_rates[p[2] >> 4];
    if (rate == 0)
        return false;
    header.size = static_cast<size_t>(144000 * rate / 44100 + (p[2] >> 1 & 1));
    header.crc = (p[1] & 1) == 0;
    header.channels = (p[3] >> 6) == 3 ? 1 : 2;
    bool joint = (p[3] >> 6) == 1;
    header.midSide = joint && (p[3] & 0x20) != 0;
    header.intensity = joint && (p[3] & 0x10) != 0;
    return header.size <= left;
}

// moves to the next frame: a header followed by another (or the end).
bool Decoder::FindFrame(Header& header)
{
    for (; m_at + 4 <= m_size; m_at++) {
        if (!ReadHeader(m_data + m_at, m_size - m_at, header))
            continue;
        size_t next = m_at + header.size;
        Header following;
        if (m_length != 0 || next + 4 > m_size || ReadHeader(m_data + next, m_size - next, following))
            return true;
    }
    return false;
}

bool Decoder::Open(const uint8_t* data, size_t size)
{
    *this = Decoder();
    m_data = data;
    m_size = size;
    if (size > 10 && memcmp(data, "ID3", 3) == 0)
        m_at = 10 + (static_cast<size_t>(data[6]) << 21 | data[7] << 14 | data[8] << 7 | data[9]);
    Header header;
    if (!FindFrame(header) || header.intensity)
        return false;
    m_channels = header.channels;
    // a first frame that holds the encoder's notes instead of sound
    size_t delay = 0, padding = 0;
    size_t tag = 4 + (header.channels == 1 ? 17 : 32);
    const uint8_t* p = data + m_at;
    if (header.size > tag + 8 && (memcmp(p + tag, "Xing", 4) == 0 || memcmp(p + tag, "Info", 4) == 0)) {
        int flags = p[tag + 7];
        size_t lame = tag + 8 + ((flags & 1) != 0 ? 4 : 0) + ((flags & 2) != 0 ? 4 : 0) + ((flags & 4) != 0 ? 100 : 0) +
            ((flags & 8) != 0 ? 4 : 0);
        if (header.size >= lame + 24 && p[lame] != 0) {
            delay = static_cast<size_t>(p[lame + 21] << 4 | p[lame + 22] >> 4);
            padding = static_cast<size_t>((p[lame + 22] & 15) << 8 | p[lame + 23]);
        }
        m_at += header.size;
    }
    size_t start = m_at;
    size_t frames = 0;
    for (m_length = 1; FindFrame(header); m_at += header.size)
        frames++;
    m_at = start;
    size_t total = frames * kFrameSamples;
    m_skip = delay != 0 ? delay + kDecoderDelay : 0;
    m_length = total > delay + padding ? total - delay - padding : total;
    m_left = m_length;
    return frames != 0;
}

size_t Decoder::Read(int16_t* out)
{
    while (m_left != 0) {
        Header header;
        if (FindFrame(header)) {
            DecodeFrame(header);
            m_at += header.size;
        } else {
            // the end of the sound is still inside the decoder's delay
            memset(m_pcm, 0, sizeof(m_pcm));
        }
        size_t first = std::min(m_skip, kFrameSamples);
        m_skip -= first;
        size_t count = std::min(kFrameSamples - first, m_left);
        if (count == 0)
            continue;
        const float* left = m_pcm[0] + first;
        const float* right = m_pcm[m_channels - 1] + first;
        for (size_t i = 0; i < count; i++) {
            out[i * 2] = static_cast<int16_t>(std::clamp(left[i] * 32768.0f, -32768.0f, 32767.0f));
            out[i * 2 + 1] = static_cast<int16_t>(std::clamp(right[i] * 32768.0f, -32768.0f, 32767.0f));
        }
        m_left -= count;
        return count;
    }
    return 0;
}

unsigned Decoder::Bits(int count)
{
    unsigned value = 0;
    for (int i = 0; i < count; i++, m_bitAt++) {
        unsigned bit = m_bitAt < m_bitEnd ? m_bits[m_bitAt >> 3] >> (7 - (m_bitAt & 7)) & 1 : 0;
        value = value << 1 | bit;
    }
    return value;
}

int Decoder::Leaf(const uint16_t* tree)
{
    unsigned node = 0;
    do
        node = tree[node * 2 + Bits(1)];
    while ((node & 0x8000) == 0);
    return static_cast<int>(node & 0x7fff);
}

void Decoder::ReadFactors(Channel& channel, const Granule& granule, int granuleIndex, const bool* share)
{
    int bits1 = kFactorBits[0][granule.scalefacCompress];
    int bits2 = kFactorBits[1][granule.scalefacCompress];
    if (granule.blockType == 2) {
        int band = 0;
        if (granule.mixed) {
            for (int i = 0; i < 8; i++)
                channel.longFactors[i] = static_cast<int>(Bits(bits1));
            band = 3;
        }
        for (; band < 12; band++) {
            for (int w = 0; w < 3; w++)
                channel.shortFactors[band][w] = static_cast<int>(Bits(band < 6 ? bits1 : bits2));
        }
        for (int w = 0; w < 3; w++)
            channel.shortFactors[12][w] = 0;
        return;
    }
    static const int s_groups[5] = {0, 6, 11, 16, 21};
    for (int group = 0; group < 4; group++) {
        if (granuleIndex == 1 && share[group])
            continue;
        for (int i = s_groups[group]; i < s_groups[group + 1]; i++)
            channel.longFactors[i] = static_cast<int>(Bits(group < 2 ? bits1 : bits2));
    }
    channel.longFactors[21] = 0;
}

// the huffman coded values up to bit end, scaled.
void Decoder::ReadSpectrum(Channel& channel, const Granule& granule, size_t end)
{
    const Constants& c = L_Constants();
    int values[576];
    memset(values, 0, sizeof(values));
    int at = 0;
    int big = std::min(granule.bigValues * 2, 576);
    while (at < big && m_bitAt < end) {
        const Table& table = kTables[granule.tables[at < granule.region1Start ? 0 : at < granule.region2Start ? 1 : 2]];
        if (table.tree == nullptr) {
            at += 2;
            continue;
        }
        int leaf = Leaf(table.tree);
        int pair[2] = {leaf >> 4, leaf & 15};
        for (int& value : pair) {
            if (value == 15 && table.extraBits != 0)
                value += static_cast<int>(Bits(table.extraBits));
            if (value != 0 && Bits(1) != 0)
                value = -value;
            values[at++] = value;
        }
    }
    while (at <= 572 && m_bitAt < end) {
        int leaf = Leaf(granule.count1Table != 0 ? kTreeB : kTreeA);
        int four[4];
        for (int i = 0; i < 4; i++) {
            four[i] = leaf >> (3 - i) & 1;
            if (four[i] != 0 && Bits(1) != 0)
                four[i] = -1;
        }
        // the last one may run past the end, when it was never there
        if (m_bitAt > end)
            break;
        for (int i = 0; i < 4; i++)
            values[at++] = four[i];
    }
    m_bitAt = end;

    auto scale = [&](int value, int exponent) {
        float size = c.power43[std::min(std::abs(value), 8206)] * c.gain[std::clamp(exponent + 400, 0, 511)];
        return value < 0 ? -size : size;
    };
    int shift = granule.scalefacScale != 0 ? 4 : 2; // in quarters of a power of two
    int gain = granule.globalGain - 210;
    int i = 0;
    int longEnd = granule.blockType != 2 ? 576 : granule.mixed ? 36 : 0;
    for (int band = 0; i < longEnd; band++) {
        int factor = channel.longFactors[band] + (granule.preflag ? kPretab[band] : 0);
        for (; i < kLongBands[band + 1] && i < longEnd; i++)
            channel.spectrum[i] = values[i] != 0 ? scale(values[i], gain - shift * factor) : 0.0f;
    }
    // short blocks come window by window in each band; they are kept value by value
    for (int band = longEnd != 0 ? 3 : 0; i < 576; band++) {
        int start = kShortBands[band];
        int width = kShortBands[band + 1] - start;
        for (int w = 0; w < 3; w++) {
            int exponent = gain - 8 * granule.subblockGain[w] - shift * channel.shortFactors[band][w];
            for (int k = 0; k < width; k++, i++)
                channel.spectrum[start * 3 + k * 3 + w] = values[i] != 0 ? scale(values[i], exponent) : 0.0f;
        }
    }
}

// one granule's spectrum to 576 samples.
void Decoder::Synthesize(Channel& channel, const Granule& granule, float* out)
{
    const Constants& c = L_Constants();
    float* x = channel.spectrum;
    int aliasEnd = granule.blockType != 2 ? 32 : granule.mixed ? 2 : 1;
    for (int band = 1; band < aliasEnd; band++) {
        for (int i = 0; i < 8; i++) {
            float below = x[18 * band - 1 - i];
            float above = x[18 * band + i];
            x[18 * band - 1 - i] = below * c.aliasSelf[i] - above * c.aliasOther[i];
            x[18 * band + i] = above * c.aliasSelf[i] + below * c.aliasOther[i];
        }
    }
    float bands[18][32];
    for (int band = 0; band < 32; band++) {
        const float* in = x + 18 * band;
        float block[36];
        int type = granule.mixed && band < 2 ? 0 : granule.blockType;
        if (type == 2) {
            for (int i = 0; i < 36; i++)
                block[i] = 0.0f;
            for (int w = 0; w < 3; w++) {
                for (int i = 0; i < 12; i++) {
                    float sum = 0.0f;
                    for (int k = 0; k < 6; k++)
                        sum += in[w + 3 * k] * c.shortCos[i][k];
                    block[6 + 6 * w + i] += sum * c.window[2][i];
                }
            }
        } else {
            // the transform's two halves are each half the work: 0-17 is odd about its middle, 18-35 even
            for (int i = 0; i < 9; i++) {
                float first = 0.0f, second = 0.0f;
                for (int k = 0; k < 18; k++) {
                    first += in[k] * c.longCos[i][k];
                    second += in[k] * c.longCos[18 + i][k];
                }
                block[i] = first * c.window[type][i];
                block[17 - i] = -first * c.window[type][17 - i];
                block[18 + i] = second * c.window[type][18 + i];
                block[35 - i] = second * c.window[type][35 - i];
            }
        }
        float* overlap = channel.overlap + 18 * band;
        for (int i = 0; i < 18; i++) {
            float sample = block[i] + overlap[i];
            overlap[i] = block[18 + i];
            bands[i][band] = (band & i & 1) != 0 ? -sample : sample;
        }
    }
    for (int i = 0; i < 18; i++)
        L_Polyphase(c, channel.v, channel.vOffset, bands[i], out + 32 * i);
}

void Decoder::DecodeFrame(const Header& header)
{
    const uint8_t* p = m_data + m_at;
    size_t sideSize = header.channels == 1 ? 17 : 32;
    size_t dataAt = 4 + (header.crc ? 2 : 0) + sideSize;
    memset(m_pcm, 0, sizeof(m_pcm));
    if (header.size < dataAt || header.channels != m_channels)
        return;
    m_bits = p + dataAt - sideSize;
    m_bitAt = 0;
    m_bitEnd = sideSize * 8;
    size_t back = Bits(9);
    Bits(m_channels == 1 ? 5 : 3);
    bool share[2][4];
    for (int ch = 0; ch < m_channels; ch++) {
        for (bool& s : share[ch])
            s = Bits(1) != 0;
    }
    Granule granules[2][2] = {};
    for (int g = 0; g < 2; g++) {
        for (int ch = 0; ch < m_channels; ch++) {
            Granule& granule = granules[g][ch];
            granule.part23Length = static_cast<int>(Bits(12));
            granule.bigValues = static_cast<int>(Bits(9));
            granule.globalGain = static_cast<int>(Bits(8));
            granule.scalefacCompress = static_cast<int>(Bits(4));
            if (Bits(1) != 0) {
                granule.blockType = static_cast<int>(Bits(2));
                granule.mixed = Bits(1) != 0;
                granule.tables[0] = static_cast<int>(Bits(5));
                granule.tables[1] = static_cast<int>(Bits(5));
                for (int& gain : granule.subblockGain)
                    gain = static_cast<int>(Bits(3));
                granule.region1Start = 36;
                granule.region2Start = 576;
            } else {
                for (int& table : granule.tables)
                    table = static_cast<int>(Bits(5));
                int region0 = static_cast<int>(Bits(4));
                int region1 = static_cast<int>(Bits(3));
                granule.region1Start = kLongBands[std::min(region0 + 1, 22)];
                granule.region2Start = kLongBands[std::min(region0 + region1 + 2, 22)];
            }
            granule.preflag = Bits(1) != 0;
            granule.scalefacScale = static_cast<int>(Bits(1));
            granule.count1Table = static_cast<int>(Bits(1));
        }
    }
    // the frame's data starts back bytes before it, in what earlier frames left over
    size_t kept = m_reservoir.size();
    m_reservoir.insert(m_reservoir.end(), p + dataAt, p + header.size);
    bool whole = back <= kept;
    if (whole) {
        m_bits = m_reservoir.data() + (kept - back);
        m_bitAt = 0;
        m_bitEnd = (m_reservoir.size() - (kept - back)) * 8;
        for (int g = 0; g < 2; g++) {
            for (int ch = 0; ch < m_channels; ch++) {
                const Granule& granule = granules[g][ch];
                size_t end = std::min(m_bitAt + static_cast<size_t>(granule.part23Length), m_bitEnd);
                ReadFactors(m_state[ch], granule, g, share[ch]);
                ReadSpectrum(m_state[ch], granule, end);
            }
            if (header.midSide && m_channels == 2) {
                for (int i = 0; i < 576; i++) {
                    float mid = m_state[0].spectrum[i];
                    float side = m_state[1].spectrum[i];
                    m_state[0].spectrum[i] = (mid + side) * 0.70710678f;
                    m_state[1].spectrum[i] = (mid - side) * 0.70710678f;
                }
            }
            for (int ch = 0; ch < m_channels; ch++)
                Synthesize(m_state[ch], granules[g][ch], m_pcm[ch] + 576 * g);
        }
    }
    if (m_reservoir.size() > 511)
        m_reservoir.erase(m_reservoir.begin(), m_reservoir.end() - 511);
}

}
