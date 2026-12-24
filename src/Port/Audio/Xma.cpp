// port: xma2 decoder. adapted from ffmpeg's libavcodec/wmaprodec.c and wma.c (n7.1): copyright (c) 2007
// baptiste coudurier, benjamin larsson, ulion, (c) 2008-2009 sascha sommer and the ffmpeg authors.
// this file is free software under the GNU Lesser General Public License version 2.1 or later.
#include "Xma.h"

#include "WmaProTables.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace port {

namespace {

using namespace wmapro;

constexpr int MaxChannels = 2;
constexpr int MaxSubframes = 32;
constexpr int MaxBands = 29;
constexpr int BlockMinBits = 6;
constexpr int BlockMaxBits = 9;
constexpr int BlockSizes = BlockMaxBits - BlockMinBits + 1;
constexpr int FrameSamples = 1 << BlockMaxBits;
// xma2 always codes with these wma pro features: length prefix, drc, up to 4 subframes
constexpr uint32_t DecodeFlags = 0x10d6;
constexpr int BitsPerSample = 16;
// a frame length is 15 bits, so a frame is at most 4 KB
constexpr int FrameLengthBits = 15;
constexpr int MaxFrameBytes = (1 << FrameLengthBits) / 8 + 8;

int Log2(uint32_t value)
{
    int result = 0;
    while (value >>= 1)
        result++;
    return result;
}

// msb first reader over a buffer. reads past the end give zero bits.
class BitReader {
public:
    BitReader(const uint8_t* data, int bits) : Data(data), Bits(bits), Bytes((bits + 7) >> 3) {}

    uint32_t Peek(int count) const
    {
        if (count == 0)
            return 0;
        uint64_t window = 0;
        int byte = Pos >> 3;
        if (byte + 5 <= Bytes) {
            const uint8_t* at = Data + byte;
            window = uint64_t(at[0]) << 32 | uint64_t(at[1]) << 24 | uint64_t(at[2]) << 16 | uint64_t(at[3]) << 8 | at[4];
        } else {
            for (int i = 0; i < 5; i++) {
                int index = byte + i;
                window = (window << 8) | (index < Bytes ? Data[index] : 0);
            }
        }
        int shift = 40 - (Pos & 7) - count;
        return static_cast<uint32_t>((window >> shift) & ((1ull << count) - 1));
    }
    uint32_t Read(int count)
    {
        uint32_t value = Peek(count);
        Pos += count;
        return value;
    }
    bool Read1() { return Read(1) != 0; }
    int32_t ReadSigned(int count)
    {
        uint32_t value = Read(count);
        uint32_t sign = 1u << (count - 1);
        return static_cast<int32_t>((value ^ sign) - sign);
    }
    void Skip(int count) { Pos += count; }
    int Count() const { return Pos; }
    int Left() const { return Bits - Pos; }

private:
    const uint8_t* Data;
    int Bits;
    int Bytes;
    int Pos = 0;
};

// a prefix code given as code lengths in code order, the way ffmpeg builds its tables "from lengths".
class Vlc {
public:
    template <class Length, class Symbol>
    void Build(int count, const Length* lengths, int lengthStride, const Symbol* symbols, int symbolStride, int offset)
    {
        uint64_t code = 0;
        for (int i = 0; i < count; i++) {
            int length = lengths[i * lengthStride];
            if (length <= 0)
                continue;
            Codes.push_back({static_cast<uint32_t>(code), static_cast<uint8_t>(length),
                             static_cast<int16_t>(symbols[i * symbolStride] + offset)});
            code += 1ull << (32 - length);
        }
        std::sort(Codes.begin(), Codes.end(), [](const Code& a, const Code& b) { return a.Bits < b.Bits; });
        // the codes of up to LookupBits bits fill a table indexed by the next bits; the rest search the sorted list
        Lookup.assign(1u << LookupBits, {0, 0});
        for (const Code& entry : Codes) {
            if (entry.Length > LookupBits)
                continue;
            const uint32_t first = entry.Bits >> (32 - LookupBits), count = 1u << (LookupBits - entry.Length);
            for (uint32_t i = 0; i < count; i++)
                Lookup[first + i] = {entry.Symbol, entry.Length};
        }
    }

    // returns Invalid for a bit pattern that isn't in the code
    int Decode(BitReader& reader) const
    {
        uint32_t peek = reader.Peek(32);
        const Short& hit = Lookup[peek >> (32 - LookupBits)];
        if (hit.Length != 0) {
            reader.Skip(hit.Length);
            return hit.Symbol;
        }
        auto it = std::upper_bound(Codes.begin(), Codes.end(), peek,
                                   [](uint32_t value, const Code& code) { return value < code.Bits; });
        if (it == Codes.begin())
            return Invalid;
        --it;
        uint32_t mask = it->Length == 32 ? 0xffffffff : ~(0xffffffffu >> it->Length);
        if ((peek & mask) != it->Bits)
            return Invalid;
        reader.Skip(it->Length);
        return it->Symbol;
    }

