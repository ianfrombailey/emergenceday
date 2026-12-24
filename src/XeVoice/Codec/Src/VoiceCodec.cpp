#include "CodecTypes.h"
#include "DecoderTypes.h"

#include <chrono>

namespace VoiceCodec
{

namespace
{

constexpr uint32_t CodecMagic = 0xface;
constexpr uint8_t Kind_Encoder = 10;
constexpr uint8_t Kind_Decoder = 11;

// how long the calls take, nothing reads it.
struct FTimes
{
    int64_t Shortest;
    int64_t Unused;
    int64_t Longest;
    int64_t Total;
    uint32_t Frequency;
    uint32_t Calls;
};

FTimes EncoderTimes; // 82c1b8e0
FTimes DecoderTimes; // 82bd28c8

int64_t ReadClock()
{
    return std::chrono::steady_clock::now().time_since_epoch().count();
}

void AddTime(FTimes& Times, int64_t Ticks)
{
    if (Ticks < Times.Shortest) Times.Shortest = Ticks;
    if (Ticks > Times.Longest) Times.Longest = Ticks;
    Times.Total += Ticks;
    ++Times.Calls;
}

int16_t CheckPacket(const FPacket* Packet)
{
    if (!Packet) return Result_NullArgument;
    if (!Packet->Bits) return Result_NoBits;
    if (!Packet->Samples) return Result_NoSamples;
    if (Packet->ReadByte >= Packet->BitsCapacity) return Result_BadReadByte;
    if (Packet->WriteByte >= Packet->BitsCapacity) return Result_BadWriteByte;
    if (Packet->ReadBit > 7) return Result_BadReadBit;
    if (Packet->WriteBit > 7) return Result_BadWriteBit;
    return Result_Ok;
}

}

FCallbacks Callbacks;

struct FCodec
{
    uint32_t Magic;
    int32_t Unknown4;
    int32_t Unknown8;
    uint8_t Kind;
    union
    {
        FEncoderState* Encoder;
        FDecoderState* Decoder;
    };
    int32_t Rate;
    FPacket* Packet;
    void* Buffers[2];
};

static void FreeBuffers(FCodec* Codec)
{
    for (void*& Buffer : Codec->Buffers)
    {
        if (Buffer) Callbacks.Free(Buffer);
        Buffer = nullptr;
    }
}

// 829421c0
static int16_t EncodeFrame(FCodec* Codec, FPacket* Packet)
{
    if (const int16_t Result = CheckPacket(Packet)) return Result;
    if (!Codec || Codec->Magic != CodecMagic) return Result_BadHandle;
    if (Codec->Kind != Kind_Encoder) return Result_NotAnEncoder;

    // the analysis leaves the frame alone while the encoder is switched off.
    FSpeechFrame Frame = {};
    int32_t Parameters[ParameterCount];
    AnalyzeFrame(Packet->Samples, Codec->Encoder, &Frame);
    QuantizeFrame(Parameters, Codec->Encoder, &Frame);
    PackParameters(Parameters, Packet->Bits, &Packet->WriteByte, &Packet->WriteBit, Packet->BitsCapacity, 0);
    return Result_Ok;
}

// 829422e0
int16_t Encode(FCodec* const* Codec, FPacket* const* Packet)
{
    const int64_t Start = ReadClock();
    const int16_t Result = EncodeFrame(*Codec, *Packet);
    AddTime(EncoderTimes, ReadClock() - Start);
    return Result;
}

// 82942388
static int16_t DestroyEncoder(FCodec** Handle)
{
    if (!Handle) return Result_NullArgument;
    FCodec* Codec = *Handle;
    if (!Codec || Codec->Magic != CodecMagic) return Result_BadHandle;
    if (Codec->Kind != Kind_Encoder) return Result_WrongKind;
    Codec->Magic = 0;
    FreeEncoderState(&Codec->Encoder);
    FreeBuffers(Codec);
    Callbacks.Free(Codec);
    *Handle = nullptr;
    return Result_Ok;
}

// 82942448
int16_t CloseEncoder(FCodec** Handle)
{
    return DestroyEncoder(Handle);
}

// 82942450
static int16_t CreateEncoder(FCodec** Handle)
{
    if (!Handle) return Result_NullArgument;
    *Handle = nullptr;
    if (!Callbacks.AreSet()) return Result_NoCallbacks;
    FCodec* Codec = static_cast<FCodec*>(Callbacks.Allocate(1, sizeof(FCodec)));
    if (!Codec) return Result_OutOfMemory;
    *Handle = Codec;
    Codec->Kind = Kind_Encoder;
    Codec->Magic = CodecMagic;
    Codec->Unknown4 = 100;
    Codec->Unknown8 = 3000;
    if (CreateEncoderState(&Codec->Encoder, Codec->Rate) != 0)
    {
        DestroyEncoder(Handle);
        return Result_OutOfMemory;
    }
    return Result_Ok;
}

// 82942568
int16_t OpenEncoder(FCodec** Handle)
{
    EncoderTimes = {};
    EncoderTimes.Shortest = 1000000000;
    return CreateEncoder(Handle);
}

// 82942598
static int16_t DecodeFrame(FCodec* Codec, FPacket* Packet, FDecodedSpectrum* Spectrum)
{
    if (!Codec || Codec->Magic != CodecMagic) return Result_BadHandle;
    if (Codec->Kind != Kind_Decoder) return Result_WrongKind;
    if (const int16_t Result = CheckPacket(Packet)) return Result;

    Codec->Packet = Packet;
    FDecodedSpectrum Decoded;
    DecodeHalfFrame(Codec->Decoder, Packet->Samples, &Packet->SampleCount, Packet->Bits, Packet->BitsCapacity, &Packet->ReadByte, &Packet->ReadBit, &Decoded);
    if (Spectrum) *Spectrum = Decoded;
    return Result_Ok;
}

// 82942708
int16_t Decode(FCodec* const* Codec, FPacket* const* Packet, FDecodedSpectrum* const* Spectrum)
{
    const int64_t Start = ReadClock();
    const int16_t Result = DecodeFrame(*Codec, *Packet, *Spectrum);
    AddTime(DecoderTimes, ReadClock() - Start);
    return Result;
}

// 829427a0
int16_t GetFrameDone(const FCodec* Codec, uint8_t* Done)
{
    *Done = uint8_t(Codec->Decoder->bFrameDone);
    return Result_Ok;
}

// 829427b8
static int16_t DestroyDecoder(FCodec** Handle)
{
    if (!Handle) return Result_NullArgument;
    FCodec* Codec = *Handle;
    if (!Codec || Codec->Magic != CodecMagic) return Result_BadHandle;
    if (Codec->Kind != Kind_Decoder) return Result_WrongKind;
    Codec->Magic = 0;
    FreeDecoderState(&Codec->Decoder);
    FreeBuffers(Codec);
    Callbacks.Free(Codec);
    // the original leaves the caller's handle alone here, where the encoder clears it.
    *Handle = nullptr;
    return Result_Ok;
}

// 82942870
int16_t CloseDecoder(FCodec** Handle)
{
    return DestroyDecoder(Handle);
}

// 82942878
static int16_t CreateDecoder(FCodec** Handle)
{
    if (!Handle) return Result_NullArgument;
    *Handle = nullptr;
    if (!Callbacks.AreSet()) return Result_NoCallbacks;
    FCodec* Codec = static_cast<FCodec*>(Callbacks.Allocate(1, sizeof(FCodec)));
    if (!Codec) return Result_OutOfMemory;
    *Handle = Codec;
    Codec->Kind = Kind_Decoder;
    Codec->Magic = CodecMagic;
    if (CreateDecoderState(&Codec->Decoder) != 0)
    {
        DestroyDecoder(Handle);
        return Result_OutOfMemory;
    }
    DecoderTimes = {};
    DecoderTimes.Shortest = 1000000000;
    DecoderTimes.Frequency = uint32_t(std::chrono::steady_clock::period::den / std::chrono::steady_clock::period::num);
    return Result_Ok;
}

// 829429c0
int16_t OpenDecoder(FCodec** Handle)
{
    return CreateDecoder(Handle);
}

// 829429c8
int SetAllocate(FAllocate Function) { Callbacks.Allocate = Function; return 0; }

// 829429d8
int SetFree(FFree Function) { Callbacks.Free = Function; return 0; }

// 829429e8
int SetMemorySet(FSet Function) { Callbacks.Set = Function; return 0; }

// 829429f8
int SetMemoryCopy(FCopy Function) { Callbacks.Copy = Function; return 0; }

// 82942a08
int SetCosine(FMathFunction Function) { Callbacks.Cosine = Function; return 0; }

// 82942a18
int SetSine(FMathFunction Function) { Callbacks.Sine = Function; return 0; }

}
