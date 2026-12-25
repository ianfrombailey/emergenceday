#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

#include "PortCondition.h"
#include "PortLock.h"
#include "VoiceTalkers.h"
#include "XeVoiceEngine.h"

namespace XeVoice
{
class Engine final : public IEngine { // 0x8c0 bytes, vtable 82bd2870
public:
    static constexpr u32 MaxLocal = EngineSettings::MaxLocal;
    static constexpr u32 MaxRemote = EngineSettings::MaxRemote;

    static s32 Create(const EngineSettings& settings, void** thread, IEngine*& engine, bool ownThread);

    u32 AddRef() override;
    u32 Release() override;
    s32 Lock(LockOperation operation) override;
    s32 StartLocalProcessingModes(u32 user, const Mode* modes, u32 count) override;
    s32 StopLocalProcessingModes(u32 user, const Mode* modes, u32 count) override;
    s32 StartRemoteProcessingModes(PlayerId player, const Mode* modes, u32 count) override;
    s32 StopRemoteProcessingModes(PlayerId player, const Mode* modes, u32 count) override;
    s32 SetMaxDecodePackets(u32 count) override;
    s32 RegisterLocalTalker(u32 user) override;
    s32 UnregisterLocalTalker(u32 user) override;
    s32 RegisterRemoteTalker(PlayerId player, const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output) override;
    s32 UnregisterRemoteTalker(PlayerId player) override;
    s32 GetRemoteTalkers(u32& count, PlayerId* players) override;
    bool IsHeadsetPresent(u32 user) override;
    bool IsLocalTalking(u32 user) override;
    bool IsRemoteTalking(PlayerId player) override;
    s32 SetOutputVoice(PlayerId player, Xdk::XAudioVoice* output) override;
    s32 SetEffectParameter(PlayerId player, bool second, u8 effect, u8 id, Xdk::XAudioParameterType type, const void* value) override;
    u32 GetDataReadyFlags() override { return DataReady; } // 82941030
    s32 GetLocalChatData(u32 user, u8* data, u32* size, u32* packets) override;
    s32 SetPlaybackPriority(PlayerId player, u32 user, s32 priority) override;
    s32 SubmitIncomingChatData(PlayerId player, const u8* data, u32* size) override;

    void SetTalkerVolume(const LocalTalker& talker);
    // the mix of the voices for one player here, 256 samples of 48 khz
    void GetWork(const RemoteTalker& talker, const Stage& stage, u32& queued, u32& allowed) const;

    EngineSettings Settings;                             // 0x08
    Xdk::XAudioVoice* Mix = nullptr;                     // 0x38
    std::unique_ptr<LocalTalker> Locals[MaxLocal];       // 0x458, by user
    std::unique_ptr<RemoteTalker> Remotes[MaxRemote];    // 0x468
    std::atomic<u32> DataReady{0};                       // 0x4f4
    bool bRemotesChanged = false;                        // 0x51c
    bool bLocalsChanged = true;                          // 0x524
    s32 LocalAllowed[MaxLocal][Stage::NumKinds] = {};    // 0x530, packets a stream may work on now
    u32 LocalQueued[MaxLocal][Stage::NumKinds] = {};     // 0x560
    s32 RemoteAllowed[MaxRemote][Stage::NumKinds] = {};  // 0x590
    u32 RemoteQueued[MaxRemote][Stage::NumKinds] = {};   // 0x728

private:
    using FScopedLock = std::lock_guard<port::RecursiveLock>;

    static constexpr u32 SilenceSize = 0x400;

    Engine() = default;
    ~Engine() override;
    s32 CreateVoices();
    void RunThread();
    bool Tick();
    u32 ShareWork();
    u32 ShareAmong(bool locals, Stage::EKind kind, u32 packets);
    void SortRemotes();
    RemoteTalker* FindRemote(PlayerId player) const;

    std::atomic<u32> References{1};                      // 0x04
    Xdk::XAudioVoice* SilentVoice = nullptr;             // 0x40, keeps the mix running
    u8 Silence[SilenceSize] = {};                        // 0x44
    std::atomic<bool> bSilencePlaying{false};            // 0x444
    std::unique_ptr<LocalTalker> FreeLocals[MaxLocal];   // 0x448
    std::thread Thread;                                  // 0x4f0
    port::RecursiveLock Mutex;                          // 0x4f8
    std::mutex StartMutex;                               // 0x518
    port::Condition Started;
    bool bStarted = false;
    std::atomic<bool> bQuit{false};                      // 0x514
    void* Notices = nullptr;                             // 0x520
    u32 Turn = 0;                                        // 0x528
    std::atomic<u32> MaxDecodes{0};                      // 0x52c
};
}  // namespace XeVoice
