#include "VoicePackets.h"

#include <algorithm>
#include <cstring>
#include <new>

namespace XeVoice
{
void PacketList::PushBack(PacketNode* node)
{
    node->Next = nullptr;
    (Tail ? Tail->Next : Head) = node;
    Tail = node;
}

void PacketList::PushFront(PacketNode* node)
{
    node->Next = Head;
    Head = node;
    if (!Tail)
        Tail = node;
}

PacketNode* PacketList::PopFront()
{
    PacketNode* node = Head;
    if (!node)
        return nullptr;
    if (node == Tail)
        Tail = nullptr;
    Head = node->Next;
    node->Next = nullptr;
    return node;
}

// 8293f478
u32 PacketList::Count() const
{
    u32 count = 0;
    for (const PacketNode* node = Head; node; node = node->Next)
        count++;
    return count;
}

// 8293f760, 8293f618 frees it
s32 PacketPool::Create(u32 dataSize, u32 count, u32 header)
{
    Data.reset(new (std::nothrow) u8[dataSize * count]());
    Packets.reset(new (std::nothrow) Packet[count]);
    if (!Data || !Packets) {
        Data.reset();
        Packets.reset();
        return ErrorNoMemory;
    }
    for (u32 i = 0; i < count; i++) {
        Packets[i].Size = dataSize - header;
        Packets[i].Data = Data.get() + dataSize * i + header;
    }
    return Ok;
}

// 8293f6a0, 8293f5b8 frees it
s32 PacketQueue::Create(u32 size, std::unique_ptr<PacketQueue>& queue)
{
    queue.reset(new (std::nothrow) PacketQueue);
    if (queue)
        queue->Nodes.reset(new (std::nothrow) PacketNode[size]);
    if (!queue || !queue->Nodes) {
        queue.reset();
        return ErrorNoMemory;
    }
    while (size)
        queue->Free.PushBack(&queue->Nodes[--size]);
    return Ok;
}

// 8293f518
s32 PacketQueue::Submit(Packet& packet)
{
    PacketNode* node = Free.PopFront();
    if (!node)
        return ErrorQueueFull;
    packet.Used = 0;
    packet.Status = PacketPending;
    node->Item = &packet;
    Used.PushBack(node);
    return Ok;
}

// 8293f498
PacketNode* PacketQueue::Complete(PacketNode* node)
{
    if (node->Item->IsPending())
        node->Item->Status = PacketDone;
    node->Item = nullptr;
    if (node == Used.Head)
        Used.PopFront();
    Free.PushBack(node);
    return Used.Head;
}

// 8293f2e8
Stream::~Stream()
{
    if (Input)
        Abort();
}

// 8293f390
s32 Stream::Create(Engine&, const Stage& stage, u32 inputPackets, const u32 (&outputPackets)[MaxOutputs], std::unique_ptr<Stream>& stream)
{
    stream = stage.Create();
    if (!stream)
        return ErrorNoMemory;
    stream->Kind = &stage;
    s32 result = PacketQueue::Create(inputPackets, stream->Input);
    for (u32 i = 0; i < MaxOutputs && result >= 0; i++)
        if (outputPackets[i])
            result = PacketQueue::Create(outputPackets[i], stream->Outputs[i]);
    if (result >= 0)
        result = stream->Start();
    if (result < 0)
        stream.reset();
    return result;
}

// 8293f068
s32 Stream::SubmitInput(Packet& packet) { return Input->Submit(packet); }
s32 Stream::SubmitOutput(u32 output, Packet& packet) { return Outputs[output]->Submit(packet); }

// 8293f1b8
void Stream::Abort()
{
    const auto abortAll = [](PacketQueue* queue) {
        PacketNode* node = queue ? queue->First() : nullptr;
        while (node) {
            node->Item->Status = PacketAborted;
            node = queue->Complete(node);
        }
    };
    abortAll(Input.get());
    for (const std::unique_ptr<PacketQueue>& output : Outputs)
        abortAll(output.get());
}

static Packet* AbortFirst(PacketQueue* queue)
{
    PacketNode* node = queue ? queue->First() : nullptr;
    if (!node)
        return nullptr;
    Packet* packet = node->Item;
    packet->Status = PacketAborted;
    queue->Complete(node);
    return packet;
}

Packet* Stream::AbortInput() { return AbortFirst(Input.get()); }
Packet* Stream::AbortOutput(u32 output) { return AbortFirst(Outputs[output].get()); }

PacketNode* Stream::DropInput(PacketNode* node)
{
    node->Item->MarkRead();
    return Input->Complete(node);
}

// 8293f090
s32 Stream::Process(u32 queued, u32 allowed)
{
    const bool running = IsRunning();
    if (allowed != NoLimit) {
        PacketNode* node = Input->First();
        for (u32 surplus = queued - allowed; surplus && node; surplus--)
            node = DropInput(node);
    }
    if (running)
        return Run(allowed);
    PacketNode* node = Input->First();
    for (; allowed && node; allowed--)
        node = DropInput(node);
    return Ok;
}

Stream::Targets Stream::GetTargets() const
{
    Targets targets{};
    for (u32 i = 0; i < MaxOutputs; i++) {
        targets.Nodes[i] = Outputs[i] && bOutputRunning[i] ? Outputs[i]->First() : nullptr;
        targets.Count += targets.Nodes[i] != nullptr;
    }
    return targets;
}

void Stream::Write(Targets& targets, const void* data, u32 size, bool clamp)
{
    for (u32 i = 0; i < MaxOutputs; i++) {
        PacketNode* node = targets.Nodes[i];
        if (!node)
            continue;
        Packet& packet = *node->Item;
        const u32 count = clamp ? std::min(size, packet.Size - packet.Used) : size;
        std::memcpy(packet.Data + packet.Used, data, count);
        if (packet.Advance(count)) {
            targets.Nodes[i] = Outputs[i]->Complete(node);
            targets.Count -= targets.Nodes[i] == nullptr;
        }
    }
}

PacketNode* Stream::Read(PacketNode* node, u32 size) { return node->Item->Advance(size) ? Input->Complete(node) : node; }

namespace
{
// hands packets on as they are
class PassStream final : public Stream {
    // 82943d58
    s32 Run(u32 packets) override
    {
        Targets targets = GetTargets();
        PacketNode* input = Input->First();
        if (!input || !targets.Count)
            return ResultFalse;
        for (; packets && input && targets.Count; packets--) {
            const Packet& source = *input->Item;
            u32 size = source.Size - source.Used;
            for (const PacketNode* node : targets.Nodes)
                if (node)
                    size = std::min(size, node->Item->Size - node->Item->Used);
            Write(targets, source.Data + source.Used, size, false);
            input = Read(input, size);
        }
        return Ok;
    }
};
}  // namespace

const Stage PassStage = {[]() -> std::unique_ptr<Stream> { return std::make_unique<PassStream>(); }, Stage::Pass, 1, 0x20, 0x20};
}  // namespace XeVoice
