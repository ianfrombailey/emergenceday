#include "VoiceChatStream.h"

#include <cstring>
#include <new>

#include "VoiceEngine.h"
#include "VoiceMicrophone.h"
#include "VoiceTalkers.h"

namespace XeVoice
{
// 8293e4c0
s32 ChatMode(Engine& engine, LocalTalker* local, RemoteTalker* remote, ChatStream*& stream)
{
    return ChatStream::Create(engine, local, remote, stream);
}

// 8293e3e8
s32 ChatStream::Create(Engine& engine, LocalTalker* local, RemoteTalker* remote, ChatStream*& stream)
{
    stream = new (std::nothrow) ChatStream;
    if (stream) {
        stream->Owner = &engine;
        stream->Local = local;
        stream->Remote = remote;
        stream->bPlayback = remote != nullptr;
        if (remote && remote->Voice)
            stream->SetOutput(remote->Voice);
        stream->Nodes.reset(new (std::nothrow) PacketNode[NumPackets]);
        if (stream->Nodes)
            return Ok;
    }
    delete stream;
    stream = nullptr;
    return ErrorNoMemory;
}

// 8293dfc8
ChatStream::~ChatStream()
{
    if (Voice)
        Xdk::XAudioReleaseVoice(Voice);
}

// 8293d9b8
ChatStream::Format ChatStream::GetFormat() const { return {bPlayback ? &DecodeStage : &EncodeStage, NumPackets}; }

// 8293def8
s32 ChatStream::Attach(Engine&, Stream& stream, u32 output)
{
    Source = &stream;
    Output = output;
    const u32 header = bPlayback ? 0 : ChatHeader::Size;
    const s32 result = Pool.Create(stream.Kind->OutputSize + header, NumPackets, header);
    if (result < 0)
        return result;
    for (u32 i = 0; i < NumPackets; i++) {
        Nodes[i].Item = &Pool.Packets[i];
        SubmitEmpty(&Nodes[i]);
    }
    return bPlayback ? JitterBuffer::Create(stream, Jitter) : result;
}

// 8293da00
void ChatStream::SubmitEmpty(PacketNode* node)
{
    Packet& packet = *node->Item;
    std::memset(packet.Data, 0, packet.Used);
    if (Source->SubmitOutput(Output, packet) < 0)
        packet.MarkRead();
    Filling.PushBack(node);
}

// 8293e378, 8293e8b0
s32 ChatStream::Start()
{
    if (!bRunning && bPlayback)
        Jitter->Reset();
    Source->bOutputRunning[Output] = true;
    bRunning = true;
    return Ok;
}

// 8293de60, 8293e8d8
s32 ChatStream::Stop()
{
    bRunning = false;
    Source->bOutputRunning[Output] = false;
    if (!bPlayback)
        for (PacketNode* node = Ready.Head; node; node = node->Next)
            node->Item->MarkRead();
    if (bPlayback && Voice) {
        bPaused = true;
        Xdk::XAudioStopVoice(Voice);
    }
    return Ok;
}

// 8293de48
s32 ChatStream::Update() { return bPlayback ? UpdatePlayback() : UpdateRecording(); }

// 8293daa0
s32 ChatStream::UpdateRecording()
{
    while (Ready.Head && !Ready.Head->Item->IsPending())
        SubmitEmpty(Ready.PopFront());

    while (Filling.Head && !Filling.Head->Item->IsPending()) {
        PacketNode* node = Filling.PopFront();
        Packet& packet = *node->Item;
        if (packet.Status != PacketDone) {
            SubmitEmpty(node);
            continue;
        }
        Sequence = Local->Input->Sequence;
        if (Number > 0x1000)
            Number = 0;
        const ChatHeader header = {Sequence, static_cast<u16>(Number & 0x7ff), Local->Access == EVoiceAccess::Friends};
        header.Store(packet.Data - ChatHeader::Size);
        Number++;
        packet.Status = PacketPending;
        packet.Used = 0;
        Ready.PushBack(node);
        Owner->DataReady |= 1u << (Local->User & 0x3f);
    }
    return Ok;
}

// 8293d9e8
void ChatStream::OnPacketPlayed(const Xdk::XAudioPacketCallback& callback)
{
    reinterpret_cast<PacketNode*>(callback.PacketContext)->Item->Status = PacketDone;
}

// 8293dc58
s32 ChatStream::UpdatePlayback()
{
    const bool wasPaused = bPaused;
    s32 result = Ok;
    Jitter->Service();
    if ((!Filling.Head || Filling.Head->Item->IsPending()) && !bPaused) {
        bPaused = true;
        Xdk::XAudioDiscontinuity(Voice);
    }
    for (u32 count = 0; Filling.Head && count < NumPackets; count++) {
        PacketNode* node = Filling.Head;
        Packet& packet = *node->Item;
        if (packet.IsPending() || Ready.Count() >= NumPackets)
            break;
        packet.Status = PacketPending;
        Xdk::XAudioPacket sound = {};
        sound.Data = packet.Data;
        sound.Size = packet.Size;
        sound.Context = reinterpret_cast<uintptr_t>(node);
        result = Xdk::XAudioSubmitPacket(Voice, sound);
        if (result < 0) {
            packet.Status = PacketDone;
            break;
        }
        Ready.PushBack(Filling.PopFront());
    }
    if (bPaused && wasPaused && Ready.Count() > 1) {
        Xdk::XAudioStartVoice(Voice);
        bPaused = false;
    }
    while (Ready.Head && !Ready.Head->Item->IsPending())
        SubmitEmpty(Ready.PopFront());
    return result;
}

// 8293e060
s32 ChatStream::Read(u8* data, u32* size, u32* packets)
{
    s32 result = ErrorPendingData;
    u32 total = 0;
    if (packets)
        *packets = 0;
    PacketNode* node = Ready.Head;
    for (; node; node = node->Next) {
        Packet& packet = *node->Item;
        if (packet.Status == PacketDone)
            continue;
        const u32 left = packet.Size - packet.Used;
        const u32 needed = left + ChatHeader::Size;
        if (needed > *size - total) {
            if (!total) {
                result = ErrorNoMemory;
                total = needed;
            }
            break;
        }
        std::memcpy(data + total, packet.Data + packet.Used - ChatHeader::Size, needed);
        total += needed;
        result = Ok;
        if (packets)
            ++*packets;
        if (packet.Advance(left))
            packet.Status = PacketDone;
    }
    if (!node)
        Owner->DataReady &= ~(1u << (Local->User & 0x3f));
    *size = total;
    return result;
}

// 8293e190
s32 ChatStream::SetOutput(Xdk::XAudioVoice* voice)
{
    if (!bPlayback)
        return ErrorNotImplemented;
    const Xdk::XAudioChannelMapEntry entry = {0, 0, 1.f};
    const Xdk::XAudioVoiceOutput output = {voice, 1, &entry};
    s32 result = Ok;
    if (!Voice) {
        Xdk::XAudioSourceVoiceInit init = {};
        init.Format.SampleType = Xdk::XAudioSampleTypePcm16;
        init.Format.StreamCount = 1;
        init.Format.Streams[0] = {SampleRate, 1};
        init.MaxOutputCount = 1;
        init.MaxChannelMapEntries = 1;
        init.MaxPacketCount = NumPackets;
        init.OutputCount = 1;
        init.Outputs = &output;
        init.OnPacketDone = OnPacketPlayed;
        init.Context = this;
        result = Xdk::XAudioCreateSourceVoice(init, Voice);
    } else if (voice) {
        result = Xdk::XAudioSetVoiceOutputs(Voice, &output, 1);
    }
    bPaused = true;
    return result;
}

// 8293e2d8
s32 ChatStream::SubmitData(const u8* data, u32* size)
{
    if (!bPlayback)
        return ErrorNotImplemented;
    const u32 packetSize = Source->Kind->InputSize + ChatHeader::Size;
    u32 count = *size / packetSize;
    *size = 0;
    s32 result = Ok;
    for (; count; count--) {
        result = Jitter->Insert(data, packetSize);
        if (result != Ok)
            return result;
        data += packetSize;
        *size += packetSize;
    }
    return result;
}

// 8293e900
bool ChatStream::IsTalking() const { return bRunning && Source && Source->CountQueued() != 0; }
}  // namespace XeVoice