    static constexpr int Invalid = -0x8000;

private:
    struct Code {
        uint32_t Bits;
        uint8_t Length;
        int16_t Symbol;
    };
    struct Short {
        int16_t Symbol;
        uint8_t Length;  // 0 when no code this short begins with these bits
    };
    static constexpr int LookupBits = 10;
    std::vector<Code> Codes;
    std::vector<Short> Lookup;
};

// the inverse mdct, returning only the middle half of the output like ffmpeg's imdct_half. it is the dct-iv of
// the input, reversed and negated, done with a complex fft of a quarter the window size.
class Imdct {
public:
    explicit Imdct(int size) : Size(size), Half(size / 2), Twiddle(size / 2), Rotation(size / 2)
    {
        // matches ffmpeg's 1 / (1 << (BlockMinBits + i - 1)) / (1 << (bits_per_sample - 1))
        Scale = 2.0f / size / (1 << (BitsPerSample - 1));
        Post = std::polar(1.0, M_PI * 0.25 / size);
        for (int n = 0; n < Half; n++) {
            Rotation[n] = std::polar(1.0, -M_PI * (n + 0.25) / size);
            Twiddle[n] = std::polar(1.0, -2.0 * M_PI * n / Half);
        }
        for (int n = 0; n < Half; n++) {
            int reversed = 0;
            for (int bit = 1, r = Half >> 1; bit < Half; bit <<= 1, r >>= 1)
                if (n & bit)
                    reversed |= r;
            Reverse.push_back(reversed);
        }
        // the float tables: the post rotation takes the constant turn and the scale with it
        for (int n = 0; n < Half; n++) {
            const std::complex<double> post = Rotation[n] * Post * static_cast<double>(Scale);
            FloatTables.insert(FloatTables.end(), {static_cast<float>(Rotation[n].real()), static_cast<float>(Rotation[n].imag()),
                                                   static_cast<float>(Twiddle[n].real()), static_cast<float>(Twiddle[n].imag()),
                                                   static_cast<float>(post.real()), static_cast<float>(post.imag())});
        }
    }

    // the same in single precision with split real and imaginary parts for hosts that are slow at double. the output
    // differs from the double one in the last bits of a float, far below what 16 bit output keeps
    void TransformFloat(const float* in, float* out) const
    {
        float re[FrameSamples / 2], im[FrameSamples / 2];
        const float* table = FloatTables.data();
        for (int n = 0; n < Half; n++) {
            const float a = in[2 * n], b = in[Size - 1 - 2 * n], c = table[n * 6], d = table[n * 6 + 1];
            re[Reverse[n]] = a * c - b * d;
            im[Reverse[n]] = a * d + b * c;
        }
        for (int length = 2; length <= Half; length <<= 1) {
            const int step = Half / length, half = length / 2;
            for (int start = 0; start < Half; start += length) {
                float* er = re + start;
                float* ei = im + start;
                for (int k = 0; k < half; k++) {
                    const float c = table[k * step * 6 + 2], d = table[k * step * 6 + 3];
                    const float orr = er[k + half] * c - ei[k + half] * d, oi = er[k + half] * d + ei[k + half] * c;
                    const float xr = er[k], xi = ei[k];
                    er[k] = xr + orr;
                    ei[k] = xi + oi;
                    er[k + half] = xr - orr;
                    ei[k + half] = xi - oi;
                }
            }
        }
        for (int k = 0; k < Half; k++) {
            const float c = table[k * 6 + 4], d = table[k * 6 + 5];
            out[Size - 1 - 2 * k] = -(re[k] * c - im[k] * d);
            out[2 * k] = re[k] * d + im[k] * c;
        }
    }

    void Transform(const float* in, float* out) const
    {
        std::complex<double> Work[FrameSamples / 2];
        for (int n = 0; n < Half; n++)
            Work[Reverse[n]] = std::complex<double>(in[2 * n], in[Size - 1 - 2 * n]) * Rotation[n];
        for (int length = 2; length <= Half; length <<= 1) {
            int step = Half / length;
            for (int start = 0; start < Half; start += length) {
                for (int k = 0; k < length / 2; k++) {
                    std::complex<double> odd = Work[start + k + length / 2] * Twiddle[k * step];
                    std::complex<double> even = Work[start + k];
                    Work[start + k] = even + odd;
                    Work[start + k + length / 2] = even - odd;
                }
            }
        }
        for (int k = 0; k < Half; k++) {
            std::complex<double> value = Work[k] * Rotation[k] * Post;
            // dct-iv: c[2k] = re, c[size-1-2k] = -im. the output is -c reversed.
            out[Size - 1 - 2 * k] = static_cast<float>(-value.real() * Scale);
            out[2 * k] = static_cast<float>(value.imag() * Scale);
        }
    }

private:
    int Size;
    int Half;
    float Scale;
    std::vector<std::complex<double>> Twiddle;
    std::vector<std::complex<double>> Rotation;
    std::complex<double> Post;  // the same for every output pair
    std::vector<float> FloatTables;  // per n: rotation, twiddle, post rotation with the scale (re, im each)
    std::vector<int> Reverse;
};

struct Tables {
    Vlc ScaleFactor;
    Vlc ScaleFactorRunLevel;
    Vlc Coefficient[2];
    Vlc Vector4;
    Vlc Vector2;
    Vlc Vector1;
    // sine windows and transforms of 2^BlockMinBits .. 2^BlockMaxBits samples
    std::vector<float> Windows[BlockSizes];
    std::vector<Imdct> Transforms;
    // 10^(e/20) for the integer exponents of the band gains, made by the same double pow
    static constexpr int GainLow = -2048, GainCount = 4096;
    std::vector<float> Gains;
    // dev switch: EDAY_NO_XMA_FLOAT_IMDCT keeps the double precision transform
    bool FloatImdct = std::getenv("EDAY_NO_XMA_FLOAT_IMDCT") == nullptr;

