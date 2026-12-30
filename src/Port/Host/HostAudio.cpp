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
constexpr u32 BlockSize = XAudioFrame::SamplesPerChannel, NumSpeakers = 6, MaxChannels = 9;
constexpr u8 FirstGameEffect = 0x10;
// samples a second of the mix. the vita mixes at 32000: a third fewer blocks, and its port turns them into what the console plays.
// EDAY_MIX_RATE=48000: the disc's
u32 MixRate()
{
#if defined(__vita__)
    static const u32 rate = static_cast<u32>(port::PickAudioRate(std::getenv("EDAY_MIX_RATE") ? std::atoi(std::getenv("EDAY_MIX_RATE")) : 32000));
    return rate;
#else
    return 48000;
#endif
}

using FChannels = float[MaxChannels][BlockSize];

// of the list of voices and the registered effects
port::RecursiveLock& Lock()
{
    static port::RecursiveLock lock; // (nothing in it is made or freed on the vita)
    return lock;
}
using FGuard = std::lock_guard<port::RecursiveLock>;

// (at most 25 bits)
u32 ReadBits(const u8* data, size_t bit, u32 count)
{
    u32 value = 0;
    const size_t last = (bit + count - 1) / 8;
    for (size_t byte = bit / 8; byte <= last; byte++)
        value = value << 8 | data[byte];
    return value >> (7 - (bit + count - 1) % 8) & ((1u << count) - 1);
}

// the bytes of a wave: one block, or pieces of whole packets
struct FXmaData {
    const u8* Data = nullptr;
    const u8* const* Pieces = nullptr;
    u32 PiecePackets = 0;
    u32 Size = 0;
    port::WaveStream* Stream = nullptr; // the data stays on the disc

    // tells a wave from another one that lay at the same address. some of eight packets over its whole length: waves that begin
    // in silence have the same first frame
    u64 Mark() const
    {
        if (Stream)
            return Stream->SeekWords ? Stream->Seek[Stream->SeekWords - 1] : 0;
        u64 mark = 0;
        const u32 packets = Size / XmaDecoder::PacketSize;
        for (u32 i = 0; i < 8 && packets; i++) {
            u64 part;
            std::memcpy(&part, Packet(static_cast<u32>(u64(packets - 1) * i / 7), nullptr) + 8, sizeof(part));
            mark = (mark ^ part) * 0x100000001b3ull;
        }
        return mark;
    }

    // a packet where it lies, or its copy. null for one that is not read yet
    const u8* Packet(u32 index, u8* copy) const
    {
        if (Stream)
            return Stream->CopyPacket(index, copy) ? copy : nullptr;
        return Pieces ? Pieces[index / PiecePackets] + size_t(index % PiecePackets) * XmaDecoder::PacketSize : Data + size_t(index) * XmaDecoder::PacketSize;
    }
    // where it begins, which names it
    const void* Start() const { return Stream ? static_cast<const void*>(Stream) : Pieces ? Pieces[0] : Data; }
};

// where the frames of a stream begin. the packets say only where their first one is, the lengths lead to the others.
struct FXmaIndex {
    struct FPacket {
        u32 Packet;
        u32 FirstFrame;
        u32 NumFrames;
    };
    std::vector<FPacket> Packets;

