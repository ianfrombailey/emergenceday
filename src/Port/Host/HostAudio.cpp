// the sound calls: voices mixed at 48 khz in blocks of 256 samples, as the console does, and folded to stereo for the
// output of the host. submixes run their effects and pass on what they took in, a stage at a time.
// each voice has its own lock, so the game waits for one voice at most and never for the whole mix. a voice's lock may be held when the
// list's is taken, never the other way round.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "AudioKernels.h"
#include "BinkXdk.h"
#include "I3DL2Reverb.h"
#include "PortAudio.h"
#include "PortCensus.h"
#include "PortLock.h"
#include "XeAudioXdk.h"
#include "Xma.h"
#include <functional>

namespace {

using namespace Xdk;
using port::XmaDecoder;

constexpr s32 Failed = static_cast<s32>(0x80004005);
constexpr u32 MixRate = 48000, BlockSize = XAudioFrame::SamplesPerChannel, NumSpeakers = 6, MaxChannels = 9;
constexpr u8 FirstGameEffect = 0x10;
using FChannels = float[MaxChannels][BlockSize];

// of the list of voices and the registered effects
port::RecursiveLock& Lock()
{
    static port::RecursiveLock lock; // (nothing in it is made or freed on the vita)
    return lock;
}
using FGuard = std::lock_guard<port::RecursiveLock>;

u32 ReadBits(const u8* data, size_t bit, u32 count)
{
    u32 value = 0;
    for (u32 i = 0; i < count; i++, bit++)
        value = value << 1 | (data[bit / 8] >> (7 - bit % 8) & 1);
    return value;
}

// where the frames of a stream begin. the packets say only where their first one is, the lengths lead to the others.
struct FXmaIndex {
    struct FPacket {
        u32 Packet;
        u32 FirstFrame;
        u32 NumFrames;
    };
    std::vector<FPacket> Packets;

    FXmaIndex(const u8* data, u32 size, u32 stream)
    {
        u32 frame = 0;
        for (u32 packet = stream; (packet + 1) * XmaDecoder::PacketSize <= size;) {
            const u8* const start = data + size_t(packet) * XmaDecoder::PacketSize;
            u32 count = 0;
            WalkFrames(start, [&](u32) { count++; });
            Packets.push_back({packet, frame, count});
            frame += count;
            packet += 1 + start[3];
        }
    }
    // the frame that begins at a bit of the wave
    u32 FrameAt(const u8* data, u32 bit) const
    {
        constexpr u32 packetBits = XmaDecoder::PacketSize * 8;
        for (const FPacket& packet : Packets) {
            if (packet.Packet != bit / packetBits)
                continue;
            u32 before = 0;
            WalkFrames(data + size_t(packet.Packet) * XmaDecoder::PacketSize, [&](u32 at) { before += at < bit % packetBits; });
            return packet.FirstFrame + before;
        }
        return 0;
    }
    // the last packet in which a frame begins that comes before this one, but not the first of the wave
    const FPacket* PacketBefore(u32 frame) const
    {
        const FPacket* found = nullptr;
        for (const FPacket& packet : Packets)
            if (packet.NumFrames && packet.FirstFrame >= 1 && packet.FirstFrame <= frame)
                found = &packet;
        return found;
    }

private:
    template <class F>
    static void WalkFrames(const u8* packet, F found)
    {
        constexpr u32 headerBits = 32, lengthBits = 15, end = XmaDecoder::PacketSize * 8, none = 0x7fff;
        const u32 first = ReadBits(packet, 6, lengthBits);
        if (first == none)
            return;
        for (u32 at = headerBits + first; at < end;) {
            found(at);
            const u32 length = at + lengthBits <= end ? ReadBits(packet, at, lengthBits) : 0;
            // the last bit of a frame says whether another one follows in this packet
            if (length <= lengthBits || at + length > end || !ReadBits(packet, at + length - 1, 1))
                return;
            at += length;
        }
    }
};

struct FPacketState {
    const u8* Data = nullptr;
    u32 Size = 0;
    u32 Loops = 0;
    u32 LoopBegin = 0, LoopEnd = 0; // in samples, both ends included. an end of 0 is all of the wave
    uintptr_t Context = 0;
    bool Decoded = false;
    u64 End = 0; // what the voice had made when the last sample of the packet was decoded
    u32 Total = 0; // samples of an xma wave by its frames, 0 until it is asked for
    const struct FLoopWave* Loop = nullptr; // the whole wave decoded once (a short one that loops for good), null for none
};

// where the decoding of a packet stands
struct FDecoding {
    struct FStream {
        std::unique_ptr<XmaDecoder> Decoder;
        u32 NextPacket = 0;
        bool Finished = false;
        std::vector<float> Samples;
        u32 Skip = 0; // samples before the first one of the streams that started later
    };
    std::vector<FStream> Streams;
    u32 Position = 0; // of the next decoded sample
    u32 Discard = 0;  // samples before the one to play from
    bool Stale = false; // the place went on without the decoders (SkipXma): they start again from it
};

struct FRoute {
    u8 Input, Output;
    float Volume;  // the game writes it while the mixer reads
    float Applied; // at the end of the last block
};
struct FOutput {
    XAudioVoice* Target; // null is the speakers
    std::vector<FRoute> Routes;
};

float GSpeakers[NumSpeakers][BlockSize];

}

struct Xdk::XAudioVoice {
    port::RecursiveLock Own;
    std::atomic<s32> References{1};
    u32 Holds = 0;        // by those who go through the voices without the list's lock, which guards it
    bool Orphan = false;  // released, the last hold deletes it
    std::atomic<bool> Gone{false};
    bool IsSubmix = false;
    u8 Stage = 0;
    u32 Channels = 0;
    std::vector<FOutput> Outputs;
    std::vector<XAudioCustomEffect*> Effects;
    std::unique_ptr<FI3DL2Reverb> Reverb;
    FChannels Mix{}; // what a submix took in
    bool Fed = false;    // something was added to it in this block
    u32 UnheardBlocks = 0; // blocks an unheard voice has not been moved on for yet
    bool CutByCap = false; // left out of the last block because more voices played than are decoded
    std::atomic<bool> Speech{false}; // a line of speech: the cap does not count it and never leaves it out
    u32 QuietBlocks = 0; // blocks in a row with nothing coming in
    bool Coarse = false; // too quiet to tell: its decoders make their blocks at half length (XmaDecoder::SetCoarse)
    bool FoldsSpeakers = false; // a submix whose channels go to the speakers one to one (and the ninth to the center)
    bool FoldsNow = false;      // in this block its sources add their speaker channels as two sides, see FoldedEarly
    std::atomic<bool> EffectsIdle{false}; // the game set its effects to change nothing
    u32 IdleBlocks = 0;                   // blocks in a row with the effects idle

    u32 SampleType = 0;
    u32 Rate = MixRate;
    std::vector<u32> StreamChannels;
    u32 MaxPackets = 1;
    void (*OnPacketDone)(const XAudioPacketCallback&) = nullptr;
    void* Context = nullptr;
    std::deque<FPacketState> Queue;
    std::atomic<u32> Queued{0}; // its size, to read without the lock
    size_t DecodeIndex = 0; // the packet that is decoded
    FDecoding State;
    std::vector<float> Samples; // decoded and not played yet
    size_t ReadPosition = 0;
    u32 Fraction = 0; // of a sample, in 2^-32
    u64 Produced = 0, Consumed = 0;
    std::atomic<bool> Running{false};
    std::atomic<float> Ratio{1.f};
    std::atomic<float> Volume{1.f};

    ~XAudioVoice()
    {
        // their memory belongs to the mixer
        for (XAudioCustomEffect* effect : Effects) {
            effect->Release();
            std::free(dynamic_cast<void*>(effect));
        }
    }
};