    float Gain(int exponent) const
    {
        const unsigned index = static_cast<unsigned>(exponent - GainLow);
        return index < static_cast<unsigned>(GainCount) ? Gains[index] : static_cast<float>(std::pow(10.0, exponent / 20.0));
    }

    Tables()
    {
        ScaleFactor.Build(HUFF_SCALE_SIZE, &scale_table[0][1], 2, &scale_table[0][0], 2, -60);
        ScaleFactorRunLevel.Build(HUFF_SCALE_RL_SIZE, &scale_rl_table[0][1], 2, &scale_rl_table[0][0], 2, 0);
        Coefficient[0].Build(HUFF_COEF0_SIZE, coef0_lens, 1, coef0_syms, 1, 0);
        Coefficient[1].Build(HUFF_COEF1_SIZE, &coef1_table[0][1], 2, &coef1_table[0][0], 2, 0);
        Vector4.Build(HUFF_VEC4_SIZE, vec4_lens, 1, vec4_syms, 1, -1);
        Vector2.Build(HUFF_VEC2_SIZE, &vec2_table[0][1], 2, &vec2_table[0][0], 2, -1);
        Vector1.Build(HUFF_VEC1_SIZE, &vec1_table[0][1], 2, &vec1_table[0][0], 2, 0);
        for (int i = 0; i < BlockSizes; i++) {
            int size = 1 << (BlockMinBits + i);
            Windows[i].resize(size);
            for (int j = 0; j < size; j++)
                Windows[i][j] = std::sin((j + 0.5) * (M_PI / (2.0 * size)));
            Transforms.emplace_back(size);
        }
        Gains.resize(GainCount);
        for (int i = 0; i < GainCount; i++)
            Gains[i] = static_cast<float>(std::pow(10.0, (i + GainLow) / 20.0));
    }
};

const Tables& GetTables()
{
    static const Tables tables;
    return tables;
}

struct Channel {
    int16_t PrevBlockLength;
    bool TransmitCoefficients;
    uint8_t NumSubframes;
    uint16_t SubframeLength[MaxSubframes];
    uint16_t SubframeOffset[MaxSubframes];
    uint8_t CurrentSubframe;
    uint16_t DecodedSamples;
    bool Grouped;
    int QuantStep;
    bool ReuseScaleFactors;
    int8_t ScaleFactorStep;
    int MaxScaleFactor;
    int SavedScaleFactors[2][MaxBands];
    int8_t ScaleFactorIndex;
    int* ScaleFactors;
    uint8_t TableIndex;
    float* Coefficients;
    uint16_t NumVectorCoefficients;
    float Out[FrameSamples + FrameSamples / 2];
};

struct ChannelGroup {
    uint8_t NumChannels;
    bool Transform;
    int8_t TransformBand[MaxBands];
    float Matrix[MaxChannels * MaxChannels];
    float* Data[MaxChannels];
};

}

struct XmaDecoder::State {
    const Tables& T = GetTables();
    int NumChannels;
    int SampleRate;

    // fixed per stream
    int MaxNumSubframes;
    int SubframeLengthBits;
    bool MaxSubframeLengthBit;
    int MinSamplesPerSubframe;
    int8_t NumScaleFactorBands[BlockSizes];
    int16_t BandOffsets[BlockSizes][MaxBands];
    int8_t ScaleFactorOffsets[BlockSizes][BlockSizes][MaxBands];

    // bit reservoir for a frame that runs across packets
    uint8_t FrameData[MaxFrameBytes];
    int SavedBits;
    bool Lost;
    bool SkipFrame;
    bool StartTrimmed;

    // frame decode
    int SubframeLength;
    int ChannelsForSubframe;
    int8_t ChannelIndexes[MaxChannels];
    int8_t NumBands;
    bool TransmitNumVectorCoefficients;
    int16_t* CurrentBandOffsets;
    uint8_t TableIndex;
    int8_t EscapeLength;
    bool ParsedAllSubframes;
    uint8_t NumGroups;
    ChannelGroup Groups[MaxChannels];
    Channel Channels[MaxChannels];
    float Temp[FrameSamples];

    State(int channels, int rate);
    void Reset();
    int DecodeSubframeLength(BitReader& reader, int offset);
    bool DecodeTileHeader(BitReader& reader);
    bool DecodeChannelTransform(BitReader& reader);
    bool DecodeCoefficients(BitReader& reader, int channel);
    bool RunLevelDecode(BitReader& reader, const Vlc& vlc, const float* levels, const uint16_t* runs, float* out,
                        int offset, int count);
    bool DecodeScaleFactors(BitReader& reader);
    void InverseChannelTransform();
    void Window();
    bool DecodeSubframe(BitReader& reader, int frameBits);
    bool DecodeFrame(const uint8_t* data, int bits, std::vector<float>& out);
    void Emit(std::vector<float>& out, const float* const* channels, int count);
    // after a copy: moves the pointers that pointed into the source state over to this one
    void Rebase(const State& from);
};

void XmaDecoder::State::Rebase(const State& from)
{
    auto move = [&](auto* pointer) {
        using T = std::remove_pointer_t<decltype(pointer)>;
        if (!pointer)
            return pointer;
        auto offset = reinterpret_cast<const uint8_t*>(pointer) - reinterpret_cast<const uint8_t*>(&from);
        if (offset < 0 || offset >= static_cast<std::ptrdiff_t>(sizeof(State)))
            return pointer;
        return reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(this) + offset);
    };
    for (Channel& channel : Channels) {
        channel.ScaleFactors = move(channel.ScaleFactors);
        channel.Coefficients = move(channel.Coefficients);
    }
    for (ChannelGroup& group : Groups)
        for (float*& data : group.Data)
            data = move(data);
    CurrentBandOffsets = move(CurrentBandOffsets);
}

