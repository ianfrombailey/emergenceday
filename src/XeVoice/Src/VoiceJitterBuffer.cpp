#include "VoiceJitterBuffer.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <new>

#include "VoiceClock.h"

namespace XeVoice
{
// 82940428, 8293feb0 frees it
s32 JitterBuffer::Create(Stream& stream, std::unique_ptr<JitterBuffer>& buffer)
{
    buffer.reset(new (std::nothrow) JitterBuffer);
    if (!buffer)
        return ErrorNoMemory;
    buffer->Target = &stream;
    std::fill(std::begin(buffer->Losses), std::end(buffer->Losses), buffer->TargetLoss);
    s32 result = buffer->Pool.Create(stream.Kind->InputSize + ChatHeader::Size, MaxDelayPackets, 0);
    if (result >= 0) {
        buffer->Nodes.reset(new (std::nothrow) PacketNode[MaxDelayPackets]);
        if (!buffer->Nodes)
            result = ErrorNoMemory;
    }
    if (result < 0) {
        buffer.reset();
        return result;
    }
    for (u32 i = 0; i < MaxDelayPackets; i++) {
        buffer->Nodes[i].Item = &buffer->Pool.Packets[i];
        buffer->Free.PushBack(&buffer->Nodes[i]);
    }
    return Ok;
}

void JitterBuffer::FreeWaiting()
{
    while (PacketNode* node = Waiting.PopFront())
        Free.PushBack(node);
}

// 82940370
void JitterBuffer::Reset()
{
    DelayPackets = static_cast<u16>(Delay / PacketTime);
    PlayTime = 0;
    StartTime = 0;
    bRunning = false;
    LossWeight = 0.;
    NumReceived = 0;
    Sequence = 0;
    NumLate = 0;
    FreeWaiting();
    std::fill(std::begin(Losses), std::end(Losses), TargetLoss);
}

// 8293f850
u64 JitterBuffer::GetClock() const { return GetMilliseconds(); }

// 8293f8a8
bool JitterBuffer::IsDue()
{
    // without a sign: a playback that is ahead of the clock counts as due
    if (!bRunning || GetClock() - StartTime - PlayTime < static_cast<u64>(Delay))
        return false;
    Due = Delay;
    return true;
}

// 8293f918
JitterBuffer::EArrival JitterBuffer::Classify(u16 number, u64& time)
{
    time = 0;
    const u32 current = (static_cast<u32>(PlayTime / PacketTime & 0xffff) + FirstNumber) % NumNumbers;
    const u32 lowest = (current + NumNumbers - MostPackets) % NumNumbers;
    const u32 highest = (current + NumNumbers + MostPackets) % NumNumbers;
    const bool inWindow = lowest < highest ? lowest <= number && number <= highest : lowest <= number || number <= highest;
    if (!inWindow) {
        NumOutliers++;
        return EArrival::Outlier;
    }
    NumOutliers = 0;
    // the window may go over the end of the numbers, before or after the current one
    bool late;
    if (lowest < highest)
        late = number < current;
    else if (current < highest)
        late = number < current || highest < number;
    else
        late = lowest <= number && number < current;
    if (late)
        return EArrival::Late;
    time = static_cast<u64>((number + NumNumbers - current) % NumNumbers * PacketTime + PlayTime);
    return EArrival::InTime;
}

// 8293fa40
s32 JitterBuffer::InsertByTime(PacketNode* node)
{
    PacketNode* before = nullptr;
    PacketNode* after = Waiting.Head;
    while (after && after->Item->Time <= node->Item->Time) {
        before = after;
        after = after->Next;
    }
    // the original only finds a repeated packet at the end of the list
    if (!after && before && before->Item->Time == node->Item->Time)
        return ErrorFail;
    if (!after) {
        Waiting.PushBack(node);
    } else if (!before) {
        Waiting.PushFront(node);
    } else {
        node->Next = after;
        before->Next = node;
    }
    return Ok;
}

// 8293fb10
void JitterBuffer::Restart(u16 number)
{
    NumLate = 0;
    NumReceived = 0;
    FirstNumber = static_cast<u16>((number + NumNumbers - DelayPackets) % NumNumbers);
    StartTime += PlayTime;
    PlayTime = 0;
    FreeWaiting();
}

// 8293fbe0: a longer delay when too much comes late, a shorter one when next to nothing does
void JitterBuffer::AdaptDelay()
{
    const u32 index = DelayPackets - LeastPackets;
    const double received = NumReceived;
    const double late = NumLate / received;
    const double loss = late < 1. ? late : 1.;
    double weight = LossRate * received;
    if (!(weight < 1.))
        weight = 1.;
    LossWeight = weight;
    Losses[index] = std::fma(1. - weight, Losses[index], weight * loss);
    NumReceived = 0;
    NumLate = 0;

    const double distance = std::fabs(Losses[index] - TargetLoss);
    if (!(Losses[index] < TargetLoss)) {
        if (index + 1 < NumDelays && std::fabs(Losses[index + 1] - TargetLoss) < distance && PlayTime) {
            PlayTime -= PacketTime;
            Delay += PacketTime;
            DelayPackets = static_cast<u16>(Delay / PacketTime);
        }
        return;
    }
    if (!index || !(std::fabs(Losses[index - 1] - TargetLoss) < distance))
        return;
    Delay -= PacketTime;
    DelayPackets = static_cast<u16>(Delay / PacketTime);
    PacketNode* first = Waiting.Head;
    if (!first)
        return;
    const u64 time = first->Item->Time;
    PlayTime += PacketTime;
    if (time >= static_cast<u64>(PlayTime))
        return;
    // the first packet moves up by one, or goes when that place is taken
    for (const PacketNode* node = first; node && node->Item->Time <= time + PacketTime; node = node->Next) {
        if (node->Item->Time == time + PacketTime) {
            Free.PushBack(Waiting.PopFront());
            return;
        }
    }
    first->Item->Time += PacketTime;
}

// 829401a0
s32 JitterBuffer::Insert(const u8* data, u32 size)
{
    const ChatHeader header = ChatHeader::Load(data);
    if (!bRunning) {
        StartTime = GetTicks();
        PlayTime = 0;
        Sequence = header.Sequence;
        FirstNumber = header.Number;
        bRunning = true;
    }
    if (header.Sequence != Sequence) {
        AdaptDelay();
        Sequence = header.Sequence;
    }
    u64 time;
    const EArrival arrival = Classify(header.Number, time);
    NumReceived++;
    if (arrival == EArrival::Late) {
        NumLate++;
        return ResultFalse;
    }
    if (arrival == EArrival::Outlier) {
        if (NumOutliers <= MaxOutliers)
            return ResultFalse;
        Restart(header.Number);
        Classify(header.Number, time);
    }
    PacketNode* node = Free.PopFront();
    if (!node)
        return ResultFalse;
    node->Item->Time = time;
    std::memcpy(node->Item->Data, data, size);
    node->Item->Used = size;
    if (InsertByTime(node) >= 0)
        return Ok;
    Free.PushBack(node);
    NumReceived--;
    return ResultFalse;
}

// 8293fe18
s32 JitterBuffer::Submit(PacketNode* node)
{
    Packet& packet = *node->Item;
    packet.Data += ChatHeader::Size;
    packet.Size -= ChatHeader::Size;
    const s32 result = Target->SubmitInput(packet);
    if (result < 0) {
        packet.Data -= ChatHeader::Size;
        packet.Size += ChatHeader::Size;
    } else {
        Submitted.PushBack(node);
    }
    return result;
}

// 8293ff28
void JitterBuffer::Service()
{
    s32 result = ErrorFail;
    PacketNode* node = nullptr;
    if (!IsDue()) {
        Due = 0;
    } else if (!(node = Waiting.Head)) {
        bRunning = false;
        Due = 0;
    } else if (node->Item->Time == static_cast<u64>(PlayTime)) {
        Waiting.PopFront();
        std::memcpy(LastPacket, node->Item->Data, std::min(node->Item->Size, MaxPacketSize));
        bHasLastPacket = true;
        result = Submit(node);
        if (result < 0)
            Waiting.PushFront(node);
        else
            Due += PacketTime;
    } else {
        // the last packet fills a gap once
        NumMissed++;
        if (!bHasLastPacket) {
            result = Ok;
        } else if ((node = Free.PopFront())) {
            std::memcpy(node->Item->Data, LastPacket, MaxPacketSize);
            node->Item->Used = MaxPacketSize;
            result = Submit(node);
            if (result < 0) {
                node->Item->Used = 0;
                Free.PushFront(node);
            } else {
                bHasLastPacket = false;
            }
        }
    }
    if (result >= 0) {
        PlayTime += PacketTime;
        NumPlayed++;
    }
    if (Due > 0)
        Due -= PacketTime;

    while (Submitted.Head && !Submitted.Head->Item->IsPending()) {
        node = Submitted.PopFront();
        Packet& packet = *node->Item;
        packet.Data -= ChatHeader::Size;
        packet.Size += ChatHeader::Size;
        packet.Used = 0;
        std::memset(packet.Data, 0, packet.Size);
        Free.PushBack(node);
    }
}
}  // namespace XeVoice
