#include "VoiceTalkers.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <new>
#include <thread>

#include "VoiceClock.h"
#include "VoiceEngine.h"

namespace XeVoice
{
namespace
{
constexpr u32 AnyUser = 0xff;
constexpr u32 SettingMuted = 0x1004000c;
constexpr u32 SettingSpeakers = 0x1004000d; // 0 the headset, 1 the speakers, 2 both
constexpr u32 SettingVolume = 0x1004000e;
const u32 VoiceSettingIds[] = {SettingMuted, SettingSpeakers, SettingVolume}; // 82bb5638

constexpr u32 PrivilegeTalk = 0xfc;
constexpr u32 PrivilegeTalkToFriends = 0xfb;
}  // namespace

// the part 829439d8 and 82944aa8 share
s32 TalkerStreams::Create(Engine& engine, LocalTalker* local, RemoteTalker* remote, const Mode* modes, u32 count)
{
    const Stage* stages[Stage::NumKinds] = {};
    ChatStream* users[Stage::NumKinds][MaxModes] = {};
    s32 result = Ok;
    for (; NumChats < count && NumChats < MaxModes; NumChats++) {
        ChatStream* chat = nullptr;
        result = modes[NumChats](engine, local, remote, chat);
        if (result < 0)
            return result;
        Chats[NumChats].reset(chat);
        const Stage* stage = chat->GetFormat().Kind;
        stages[stage->Kind] = stage;
        users[stage->Kind][NumChats] = chat;
    }
    for (u32 kind = 0; kind < Stage::NumKinds; kind++) {
        u32 packets[Stream::MaxOutputs] = {};
        u32 numUsers = 0;
        for (const ChatStream* chat : users[kind])
            if (chat)
                packets[numUsers++] = chat->GetFormat().NumPackets;
        if (!numUsers)
            continue;
        Stream* stream;
        result = Stream::Create(engine, *stages[kind], 10, packets, Streams[NumStreams]);
        if (result < 0)
            return result;
        stream = Streams[NumStreams++].get();
        u32 output = 0;
        for (ChatStream* chat : users[kind]) {
            if (!chat)
                continue;
            result = chat->Attach(engine, *stream, output++);
            if (result < 0)
                return result;
        }
    }
    return result;
}

// 82942bb8, 82944090
ChatStream* TalkerStreams::Find(Mode mode) const
{
    for (u32 i = 0; i < NumChats; i++)
        if (Chats[i]->GetMode() == mode)
            return Chats[i].get();
    return nullptr;
}

// 82943328, 82944678
s32 TalkerStreams::StartModes(const Mode* modes, u32 count) const
{
    s32 result = ErrorInvalidArgument;
    for (u32 i = 0; i < count; i++) {
        ChatStream* chat = Find(modes[i]);
        if (!chat)
            return result;
        result = chat->Start();
        if (result < 0)
            return result;
    }
    return result;
}

// 829433a0, 829446f0
s32 TalkerStreams::StopModes(const Mode* modes, u32 count) const
{
    s32 result = ErrorInvalidArgument;
    for (u32 i = 0; i < count; i++) {
        ChatStream* chat = Find(modes[i]);
        if (!chat)
            return result;
        result = chat->Stop();
        if (result < 0)
            return result;
    }
    return result;
}

// 82943778, 829449f8
void TalkerStreams::CountQueued(u32 (&queued)[Stage::NumKinds]) const
{
    std::fill(std::begin(queued), std::end(queued), 0u);
    for (u32 i = 0; i < NumStreams; i++)
        queued[Streams[i]->Kind->Kind] = Streams[i]->CountQueued();
}

// 829439d8
s32 LocalTalker::Create(Engine& engine, const Mode* modes, u32 count, std::unique_ptr<LocalTalker>& talker)
{
    talker.reset(new (std::nothrow) LocalTalker(engine));
    if (!talker)
        return ErrorNoMemory;
    LocalTalker& self = *talker;
    self.Volume = self.VolumePercent * 0.01f;
    s32 result = ErrorFail;
    if (Kernel::UserReadProfileSettings(AnyUser, VoiceSettingIds, 3, self.ProfileSize, nullptr, nullptr) == Kernel::ErrorInsufficientBuffer) {
        self.ProfileBuffer.reset(new (std::nothrow) u8[self.ProfileSize]);
        result = self.ProfileBuffer ? self.Pool.Create(PacketSize, NumPackets, 0) : ErrorNoMemory;
    }
    if (result >= 0) {
        for (u32 i = 0; i < NumPackets; i++) {
            self.Nodes[i].Item = &self.Pool.Packets[i];
            self.Filling.PushBack(&self.Nodes[i]);
        }
        result = self.Modes.Create(engine, &self, nullptr, modes, count);
    }
    if (result >= 0) {
        Stream* streams[TalkerStreams::MaxModes];
        for (u32 i = 0; i < self.Modes.NumStreams; i++)
            streams[i] = self.Modes.Streams[i].get();
        result = Microphone::Create(engine, self, 10, streams, self.Modes.NumStreams, self.Input);
    }
    if (result < 0)
        talker.reset();
    return result;
}

// 82943828
LocalTalker::~LocalTalker()
{
    if (Headset)
        Kernel::VoiceClose(Headset);
    Input.reset();
    if (bReadingProfile)
        Kernel::CancelOverlapped(ProfileRequest);
}

void LocalTalker::SetDefaults()
{
    bMuted = false;
    bUseSpeakers = false;
    bUseHeadset = true;
    VolumePercent = 100;
    Access = EVoiceAccess::Everybody;
}

// 82943920
s32 LocalTalker::Open(u32 user)
{
    Close();
    const s32 result = Kernel::VoiceCreate(user, 0xf, Headset);
    if (result >= 0) {
        Input->Open();
        User = user;
        SetDefaults();
        State = Idle;
        Adpcm = {};
    } else if (Headset) {
        Kernel::VoiceClose(Headset);
        Headset = nullptr;
    }
    return result;
}

// 82943210
void LocalTalker::Close()
{
    if (bReadingProfile)
        Kernel::CancelOverlapped(ProfileRequest);
    // the mixer may be in the middle of PlayToHeadset
    while (State != Stopped) {
        u32 expected = InUse;
        if (State.compare_exchange_strong(expected, StopAsked)) {
            while (State != Stopped)
                std::this_thread::sleep_for(std::chrono::microseconds(50)); // (yield is empty on the vita)
            break;
        }
        expected = Idle;
        State.compare_exchange_strong(expected, Stopped);
    }
    if (Headset) {
        Kernel::VoiceClose(Headset);
        Headset = nullptr;
    }
    Input->Reset();
    User = NoUser;
    for (u32 i = 0; i < Modes.NumChats; i++)
        Modes.Chats[i]->Stop();
}

EVoiceAccess LocalTalker::ReadAccess() const
{
    if (Owner.Settings.bIgnorePrivileges)
        return EVoiceAccess::Everybody;
    bool allowed = false;
    if (Kernel::UserCheckPrivilege(User, PrivilegeTalk, allowed) || allowed)
        return EVoiceAccess::Everybody;
    if (!Kernel::UserCheckPrivilege(User, PrivilegeTalkToFriends, allowed) && allowed)
        return EVoiceAccess::Friends;
    return EVoiceAccess::Nobody;
}

// takes over what the profile says, true when the volume has to be set again
bool LocalTalker::TakeSettings()
{
    bool changed = false;
    const Kernel::ProfileSettings& settings = *reinterpret_cast<const Kernel::ProfileSettings*>(ProfileBuffer.get());
    for (u32 i = 0; i < settings.Count; i++) {
        Kernel::ProfileSetting& setting = settings.Settings[i];
        if (setting.Id == SettingMuted) {
            bMuted = setting.Value != 0;
        } else if (setting.Id == SettingSpeakers) {
            bUseSpeakers = setting.Value != 0;
            bUseHeadset = setting.Value != 1;
        } else if (setting.Id == SettingVolume) {
            setting.Value = std::min(setting.Value, 100);
            // compares a percentage with a share, so it is nearly always taken for a change
            if (static_cast<float>(setting.Value) != Volume) {
                VolumePercent = static_cast<u8>(setting.Value);
                changed = true;
            }
        }
    }
    return changed;
}

// 82942c30
void LocalTalker::UpdateProfile()
{
    const bool present = Kernel::VoiceHeadsetPresent(Headset);
    bool changed = present != bHeadsetPresent;
    bHeadsetPresent = present;
    if (Owner.bLocalsChanged || bReadingProfile) {
        const bool signedIn = Kernel::UserGetSigninState(User) != 0;
        bool useDefaults = false;
        if (bReadingProfile) {
            const u32 result = Kernel::GetOverlappedResult(ProfileRequest);
            if (signedIn && !result) {
                bReadingProfile = false;
                changed |= TakeSettings();
            } else if (ProfileRequest.Result != Kernel::ErrorPending) {
                bReadingProfile = false;
                useDefaults = true;
            }
        } else if (signedIn) {
            const u32 result = Kernel::UserReadProfileSettings(
                User, VoiceSettingIds, 3, ProfileSize, reinterpret_cast<Kernel::ProfileSettings*>(ProfileBuffer.get()), &ProfileRequest);
            if (!result || result == Kernel::ErrorPending) {
                bReadingProfile = true;
            } else if (!HasDefaults()) {
                changed = true;
                SetDefaults();
            }
            Access = ReadAccess();
            for (const std::unique_ptr<RemoteTalker>& remote : Owner.Remotes)
                if (remote)
                    remote->UpdateVolumes();
        } else {
            useDefaults = true;
        }
        if (useDefaults && !HasDefaults()) {
            SetDefaults();
            changed = true;
        }
    }
    if (changed) {
        Volume = VolumePercent * 0.01f;
        Owner.SetTalkerVolume(*this);
    }
}

// 82942f78
u32 LocalTalker::PlayToHeadset(const u8* data, u32 size)
{
    u32 expected = Idle;
    u32 taken = 0;
    if (State.compare_exchange_strong(expected, InUse)) {
        if (!Headset || Access == EVoiceAccess::Nobody) {
            taken = size;
        } else {
            u32 room = 0;
            {
                std::lock_guard<std::mutex> lock(ListLock);
                for (const PacketNode* node = Filling.Head; node && room < size; node = node->Next)
                    room += node->Item->Size - node->Item->Used;
            }
            PacketNode* node = room < size ? nullptr : Filling.Head;
            while (node && taken < size && State != StopAsked) {
                Packet& packet = *node->Item;
                const u32 count = std::min(packet.Size - packet.Used, size - taken);
                std::memcpy(packet.Data + packet.Used, data + taken, count);
                if (packet.Advance(count)) {
                    std::lock_guard<std::mutex> lock(ListLock);
                    if (PacketNode* filled = Filling.PopFront(); filled == node)
                        Full.PushBack(node);
                    node = Filling.Head;
                }
                taken += count;
            }
        }
    }
    for (;;) {
        expected = StopAsked;
        if (State.compare_exchange_strong(expected, Stopped))
            return taken;
        expected = InUse;
        if (State.compare_exchange_strong(expected, Idle) || expected == Idle || expected == Stopped)
            return taken;
    }
}

// the first part of 82943418
void LocalTalker::SendToHeadset()
{
    while (Playing.Head && !Playing.Head->Item->IsPending()) {
        PacketNode* node = Playing.PopFront();
        Packet& packet = *node->Item;
        if (packet.Format == PacketFormat::Adpcm) {
            packet.Size <<= 2;
            packet.Format = PacketFormat::Pcm;
        }
        packet.Used = 0;
        std::lock_guard<std::mutex> lock(ListLock);
        Filling.PushBack(node);
    }
    while (Full.Head && Full.Head->Item->Size == Full.Head->Item->Used) {
        PacketNode* node;
        {
            // the headset starts with two packets
            std::lock_guard<std::mutex> lock(ListLock);
            if (!Playing.Head && Full.Count() < 2)
                return;
            node = Full.PopFront();
        }
        Playing.PushBack(node);
        Packet& packet = *node->Item;
        const s16* samples = reinterpret_cast<const s16*>(packet.Data);
        const u32 numSamples = packet.Size / sizeof(s16);
        const auto clampSample = [](s16 sample) { return std::clamp<s16>(sample, -0x1ec8, 0x1ec8); };
        for (u32 i = 0; i < numSamples; i += 2) {
            const u8 low = Adpcm.Encode(clampSample(samples[i]));
            const u8 high = Adpcm.Encode(clampSample(samples[i + 1]));
            packet.Data[i / 2] = static_cast<u8>(high << 4 | (low & 0xf));
        }
        packet.Size >>= 2;
        packet.Format = PacketFormat::Adpcm;
        if (Kernel::VoiceSubmitPacket(Headset, false, packet) < 0) {
            packet.Status = PacketDone;
            return;
        }
    }
}

// 82943418
s32 LocalTalker::Process()
{
    UpdateProfile();
    SendToHeadset();
    const s32 result = Input->Process();
    if (result >= 0)
        for (u32 i = 0; i < Modes.NumChats; i++)
            Modes.Chats[i]->Update();
    return result;
}

// 82944aa8
s32 RemoteTalker::Create(
    Engine& engine, const Mode* modes, u32 count, const EffectChain* first, const EffectChain* second, std::unique_ptr<RemoteTalker>& talker)
{
    talker.reset(new (std::nothrow) RemoteTalker(engine));
    if (!talker)
        return ErrorNoMemory;
    s32 result = talker->Modes.Create(engine, nullptr, talker.get(), modes, count);
    if (result >= 0)
        result = talker->CreateVoices(first, second, nullptr);
    if (result < 0)
        talker.reset();
    return result;
}

static void ReleaseVoice(Xdk::XAudioVoice*& voice)
{
    if (voice)
        Xdk::XAudioReleaseVoice(voice);
    voice = nullptr;
}

// 829444e0
RemoteTalker::~RemoteTalker()
{
    for (std::unique_ptr<Stream>& stream : Modes.Streams)
        stream.reset();
    for (std::unique_ptr<ChatStream>& chat : Modes.Chats)
        chat.reset();
    ReleaseVoice(Voice);
    ReleaseVoice(SecondVoice);
    ReleaseVoice(OutsideVoice);
}

// 82944108
s32 RemoteTalker::CreateVoices(const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output)
{
    ReleaseVoice(Voice);
    ReleaseVoice(SecondVoice);
    ReleaseVoice(OutsideVoice);

    constexpr u8 NumChannels = EngineSettings::MaxLocal; // one for each player here
    const auto setEffects = [](Xdk::XAudioSubmixVoiceInit& init, const EffectChain* chain) {
        init.EffectCount = chain ? chain->Count : 0;
        init.Effects = chain ? chain->Effects : nullptr;
    };
    Xdk::XAudioChannelMapEntry entries[NumChannels];
    for (u8 i = 0; i < NumChannels; i++)
        entries[i] = {i, i, 1.f};
    Xdk::XAudioVoiceOutput target = {Owner.Mix, NumChannels, entries};
    Xdk::XAudioSubmixVoiceInit init = {};
    init.InputChannelCount = NumChannels;
    init.SampleRate = 48000;
    init.MaxOutputCount = 1;
    init.MaxChannelMapEntries = NumChannels;
    init.ProcessingStage = 1;
    setEffects(init, second);
    init.OutputCount = 1;
    init.Outputs = &target;
    init.Context = this;
    s32 result = Xdk::XAudioCreateSubmixVoice(init, SecondVoice);
    if (result >= 0) {
        init.InputChannelCount = 1;
        init.ProcessingStage = 0;
        setEffects(init, first);
        for (u8 i = 0; i < NumChannels; i++)
            entries[i] = {0, i, IsQuiet(i) || (LocalMask & 1u << i) ? 0.f : 1.f};
        OutsideVoice = output;
        target.Voice = SecondVoice;
        if (output) {
            Xdk::XAudioAddRefVoice(output);
            entries[0].Volume = 1.f;
            target.EntryCount = 1;
            target.Voice = output;
        }
        result = Xdk::XAudioCreateSubmixVoice(init, Voice);
    }
    for (u32 i = 0; i < Modes.NumChats && result >= 0; i++) {
        result = Modes.Chats[i]->SetOutput(Voice);
        if (result == ErrorNotImplemented)
            result = Ok;
    }
    if (result < 0) {
        ReleaseVoice(Voice);
        ReleaseVoice(SecondVoice);
    }
    return result;
}

// 82943f58
s32 RemoteTalker::SetOutput(Xdk::XAudioVoice* output)
{
    if (output == OutsideVoice)
        return ResultFalse;
    Xdk::XAudioChannelMapEntry entries[EngineSettings::MaxLocal];
    for (u8 i = 0; i < EngineSettings::MaxLocal; i++)
        entries[i] = {0, i, IsQuiet(i) || (LocalMask & 1u << i) ? 0.f : 1.f};
    Xdk::XAudioVoiceOutput target = {SecondVoice, EngineSettings::MaxLocal, entries};
    ReleaseVoice(OutsideVoice);
    OutsideVoice = output;
    if (output) {
        Xdk::XAudioAddRefVoice(output);
        entries[0].Volume = 1.f;
        target.EntryCount = 1;
        target.Voice = output;
    }
    return Xdk::XAudioSetVoiceOutputs(Voice, &target, 1);
}

// 82944060
s32 RemoteTalker::SetEffectParameter(bool second, u8 effect, u8 id, Xdk::XAudioParameterType type, const void* value)
{
    return Xdk::XAudioSetEffectParameter(second ? SecondVoice : Voice, effect, id, type, value);
}

// 82944388
void RemoteTalker::UpdateVolumes()
{
    if (OutsideVoice)
        return;
    Xdk::XAudioEntryVolume volumes[EngineSettings::MaxLocal];
    for (u8 i = 0; i < EngineSettings::MaxLocal; i++) {
        const LocalTalker* local = Owner.Locals[i].get();
        bool audible = !IsQuiet(i);
        if (local && (local->Access == EVoiceAccess::Friends || bFriendsOnly)) {
            bool friends = false;
            Kernel::UserAreUsersFriends(local->User, Player, friends);
            audible &= friends;
        }
        volumes[i] = {i, audible ? 1.f : 0.f};
    }
    Xdk::XAudioSetOutputVolumes(Voice, volumes, EngineSettings::MaxLocal);
}

// 829445c8
void RemoteTalker::Process()
{
    for (u32 i = 0; i < Modes.NumStreams; i++) {
        u32 queued, allowed;
        Owner.GetWork(*this, *Modes.Streams[i]->Kind, queued, allowed);
        Modes.Streams[i]->Process(queued, allowed);
    }
    for (u32 i = 0; i < Modes.NumChats; i++)
        Modes.Chats[i]->Update();
}

// 82944768
s32 RemoteTalker::Register(PlayerId player, const EffectChain* first, const EffectChain* second, Xdk::XAudioVoice* output, u8 localMask)
{
    std::fill(std::begin(Priorities), std::end(Priorities), 0u);
    LocalMask = localMask;
    s32 result;
    if (!first && !second) {
        result = SetOutput(output);
        if (result == ResultFalse)
            UpdateVolumes();
    } else {
        result = CreateVoices(first, second, output);
        if (result < 0)
            return result;
    }
    Player = player;
    Owner.bRemotesChanged = true;
    return result;
}

// 82944808
void RemoteTalker::Unregister()
{
    Player = 0;
    for (u32 i = 0; i < Modes.NumChats; i++)
        Modes.Chats[i]->Stop();
    ReleaseVoice(OutsideVoice);
    Owner.bRemotesChanged = true;
}

// 82944890
s32 RemoteTalker::SubmitData(const u8* data, u32* size)
{
    ChatStream* chat = Modes.Find(ChatMode);
    if (!chat)
        return ErrorFail;
    const bool friendsOnly = ChatHeader::Load(data).bFriendsOnly;
    if (bFriendsOnly != friendsOnly) {
        bFriendsOnly = friendsOnly;
        UpdateVolumes();
    }
    return chat->SubmitData(data, size);
}

// 82944908
void RemoteTalker::SetPriority(u32 user, u32 priority)
{
    if (Priorities[user] != priority) {
        Priorities[user] = priority;
        Owner.bRemotesChanged = true;
    }
    UpdateVolumes();
}

// 82944930
bool RemoteTalker::IsTalking()
{
    bTalking = false;
    for (u32 i = 0; i < Modes.NumChats; i++)
        bTalking |= Modes.Chats[i]->IsTalking();
    if (bTalking) {
        Hold = HoldTime;
    } else if (Hold > 0) {
        if (LastCheck)
            Hold -= static_cast<s32>(GetTicks() - LastCheck);
        bTalking = true;
    }
    LastCheck = GetTicks();
    return bTalking;
}

u32 RemoteTalker::GetHighestPriority() const { return *std::min_element(std::begin(Priorities), std::end(Priorities)); }
}  // namespace XeVoice