XmaDecoder::State::State(int channels, int rate) : NumChannels(channels)
{
    // xma only runs at these rates. the wave banks store rates a few hz off.
    if (rate > 44100)
        SampleRate = 48000;
    else if (rate > 32000)
        SampleRate = 44100;
    else if (rate > 24000)
        SampleRate = 32000;
    else
        SampleRate = 24000;

    int log2MaxSubframes = (DecodeFlags & 0x38) >> 3;
    MaxNumSubframes = 1 << log2MaxSubframes;
    MaxSubframeLengthBit = MaxNumSubframes == 16 || MaxNumSubframes == 4;
    SubframeLengthBits = Log2(log2MaxSubframes) + 1;
    int blockSizes = log2MaxSubframes + 1;
    MinSamplesPerSubframe = FrameSamples / MaxNumSubframes;

    std::memset(NumScaleFactorBands, 0, sizeof(NumScaleFactorBands));
    std::memset(BandOffsets, 0, sizeof(BandOffsets));
    std::memset(ScaleFactorOffsets, 0, sizeof(ScaleFactorOffsets));
    for (int i = 0; i < blockSizes; i++) {
        int length = FrameSamples >> i;
        int band = 1;
        BandOffsets[i][0] = 0;
        for (int x = 0; x < MaxBands - 1 && BandOffsets[i][band - 1] < length; x++) {
            int offset = (length * 2 * critical_freq[x]) / SampleRate + 2;
            offset &= ~3;
            if (offset > BandOffsets[i][band - 1])
                BandOffsets[i][band++] = offset;
            if (offset >= length)
                break;
        }
        BandOffsets[i][band - 1] = length;
        NumScaleFactorBands[i] = band - 1;
    }
    // scale factors carry over between block sizes through this resampling matrix
    for (int i = 0; i < blockSizes; i++) {
        for (int b = 0; b < NumScaleFactorBands[i]; b++) {
            int offset = ((BandOffsets[i][b] + BandOffsets[i][b + 1] - 1) << i) >> 1;
            for (int x = 0; x < blockSizes; x++) {
                int v = 0;
                while (v < MaxBands - 1 && (BandOffsets[x][v + 1] << x) < offset)
                    v++;
                ScaleFactorOffsets[i][x][b] = v;
            }
        }
    }
    Reset();
}

void XmaDecoder::State::Reset()
{
    std::memset(Channels, 0, sizeof(Channels));
    for (int c = 0; c < NumChannels; c++)
        Channels[c].PrevBlockLength = FrameSamples;
    SavedBits = 0;
    Lost = true;
    SkipFrame = true;
    StartTrimmed = false;
}

int XmaDecoder::State::DecodeSubframeLength(BitReader& reader, int offset)
{
    if (offset == FrameSamples - MinSamplesPerSubframe)
        return MinSamplesPerSubframe;
    if (reader.Left() < 1)
        return -1;
    int shift = 0;
    if (MaxSubframeLengthBit) {
        if (reader.Read1())
            shift = 1 + reader.Read(SubframeLengthBits - 1);
    } else {
        shift = reader.Read(SubframeLengthBits);
    }
    int length = FrameSamples >> shift;
    if (length < MinSamplesPerSubframe || length > FrameSamples)
        return -1;
    return length;
}

// how the frame is split into subframes for each channel
bool XmaDecoder::State::DecodeTileHeader(BitReader& reader)
{
    uint16_t numSamples[MaxChannels] = {};
    bool containsSubframe[MaxChannels];
    int channelsForSubframe = NumChannels;
    int minChannelLength = 0;

    for (int c = 0; c < NumChannels; c++)
        Channels[c].NumSubframes = 0;
    bool fixedLayout = MaxNumSubframes == 1 || reader.Read1();

    do {
        for (int c = 0; c < NumChannels; c++) {
            if (numSamples[c] == minChannelLength) {
                if (fixedLayout || channelsForSubframe == 1 ||
                    minChannelLength == FrameSamples - MinSamplesPerSubframe)
                    containsSubframe[c] = true;
                else
                    containsSubframe[c] = reader.Read1();
            } else {
                containsSubframe[c] = false;
            }
        }
        int length = DecodeSubframeLength(reader, minChannelLength);
        if (length <= 0)
            return false;
        minChannelLength += length;
        for (int c = 0; c < NumChannels; c++) {
            Channel& channel = Channels[c];
            if (containsSubframe[c]) {
                if (channel.NumSubframes >= MaxSubframes)
                    return false;
                channel.SubframeLength[channel.NumSubframes++] = length;
                numSamples[c] += length;
                if (numSamples[c] > FrameSamples)
                    return false;
            } else if (numSamples[c] <= minChannelLength) {
                if (numSamples[c] < minChannelLength) {
                    channelsForSubframe = 0;
                    minChannelLength = numSamples[c];
                }
                channelsForSubframe++;
            }
        }
    } while (minChannelLength < FrameSamples);

    for (int c = 0; c < NumChannels; c++) {
        int offset = 0;
        for (int i = 0; i < Channels[c].NumSubframes; i++) {
            Channels[c].SubframeOffset[i] = offset;
            offset += Channels[c].SubframeLength[i];
        }
    }
    return true;
}