namespace {

std::vector<XAudioVoice*>& Voices()
{
    static auto& voices = *new std::vector<XAudioVoice*>;
    return voices;
}
std::vector<XAudioEffectRegistration> GEffects;

// the voices of this moment. they are not deleted before this ends
class FHeldVoices {
public:
    explicit FHeldVoices(std::vector<XAudioVoice*>& held) : Held(held)
    {
        const FGuard guard(Lock());
        Held = Voices();
        for (XAudioVoice* voice : Held)
            voice->Holds++;
    }
    ~FHeldVoices()
    {
        {
            const FGuard guard(Lock());
            Held.erase(std::remove_if(Held.begin(), Held.end(), [](XAudioVoice* voice) { return --voice->Holds || !voice->Orphan; }), Held.end());
        }
        for (XAudioVoice* voice : Held)
            delete voice;
        Held.clear();
    }

private:
    std::vector<XAudioVoice*>& Held;
};

// new decoders for a packet that play from a sample. a frame needs only itself and the one before, so they start near it.
FDecoding DecodeFrom(const XAudioVoice& voice, const FPacketState& packet, u32 sample)
{
    FDecoding state;
    const u32 numStreams = static_cast<u32>(voice.StreamChannels.size());
    for (u32 i = 0; i < numStreams; i++)
        state.Streams.push_back({std::make_unique<XmaDecoder>(voice.StreamChannels[i], voice.Rate), i, false, {}});
    state.Discard = sample;
    const u32 frame = (sample + XmaDecoder::Delay) / XmaDecoder::SamplesPerFrame;
    if (frame < 2)
        return state;
    std::vector<FXmaIndex::FPacket> starts;
    u32 base = 0;
    for (u32 i = 0; i < numStreams; i++) {
        const FXmaIndex index(packet.Data, packet.Size, i);
        const FXmaIndex::FPacket* const start = index.PacketBefore(frame - 1);
        if (!start)
            return state;
        starts.push_back(*start);
        // the first frame only fills the overlap, the samples begin with the next one
        base = std::max(base, (start->FirstFrame + 1) * XmaDecoder::SamplesPerFrame - XmaDecoder::Delay);
    }
    if (base > sample)
        return state;
    for (u32 i = 0; i < numStreams; i++) {
        FDecoding::FStream& stream = state.Streams[i];
        stream.Decoder->ResetMidStream();
        stream.NextPacket = starts[i].Packet;
        stream.Skip = base - ((starts[i].FirstFrame + 1) * XmaDecoder::SamplesPerFrame - XmaDecoder::Delay);
    }
    state.Position = base;
    state.Discard = sample - base;
    return state;
}

void StartPacket(XAudioVoice& voice, const FPacketState& packet)
{
    voice.State = voice.SampleType == XAudioSampleTypeXma ? DecodeFrom(voice, packet, 0) : FDecoding();
}
void FinishDecoding(XAudioVoice& voice, FPacketState& packet)
{
    packet.Decoded = true;
    packet.End = voice.Produced;
    if (++voice.DecodeIndex < voice.Queue.size())
        StartPacket(voice, voice.Queue[voice.DecodeIndex]);
}

u32 GetSampleBytes(const XAudioVoice& voice) { return voice.Channels * (voice.SampleType == XAudioSampleTypePcm16 ? 2 : 1); }

// read from the memory of the packet again each time it loops, the owner writes to it while it plays
void DecodePcm(XAudioVoice& voice, FPacketState& packet)
{
    const u32 bytes = GetSampleBytes(voice), total = packet.Size / bytes;
    const u32 count = std::min(total - voice.State.Position, BlockSize);
    const u8* const source = packet.Data + size_t(voice.State.Position) * bytes;
    for (u32 i = 0; i < count * voice.Channels; i++) {
        if (voice.SampleType == XAudioSampleTypePcm16) {
            s16 sample;
            std::memcpy(&sample, source + i * 2, sizeof(sample));
            voice.Samples.push_back(static_cast<float>(sample) / 32768.f);
        } else {
            voice.Samples.push_back((static_cast<float>(source[i]) - 128.f) / 128.f);
        }
    }
    voice.Produced += count;
    voice.State.Position += count;
    if (voice.State.Position < total)
        return;
    voice.State.Position = 0;
    if (!packet.Loops || !total)
        FinishDecoding(voice, packet);
    else if (packet.Loops != XAudioLoopForever)
        packet.Loops--;
}

// one more packet for each stream that ran out, then the samples that all of them have
void DecodeXma(XAudioVoice& voice, FPacketState& packet)
{
    FDecoding& state = voice.State;
    size_t samples = SIZE_MAX;
    bool finished = false;
    for (u32 i = 0; i < state.Streams.size(); i++) {
        FDecoding::FStream& stream = state.Streams[i];
        stream.Decoder->SetCoarse(voice.Coarse);
        for (;;) {
            while (stream.Samples.empty() && !stream.Finished) {
                const size_t at = size_t(stream.NextPacket) * XmaDecoder::PacketSize;
                if (at + XmaDecoder::PacketSize > packet.Size) {
                    stream.Decoder->Flush(stream.Samples);
                    stream.Finished = true;
                    break;
                }
                // (the memory may be the gpu's, which the cpu reads slowly in small pieces)
                alignas(16) u8 bytes[XmaDecoder::PacketSize];
                std::memcpy(bytes, packet.Data + at, sizeof(bytes));
                stream.Decoder->DecodePacket(bytes, stream.Samples);
                // the last byte of the header counts the packets of other streams that follow
                stream.NextPacket += 1 + bytes[3];
            }
            if (!stream.Skip || stream.Samples.empty())
                break;
            const size_t drop = std::min<size_t>(stream.Skip, stream.Samples.size() / voice.StreamChannels[i]);
            stream.Samples.erase(stream.Samples.begin(), stream.Samples.begin() + static_cast<std::ptrdiff_t>(drop * voice.StreamChannels[i]));
            stream.Skip -= static_cast<u32>(drop);
        }
        const size_t ready = stream.Samples.size() / voice.StreamChannels[i];
        samples = std::min(samples, ready);
        finished |= stream.Finished && !ready;
    }
    if (samples == SIZE_MAX)
        samples = 0;

    size_t last = samples;
    bool atLoopEnd = false;
    if (packet.Loops && packet.LoopEnd > packet.LoopBegin && state.Position + samples > packet.LoopEnd) {
        last = packet.LoopEnd + 1 > state.Position ? packet.LoopEnd + 1 - state.Position : 0;
        atLoopEnd = true;
    }
    const size_t first = std::min<size_t>(state.Discard, last), count = last - first, start = voice.Samples.size() / voice.Channels;
    voice.Samples.resize((start + count) * voice.Channels);
    u32 channel = 0;
    for (u32 i = 0; i < state.Streams.size(); i++) {
        const u32 own = voice.StreamChannels[i];
        std::vector<float>& from = state.Streams[i].Samples;
        if (own == voice.Channels) {
            if (count)
                std::memcpy(&voice.Samples[start * own], &from[first * own], count * own * sizeof(float));
            from.erase(from.begin(), from.begin() + static_cast<std::ptrdiff_t>(samples * own));
            break;
        }
        for (size_t s = 0; s < count; s++)
            for (u32 c = 0; c < own; c++)
                voice.Samples[(start + s) * voice.Channels + channel + c] = from[(first + s) * own + c];
        from.erase(from.begin(), from.begin() + static_cast<std::ptrdiff_t>(samples * own));
        channel += own;
    }
    voice.Produced += count;
    state.Discard -= static_cast<u32>(std::min<size_t>(state.Discard, samples));
    state.Position += static_cast<u32>(samples);

    // a wave without samples would loop forever here
    if (packet.Loops && (atLoopEnd || (finished && state.Position))) {
        if (packet.Loops != XAudioLoopForever)
            packet.Loops--;
        voice.State = DecodeFrom(voice, packet, packet.LoopBegin);
    } else if (finished) {
        FinishDecoding(voice, packet);
    }
}

// a short wave that loops for good (the ambiences: a hum, a drip, a fire) is decoded once, when it is first given to a voice,
// and every voice that plays it reads the samples from there: a heard loop cost the decoder as much as a line of speech, all
// the time. kept by the wave's memory, its size and its first bytes. EDAY_LOOP_CACHE_MB=n megabytes of samples in all (6), 0
// for none; EDAY_LOOP_SECONDS=n: the longest wave kept (3)
struct FLoopWave {
    std::vector<float> Samples; // every channel of a sample after the other
    u32 Count = 0;              // samples
    u32 Size = 0;
    u64 Head = 0;
};
std::mutex GLoopLock;
std::unordered_map<const u8*, std::unique_ptr<FLoopWave>> GLoopWaves;
size_t GLoopBytes;
std::atomic<u32> GLoopServed{0};

const FLoopWave* LoopOf(XAudioVoice& voice, const FPacketState& packet)
{
    static const size_t most = static_cast<size_t>(std::getenv("EDAY_LOOP_CACHE_MB") ? std::atoi(std::getenv("EDAY_LOOP_CACHE_MB")) : 6) * 1024 * 1024;
    static const u32 seconds = std::getenv("EDAY_LOOP_SECONDS") ? static_cast<u32>(std::atoi(std::getenv("EDAY_LOOP_SECONDS"))) : 3;
    if (!most || voice.SampleType != XAudioSampleTypeXma || packet.Loops != XAudioLoopForever || !packet.Data || packet.Size < 64 || !voice.Channels)
        return nullptr;
    u64 head;
    std::memcpy(&head, packet.Data + 8, sizeof(head));
    const std::lock_guard<std::mutex> guard(GLoopLock);
    if (const auto found = GLoopWaves.find(packet.Data); found != GLoopWaves.end())
        return found->second->Size == packet.Size && found->second->Head == head && found->second->Count ? found->second.get() : nullptr;
    // (how long it is, by its frames, before anything is decoded)
    const FXmaIndex index(packet.Data, packet.Size, 0);
    u32 frames = 0;
    for (const FXmaIndex::FPacket& part : index.Packets)
        frames += part.NumFrames;
    const size_t bytes = size_t(frames) * XmaDecoder::SamplesPerFrame * voice.Channels * sizeof(float);
    if (!frames || frames * XmaDecoder::SamplesPerFrame > seconds * voice.Rate || GLoopBytes + bytes > most)
        return nullptr;
    // decoded by a voice of its own with the same streams, once through
    const std::unique_ptr<XAudioVoice> once = std::make_unique<XAudioVoice>();
    once->SampleType = voice.SampleType;
    once->Rate = voice.Rate;
    once->Channels = voice.Channels;
    once->StreamChannels = voice.StreamChannels;
    FPacketState whole = packet;
    whole.Loops = 0;
    whole.Decoded = false;
    once->Queue.push_back(whole);
    StartPacket(*once, once->Queue.front());
    for (u32 turns = 0; !once->Queue.front().Decoded && turns < frames * 4 + 64; turns++)
        DecodeXma(*once, once->Queue.front());
    std::unique_ptr<FLoopWave> made = std::make_unique<FLoopWave>();
    made->Size = packet.Size;
    made->Head = head;
    if (once->Queue.front().Decoded) {
        made->Samples.swap(once->Samples);
        made->Count = static_cast<u32>(made->Samples.size() / voice.Channels);
        GLoopBytes += made->Samples.size() * sizeof(float);
    }
    // (one that did not come to its end is kept empty, so that it is not tried again)
    const FLoopWave* const kept = made->Count ? made.get() : nullptr;
    GLoopWaves[packet.Data] = std::move(made);
    return kept;
}

// a block of a kept loop's samples for a voice, its place going round the loop
void ServeLoop(XAudioVoice& voice, FPacketState& packet)
{
    const FLoopWave& wave = *packet.Loop;
    FDecoding& state = voice.State;
    const u32 begin = packet.LoopEnd > packet.LoopBegin && packet.LoopBegin < wave.Count ? packet.LoopBegin : 0;
    const u32 end = packet.LoopEnd > packet.LoopBegin ? std::min(packet.LoopEnd + 1, wave.Count) : wave.Count;
    state.Stale = false;
    state.Discard = 0;
    if (state.Position >= end)
        state.Position = begin;
    const u32 count = std::min<u32>(end - state.Position, BlockSize);
    const float* const from = wave.Samples.data() + size_t(state.Position) * voice.Channels;
    voice.Samples.insert(voice.Samples.end(), from, from + size_t(count) * voice.Channels);
    voice.Produced += count;
    state.Position += count;
    GLoopServed.fetch_add(1, std::memory_order_relaxed);
}

// a voice nobody hears does not decode: its place in the wave goes on and silence stands for the samples. most of the voices that
// play are of that kind (far ambient sounds), and the decoder is the mixer's largest cost. EDAY_DECODE_UNHEARD: all decode
bool SkipsUnheard()
{
    static const bool off = std::getenv("EDAY_DECODE_UNHEARD") != nullptr;
    return !off;
}
void SkipXma(XAudioVoice& voice, FPacketState& packet)
{
    FDecoding& state = voice.State;
    if (!packet.Total) {
        const FXmaIndex index(packet.Data, packet.Size, 0);
        u32 frames = 0;
        for (const FXmaIndex::FPacket& part : index.Packets)
            frames += part.NumFrames;
        packet.Total = std::max<u32>(frames * XmaDecoder::SamplesPerFrame, 1);
    }
    state.Stale = true;
    state.Streams.clear();
    u32 end = packet.Total;
    if (packet.Loops && packet.LoopEnd > packet.LoopBegin)
        end = std::min(end, packet.LoopEnd + 1);
    const u32 samples = std::min<u32>(end > state.Position ? end - state.Position : 0, BlockSize);
    const u32 first = std::min(state.Discard, samples), count = samples - first;
    voice.Samples.resize(voice.Samples.size() + size_t(count) * voice.Channels);
    voice.Produced += count;
    state.Discard -= first;
    state.Position += samples;
    if (state.Position < end)
        return;
    if (packet.Loops) {
        if (packet.Loops != XAudioLoopForever)
            packet.Loops--;
        state.Position = packet.LoopBegin < end ? packet.LoopBegin : 0;
        state.Discard = 0;
    } else {
        FinishDecoding(voice, packet);
    }
}

std::atomic<u32> GMixedBlocks, GMixedVoices, GHeardVoices, GSkippedVoices, GMixMicros, GDecodeMicros, GSubmixMicros;
// voices the cap on decoded voices left out, of them those that were said or fired once (not loops), and blocks faded to nothing
std::atomic<u32> GCutVoices, GCutOnce, GFadedOut;
// heard voices that carry speech
std::atomic<u32> GSpeechVoices;
u32 MicrosSince(std::chrono::steady_clock::time_point start)
{
    return static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
}

void RetirePackets(XAudioVoice& voice)
{
    while (!voice.Queue.empty() && voice.Queue.front().Decoded && voice.Consumed >= voice.Queue.front().End) {
        const uintptr_t context = voice.Queue.front().Context;
        voice.Queue.pop_front();
        voice.Queued.store(static_cast<u32>(voice.Queue.size()), std::memory_order_release);
        voice.DecodeIndex--;
        if (voice.OnPacketDone)
            voice.OnPacketDone({voice.Context, context});
    }
}

// a cubic through four samples around a place, t of the way from the second to the third
template <class T, class F> T Cubic(T p0, T p1, T p2, T p3, T t, F times)
{
    const T cube = times(p1 - p2, 3.f) + p3 - p0;
    const T square = times(p0, 2.f) - times(p1, 5.f) + times(p2, 4.f) - p3 + t * cube;
    return p1 + times(t, 0.5f) * (p2 - p0 + t * square);
}
float CubicOne(float p0, float p1, float p2, float p3, float t)
{
    return Cubic(p0, p1, p2, p3, t, [](float a, float b) { return a * b; });
}
float32x4_t CubicFour(const float32x4_t (&rows)[4], float32x4_t t)
{
    // each row has the four samples of one place
    const float32x4x2_t a = vtrnq_f32(rows[0], rows[1]), b = vtrnq_f32(rows[2], rows[3]);
    const float32x4_t p0 = vcombine_f32(vget_low_f32(a.val[0]), vget_low_f32(b.val[0])), p1 = vcombine_f32(vget_low_f32(a.val[1]), vget_low_f32(b.val[1]));
    const float32x4_t p2 = vcombine_f32(vget_high_f32(a.val[0]), vget_high_f32(b.val[0])), p3 = vcombine_f32(vget_high_f32(a.val[1]), vget_high_f32(b.val[1]));
    return Cubic(p0, p1, p2, p3, t, [](float32x4_t v, float by) { return vmulq_n_f32(v, by); });
}

// a block at the rate of the mix. false when there is nothing to play or nobody hears it, the voice goes on all the same
// (blocks: how many blocks' worth of time passes at once, for a voice nobody hears)
bool Resample(XAudioVoice& voice, FChannels& out, bool isHeard, u32 blocks = 1)
{
    const u32 span = BlockSize * blocks;
    const u32 channels = voice.Channels;
    const u64 step = static_cast<u64>(static_cast<double>(voice.Rate) * voice.Ratio.load(std::memory_order_relaxed) / MixRate * 4294967296.0);
    const auto placeOf = [&](u32 i) { return voice.ReadPosition + static_cast<size_t>((voice.Fraction + step * i) >> 32); };
    const size_t wanted = placeOf(span - 1) + 3;
    while (voice.Samples.size() / channels < wanted && voice.DecodeIndex < voice.Queue.size()) {
        CENSUS_SCOPE("audio/mix", "samples decoded");
        FPacketState& packet = voice.Queue[voice.DecodeIndex];
        if (voice.SampleType != XAudioSampleTypeXma) {
            DecodePcm(voice, packet);
        } else if (!isHeard && SkipsUnheard()) {
            SkipXma(voice, packet);
        } else if (packet.Loop) {
            // (after a stretch unheard the place is the skip's own: the same count of samples, so it is the loop's too)
            ServeLoop(voice, packet);
        } else {
            const auto start = std::chrono::steady_clock::now();
            if (voice.State.Stale)
                voice.State = DecodeFrom(voice, packet, voice.State.Position + voice.State.Discard);
            DecodeXma(voice, packet);
            GDecodeMicros.fetch_add(MicrosSince(start), std::memory_order_relaxed);
        }
    }
    const size_t available = voice.Samples.size() / channels;
    u32 count = span;
    while (count && placeOf(count - 1) >= available)
        count--;

    if (isHeard && count) {
        CENSUS_SCOPE("audio/mix", "voices brought to the rate of the mix");
        const float* const samples = voice.Samples.data();
        if (step == u64(1) << 32 && !voice.Fraction) {
            const float* from = samples + voice.ReadPosition * channels;
            if (channels == 1)
                std::memcpy(out[0], from, count * sizeof(float));
            else
                for (u32 i = 0; i < count; i++, from += channels)
                    for (u32 c = 0; c < channels; c++)
                        out[c][i] = from[c];
        } else {
            // the places with a sample before them and two behind
            u32 first = 0, last = count;
            while (first < count && !placeOf(first))
                first++;
            while (last > first && placeOf(last - 1) + 2 >= available)
                last--;
            const auto partOf = [&](u32 i) { return static_cast<float>(static_cast<u32>(voice.Fraction + step * i)) * (1.f / 4294967296.f); };
            const auto one = [&](u32 i) {
                const size_t at = placeOf(i);
                for (u32 c = 0; c < channels; c++) {
                    const auto sample = [&](size_t index) { return index < available ? samples[index * channels + c] : 0.f; };
                    out[c][i] = CubicOne(at ? sample(at - 1) : sample(at), sample(at), sample(at + 1), sample(at + 2), partOf(i));
                }
            };
            u32 i = 0;
            for (; i < first; i++)
                one(i);
            if (channels <= 2) {
                // (the place runs on by the step, it is not worked out anew for each sample)
                u64 at = voice.Fraction + step * i;
                const float* const base = samples + voice.ReadPosition * channels;
                alignas(16) u32 parts[4];
                // a voice too quiet to tell (Coarse) goes by a straight line between two samples, the others by a curve
                // through four
                for (; voice.Coarse && i + 4 <= last; i += 4) {
                    float32x4_t from[4];
                    for (u32 k = 0; k < 4; k++, at += step) {
                        parts[k] = static_cast<u32>(at);
                        from[k] = channels == 1 ? vcombine_f32(vld1_f32(base + (at >> 32)), vdup_n_f32(0.f)) : vld1q_f32(base + (at >> 32) * 2);
                    }
                    const float32x4_t t = vcvtq_n_f32_u32(vld1q_u32(parts), 32);
                    if (channels == 1) {
                        // here, next of each place
                        const float32x4x2_t both = vuzpq_f32(vcombine_f32(vget_low_f32(from[0]), vget_low_f32(from[1])),
                                                             vcombine_f32(vget_low_f32(from[2]), vget_low_f32(from[3])));
                        vst1q_f32(out[0] + i, vmlaq_f32(both.val[0], vsubq_f32(both.val[1], both.val[0]), t));
                    } else {
                        // left here, right here, left next, right next of each place
                        const float32x4x2_t x = vtrnq_f32(from[0], from[1]), y = vtrnq_f32(from[2], from[3]);
                        const float32x4_t left0 = vcombine_f32(vget_low_f32(x.val[0]), vget_low_f32(y.val[0])), left1 = vcombine_f32(vget_high_f32(x.val[0]), vget_high_f32(y.val[0]));
                        const float32x4_t right0 = vcombine_f32(vget_low_f32(x.val[1]), vget_low_f32(y.val[1])), right1 = vcombine_f32(vget_high_f32(x.val[1]), vget_high_f32(y.val[1]));
                        vst1q_f32(out[0] + i, vmlaq_f32(left0, vsubq_f32(left1, left0), t));
                        vst1q_f32(out[1] + i, vmlaq_f32(right0, vsubq_f32(right1, right0), t));
                    }
                }
                for (; i + 4 <= last; i += 4) {
                    float32x4_t left[4], right[4];
                    for (u32 k = 0; k < 4; k++, at += step) {
                        const float* const from = base + (static_cast<ptrdiff_t>(at >> 32) - 1) * static_cast<ptrdiff_t>(channels);
                        parts[k] = static_cast<u32>(at);
                        if (channels == 1) {
                            left[k] = vld1q_f32(from);
                        } else {
                            const float32x4x2_t both = vld2q_f32(from);
                            left[k] = both.val[0];
                            right[k] = both.val[1];
                        }
                    }
                    const float32x4_t t = vcvtq_n_f32_u32(vld1q_u32(parts), 32);
                    vst1q_f32(out[0] + i, CubicFour(left, t));
                    if (channels == 2)
                        vst1q_f32(out[1] + i, CubicFour(right, t));
                }
            }
            for (; i < count; i++)
                one(i);
        }
        for (u32 c = 0; c < channels; c++)
            std::fill(out[c] + count, out[c] + BlockSize, 0.f);
    }
    if (count) {
        const u64 end = voice.Fraction + step * count;
        const size_t whole = static_cast<size_t>(end >> 32);
        voice.Fraction = static_cast<u32>(end);
        voice.ReadPosition += whole;
        voice.Consumed = std::min<u64>(voice.Consumed + whole, voice.Produced);
    }
    // played samples leave now and then, the one before the place is still needed
    if (const size_t played = std::min(voice.ReadPosition, voice.Samples.size() / channels); played >= 4096) {
        voice.Samples.erase(voice.Samples.begin(), voice.Samples.begin() + static_cast<std::ptrdiff_t>((played - 1) * channels));
        voice.ReadPosition -= played - 1;
    }
    RetirePackets(voice);
    return isHeard && count;
}

float LoadVolume(const FRoute& route)
{
    float volume;
    __atomic_load(&route.Volume, &volume, __ATOMIC_RELAXED);
    return volume;
}
bool IsHeard(const XAudioVoice& voice)
{
    const float gain = voice.Volume.load(std::memory_order_relaxed);
    for (const FOutput& output : voice.Outputs)
        for (const FRoute& route : output.Routes)
            if (route.Applied != 0.f || LoadVolume(route) * gain != 0.f)
                return true;
    return false;
}

// the volume of its loudest connection, 0 when nothing of it arrives anywhere
float LoudestRoute(const XAudioVoice& voice)
{
    const float gain = std::fabs(voice.Volume.load(std::memory_order_relaxed));
    float loudest = 0.f;
    for (const FOutput& output : voice.Outputs)
        for (const FRoute& route : output.Routes)
            loudest = std::max(loudest, std::max(std::fabs(route.Applied), std::fabs(LoadVolume(route)) * gain));
    return loudest;
}

// (toSilence: the voice is about to be left out, its block goes down to nothing so that it does not end in a step)
// the speakers end as two sides (FoldToStereo), and until then a sound was carried on six channels: a voice added itself to
// each, the submix added each to the speakers. while a submix's effects change nothing and its speaker channels all leave at one
// volume, the same sum is reached by adding a voice to the two sides at once, each speaker's volume times its share of the side.
// the channel of the low tones has no share and is left out, as the fold leaves it out. EDAY_AUDIO_FOLD_LATE=1: never
constexpr float FoldPart = 0.70710678f;
constexpr u32 CenterVoiceChannel = 8;
std::atomic<u32> GFoldedBlocks{0};
std::atomic<u32> GCoarseVoices{0};

bool FoldsEarly()
{
    static const bool late = std::getenv("EDAY_AUDIO_FOLD_LATE") != nullptr;
    return !late;
}

// the share of a submix channel in the left and the right side, false for one that is not a speaker's
bool SideShares(u32 channel, float& left, float& right)
{
    switch (channel) {
    case 0: left = 1.f, right = 0.f; return true;
    case 1: left = 0.f, right = 1.f; return true;
    case 2: case CenterVoiceChannel: left = right = FoldPart; return true;
    case 3: left = right = 0.f; return true;
    case 4: left = FoldPart, right = 0.f; return true;
    case 5: left = 0.f, right = FoldPart; return true;
    default: return false;
    }
}

void AddRamped(float* to, const float* from, float before, float target)
{
    static constexpr float counts[4] = {1.f, 2.f, 3.f, 4.f};
    if (before == target) {
        if (target != 0.f)
            port::audio::AddScaled(to, from, target, BlockSize);
        return;
    }
    const float step = (target - before) / BlockSize;
    float32x4_t volume = vmlaq_n_f32(vdupq_n_f32(before), vld1q_f32(counts), step);
    const float32x4_t four = vdupq_n_f32(step * 4.f);
    for (u32 i = 0; i < BlockSize; i += 4) {
        vst1q_f32(to + i, vmlaq_f32(vld1q_f32(to + i), vld1q_f32(from + i), volume));
        volume = vaddq_f32(volume, four);
    }
}

// inputs: the channels of the voice that are added at all (a bit each)
void AddToOutputs(XAudioVoice& voice, const FChannels& samples, u32 channels, bool toSilence = false, u32 inputs = ~0u)
{
    CENSUS_SCOPE("audio/mix", "voices added to their outputs");
    static constexpr float counts[4] = {1.f, 2.f, 3.f, 4.f};
    const float gain = voice.Volume.load(std::memory_order_relaxed);
    for (FOutput& output : voice.Outputs) {
        float (*const mix)[BlockSize] = output.Target ? output.Target->Mix : GSpeakers;
        const u32 numOutputs = output.Target ? output.Target->Channels : NumSpeakers;
        const bool folds = output.Target && output.Target->FoldsNow;
        // (the two sides of each of the voice's channels, at the block's start and at its end)
        float sides[MaxChannels][4] = {};
        u32 folded = 0;
        for (FRoute& route : output.Routes) {
            // a new volume is reached over the block
            const float before = route.Applied, target = toSilence ? 0.f : LoadVolume(route) * gain, step = (target - before) / BlockSize;
            route.Applied = target;
            if ((before == 0.f && target == 0.f) || route.Input >= channels || route.Output >= numOutputs || !(inputs >> route.Input & 1))
                continue;
            if (float left, right; folds && route.Input < MaxChannels && SideShares(route.Output, left, right)) {
                float* const side = sides[route.Input];
                side[0] += before * left;
                side[1] += target * left;
                side[2] += before * right;
                side[3] += target * right;
                folded |= 1u << route.Input;
                continue;
            }
            float* const to = mix[route.Output];
            const float* const from = samples[route.Input];
            if (output.Target)
                output.Target->Fed = true;
            if (before == target) {
                port::audio::AddScaled(to, from, target, BlockSize);
                continue;
            }
            float32x4_t volume = vmlaq_n_f32(vdupq_n_f32(before), vld1q_f32(counts), step);
            const float32x4_t four = vdupq_n_f32(step * 4.f);
            for (u32 i = 0; i < BlockSize; i += 4) {
                vst1q_f32(to + i, vmlaq_f32(vld1q_f32(to + i), vld1q_f32(from + i), volume));
                volume = vaddq_f32(volume, four);
            }
        }
        for (u32 input = 0; folded >> input; input++) {
            if (!(folded >> input & 1))
                continue;
            const float* const side = sides[input];
            if (side[0] != 0.f || side[1] != 0.f) {
                AddRamped(mix[0], samples[input], side[0], side[1]);
                output.Target->Fed = true;
            }
            if (side[2] != 0.f || side[3] != 0.f) {
                AddRamped(mix[1], samples[input], side[2], side[3]);
                output.Target->Fed = true;
            }
        }
    }
}

// whether a submix takes its sources as two sides in this block: its effects have changed nothing for a while (a new setting
// comes in over a block) and every speaker channel leaves it at the same volume, which is not on its way anywhere
bool FoldsThisBlock(XAudioVoice& voice)
{
    voice.IdleBlocks = voice.EffectsIdle.load(std::memory_order_relaxed) ? voice.IdleBlocks + 1 : 0;
    if (!voice.FoldsSpeakers || voice.IdleBlocks < 8 || !FoldsEarly())
        return false;
    const float gain = voice.Volume.load(std::memory_order_relaxed);
    for (const FOutput& output : voice.Outputs) {
        if (output.Target)
            continue;
        for (const FRoute& route : output.Routes)
            if (route.Applied != output.Routes.front().Applied || LoadVolume(route) * gain != route.Applied)
                return false;
    }
    return true;
}

void MixSubmix(XAudioVoice& voice)
{
    // a submix that nothing has fed for a third of a second has nothing left to say: its effects and its sends are passed over
    // (the reverb knows itself when its tail is over). EDAY_MIX_QUIET_SUBMIXES: all of them every block
    static const bool all = std::getenv("EDAY_MIX_QUIET_SUBMIXES") != nullptr;
    voice.QuietBlocks = voice.Fed ? 0 : voice.QuietBlocks + 1;
    if (!all && !voice.Reverb && voice.QuietBlocks > 64)
        return;
    if (voice.Reverb) {
        // the reverb gives two channels, they go to the front speakers at the volume of their connections
        if (!voice.Reverb->IsActive())
            return;
        float send[BlockSize * 2], wet[BlockSize * 2] = {};
        for (u32 i = 0; i < BlockSize; i++)
            send[i * 2] = send[i * 2 + 1] = voice.Mix[0][i];
        voice.Reverb->Process(send, wet, BlockSize);
        FChannels& out = voice.Mix;
        for (u32 i = 0; i < BlockSize; i++) {
            out[0][i] = wet[i * 2];
            out[1][i] = wet[i * 2 + 1];
        }
        AddToOutputs(voice, out, 2);
        return;
    }
    // (effects that change nothing are not run: the equalizer went over every sample of nine channels to leave it as it was)
    if (voice.IdleBlocks < 8 || !FoldsEarly())
        for (XAudioCustomEffect* effect : voice.Effects) {
            XAudioFrame frame = {static_cast<u8>(voice.Channels), voice.Mix[0]};
            effect->Process(&frame, &frame);
        }
    if (voice.FoldsNow) {
        // the two sides are in the first two channels; of the others only those that are no speaker's hold anything
        GFoldedBlocks.fetch_add(1, std::memory_order_relaxed);
        u32 inputs = 3;
        for (u32 channel = 0; channel < voice.Channels; channel++)
            if (float left, right; !SideShares(channel, left, right))
                inputs |= 1u << channel;
        AddToOutputs(voice, voice.Mix, voice.Channels, false, inputs);
        return;
    }
    AddToOutputs(voice, voice.Mix, voice.Channels);
}

// the center and the surrounds go to both sides 3 db down, scaled so that all of them fit
void FoldToStereo(const float (&mix)[NumSpeakers][BlockSize], float (&out)[BlockSize * 2])
{
    constexpr float part = 0.70710678f, scale = 1.f / (1.f + 2.f * part);
    const float32x4_t most = vdupq_n_f32(1.f), least = vdupq_n_f32(-1.f);
    for (u32 i = 0; i < BlockSize; i += 4) {
        const float32x4_t center = vmulq_n_f32(vld1q_f32(mix[2] + i), part);
        const auto side = [&](u32 front, u32 rear) {
            const float32x4_t sum = vmlaq_n_f32(vaddq_f32(vld1q_f32(mix[front] + i), center), vld1q_f32(mix[rear] + i), part);
            return vmaxq_f32(vminq_f32(vmulq_n_f32(sum, scale), most), least);
        };
        float32x4x2_t both;
        both.val[0] = side(0, 4);
        both.val[1] = side(1, 5);
        vst2q_f32(out + i * 2, both);
    }
}

void MixBlock(float (&out)[BlockSize * 2])
{
    struct FTimed {
        std::chrono::steady_clock::time_point Start = std::chrono::steady_clock::now();
        ~FTimed()
        {
            GMixMicros.fetch_add(static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - Start).count()),
                                 std::memory_order_relaxed);
            GMixedBlocks.fetch_add(1, std::memory_order_relaxed);
        }
    } timed;
    static auto& held = *new std::vector<XAudioVoice*>;
    const FHeldVoices holds(held);
    std::memset(GSpeakers, 0, sizeof(GSpeakers));
    u8 lastStage = 0;
    // (a submix's sums belong to this thread alone)
    for (XAudioVoice* voice : held) {
        if (voice->IsSubmix) {
            voice->Fed = false;
            voice->FoldsNow = FoldsThisBlock(*voice);
            std::memset(voice->Mix, 0, sizeof(voice->Mix));
            lastStage = std::max(lastStage, voice->Stage);
        }
    }
    // a decoded voice costs about 0.4 ms a block on the console: past so many, the least of them are treated as unheard.
    // what is said or fired once counts four times as loud as a loop (the ambience goes first, a line of speech last), and a voice
    // that played in the last block counts half as loud again, so that two of a kind do not take turns. EDAY_MAX_VOICES=n, 0 for all.
    // speech stands outside the cap: a line under gunfire is the quietest thing playing and the one a player misses.
    // EDAY_SPEECH_IN_CAP=1: speech is ranked with the rest
    static const bool speechInCap = std::getenv("EDAY_SPEECH_IN_CAP") != nullptr;
    const auto isKept = [](const XAudioVoice& voice) { return !speechInCap && voice.Speech.load(std::memory_order_relaxed); };
    static const u32 mostVoices = std::getenv("EDAY_MAX_VOICES") ? static_cast<u32>(std::atoi(std::getenv("EDAY_MAX_VOICES"))) : 10;
    const auto weightOf = [](XAudioVoice& voice) {
        const float level = LoudestRoute(voice);
        const bool loops = !voice.Queue.empty() && voice.Queue.front().Loops != 0;
        return level * (loops ? 1.f : 4.f) * (voice.CutByCap ? 1.f : 1.5f);
    };
    float least = 0.f;
    if (mostVoices) {
        static auto& weights = *new std::vector<float>;
        weights.clear();
        for (XAudioVoice* voice : held)
            if (!voice->IsSubmix && voice->Running.load(std::memory_order_acquire) && voice->SampleType == XAudioSampleTypeXma && !isKept(*voice)) {
                const FGuard guard(voice->Own);
                if (const float weight = weightOf(*voice); weight > 0.f)
                    weights.push_back(weight);
            }
        if (weights.size() > mostVoices) {
            std::nth_element(weights.begin(), weights.begin() + (mostVoices - 1), weights.end(), std::greater<float>());
            least = weights[mostVoices - 1];
        }
    }
    for (XAudioVoice* voice : held) {
        if (voice->IsSubmix || !voice->Running.load(std::memory_order_acquire))
            continue;
        const FGuard guard(voice->Own);
        CENSUS_ADD("audio/mix", "voices that play", 1);
        FChannels samples;
        const bool isXma = voice->SampleType == XAudioSampleTypeXma;
        const bool isCut = isXma && least > 0.f && !isKept(*voice) && weightOf(*voice) < least;
        GSpeechVoices.fetch_add(isXma && voice->Speech.load(std::memory_order_relaxed) && IsHeard(*voice), std::memory_order_relaxed);
        // a voice that sounded in the last block and is left out from now on plays one more block, down to nothing; one that comes
        // back starts from nothing (its routes are at 0) and is up within a block. without both, every change was a step: a pop
        bool sounds = false;
        for (const FOutput& output : voice->Outputs)
            for (const FRoute& route : output.Routes)
                sounds = sounds || route.Applied != 0.f;
        const bool fadesOut = isCut && sounds && IsHeard(*voice);
        voice->CutByCap = isCut;
        GCutVoices.fetch_add(isCut, std::memory_order_relaxed);
        GCutOnce.fetch_add(isCut && !(!voice->Queue.empty() && voice->Queue.front().Loops != 0), std::memory_order_relaxed);
        GFadedOut.fetch_add(fadesOut, std::memory_order_relaxed);
        const bool isHeard = IsHeard(*voice) && (!isCut || fadesOut);
        // a voice under a sixth of full volume that is no speech is decoded at half its band: under the louder ones the
        // upper half is not told apart. EDAY_XMA_COARSE=0: never, 2: every voice (to hear what it does)
        static const int coarseMode = std::getenv("EDAY_XMA_COARSE") ? std::atoi(std::getenv("EDAY_XMA_COARSE")) : 1;
        voice->Coarse = isXma && (coarseMode == 2 || (coarseMode == 1 && !voice->Speech.load(std::memory_order_relaxed) && LoudestRoute(*voice) < 0.16f));
        GCoarseVoices.fetch_add(isHeard && voice->Coarse, std::memory_order_relaxed);
        GMixedVoices.fetch_add(1, std::memory_order_relaxed);
        GHeardVoices.fetch_add(isHeard, std::memory_order_relaxed);
        const bool skips = isXma && SkipsUnheard();
        GSkippedVoices.fetch_add(!isHeard && skips, std::memory_order_relaxed);
        // a voice nobody hears is moved on once in eight blocks, for all eight: most of the playing voices are of that kind, and the
        // walk over them was the mixer's largest part. its packets end up to 43 ms late
        if (!isHeard && skips && voice->Running) {
            if (isCut)
                for (FOutput& output : voice->Outputs)
                    for (FRoute& route : output.Routes)
                        route.Applied = 0.f;
            if (++voice->UnheardBlocks >= 8) {
                Resample(*voice, samples, false, voice->UnheardBlocks);
                voice->UnheardBlocks = 0;
            }
            continue;
        }
        if (voice->UnheardBlocks && voice->Running) {
            Resample(*voice, samples, false, voice->UnheardBlocks);
            voice->UnheardBlocks = 0;
        }
        if (voice->Running && Resample(*voice, samples, isHeard))
            AddToOutputs(*voice, samples, voice->Channels, fadesOut);
    }
    const auto submixStart = std::chrono::steady_clock::now();
    for (u32 stage = 0; stage <= lastStage; stage++) {
        for (XAudioVoice* voice : held) {
            if (!voice->IsSubmix || voice->Stage != stage)
                continue;
            CENSUS_SCOPE("audio/mix", "submixes and their effects");
            const FGuard guard(voice->Own);
            if (!voice->Gone)
                MixSubmix(*voice);
        }
    }
    GSubmixMicros.fetch_add(MicrosSince(submixStart), std::memory_order_relaxed);
    FoldToStereo(GSpeakers, out);
}

