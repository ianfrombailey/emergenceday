// packets of voice data, the lists they wait in and the streams that turn one kind of data into another.
#pragma once

#include <atomic>
#include <memory>

#include "Decomp.h"

namespace XeVoice
{
class Engine;

constexpr s32 Ok = 0;
constexpr s32 ResultFalse = 1; // nothing was done
constexpr s32 ErrorFail = static_cast<s32>(0x80004005);
constexpr s32 ErrorNotImplemented = static_cast<s32>(0x80004001);
constexpr s32 ErrorAbort = static_cast<s32>(0x80004004);
constexpr s32 ErrorPendingData = static_cast<s32>(0x8000000a);
constexpr s32 ErrorNoMemory = static_cast<s32>(0x8007000e);
constexpr s32 ErrorInvalidArgument = static_cast<s32>(0x80070057);
constexpr s32 ErrorQueueFull = static_cast<s32>(0x8007007a);

constexpr u32 PacketDone = 0;
constexpr u32 PacketPending = 0x103;
constexpr u32 PacketAborted = 0xc0000001;

enum class PacketFormat : u32 { Pcm, Adpcm, MuLaw };

struct Packet {
    std::atomic<u32> Status{PacketDone};
    u32 Used = 0;                            // 0x04
    u8* Data = nullptr;                      // 0x08
    u32 Size = 0;                            // 0x0c
    PacketFormat Format = PacketFormat::Pcm; // 0x14
    u32 Users = 0;                           // 0x18, the streams that still read it
    u64 Time = 0;                            // 0x18 of a jitter buffer's packet, milliseconds

    bool IsPending() const { return Status == PacketPending; }
    void MarkRead() { Status = PacketDone; Used = Size; }
    // counts bytes as used, never more than there are. true when none are left.
    bool Advance(u32 bytes)
    {
        Used = Used + bytes < Size ? Used + bytes : Size;
        return Used == Size;
    }
};

struct PacketNode {
    Packet* Item = nullptr;
    PacketNode* Next = nullptr;
};

struct PacketList {
    PacketNode* Head = nullptr;
    PacketNode* Tail = nullptr;

    void PushBack(PacketNode* node);
    void PushFront(PacketNode* node);
    PacketNode* PopFront(); // null when the list is empty
    u32 Count() const;
};

// packets with their data in one block
struct PacketPool {
    std::unique_ptr<u8[]> Data;       // 0x00
    std::unique_ptr<Packet[]> Packets; // 0x04

    // the header lies in front of each packet's data and is not part of its size
    s32 Create(u32 dataSize, u32 count, u32 header);
};

// packets on their way through a stream
class PacketQueue { // 0x14 bytes
public:
    static s32 Create(u32 size, std::unique_ptr<PacketQueue>& queue);
    s32 Submit(Packet& packet);
    PacketNode* Complete(PacketNode* node); // the packet that is next now
    PacketNode* First() const { return Used.Head; }
    u32 Count() const { return Used.Count(); }

private:
    PacketList Free;                    // 0x00
    PacketList Used;                    // 0x08
    std::unique_ptr<PacketNode[]> Nodes; // 0x10
};

class Stream;

struct Stage {
    enum EKind : u32 { Pass, Encode, Decode, NumKinds };

    std::unique_ptr<Stream> (*Create)();
    EKind Kind;     // 0x0c
    u32 Unit;       // 0x14, the bytes it takes at once
    u32 InputSize;  // 0x18, of a packet
    u32 OutputSize; // 0x1c
};
extern const Stage EncodeStage; // 82bb53dc
extern const Stage DecodeStage; // 82bb53fc
extern const Stage PassStage;   // 82bb5644

class Stream {
public:
    static constexpr u32 MaxOutputs = 2;
    static constexpr u32 NoLimit = ~0u;

    virtual ~Stream();

    static s32 Create(Engine& engine, const Stage& stage, u32 inputPackets, const u32 (&outputPackets)[MaxOutputs], std::unique_ptr<Stream>& stream);
    s32 SubmitInput(Packet& packet);
    s32 SubmitOutput(u32 output, Packet& packet);
    // gives all packets back unread
    void Abort();
    // the first waiting packet of the input, or of one output, null when there is none
    Packet* AbortInput();
    Packet* AbortOutput(u32 output);
    // drops the oldest of the queued packets and works on the allowed ones
    s32 Process(u32 queued, u32 allowed);

    bool IsRunning() const { return (Outputs[0] && bOutputRunning[0]) || (Outputs[1] && bOutputRunning[1]); }
    // packets that wait for work, 0 while nobody takes the results
    u32 CountQueued() const { return IsRunning() ? Input->Count() : 0; }

    const Stage* Kind = nullptr;        // 0x18
    bool bOutputRunning[MaxOutputs] = {}; // 0x10

protected:
    // the packets being filled, by output
    struct Targets {
        PacketNode* Nodes[MaxOutputs];
        u32 Count;
    };

    virtual s32 Start() { return ResultFalse; }
    virtual s32 Run(u32 packets) = 0;
    Targets GetTargets() const;
    // copies to every target and moves on to the next packet where one is full
    void Write(Targets& targets, const void* data, u32 size, bool clamp);
    PacketNode* Read(PacketNode* node, u32 size);
    PacketNode* DropInput(PacketNode* node);

    std::unique_ptr<PacketQueue> Input;               // 0x04
    std::unique_ptr<PacketQueue> Outputs[MaxOutputs]; // 0x08
};
}  // namespace XeVoice