// stereo streams can code mid/side; a stream never has more than two channels
bool XmaDecoder::State::DecodeChannelTransform(BitReader& reader)
{
    NumGroups = 0;
    if (NumChannels <= 1)
        return true;
    int remaining = ChannelsForSubframe;
    if (reader.Read1())
        return false;
    for (NumGroups = 0; remaining && NumGroups < ChannelsForSubframe; NumGroups++) {
        ChannelGroup& group = Groups[NumGroups];
        float** data = group.Data;
        group.NumChannels = remaining;
        group.Transform = false;
        for (int i = 0; i < ChannelsForSubframe; i++) {
            Channel& channel = Channels[ChannelIndexes[i]];
            if (!channel.Grouped)
                *data++ = channel.Coefficients;
            channel.Grouped = true;
        }
        if (group.NumChannels == 2) {
            if (reader.Read1()) {
                if (reader.Read1())
                    return false;
            } else {
                group.Transform = true;
                group.Matrix[0] = 1.0f;
                group.Matrix[1] = -1.0f;
                group.Matrix[2] = 1.0f;
                group.Matrix[3] = 1.0f;
            }
        }
        if (group.Transform) {
            if (!reader.Read1()) {
                for (int i = 0; i < NumBands; i++)
                    group.TransformBand[i] = reader.Read1();
            } else {
                std::memset(group.TransformBand, 1, NumBands);
            }
        }
        remaining -= group.NumChannels;
    }
    return true;
}

static uint32_t ReadLargeValue(BitReader& reader)
{
    int bits = 8;
    if (reader.Read1()) {
        bits += 8;
        if (reader.Read1()) {
            bits += 8;
            if (reader.Read1())
                bits += 7;
        }
    }
    return reader.Read(bits);
}

bool XmaDecoder::State::RunLevelDecode(BitReader& reader, const Vlc& vlc, const float* levels, const uint16_t* runs,
                                       float* out, int offset, int count)
{
    const uint32_t mask = count - 1;
    for (; offset < count; offset++) {
        int code = vlc.Decode(reader);
        if (code == Vlc::Invalid)
            return false;
        if (code > 1) {
            offset += runs[code];
            float level = levels[code];
            out[offset & mask] = reader.Read1() ? level : -level;
        } else if (code == 1) {
            // end of block
            break;
        } else {
            int level = static_cast<int>(ReadLargeValue(reader));
            if (reader.Read1()) {
                if (reader.Read1()) {
                    if (reader.Read1())
                        return false;
                    offset += reader.Read(EscapeLength) + 4;
                } else {
                    offset += reader.Read(2) + 1;
                }
            }
            out[offset & mask] = static_cast<float>(reader.Read1() ? level : -level);
        }
    }
    return offset <= count;
}

bool XmaDecoder::State::DecodeCoefficients(BitReader& reader, int c)
{
    Channel& channel = Channels[c];
    bool runLevelMode = false;
    int current = 0;
    int zeros = 0;

    int table = reader.Read1();
    const Vlc& vlc = T.Coefficient[table];
    const uint16_t* runs = table ? coef1_run : coef0_run;
    const float* levels = table ? coef1_level : coef0_level;

    while ((TransmitNumVectorCoefficients || !runLevelMode) && current + 3 < channel.NumVectorCoefficients) {
        uint32_t values[4];
        int index = T.Vector4.Decode(reader);
        if (index == Vlc::Invalid)
            return false;
        if (index < 0) {
            for (int i = 0; i < 4; i += 2) {
                int pair = T.Vector2.Decode(reader);
                if (pair == Vlc::Invalid)
                    return false;
                if (pair < 0) {
                    for (int j = 0; j < 2; j++) {
                        int v = T.Vector1.Decode(reader);
                        if (v == Vlc::Invalid)
                            return false;
                        uint32_t value = v;
                        if (value == HUFF_VEC1_SIZE - 1)
                            value += ReadLargeValue(reader);
                        values[i + j] = value;
                    }
                } else {
                    values[i] = pair >> 4;
                    values[i + 1] = pair & 0xf;
                }
            }
        } else {
            values[0] = index >> 12;
            values[1] = (index >> 8) & 0xf;
            values[2] = (index >> 4) & 0xf;
            values[3] = index & 0xf;
        }
        for (int i = 0; i < 4; i++) {
            if (values[i]) {
                float value = static_cast<float>(values[i]);
                channel.Coefficients[current] = reader.Read1() ? value : -value;
                zeros = 0;
            } else {
                channel.Coefficients[current] = 0.0f;
                // switch to run level coding after subframe_len / 256 zeros in a row
                runLevelMode |= ++zeros > SubframeLength >> 8;
            }
            current++;
        }
    }

    if (current < SubframeLength) {
        std::memset(&channel.Coefficients[current], 0, sizeof(float) * (SubframeLength - current));
        if (!RunLevelDecode(reader, vlc, levels, runs, channel.Coefficients, current, SubframeLength))
            return false;
    }
    return true;
}

