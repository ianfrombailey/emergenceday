// the nodes of a sound cue. they are asked every frame what they give, what they remember is kept in the component that plays the cue.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "UnAudio.h"
#include "UnClient.h"
#include "UnCountMem.h"
#include "UnMap.h"
#include "UnMath.h"
#include "UnNavigation.h"
#include "UnParticle.h"
#include "UnSoundPieces.h"
#include "UnWorld.h"

extern UBOOL GExitPurge; // 82bf7a80

namespace {

template <class T> struct TNodeState {
    UBOOL bRequiresInitialization;
    T Data;
};

// what a node remembers in a component. it moves when another node adds its own
template <class T> TNodeState<T>& GetState(UAudioComponent* component, USoundNode* node)
{
    const DWORD* found = component->SoundNodeOffsetMap.Find(node);
    DWORD offset;
    if (found) {
        offset = *found;
    } else {
        offset = static_cast<DWORD>(component->SoundNodeData.AddZeroed(sizeof(TNodeState<T>)));
        component->SoundNodeOffsetMap.Set(node, offset);
        reinterpret_cast<TNodeState<T>*>(&component->SoundNodeData(offset))->bRequiresInitialization = 1;
    }
    return *reinterpret_cast<TNodeState<T>*>(&component->SoundNodeData(offset));
}

// what the nodes below a node may change without the next one to notice
class FSavedSound {
public:
    explicit FSavedSound(UAudioComponent* component)
        : Component(component), Volume(component->CurrentVolume), Pitch(component->CurrentPitch), Hook(component->CurrentNotifyBufferFinishedHook),
          Location(component->CurrentLocation), UseSpatialization(component->CurrentUseSpatialization),
          UseSeamlessLooping(component->CurrentUseSeamlessLooping)
    {
    }
    ~FSavedSound()
    {
        Component->CurrentVolume = Volume;
        Component->CurrentPitch = Pitch;
        Component->CurrentNotifyBufferFinishedHook = Hook;
        Component->CurrentLocation = Location;
        Component->CurrentUseSpatialization = UseSpatialization;
        Component->CurrentUseSeamlessLooping = UseSeamlessLooping;
    }

private:
    UAudioComponent* Component;
    FLOAT Volume, Pitch;
    USoundNode* Hook;
    FVector Location;
    INT UseSpatialization, UseSeamlessLooping;
};

FLOAT DistanceToListener(const UAudioComponent* component)
{
    return std::sqrt(SizeSquared(static_cast<const FListenerStruct*>(component->Listener)->Location - component->CurrentLocation));
}

void Attenuate(UAudioComponent* component, FLOAT minRadius, FLOAT maxRadius)
{
    const FLOAT distance = DistanceToListener(component);
    if (distance >= maxRadius)
        component->CurrentVolume = 0.f;
    else if (distance > minRadius)
        component->CurrentVolume *= 1.f - (distance - minRadius) / (maxRadius - minRadius);
}

FLOAT GetTimeSeconds() { return GWorld->GetWorldInfo()->TimeSeconds; }

// 82470e58, 82470ef0
template <class T> void MatchNumber(TArray<T>& values, INT number)
{
    if (values.Num() < number)
        values.AddZeroed(number - values.Num());
    else if (values.Num() > number)
        values.Remove(number, values.Num() - number);
}

struct FRadii {
    FLOAT MinRadius, MaxRadius;
};
struct FModulation {
    FLOAT Volume, Pitch;
};
struct FAmbientState {
    FLOAT MinRadius, MaxRadius, Volume, Pitch;
};
struct FAmbientNonLoopState {
    FAmbientState Base;
    FLOAT NextSoundTime;
    INT SlotIndex;
};
struct FDelayState {
    FLOAT Delay, StartTime;
};
struct FLoopState {
    INT LoopCount, FinishedCount;
};
struct FOscillation {
    FLOAT Amplitude, Frequency, Offset, Center;
};
constexpr INT LoopsDone = -2;

FRadii GetRange(const FRawDistributionFloat& raw)
{
    if (raw.LookupTable.Num())
        return {raw.LookupTable(0), raw.LookupTable(1)};
    FRadii range{};
    raw.Distribution->GetOutRange(range.MinRadius, range.MaxRadius);
    return range;
}

} // namespace

// 8246e4f8
void USoundNode::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    for (INT i = 0; i < ChildNodes.Num() && i < GetMaxChildNodes(); i++)
        if (ChildNodes(i))
            ChildNodes(i)->ParseNodes(this, i, component, waves);
}

