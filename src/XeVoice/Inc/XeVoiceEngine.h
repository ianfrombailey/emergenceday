// the console's voice library: the microphones of the players here and the voices of the players elsewhere.
#pragma once

#include "Decomp.h"
#include "XeAudioXdk.h"

namespace XeVoice
{
using PlayerId = u64; // 0 is nobody

class ChatStream;
class Engine;
struct LocalTalker;
struct RemoteTalker;

// a kind of voice data. the call makes its stream for a talker, one of the two talkers is null.
using Mode = s32 (*)(Engine& engine, LocalTalker* local, RemoteTalker* remote, ChatStream*& stream);
s32 ChatMode(Engine& engine, LocalTalker* local, RemoteTalker* remote, ChatStream*& stream); // 8293e4c0

struct EffectChain {
    u8 Count;
    const Xdk::XAudioEffect* const* Effects;
};

struct EngineSettings { // 0x30 bytes
    static constexpr u32 MaxLocal = 4, MaxRemote = 34;

    u32 MaxRemoteTalkers;
    u32 MaxLocalTalkers;
    const Mode* LocalModes;
    u32 NumLocalModes;
    const Mode* RemoteModes;
    u32 NumRemoteModes;
    bool bCustomDetection;  // 0x18, the callback alone says who talks
    bool bIgnorePrivileges; // 0x1c
    void (*OnMicrophoneData)(u32 user, void* samples, u32 size, bool& talking); // 0x20
    const EffectChain* FirstRemoteEffects;  // 0x24, of a remote talker's own voice
    const EffectChain* SecondRemoteEffects; // 0x28, of the voice behind it
    const EffectChain* MixEffects;          // 0x2c
};

enum class LockOperation : u32 { Lock, TryLock, Unlock };

class IEngine {
public:
    virtual ~IEngine() = default;
    virtual u32 AddRef() = 0;                                                              // 0x00
    virtual u32 Release() = 0;                                                             // 0x04
    virtual s32 Lock(LockOperation operation) = 0;                                         // 0x08
    virtual s32 StartLocalProcessingModes(u32 user, const Mode* modes, u32 count) = 0;     // 0x0c
    virtual s32 StopLocalProcessingModes(u32 user, const Mode* modes, u32 count) = 0;      // 0x10
    virtual s32 StartRemoteProcessingModes(PlayerId player, const Mode* modes, u32 count) = 0; // 0x14
    virtual s32 StopRemoteProcessingModes(PlayerId player, const Mode* modes, u32 count) = 0;  // 0x18
    virtual s32 SetMaxDecodePackets(u32 count) = 0;                                        // 0x1c
    virtual s32 RegisterLocalTalker(u32 user) = 0;                                         // 0x20
    virtual s32 UnregisterLocalTalker(u32 user) = 0;                                       // 0x24
    virtual s32 RegisterRemoteTalker(PlayerId player, const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output) = 0; // 0x28
    virtual s32 UnregisterRemoteTalker(PlayerId player) = 0;                               // 0x2c
    virtual s32 GetRemoteTalkers(u32& count, PlayerId* players) = 0;                       // 0x30
    virtual bool IsHeadsetPresent(u32 user) = 0;                                           // 0x34
    virtual bool IsLocalTalking(u32 user) = 0;                                             // 0x38
    virtual bool IsRemoteTalking(PlayerId player) = 0;                                     // 0x3c
    virtual s32 SetOutputVoice(PlayerId player, Xdk::XAudioVoice* output) = 0;             // 0x40
    virtual s32 SetEffectParameter(PlayerId player, bool second, u8 effect, u8 id, Xdk::XAudioParameterType type, const void* value) = 0; // 0x44
    // a bit for each player here who said something
    virtual u32 GetDataReadyFlags() = 0;                                                   // 0x48
    virtual s32 GetLocalChatData(u32 user, u8* data, u32* size, u32* packets) = 0;         // 0x4c
    virtual s32 SetPlaybackPriority(PlayerId player, u32 user, s32 priority) = 0;          // 0x50
    virtual s32 SubmitIncomingChatData(PlayerId player, const u8* data, u32* size) = 0;    // 0x54
};

// below 0 when it failed. the thread is the one that does the engine's work.
s32 CreateEngine(const EngineSettings& settings, void** thread, IEngine*& engine); // 8293e8a0

// starts the console's sound with the effects of this library added to the game's own.
struct AudioStartup {
    u8 MaxVoices, MaxStages;
    const struct EffectTable* Effects;
    void* Reserved;
};
struct EffectTable {
    u8 Count;
    const Xdk::XAudioEffectRegistration* Effects;
};
using AudioInitializer = s32 (*)(const void* chain, const void* end, const AudioStartup& startup, void* engine);
s32 InitializeAudio(const AudioInitializer* chain, const AudioInitializer* end, const AudioStartup& startup, void* engine); // 8293e718
}  // namespace XeVoice