bool XmaDecoder::State::DecodeScaleFactors(BitReader& reader)
{
    for (int i = 0; i < ChannelsForSubframe; i++) {
        Channel& channel = Channels[ChannelIndexes[i]];
        channel.ScaleFactors = channel.SavedScaleFactors[!channel.ScaleFactorIndex];
        int* end = channel.ScaleFactors + NumBands;

        // resample the last transmitted factors to this block size
        if (channel.ReuseScaleFactors) {
            const int8_t* offsets = ScaleFactorOffsets[TableIndex][channel.TableIndex];
            for (int b = 0; b < NumBands; b++)
                channel.ScaleFactors[b] = channel.SavedScaleFactors[channel.ScaleFactorIndex][offsets[b]];
        }

        if (!channel.CurrentSubframe || reader.Read1()) {
            if (!channel.ReuseScaleFactors) {
                channel.ScaleFactorStep = reader.Read(2) + 1;
                int value = 45 / channel.ScaleFactorStep;
                for (int* sf = channel.ScaleFactors; sf < end; sf++) {
                    int delta = T.ScaleFactor.Decode(reader);
                    if (delta == Vlc::Invalid)
                        return false;
                    value += delta;
                    *sf = value;
                }
            } else {
                for (int b = 0; b < NumBands; b++) {
                    int index = T.ScaleFactorRunLevel.Decode(reader);
                    if (index == Vlc::Invalid)
                        return false;
                    int skip;
                    int value;
                    bool negative;
                    if (!index) {
                        uint32_t code = reader.Read(14);
                        value = code >> 6;
                        negative = !(code & 1);
                        skip = (code & 0x3f) >> 1;
                    } else if (index == 1) {
                        break;
                    } else {
                        skip = scale_rl_run[index];
                        value = scale_rl_level[index];
                        negative = !reader.Read1();
                    }
                    b += skip;
                    if (b >= NumBands)
                        return false;
                    channel.ScaleFactors[b] += negative ? -value : value;
                }
            }
            channel.ScaleFactorIndex = !channel.ScaleFactorIndex;
            channel.TableIndex = TableIndex;
            channel.ReuseScaleFactors = true;
        }

        channel.MaxScaleFactor = channel.ScaleFactors[0];
        for (int* sf = channel.ScaleFactors + 1; sf < end; sf++)
            channel.MaxScaleFactor = std::max(channel.MaxScaleFactor, *sf);
    }
    return true;
}

void XmaDecoder::State::InverseChannelTransform()
{
    for (int i = 0; i < NumGroups; i++) {
        ChannelGroup& group = Groups[i];
        if (!group.Transform)
            continue;
        const int8_t* bandOn = group.TransformBand;
        for (int16_t* band = CurrentBandOffsets; band < CurrentBandOffsets + NumBands; band++) {
            int end = std::min<int>(band[1], SubframeLength);
            if (*bandOn++ == 1) {
                for (int y = band[0]; y < end; y++) {
                    float data[MaxChannels];
                    for (int ch = 0; ch < group.NumChannels; ch++)
                        data[ch] = group.Data[ch][y];
                    const float* matrix = group.Matrix;
                    for (int ch = 0; ch < group.NumChannels; ch++) {
                        float sum = 0.0f;
                        for (int k = 0; k < group.NumChannels; k++)
                            sum += data[k] * *matrix++;
                        group.Data[ch][y] = sum;
                    }
                }
            } else if (NumChannels == 2) {
                for (int y = band[0]; y < end; y++) {
                    group.Data[0][y] *= 181.0f / 128;
                    group.Data[1][y] *= 181.0f / 128;
                }
            }
        }
    }
}

// sine window and overlap add with the previous block
void XmaDecoder::State::Window()
{
    for (int i = 0; i < ChannelsForSubframe; i++) {
        Channel& channel = Channels[ChannelIndexes[i]];
        int length = channel.PrevBlockLength;
        float* start = channel.Coefficients - (length >> 1);
        if (SubframeLength < length) {
            start += (length - SubframeLength) >> 1;
            length = SubframeLength;
        }
        const float* window = T.Windows[Log2(length) - BlockMinBits].data();
        int half = length >> 1;
        float* src0 = start;
        float* src1 = start + half;
        for (int a = 0, b = length - 1; a < half; a++, b--) {
            float s0 = src0[a];
            float s1 = src1[half - 1 - a];
            float wa = window[a];
            float wb = window[b];
            start[a] = s0 * wb - s1 * wa;
            start[b] = s0 * wa + s1 * wb;
        }
        channel.PrevBlockLength = SubframeLength;
    }
}