// 8246e590: only the nodes that play at the moment
void USoundNode::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    const INT maxChildren = GetMaxChildNodes();
    for (INT i = 0; i < ChildNodes.Num() && (i < maxChildren || maxChildren == -1); i++)
        if (ChildNodes(i))
            ChildNodes(i)->GetNodes(component, nodes);
}

// 8246e780
FLOAT USoundNode::GetDuration()
{
    FLOAT longest = 0.f;
    for (INT i = 0; i < ChildNodes.Num(); i++)
        if (ChildNodes(i))
            longest = std::max(longest, ChildNodes(i)->GetDuration());
    return longest;
}

// 8246e6e8
void USoundNode::CreateStartingConnectors() { InsertChildNode(ChildNodes.Num()); }

// 8246e700
void USoundNode::InsertChildNode(INT index)
{
    ChildNodes.InsertItem(nullptr, index);
}

// 8246e768
void USoundNode::RemoveChildNode(INT index) { ChildNodes.Remove(index); }

// 8246e1e8: every wave below a node, each once
static void RecursiveFindWaves(USoundNode* node, TArray<USoundNodeWave*>& waves)
{
    if (!node)
        return;
    if (USoundNodeWave* const wave = Cast<USoundNodeWave>(node))
        waves.AddUniqueItem(wave);
    const INT maxChildren = node->GetMaxChildNodes();
    for (INT i = 0; i < node->ChildNodes.Num() && (i < maxChildren || maxChildren == -1); i++)
        RecursiveFindWaves(node->ChildNodes(i), waves);
}

// 8246e330
INT USoundCue::GetResourceSize()
{
    TArray<USoundNodeWave*> waves;
    RecursiveFindWaves(FirstNode, waves);
    INT size = static_cast<INT>(FArchiveCountMem(this).GetNum());
    for (INT i = 0; i < waves.Num(); i++)
        size += waves(i)->GetResourceSize();
    return size;
}

// 82471ef8
FLOAT USoundCue::GetCueDuration() { return FirstNode ? FirstNode->GetDuration() : 0.f; }

// 8246efc8
INT USoundNodeWave::GetResourceSize() { return static_cast<INT>(FArchiveCountMem(this).GetNum()) + RawData.GetBulkDataSize(); }

// 8246f0e8
void USoundNodeWave::StripData() { CachedCookedXbox360Data.RemoveBulkData(); }

// 8246f190: speech, and the voices of the locust in their own packages
UBOOL USoundNodeWave::IsLocalizedResource()
{
    if (Super::IsLocalizedResource() || Subtitles.Num() > 0)
        return 1;
    const FString package = GetOutermost()->GetName();
    for (const TCHAR* const chatter : {TEXT("Locust_Boomer_Chatter"), TEXT("Locust_Drone_Chatter"), TEXT("Locust_Raam_Chatter"), TEXT("Locust_Theron_Chatter")})
        if (package == chatter)
            return 1;
    return 0;
}

#if defined(__vita__)
namespace host { // HostVita.h
void* SoundMemory(size_t bytes);
bool FreeSoundMemory(void* memory);
}
#endif
BYTE* AllocateSoundPiece(INT bytes)
{
#if defined(__vita__)
    if (void* const memory = host::SoundMemory(static_cast<size_t>(bytes)))
        return static_cast<BYTE*>(memory);
#endif
    return static_cast<BYTE*>(appMalloc(bytes));
}
void FreeSoundPiece(BYTE* piece)
{
#if defined(__vita__)
    if (host::FreeSoundMemory(piece))
        return;
#endif
    appFree(piece);
}

FSoundPieces::~FSoundPieces()
{
    appFree(Head);
    for (INT i = 0; i < Pieces.Num(); i++)
        FreeSoundPiece(Pieces(i));
    if (Streamed)
        DeleteStreamedWave(Streamed);
}

// from the load of a wave to its first use
static TMap<const USoundNodeWave*, FSoundPieces*>& LoadedPieces()
{
    static auto& pieces = *new TMap<const USoundNodeWave*, FSoundPieces*>;
    return pieces;
}

