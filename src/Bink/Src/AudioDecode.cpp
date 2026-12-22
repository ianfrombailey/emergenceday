#include <algorithm>
#include <cmath>
#include <cstring>

#include "BinkDecode.h"
#include "Fft.h"
#include "RadMemory.h"

struct BINKAUDIODECOMP
{
    u32 TransformSize;  // 0x0: coefficients per channel
    float Scale;        // 0x4
    u32 BufferBytes;    // 0x8
    u32 WindowBytes;    // 0xc: the part that fades into the next block
    u32 Channels;       // 0x10: 1 when the transform holds both channels
    s16* Output;        // 0x14
    u32 First;          // 0x18: no block before this one
    u32 BandCount;      // 0x1c
    u32* Bands;         // 0x20
    int* FftBits;       // 0x24
    float* FftWeights;  // 0x28
    s16* Window;        // 0x2c
    u32 Flags;          // 0x30: bit 0 for the dct
};

namespace
{
constexpr u32 kBandLimits = 25;
constexpr u32 kMaximumTransform = 0x1000;

// 82c1f468: run lengths in units of 8 coefficients
constexpr u8 kRunLengths[16] = {2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 32, 64};

// 82c1f478: the critical band edges in hertz
constexpr u32 kCriticalFrequencies[kBandLimits] = {0, 100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320, 2700, 3150, 3700, 4400, 5300, 6400, 7700, 9500, 12000, 15500};

// 82c1f4e0: the band scales, about 1.33 db a step
constexpr float kQuantizers[96] = {
    1.0f, 1.16519868f, 1.35768807f, 1.58197641f, 1.84331691f, 2.14783049f,
    2.50264931f, 2.91608381f, 3.39781713f, 3.95913219f, 4.61317587f, 5.37526655f,
    6.26325369f, 7.29793501f, 8.50354481f, 9.90831947f, 11.5451612f, 13.4524069f,
    15.6747274f, 18.2641716f, 21.2813911f, 24.7970486f, 28.8934898f, 33.6666565f,
    39.2283478f, 45.7088203f, 53.2598572f, 62.0583191f, 72.3102722f, 84.2558365f,
    98.1747971f, 114.393143f, 133.290741f, 155.310211f, 180.967255f, 210.862808f,
    245.697083f, 286.285919f, 333.579987f, 388.686981f, 452.897583f, 527.715698f,
    614.893616f, 716.473267f, 834.83374f, 972.747253f, 1133.44385f, 1320.68726f,
    1538.86316f, 1793.08142f, 2089.29614f, 2434.44507f, 2836.6123f, 3305.21729f,
    3851.23486f, 4487.4541f, 5228.77539f, 6092.5625f, 7099.04639f, 8271.7998f,
    9638.29004f, 11230.5234f, 13085.792f, 15247.5479f, 17766.4238f, 20701.4141f,
    24121.2598f, 28106.0625f, 32749.1484f, 38159.2656f, 44463.125f, 51808.3789f,
    60367.0547f, 70339.6172f, 81959.6328f, 95499.2578f, 111275.617f, 129658.203f,
    151077.578f, 176035.391f, 205116.219f, 239001.156f, 278483.844f, 324489.031f,
    378094.188f, 440554.875f, 513333.969f, 598136.062f, 696947.375f, 812082.188f,
    946237.188f, 1102554.38f, 1284694.88f, 1496924.88f, 1744214.88f, 2032357.0f,
};

// the stream as 32 bit words, the low bits first
struct AudioBits
{
    const u32* Next;
    u32 Bits = 0;
    u32 Count = 0;