// the host asks for any number of samples
void Render(float* samples, int frames, void*)
{
    static float block[BlockSize * 2];
    static u32 left = 0;
    // dev aids: EDAY_AUDIO_DUMP keeps the output as raw stereo floats, EDAY_MUTE plays silence
    static std::FILE* const dump = std::getenv("EDAY_AUDIO_DUMP") ? std::fopen(std::getenv("EDAY_AUDIO_DUMP"), "wb") : nullptr;
    static const bool mute = std::getenv("EDAY_MUTE") != nullptr;
    float* const start = samples;
    for (u32 wanted = static_cast<u32>(frames); wanted;) {
        if (!left) {
            MixBlock(block);
            left = BlockSize;
        }
        const u32 count = std::min(left, wanted);
        std::memcpy(samples, block + (BlockSize - left) * 2, count * 2 * sizeof(float));
        samples += count * 2;
        left -= count;
        wanted -= count;
    }
    if (dump)
        std::fwrite(start, sizeof(float) * 2, static_cast<size_t>(frames), dump);
    if (mute)
        std::memset(start, 0, sizeof(float) * 2 * static_cast<size_t>(frames));
}
void StartOutput()
{
    static const bool started = port::StartAudio(static_cast<int>(MixRate), Render, nullptr);
    static_cast<void>(started);
}