UBOOL LoadSoundPieces(FArchive& ar, USoundNodeWave* wave)
{
    if (!ar.ArIsLoading || !ar.ArIsPersistent || ar.ArIsObjectReferenceCollector || ar.Field68 || ar.ArAllowLazyLoading || wave->FileType != FName(TEXT("XMA")))
        return 0;
    const INT start = ar.Tell();
    DWORD flags;
    INT count, sizeOnDisk, offset;
    ar << flags << count << sizeOnDisk << offset;
    constexpr INT numSizes = 3, sizesBytes = numSizes * 4;
    if (!(flags & ~static_cast<DWORD>(BULKDATA_SingleUse)) && count > FSoundPieces::PieceBytes / 4) {
        BYTE sizes[sizesBytes];
        ar.Serialize(sizes, sizesBytes);
        INT parts[numSizes];
        for (INT i = 0; i < numSizes; i++)
            parts[i] = static_cast<INT>(static_cast<DWORD>(sizes[i * 4]) << 24 | sizes[i * 4 + 1] << 16 | sizes[i * 4 + 2] << 8 | sizes[i * 4 + 3]);
        const INT formatSize = parts[0], seekTableSize = parts[1], dataSize = parts[2];
        if (formatSize > 0 && seekTableSize >= 0 && dataSize > 0 && formatSize < count && seekTableSize < count &&
            sizesBytes + formatSize + seekTableSize == count - dataSize) {
            auto* const pieces = new FSoundPieces;
            pieces->Head = static_cast<BYTE*>(appMalloc(count - dataSize));
            std::memcpy(pieces->Head, sizes, sizesBytes);
            ar.Serialize(pieces->Head + sizesBytes, formatSize + seekTableSize);
            pieces->DataBytes = dataSize;
            pieces->Streamed = OpenStreamedWave(ar, wave, pieces->Head, formatSize, seekTableSize, dataSize);
            if (!pieces->Streamed)
                pieces->Pieces.Empty((dataSize + FSoundPieces::PieceBytes - 1) / FSoundPieces::PieceBytes);
            for (INT at = 0; at < dataSize && !pieces->Streamed; at += FSoundPieces::PieceBytes) {
                const INT bytes = std::min(dataSize - at, FSoundPieces::PieceBytes);
                BYTE* const piece = AllocateSoundPiece(bytes);
                ar.Serialize(piece, bytes);
                pieces->Pieces.AddItem(piece);
            }
            wave->RawData.BulkDataFlags = flags | BULKDATA_SingleUse;
            wave->RawData.ElementCount = count;
            wave->RawData.BulkDataSizeOnDisk = sizeOnDisk;
            wave->RawData.BulkDataOffsetInFile = offset;
            delete TakeSoundPieces(wave);
            LoadedPieces().Set(wave, pieces);
            return 1;
        }
    }
    // (a long one that is read whole can still fail for want of one hole of its size)
    if (count > 1024 * 1024)
        std::fprintf(stderr, "sound: a wave of %d KB is read in one block (flags %x)\n", count / 1024, static_cast<unsigned>(flags));
    ar.Seek(start);
    return 0;
}

FSoundPieces* TakeSoundPieces(const USoundNodeWave* wave)
{
    FSoundPieces* const* const found = LoadedPieces().Find(wave);
    if (!found)
        return nullptr;
    FSoundPieces* const pieces = *found;
    LoadedPieces().Remove(wave);
    return pieces;
}

// 8246f370
void USoundNodeWave::FinishDestroy()
{
    delete TakeSoundPieces(this);
    if (GEngine && !GExitPurge && GEngine->Client)
        if (UAudioDevice* const device = GEngine->Client->GetAudioDevice())
            device->FreeResource(this);
    Super::FinishDestroy();
}

// 8246f7c0
FLOAT USoundNodeWave::GetDuration() { return Duration; }

