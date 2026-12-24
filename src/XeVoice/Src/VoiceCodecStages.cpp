// the streams that pack 16 khz speech into frames of the voice codec and back.
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "VoiceCodec.h"
#include "VoicePackets.h"
#include "VoiceResampler.h"

namespace XeVoice
{
namespace
{
constexpr u32 WideFrameSamples = VoiceCodec::FrameSamples * 2;
constexpr u32 WideFrameBytes = WideFrameSamples * sizeof(s16);
constexpr u32 FrameBytes = 8; // what is sent of a frame

// 8293e990, 8293ea58, 8293e9a8, 8293e9d8
void* CodecAllocate(size_t count, size_t size) { return std::malloc(count * size); }
void CodecFree(void* memory) { std::free(memory); }
void* CodecSet(void* memory, int value, size_t size) { return std::memset(memory, value, size); }
void* CodecCopy(void* to, const void* from, size_t size) { return std::memcpy(to, from, size); }

// 8293ea68
void SetCodecCallbacks()
{
    VoiceCodec::SetAllocate(CodecAllocate);
    VoiceCodec::SetFree(CodecFree);
    VoiceCodec::SetMemorySet(CodecSet);
    VoiceCodec::SetMemoryCopy(CodecCopy);
    VoiceCodec::SetCosine(static_cast<double (*)(double)>(std::cos));
    VoiceCodec::SetSine(static_cast<double (*)(double)>(std::sin));
}

class EncodeStream final : public Stream {
public:
    // 8293ea08
    ~EncodeStream() override { VoiceCodec::CloseEncoder(&Codec); }

private:
    // 8293ead0
    s32 Start() override
    {
        SetCodecCallbacks();
        if (VoiceCodec::OpenEncoder(&Codec) != VoiceCodec::Result_Ok) {
            VoiceCodec::CloseEncoder(&Codec);
            return ErrorFail;
        }
        Frame.Samples = Samples;
        Frame.SampleCount = VoiceCodec::FrameSamples;
        Frame.Bits = Bits;
        Frame.BitsCapacity = VoiceCodec::FrameBytes;
        return Ok;
    }

    // 8293eb50
    s32 Run(u32 packets) override
    {
        Targets targets = GetTargets();
        PacketNode* input = Input->First();
        if (!input || !targets.Count)
            return ResultFalse;
        for (; packets && input && targets.Count; packets--) {
            const Packet& source = *input->Item;
            Filter.Process(Samples, reinterpret_cast<const s16*>(source.Data + source.Used), Kind->InputSize / 2, Resampler::EMode::Halve);
            Frame.WriteByte = 0;
            Frame.WriteBit = 0;
            VoiceCodec::FPacket* frame = &Frame;
            if (VoiceCodec::Encode(&Codec, &frame) != VoiceCodec::Result_Ok)
                return Ok;
            Write(targets, Bits, Frame.WriteByte, false);
            input = Read(input, Kind->InputSize);
        }
        return Ok;
    }

    VoiceCodec::FPacket Frame = {};                // 0x1c
    VoiceCodec::FCodec* Codec = nullptr;           // 0x34
    s16 Samples[VoiceCodec::FrameSamples] = {};    // 0x40
    u8 Bits[VoiceCodec::FrameBytes] = {};          // 0x180
    Resampler Filter;                              // 0x190
};

class DecodeStream final : public Stream {
public:
    // 8293ea30
    ~DecodeStream() override { VoiceCodec::CloseDecoder(&Codec); }

private:
    // 8293ed50
    s32 Start() override
    {
        SetCodecCallbacks();
        if (VoiceCodec::OpenDecoder(&Codec) != VoiceCodec::Result_Ok) {
            VoiceCodec::CloseDecoder(&Codec);
            return ErrorFail;
        }
        Frame.Samples = Samples;
        Frame.Bits = Bits;
        Frame.BitsCapacity = VoiceCodec::FrameBytes;
        return Ok;
    }

    // 8293edc8
    s32 Run(u32 packets) override
    {
        Targets targets = GetTargets();
        PacketNode* input = Input->First();
        if (!input || !targets.Count)
            return ResultFalse;
        for (; packets && input && targets.Count; packets--) {
            const Packet& source = *input->Item;
            std::memcpy(Bits, source.Data + source.Used, Kind->InputSize);
            Frame.ReadBit = 0;
            Frame.SampleCount = 0;
            Frame.ReadByte = 0;
            Frame.Samples = Samples;
            u8 done = 0;
            do {
                VoiceCodec::FPacket* frame = &Frame;
                VoiceCodec::FDecodedSpectrum* spectrum = nullptr;
                if (VoiceCodec::Decode(&Codec, &frame, &spectrum) != VoiceCodec::Result_Ok)
                    return Ok;
                Frame.Samples += Frame.SampleCount;
                Frame.SampleCount = 0;
                VoiceCodec::GetFrameDone(Codec, &done);
            } while (!done);

            Frame.SampleCount = VoiceCodec::FrameSamples;
            s16 narrow[VoiceCodec::FrameSamples];
            std::memcpy(narrow, Samples, sizeof(narrow));
            Filter.Process(Samples, narrow, VoiceCodec::FrameSamples, Resampler::EMode::Double);
            Write(targets, Samples, WideFrameBytes, true);
            input = Read(input, Frame.ReadByte);
        }
        return Ok;
    }

    VoiceCodec::FPacket Frame = {};       // 0x1c
    VoiceCodec::FCodec* Codec = nullptr;  // 0x34
    s16 Samples[WideFrameSamples] = {};   // 0x40
    u8 Bits[VoiceCodec::FrameBytes] = {}; // 0x2c0
    Resampler Filter;                     // 0x2d0
};
}  // namespace

const Stage EncodeStage = {[]() -> std::unique_ptr<Stream> { return std::make_unique<EncodeStream>(); }, Stage::Encode, WideFrameBytes, WideFrameBytes, FrameBytes};
const Stage DecodeStage = {[]() -> std::unique_ptr<Stream> { return std::make_unique<DecodeStream>(); }, Stage::Decode, FrameBytes, FrameBytes, WideFrameBytes};
}  // namespace XeVoice
