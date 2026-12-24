#pragma once

#include <cstddef>
#include <cstdint>

// speech codec of the console's voice library: 8 kHz speech, 20 ms frames of 160 samples in 9 bytes.

namespace VoiceCodec
{

enum EResult : int16_t
{
    Result_Ok = 0,
    Result_OutOfMemory = 0x1770,
    Result_NoCallbacks = 0x1771,
    Result_BadHandle = 0x17d4,
    Result_NotAnEncoder = 0x17de,
    Result_WrongKind = 0x17e3,
    Result_NoSamples = 0x17ed,
    Result_NoBits = 0x17f2,
    Result_BadReadBit = 0x17f7,
    Result_BadWriteBit = 0x17fc,
    Result_BadReadByte = 0x1801,
    Result_BadWriteByte = 0x1806,
    Result_NullArgument = 0x181a,
};

constexpr int FrameSamples = 160;
constexpr int DecodedSamples = 80;
constexpr int FrameBytes = 9;
constexpr int ShapeCount = 12;

// one frame of samples and the ring of bytes that holds its bits.
struct FPacket
{
    int16_t* Samples;
    uint16_t SampleCount; // written by the decoder
    uint8_t* Bits;
    uint16_t BitsCapacity; // in bytes
    uint16_t ReadByte;
    uint8_t ReadBit;
    uint16_t WriteByte;
    uint8_t WriteBit;
};

// what the decoder can hand out next to the samples.
struct FDecodedSpectrum
{
    float Gain;
    float Lpc[ShapeCount];
    float Reflection[ShapeCount];
};

// the console passes the address of a callback as an integer, the host needs the real types.
using FAllocate = void* (*)(size_t Count, size_t Size);
using FFree = void (*)(void* Memory);
using FSet = void* (*)(void* Dest, int Value, size_t Size);
using FCopy = void* (*)(void* Dest, const void* Source, size_t Size);
using FMathFunction = double (*)(double Value);

int SetAllocate(FAllocate Function);
int SetFree(FFree Function);
int SetMemorySet(FSet Function);
int SetMemoryCopy(FCopy Function);
int SetCosine(FMathFunction Function);
int SetSine(FMathFunction Function);

struct FCodec;

// all six callbacks have to be set before a codec is opened.
int16_t OpenEncoder(FCodec** Codec);
int16_t CloseEncoder(FCodec** Codec);
int16_t Encode(FCodec* const* Codec, FPacket* const* Packet);

// a frame decodes in two halves of 80 samples: call Decode again while HasSecondHalf gives 0.
int16_t OpenDecoder(FCodec** Codec);
int16_t CloseDecoder(FCodec** Codec);
int16_t Decode(FCodec* const* Codec, FPacket* const* Packet, FDecodedSpectrum* const* Spectrum);
int16_t GetFrameDone(const FCodec* Codec, uint8_t* Done);

}