void SetOutputs(XAudioVoice& voice, const XAudioVoiceOutput* outputs, u32 count)
{
    voice.Outputs.clear();
    if (!outputs && !voice.IsSubmix) {
        // a source without a list goes to the speakers: one channel to both sides, else each channel to its own
        FOutput speakers = {nullptr, {}};
        for (u8 i = 0; i < std::max<u32>(voice.Channels, 2) && i < NumSpeakers; i++)
            speakers.Routes.push_back({voice.Channels == 1 ? u8(0) : i, i, 1.f, 0.f});
        voice.Outputs.push_back(std::move(speakers));
        return;
    }
    for (u32 i = 0; i < count; i++) {
        FOutput output = {outputs[i].Voice, {}};
        for (u32 e = 0; e < outputs[i].EntryCount; e++) {
            const XAudioChannelMapEntry& entry = outputs[i].Entries[e];
            output.Routes.push_back({entry.Input, entry.Output, entry.Volume, 0.f});
        }
        voice.Outputs.push_back(std::move(output));
    }
    // the shape FoldsThisBlock asks for: one list to the speakers, each channel to the speaker of its number and the ninth to
    // the center, and no speaker channel going anywhere else
    voice.FoldsSpeakers = false;
    if (voice.IsSubmix && voice.Channels == MaxChannels) {
        u32 toSpeakers = 0;
        bool fits = true;
        for (const FOutput& output : voice.Outputs)
            for (const FRoute& route : output.Routes) {
                float left, right;
                const bool isSpeakers = SideShares(route.Input, left, right);
                if (!output.Target)
                    fits = fits && isSpeakers && route.Output == (route.Input == CenterVoiceChannel ? 2 : route.Input);
                else
                    fits = fits && !isSpeakers;
                toSpeakers += !output.Target;
            }
        voice.FoldsSpeakers = fits && toSpeakers > 0;
    }
}