// 8246f410: the end of a branch, here the wave gets all that the nodes above it have set
void USoundNodeWave::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    component->CurrentVolume *= Volume;
    component->CurrentPitch *= Pitch;

    // the same wave can be below several nodes
    const QWORD parentGuid = static_cast<QWORD>(parent ? static_cast<DWORD>(parent->Index) : 0xffffffffu) << 32 | static_cast<DWORD>(childIndex);
    TArray<FWaveInstance*> known;
    component->SoundNodeWaveMap.MultiFind(this, known);
    FWaveInstance* wave = nullptr;
    for (INT i = 0; i < known.Num() && !wave; i++)
        if (known(i)->ParentGuid == parentGuid)
            wave = known(i);
    if (!wave) {
        static INT count; // 82bf7be0
        wave = new FWaveInstance{};
        wave->AudioComponent = component;
        wave->TypeHash = ++count;
        wave->ParentGuid = parentGuid;
        component->WaveInstances.AddItem(wave);
        component->SoundNodeWaveMap.AddPair(this, wave);
        if (!component->bSuppressSubtitles)
            FSubtitleManager::Get().QueueSubtitles(wave, component->SubtitlePriority, bManualWordWrap, Duration, Subtitles);
    }
    if (wave->bIsFinished)
        return;
    wave->Volume = component->CurrentVolume * component->CurrentVolumeMultiplier;
    wave->PlayPriority = component->CurrentVolume + component->CurrentPriorityMultiplier;
    wave->Pitch = component->CurrentPitch * component->CurrentPitchMultiplier;
    wave->VoiceCenterChannelVolume = component->CurrentVoiceCenterChannelVolume;
    wave->VoiceRadioVolume = component->CurrentVoiceRadioVolume;
    wave->SoundModeVoice = component->CurrentSoundModeVoice;
    wave->bIsMusic = component->bCurrentIsMusic;
    wave->bNoReverb = component->bCurrentNoReverb;
    wave->Location = component->CurrentLocation;
    wave->bAlreadyNotifiedHook = 0;
    wave->bUseSpatialization = component->CurrentUseSpatialization;
    wave->WaveData = this;
    wave->NotifyBufferFinishedHook = component->CurrentNotifyBufferFinishedHook;
    wave->bUseSeamlessLooping = component->CurrentUseSeamlessLooping;
    waves.AddItem(wave);
    component->bFinished = 0;
}

// 8246f7c8
void USoundNodeAttenuation::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    if (component->bAllowSpatialization) {
        if (bAttenuate) {
            TNodeState<FRadii>& state = GetState<FRadii>(component, this);
            if (state.bRequiresInitialization) {
                state.Data = {GetValue(MinRadius, 0.f, component), GetValue(MaxRadius, 0.f, component)};
                state.bRequiresInitialization = 0;
            }
            Attenuate(component, state.Data.MinRadius, state.Data.MaxRadius);
        }
        component->CurrentUseSpatialization |= bSpatialize;
    } else {
        component->CurrentUseSpatialization = 0;
    }
    Super::ParseNodes(parent, childIndex, component, waves);
}

// 8246f9b0
void USoundNodeLooping::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<FLoopState>& state = GetState<FLoopState>(component, this);
    if (state.bRequiresInitialization) {
        state.Data = {static_cast<INT>(GetValue(LoopCount, 0.f, component)), 0};
        state.bRequiresInitialization = 0;
    }
    if (state.Data.LoopCount > 0) {
        component->CurrentNotifyBufferFinishedHook = this;
        component->CurrentUseSeamlessLooping = 1;
    }
    Super::ParseNodes(parent, childIndex, component, waves);
}

// 8246fad0
UBOOL USoundNodeLooping::IsFinished(UAudioComponent* component) { return GetState<FLoopState>(component, this).Data.LoopCount == LoopsDone; }

// 8246fb80: a round is over when all waves below are, then the nodes below start again
void USoundNodeLooping::NotifyWaveInstanceFinished(FWaveInstance* wave)
{
    UAudioComponent* const component = wave->AudioComponent;
    // asking the nodes below can add to the data of the component, so the state is looked up after it
    TArray<USoundNode*> playing;
    if (GetState<FLoopState>(component, this).Data.LoopCount != LoopsDone)
        GetNodes(component, playing);
    FLoopState& state = GetState<FLoopState>(component, this).Data;
    if (state.LoopCount != LoopsDone) {
        component->SoundNodeResetWaveMap.AddUnique(this, wave);
        INT waveCount = 0;
        for (INT i = 1; i < playing.Num(); i++)
            if (Cast<USoundNodeWave>(playing(i)))
                waveCount++;
        if (++state.FinishedCount == waveCount) {
            state.FinishedCount = 0;
            state.LoopCount--;
            TArray<USoundNode*> all;
            GetAllNodes(all);
            for (INT i = 1; i < all.Num(); i++)
                if (const DWORD* const offset = component->SoundNodeOffsetMap.Find(all(i)))
                    *reinterpret_cast<UBOOL*>(&component->SoundNodeData(*offset)) = 1;
            TArray<FWaveInstance*> finished;
            component->SoundNodeResetWaveMap.MultiFind(this, finished);
            for (INT i = 0; i < finished.Num(); i++)
                finished(i)->bIsFinished = 0;
            component->SoundNodeResetWaveMap.Remove(this);
        }
    }
    if (state.LoopCount < 0)
        state.LoopCount = LoopsDone;
}

