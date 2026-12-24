// what the headset of a player records: takes the packets from the system, finds out who talks and feeds the streams.
#pragma once

#include "VoiceAdpcm.h"
#include "VoicePackets.h"

namespace XeVoice
{
struct LocalTalker;

class Microphone { // 0xa0 bytes
public:
    static s32 Create(Engine& engine, LocalTalker& talker, u32 numPackets, Stream* const* streams, u32 numStreams, std::unique_ptr<Microphone>& microphone);
    ~Microphone();

    void Open();
    void Reset();
    s32 Process();

    u8 Sequence = 0;       // 0x8c, one more each time the talking starts
    bool bTalking = false; // 0x90

private:
    static constexpr u32 MaxStreams = Stream::MaxOutputs;
    static constexpr u32 PacketTime = 20;      // milliseconds
    static constexpr u32 SamplesPerSecond = 16000;
    static constexpr u32 QuietThreshold = 600; // mean size of a sample
    static constexpr u32 TalkThreshold = 300;
    static constexpr s32 HoldTime = 500;
    static constexpr u32 CodecResetTime = 30000;

    s32 ClearPackets();
    void DetectVoice(const Packet& packet, bool silent);
    void Capture(PacketNode* node);
    void SubmitToStream(u32 stream, PacketNode* node);
    static void Unpack(Packet& packet, AdpcmState& state);

    Engine& Owner;                                 // 0x00
    LocalTalker& Talker;                           // 0x04
    std::unique_ptr<u8[]> Data;                    // 0x08
    u32 NumPackets = 0;                            // 0x0c
    u32 LastTick = 0;                              // 0x10
    s32 TimeOwed = 0;                              // 0x14
    AdpcmState Adpcm;                              // 0x18
    Stream* Streams[MaxStreams] = {};              // 0x50
    std::unique_ptr<PacketNode[]> StreamNodes[MaxStreams]; // 0x58
    std::unique_ptr<PacketNode[]> Nodes;           // 0x60
    PacketList Encoding[MaxStreams];               // 0x64
    PacketList Captured;                           // 0x74
    std::unique_ptr<Packet[]> StreamPackets[MaxStreams]; // 0x7c
    std::unique_ptr<Packet[]> Packets;             // 0x84
    u32 NumStreams = 0;                            // 0x88
    u32 Threshold = 0;                             // 0x94
    s32 Hold = 0;                                  // 0x98
    u32 SinceReset = 0;                            // 0x9c

    Microphone(Engine& engine, LocalTalker& talker) : Owner(engine), Talker(talker) {}
};
}  // namespace XeVoice