    u32 Read(u32 count)
    {
        const u32 mask = 0xffffffffu >> (32 - count);
        if (Count >= count)
        {
            const u32 value = Bits & mask;
            Bits >>= count;
            Count -= count;
            return value;
        }
        const u32 word = *Next++;
        const u32 value = (Bits | word << Count) & mask;
        Bits = word >> (count - Count);
        Count += 32 - count;
        return value;
    }
};

// 29 bits: an exponent of 5, a mantissa of 23 and the sign (82c1f660 holds the powers of two from 2^-23)
float ReadFloat(AudioBits& bits)
{
    const u32 value = bits.Read(29);
    const float number = std::ldexp(static_cast<float>(value >> 5 & 0x7fffff), static_cast<int>(value & 0x1f) - 23);
    return value & 0x10000000 ? -number : number;
}

// 82aebbc8: the coefficients from 2 on, in runs that share a bit width
void ReadCoefficients(float* coefficients, u32 size, AudioBits& bits, const float* quantizers, const u32* bands)
{
    u32 band = 0;
    float scale = 0.0f;
    while (bands[band] * 2 < 2)
        scale = quantizers[band++];
    for (u32 i = 2; i < size;)
    {
        const u32 run = bits.Read(1) ? kRunLengths[bits.Read(4)] : 1;
        const u32 end = std::min(i + run * 8, size);
        const u32 width = bits.Read(4);
        if (width == 0)
        {
            std::memset(coefficients + i, 0, (end - i) * sizeof(float));
            i = end;
            while (bands[band] * 2 < end)
                scale = quantizers[band++];
            continue;
        }
        for (; i < end; ++i)
        {
            if (bands[band] * 2 == i)
                scale = quantizers[band++];
            const u32 value = bits.Read(width);
            if (value == 0)
                coefficients[i] = 0.0f;
            else
                coefficients[i] = static_cast<float>(static_cast<s32>(value)) * (bits.Read(1) ? -scale : scale);
        }
    }
}

// rounds towards zero; what is not a number becomes the lowest sample
s16 ClampSample(float value)
{
    if (value >= 32767.0f)
        return 0x7fff;
    return value > -32768.0f ? static_cast<s16>(value) : static_cast<s16>(-0x8000);
}

// 82aec228: decodes one block; the result is the size of its data
u32 DecodeBlock(const BINKAUDIODECOMP& decomp, const u8* data)
{
    const u32 size = decomp.TransformSize;
    AudioBits bits{reinterpret_cast<const u32*>(data)};
    const bool dct = (decomp.Flags & 1) != 0;
    if (dct)
        bits.Read(2);
    float coefficients[kMaximumTransform];
    for (u32 channel = 0; channel < decomp.Channels; ++channel)
    {
        float* block = coefficients + channel * size;
        block[0] = ReadFloat(bits);
        block[1] = ReadFloat(bits);
        float quantizers[kBandLimits + 1];
        for (u32 band = 0; band < decomp.BandCount; ++band)
            quantizers[band] = kQuantizers[std::min(bits.Read(8), 95u)];
        ReadCoefficients(block, size, bits, quantizers, decomp.Bands);
        if (dct)
            ddct(static_cast<int>(size), 1, block, decomp.FftBits, decomp.FftWeights);
        else
            rdft(static_cast<int>(size), -1, block, decomp.FftBits, decomp.FftWeights);
    }
    s16* output = decomp.Output;
    for (u32 i = 0; i < size; ++i)
    {
        *output++ = ClampSample(coefficients[i] * decomp.Scale);
        if (decomp.Channels != 1)
            *output++ = ClampSample(coefficients[size + i] * decomp.Scale);
    }
    return static_cast<u32>(reinterpret_cast<const u8*>(bits.Next) - data);
}
}  // namespace

BINKAUDIODECOMP* BinkAudioDecompressOpen(u32 rate, u32 channels, u32 flags)
{
    u32 size = rate >= 44100 ? 0x800 : rate >= 22050 ? 0x400 : 0x200;
    const u32 samples = size * channels;
    const u32 bytes = samples * sizeof(s16);
    if ((flags & 1) == 0)
    {
        // the real transform takes the channels as one signal
        rate *= channels;
        channels = 1;
        size = samples;
    }
    const u32 half = size >> 1;
    const u32 nyquist = (rate + 1) >> 1;
    u32 bandCount = 0;
    while (bandCount < kBandLimits && kCriticalFrequencies[bandCount] < nyquist)
        ++bandCount;

    BINKAUDIODECOMP blocks;
    RadPushMalloc(blocks.Bands, (bandCount + 1) * sizeof(u32));
    RadPushMalloc(blocks.FftBits, (static_cast<u32>(std::sqrt(static_cast<float>(half))) + 2) * sizeof(int));
    RadPushMalloc(blocks.FftWeights, (flags & 1) == 0 ? half * sizeof(float) : size * 5 / 4 * sizeof(float));
    RadPushMalloc(blocks.Window, bytes);
    RadPushMalloc(blocks.Output, bytes);
    BINKAUDIODECOMP* decomp = static_cast<BINKAUDIODECOMP*>(RadPopMalloc(sizeof(BINKAUDIODECOMP)));
    if (!decomp)
        return nullptr;
    *decomp = blocks;
    decomp->Flags = flags;
    decomp->Channels = channels;
    decomp->BandCount = bandCount;
    decomp->TransformSize = size;
    decomp->BufferBytes = bytes;
    decomp->WindowBytes = bytes >> 4;
    decomp->Scale = 2.0f / std::sqrt(static_cast<float>(size));
    for (u32 i = 0; i < bandCount; ++i)
        decomp->Bands[i] = std::max(kCriticalFrequencies[i] * half / nyquist, 1u);
    decomp->Bands[bandCount] = half;
    decomp->FftBits[0] = 0;
    decomp->First = 1;
    return decomp;
}

void BinkAudioDecompressClose(BINKAUDIODECOMP* decomp)
{
    RadFree(decomp);
}

void BinkAudioDecompress(BINKAUDIODECOMP* decomp, u8** output, u32* outputBytes, const u8* data, const u8** next)
{
    const u32 used = DecodeBlock(*decomp, data);
    if (decomp->First)
    {
        decomp->First = 0;
    }
    else
    {
        // an unsigned division: negative sums round down
        const u32 count = decomp->WindowBytes / static_cast<u32>(sizeof(s16));
        for (u32 i = 0; i < count; ++i)
        {
            const s32 sum = decomp->Window[i] * static_cast<s32>(count - i) + decomp->Output[i] * static_cast<s32>(i);
            decomp->Output[i] = static_cast<s16>(static_cast<u32>(sum) / count);
        }
    }
    u8* samples = reinterpret_cast<u8*>(decomp->Output);
    const u32 bytes = decomp->BufferBytes - decomp->WindowBytes;
    std::memcpy(decomp->Window, samples + bytes, decomp->WindowBytes);
    if (outputBytes)
        *outputBytes = bytes;
    if (output)
        *output = samples;
    if (next)
        *next = data + used;
}