// 8246fec8
FLOAT USoundNodeLooping::GetDuration()
{
    const FLOAT duration = ChildNodes(0) ? ChildNodes(0)->GetDuration() : 0.f;
    return (GetMaxValue(LoopCount) + 1.f) * duration;
}

// 8246ff88
void USoundNodeOscillator::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<FOscillation>& state = GetState<FOscillation>(component, this);
    if (state.bRequiresInitialization) {
        state.Data = {GetValue(Amplitude, 0.f, component), GetValue(Frequency, 0.f, component), GetValue(Offset, 0.f, component), GetValue(Center, 0.f, component)};
        state.bRequiresInitialization = 0;
    }
    constexpr DOUBLE Pi = 3.14159265358979323846;
    const FOscillation& wave = state.Data;
    const FLOAT factor = std::sin(static_cast<FLOAT>(component->PlaybackTime * wave.Frequency * Pi + wave.Offset)) * wave.Amplitude + wave.Center;
    if (bModulateVolume)
        component->CurrentVolume *= factor;
    if (bModulatePitch)
        component->CurrentPitch *= factor;
    Super::ParseNodes(parent, childIndex, component, waves);
}

// 82470150
void USoundNodeModulator::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<FModulation>& state = GetState<FModulation>(component, this);
    if (state.bRequiresInitialization) {
        state.Data = {GetValue(VolumeModulation, 0.f, component), GetValue(PitchModulation, 0.f, component)};
        state.bRequiresInitialization = 0;
    }
    component->CurrentVolume *= state.Data.Volume;
    component->CurrentPitch *= state.Data.Pitch;
    Super::ParseNodes(parent, childIndex, component, waves);
}

// 82470290
void USoundNodeModulatorContinuous::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    FModulation& state = GetState<FModulation>(component, this).Data;
    state = {GetValue(VolumeModulation, component->PlaybackTime, component), GetValue(PitchModulation, component->PlaybackTime, component)};
    component->CurrentVolume *= state.Volume;
    component->CurrentPitch *= state.Pitch;
    Super::ParseNodes(parent, childIndex, component, waves);
}

static FAmbientState PickAmbientState(const USoundNodeAmbient& node, UAudioComponent* component)
{
    return {GetValue(node.MinRadius, 0.f, component), GetValue(node.MaxRadius, 0.f, component), GetValue(node.VolumeModulation, 0.f, component),
        GetValue(node.PitchModulation, 0.f, component)};
}

static void ApplyAmbientState(const USoundNodeAmbient& node, UAudioComponent* component, const FAmbientState& state)
{
    if (node.bAttenuate)
        Attenuate(component, state.MinRadius, state.MaxRadius);
    component->CurrentUseSpatialization |= node.bSpatialize;
    component->CurrentVolume *= state.Volume;
    component->CurrentPitch *= state.Pitch;
}

// 824703a0
void USoundNodeAmbient::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<FAmbientState>& state = GetState<FAmbientState>(component, this);
    if (state.bRequiresInitialization) {
        state.Data = PickAmbientState(*this, component);
        state.bRequiresInitialization = 0;
    }
    ApplyAmbientState(*this, component, state.Data);
    component->CurrentNotifyBufferFinishedHook = this;
    if (!Wave)
        return;
    const INT before = waves.Num();
    Wave->ParseNodes(this, 0, component, waves);
    if (waves.Num() != before)
        waves(waves.Num() - 1)->bLoopingSound = 1;
}

// 824705f0
void USoundNodeAmbient::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    if (Wave)
        Wave->GetNodes(component, nodes);
}

// 824706b0: it goes on for ever
void USoundNodeAmbient::NotifyWaveInstanceFinished(FWaveInstance* wave) { wave->bIsFinished = 0; }

// 82470c18: by the weights
INT USoundNodeAmbientNonLoop::PickNextSlot() const
{
    if (!SoundSlots.Num())
        return 0;
    FLOAT total = 0.f;
    for (INT i = 0; i < SoundSlots.Num(); i++)
        total += SoundSlots(i).Weight;
    const FLOAT choice = static_cast<FLOAT>(appRand()) * total * (1.f / 32767.f);
    FLOAT sum = 0.f;
    for (INT i = 0; i < SoundSlots.Num(); i++) {
        sum += SoundSlots(i).Weight;
        if (choice <= sum)
            return i;
    }
    return SoundSlots.Num() - 1;
}

