#include "VoiceMicrophone.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <new>

#include "VoiceClock.h"
#include "VoiceEngine.h"
#include "VoiceTalkers.h"
#include "XeVoiceXdk.h"

namespace XeVoice
{
// 82947f08
s32 Microphone::Create(Engine& engine, LocalTalker& talker, u32 numPackets, Stream* const* streams, u32 numStreams, std::unique_ptr<Microphone>& microphone)
{
    microphone.reset(new (std::nothrow) Microphone(engine, talker));
    if (!microphone)
        return ErrorNoMemory;
    Microphone& self = *microphone;
    self.NumPackets = numPackets;
    self.NumStreams = numStreams;
    s32 result = Ok;
    for (u32 i = 0; i < numStreams && result >= 0; i++) {
        self.Streams[i] = streams[i];
        self.StreamPackets[i].reset(new (std::nothrow) Packet[numPackets]);
        self.StreamNodes[i].reset(new (std::nothrow) PacketNode[numPackets]);
        if (!self.StreamPackets[i] || !self.StreamNodes[i]) {
            result = ErrorNoMemory;
            break;
        }
        for (u32 j = 0; j < numPackets; j++)
            self.StreamNodes[i][j].Item = &self.StreamPackets[i][j];
    }
    if (result >= 0)
        result = self.ClearPackets();
    if (result < 0)
        microphone.reset();
    return result;
}

// 82947d70
Microphone::~Microphone()
{
    for (u32 i = 0; i < NumStreams; i++)
        if (Streams[i])
            Streams[i]->Abort();
}

// 82947298
s32 Microphone::ClearPackets()
{
    u32 size = 0;
    for (u32 i = 0; i < NumStreams; i++)
        size = std::max(size, Streams[i]->Kind->InputSize);
    for (u32 i = 0; i < NumStreams; i++)
        if (size % Streams[i]->Kind->Unit)
            size *= Streams[i]->Kind->Unit;
    if (!Data) {
        Data.reset(new (std::nothrow) u8[size * NumPackets]);
        Packets.reset(new (std::nothrow) Packet[NumPackets]);
        Nodes.reset(new (std::nothrow) PacketNode[NumPackets]);
        if (!Data || !Packets || !Nodes) {
            Data.reset();
            Packets.reset();
            Nodes.reset();
            return ErrorNoMemory;
        }
    }
    std::memset(Data.get(), 0, size * NumPackets);
    for (u32 i = 0; i < NumPackets; i++) {
        Packet& packet = Packets[i];
        packet.Status = PacketDone;
        packet.Used = 0;
        packet.Data = Data.get() + size * i;
        packet.Size = size;
        packet.Format = PacketFormat::Pcm;
        packet.Users = 0;
        Nodes[i] = {&packet, nullptr};
    }
    return Ok;
}

// 82947e70
void Microphone::Open()
{
    Reset();
    ClearPackets();
    for (u32 i = 0; i < NumPackets; i++)
        Capture(&Nodes[i]);
    Sequence = 0;
    bTalking = false;
    Hold = 0;
    SinceReset = 0;
    Threshold = QuietThreshold;
    LastTick = GetTicks();
}

// 82947770
void Microphone::Reset()
{
    for (u32 i = 0; i < NumStreams; i++) {
        Streams[i]->Abort();
        while (Encoding[i].PopFront()) {
        }
    }
    while (Captured.PopFront()) {
    }
}

// 82947488
void Microphone::DetectVoice(const Packet& packet, bool silent)
{
    const u32 numSamples = packet.Size / sizeof(s16);
    const u32 time = numSamples * 1000 / SamplesPerSecond;
    const bool wasTalking = bTalking;
    if (Owner.Settings.OnMicrophoneData) {
        Owner.Settings.OnMicrophoneData(Talker.User, packet.Data, packet.Size, bTalking);
        silent = false;
    }
    if (!Owner.Settings.bCustomDetection) {
        bTalking = false;
        if (!silent && !Talker.bMuted) {
            const s16* samples = reinterpret_cast<const s16*>(packet.Data);
            u32 sum = 0;
            for (u32 i = 0; i < numSamples; i++)
                sum += static_cast<u32>(std::abs(samples[i]));
            bTalking = Threshold < sum / numSamples;
        }
        if (bTalking) {
            Hold = HoldTime;
            Threshold = TalkThreshold;
        } else if (Hold > 0) {
            bTalking = true;
            Hold -= static_cast<s32>(time);
        } else {
            Threshold = QuietThreshold;
        }
    }
    if ((bTalking && !wasTalking) || SinceReset > CodecResetTime) {
        SinceReset = 0;
        Sequence++;
        Adpcm = {};
    }
    if (bTalking)
        SinceReset += time;
}

// 82947620
void Microphone::Capture(PacketNode* node)
{
    Packet& packet = *node->Item;
    if (packet.Format == PacketFormat::Pcm)
        packet.Size >>= 2;
    packet.Format = Talker.CaptureFormat;
    s32 result = ErrorFail;
    if (Talker.Headset && Talker.Access != EVoiceAccess::Nobody)
        result = Kernel::VoiceSubmitPacket(Talker.Headset, true, packet);
    if (result < 0) {
        packet.Used = packet.Size;
        packet.Status = PacketAborted;
    }
    Captured.PushBack(node);
}

// 829476f0
void Microphone::SubmitToStream(u32 stream, PacketNode* node)
{
    if (Streams[stream]->SubmitInput(*node->Item) < 0)
        node->Item->MarkRead();
    Encoding[stream].PushBack(node);
}

// the part of 82947830 that turns compressed samples into 16 bit ones in the packet itself, with four times the size
void Microphone::Unpack(Packet& packet, AdpcmState& state)
{
    s16* samples = reinterpret_cast<s16*>(packet.Data);
    if (packet.Format == PacketFormat::Adpcm) {
        // each half moves behind the place its samples take
        const u32 half = packet.Size / 2;
        std::memcpy(packet.Data + half * 7, packet.Data + half, half);
        std::memcpy(packet.Data + half * 3, packet.Data, half);
        const auto decode = [&state](s16* output, const u8* input, u32 count) {
            for (; count; count--) {
                const u8 codes = *input++;
                *output++ = static_cast<s16>(state.Decode(codes & 0xf) << 2);
                *output++ = static_cast<s16>(state.Decode(codes >> 4) << 2);
            }
        };
        decode(samples, packet.Data + half * 3, half);
        decode(samples + half * 2, packet.Data + half * 7, half);
    } else if (packet.Format == PacketFormat::MuLaw) {
        for (u32 i = packet.Size; i--;)
            samples[i * 2] = samples[i * 2 + 1] = DecodeMuLaw(packet.Data[i]);
    }
}

// 82947830
s32 Microphone::Process()
{
    const u32 now = GetTicks();
    TimeOwed += static_cast<s32>(now - LastTick);
    // one failed packet makes the rest of this round count as silent
    bool silent = false;
    for (u32 count = 0; Captured.Head && count < NumPackets; count++) {
        Packet& packet = *Captured.Head->Item;
        if (packet.IsPending() || packet.Users || TimeOwed < static_cast<s32>(PacketTime))
            break;
        const bool compressed = packet.Format != PacketFormat::Pcm;
        if (packet.Status == PacketDone) {
            if (compressed)
                Unpack(packet, Adpcm);
        } else {
            silent = true;
        }
        if (compressed) {
            packet.Format = PacketFormat::Pcm;
            packet.Size <<= 2;
            packet.Used = packet.Size;
        }
        if (packet.Status != PacketDone) {
            std::memset(packet.Data, 0, packet.Size);
            packet.MarkRead();
        }
        DetectVoice(packet, silent);
        if (bTalking) {
            const size_t index = static_cast<size_t>(&packet - Packets.get());
            for (u32 i = 0; i < NumStreams; i++) {
                PacketNode* node = &StreamNodes[i][index];
                node->Item->Status = PacketDone;
                node->Item->Used = 0;
                node->Item->Data = packet.Data;
                node->Item->Size = packet.Size;
                SubmitToStream(i, node);
                packet.Users++;
            }
        }
        PacketNode* node = Captured.PopFront();
        if (!packet.Users)
            Capture(node);
        LastTick = now;
        TimeOwed = std::max(TimeOwed - static_cast<s32>(PacketTime), 0);
    }

    s32 result = Ok;
    for (u32 i = 0; i < NumStreams; i++) {
        const u32 kind = Streams[i]->Kind->Kind;
        result = Streams[i]->Process(Owner.LocalQueued[Talker.User][kind], static_cast<u32>(Owner.LocalAllowed[Talker.User][kind]));
        if (!Streams[i]->IsRunning())
            bTalking = false;
    }
    if (result < 0)
        return result;

    for (u32 i = 0; i < NumStreams; i++) {
        while (Encoding[i].Head) {
            const Packet& done = *Encoding[i].Head->Item;
            const size_t index = static_cast<size_t>(&done - StreamPackets[i].get());
            Packet& packet = Packets[index];
            if (done.IsPending() || !packet.Users)
                break;
            Encoding[i].PopFront();
            if (!--packet.Users)
                Capture(&Nodes[index]);
        }
    }
    return result;
}
}  // namespace XeVoice