    FXmaIndex(const FXmaData& data, u32 stream)
    {
        if (data.Stream) {
            FromSeekTable(*data.Stream, stream);
            return;
        }
        u32 frame = 0;
        u8 copy[XmaDecoder::PacketSize];
        for (u32 packet = stream; (packet + 1) * XmaDecoder::PacketSize <= data.Size;) {
            const u8* const start = data.Packet(packet, copy);
            u32 count = 0;
            WalkFrames(start, [&](u32) { count++; });
            Packets.push_back({packet, frame, count});
            frame += count;
            packet += 1 + start[3];
        }
    }
    // the frame that begins at a bit of the wave
    u32 FrameAt(const FXmaData& data, u32 bit) const
    {
        constexpr u32 packetBits = XmaDecoder::PacketSize * 8;
        for (const FPacket& packet : Packets) {
            if (packet.Packet != bit / packetBits)
                continue;
            u32 before = 0;
            u8 copy[XmaDecoder::PacketSize];
            if (const u8* const start = data.Packet(packet.Packet, copy))
                WalkFrames(start, [&](u32 at) { before += at < bit % packetBits; });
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

    u32 GetNumFrames() const { return Packets.empty() ? 0 : Packets.back().FirstFrame + Packets.back().NumFrames; }

private:
    // the wave's own table says how many samples come before each packet, so nothing of the data is read
    void FromSeekTable(const port::WaveStream& wave, u32 stream)
    {
        u32 word = 1;
        for (u32 i = 0; i < stream && word < wave.SeekWords; i++)
            word += 1 + wave.Seek[word];
        if (word >= wave.SeekWords)
            return;
        const u32 count = std::min(wave.Seek[word], wave.SeekWords - word - 1);
        const u32* const first = wave.Seek + word + 1;
        for (u32 i = 0, packet = stream; i < count; i++) {
            const u32 frame = first[i] / XmaDecoder::SamplesPerFrame;
            // (how many the last one has is not told: as many as the one before)
            const u32 frames = i + 1 < count ? first[i + 1] / XmaDecoder::SamplesPerFrame - frame : Packets.empty() ? 1 : Packets.back().NumFrames;
            Packets.push_back({packet, frame, frames});
            packet += 1 + (wave.Skips ? wave.Skips[packet] : 0);
        }
    }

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

// the indices of a wave's streams, made once: finding a place in a wave went over all of its packets each time a voice came back
struct FWaveIndex {
    std::vector<FXmaIndex> Streams;
    u32 Size = 0;
    u64 Head = 0;
};
std::shared_ptr<const FWaveIndex> IndexOf(const FXmaData& data, u32 numStreams)
{
    static std::mutex lock;
    static auto& made = *new std::unordered_map<const void*, std::shared_ptr<const FWaveIndex>>;
    // (memory is used again for other waves: the size and the mark tell)
    const u64 head = data.Mark();
    const std::lock_guard<std::mutex> guard(lock);
    if (const auto found = made.find(data.Start()); found != made.end() && found->second->Size == data.Size && found->second->Head == head &&
        found->second->Streams.size() == numStreams)
        return found->second;
    auto index = std::make_shared<FWaveIndex>();
    for (u32 i = 0; i < numStreams; i++)
        index->Streams.emplace_back(data, i);
    index->Size = data.Size;
    index->Head = head;
    constexpr size_t most = 256;
    if (made.size() >= most)
        made.clear();
    made[data.Start()] = index;
    return index;
}

struct FPacketState : FXmaData {
    u32 Loops = 0;
    u32 LoopBegin = 0, LoopEnd = 0; // in samples, both ends included. an end of 0 is all of the wave
    uintptr_t Context = 0;
    bool Decoded = false;
    u64 End = 0; // what the voice had made when the last sample of the packet was decoded
    std::shared_ptr<const FWaveIndex> Index; // of an xma wave, null until it is asked for
    std::shared_ptr<const struct FLoopWave> Loop; // the whole wave decoded once (a short one that loops for good), null for none
    std::shared_ptr<struct FLoopWave> Making;     // the same wave while this packet's own decoding fills it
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
    bool Waits = false; // the next packet is not read from the disc yet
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
    bool CutByCap = false; // to be left out because more voices play than are decoded
    float CapGain = 1.f;   // on its way to 0 or back while that changes
    u32 CapBlocks = 0;     // since it last changed
    float Last[MaxChannels] = {}; // the last samples that were played
    bool ComesBack = false; // it stood still for want of data
    float Weight = -1.f;   // for the cap, below 0 stands outside it
    float Level = 0.f;     // its loudest way out when the voices were last ranked
    FI3DL2Params NewReverb;
    bool HasNewReverb = false;
    bool ReverbRests = false;
    std::atomic<bool> Speech{false}; // a line of speech: the cap does not count it and never leaves it out
    u32 QuietBlocks = 0; // blocks in a row with nothing coming in
    bool Coarse = false; // too quiet to tell: its decoders make their blocks at half length (XmaDecoder::SetCoarse)
    bool FoldsSpeakers = false; // a submix whose channels go to the speakers one to one (and the ninth to the center)
    bool FoldsNow = false;      // in this block its sources add their speaker channels as two sides, see FoldedEarly
    std::atomic<bool> EffectsIdle{false}; // the game set its effects to change nothing
    u32 IdleBlocks = 0;                   // blocks in a row with the effects idle

    u32 SampleType = 0;
    u32 Rate = 48000;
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
FDecoding DecodeFrom(const XAudioVoice& voice, FPacketState& packet, u32 sample)
{
    FDecoding state;
    const u32 numStreams = static_cast<u32>(voice.StreamChannels.size());
    for (u32 i = 0; i < numStreams; i++)
        state.Streams.push_back({std::make_unique<XmaDecoder>(voice.StreamChannels[i], voice.Rate), i, false, {}});
    state.Discard = sample;
    const u32 frame = (sample + XmaDecoder::Delay) / XmaDecoder::SamplesPerFrame;
    if (frame < 2)
        return state;
    if (!packet.Index)
        packet.Index = IndexOf(packet, numStreams);
    std::vector<FXmaIndex::FPacket> starts;
    u32 base = 0;
    for (u32 i = 0; i < numStreams; i++) {
        const FXmaIndex::FPacket* const start = packet.Index->Streams[i].PacketBefore(frame);
        if (!start)
            return state;
        starts.push_back(*start);
        // the first frame only fills the overlap and gives nothing out, at the start of a wave too: frame n gives the samples of n - 1
        base = std::max(base, start->FirstFrame * XmaDecoder::SamplesPerFrame - XmaDecoder::Delay);
    }
    if (base > sample)
        return state;
    for (u32 i = 0; i < numStreams; i++) {
        FDecoding::FStream& stream = state.Streams[i];
        stream.Decoder->ResetMidStream();
        stream.NextPacket = starts[i].Packet;
        stream.Skip = base - (starts[i].FirstFrame * XmaDecoder::SamplesPerFrame - XmaDecoder::Delay);
    }
    state.Position = base;
    state.Discard = sample - base;
    return state;
}

void StartPacket(XAudioVoice& voice, FPacketState& packet)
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

void KeepLoop(const XAudioVoice& voice, FPacketState& packet, const float* from, size_t count, size_t at);
bool TakeLoop(const XAudioVoice& voice, FPacketState& packet, size_t length);

// one more packet for each stream that ran out, then the samples that all of them have. (State.Waits: one is not there yet)
void DecodeXma(XAudioVoice& voice, FPacketState& packet)
{
    FDecoding& state = voice.State;
    state.Waits = false;
    size_t samples = SIZE_MAX;
    bool finished = false;
    for (u32 i = 0; i < state.Streams.size(); i++) {
        FDecoding::FStream& stream = state.Streams[i];
        stream.Decoder->SetCoarse(voice.Coarse);
        for (;;) {
            while (stream.Samples.empty() && !stream.Finished && !state.Waits) {
                const size_t at = size_t(stream.NextPacket) * XmaDecoder::PacketSize;
                if (at + XmaDecoder::PacketSize > packet.Size) {
                    stream.Decoder->Flush(stream.Samples);
                    stream.Finished = true;
                    break;
                }
                // (the memory may be the gpu's, which the cpu reads slowly in small pieces)
                alignas(16) u8 bytes[XmaDecoder::PacketSize];
                const u8* const at8 = packet.Packet(stream.NextPacket, bytes);
                if (!at8) {
                    state.Waits = true;
                    break;
                }
                if (at8 != bytes)
                    std::memcpy(bytes, at8, sizeof(bytes));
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
    if (packet.Making)
        KeepLoop(voice, packet, voice.Samples.data() + start * voice.Channels, count, state.Position + first);
    voice.Produced += count;
    state.Discard -= static_cast<u32>(std::min<size_t>(state.Discard, samples));
    state.Position += static_cast<u32>(samples);

    // a wave without samples would loop forever here
    if (packet.Loops && (atLoopEnd || (finished && state.Position))) {
        if (packet.Loops != XAudioLoopForever)
            packet.Loops--;
        if (TakeLoop(voice, packet, atLoopEnd ? size_t(packet.LoopEnd) + 1 : state.Position)) {
            voice.State = FDecoding();
            voice.State.Position = packet.LoopBegin;
        } else {
            voice.State = DecodeFrom(voice, packet, packet.LoopBegin);
        }
    } else if (finished) {
        FinishDecoding(voice, packet);
    }
}

// a short wave that loops for good (the ambiences: a hum, a drip, a fire) is decoded once: the first voice that plays it through
// keeps its samples as it goes, and from then on it and every voice that plays the wave read them from there. a heard loop cost the
// decoder as much as a line of speech, all the time. kept by the wave's memory, its size and its mark. those of a level that is gone
// make room for new ones once no voice plays them. EDAY_LOOP_CACHE_MB=n megabytes of samples in all (6), 0 for none;
// EDAY_LOOP_SECONDS=n: the longest wave kept (8)
constexpr float LoopScale = 16384.f; // (kept in 16 bits with room up to twice full volume)
struct FLoopWave {
    std::vector<s16> Samples; // every channel of a sample after the other
    u32 Count = 0;              // samples, 0 until all are there (under GLoopLock)
    u32 Size = 0, LoopEnd = 0;
    u64 Head = 0;
    size_t Room = 0; // bytes taken for it
    std::chrono::steady_clock::time_point Asked; // when a voice was last given it
};
std::mutex GLoopLock;
std::unordered_map<const void*, std::shared_ptr<FLoopWave>> GLoopWaves;
std::atomic<size_t> GLoopBytes{0};
// room for so many bytes more: the waves that no voice plays and none asked for in a minute go, the oldest first
bool MakeLoopRoom(size_t bytes, size_t most, std::chrono::steady_clock::time_point now)
{
    while (GLoopBytes + bytes > most) {
        auto oldest = GLoopWaves.end();
        for (auto it = GLoopWaves.begin(); it != GLoopWaves.end(); ++it)
            if (it->second.use_count() == 1 && now - it->second->Asked > std::chrono::seconds(60) &&
                (oldest == GLoopWaves.end() || it->second->Asked < oldest->second->Asked))
                oldest = it;
        if (oldest == GLoopWaves.end())
            return false;
        GLoopBytes -= oldest->second->Room;
        GLoopWaves.erase(oldest);
    }
    return true;
}
std::atomic<u32> GLoopServed{0}, GLoopDecoded{0};

// gives a packet the samples of its wave, or the task to keep them
void FindLoop(const XAudioVoice& voice, FPacketState& packet)
{
    static const size_t most = static_cast<size_t>(std::getenv("EDAY_LOOP_CACHE_MB") ? std::atoi(std::getenv("EDAY_LOOP_CACHE_MB")) : 6) * 1024 * 1024;
    static const u32 seconds = std::getenv("EDAY_LOOP_SECONDS") ? static_cast<u32>(std::atoi(std::getenv("EDAY_LOOP_SECONDS"))) : 8;
    if (!most || packet.Stream || voice.SampleType != XAudioSampleTypeXma || packet.Loops != XAudioLoopForever || !packet.Start() || packet.Size < 64 || !voice.Channels)
        return;
    const u64 head = packet.Mark();
    const std::lock_guard<std::mutex> guard(GLoopLock);
    const auto now = std::chrono::steady_clock::now();
    if (const auto found = GLoopWaves.find(packet.Start()); found != GLoopWaves.end()) {
        const std::shared_ptr<FLoopWave>& wave = found->second;
        if (wave->Size == packet.Size && wave->Head == head && wave->LoopEnd == packet.LoopEnd) {
            wave->Asked = now;
            if (wave->Count) {
                packet.Loop = wave;
            } else if (wave.use_count() == 1) {
                // (the voice that kept it was stopped before the end)
                wave->Samples.clear();
                packet.Making = wave;
            }
            return;
        }
        // (the memory is another wave's now. a voice that still plays the old samples keeps them)
        GLoopBytes -= wave->Room;
        GLoopWaves.erase(found);
    }
    // (how long it is, by its frames, before anything is decoded)
    const u32 frames = FXmaIndex(packet, 0).GetNumFrames();
    const size_t values = size_t(frames + 1) * XmaDecoder::SamplesPerFrame * voice.Channels, bytes = values * sizeof(s16);
    if (!frames || frames * XmaDecoder::SamplesPerFrame > seconds * voice.Rate || bytes > most || !MakeLoopRoom(bytes, most, now))
        return;
    const std::shared_ptr<FLoopWave> made = std::make_shared<FLoopWave>();
    made->Asked = now;
    made->Size = packet.Size;
    made->LoopEnd = packet.LoopEnd;
    made->Head = head;
    made->Room = bytes;
    made->Samples.reserve(values);
    GLoopBytes += bytes;
    GLoopWaves[packet.Start()] = made;
    packet.Making = made;
}

// the samples a voice just decoded, from the place at in the wave. with a piece missing (it was not heard for a while) or decoded
// coarsely it starts again at the wave's next beginning
void KeepLoop(const XAudioVoice& voice, FPacketState& packet, const float* from, size_t count, size_t at)
{
    std::vector<s16>& samples = packet.Making->Samples;
    const size_t values = count * voice.Channels;
    if (!at)
        samples.clear();
    if (voice.Coarse || at * voice.Channels != samples.size() || samples.size() + values > samples.capacity()) {
        samples.clear();
        return;
    }
    for (size_t i = 0; i < values; i++)
        samples.push_back(static_cast<s16>(std::clamp(from[i] * LoopScale, -32768.f, 32767.f)));
}

// at the end of a loop's round of length samples: whether the wave is there as a whole from now on
bool TakeLoop(const XAudioVoice& voice, FPacketState& packet, size_t length)
{
    if (packet.Loops != XAudioLoopForever || packet.Stream)
        return false;
    const std::lock_guard<std::mutex> guard(GLoopLock);
    if (packet.Making) {
        if (!length || packet.Making->Samples.size() != length * voice.Channels)
            return false;
        packet.Making->Count = static_cast<u32>(length);
        packet.Loop = std::move(packet.Making);
        packet.Making = nullptr;
        return true;
    }
    const auto found = GLoopWaves.find(packet.Start());
    if (found == GLoopWaves.end() || !found->second->Count || found->second->Size != packet.Size || found->second->LoopEnd != packet.LoopEnd || found->second->Head != packet.Mark())
        return false;
    packet.Loop = found->second;
    return true;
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
    const s16* const from = wave.Samples.data() + size_t(state.Position) * voice.Channels;
    const size_t before = voice.Samples.size(), values = size_t(count) * voice.Channels;
    voice.Samples.resize(before + values);
    for (size_t i = 0; i < values; i++)
        voice.Samples[before + i] = static_cast<float>(from[i]) * (1.f / LoopScale);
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
// moves the place on by at most so many samples, and says by how many. (exactly: samples of silence left over from the skipping stood
// before the first heard ones, and the voice came back with a step in the middle of its first block)
u32 SkipXma(XAudioVoice& voice, FPacketState& packet, u32 most)
{
    FDecoding& state = voice.State;
    if (!packet.Index)
        packet.Index = IndexOf(packet, static_cast<u32>(voice.StreamChannels.size()));
    if (!state.Stale) {
        state.Position += state.Discard;
        state.Discard = 0;
        state.Streams.clear();
        state.Stale = true;
    }
    // (the first frame gives nothing, half a one comes after the last)
    constexpr u32 missing = XmaDecoder::SamplesPerFrame / 2 + XmaDecoder::Delay;
    const u32 frames = packet.Index->Streams[0].GetNumFrames();
    u32 end = frames > 1 ? frames * XmaDecoder::SamplesPerFrame - missing : 1;
    if (packet.Loops && packet.LoopEnd > packet.LoopBegin)
        end = std::min(end, packet.LoopEnd + 1);
    const u32 count = std::min(end > state.Position ? end - state.Position : 0, most);
    voice.Produced += count;
    state.Position += count;
    if (state.Position < end)
        return count;
    if (packet.Loops) {
        if (packet.Loops != XAudioLoopForever)
            packet.Loops--;
        state.Position = packet.LoopBegin < end ? packet.LoopBegin : 0;
    } else {
        FinishDecoding(voice, packet);
    }
    return count;
}

std::atomic<u32> GMixedBlocks, GMixedVoices, GHeardVoices, GSkippedVoices, GMixMicros, GDecodeMicros, GSubmixMicros;
// voices the cap on decoded voices left out, of them those that were said or fired once (not loops), and blocks faded to nothing
std::atomic<u32> GCutVoices, GCutOnce, GFadedOut;
// heard voices that carry speech
std::atomic<u32> GSpeechVoices;
// packets not read from the disc in time, voices that ended while they sounded and were faded, blocks held under full scale
std::atomic<u32> GStreamWaits, GTailed, GHeldDown;
// the parts of the time: rates, adding to the submixes, the reverbs. the longest block
std::atomic<u32> GRateMicros, GAddMicros, GReverbMicros, GLongestBlock;
// the parts of a block are timed in one block of eight and counted eight times: a clock is read several times a voice
constexpr u32 TimedEvery = 8;
bool GTimesBlock = false; // of the mixer's thread
std::chrono::steady_clock::time_point PartStart() { return GTimesBlock ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point(); }
void AddPart(std::atomic<u32>& sum, std::chrono::steady_clock::time_point start)
{
    if (GTimesBlock)
        sum.fetch_add(static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()) * TimedEvery,
                      std::memory_order_relaxed);
}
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

float CubicOne(float p0, float p1, float p2, float p3, float t)
{
    const float cube = (p1 - p2) * 3.f + p3 - p0, square = p0 * 2.f - p1 * 5.f + p2 * 4.f - p3 + t * cube;
    return p1 + t * 0.5f * (p2 - p0 + t * square);
}

u64 StepOf(const XAudioVoice& voice)
{
    return static_cast<u64>(static_cast<double>(voice.Rate) * voice.Ratio.load(std::memory_order_relaxed) / MixRate() * 4294967296.0);
}

// the time of so many blocks passes for a voice that nobody hears
void PassUnheard(XAudioVoice& voice, u32 blocks)
{
    const u64 end = voice.Fraction + StepOf(voice) * (BlockSize * blocks);
    size_t whole = static_cast<size_t>(end >> 32);
    voice.Fraction = static_cast<u32>(end);
    // what is decoded already goes first
    const size_t left = voice.Samples.size() / voice.Channels - std::min(voice.ReadPosition, voice.Samples.size() / voice.Channels);
    if (whole < left) {
        voice.ReadPosition += whole;
        voice.Consumed += whole;
    } else {
        whole -= left;
        voice.Samples.clear();
        voice.ReadPosition = 0;
        for (u32 idle = 0; whole && voice.DecodeIndex < voice.Queue.size() && idle < 8;) {
            const u32 passed = SkipXma(voice, voice.Queue[voice.DecodeIndex], static_cast<u32>(whole));
            whole -= passed;
            idle = passed ? 0 : idle + 1;
        }
        voice.Consumed = voice.Produced;
    }
    std::fill(std::begin(voice.Last), std::end(voice.Last), 0.f);
    RetirePackets(voice);
}

// where a sound ends (its last sample, or a packet that is not read from the disc yet) it goes down to nothing over so many samples
constexpr u32 EndRamp = 64;

// a block at the rate of the mix. false when there is nothing to play
bool Resample(XAudioVoice& voice, FChannels& out, bool isHeard = true)
{
    const u32 channels = voice.Channels;
    const u64 step = StepOf(voice);
    const auto placeOf = [&](u32 i) { return voice.ReadPosition + static_cast<size_t>((voice.Fraction + step * i) >> 32); };
    const size_t wanted = placeOf(BlockSize - 1) + 3;
    while (voice.Samples.size() / channels < wanted && voice.DecodeIndex < voice.Queue.size()) {
        FPacketState& packet = voice.Queue[voice.DecodeIndex];
        const auto start = PartStart();
        if (voice.SampleType != XAudioSampleTypeXma) {
            DecodePcm(voice, packet);
        } else if (packet.Loop) {
            // (after a stretch unheard the place is the skip's own: the same count of samples, so it is the loop's too)
            ServeLoop(voice, packet);
        } else {
            if (voice.State.Stale)
                voice.State = DecodeFrom(voice, packet, voice.State.Position + voice.State.Discard);
            GLoopDecoded.fetch_add(packet.Loops != 0, std::memory_order_relaxed);
            DecodeXma(voice, packet);
        }
        AddPart(GDecodeMicros, start);
        if (voice.State.Waits) {
            GStreamWaits.fetch_add(1, std::memory_order_relaxed);
            break;
        }
    }
    const size_t available = voice.Samples.size() / channels;
    u32 count = 0;
    if (placeOf(BlockSize - 1) < available) {
        count = BlockSize;
    } else {
        while (count < BlockSize && placeOf(count) < available)
            count++;
    }

    bool sounds = false;
    if (isHeard) {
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
            const auto one = [&](u32 i) {
                const size_t at = placeOf(i);
                const float part = static_cast<float>(static_cast<u32>(voice.Fraction + step * i)) * (1.f / 4294967296.f);
                for (u32 c = 0; c < channels; c++) {
                    const auto sample = [&](size_t index) { return samples[std::min(index, available - 1) * channels + c]; };
                    out[c][i] = CubicOne(at ? sample(at - 1) : sample(at), sample(at), sample(at + 1), sample(at + 2), part);
                }
            };
            for (u32 i = 0; i < first; i++)
                one(i);
            u32 done = first;
            const float* const base = samples + placeOf(first) * channels;
            const u32 fraction = static_cast<u32>(voice.Fraction + step * first), fours = (last - first) & ~3u;
            if (!fours || (channels > 2 && channels != 6)) {
            } else if (channels == 6) {
                float* const to[6] = {out[0] + first, out[1] + first, out[2] + first, out[3] + first, out[4] + first, out[5] + first};
                port::audio::CurveSix(base, to, fours, fraction, step);
                done += fours;
            } else if (channels == 1) {
                // a voice too quiet to tell (Coarse) goes by a straight line between two samples, the others by a curve through four
                if (voice.Coarse)
                    port::audio::Interpolate(base, out[0] + first, fours, fraction, step);
                else
                    port::audio::CurveMono(base, out[0] + first, fours, fraction, step);
                done += fours;
            } else {
                (voice.Coarse ? port::audio::LineStereo : port::audio::CurveStereo)(base, out[0] + first, out[1] + first, fours, fraction, step);
                done += fours;
            }
            for (u32 i = done; i < count; i++)
                one(i);
        }
        sounds = count > 0;
        for (u32 c = 0; c < channels; c++) {
            const float from = count ? out[c][count - 1] : voice.Last[c];
            sounds = sounds || from != 0.f;
            u32 i = count;
            for (; i < std::min(count + EndRamp, BlockSize) && from != 0.f; i++)
                out[c][i] = from * (1.f - static_cast<float>(i - count + 1) / EndRamp);
            std::fill(out[c] + i, out[c] + BlockSize, 0.f);
            voice.Last[c] = out[c][BlockSize - 1];
            if (voice.ComesBack)
                for (u32 k = 0; k < std::min(count, EndRamp); k++)
                    out[c][k] *= static_cast<float>(k + 1) / EndRamp;
        }
        if (count)
            voice.ComesBack = false;
        if (count < BlockSize && voice.State.Waits)
            voice.ComesBack = true;
    }
    if (count) {
        const u64 end = voice.Fraction + step * count;
        const size_t whole = static_cast<size_t>(end >> 32);
        voice.Fraction = static_cast<u32>(end);
        voice.ReadPosition += whole;
        // (a place at or past the last sample has played all there is. counted by the steps alone, samples jumped over in a gap
        // were missing for good, and the last packet never came to its end)
        voice.Consumed = voice.ReadPosition >= available ? voice.Produced : std::min<u64>(voice.Consumed + whole, voice.Produced);
    }
    // played samples leave now and then, the one before the place is still needed
    if (const size_t played = std::min(voice.ReadPosition, voice.Samples.size() / channels); played >= 1024) {
        voice.Samples.erase(voice.Samples.begin(), voice.Samples.begin() + static_cast<std::ptrdiff_t>((played - 1) * channels));
        voice.ReadPosition -= played - 1;
    }
    RetirePackets(voice);
    return sounds;
}

float LoadVolume(const FRoute& route)
{
    float volume;
    __atomic_load(&route.Volume, &volume, __ATOMIC_RELAXED);
    return volume;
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

// inputs: the channels that are added at all (a bit each). a new volume is reached over the block
void AddToOutputs(std::vector<FOutput>& outputs, float gain, const FChannels& samples, u32 channels, u32 inputs = ~0u)
{
    for (FOutput& output : outputs) {
        float (*const mix)[BlockSize] = output.Target ? output.Target->Mix : GSpeakers;
        const u32 numOutputs = output.Target ? output.Target->Channels : NumSpeakers;
        const bool folds = output.Target && output.Target->FoldsNow;
        // (the two sides of each of the voice's channels, at the block's start and at its end)
        float sides[MaxChannels][4] = {};
        u32 folded = 0;
        for (FRoute& route : output.Routes) {
            const float before = route.Applied, target = LoadVolume(route) * gain;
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
            if (output.Target)
                output.Target->Fed = true;
            port::audio::AddRamped(mix[route.Output], samples[route.Input], before, target, BlockSize);
        }
        for (u32 input = 0; folded >> input; input++) {
            if (!(folded >> input & 1))
                continue;
            const float* const side = sides[input];
            output.Target->Fed = true;
            port::audio::AddRamped(mix[0], samples[input], side[0], side[1], BlockSize);
            port::audio::AddRamped(mix[1], samples[input], side[2], side[3], BlockSize);
        }
    }
}

// the last block of a voice that was stopped while it sounded
struct FTail {
    std::vector<FOutput> Outputs;
    std::vector<float> Samples;
    u32 Channels;
};
// (guarded by the list's lock)
std::vector<FTail>& Tails()
{
    static auto& tails = *new std::vector<FTail>;
    return tails;
}

// a voice that is stopped, or whose packets are taken away, plays one more block down to nothing: cut off in a wave's middle it
// ended in a step, which is a pop. the block is made here, as the caller may free the wave next. with the voice's lock
void EndSounding(XAudioVoice& voice)
{
    // EDAY_HARD_STOPS=1: cut off at once
    static const bool hard = std::getenv("EDAY_HARD_STOPS") != nullptr;
    bool sounded = false;
    for (const FOutput& output : voice.Outputs)
        for (const FRoute& route : output.Routes)
            sounded = sounded || route.Applied != 0.f;
    if (voice.IsSubmix || !voice.Running || !sounded)
        return;
    FChannels samples;
    if (!hard && Resample(voice, samples)) {
        FTail tail{voice.Outputs, {}, voice.Channels};
        for (u32 c = 0; c < voice.Channels; c++)
            tail.Samples.insert(tail.Samples.end(), samples[c], samples[c] + BlockSize);
        GTailed.fetch_add(1, std::memory_order_relaxed);
        const FGuard guard(Lock());
        Tails().push_back(std::move(tail));
    }
    for (FOutput& output : voice.Outputs)
        for (FRoute& route : output.Routes)
            route.Applied = 0.f;
    std::fill(std::begin(voice.Last), std::end(voice.Last), 0.f);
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

// the reverb gives two channels, they go to the front speakers at the volume of their connections
void MixReverb(XAudioVoice& voice, const std::vector<XAudioVoice*>& held)
{
    bool sounded = false, sounds = false;
    const float gain = voice.Volume.load(std::memory_order_relaxed);
    for (const FOutput& output : voice.Outputs)
        for (const FRoute& route : output.Routes) {
            sounded = sounded || route.Applied != 0.f;
            sounds = sounds || LoadVolume(route) * gain != 0.f;
        }
    // a new setting moves the places the echoes are read from: it comes in once the old one has gone down to nothing
    if (voice.HasNewReverb && (!sounded || !voice.Reverb->IsActive())) {
        voice.Reverb->SetParams(voice.NewReverb);
        voice.HasNewReverb = false;
    }
    // one that is faded out altogether rests. back again it goes on with the echoes of the one that ran meanwhile
    // EDAY_ALL_REVERBS=1: both run all the time
    static const bool all = std::getenv("EDAY_ALL_REVERBS") != nullptr;
    if (!all && !sounded && !sounds) {
        voice.ReverbRests = true;
        return;
    }
    if (voice.ReverbRests) {
        voice.ReverbRests = false;
        for (const XAudioVoice* other : held)
            if (other != &voice && other->Reverb && !other->ReverbRests) {
                voice.Reverb->TakeEchoes(*other->Reverb);
                break;
            }
    }
    if (!voice.Reverb->IsActive())
        return;
    alignas(16) static float send[BlockSize];
    std::memcpy(send, voice.Mix[0], sizeof(send));
    std::memset(voice.Mix[0], 0, sizeof(voice.Mix[0]) * 2);
    voice.Reverb->ProcessMono(send, voice.Mix[0], voice.Mix[1], BlockSize);
    AddToOutputs(voice.Outputs, voice.HasNewReverb ? 0.f : gain, voice.Mix, 2);
}

void MixSubmix(XAudioVoice& voice, const std::vector<XAudioVoice*>& held)
{
    if (voice.Reverb) {
        const auto start = PartStart();
        MixReverb(voice, held);
        AddPart(GReverbMicros, start);
        return;
    }
    // a submix that nothing has fed for a third of a second has nothing left to say: its effects and its sends are passed over
    // EDAY_MIX_QUIET_SUBMIXES: all of them every block
    static const bool all = std::getenv("EDAY_MIX_QUIET_SUBMIXES") != nullptr;
    voice.QuietBlocks = voice.Fed ? 0 : voice.QuietBlocks + 1;
    if (!all && voice.QuietBlocks > 64)
        return;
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
        AddToOutputs(voice.Outputs, voice.Volume.load(std::memory_order_relaxed), voice.Mix, voice.Channels, inputs);
        return;
    }
    AddToOutputs(voice.Outputs, voice.Volume.load(std::memory_order_relaxed), voice.Mix, voice.Channels);
}

// the center and the surrounds go to both sides 3 db down, scaled so that one full speaker each fits
void FoldToStereo(const float (&mix)[NumSpeakers][BlockSize], float (&out)[BlockSize * 2])
{
    constexpr float part = 0.70710678f, scale = 1.f / (1.f + 2.f * part);
    for (u32 i = 0; i < BlockSize; i += 4) {
        const float32x4_t center = vmulq_n_f32(vld1q_f32(mix[2] + i), part);
        const auto side = [&](u32 front, u32 rear) {
            return vmulq_n_f32(vmlaq_n_f32(vaddq_f32(vld1q_f32(mix[front] + i), center), vld1q_f32(mix[rear] + i), part), scale);
        };
        vst2q_f32(out + i * 2, (float32x4x2_t{{side(0, 4), side(1, 5)}}));
    }
}

// holds the sum under full scale by turning it down in time: the output is a block late, so a loud block is known before it begins.
// cut off at full scale instead, several shots at once crackled. EDAY_HARD_CLIP=1: cut off
void HoldDown(float (&block)[BlockSize * 2])
{
    static const bool off = std::getenv("EDAY_HARD_CLIP") != nullptr;
    static float waiting[BlockSize * 2];
    static float waitingPeak = 0.f, gain = 1.f;
    constexpr float most = 0.98f, release = 1.f / 120.f; // back up in about two thirds of a second
    if (off)
        return; // (the output holds the samples to their range)
    const float peak = port::audio::Peak(block, BlockSize * 2);
    const auto allowed = [](float level) { return level > most ? most / level : 1.f; };
    const float before = gain;
    gain = std::min({allowed(waitingPeak), allowed(peak), before + release});
    GHeldDown.fetch_add(gain < 1.f, std::memory_order_relaxed);
    const float32x4_t step = vdupq_n_f32((gain - before) / BlockSize);
    static constexpr float counts[4] = {1.f, 1.f, 2.f, 2.f};
    float32x4_t by = vmlaq_f32(vdupq_n_f32(before), vld1q_f32(counts), step);
    const float32x4_t two = vaddq_f32(step, step);
    for (u32 i = 0; i < BlockSize * 2; i += 4) {
        const float32x4_t next = vld1q_f32(block + i);
        vst1q_f32(block + i, vmulq_f32(vld1q_f32(waiting + i), by));
        vst1q_f32(waiting + i, next);
        by = vaddq_f32(by, two);
    }
    waitingPeak = peak;
}

void MixBlock(float (&out)[BlockSize * 2])
{
    const auto blockStart = std::chrono::steady_clock::now();
    static u32 blocks = 0;
    GTimesBlock = blocks++ % TimedEvery == 0;
    static auto& held = *new std::vector<XAudioVoice*>;
    static auto& tails = *new std::vector<FTail>;
    const FHeldVoices holds(held);
    {
        // (after the voices are held: a tail's submix is then either held or its tails are gone)
        const FGuard guard(Lock());
        tails.swap(Tails());
    }
    std::memset(GSpeakers, 0, sizeof(GSpeakers));
    u8 lastStage = 0;
    // (a submix's sums belong to this thread alone)
    for (XAudioVoice* voice : held) {
        if (voice->IsSubmix) {
            voice->Fed = false;
            {
                // (the game may be giving it other outputs)
                const FGuard guard(voice->Own);
                voice->FoldsNow = FoldsThisBlock(*voice);
            }
            std::memset(voice->Mix, 0, sizeof(voice->Mix[0]) * voice->Channels);
            lastStage = std::max(lastStage, voice->Stage);
        }
    }
    static FChannels samples;
    for (FTail& tail : tails) {
        std::memcpy(samples, tail.Samples.data(), tail.Samples.size() * sizeof(float));
        AddToOutputs(tail.Outputs, 0.f, samples, tail.Channels);
    }
    tails.clear();

    // more voices than this are not decoded, the least of them are treated as unheard. what is said or fired once counts four times as
    // loud as a loop (the ambience goes first), one that has begun three times as loud again, so that it is not taken away in its
    // middle. a voice keeps its state for a sixth of a second at least and goes and comes over eight blocks. EDAY_MAX_VOICES=n, 0 for
    // all. when the blocks take most of their time the number goes down.
    // speech stands outside the cap: a line under gunfire is the quietest thing playing and the one a player misses.
    // EDAY_SPEECH_IN_CAP=1: speech is ranked with the rest
    static const bool speechInCap = std::getenv("EDAY_SPEECH_IN_CAP") != nullptr;
    static const u32 wantedVoices = std::getenv("EDAY_MAX_VOICES") ? static_cast<u32>(std::atoi(std::getenv("EDAY_MAX_VOICES"))) : 16;
    static float usual = 0.f; // microseconds of a block
    const u32 mostVoices = wantedVoices > 8 && usual > 0.79f * 1000000.f * BlockSize / MixRate() ? 8 : wantedVoices;
    constexpr u32 leastBlocks = 30;
    const auto isKept = [](const XAudioVoice& voice) { return !speechInCap && voice.Speech.load(std::memory_order_relaxed); };
    // the voices are ranked in one block of four, and in the first block of a new one
    static auto& weights = *new std::vector<float>;
    static float least = 0.f;
    bool ranks = blocks % 4 == 0;
    for (const XAudioVoice* voice : held)
        ranks = ranks || (!voice->IsSubmix && !voice->CapBlocks && voice->Running.load(std::memory_order_acquire));
    if (ranks) {
        weights.clear();
        for (XAudioVoice* voice : held) {
            voice->Weight = -1.f;
            voice->Level = 0.f;
            if (voice->IsSubmix || !voice->Running.load(std::memory_order_acquire) || voice->SampleType != XAudioSampleTypeXma || isKept(*voice))
                continue;
            const FGuard guard(voice->Own);
            const bool loops = !voice->Queue.empty() && voice->Queue.front().Loops != 0;
            const float level = voice->Level = LoudestRoute(*voice);
            voice->Weight = level * (loops ? 1.f : 4.f) * (voice->CutByCap ? 1.f : !loops && voice->Consumed ? 3.f : 1.5f);
            if (voice->Weight > 0.f)
                weights.push_back(voice->Weight);
        }
        least = 0.f;
        if (mostVoices && weights.size() > mostVoices) {
            std::nth_element(weights.begin(), weights.begin() + (mostVoices - 1), weights.end(), std::greater<float>());
            least = weights[mostVoices - 1];
        }
    }
    for (XAudioVoice* voice : held) {
        if (voice->IsSubmix || !voice->Running.load(std::memory_order_acquire))
            continue;
        const FGuard guard(voice->Own);
        if (!voice->Running)
            continue;
        const bool isXma = voice->SampleType == XAudioSampleTypeXma, isSpeech = voice->Speech.load(std::memory_order_relaxed);
        const bool toCut = isXma && least > 0.f && voice->Weight >= 0.f && voice->Weight < least;
        const bool isNew = !voice->Consumed && !voice->CapBlocks;
        voice->CapBlocks++;
        if (toCut != voice->CutByCap && (isNew || voice->CapBlocks > leastBlocks || isKept(*voice))) {
            voice->CutByCap = toCut;
            voice->CapBlocks = 1;
            GFadedOut.fetch_add(toCut && !isNew, std::memory_order_relaxed);
            if (isNew)
                voice->CapGain = 0.f;
        }
        voice->CapGain = std::clamp(voice->CapGain + (voice->CutByCap ? -0.125f : 0.125f), 0.f, 1.f);
        const float gain = voice->Volume.load(std::memory_order_relaxed) * voice->CapGain;
        bool isHeard = false;
        for (const FOutput& output : voice->Outputs)
            for (const FRoute& route : output.Routes)
                isHeard = isHeard || route.Applied != 0.f || LoadVolume(route) * gain != 0.f;
        // a voice under a sixth of full volume that is no speech is decoded at half its band: under the louder ones the
        // upper half is not told apart. EDAY_XMA_COARSE=0: never, 2: every voice (to hear what it does)
        static const int coarseMode = std::getenv("EDAY_XMA_COARSE") ? std::atoi(std::getenv("EDAY_XMA_COARSE")) : 1;
        // (up again only well above, so that it does not change back and forth)
        voice->Coarse = isXma && (coarseMode == 2 || (coarseMode == 1 && !isSpeech && voice->Level < (voice->Coarse ? 0.2f : 0.16f)));
        GMixedVoices.fetch_add(1, std::memory_order_relaxed);
        GHeardVoices.fetch_add(isHeard, std::memory_order_relaxed);
        GSpeechVoices.fetch_add(isSpeech && isHeard, std::memory_order_relaxed);
        GCoarseVoices.fetch_add(isHeard && voice->Coarse, std::memory_order_relaxed);
        GCutVoices.fetch_add(voice->CutByCap, std::memory_order_relaxed);
        GCutOnce.fetch_add(voice->CutByCap && !voice->Queue.empty() && !voice->Queue.front().Loops, std::memory_order_relaxed);
        // a voice nobody hears is moved on once in eight blocks, for all eight: most of the playing voices are of that kind. its
        // packets end up to 43 ms late
        if (!isHeard && isXma && SkipsUnheard()) {
            GSkippedVoices.fetch_add(1, std::memory_order_relaxed);
            if (++voice->UnheardBlocks >= 8) {
                PassUnheard(*voice, voice->UnheardBlocks);
                voice->UnheardBlocks = 0;
            }
            continue;
        }
        if (voice->UnheardBlocks) {
            PassUnheard(*voice, voice->UnheardBlocks);
            voice->UnheardBlocks = 0;
        }
        const auto rateStart = PartStart();
        const bool sounds = Resample(*voice, samples, isHeard);
        AddPart(GRateMicros, rateStart);
        const auto addStart = PartStart();
        if (sounds)
            AddToOutputs(voice->Outputs, gain, samples, voice->Channels);
        AddPart(GAddMicros, addStart);
    }
    const auto submixStart = PartStart();
    for (u32 stage = 0; stage <= lastStage; stage++) {
        for (XAudioVoice* voice : held) {
            if (!voice->IsSubmix || voice->Stage != stage)
                continue;
            const FGuard guard(voice->Own);
            if (!voice->Gone)
                MixSubmix(*voice, held);
        }
    }
    AddPart(GSubmixMicros, submixStart);
    FoldToStereo(GSpeakers, out);
    HoldDown(out);
    const u32 micros = MicrosSince(blockStart);
    usual += (static_cast<float>(micros) - usual) * 0.05f;
    GMixMicros.fetch_add(micros, std::memory_order_relaxed);
    GMixedBlocks.fetch_add(1, std::memory_order_relaxed);
    if (micros > GLongestBlock.load(std::memory_order_relaxed))
        GLongestBlock.store(micros, std::memory_order_relaxed);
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
    static const bool started = port::StartAudio(static_cast<int>(MixRate()), Render, nullptr);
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
        voice.Reverb = std::make_unique<FI3DL2Reverb>(static_cast<int>(MixRate()));
        return;
    }
    const size_t index = static_cast<size_t>(effect.Id) - FirstGameEffect;
    if (index >= GEffects.size())
        return;
    u32 size = 0;
    XAudioCustomEffect* made = nullptr;
    if (GEffects[index].QuerySize(&effect, size) >= 0) {
        void* const memory = std::malloc(size);
        if (memory && GEffects[index].Create(&effect, memory, made) >= 0 && made)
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
    EndSounding(voice);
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
        Flush(*voice);
        voice->Gone = true;
    }
    {
        const FGuard guard(Lock());
        Voices().erase(std::remove(Voices().begin(), Voices().end(), voice), Voices().end());
        for (FTail& tail : Tails())
            tail.Outputs.erase(std::remove_if(tail.Outputs.begin(), tail.Outputs.end(), [&](const FOutput& output) { return output.Target == voice; }), tail.Outputs.end());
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
    state.Pieces = packet.Pieces;
    state.PiecePackets = packet.PieceSize / XmaDecoder::PacketSize;
    state.Stream = packet.Stream;
    state.Size = packet.Size;
    state.Loops = packet.LoopCount;
    state.Context = packet.Context;
    const XAudioLoopRegion& loop = packet.Loops[0];
    if (voice->SampleType == XAudioSampleTypeXma && packet.LoopCount && loop.End) {
        constexpr u32 subframe = XmaDecoder::SamplesPerFrame / 4;
        state.Index = IndexOf(state, static_cast<u32>(voice->StreamChannels.size()));
        const FXmaIndex& index = state.Index->Streams[0];
        // where the quarters of a frame lie in what the decoder gives out (found by the joins of 50 of the game's loops: the sound goes on
        // without a break there and nowhere near)
        constexpr u32 offset = 384;
        const u32 begin = index.FrameAt(state, loop.Start) * XmaDecoder::SamplesPerFrame + loop.SubframeSkip * subframe;
        const u32 end = index.FrameAt(state, loop.End) * XmaDecoder::SamplesPerFrame + (loop.SubframeEnd + 1) * subframe;
        state.LoopBegin = begin > offset ? begin - offset : 0;
        state.LoopEnd = end > offset ? end - offset - 1 : 0;
    }
    if (state.Stream)
        state.Stream->Want(16); // (the first 16 are in memory)
    // (before the voice's lock, which the mixer waits on. the voice's format does not change once it is made)
    FindLoop(*voice, state);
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
    EndSounding(*voice);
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
u32 XAudioGetMixRate() { return MixRate(); }
float XAudioGetPlayedSeconds(XAudioVoice* voice)
{
    if (!voice)
        return 0.f;
    const FGuard guard(voice->Own);
    return static_cast<float>(voice->Consumed) / static_cast<float>(voice->Rate);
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
    voice->NewReverb = params;
    voice->HasNewReverb = true;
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
    const u32 blocks = GMixedBlocks.exchange(0);
    if (!blocks)
        return false;
    const auto each = [&](std::atomic<u32>& count) { return double(count.exchange(0)) / blocks; };
    const double decode = each(GDecodeMicros) / 1000., rates = each(GRateMicros) / 1000. - decode, submix = each(GSubmixMicros) / 1000., reverb = each(GReverbMicros) / 1000.;
    const double voices = each(GMixedVoices), heard = each(GHeardVoices), skipped = each(GSkippedVoices), all = each(GMixMicros) / 1000., adds = each(GAddMicros) / 1000.;
    const double cutAll = each(GCutVoices), cutOnce = each(GCutOnce), speech = each(GSpeechVoices), coarse = each(GCoarseVoices);
    std::snprintf(text, size,
                  "audio mix: %u blocks, %.1f voices a block, %.1f heard, %.1f not decoded; %.2f ms a block of %.2f, the longest %.2f: decoding %.2f, rates %.2f, sums %.2f, effects %.2f, "
                  "reverbs %.2f, the rest %.2f; left out by the cap %.1f a block (%.2f of them not loops), %u times one that had begun; speech %.2f a block; coarse %.1f; ends "
                  "smoothed %u, blocks turned down %u, two sides from the start %u, waits for the disc %u, gaps in the output %u; loops kept %u KB, %.2f pieces a block read from them, %.2f of other loops decoded",
                  unsigned(blocks), voices, heard, skipped, all, BlockSize * 1000. / MixRate(), GLongestBlock.exchange(0) / 1000., decode, rates, adds, submix - reverb, reverb,
                  all - decode - rates - adds - submix, cutAll, cutOnce, unsigned(GFadedOut.exchange(0)), speech, coarse, unsigned(GTailed.exchange(0)),
                  unsigned(GHeldDown.exchange(0)), unsigned(GFoldedBlocks.exchange(0)), unsigned(GStreamWaits.exchange(0)), port::TakeAudioGaps(), unsigned(GLoopBytes / 1024), each(GLoopServed), each(GLoopDecoded));
    return true;
}