// 824706c0
void USoundNodeAmbientNonLoop::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<FAmbientNonLoopState>& state = GetState<FAmbientNonLoopState>(component, this);
    FAmbientNonLoopState& data = state.Data;
    const auto pickNext = [&] {
        data.NextSoundTime = component->PlaybackTime + GetValue(DelayTime, 0.f, component);
        data.SlotIndex = PickNextSlot();
    };
    if (state.bRequiresInitialization) {
        data.Base = PickAmbientState(*this, component);
        pickNext();
        state.bRequiresInitialization = 0;
    }
    ApplyAmbientState(*this, component, data.Base);
    if (data.SlotIndex < SoundSlots.Num()) {
        component->CurrentVolume *= SoundSlots(data.SlotIndex).VolumeScale;
        component->CurrentPitch *= SoundSlots(data.SlotIndex).PitchScale;
    }
    component->CurrentNotifyBufferFinishedHook = this;
    component->bFinished = 0;
    if (component->PlaybackTime < data.NextSoundTime || data.SlotIndex >= SoundSlots.Num())
        return;
    if (USoundNodeWave* const wave = SoundSlots(data.SlotIndex).Wave)
        wave->ParseNodes(this, data.SlotIndex, component, waves);
    else
        pickNext();
}

// 824709d0
void USoundNodeAmbientNonLoop::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    for (INT i = 0; i < SoundSlots.Num(); i++)
        if (SoundSlots(i).Wave)
            SoundSlots(i).Wave->GetNodes(component, nodes);
}

// 82470ac8
void USoundNodeAmbientNonLoop::NotifyWaveInstanceFinished(FWaveInstance* wave)
{
    UAudioComponent* const component = wave->AudioComponent;
    FAmbientNonLoopState& state = GetState<FAmbientNonLoopState>(component, this).Data;
    state.Base = PickAmbientState(*this, component);
    state.NextSoundTime = component->PlaybackTime + GetValue(DelayTime, 0.f, component);
    wave->bIsFinished = 0;
    state.SlotIndex = PickNextSlot();
}

// 8246e800
void USoundNodeMixer::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    component->CurrentUseSeamlessLooping = 0;
    for (INT i = 0; i < ChildNodes.Num(); i++) {
        if (!ChildNodes(i))
            continue;
        const FSavedSound saved(component);
        component->CurrentVolume *= InputVolume(i);
        ChildNodes(i)->ParseNodes(this, i, component, waves);
    }
}

// 82471380
void USoundNodeMixer::CreateStartingConnectors()
{
    InsertChildNode(ChildNodes.Num());
    InsertChildNode(ChildNodes.Num());
}

// 824718f0
void USoundNodeMixer::InsertChildNode(INT index)
{
    Super::InsertChildNode(index);
    InputVolume.InsertItem(1.f, index);
}

// 82471958
void USoundNodeMixer::RemoveChildNode(INT index)
{
    Super::RemoveChildNode(index);
    InputVolume.Remove(index);
}

// 8246ebe8: every input is heard between two distances, it comes up over the first range and goes down over the second
void USoundNodeDistanceCrossFade::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    component->CurrentUseSeamlessLooping = 0;
    for (INT i = 0; i < ChildNodes.Num(); i++) {
        if (!ChildNodes(i))
            continue;
        const FSavedSound saved(component);
        const FDistanceDatum& input = CrossFadeInput(i);
        const FRadii fadeIn = GetRange(input.FadeInDistance), fadeOut = GetRange(input.FadeOutDistance);
        const FLOAT distance = DistanceToListener(component);
        FLOAT volume = 0.f;
        // the far end belongs to the next part: a range of no length would be 0 / 0
        if (distance >= fadeIn.MinRadius && distance < fadeIn.MaxRadius)
            volume = (distance - fadeIn.MinRadius) / (fadeIn.MaxRadius - fadeIn.MinRadius) * input.Volume;
        else if (distance >= fadeOut.MinRadius && distance < fadeOut.MaxRadius)
            volume = (1.f - (distance - fadeOut.MinRadius) / (fadeOut.MaxRadius - fadeOut.MinRadius)) * input.Volume;
        else if (distance >= fadeIn.MaxRadius && distance <= fadeOut.MinRadius)
            volume = input.Volume;
        component->CurrentVolume *= volume;
        ChildNodes(i)->ParseNodes(this, i, component, waves);
    }
}

