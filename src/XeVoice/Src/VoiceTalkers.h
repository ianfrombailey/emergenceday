// the players here with their headsets and the players elsewhere with their voices.
#pragma once

#include <atomic>
#include <memory>
#include <mutex>

#include "VoiceAdpcm.h"
#include "VoiceChatStream.h"
#include "VoiceMicrophone.h"
#include "VoiceResampler.h"
#include "XeVoiceEngine.h"
#include "XeVoiceXdk.h"

namespace XeVoice
{
enum class EVoiceAccess : u8 { Nobody, Friends, Everybody };

// the streams of a talker, made from the list of its modes
struct TalkerStreams {
    static constexpr u32 MaxModes = 2;

    s32 Create(Engine& engine, LocalTalker* local, RemoteTalker* remote, const Mode* modes, u32 count);
    ChatStream* Find(Mode mode) const; // 82942bb8, 82944090
    s32 StartModes(const Mode* modes, u32 count) const;
    s32 StopModes(const Mode* modes, u32 count) const;
    void CountQueued(u32 (&queued)[Stage::NumKinds]) const;

    std::unique_ptr<ChatStream> Chats[MaxModes];
    u32 NumChats = 0;
    std::unique_ptr<Stream> Streams[MaxModes];
    u32 NumStreams = 0;
};

struct LocalTalker { // 0x1d0 bytes
    static constexpr u32 NoUser = 4;

    static s32 Create(Engine& engine, const Mode* modes, u32 count, std::unique_ptr<LocalTalker>& talker);
    explicit LocalTalker(Engine& engine) : Owner(engine) {}
    ~LocalTalker();

    s32 Open(u32 user);
    void Close();
    s32 Process();
    // takes the sound that goes to the headset, called by the mixer. gives the bytes that found room.
    u32 PlayToHeadset(const u8* data, u32 size);

    u32 User = NoUser;                      // 0x00
    std::unique_ptr<Microphone> Input;      // 0x04
    void* Headset = nullptr;                // 0x08
    TalkerStreams Modes;                    // 0x0c
    PacketFormat CaptureFormat = PacketFormat::Adpcm; // 0x8c
    float Volume;                           // 0xb8
    bool bHeadsetPresent = false;           // 0xc0
    // 0xc4, as the user's profile has it
    bool bMuted = false;
    bool bUseSpeakers = false;
    bool bUseHeadset = true;
    u8 VolumePercent = 100;
    EVoiceAccess Access = EVoiceAccess::Everybody;
    Resampler Filter;                       // 0xc8

private:
    enum EState : u32 { Stopped, Idle, InUse, StopAsked };

    static constexpr u32 NumPackets = 5;
    static constexpr u32 PacketSize = 0x100;

    bool HasDefaults() const { return !bMuted && !bUseSpeakers && bUseHeadset && VolumePercent == 100 && Access == EVoiceAccess::Everybody; }
    void SetDefaults();
    void UpdateProfile();
    bool TakeSettings();
    EVoiceAccess ReadAccess() const;
    void SendToHeadset();

    Engine& Owner;                          // 0x90
    PacketPool Pool;                        // 0x30
    PacketNode Nodes[NumPackets];
    PacketList Filling;                     // 0x34
    PacketList Full;                        // 0x3c
    std::mutex ListLock;                    // 0x44, for the two lists above
    std::atomic<u32> State{Stopped};        // 0x48
    PacketList Playing;                     // 0x4c
    AdpcmState Adpcm;                       // 0x54
    Kernel::Overlapped ProfileRequest = {}; // 0x94
    std::unique_ptr<u8[]> ProfileBuffer;    // 0xb0
    u32 ProfileSize = 0;                    // 0xb4
    bool bReadingProfile = false;           // 0xbc
};

struct RemoteTalker { // 0x58 bytes
    // the ids the library gives to its own talkers end in a number
    static constexpr PlayerId OwnIds = 0xfbdf00ddeadbeef0;
    static constexpr u32 QuietPriority = 0x10000; // from here on a player here does not hear the voice
    static bool IsOwn(PlayerId player) { return (player & OwnIds) == OwnIds; }

    static s32 Create(Engine& engine, const Mode* modes, u32 count, const EffectChain* first, const EffectChain* second, std::unique_ptr<RemoteTalker>& talker);
    explicit RemoteTalker(Engine& engine) : Owner(engine) {}
    ~RemoteTalker();

    s32 Register(PlayerId player, const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output, u8 localMask);
    void Unregister();
    void Process();
    void UpdateVolumes();
    s32 SetOutput(Xdk::XAudioVoice* output); // 1 when it is the one already
    s32 SetEffectParameter(bool second, u8 effect, u8 id, Xdk::XAudioParameterType type, const void* value);
    s32 SubmitData(const u8* data, u32* size);
    void SetPriority(u32 user, u32 priority);
    bool IsTalking();
    u32 GetHighestPriority() const; // the lowest number

    PlayerId Player = 0;                    // 0x00
    TalkerStreams Modes;                    // 0x0c
    Xdk::XAudioVoice* Voice = nullptr;      // 0x48

private:
    static constexpr s32 HoldTime = 200; // milliseconds

    s32 CreateVoices(const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output);
    bool IsQuiet(u32 user) const { return Priorities[user] >= QuietPriority; }

    Engine& Owner;                          // 0x08
    u32 Priorities[EngineSettings::MaxLocal] = {}; // 0x24
    bool bTalking = false;                  // 0x34
    s32 Hold = 0;                           // 0x38
    u32 LastCheck = 0;                      // 0x3c
    u8 LocalMask = 0;                       // 0x40
    bool bFriendsOnly = true;               // 0x44
    Xdk::XAudioVoice* OutsideVoice = nullptr; // 0x4c
    Xdk::XAudioVoice* SecondVoice = nullptr;  // 0x50
};
}  // namespace XeVoice
