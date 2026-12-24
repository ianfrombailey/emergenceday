// the voice data of one talker: what a microphone recorded for the network, or what the network brought for the speakers.
#pragma once

#include "VoiceJitterBuffer.h"
#include "VoicePackets.h"
#include "XeAudioXdk.h"
#include "XeVoiceEngine.h"

namespace XeVoice
{
class ChatStream { // 0x48 bytes, vtable 82bb537c
public:
    struct Format {
        const Stage* Kind;
        u32 NumPackets;
    };

    static s32 Create(Engine& engine, LocalTalker* local, RemoteTalker* remote, ChatStream*& stream);
    ~ChatStream();

    s32 Attach(Engine& engine, Stream& stream, u32 output); // 0x00
    s32 Start();                                            // 0x08
    s32 Stop();                                             // 0x0c
    s32 Update();                                           // 0x10
    Format GetFormat() const;                               // 0x14
    Mode GetMode() const { return ChatMode; }               // 0x18, 8293e4d8
    s32 Read(u8* data, u32* size, u32* packets);            // 0x1c
    s32 SetOutput(Xdk::XAudioVoice* voice);                 // 0x20
    bool IsTalking() const;                                 // 0x24

    s32 SubmitData(const u8* data, u32* size);

private:
    static constexpr u32 NumPackets = 10;
    static constexpr u32 SampleRate = 16000;

    static void OnPacketPlayed(const Xdk::XAudioPacketCallback& callback);
    void SubmitEmpty(PacketNode* node);
    s32 UpdateRecording();
    s32 UpdatePlayback();

    LocalTalker* Local = nullptr;           // 0x04
    RemoteTalker* Remote = nullptr;         // 0x04
    Stream* Source = nullptr;               // 0x08
    u32 Output = 0;                         // 0x0c
    PacketPool Pool;                        // 0x10
    bool bRunning = false;                  // 0x18
    Engine* Owner = nullptr;                // 0x20
    bool bPlayback = false;                 // 0x24
    std::unique_ptr<PacketNode[]> Nodes;    // 0x28
    PacketList Filling;                     // 0x2c, the stream writes to them
    PacketList Ready;                       // 0x34, being played, or waiting to be read
    Xdk::XAudioVoice* Voice = nullptr;      // 0x3c
    u8 Sequence = 0xff;                     // 0x3c
    u16 Number = 0;                         // 0x3e
    bool bPaused = false;                   // 0x40
    std::unique_ptr<JitterBuffer> Jitter;   // 0x44
};
}  // namespace XeVoice