void USoundNodeDistanceCrossFade::CreateStartingConnectors()
{
    InsertChildNode(ChildNodes.Num());
    InsertChildNode(ChildNodes.Num());
}

// 8246ee70
void USoundNodeDistanceCrossFade::InsertChildNode(INT index)
{
    Super::InsertChildNode(index);
    CrossFadeInput.InsertItem(FDistanceDatum{}, index);
    FDistanceDatum& input = CrossFadeInput(index);
    const auto makeDistribution = [this] { return static_cast<UDistributionFloat*>(StaticConstructObject(UDistributionFloatUniform::StaticClass(), this)); };
    input.FadeInDistance.Distribution = makeDistribution();
    input.FadeOutDistance.Distribution = makeDistribution();
    input.Volume = 1.f;
}

// 8246ef70
void USoundNodeDistanceCrossFade::RemoveChildNode(INT index)
{
    Super::RemoveChildNode(index);
    CrossFadeInput.Remove(index);
}

// 82470d50: the component may bring a wave of its own
void USoundNodeWaveParam::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    USoundNodeWave* wave = nullptr;
    component->GetWaveParameter(WaveParameterName, wave);
    if (wave)
        wave->ParseNodes(this, -1, component, waves);
    else
        Super::ParseNodes(parent, childIndex, component, waves);
}

// 82470dd8
void USoundNodeWaveParam::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes)
{
    nodes.AddItem(this);
    USoundNodeWave* wave = nullptr;
    component->GetWaveParameter(WaveParameterName, wave);
    if (wave)
        wave->GetNodes(component, nodes);
    else
        Super::GetNodes(component, nodes);
}

// 82470f88: one input by its weight. without replacement no input comes twice before all have played
void USoundNodeRandom::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<INT>& state = GetState<INT>(component, this);
    component->CurrentUseSeamlessLooping = 0;
    if (bRandomizeWithoutReplacement)
        MatchNumber(HasBeenUsed, ChildNodes.Num());
    if (state.bRequiresInitialization) {
        const auto isOpen = [this](INT i) { return !bRandomizeWithoutReplacement || HasBeenUsed(i) != 1; };
        state.Data = 0;
        FLOAT total = 0.f;
        for (INT i = 0; i < Weights.Num(); i++)
            if (isOpen(i))
                total += Weights(i);
        FLOAT choice = static_cast<FLOAT>(appRand()) * total * (1.f / 32767.f);
        for (INT i = 0; i < ChildNodes.Num() && i < Weights.Num(); i++) {
            if (isOpen(i) && choice <= Weights(i)) {
                if (bRandomizeWithoutReplacement) {
                    HasBeenUsed(i) = 1;
                    NumRandomUsed++;
                }
                state.Data = i;
                break;
            }
            // those that have played count here as well
            choice -= Weights(i);
        }
        state.bRequiresInitialization = 0;
    }
    if (bRandomizeWithoutReplacement && HasBeenUsed.Num() > 0 && NumRandomUsed >= HasBeenUsed.Num()) {
        for (INT i = 0; i < HasBeenUsed.Num(); i++)
            HasBeenUsed(i) = 0;
        HasBeenUsed(state.Data) = 1;
        NumRandomUsed = 1;
    }
    const INT index = state.Data;
    if (index < ChildNodes.Num() && ChildNodes(index))
        ChildNodes(index)->ParseNodes(this, index, component, waves);
}

// 82471268, 82471b50: the one input that plays
static void GetNodesOfPlayingInput(USoundNode* node, UAudioComponent* component, TArray<USoundNode*>& nodes)
{
    const TNodeState<INT>& state = GetState<INT>(component, node);
    if (state.bRequiresInitialization)
        return;
    nodes.AddItem(node);
    const INT index = state.Data;
    if (index < node->ChildNodes.Num() && node->ChildNodes(index))
        node->ChildNodes(index)->GetNodes(component, nodes);
}
void USoundNodeRandom::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes) { GetNodesOfPlayingInput(this, component, nodes); }
void USoundNodeConcatenator::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes) { GetNodesOfPlayingInput(this, component, nodes); }

void USoundNodeRandom::CreateStartingConnectors()
{
    InsertChildNode(ChildNodes.Num());
    InsertChildNode(ChildNodes.Num());
}

// 824713d8
void USoundNodeRandom::InsertChildNode(INT index)
{
    MatchNumber(Weights, ChildNodes.Num());
    MatchNumber(HasBeenUsed, ChildNodes.Num());
    Weights.InsertItem(1.f, index);
    HasBeenUsed.InsertItem(0, index);
    Super::InsertChildNode(index);
}