bool XmaDecoder::State::DecodeSubframe(BitReader& reader, int frameBits)
{
    int offset = FrameSamples;
    int length = FrameSamples;
    int totalSamples = FrameSamples * NumChannels;
    bool transmitCoefficients = false;

    for (int i = 0; i < NumChannels; i++) {
        Channels[i].Grouped = false;
        if (offset > Channels[i].DecodedSamples) {
            offset = Channels[i].DecodedSamples;
            length = Channels[i].SubframeLength[Channels[i].CurrentSubframe];
        }
    }

    ChannelsForSubframe = 0;
    for (int i = 0; i < NumChannels; i++) {
        Channel& channel = Channels[i];
        int current = channel.CurrentSubframe;
        totalSamples -= channel.DecodedSamples;
        if (offset == channel.DecodedSamples && length == channel.SubframeLength[current]) {
            totalSamples -= channel.SubframeLength[current];
            channel.DecodedSamples += channel.SubframeLength[current];
            ChannelIndexes[ChannelsForSubframe++] = i;
        }
    }
    if (!totalSamples)
        ParsedAllSubframes = true;

    TableIndex = Log2(FrameSamples / length);
    NumBands = NumScaleFactorBands[TableIndex];
    CurrentBandOffsets = BandOffsets[TableIndex];

    offset += FrameSamples >> 1;
    for (int i = 0; i < ChannelsForSubframe; i++)
        Channels[ChannelIndexes[i]].Coefficients = &Channels[ChannelIndexes[i]].Out[offset];

    SubframeLength = length;
    EscapeLength = Log2(SubframeLength - 1) + 1;

    // extended header
    if (reader.Read1()) {
        int fillBits = reader.Read(2);
        if (!fillBits) {
            int bits = reader.Read(4);
            fillBits = reader.Read(bits) + 1;
        }
        if (reader.Count() + fillBits > frameBits)
            return false;
        reader.Skip(fillBits);
    }
    // reserved
    if (reader.Read1())
        return false;

    if (!DecodeChannelTransform(reader))
        return false;

    for (int i = 0; i < ChannelsForSubframe; i++) {
        Channel& channel = Channels[ChannelIndexes[i]];
        if ((channel.TransmitCoefficients = reader.Read1()))
            transmitCoefficients = true;
    }

    if (transmitCoefficients) {
        int quantStep = 90 * BitsPerSample >> 4;
        if ((TransmitNumVectorCoefficients = reader.Read1())) {
            int bits = Log2((SubframeLength + 3) / 4) + 1;
            for (int i = 0; i < ChannelsForSubframe; i++) {
                int count = reader.Read(bits) << 2;
                if (count > SubframeLength)
                    return false;
                Channels[ChannelIndexes[i]].NumVectorCoefficients = count;
            }
        } else {
            for (int i = 0; i < ChannelsForSubframe; i++)
                Channels[ChannelIndexes[i]].NumVectorCoefficients = SubframeLength;
        }

        int step = reader.ReadSigned(6);
        quantStep += step;
        if (step == -32 || step == 31) {
            bool negative = step == -32;
            int quant = 0;
            while (reader.Count() + 5 < frameBits && (step = reader.Read(5)) == 31)
                quant += 31;
            quantStep += negative ? -(quant + step) : quant + step;
        }

        if (ChannelsForSubframe == 1) {
            Channels[ChannelIndexes[0]].QuantStep = quantStep;
        } else {
            int modifierBits = reader.Read(3);
            for (int i = 0; i < ChannelsForSubframe; i++) {
                Channel& channel = Channels[ChannelIndexes[i]];
                channel.QuantStep = quantStep;
                if (reader.Read1()) {
                    if (modifierBits)
                        channel.QuantStep += reader.Read(modifierBits) + 1;
                    else
                        channel.QuantStep++;
                }
            }
        }

        if (!DecodeScaleFactors(reader))
            return false;
    }

    for (int i = 0; i < ChannelsForSubframe; i++) {
        Channel& channel = Channels[ChannelIndexes[i]];
        if (channel.TransmitCoefficients && reader.Count() < frameBits) {
            if (!DecodeCoefficients(reader, ChannelIndexes[i]))
                return false;
        } else {
            std::memset(channel.Coefficients, 0, sizeof(float) * length);
        }
    }

    if (transmitCoefficients) {
        const Imdct& transform = T.Transforms[Log2(length) - BlockMinBits];
        InverseChannelTransform();
        for (int i = 0; i < ChannelsForSubframe; i++) {
            Channel& channel = Channels[ChannelIndexes[i]];
            const int* sf = channel.ScaleFactors;
            for (int b = 0; b < NumBands; b++) {
                int end = std::min<int>(CurrentBandOffsets[b + 1], SubframeLength);
                int exponent = channel.QuantStep - (channel.MaxScaleFactor - *sf++) * channel.ScaleFactorStep;
                float quant = T.Gain(exponent);
                for (int k = CurrentBandOffsets[b]; k < end; k++)
                    Temp[k] = channel.Coefficients[k] * quant;
            }
            if (T.FloatImdct)
                transform.TransformFloat(Temp, channel.Coefficients);
            else
                transform.Transform(Temp, channel.Coefficients);
        }
    }

    Window();

    for (int i = 0; i < ChannelsForSubframe; i++) {
        Channel& channel = Channels[ChannelIndexes[i]];
        if (channel.CurrentSubframe >= channel.NumSubframes)
            return false;
        channel.CurrentSubframe++;
    }
    return true;
}

void XmaDecoder::State::Emit(std::vector<float>& out, const float* const* channels, int count)
{
    // the decoder's first 64 samples are encoder delay
    int start = 0;
    if (!StartTrimmed) {
        start = std::min(count, static_cast<int>(XmaDecoder::Delay));
        StartTrimmed = true;
    }
    size_t at = out.size();
    out.resize(at + static_cast<size_t>(count - start) * NumChannels);
    for (int i = start; i < count; i++)
        for (int c = 0; c < NumChannels; c++)
            out[at++] = std::clamp(channels[c][i], -1.0f, 1.0f);
}

// one length prefixed frame. returns false on a bitstream error.
bool XmaDecoder::State::DecodeFrame(const uint8_t* data, int bits, std::vector<float>& out)
{
    BitReader reader(data, bits);
    int length = reader.Read(FrameLengthBits);

    if (!DecodeTileHeader(reader))
        return false;

    // post processing transform
    if (NumChannels > 1 && reader.Read1()) {
        if (reader.Read1())
            reader.Skip(4 * NumChannels * NumChannels);
    }
    // dynamic range compression gain, unused
    reader.Skip(8);
    // trim start and end
    if (reader.Read1()) {
        if (reader.Read1())
            reader.Skip(Log2(FrameSamples * 2));
        if (reader.Read1())
            reader.Skip(Log2(FrameSamples * 2));
    }

    ParsedAllSubframes = false;
    for (int c = 0; c < NumChannels; c++) {
        Channels[c].DecodedSamples = 0;
        Channels[c].CurrentSubframe = 0;
        Channels[c].ReuseScaleFactors = false;
    }
    while (!ParsedAllSubframes) {
        if (!DecodeSubframe(reader, bits))
            return false;
    }

    if (SkipFrame) {
        SkipFrame = false;
    } else {
        const float* channels[MaxChannels] = {Channels[0].Out, Channels[1].Out};
        Emit(out, channels, FrameSamples);
    }
    for (int c = 0; c < NumChannels; c++)
        std::memcpy(&Channels[c].Out[0], &Channels[c].Out[FrameSamples], sizeof(float) * FrameSamples / 2);

    return length == reader.Count() + 2;
}