void AddEffect(XAudioVoice& voice, const XAudioEffect& effect)
{
    if (effect.Id == XAudioEffectReverb) {
        voice.Reverb = std::make_unique<FI3DL2Reverb>(static_cast<int>(MixRate));
        return;
    }
    const size_t index = static_cast<size_t>(effect.Id) - FirstGameEffect;
    if (index >= GEffects.size())
        return;
    u32 size = 0;
    XAudioCustomEffect* made = nullptr;
    if (GEffects[index].QuerySize(&effect, size) >= 0) {
        void* const memory = std::malloc(size);
        if (GEffects[index].Create(&effect, memory, made) >= 0 && made)
            voice.Effects.push_back(made);
        else
            std::free(memory);
    }
}

void Enqueue(XAudioVoice& voice, const FPacketState& packet)
{
    voice.Queue.push_back(packet);
    voice.Queued.store(static_cast<u32>(voice.Queue.size()), std::memory_order_release);
    if (voice.DecodeIndex + 1 == voice.Queue.size())
        StartPacket(voice, voice.Queue.back());
}
void AddVoice(XAudioVoice* voice) { Voices().push_back(voice); }

// stops at once and hands every packet back
void Flush(XAudioVoice& voice)
{
    voice.Running = false;
    std::deque<FPacketState> dropped;
    dropped.swap(voice.Queue);
    voice.Queued.store(0, std::memory_order_release);
    voice.DecodeIndex = 0;
    voice.State = FDecoding();
    voice.Samples.clear();
    voice.ReadPosition = 0;
    voice.Fraction = 0;
    voice.Produced = voice.Consumed = 0;
    if (voice.OnPacketDone)
        for (const FPacketState& packet : dropped)
            voice.OnPacketDone({voice.Context, packet.Context});
}

}

