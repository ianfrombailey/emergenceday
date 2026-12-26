// port: xma2 decoder. adapted from ffmpeg's libavcodec/wmaprodec.c and wma.c (n7.1): copyright (c) 2007
// baptiste coudurier, benjamin larsson, ulion, (c) 2008-2009 sascha sommer and the ffmpeg authors.
// this file is free software under the GNU Lesser General Public License version 2.1 or later.
#include "Xma.h"

#include "WmaProTables.h"

#include <algorithm>
#include <arm_neon.h>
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

// four bytes, the first the highest
inline uint32_t LoadBig(const uint8_t* at)
{
    uint32_t word;
    std::memcpy(&word, at, 4);
    return __builtin_bswap32(word);
}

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
        int byte = Pos >> 3;
        if (count <= 24 && byte + 4 <= Bytes) {
            // four bytes hold any 24 bits from any bit position
            const uint32_t value = (LoadBig(Data + byte) << (Pos & 7)) >> (32 - count);
            return value;
        }
        return PeekSlow(count);
    }
    uint32_t PeekSlow(int count) const
    {
        int byte = Pos >> 3;
        uint64_t window = 0;
        for (int i = 0; i < 5; i++) {
            int index = byte + i;
            window = (window << 8) | (index < Bytes ? Data[index] : 0);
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
        // the codes no longer than the table's bits, found by their first bits at once
        Table.assign(1u << TableBits, Entry{0, 0});
        for (const Code& c : Codes) {
            if (c.Length > TableBits)
                continue;
            const uint32_t first = c.Bits >> (32 - TableBits), count = 1u << (TableBits - c.Length);
            for (uint32_t i = 0; i < count; i++)
                Table[first + i] = Entry{c.Symbol, c.Length};
        }
    }

    // returns Invalid for a bit pattern that isn't in the code
    int Decode(BitReader& reader) const
    {
        const Entry& entry = Table[reader.Peek(TableBits)];
        if (entry.Length) {
            reader.Skip(entry.Length);
            return entry.Symbol;
        }
        return Search(reader);
    }

    // the code by a search of all of them
    int Search(BitReader& reader) const
    {
        // longer codes, and patterns that are no code
        uint32_t peek = reader.Peek(32);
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
    struct Entry {
        int16_t Symbol;
        uint8_t Length; // 0: not in the table
    };
    static constexpr int TableBits = 10;
    std::vector<Code> Codes;
    std::vector<Entry> Table;
};

// the inverse mdct, returning only the middle half of the output like ffmpeg's imdct_half. it is the dct-iv of
// the input, reversed and negated, done with a complex fft of a quarter the window size: radix 4 stages (and one of 2 for
// 32 and 128) that sort themselves, real and imaginary parts apart, four at a time.
class Imdct {
public:
    explicit Imdct(int size) : Size(size), Half(size / 2)
    {
        // matches ffmpeg's 1 / (1 << (BlockMinBits + i - 1)) / (1 << (bits_per_sample - 1))
        const double scale = 2.0 / size / (1 << (BitsPerSample - 1));
        for (int n = 0; n < Half; n++) {
            const std::complex<double> before = std::polar(1.0, -M_PI * (n + 0.25) / size);
            const std::complex<double> after = before * std::polar(scale, M_PI * 0.25 / size);
            BeforeRe[n] = static_cast<float>(before.real());
            BeforeIm[n] = static_cast<float>(before.imag());
            AfterRe[n] = static_cast<float>(after.real());
            AfterIm[n] = static_cast<float>(after.imag());
        }
        for (int p = 0; p < Half / 4; p++) {
            for (int k = 1; k < 4; k++) {
                const std::complex<double> turn = std::polar(1.0, -2.0 * M_PI * p * k / Half);
                TurnRe[k - 1][p] = static_cast<float>(turn.real());
                TurnIm[k - 1][p] = static_cast<float>(turn.imag());
            }
        }
    }

    void Transform(const float* in, float* out) const
    {
        alignas(16) float re[2][MaxHalf], im[2][MaxHalf];
        for (int n = 0; n < Half; n += 4) {
            const float32x4_t a = vld2q_f32(in + 2 * n).val[0];
            const float32x4_t b = Backwards(vld2q_f32(in + Size - 8 - 2 * n).val[1]);
            const float32x4_t wr = vld1q_f32(BeforeRe + n), wi = vld1q_f32(BeforeIm + n);
            vst1q_f32(re[0] + n, vmlsq_f32(vmulq_f32(a, wr), b, wi));
            vst1q_f32(im[0] + n, vmlaq_f32(vmulq_f32(a, wi), b, wr));
        }
        int from = 0;
        FirstStage(re[0], im[0], re[1], im[1]);
        from ^= 1;
        int length = Half / 4, stride = 4;
        for (; length >= 4; length /= 4, stride *= 4, from ^= 1)
            Stage(re[from], im[from], re[from ^ 1], im[from ^ 1], length, stride);
        const float *fr = re[from], *fi = im[from];
        // a last stage of two, together with the turn at the end
        for (int k = 0; k < Half; k += 4) {
            float32x4_t xr, xi;
            if (length == 2) {
                const int at = k & (stride - 1);
                const float32x4_t ar = vld1q_f32(fr + at), ai = vld1q_f32(fi + at), br = vld1q_f32(fr + at + stride), bi = vld1q_f32(fi + at + stride);
                xr = k < stride ? vaddq_f32(ar, br) : vsubq_f32(ar, br);
                xi = k < stride ? vaddq_f32(ai, bi) : vsubq_f32(ai, bi);
            } else {
                xr = vld1q_f32(fr + k);
                xi = vld1q_f32(fi + k);
            }
            const float32x4_t wr = vld1q_f32(AfterRe + k), wi = vld1q_f32(AfterIm + k);
            // dct-iv: c[2k] = re, c[size-1-2k] = -im. the output is -c reversed.
            vst1q_f32(re[from ^ 1] + k, vmlsq_f32(vmulq_f32(xi, wi), xr, wr));
            vst1q_f32(im[from ^ 1] + k, vmlaq_f32(vmulq_f32(xr, wi), xi, wr));
        }
        const float *minusRe = re[from ^ 1], *imaginary = im[from ^ 1];
        for (int k = 0; k < Half; k += 4) {
            float32x4x2_t pair;
            pair.val[0] = vld1q_f32(imaginary + k);
            pair.val[1] = Backwards(vld1q_f32(minusRe + Half - 4 - k));
            vst2q_f32(out + 2 * k, pair);
        }
    }

private:
    static constexpr int MaxHalf = FrameSamples / 2;

    static float32x4_t Backwards(float32x4_t v)
    {
        v = vrev64q_f32(v);
        return vcombine_f32(vget_high_f32(v), vget_low_f32(v));
    }

    // four points added up, before their turns
    struct Four {
        float32x4_t Re[4], Im[4];
        Four(const float* re, const float* im, int apart)
        {
            const float32x4_t ar = vld1q_f32(re), br = vld1q_f32(re + apart), cr = vld1q_f32(re + 2 * apart), dr = vld1q_f32(re + 3 * apart);
            const float32x4_t ai = vld1q_f32(im), bi = vld1q_f32(im + apart), ci = vld1q_f32(im + 2 * apart), di = vld1q_f32(im + 3 * apart);
            const float32x4_t acr = vaddq_f32(ar, cr), aci = vaddq_f32(ai, ci), asr = vsubq_f32(ar, cr), asi = vsubq_f32(ai, ci);
            const float32x4_t bdr = vaddq_f32(br, dr), bdi = vaddq_f32(bi, di), bsr = vsubq_f32(br, dr), bsi = vsubq_f32(bi, di);
            Re[0] = vaddq_f32(acr, bdr);
            Im[0] = vaddq_f32(aci, bdi);
            Re[2] = vsubq_f32(acr, bdr);
            Im[2] = vsubq_f32(aci, bdi);
            // (a - c) -+ i (b - d)
            Re[1] = vaddq_f32(asr, bsi);
            Im[1] = vsubq_f32(asi, bsr);
            Re[3] = vsubq_f32(asr, bsi);
            Im[3] = vaddq_f32(asi, bsr);
        }
    };

    void FirstStage(const float* re, const float* im, float* toRe, float* toIm) const
    {
        const int quarter = Half / 4;
        for (int p = 0; p < quarter; p += 4) {
            const Four x(re + p, im + p, quarter);
            float32x4x4_t r, i;
            r.val[0] = x.Re[0];
            i.val[0] = x.Im[0];
            for (int k = 1; k < 4; k++) {
                const float32x4_t wr = vld1q_f32(TurnRe[k - 1] + p), wi = vld1q_f32(TurnIm[k - 1] + p);
                r.val[k] = vmlsq_f32(vmulq_f32(x.Re[k], wr), x.Im[k], wi);
                i.val[k] = vmlaq_f32(vmulq_f32(x.Re[k], wi), x.Im[k], wr);
            }
            vst4q_f32(toRe + 4 * p, r);
            vst4q_f32(toIm + 4 * p, i);
        }
    }

    void Stage(const float* re, const float* im, float* toRe, float* toIm, int length, int stride) const
    {
        const int quarter = length / 4, apart = quarter * stride;
        for (int p = 0; p < quarter; p++) {
            const int from = p * stride, to = 4 * p * stride;
            for (int q = 0; q < stride; q += 4) {
                const Four x(re + from + q, im + from + q, apart);
                vst1q_f32(toRe + to + q, x.Re[0]);
                vst1q_f32(toIm + to + q, x.Im[0]);
                for (int k = 1; k < 4; k++) {
                    const float wr = TurnRe[k - 1][from], wi = TurnIm[k - 1][from];
                    vst1q_f32(toRe + to + k * stride + q, p ? vmlsq_n_f32(vmulq_n_f32(x.Re[k], wr), x.Im[k], wi) : x.Re[k]);
                    vst1q_f32(toIm + to + k * stride + q, p ? vmlaq_n_f32(vmulq_n_f32(x.Re[k], wi), x.Im[k], wr) : x.Im[k]);
                }
            }
        }
    }

    int Size;
    int Half;
    alignas(16) float BeforeRe[MaxHalf], BeforeIm[MaxHalf], AfterRe[MaxHalf], AfterIm[MaxHalf];
    alignas(16) float TurnRe[3][MaxHalf / 4], TurnIm[3][MaxHalf / 4];
};

struct Tables {
    Vlc ScaleFactor;
    Vlc ScaleFactorRunLevel;
    Vlc Coefficient[2];
    Vlc Vector4;
    Vlc Vector2;
    Vlc Vector1;
    // 10 ^ (n / 20), for the exponents the coefficients come with
    static constexpr int QuantLow = 512, QuantCount = 1024;
    float Quant[QuantCount];
    // sine windows and transforms of 2^BlockMinBits .. 2^BlockMaxBits samples
    std::vector<float> Windows[BlockSizes];
    std::vector<Imdct> Transforms;

    Tables()
    {
        ScaleFactor.Build(HUFF_SCALE_SIZE, &scale_table[0][1], 2, &scale_table[0][0], 2, -60);
        ScaleFactorRunLevel.Build(HUFF_SCALE_RL_SIZE, &scale_rl_table[0][1], 2, &scale_rl_table[0][0], 2, 0);
        Coefficient[0].Build(HUFF_COEF0_SIZE, coef0_lens, 1, coef0_syms, 1, 0);
        Coefficient[1].Build(HUFF_COEF1_SIZE, &coef1_table[0][1], 2, &coef1_table[0][0], 2, 0);
        Vector4.Build(HUFF_VEC4_SIZE, vec4_lens, 1, vec4_syms, 1, -1);
        Vector2.Build(HUFF_VEC2_SIZE, &vec2_table[0][1], 2, &vec2_table[0][0], 2, -1);
        Vector1.Build(HUFF_VEC1_SIZE, &vec1_table[0][1], 2, &vec1_table[0][0], 2, 0);
        for (int i = 0; i < QuantCount; i++)
            Quant[i] = static_cast<float>(std::pow(10.0, (i - QuantLow) / 20.0));
        for (int i = 0; i < BlockSizes; i++) {
            int size = 1 << (BlockMinBits + i);
            Windows[i].resize(size);
            for (int j = 0; j < size; j++)
                Windows[i][j] = std::sin((j + 0.5) * (M_PI / (2.0 * size)));
            Transforms.emplace_back(size);
        }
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
    // a quiet voice's blocks are made at half their length from the lower half of their coefficients and spread to full
    // length (SetCoarse). all lengths, windows and overlaps stay as they are, so it can change from one block to the next
    bool Coarse = false;
    alignas(16) float Narrow[FrameSamples / 2];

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
        // a sign for each that is not 0, all read at once
        uint32_t signs = reader.Peek(4) << 28;
        for (int i = 0; i < 4; i++) {
            if (values[i]) {
                float value = static_cast<float>(values[i]);
                channel.Coefficients[current] = signs >> 31 ? value : -value;
                signs <<= 1;
                reader.Skip(1);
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
                // a transform is only ever middle and side: the difference, and the sum
                float *first = group.Data[0], *second = group.Data[1];
                int y = band[0];
                for (; y + 4 <= end; y += 4) {
                    const float32x4_t m = vld1q_f32(first + y), d = vld1q_f32(second + y);
                    vst1q_f32(first + y, vsubq_f32(m, d));
                    vst1q_f32(second + y, vaddq_f32(m, d));
                }
                for (; y < end; y++) {
                    const float m = first[y], d = second[y];
                    first[y] = m - d;
                    second[y] = m + d;
                }
            } else if (NumChannels == 2) {
                for (float* data : group.Data) {
                    int y = band[0];
                    for (; y + 4 <= end; y += 4)
                        vst1q_f32(data + y, vmulq_n_f32(vld1q_f32(data + y), 181.0f / 128));
                    for (; y < end; y++)
                        data[y] *= 181.0f / 128;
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
        // from both ends inwards, four at a time (the shortest half is 32)
        const auto backwards = [](float32x4_t v) {
            v = vrev64q_f32(v);
            return vcombine_f32(vget_high_f32(v), vget_low_f32(v));
        };
        for (int a = 0, b = length - 4; a < half; a += 4, b -= 4) {
            const float32x4_t s0 = vld1q_f32(start + a), s1 = backwards(vld1q_f32(start + b));
            const float32x4_t wa = vld1q_f32(window + a), wb = backwards(vld1q_f32(window + b));
            vst1q_f32(start + a, vmlsq_f32(vmulq_f32(s0, wb), s1, wa));
            vst1q_f32(start + b, backwards(vmlaq_f32(vmulq_f32(s0, wa), s1, wb)));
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
        const bool coarse = Coarse && length > (1 << BlockMinBits);
        const int kept = coarse ? length >> 1 : length;
        const Imdct& transform = T.Transforms[Log2(kept) - BlockMinBits];
        InverseChannelTransform();
        for (int i = 0; i < ChannelsForSubframe; i++) {
            Channel& channel = Channels[ChannelIndexes[i]];
            const int* sf = channel.ScaleFactors;
            for (int b = 0; b < NumBands; b++) {
                int end = std::min<int>(CurrentBandOffsets[b + 1], std::min(SubframeLength, kept));
                if (CurrentBandOffsets[b] >= end)
                    break;
                int exponent = channel.QuantStep - (channel.MaxScaleFactor - *sf++) * channel.ScaleFactorStep;
                const int place = exponent + Tables::QuantLow;
                const float quant = place >= 0 && place < Tables::QuantCount ? T.Quant[place] : static_cast<float>(std::pow(10.0, exponent / 20.0));
                int k = CurrentBandOffsets[b];
                for (; k + 4 <= end; k += 4)
                    vst1q_f32(Temp + k, vmulq_n_f32(vld1q_f32(channel.Coefficients + k), quant));
                for (; k < end; k++)
                    Temp[k] = channel.Coefficients[k] * quant;
            }
            if (!coarse) {
                transform.Transform(Temp, channel.Coefficients);
                continue;
            }
            // the short block's sample m lies between the long block's samples 2m and 2m + 1; past its ends it goes on as
            // the transform's output does (turned over with its sign changed before the start, turned over after the end).
            // the short transform sums half the terms at twice the scale, hence the halves
            for (int k = std::min<int>(CurrentBandOffsets[NumBands], kept); k < kept; k++)
                Temp[k] = 0.0f;
            transform.Transform(Temp, Narrow);
            float* const to = channel.Coefficients;
            float before = -Narrow[0];
            for (int m = 0; m < kept; m++) {
                const float here = Narrow[m], after = m + 1 < kept ? Narrow[m + 1] : here;
                to[2 * m] = 0.375f * here + 0.125f * before;
                to[2 * m + 1] = 0.375f * here + 0.125f * after;
                before = here;
            }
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
    const size_t had = out.size();
    out.resize(had + size_t(count - start) * NumChannels);
    float* to = out.data() + had;
    const float32x4_t most = vdupq_n_f32(1.0f), least = vdupq_n_f32(-1.0f);
    const auto clamped = [&](const float* from) { return vmaxq_f32(vminq_f32(vld1q_f32(from), most), least); };
    // (the counts are whole fours)
    for (int i = start; i < count; i += 4) {
        if (NumChannels == 1) {
            vst1q_f32(to, clamped(channels[0] + i));
            to += 4;
        } else {
            vst2q_f32(to, (float32x4x2_t{{clamped(channels[0] + i), clamped(channels[1] + i)}}));
            to += 8;
        }
    }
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

void XmaDecoder::SetCoarse(bool coarse)
{
    S->Coarse = coarse;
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
    uint8_t* to = reservoir + (reservoirBits >> 3);
    const int held = reservoirBits & 7;
    reservoirBits += count;
    // up to a whole byte, then a word at a time, then the bytes left (bits past the end are 0)
    if (held) {
        const int n = std::min(count, 8 - held);
        *to++ |= reader.Read(n) << (8 - held - n);
        count -= n;
    }
    const int shift = reader.Count() & 7;
    const uint8_t* at = src + (reader.Count() >> 3);
    const int words = count >> 5;
    for (int i = 0; i < words; i++, at += 4, to += 4) {
        uint32_t word = LoadBig(at);
        if (shift)
            word = word << shift | at[4] >> (8 - shift);
        word = __builtin_bswap32(word);
        std::memcpy(to, &word, 4);
    }
    reader.Skip(words * 32);
    for (count &= 31; count > 0; count -= 8) {
        const int n = std::min(count, 8);
        *to++ = reader.Read(n) << (8 - n);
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