XmaDecoder::XmaDecoder(uint32_t channels, uint32_t sampleRate)
    : S(new State(static_cast<int>(std::clamp<uint32_t>(channels, 1, MaxChannels)), static_cast<int>(sampleRate)))
{
}

XmaDecoder::~XmaDecoder()
{
    delete S;
}

XmaDecoder::XmaDecoder(const XmaDecoder& other) : S(new State(*other.S))
{
    S->Rebase(*other.S);
}

XmaDecoder& XmaDecoder::operator=(const XmaDecoder& other)
{
    if (this != &other) {
        State* state = new State(*other.S);
        state->Rebase(*other.S);
        delete S;
        S = state;
    }
    return *this;
}

void XmaDecoder::Reset()
{
    S->Reset();
}

void XmaDecoder::ResetMidStream()
{
    S->Reset();
    S->StartTrimmed = true;
}

uint32_t XmaDecoder::GetChannels() const
{
    return S->NumChannels;
}

// copies count bits starting at bit position from of src to the end of the reservoir
static void AppendBits(uint8_t* reservoir, int& reservoirBits, const uint8_t* src, int from, int count)
{
    BitReader reader(src, from + count);
    reader.Skip(from);
    // a byte begun earlier is finished first; bits after the last one copied stay zero
    if ((reservoirBits & 7) != 0 && count > 0) {
        int n = std::min(count, 8 - (reservoirBits & 7));
        reservoir[reservoirBits >> 3] |= static_cast<uint8_t>(reader.Read(n) << (8 - (reservoirBits & 7) - n));
        reservoirBits += n;
        count -= n;
    }
    for (; count >= 24; count -= 24, reservoirBits += 24) {
        uint32_t value = reader.Read(24);
        uint8_t* at = reservoir + (reservoirBits >> 3);
        at[0] = static_cast<uint8_t>(value >> 16);
        at[1] = static_cast<uint8_t>(value >> 8);
        at[2] = static_cast<uint8_t>(value);
    }
    for (; count >= 8; count -= 8, reservoirBits += 8)
        reservoir[reservoirBits >> 3] = static_cast<uint8_t>(reader.Read(8));
    if (count > 0) {
        reservoir[reservoirBits >> 3] = static_cast<uint8_t>(reader.Read(count) << (8 - count));
        reservoirBits += count;
    }
}

void XmaDecoder::DecodePacket(const uint8_t* packet, std::vector<float>& out)
{
    State& s = *S;
    const int packetBits = PacketSize * 8;
    BitReader reader(packet, packetBits);
    // frame count (6), bits left of the frame begun in the last packet (15), metadata (3), packet skip (8)
    reader.Skip(6);
    int previousBits = reader.Read(FrameLengthBits);
    reader.Skip(3 + 8);

    // 0x7fff means no frame starts in this packet
    if (previousBits > 0) {
        int available = std::min(previousBits, reader.Left());
        if (!s.Lost && s.SavedBits + available > MaxFrameBytes * 8)
            s.Lost = true;
        if (!s.Lost) {
            AppendBits(s.FrameData, s.SavedBits, packet, reader.Count(), available);
            int length = s.SavedBits >= FrameLengthBits ? BitReader(s.FrameData, s.SavedBits).Peek(FrameLengthBits) : 0;
            if (length && length <= s.SavedBits) {
                if (!s.DecodeFrame(s.FrameData, length, out))
                    s.Lost = true;
                // done with it, even if more of this packet was appended
                s.Lost |= available < previousBits;
            }
        }
        reader.Skip(available);
        if (available < previousBits)
            return;
    }
    s.SavedBits = 0;
    s.Lost = false;

    while (reader.Left() > FrameLengthBits) {
        int length = reader.Peek(FrameLengthBits);
        if (!length || length > reader.Left())
            break;
        uint8_t frame[MaxFrameBytes];
        int frameBits = 0;
        AppendBits(frame, frameBits, packet, reader.Count(), length);
        if (!s.DecodeFrame(frame, frameBits, out)) {
            s.Lost = true;
            return;
        }
        reader.Skip(length);
        // the last bit of each frame says whether another frame follows in this packet
        BitReader trailer(frame, frameBits);
        trailer.Skip(frameBits - 1);
        if (!trailer.Read1())
            break;
    }

    // the start of a frame that continues in the next packet
    if (reader.Left() > 0)
        AppendBits(s.FrameData, s.SavedBits, packet, reader.Count(), reader.Left());
}

void XmaDecoder::Flush(std::vector<float>& out)
{
    State& s = *S;
    const float* channels[MaxChannels] = {s.Channels[0].Out, s.Channels[1].Out};
    s.Emit(out, channels, FrameSamples / 2);
}

}