namespace Xdk {

s32 XAudioRegisterEffects(XAudioEffectRegistration* effects, u32 count)
{
    StartOutput();
    const FGuard guard(Lock());
    for (u32 i = 0; i < count; i++) {
        effects[i].Id = static_cast<u8>(FirstGameEffect + GEffects.size());
        GEffects.push_back(effects[i]);
    }
    return 0;
}
// the game gives numbers it never got, so the list stays as it is
s32 XAudioUnregisterEffects(const u8*, u32) { return 0; }
void XAudioShutDown() { port::StopAudio(); }

// the console's own effects are part of the mixer here, nothing makes them one by one
s32 XAudioQueryEffectSize0(const void*, u32&) { return Failed; }
s32 XAudioCreateEffect0(const void*, void*, XAudioCustomEffect*&) { return Failed; }
s32 XAudioQueryEffectSize1(const void*, u32&) { return Failed; }
s32 XAudioCreateEffect1(const void*, void*, XAudioCustomEffect*&) { return Failed; }
s32 XAudioQueryEffectSize2(const void*, u32&) { return Failed; }
s32 XAudioCreateEffect2(const void*, void*, XAudioCustomEffect*&) { return Failed; }

s32 XAudioCreateSourceVoice(const XAudioSourceVoiceInit& init, XAudioVoice*& voice)
{
    StartOutput();
    auto made = std::make_unique<XAudioVoice>();
    made->SampleType = init.Format.SampleType;
    made->Rate = init.Format.Streams[0].SampleRate;
    for (u32 i = 0; i < init.Format.StreamCount; i++) {
        made->StreamChannels.push_back(init.Format.Streams[i].ChannelCount);
        made->Channels += init.Format.Streams[i].ChannelCount;
    }
    if (!made->Channels || made->Channels > MaxChannels || !made->Rate)
        return Failed;
    made->MaxPackets = std::max<u32>(init.MaxPacketCount, 1);
    made->OnPacketDone = init.OnPacketDone;
    made->Context = init.Context;
    const FGuard guard(Lock());
    SetOutputs(*made, init.Outputs, init.OutputCount);
    voice = made.release();
    AddVoice(voice);
    return 0;
}
s32 XAudioCreateSubmixVoice(const XAudioSubmixVoiceInit& init, XAudioVoice*& voice)
{
    StartOutput();
    auto made = std::make_unique<XAudioVoice>();
    made->IsSubmix = true;
    made->Channels = std::min<u32>(init.InputChannelCount, MaxChannels);
    made->Stage = init.ProcessingStage;
    const FGuard guard(Lock());
    for (u32 i = 0; i < init.EffectCount; i++)
        AddEffect(*made, *init.Effects[i]);
    SetOutputs(*made, init.Outputs, init.OutputCount);
    voice = made.release();
    AddVoice(voice);
    return 0;
}
void XAudioAddRefVoice(XAudioVoice* voice) { voice->References++; }
void XAudioReleaseVoice(XAudioVoice* voice)
{
    if (!voice || --voice->References)
        return;
    {
        const FGuard guard(voice->Own);
        voice->Gone = true;
        Flush(*voice);
    }
    {
        const FGuard guard(Lock());
        Voices().erase(std::remove(Voices().begin(), Voices().end(), voice), Voices().end());
    }
    if (voice->IsSubmix) {
        std::vector<XAudioVoice*> others;
        const FHeldVoices holds(others);
        for (XAudioVoice* other : others) {
            const FGuard guard(other->Own);
            other->Outputs.erase(std::remove_if(other->Outputs.begin(), other->Outputs.end(), [&](const FOutput& output) { return output.Target == voice; }),
                                 other->Outputs.end());
        }
    }
    {
        // the mixer may be going through it
        const FGuard guard(Lock());
        voice->Orphan = voice->Holds != 0;
        if (voice->Orphan)
            return;
    }
    delete voice;
}

// the loop of a wave lies between two frames, given by the bits where they begin and by quarters of them
s32 XAudioSubmitPacket(XAudioVoice* voice, const XAudioPacket& packet)
{
    FPacketState state;
    state.Data = static_cast<const u8*>(packet.Data);
    state.Size = packet.Size;
    state.Loops = packet.LoopCount;
    state.Context = packet.Context;
    const XAudioLoopRegion& loop = packet.Loops[0];
    if (voice->SampleType == XAudioSampleTypeXma && packet.LoopCount && loop.End) {
        constexpr u32 subframe = XmaDecoder::SamplesPerFrame / 4;
        const FXmaIndex index(state.Data, state.Size, 0);
        const u32 begin = index.FrameAt(state.Data, loop.Start) * XmaDecoder::SamplesPerFrame + loop.SubframeSkip * subframe;
        const u32 end = index.FrameAt(state.Data, loop.End) * XmaDecoder::SamplesPerFrame + (loop.SubframeEnd + 1) * subframe;
        state.LoopBegin = begin > XmaDecoder::Delay ? begin - XmaDecoder::Delay : 0;
        state.LoopEnd = end > XmaDecoder::Delay ? end - XmaDecoder::Delay - 1 : 0;
    }
    // (a loop's wave is decoded here, before the voice's lock: the mixer waits on that lock. the voice's format does not change
    // once it is made)
    state.Loop = LoopOf(*voice, state);
    const FGuard guard(voice->Own);
    Enqueue(*voice, state);
    return 0;
}
s32 XAudioStartVoice(XAudioVoice* voice)
{
    const FGuard guard(voice->Own);
    voice->Running = true;
    return 0;
}
s32 XAudioStopVoice(XAudioVoice* voice)
{
    // (the caller may free the samples next)
    const FGuard guard(voice->Own);
    voice->Running = false;
    return 0;
}
// each packet starts new decoders here
s32 XAudioDiscontinuity(XAudioVoice*) { return 0; }
s32 XAudioGetVoiceState(XAudioVoice* voice, u32& state)
{
    const u32 queued = voice->Queued.load(std::memory_order_acquire);
    const bool running = voice->Running.load(std::memory_order_acquire);
    state = running ? XAudioVoicePlaying : 0;
    if (running && !queued)
        state |= XAudioVoiceStarved;
    state |= queued < voice->MaxPackets ? XAudioVoiceNeedsPacket : XAudioVoicePacketsFull;
    return 0;
}
s32 XAudioSetPitch(XAudioVoice* voice, float octaves)
{
    voice->Ratio.store(std::clamp(std::exp2(octaves), 0.f, 16.f), std::memory_order_relaxed);
    return 0;
}
s32 XAudioSetVoiceOutputs(XAudioVoice* voice, const XAudioVoiceOutput* outputs, u8 count)
{
    const FGuard guard(voice->Own);
    SetOutputs(*voice, outputs, count);
    return 0;
}
void XAudioSetEffectsIdle(XAudioVoice* voice, bool isIdle)
{
    if (voice)
        voice->EffectsIdle.store(isIdle, std::memory_order_relaxed);
}
void XAudioSetVoiceSpeech(XAudioVoice* voice, bool isSpeech)
{
    if (voice)
        voice->Speech.store(isSpeech, std::memory_order_relaxed);
}
s32 XAudioSetOutputVolumes(XAudioVoice* voice, const XAudioEntryVolume* volumes, u8 count)
{
    // (without the lock: only the one who sets the volumes changes the list of a voice's outputs)
    if (voice->Outputs.empty())
        return Failed;
    std::vector<FRoute>& routes = voice->Outputs[0].Routes;
    for (u32 i = 0; i < count; i++) {
        float volume = volumes[i].Volume;
        if (volumes[i].Entry < routes.size())
            __atomic_store(&routes[volumes[i].Entry].Volume, &volume, __ATOMIC_RELAXED);
    }
    return 0;
}

s32 XAudioSetEffectParameter(XAudioVoice* voice, u8 effect, u8 id, XAudioParameterType type, const void* value)
{
    if (!voice)
        return Failed;
    const FGuard guard(voice->Own);
    if (!voice->Reverb)
        return effect < voice->Effects.size() ? voice->Effects[effect]->SetParameter(id, type, value) : Failed;
    // all settings of the reverb at once
    struct FSettings {
        s32 Room, RoomHF;
        float RoomRolloff, DecayTime, DecayHFRatio;
        s32 Reflections;
        float ReflectionsDelay;
        s32 Reverb;
        float ReverbDelay, Diffusion, Density, HFReference;
    } s;
    const XAudioParameterData& data = *static_cast<const XAudioParameterData*>(value);
    if (type != XAudioParameterType::Data || data.Size != sizeof(s))
        return Failed;
    std::memcpy(&s, data.Data, sizeof(s));
    FI3DL2Params params;
    params.Room = s.Room;
    params.RoomHF = s.RoomHF;
    params.RoomRolloffFactor = s.RoomRolloff;
    params.DecayTime = s.DecayTime;
    params.DecayHFRatio = s.DecayHFRatio;
    params.Reflections = s.Reflections;
    params.ReflectionsDelay = s.ReflectionsDelay;
    params.Reverb = s.Reverb;
    params.ReverbDelay = s.ReverbDelay;
    params.Diffusion = s.Diffusion;
    params.Density = s.Density;
    params.HFReference = s.HFReference;
    voice->Reverb->SetParams(params);
    return 0;
}

// the host plays no music of its own
void OverrideUserMusic() {}
void RestoreUserMusic() {}

namespace {

float Dot(const X3DVector& a, const X3DVector& b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
// without a curve the value falls in a straight line to 0 at the distance 1
float GetCurveValue(const X3DCurvePoint* points, u32 count, float distance)
{
    if (!points || !count)
        return std::clamp(1.f - distance, 0.f, 1.f);
    if (distance <= points[0].Distance)
        return points[0].Setting;
    for (u32 i = 1; i < count; i++) {
        if (distance > points[i].Distance)
            continue;
        const float length = points[i].Distance - points[i - 1].Distance;
        const float part = length > 0.f ? (distance - points[i - 1].Distance) / length : 1.f;
        return points[i - 1].Setting + (points[i].Setting - points[i - 1].Setting) * part;
    }
    return points[count - 1].Setting;
}

}

// the sound lies between the two speakers on either side of its direction, at equal power
void X3DAudioCalculate(const X3DListener& listener, const X3DEmitter& emitter, X3DResult& result)
{
    const X3DVector way = {emitter.Position.X - listener.Position.X, emitter.Position.Y - listener.Position.Y, emitter.Position.Z - listener.Position.Z};
    const float distance = std::sqrt(Dot(way, way));
    const X3DVector &top = listener.OrientTop, &front = listener.OrientFront;
    // left handed
    const X3DVector right = {top.Y * front.Z - top.Z * front.Y, top.Z * front.X - top.X * front.Z, top.X * front.Y - top.Y * front.X};
    const float side = Dot(way, right), ahead = Dot(way, front);

    // clockwise from the rear left
    static constexpr u32 order[5] = {4, 0, 2, 1, 5};
    static constexpr float angles[6] = {-110.f, -30.f, 0.f, 30.f, 110.f, 250.f};
    float gains[NumSpeakers] = {};
    if (side * side + ahead * ahead < 1.e-6f) {
        // at the listener it is the same from every side
        for (const u32 speaker : order)
            gains[speaker] = 0.4472136f;
    } else {
        float angle = std::atan2(side, ahead) * 57.29578f;
        if (angle < angles[0])
            angle += 360.f;
        for (u32 i = 0; i < 5; i++) {
            if (angle > angles[i + 1])
                continue;
            const float part = (angle - angles[i]) / (angles[i + 1] - angles[i]) * 1.5707964f;
            gains[order[i]] = std::cos(part);
            gains[order[(i + 1) % 5]] = std::sin(part);
            break;
        }
    }
    const float volume = GetCurveValue(emitter.VolumeCurve, emitter.VolumePointCount, distance);
    for (u32 i = 0; i < NumSpeakers; i++)
        result.Matrix[i] = gains[i] * volume;
    result.ReverbLevel = GetCurveValue(emitter.ReverbCurve, emitter.ReverbPointCount, distance);
}

// the voice of a movie, as bink's library calls it
namespace {

struct FMovieVoiceParameters {
    u8 Format; // 1 for 16 bit samples, 2 for 8 bit
    u8 Channels alignas(4);
    u32 SampleRate;
};
struct FMovieChannelMap {
    u8 EntryCount;
    const XAudioChannelMapEntry* Entries;
};
struct FMovieOutput {
    XAudioVoice* Destination;
    const FMovieChannelMap* Map;
};
struct FMovieOutputs {
    u8 Count;
    const FMovieOutput* Outputs;
};
struct FMoviePacket {
    const void* Data;
    u32 Size;
    s32 LoopCount;
};
XAudioVoice& AsVoice(void* voice) { return *static_cast<XAudioVoice*>(voice); }

}

s32 XAudioVoiceCreate825e9088(const void* parameters, void** voice)
{
    const FMovieVoiceParameters& from = *static_cast<const FMovieVoiceParameters*>(parameters);
    XAudioSourceVoiceInit init{};
    init.Format.SampleType = from.Format == 1 ? XAudioSampleTypePcm16 : XAudioSampleTypePcm8;
    init.Format.StreamCount = 1;
    init.Format.Streams[0] = {from.SampleRate, from.Channels};
    XAudioVoice* made = nullptr;
    const s32 result = XAudioCreateSourceVoice(init, made);
    *voice = made;
    return result;
}
s32 XAudioVoiceDestroy825e88b0(void* voice)
{
    XAudioReleaseVoice(static_cast<XAudioVoice*>(voice));
    return 0;
}
s32 XAudioVoiceSetMix825e8988(void* voice, const void* output)
{
    const FMovieOutputs& from = *static_cast<const FMovieOutputs*>(output);
    std::vector<XAudioVoiceOutput> outputs;
    for (u32 i = 0; i < from.Count; i++)
        outputs.push_back({from.Outputs[i].Destination, from.Outputs[i].Map->EntryCount, from.Outputs[i].Map->Entries});
    return XAudioSetVoiceOutputs(static_cast<XAudioVoice*>(voice), outputs.data(), from.Count);
}
s32 XAudioVoiceIsRunning825e8a38(void* voice, u8* running)
{
    *running = AsVoice(voice).Running;
    return 0;
}
s32 XAudioVoiceSubmit825e8b38(void* voice, const void* packet, u32)
{
    const FMoviePacket& from = *static_cast<const FMoviePacket*>(packet);
    FPacketState state;
    state.Data = static_cast<const u8*>(from.Data);
    state.Size = from.Size;
    state.Loops = static_cast<u32>(from.LoopCount);
    const FGuard guard(AsVoice(voice).Own);
    Enqueue(AsVoice(voice), state);
    return 0;
}
s32 XAudioVoice825e8b98(void* voice)
{
    const FGuard guard(AsVoice(voice).Own);
    Flush(AsVoice(voice));
    return 0;
}
s32 XAudioVoiceStart825e8bf0(void* voice, u32) { return XAudioStartVoice(static_cast<XAudioVoice*>(voice)); }
s32 XAudioVoiceStop825e8c38(void* voice, u32) { return XAudioStopVoice(static_cast<XAudioVoice*>(voice)); }
// the byte of the packet that plays
s32 XAudioVoice825e8cf8(void* handle, u32* position)
{
    const FGuard guard(AsVoice(handle).Own);
    const XAudioVoice& voice = AsVoice(handle);
    if (voice.Queue.empty() || !voice.Queue.front().Size)
        return Failed;
    *position = static_cast<u32>(voice.Consumed * GetSampleBytes(voice) % voice.Queue.front().Size);
    return 0;
}
s32 XAudioVoice825e8d50(void* voice, u32* position) { return XAudioVoice825e8cf8(voice, position); }
s32 XAudioVoice825e8da8(void* handle, u32 loops)
{
    const FGuard guard(AsVoice(handle).Own);
    XAudioVoice& voice = AsVoice(handle);
    if (voice.Queue.empty())
        return Failed;
    voice.Queue.front().Loops = loops;
    return 0;
}
s32 XAudioVoiceSetVolume825e8e00(void* voice, float volume)
{
    AsVoice(voice).Volume.store(volume, std::memory_order_relaxed);
    return 0;
}
s32 XAudioVoiceSetPitch825e8e78(void* voice, float octaves) { return XAudioSetPitch(static_cast<XAudioVoice*>(voice), octaves); }

}

bool port::DescribeAudio(char* text, unsigned size)
{
    const u32 blocks = GMixedBlocks.exchange(0), voices = GMixedVoices.exchange(0), heard = GHeardVoices.exchange(0), skipped = GSkippedVoices.exchange(0),
              micros = GMixMicros.exchange(0), decode = GDecodeMicros.exchange(0), submix = GSubmixMicros.exchange(0);
    if (!blocks)
        return false;
    std::snprintf(text, size,
                  "audio mix: %u blocks, %.1f voices a block, %.1f heard, %.1f not decoded; %.2f ms a block (a block is %.2f ms of sound): decoding %.2f, submixes and effects "
                  "%.2f, the rest (rates, volumes) %.2f; left out by the cap %.1f a block (%.2f of them not loops), %u blocks faded out; speech %.2f a block; loops kept: %u KB, %.1f voice blocks a block read from them; two sides from the start in %u blocks; %.1f heard voices a block decoded at half their band",
                  unsigned(blocks), double(voices) / blocks, double(heard) / blocks, double(skipped) / blocks, micros / 1000. / blocks, BlockSize * 1000. / MixRate,
                  decode / 1000. / blocks, submix / 1000. / blocks, (double(micros) - decode - submix) / 1000. / blocks, double(GCutVoices.exchange(0)) / blocks,
                  double(GCutOnce.exchange(0)) / blocks, unsigned(GFadedOut.exchange(0)), double(GSpeechVoices.exchange(0)) / blocks, unsigned(GLoopBytes / 1024),
                  double(GLoopServed.exchange(0)) / blocks, unsigned(GFoldedBlocks.exchange(0)), double(GCoarseVoices.exchange(0)) / blocks);
    return true;
}
