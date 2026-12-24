// holds the packets of a remote talker back for a moment, puts them in order and fills the gaps.
#pragma once

#include "VoicePackets.h"

namespace XeVoice
{
// in front of each packet that is sent, big endian: the sequence, the number and whether only friends may listen
struct ChatHeader {
    static constexpr u32 Size = 2;

    u8 Sequence; // 4 bits, a new one for each time somebody talks
    u16 Number;  // 11 bits
    bool bFriendsOnly;

    static ChatHeader Load(const u8* data)
    {
        const u32 word = data[0] << 8 | data[1];
        return {static_cast<u8>(word >> 12), static_cast<u16>(word >> 1 & 0x7ff), (word & 1) != 0};
    }
    void Store(u8* data) const
    {
        const u32 word = (Sequence & 0xfu) << 12 | (Number & 0x7ffu) << 1 | (bFriendsOnly ? 1 : 0);
        data[0] = static_cast<u8>(word >> 8);
        data[1] = static_cast<u8>(word);
    }
};

class JitterBuffer { // 0x190 bytes
public:
    static s32 Create(Stream& stream, std::unique_ptr<JitterBuffer>& buffer);

    void Reset();
    // 1 for a packet that comes too late or does not fit
    s32 Insert(const u8* data, u32 size);
    // gives the packet that is due to the stream and takes back the ones it has read
    void Service();

private:
    enum class EArrival { InTime, Late, Outlier };

    static constexpr u32 PacketTime = 20; // milliseconds
    static constexpr u32 NumNumbers = 0x1000;
    static constexpr u32 MaxDelayPackets = 28;
    static constexpr u32 NumDelays = 25;
    static constexpr u32 MaxPacketSize = 10;

    u64 GetClock() const;
    bool IsDue();
    EArrival Classify(u16 number, u64& time);
    s32 InsertByTime(PacketNode* node);
    void Restart(u16 number);
    void AdaptDelay();
    s32 Submit(PacketNode* node);
    void FreeWaiting();

    PacketPool Pool;                      // 0x00
    std::unique_ptr<PacketNode[]> Nodes;  // 0x04
    s64 PlayTime = 0;                     // 0x10, since the start
    s64 StartTime = 0;                    // 0x18
    u16 FirstNumber = 0;                  // 0x20
    s64 Delay = 240;                      // 0x28
    s64 Due = 0;                          // 0x38
    u16 DelayPackets = 12;                // 0x40
    u16 MostPackets = MaxDelayPackets;    // 0x42
    u16 LeastPackets = 4;                 // 0x44
    bool bRunning = false;                // 0x48
    double Losses[NumDelays];             // 0x50, the share of late packets seen with each delay
    double TargetLoss = 0.005;            // 0x118
    double LossRate = 1. / 1500.;         // 0x120
    double LossWeight = 0.;               // 0x128
    u32 NumReceived = 0;                  // 0x130
    u8 Sequence = 0;                      // 0x134
    u32 NumLate = 0;                      // 0x138
    u32 NumMissed = 0;                    // 0x13c
    u32 NumPlayed = 0;                    // 0x140
    u8 LastPacket[MaxPacketSize] = {};    // 0x154
    bool bHasLastPacket = false;          // 0x160
    u32 NumOutliers = 0;                  // 0x164
    u32 MaxOutliers = 10;                 // 0x168
    PacketList Free;                      // 0x16c
    PacketList Waiting;                   // 0x174, by time
    PacketList Submitted;                 // 0x17c
    Stream* Target = nullptr;             // 0x188
};
}  // namespace XeVoice