// 82471468
void USoundNodeRandom::RemoveChildNode(INT index)
{
    MatchNumber(Weights, ChildNodes.Num());
    MatchNumber(HasBeenUsed, ChildNodes.Num());
    Weights.Remove(index);
    HasBeenUsed.Remove(index);
    Super::RemoveChildNode(index);
}

// 824714f0
void USoundNodeDelay::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<FDelayState>& state = GetState<FDelayState>(component, this);
    component->CurrentUseSeamlessLooping = 0;
    if (state.bRequiresInitialization) {
        state.Data = {GetValue(DelayDuration, 0.f, component), GetTimeSeconds()};
        state.bRequiresInitialization = 0;
    }
    if (GetTimeSeconds() - state.Data.StartTime >= state.Data.Delay)
        Super::ParseNodes(parent, childIndex, component, waves);
    else
        component->bFinished = 0;
}

// 82471650
FLOAT USoundNodeDelay::GetDuration()
{
    const FLOAT duration = ChildNodes(0) ? ChildNodes(0)->GetDuration() : 0.f;
    return GetMaxValue(DelayDuration) + duration;
}

// 824716f8
UBOOL USoundNodeConcatenator::IsFinished(UAudioComponent* component) { return GetState<INT>(component, this).Data >= ChildNodes.Num(); }

// 824717b8
void USoundNodeConcatenator::NotifyWaveInstanceFinished(FWaveInstance* wave)
{
    INT& index = GetState<INT>(wave->AudioComponent, this).Data;
    wave->bIsFinished = 0;
    index++;
}

// 82471878
FLOAT USoundNodeConcatenator::GetDuration()
{
    FLOAT duration = 0.f;
    for (INT i = 0; i < ChildNodes.Num(); i++)
        if (ChildNodes(i))
            duration += ChildNodes(i)->GetDuration();
    return duration;
}

// 824719b8: the inputs play one after another, the last one ends without a call
void USoundNodeConcatenator::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<INT>& state = GetState<INT>(component, this);
    if (state.bRequiresInitialization) {
        state.Data = 0;
        state.bRequiresInitialization = 0;
    }
    const INT index = state.Data;
    if (index >= ChildNodes.Num())
        return;
    component->CurrentUseSeamlessLooping = 0;
    if (index < ChildNodes.Num() - 1)
        component->CurrentNotifyBufferFinishedHook = this;
    if (!ChildNodes(index))
        return;
    const FSavedSound saved(component);
    component->CurrentVolume *= InputVolume(index);
    ChildNodes(index)->ParseNodes(this, index, component, waves);
}

void USoundNodeConcatenator::CreateStartingConnectors()
{
    InsertChildNode(ChildNodes.Num());
    InsertChildNode(ChildNodes.Num());
}
void USoundNodeConcatenator::InsertChildNode(INT index)
{
    Super::InsertChildNode(index);
    InputVolume.InsertItem(1.f, index);
}
void USoundNodeConcatenator::RemoveChildNode(INT index)
{
    Super::RemoveChildNode(index);
    InputVolume.Remove(index);
}

// 82472000: the first wave for adults when those are allowed, or the first other one
void USoundNodeMature::ParseNodes(USoundNode* parent, INT childIndex, UAudioComponent* component, TArray<FWaveInstance*>& waves)
{
    TNodeState<INT>& state = GetState<INT>(component, this);
    component->CurrentUseSeamlessLooping = 0;
    if (state.bRequiresInitialization) {
        state.bRequiresInitialization = 0;
        INT firstMature = -1, firstOther = -1;
        for (INT i = 0; i < ChildNodes.Num(); i++)
            if (const USoundNodeWave* const wave = Cast<USoundNodeWave>(ChildNodes(i))) {
                INT& first = wave->bMature ? firstMature : firstOther;
                if (first == -1)
                    first = i;
            }
        state.Data = GEngine->bAllowMatureLanguage && firstMature != -1 ? firstMature : firstOther;
    }
    const INT index = state.Data;
    if (index >= 0 && index < ChildNodes.Num() && ChildNodes(index))
        ChildNodes(index)->ParseNodes(this, index, component, waves);
}
void USoundNodeMature::GetNodes(UAudioComponent* component, TArray<USoundNode*>& nodes) { GetNodesOfPlayingInput(this, component, nodes); }
