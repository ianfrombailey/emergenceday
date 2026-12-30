#include "VoiceEngine.h"

#include <algorithm>
#include <chrono>
#include <iterator>
#include <new>
#include <utility>

#include "PortLock.h"
#include "VoiceEffects.h"
#include "XeVoiceXdk.h"

namespace XeVoice
{
namespace
{
// the notices after which the profiles are read again
constexpr u32 NoticeSigninChanged = 0xa;
constexpr u32 NoticeProfileChanged = 0xe;
constexpr u32 NoticeFriendAdded = 0x4000002;
constexpr u32 NoticeFriendRemoved = 0x4000003;

constexpr u32 MaxLocalWork = 2; // packets to encode in a turn
}  // namespace

// 8293e8a0, 8293e820
s32 CreateEngine(const EngineSettings& settings, void** thread, IEngine*& engine)
{
    return Engine::Create(settings, thread, engine, true);
}

// 82941fc0. without a thread of its own the engine does nothing until somebody ticks it.
s32 Engine::Create(const EngineSettings& settings, void** thread, IEngine*& result, bool ownThread)
{
    result = nullptr;
    Engine* engine = new (std::nothrow) Engine;
    if (!engine)
        return ErrorNoMemory;
    engine->Settings = settings;
    s32 status = engine->CreateVoices();
    for (u32 i = 0; i < settings.MaxLocalTalkers && status >= 0; i++)
        status = LocalTalker::Create(*engine, settings.LocalModes, settings.NumLocalModes, engine->FreeLocals[i]);
    for (u32 i = 0; i < settings.MaxRemoteTalkers && status >= 0; i++)
        status = RemoteTalker::Create(
            *engine, settings.RemoteModes, settings.NumRemoteModes, settings.FirstRemoteEffects, settings.SecondRemoteEffects, engine->Remotes[i]);
    if (status >= 0) {
        engine->Notices = Kernel::NotifyCreateListener();
        if (!engine->Notices)
            status = ErrorFail;
    }
    if (status >= 0 && ownThread) {
        engine->Thread = std::thread(&Engine::RunThread, engine);
        std::unique_lock<std::mutex> lock(engine->StartMutex);
        engine->Started.wait(lock, [engine] { return engine->bStarted; });
        if (thread)
            *thread = reinterpret_cast<void*>(engine->Thread.native_handle());
    }
    if (status < 0)
        engine->Release();
    else
        result = engine;
    return status;
}

// 82941580
Engine::~Engine()
{
    if (Thread.joinable()) {
        bQuit = true;
        Thread.join();
    }
    if (Notices)
        Kernel::NotifyCloseListener(Notices);
    if (SilentVoice)
        Xdk::XAudioReleaseVoice(SilentVoice);
    if (Mix)
        Xdk::XAudioReleaseVoice(Mix);
}

// 82940cb0
u32 Engine::AddRef() { return ++References; }

// 829416f0
u32 Engine::Release()
{
    const u32 left = --References;
    if (!left)
        delete this;
    return left;
}

// 82940868
s32 Engine::CreateVoices()
{
    // the effect of this library comes behind the ones of the game
    constexpr u32 MaxEffects = 5;
    const Xdk::XAudioEffect tap = {MixTapEffect::Id, this};
    const Xdk::XAudioEffect* effects[MaxEffects] = {};
    u8 numEffects = 0;
    if (Settings.MixEffects)
        for (; numEffects < Settings.MixEffects->Count && numEffects + 1u < MaxEffects; numEffects++)
            effects[numEffects] = Settings.MixEffects->Effects[numEffects];
    effects[numEffects++] = &tap;

    constexpr u8 CenterSpeaker = 2;
    Xdk::XAudioChannelMapEntry entries[MaxLocal];
    for (u8 i = 0; i < MaxLocal; i++)
        entries[i] = {i, CenterSpeaker, 0.f};
    Xdk::XAudioVoiceOutput output = {nullptr, MaxLocal, entries};
    Xdk::XAudioSubmixVoiceInit mix = {};
    mix.InputChannelCount = MaxLocal;
    mix.SampleRate = 48000;
    mix.MaxOutputCount = 1;
    mix.MaxChannelMapEntries = MaxLocal;
    mix.ProcessingStage = 2;
    mix.EffectCount = numEffects;
    mix.Effects = effects;
    mix.OutputCount = 1;
    mix.Outputs = &output;
    mix.Context = this;
    const s32 result = Xdk::XAudioCreateSubmixVoice(mix, Mix);
    if (result < 0)
        return result;

    for (u8 i = 0; i < MaxLocal; i++)
        entries[i] = {i, i, 1.f};
    output.Voice = Mix;
    Xdk::XAudioSourceVoiceInit silence = {};
    silence.Format.SampleType = Xdk::XAudioSampleTypePcm8;
    silence.Format.StreamCount = 1;
    silence.Format.Streams[0] = {48000, MaxLocal};
    silence.MaxOutputCount = 1;
    silence.MaxChannelMapEntries = MaxLocal;
    silence.MaxPacketCount = 1;
    silence.MaxLoopCount = 1;
    silence.OutputCount = 1;
    silence.Outputs = &output;
    // 82940858
    silence.OnPacketDone = [](const Xdk::XAudioPacketCallback& callback) { static_cast<Engine*>(callback.VoiceContext)->bSilencePlaying = false; };
    silence.Context = this;
    return Xdk::XAudioCreateSourceVoice(silence, SilentVoice);
}

// 82941df0
void Engine::RunThread()
{
    {
        std::lock_guard<std::mutex> lock(StartMutex);
        bStarted = true;
    }
    Started.notify_all();
    constexpr std::chrono::milliseconds Period(10);
    auto next = port::Clock::now() + Period;
    while (!bQuit) {
        std::this_thread::sleep_for(next - port::Clock::now());
        next = std::max(next + Period, port::Clock::now());
        Tick();
    }
}

// 82941748
bool Engine::Tick()
{
    FScopedLock lock(Mutex);
    if (bQuit)
        return true;
    u32 notice = 0;
    if (Kernel::NotifyGetNext(Notices, notice))
        bLocalsChanged |= notice == NoticeSigninChanged || notice == NoticeProfileChanged || notice == NoticeFriendAdded || notice == NoticeFriendRemoved;
    if (!bSilencePlaying) {
        Xdk::XAudioPacket packet = {};
        packet.Data = Silence;
        packet.Size = SilenceSize;
        packet.LoopCount = Xdk::XAudioLoopForever;
        packet.Loops[0].End = SilenceSize;
        Xdk::XAudioSubmitPacket(SilentVoice, packet);
        Xdk::XAudioStartVoice(SilentVoice);
        bSilencePlaying = true;
    }
    const u32 work = ShareWork();
    for (const std::unique_ptr<LocalTalker>& local : Locals)
        if (local)
            local->Process();
    for (const std::unique_ptr<RemoteTalker>& remote : Remotes)
        if (remote && remote->Player)
            remote->Process();
    bLocalsChanged = false;
    return !work;
}

// the first part of 82941110: the voices somebody here wants to hear most come first
void Engine::SortRemotes()
{
    const auto priorityOf = [](const RemoteTalker& talker) { return talker.Player ? talker.GetHighestPriority() : ~0u; };
    for (u32 i = 0; i < Settings.MaxRemoteTalkers; i++) {
        u32 best = i;
        for (u32 j = i + 1; j < Settings.MaxRemoteTalkers; j++)
            if (Remotes[j]->Player && Remotes[j]->GetHighestPriority() < priorityOf(*Remotes[best]))
                best = j;
        std::swap(Remotes[i], Remotes[best]);
    }
}

// 82941110
u32 Engine::ShareWork()
{
    for (u32 i = 0; i < MaxLocal; i++) {
        if (Locals[i])
            Locals[i]->Modes.CountQueued(LocalQueued[i]);
        else
            std::fill(std::begin(LocalQueued[i]), std::end(LocalQueued[i]), 0u);
    }
    if (bRemotesChanged)
        SortRemotes();
    for (u32 i = 0; i < MaxRemote; i++) {
        if (Remotes[i] && Remotes[i]->Player)
            Remotes[i]->Modes.CountQueued(RemoteQueued[i]);
        else
            std::fill(std::begin(RemoteQueued[i]), std::end(RemoteQueued[i]), 0u);
    }
    bRemotesChanged = false;

    u32 most = 0;
    u32 passed = 0;
    for (u32 i = 0; i < MaxLocal; i++) {
        LocalAllowed[i][Stage::Pass] = static_cast<s32>(LocalQueued[i][Stage::Pass]);
        passed += LocalQueued[i][Stage::Pass];
    }
    most = std::max(passed, ShareAmong(true, Stage::Encode, MaxLocalWork));

    u32 unset = 0;
    MaxDecodes.compare_exchange_strong(unset, 2);
    for (u32 i = 0; i < MaxRemote; i++)
        RemoteQueued[i][Stage::Decode] = std::min(RemoteQueued[i][Stage::Decode], 1u);
    const u32 decodes = ShareAmong(false, Stage::Decode, MaxDecodes);
    // what was not allowed is not dropped
    for (u32 i = 0; i < MaxRemote; i++)
        RemoteQueued[i][Stage::Decode] = static_cast<u32>(RemoteAllowed[i][Stage::Decode]);
    most = std::max(most, decodes);
    if (most)
        Turn++;
    return most;
}

// 82940b20: a talker that had its turn last time pays for it before it gets the next one
u32 Engine::ShareAmong(bool locals, Stage::EKind kind, u32 packets)
{
    s32(*allowed)[Stage::NumKinds] = locals ? LocalAllowed : RemoteAllowed;
    const u32(*queued)[Stage::NumKinds] = locals ? LocalQueued : RemoteQueued;
    const u32 count = locals ? MaxLocal : MaxRemote;
    u32 first = 0;
    if (locals) {
        u32 numWaiting = 0;
        for (u32 i = 0; i < MaxLocal; i++)
            numWaiting += Locals[i] && LocalQueued[i][kind];
        first = numWaiting ? Turn % numWaiting : Turn;
    }
    for (u32 i = 0; i < count; i++)
        allowed[i][kind] = -allowed[i][kind];
    for (bool given = true; given && packets;) {
        given = false;
        for (u32 i = 0; i < count && packets; i++) {
            const u32 index = (first + i) % count;
            s32& share = allowed[index][kind];
            if (share < static_cast<s32>(queued[index][kind])) {
                given = true;
                if (++share > 0)
                    packets--;
            }
        }
    }
    u32 total = 0;
    for (u32 i = 0; i < count; i++) {
        allowed[i][kind] = std::max(allowed[i][kind], 0);
        total += static_cast<u32>(allowed[i][kind]);
    }
    return total;
}

// 82941518
void Engine::GetWork(const RemoteTalker& talker, const Stage& stage, u32& queued, u32& allowed) const
{
    u32 index = 0;
    while (index < Settings.MaxRemoteTalkers && Remotes[index]->Player != talker.Player)
        index++;
    queued = RemoteQueued[index][stage.Kind];
    allowed = static_cast<u32>(RemoteAllowed[index][stage.Kind]);
}

// 82941420
void Engine::SetTalkerVolume(const LocalTalker& talker)
{
    if (!Mix)
        return;
    const bool silent = (!talker.bUseSpeakers && talker.bHeadsetPresent) || talker.Access == EVoiceAccess::Nobody;
    const Xdk::XAudioEntryVolume volume = {static_cast<u8>(talker.User), silent ? 0.f : talker.Volume};
    Xdk::XAudioSetOutputVolumes(Mix, &volume, 1);
}

// 829410b8
RemoteTalker* Engine::FindRemote(PlayerId player) const
{
    for (u32 i = 0; i < Settings.MaxRemoteTalkers; i++)
        if (Remotes[i]->Player == player)
            return Remotes[i].get();
    return nullptr;
}

// 82940cd8
s32 Engine::Lock(LockOperation operation)
{
    switch (operation) {
    case LockOperation::Lock: Mutex.lock(); return Ok;
    case LockOperation::TryLock: return Mutex.try_lock() ? Ok : ErrorAbort;
    case LockOperation::Unlock: Mutex.unlock(); return Ok;
    }
    return ErrorInvalidArgument;
}

// 82940d60
s32 Engine::StartLocalProcessingModes(u32 user, const Mode* modes, u32 count)
{
    FScopedLock lock(Mutex);
    return Locals[user] ? Locals[user]->Modes.StartModes(modes, count) : ErrorInvalidArgument;
}

// 82940dd0
s32 Engine::StopLocalProcessingModes(u32 user, const Mode* modes, u32 count)
{
    FScopedLock lock(Mutex);
    return Locals[user] ? Locals[user]->Modes.StopModes(modes, count) : ErrorInvalidArgument;
}

// 829418c0
s32 Engine::StartRemoteProcessingModes(PlayerId player, const Mode* modes, u32 count)
{
    FScopedLock lock(Mutex);
    const RemoteTalker* talker = FindRemote(player);
    return talker ? talker->Modes.StartModes(modes, count) : ErrorInvalidArgument;
}

// 82941930
s32 Engine::StopRemoteProcessingModes(PlayerId player, const Mode* modes, u32 count)
{
    FScopedLock lock(Mutex);
    const RemoteTalker* talker = FindRemote(player);
    return talker ? talker->Modes.StopModes(modes, count) : ErrorInvalidArgument;
}

// 82940e40
s32 Engine::SetMaxDecodePackets(u32 count)
{
    MaxDecodes = count;
    return Ok;
}

// 82940e68
s32 Engine::RegisterLocalTalker(u32 user)
{
    FScopedLock lock(Mutex);
    for (u32 i = 0; i < Settings.MaxLocalTalkers; i++) {
        if (!FreeLocals[i])
            continue;
        Locals[user] = std::move(FreeLocals[i]);
        const s32 result = Locals[user]->Open(user);
        if (result >= 0)
            bLocalsChanged = true;
        return result;
    }
    return ErrorFail;
}

// 82940f20
s32 Engine::UnregisterLocalTalker(u32 user)
{
    FScopedLock lock(Mutex);
    std::unique_ptr<LocalTalker> talker = std::move(Locals[user]);
    if (!talker)
        return Ok;
    talker->Close();
    for (u32 i = 0; i < Settings.MaxLocalTalkers; i++) {
        if (!FreeLocals[i]) {
            FreeLocals[i] = std::move(talker);
            break;
        }
    }
    return Ok;
}

// 829419a0
s32 Engine::RegisterRemoteTalker(PlayerId player, const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(0);
    if (!talker)
        return ErrorFail;
    const s32 result = talker->Register(player, first, second, output, 0);
    if (result >= 0 && !RemoteTalker::IsOwn(player))
        for (const std::unique_ptr<LocalTalker>& local : Locals)
            if (local && local->Access == EVoiceAccess::Friends)
                bLocalsChanged = true;
    return result;
}

// 82941aa8
s32 Engine::UnregisterRemoteTalker(PlayerId player)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(player);
    if (!talker)
        return ErrorInvalidArgument;
    talker->Unregister();
    return Ok;
}

// 82941b08
s32 Engine::GetRemoteTalkers(u32& count, PlayerId* players)
{
    FScopedLock lock(Mutex);
    count = 0;
    for (u32 i = 0; i < Settings.MaxRemoteTalkers; i++) {
        const PlayerId player = Remotes[i]->Player;
        if (player && !RemoteTalker::IsOwn(player))
            players[count++] = player;
    }
    return Ok;
}

// 82940fa8, 82942bb0
bool Engine::IsHeadsetPresent(u32 user)
{
    FScopedLock lock(Mutex);
    return Locals[user] && Locals[user]->bHeadsetPresent;
}

// 82941000
bool Engine::IsLocalTalking(u32 user) { return Locals[user] && Locals[user]->Input && Locals[user]->Input->bTalking; }

// 82941bc8
bool Engine::IsRemoteTalking(PlayerId player)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(player);
    return talker && talker->IsTalking();
}

// 82941c20
s32 Engine::SetOutputVoice(PlayerId player, Xdk::XAudioVoice* output)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(player);
    return talker ? talker->SetOutput(output) : ErrorInvalidArgument;
}

// 82941c88
s32 Engine::SetEffectParameter(PlayerId player, bool second, u8 effect, u8 id, Xdk::XAudioParameterType type, const void* value)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(player);
    return talker ? talker->SetEffectParameter(second, effect, id, type, value) : ErrorInvalidArgument;
}

// 82941038, 82943720
s32 Engine::GetLocalChatData(u32 user, u8* data, u32* size, u32* packets)
{
    FScopedLock lock(Mutex);
    ChatStream* chat = Locals[user] ? Locals[user]->Modes.Find(ChatMode) : nullptr;
    return chat ? chat->Read(data, size, packets) : ErrorInvalidArgument;
}

// 82941d10
s32 Engine::SetPlaybackPriority(PlayerId player, u32 user, s32 priority)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(player);
    if (!talker)
        return ErrorInvalidArgument;
    talker->SetPriority(user, static_cast<u32>(priority));
    return Ok;
}

// 82941d80
s32 Engine::SubmitIncomingChatData(PlayerId player, const u8* data, u32* size)
{
    FScopedLock lock(Mutex);
    RemoteTalker* talker = FindRemote(player);
    return talker ? talker->SubmitData(data, size) : ErrorInvalidArgument;
}
}  // namespace XeVoice
