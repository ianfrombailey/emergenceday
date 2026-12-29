// the tracks of a matinee that are made of single keys: camera cuts, events, animations, sounds and faces.
#include <algorithm>
#include <cstdlib>
#include <vector>

#include "UnAudio.h"
#include "UnInterpKeys.h"
#include "EngineNames.h"
#include "UnWorld.h"
#include "UnAnimUnwritten.h"
#include "UnInterpCurve.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"

// 8240c700, 8240c960: a position in a sequence that does not loop, its end lies a little behind the last frame
static FLOAT ClampAnimPosition(FLOAT position, const UAnimSequence* sequence, const FAnimControlTrackKey& key)
{
    const FLOAT end = (sequence->SequenceLength - key.AnimEndOffset) + 0.0001f;
    return position >= 0.f ? (position >= end ? end : position) : 0.f;
}

// 824083e0
INT UInterpTrackEvent::GetNumKeyframes() { return EventTrack.Num(); }
// 8240aed0
void UInterpTrackEvent::GetTimeRange(FLOAT& startTime, FLOAT& endTime)
{
    startTime = GetTrackKeyTime(EventTrack, 0);
    endTime = GetTrackKeyTime(EventTrack, EventTrack.Num() - 1);
}
// 8240af20
FLOAT UInterpTrackEvent::GetKeyframeTime(INT keyIndex) { return GetTrackKeyTime(EventTrack, keyIndex); }
// 8240af58
INT UInterpTrackEvent::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    return SetTrackKeyTime(EventTrack, keyIndex, newTime, bUpdateOrder);
}
// 8240b050
void UInterpTrackEvent::RemoveKeyframe(INT keyIndex) { RemoveTrackKey(EventTrack, keyIndex); }
// 8240b080
INT UInterpTrackEvent::DuplicateKeyframe(INT keyIndex, FLOAT newTime) { return DuplicateTrackKey(EventTrack, keyIndex, newTime); }
// 8240b168
UBOOL UInterpTrackEvent::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    return GetClosestTrackKey(EventTrack, position, ignoreKeys, snapPosition);
}

// 824083e0
INT UInterpTrackDirector::GetNumKeyframes() { return CutTrack.Num(); }
// 8240b540
void UInterpTrackDirector::GetTimeRange(FLOAT& startTime, FLOAT& endTime)
{
    startTime = GetTrackKeyTime(CutTrack, 0);
    endTime = GetTrackKeyTime(CutTrack, CutTrack.Num() - 1);
}
// 8240b588
FLOAT UInterpTrackDirector::GetKeyframeTime(INT keyIndex) { return GetTrackKeyTime(CutTrack, keyIndex); }
// 8240b5b8
INT UInterpTrackDirector::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    return SetTrackKeyTime(CutTrack, keyIndex, newTime, bUpdateOrder);
}
// 8240b6e0
void UInterpTrackDirector::RemoveKeyframe(INT keyIndex) { RemoveTrackKey(CutTrack, keyIndex); }
// 8240b710
INT UInterpTrackDirector::DuplicateKeyframe(INT keyIndex, FLOAT newTime) { return DuplicateTrackKey(CutTrack, keyIndex, newTime); }
// 8240b808
UBOOL UInterpTrackDirector::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    return GetClosestTrackKey(CutTrack, position, ignoreKeys, snapPosition);
}

// 8240e338
INT UInterpTrackFaceFX::GetNumKeyframes() { return FaceFXSeqs.Num(); }
// 8240e340
void UInterpTrackFaceFX::GetTimeRange(FLOAT& startTime, FLOAT& endTime)
{
    startTime = GetTrackKeyTime(FaceFXSeqs, 0);
    endTime = GetTrackKeyTime(FaceFXSeqs, FaceFXSeqs.Num() - 1);
}
// 8240e388
FLOAT UInterpTrackFaceFX::GetKeyframeTime(INT keyIndex) { return GetTrackKeyTime(FaceFXSeqs, keyIndex); }
// 8240e3b8
INT UInterpTrackFaceFX::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    return SetTrackKeyTime(FaceFXSeqs, keyIndex, newTime, bUpdateOrder);
}
// 8240e4d8
void UInterpTrackFaceFX::RemoveKeyframe(INT keyIndex) { RemoveTrackKey(FaceFXSeqs, keyIndex); }
// 8240e500
INT UInterpTrackFaceFX::DuplicateKeyframe(INT keyIndex, FLOAT newTime) { return DuplicateTrackKey(FaceFXSeqs, keyIndex, newTime); }

// 8240c0e8
INT UInterpTrackAnimControl::GetNumKeyframes() { return AnimSeqs.Num(); }
// 8240c0f0
void UInterpTrackAnimControl::GetTimeRange(FLOAT& startTime, FLOAT& endTime)
{
    startTime = GetTrackKeyTime(AnimSeqs, 0);
    endTime = GetTrackKeyTime(AnimSeqs, AnimSeqs.Num() - 1);
}
// 8240c138
FLOAT UInterpTrackAnimControl::GetKeyframeTime(INT keyIndex) { return GetTrackKeyTime(AnimSeqs, keyIndex); }
// 8240c168
INT UInterpTrackAnimControl::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    return SetTrackKeyTime(AnimSeqs, keyIndex, newTime, bUpdateOrder);
}
// 8240c2a8
void UInterpTrackAnimControl::RemoveKeyframe(INT keyIndex) { RemoveTrackKey(AnimSeqs, keyIndex); }
// 8240c2d8
INT UInterpTrackAnimControl::DuplicateKeyframe(INT keyIndex, FLOAT newTime) { return DuplicateTrackKey(AnimSeqs, keyIndex, newTime); }

// 8240cf98
INT UInterpTrackSound::GetNumKeyframes() { return Sounds.Num(); }
// 8240cfa0
void UInterpTrackSound::GetTimeRange(FLOAT& startTime, FLOAT& endTime)
{
    startTime = GetTrackKeyTime(Sounds, 0);
    endTime = GetTrackKeyTime(Sounds, Sounds.Num() - 1);
}
// 8240cfe8
FLOAT UInterpTrackSound::GetKeyframeTime(INT keyIndex) { return GetTrackKeyTime(Sounds, keyIndex); }
// 8240d018
INT UInterpTrackSound::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    return SetTrackKeyTime(Sounds, keyIndex, newTime, bUpdateOrder);
}
// 8240d150
void UInterpTrackSound::RemoveKeyframe(INT keyIndex) { RemoveTrackKey(Sounds, keyIndex); }
// 8240d180
INT UInterpTrackSound::DuplicateKeyframe(INT keyIndex, FLOAT newTime) { return DuplicateTrackKey(Sounds, keyIndex, newTime); }

// 8240b220
INT UInterpTrackEvent::AddKeyframe(FLOAT time, UInterpTrackInst*) { return InsertTrackKey(EventTrack, FEventTrackKey{}, time); }

// 8240b2b8: gives an impulse to every output of the action whose event lies between the last position and this one
void UInterpTrackEvent::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump)
{
    auto* const inst = static_cast<UInterpTrackInstEvent*>(trackInst);
    USeqAct_Interp* const action = GetTrackAction(trackInst);
    const UBOOL reverse = action->bReversePlayback;
    const UBOOL jumpFires = !bJump || (bFireEventsWhenJumpingForwards && !reverse);
    // the first and the last key lie on the ends, a small step past them takes them in
    FLOAT low, high;
    if (reverse) {
        low = newPosition == 0.f ? newPosition - 0.0001f : newPosition;
        high = inst->LastUpdatePosition;
    } else {
        low = inst->LastUpdatePosition;
        high = newPosition == static_cast<UInterpData*>(Outer->Outer)->InterpLength ? newPosition + 0.0001f : newPosition;
    }
    if ((reverse ? bFireEventsWhenBackwards : bFireEventsWhenForwards) && jumpFires) {
        for (INT i = 0; i < EventTrack.Num(); i++) {
            const FLOAT time = EventTrack(i).Time;
            if (reverse ? !(low < time && time <= high) : !(low <= time && time < high))
                continue;
            const FString name = EventTrack(i).EventName.ToString();
            for (INT o = 0; o < action->OutputLinks.Num(); o++) {
                FSeqOpOutputLink& link = action->OutputLinks(o);
                if (appStricmp(*link.LinkDesc, *name) != 0)
                    continue;
                if (!link.bDisabled)
                    link.bHasImpulse = 1;
                break;
            }
        }
    }
    inst->LastUpdatePosition = newPosition;
}

static void ForgetTrackLine(const UInterpTrackInst* inst);
// 8240d910
void UInterpTrackInstEvent::InitTrackInst(UInterpTrack*) { LastUpdatePosition = GetTrackAction(this)->Position; }
void UInterpTrackInstAnimControl::InitTrackInst(UInterpTrack*) { LastUpdatePosition = GetTrackAction(this)->Position; }
void UInterpTrackInstSound::InitTrackInst(UInterpTrack*)
{
    LastUpdatePosition = GetTrackAction(this)->Position;
    ForgetTrackLine(this);
}

void APlayerController::eventNotifyDirectorControl(UBOOL bNowControlling)
{
    struct {
        BITFIELD bNowControlling : 1;
    } parms{};
    parms.bNowControlling = bNowControlling != 0;
    ProcessEvent(FindFunctionChecked(ENGINE_NotifyDirectorControl), &parms);
}

// 8240b8c0
INT UInterpTrackDirector::AddKeyframe(FLOAT time, UInterpTrackInst*) { return InsertTrackKey(CutTrack, FDirectorTrackCut{}, time); }

// 8240bb50: the group whose view is shown, that of the director before the first cut
FName UInterpTrackDirector::GetViewedGroupName(FLOAT time, FLOAT& cutTime, FLOAT& transitionTime)
{
    if (CutTrack.Num() > 0 && CutTrack(0).Time < time) {
        INT cut = 0;
        while (cut + 1 < CutTrack.Num() && !(time < CutTrack(cut + 1).Time))
            cut++;
        cutTime = CutTrack(cut).Time;
        transitionTime = CutTrack(cut).TransitionTime;
        return CutTrack(cut).TargetCamGroup;
    }
    cutTime = 0.f;
    transitionTime = 0.f;
    return static_cast<UInterpGroup*>(Outer)->GroupName;
}

// 8240b958: gives the player the view of the group of the cut, and his own view back when there is none
void UInterpTrackDirector::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    auto* const inst = static_cast<UInterpTrackInstDirector*>(trackInst);
    auto* const player = Cast<APlayerController>(GetTrackActor(trackInst));
    if (!player)
        return;
    const auto* group = static_cast<UInterpGroupInst*>(trackInst->Outer);
    FLOAT cutTime, transitionTime;
    const FName viewed = GetViewedGroupName(newPosition, cutTime, transitionTime);
    if (viewed != group->Group->GroupName)
        group = GetTrackAction(trackInst)->FindFirstGroupInstByName(viewed);
    AActor* const current = player->GetViewTarget();
    AActor* const target = group && group->GroupActor && !group->GroupActor->bDeleteMe ? group->GroupActor : nullptr;
    if (!target || target == player) {
        if (inst->OldViewTarget) {
            if (!inst->OldViewTarget->IsPendingKill())
                player->SetViewTarget(inst->OldViewTarget, transitionTime);
            player->eventNotifyDirectorControl(0);
            inst->OldViewTarget = nullptr;
        }
    } else if (current != target) {
        if (!inst->OldViewTarget) {
            inst->OldViewTarget = current;
            player->eventNotifyDirectorControl(1);
        }
        player->SetViewTarget(target, transitionTime);
    }
}

// 8240bc40
void UInterpTrackInstDirector::TermTrackInst(UInterpTrack*)
{
    if (auto* const player = Cast<APlayerController>(GetTrackActor(this))) {
        if (OldViewTarget && !OldViewTarget->IsPendingKill() && player->GetViewTarget() != OldViewTarget)
            player->SetViewTarget(OldViewTarget, 0.f);
        player->eventNotifyDirectorControl(0);
    }
    OldViewTarget = nullptr;
}

void AActor::eventSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies)
{
    struct {
        FName SlotName;
        INT ChannelIndex;
        FName InAnimSeqName;
        FLOAT InPosition;
        BITFIELD bFireNotifies : 1;
    } parms{};
    parms.SlotName = slotName;
    parms.ChannelIndex = channelIndex;
    parms.InAnimSeqName = inAnimSeqName;
    parms.InPosition = inPosition;
    parms.bFireNotifies = bFireNotifies != 0;
    ProcessEvent(FindFunctionChecked(ENGINE_SetAnimPosition), &parms);
}

// 8240c3f0
INT UInterpTrackAnimControl::AddKeyframe(FLOAT time, UInterpTrackInst*)
{
    FAnimControlTrackKey key{};
    key.AnimPlayRate = 1.f;
    return InsertTrackKey(AnimSeqs, key, time);
}

// 8240c678: the last set of the group that has the sequence wins
UAnimSequence* UInterpTrackAnimControl::FindAnimSequenceFromName(FName name)
{
    if (name == NAME_None)
        return nullptr;
    const auto& sets = static_cast<UInterpGroup*>(Outer)->GroupAnimSets;
    for (INT i = sets.Num() - 1; i >= 0; i--)
        if (UAnimSequence* const sequence = sets(i) ? sets(i)->FindAnimSequence(name) : nullptr)
            return sequence;
    return nullptr;
}

// 8240cec8: how many tracks with the same slot stand before this one in the group
INT UInterpTrackAnimControl::CalcChannelIndex()
{
    const auto* const group = static_cast<UInterpGroup*>(Outer);
    INT channel = 0;
    for (INT i = 0; i < group->InterpTracks.Num(); i++) {
        const auto* const track = Cast<UInterpTrackAnimControl>(group->InterpTracks(i));
        if (track == this)
            return channel;
        if (track && track->SlotName == SlotName)
            channel++;
    }
    return 0;
}

// 8240c700: the sequence that plays at a time, and where in it
void UInterpTrackAnimControl::GetAnimForTime(FLOAT time, FName& sequenceName, FLOAT& position)
{
    if (AnimSeqs.Num() == 0) {
        sequenceName = NAME_None;
        position = 0.f;
        return;
    }
    if (time < AnimSeqs(0).StartTime) {
        sequenceName = AnimSeqs(0).AnimSeqName;
        position = AnimSeqs(0).AnimStartOffset;
        return;
    }
    INT i = 0;
    while (i + 1 < AnimSeqs.Num() && !(time < AnimSeqs(i + 1).StartTime))
        i++;
    const FAnimControlTrackKey& key = AnimSeqs(i);
    sequenceName = key.AnimSeqName;
    position = (time - key.StartTime) * key.AnimPlayRate;
    const UAnimSequence* const sequence = FindAnimSequenceFromName(key.AnimSeqName);
    if (!sequence)
        return;
    if (key.bLooping) {
        const FLOAT length = SelectMax(sequence->SequenceLength - (key.AnimStartOffset + key.AnimEndOffset), 0.01f);
        position = key.AnimStartOffset + std::fmod(position, length);
    } else {
        position = ClampAnimPosition(position + key.AnimStartOffset, sequence, key);
    }
}

// 8240c4b0: the starts of the keys and the ends of their animations
UBOOL UInterpTrackAnimControl::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    if (AnimSeqs.Num() == 0)
        return 0;
    UBOOL found = 0;
    FLOAT closest = 0.f;
    FLOAT smallest = 3.4e38f;
    for (INT i = 0; i < AnimSeqs.Num(); i++) {
        if (ignoreKeys.FindItem(i) != -1)
            continue;
        const FAnimControlTrackKey& key = AnimSeqs(i);
        FLOAT end = key.StartTime;
        if (const UAnimSequence* const sequence = FindAnimSequenceFromName(key.AnimSeqName))
            end += SelectMax((sequence->SequenceLength - (key.AnimEndOffset + key.AnimStartOffset)) / key.AnimPlayRate, 0.01f);
        if (i + 1 < AnimSeqs.Num() && ignoreKeys.FindItem(i + 1) == -1 && AnimSeqs(i + 1).StartTime < end)
            end = AnimSeqs(i + 1).StartTime;
        for (const FLOAT time : {key.StartTime, end}) {
            if (std::fabs(time - position) < smallest) {
                smallest = std::fabs(time - position);
                closest = time;
                found = 1;
            }
        }
    }
    snapPosition = closest;
    return found;
}

// 8240c8c0
void UInterpTrackAnimControl::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst)
{
    AActor* const actor = GetTrackActor(trackInst);
    if (!actor)
        return;
    const INT channel = CalcChannelIndex();
    FName name;
    FLOAT position;
    GetAnimForTime(newPosition, name, position);
    if (name != NAME_None)
        actor->PreviewSetAnimPosition(SlotName, channel, name, position);
}

// 8240c960: walks over every key between the last position and this one, so that no notify of an animation is lost
void UInterpTrackAnimControl::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump)
{
    AActor* const actor = GetTrackActor(trackInst);
    if (!actor)
        return;
    auto* const inst = static_cast<UInterpTrackInstAnimControl*>(trackInst);
    const INT channel = CalcChannelIndex();
    if (AnimSeqs.Num() == 0 || newPosition <= inst->LastUpdatePosition || bJump) {
        FName name;
        FLOAT position;
        GetAnimForTime(newPosition, name, position);
        actor->eventSetAnimPosition(SlotName, channel, name, position, 0);
        inst->LastUpdatePosition = newPosition;
        return;
    }

    const auto findKey = [this](FLOAT time) {
        INT i = -1;
        while (i + 1 < AnimSeqs.Num() && !(time < AnimSeqs(i + 1).StartTime))
            i++;
        return i;
    };
    const INT first = findKey(inst->LastUpdatePosition);
    const INT last = findKey(newPosition);
    for (INT i = first; i <= last; i++) {
        if (i == -1) {
            actor->eventSetAnimPosition(SlotName, channel, AnimSeqs(0).AnimSeqName, AnimSeqs(0).AnimStartOffset, 0);
            continue;
        }
        const FAnimControlTrackKey& key = AnimSeqs(i);
        const FLOAT from = i == first ? inst->LastUpdatePosition : key.StartTime;
        const FLOAT to = i == last ? newPosition : AnimSeqs(i + 1).StartTime;
        const UAnimSequence* const sequence = FindAnimSequenceFromName(key.AnimSeqName);
        FLOAT position = (to - key.StartTime) * key.AnimPlayRate + key.AnimStartOffset;
        if (sequence && key.bLooping) {
            const FLOAT length =
                SelectMax((sequence->SequenceLength - (key.AnimEndOffset + key.AnimStartOffset)) / key.AnimPlayRate, 0.01f);
            const FLOAT scale = 1.f / length;
            const FLOAT start = (from - key.StartTime) * key.AnimPlayRate + key.AnimStartOffset;
            const INT rounds = static_cast<INT>(std::floor(position * scale)) - static_cast<INT>(std::floor(start * scale));
            for (INT r = 0; r < rounds; r++) {
                actor->eventSetAnimPosition(SlotName, channel, key.AnimSeqName, sequence->SequenceLength - key.AnimEndOffset + 0.0001f, 1);
                actor->eventSetAnimPosition(SlotName, channel, key.AnimSeqName, key.AnimStartOffset, 0);
            }
            position = std::fmod((to - key.StartTime) * key.AnimPlayRate, length) + key.AnimStartOffset;
        } else if (sequence) {
            position = ClampAnimPosition(position, sequence, key);
        }
        actor->eventSetAnimPosition(SlotName, channel, key.AnimSeqName, position, 1);
        if (i != last)
            actor->eventSetAnimPosition(SlotName, channel, AnimSeqs(i + 1).AnimSeqName, AnimSeqs(i + 1).AnimStartOffset, 0);
    }
    inst->LastUpdatePosition = newPosition;
}

// port: the lines of a cutscene. a key that is passed late starts its line late, by up to the longest frame and the delay of the output,
// and the next key of the same speaker cut that line off. here the line gets the time its own key gives it, and the next one waits for
// it. the wait has a limit, so that the scene does not run away from its sound. EDAY_LINE_CUTS=1: each key at its time, as on the disc
namespace {

// (a face's voice is its actor's own and cannot go on beside the next, so that one waits longer)
constexpr FLOAT LongestWait = 1.5f, LongestFaceWait = 4.f, SmallWait = 0.03f;

bool AreLinesCut()
{
    static const bool cuts = std::getenv("EDAY_LINE_CUTS") != nullptr;
    return cuts;
}

// where a sound or face track is with its lines
struct FTrackLine {
    const UInterpTrackInst* Inst = nullptr;
    INT Key = -1;             // the last one that was started
    FLOAT StartedAt = 0.f;    // position of the matinee then
    bool bHeard = false;      // its voice was seen playing
    bool bWaits = false;      // the next one is due
    bool bBehind = false;     // more keys were passed while one waited: they are taken one after the other
    bool bJumped = false;     // the scene jumped (it was skipped, or began again): nothing is waited for
};
std::vector<FTrackLine> TrackLines;

// a line that goes on after its matinee has ended. compared with what plays, never followed
struct FLeftLine {
    const UAudioComponent* Component;
    const AActor* Speaker;
    const USoundCue* Cue;
};
std::vector<FLeftLine> LeftLines;

FTrackLine* FindLine(const UInterpTrackInst* inst)
{
    for (FTrackLine& line : TrackLines)
        if (line.Inst == inst)
            return &line;
    return nullptr;
}
void ForgetLine(const UInterpTrackInst* inst)
{
    TrackLines.erase(std::remove_if(TrackLines.begin(), TrackLines.end(), [inst](const FTrackLine& line) { return line.Inst == inst; }), TrackLines.end());
}

// what a speaker still says from a matinee that is over
FLOAT GetLeftLine(const AActor* speaker)
{
    FLOAT left = 0.f;
    for (size_t i = LeftLines.size(); i-- > 0;) {
        const FLeftLine& line = LeftLines[i];
        const FSpokenLine spoken = GetSpokenLine(line.Component);
        if (!spoken.bSpeaks || line.Component->SoundCue != line.Cue)
            LeftLines.erase(LeftLines.begin() + static_cast<std::ptrdiff_t>(i));
        else if (speaker && line.Speaker == speaker)
            left = std::max(left, spoken.Left);
    }
    return left;
}

// how long the line that plays has to go on to be heard as far as its key lets it: to its end, or to the next key when that is meant to cut
FLOAT GetTimeNeeded(FTrackLine& line, const UAudioComponent* component, FLOAT room, FLOAT position, bool bFace)
{
    if (line.bJumped || line.Key < 0 || !component)
        return 0.f;
    const FSpokenLine spoken = GetSpokenLine(component);
    if (spoken.bSpeaks) {
        line.bHeard = true;
        return std::min(spoken.Left, room - spoken.Played);
    }
    // a face starts its sound with its next pose
    constexpr FLOAT longestStart = 0.5f;
    return bFace && !line.bHeard && component->SoundCue && position - line.StartedAt < longestStart ? room : 0.f;
}

// whether the line of a key that was passed may begin
bool MayBegin(FTrackLine& line, const UAudioComponent* component, const AActor* speaker, FLOAT needed, FLOAT late, bool bFace)
{
    needed = std::max(needed, GetLeftLine(speaker));
    if (needed > SmallWait && late < (bFace ? LongestFaceWait : LongestWait)) {
        line.bWaits = true;
        return false;
    }
    if (line.bWaits)
        GLog->Logf(TEXT("matinee line waited: %.2f s after its key, for %s of %s%s"), late,
                   component && component->SoundCue ? *component->SoundCue->GetName() : TEXT("a line"), speaker ? *speaker->GetName() : TEXT("nobody"),
                   needed > SmallWait ? bFace ? TEXT(", which is cut: the limit") : TEXT(", which goes on under it: the limit") : TEXT(""));
    line.bWaits = false;
    return true;
}
void NoteBegun(FTrackLine& line, INT key, INT current, FLOAT position)
{
    line.Key = key;
    line.StartedAt = position;
    line.bHeard = line.bWaits = line.bJumped = false;
    line.bBehind = key < current;
}
void NoteJump(const UInterpTrackInst* inst, INT key, FLOAT position)
{
    if (FTrackLine* const line = FindLine(inst)) {
        NoteBegun(*line, key, key, position);
        line->bJumped = true;
    }
}
// the key to start when the position has passed `current`
INT GetNextKey(const FTrackLine& line, INT current) { return line.bWaits || line.bBehind ? line.Key + 1 : current; }

// the matinee is over and not left early
bool IsAtEnd(const UInterpTrackInst* inst)
{
    constexpr FLOAT nearly = 0.001f;
    const USeqAct_Interp* const action = GetTrackAction(inst);
    return action->InterpData && action->Position >= action->InterpData->InterpLength - nearly;
}
FLOAT GetPlayRate(const UInterpTrackInst* inst) { return std::max(GetTrackAction(inst)->PlayRate, 0.01f); }
FLOAT GetEnd(const UInterpTrackInst* inst)
{
    const UInterpData* const data = GetTrackAction(inst)->InterpData;
    return data ? data->InterpLength : 0.f;
}

// lets a line go on after its matinee, for as long as its key gave it
void LeaveLine(UAudioComponent* component, const AActor* speaker, FLOAT needed)
{
    const FLOAT left = GetSpokenLine(component).Left;
    constexpr FLOAT fade = 0.05f, small = 0.5f;
    if (needed < left - small) {
        component->FadeOutStartTime = component->PlaybackTime + needed;
        component->FadeOutStopTime = component->FadeOutStartTime + fade;
        component->FadeOutTargetVolume = 0.f;
    }
    LeftLines.push_back({component, speaker, component->SoundCue});
    GLog->Logf(TEXT("matinee line goes on: %s of %s, %.2f s after the end of its matinee"), component->SoundCue ? *component->SoundCue->GetName() : TEXT("a line"),
               speaker ? *speaker->GetName() : TEXT("nobody"), std::min(needed, left));
}

// the time a key gives its line: until the next key, or the end of the matinee
template<class TKey>
FLOAT GetRoom(const TArray<TKey>& keys, INT key, FLOAT TKey::*time, const UInterpTrackInst* inst)
{
    if (key < 0 || key >= keys.Num())
        return 0.f;
    return ((key + 1 < keys.Num() ? keys(key + 1).*time : GetEnd(inst)) - keys(key).*time) / GetPlayRate(inst);
}

} // namespace

static void ForgetTrackLine(const UInterpTrackInst* inst) { ForgetLine(inst); }

// 8240d308
INT UInterpTrackSound::AddKeyframe(FLOAT time, UInterpTrackInst*)
{
    FSoundTrackKey key{};
    key.Volume = 1.f;
    key.Pitch = 1.f;
    return InsertTrackKey(Sounds, key, time);
}

// 8240d898
void UInterpTrackSound::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) { UpdateTrack(newPosition, trackInst, 0); }
// 8240d8f8
void UInterpTrackSound::PreviewStopPlayback(UInterpTrackInst* trackInst)
{
    if (UAudioComponent* const component = static_cast<UInterpTrackInstSound*>(trackInst)->PlayAudioComp)
        component->Stop();
}

// 8240d608: starts the sound whose key was passed, and keeps volume and pitch on the curve
void UInterpTrackSound::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump)
{
    if (Sounds.Num() < 1)
        return;
    auto* const inst = static_cast<UInterpTrackInstSound*>(trackInst);
    AActor* const actor = GetTrackActor(trackInst);
    if (!(newPosition <= inst->LastUpdatePosition) && !bJump) {
        const auto findKey = [this](FLOAT time) {
            INT i = -1;
            while (i + 1 < Sounds.Num() && !(time <= Sounds(i + 1).Time))
                i++;
            return i;
        };
        INT previous = findKey(inst->LastUpdatePosition);
        INT current = findKey(newPosition);
        if (!AreLinesCut()) {
            FTrackLine* line = FindLine(inst);
            if (!line) {
                TrackLines.push_back({inst, previous});
                line = &TrackLines.back();
            }
            // (the key that plays stays the current one while the next waits)
            previous = line->Key;
            if (current > previous) {
                const INT next = GetNextKey(*line, current);
                const FLOAT late = (newPosition - Sounds(next).Time) / GetPlayRate(inst);
                const FLOAT needed = GetTimeNeeded(*line, inst->PlayAudioComp, GetRoom(Sounds, previous, &FSoundTrackKey::Time, inst), newPosition, false);
                if (MayBegin(*line, inst->PlayAudioComp, actor, needed, late, false)) {
                    // (at the limit the rest of the last line is said under the next one)
                    if (inst->PlayAudioComp && needed > SmallWait) {
                        LeaveLine(inst->PlayAudioComp, actor, needed);
                        inst->PlayAudioComp->bAutoDestroy = 1;
                        inst->PlayAudioComp = nullptr;
                    }
                    NoteBegun(*line, next, current, newPosition);
                    current = next;
                } else {
                    current = previous;
                }
            }
        }
        const FSoundTrackKey& key = Sounds(current == -1 ? 0 : current);
        FLOAT volume = key.Volume;
        FLOAT pitch = key.Pitch;
        if (VectorTrack.Points.Num() > 0) {
            const FVector scale = EvalCurve(VectorTrack, newPosition);
            volume *= scale.X;
            pitch *= scale.Y;
        }
        if (previous != current) {
            if (!inst->PlayAudioComp) {
                inst->PlayAudioComp = CreateAudioComponent(key.Sound, GWorld->Scene, actor, 0, 0);
                // without an actor, and in the group of the director, the sound has no place in the world
                if (inst->PlayAudioComp && (!actor || Outer->IsA(UInterpGroupDirector::StaticClass())))
                    inst->PlayAudioComp->bAllowSpatialization = 0;
            } else {
                inst->PlayAudioComp->Stop();
                inst->PlayAudioComp->SoundCue = key.Sound;
                inst->PlayAudioComp->VolumeMultiplier = volume;
                inst->PlayAudioComp->PitchMultiplier = pitch;
            }
            if (inst->PlayAudioComp)
                inst->PlayAudioComp->Play();
        }
        if (inst->PlayAudioComp) {
            inst->PlayAudioComp->VolumeMultiplier = volume;
            inst->PlayAudioComp->PitchMultiplier = pitch;
            inst->PlayAudioComp->SubtitlePriority = bSuppressSubtitles ? 0.f : 10000.f;
        }
    } else if (bJump || newPosition < inst->LastUpdatePosition) {
        INT key = -1;
        while (key + 1 < Sounds.Num() && !(newPosition <= Sounds(key + 1).Time))
            key++;
        NoteJump(inst, key, newPosition);
    }
    inst->LastUpdatePosition = newPosition;
}

// 8240d928
void UInterpTrackInstSound::TermTrackInst(UInterpTrack* track)
{
    if (FTrackLine* const line = FindLine(this)) {
        const UInterpTrackSound& sound = *static_cast<UInterpTrackSound*>(track);
        AActor* const actor = GetTrackActor(this);
        const bool bEnds = IsAtEnd(this) && !line->bJumped;
        const FLOAT needed = bEnds ? GetTimeNeeded(*line, PlayAudioComp, GetRoom(sound.Sounds, line->Key, &FSoundTrackKey::Time, this), LastUpdatePosition, false) : 0.f;
        // the line that still waits is said over the rest of the last one
        const INT next = bEnds && (line->bWaits || line->bBehind) ? line->Key + 1 : sound.Sounds.Num();
        UAudioComponent* const last = PlayAudioComp;
        if (last && needed > SmallWait) {
            if (sound.bContinueSoundOnMatineeEnd)
                LeftLines.push_back({last, actor, last->SoundCue});
            else
                LeaveLine(last, actor, needed);
            last->bAutoDestroy = 1;
            PlayAudioComp = nullptr;
        }
        if (next < sound.Sounds.Num())
            if (UAudioComponent* const added = CreateAudioComponent(sound.Sounds(next).Sound, GWorld->Scene, actor, 1, 0)) {
                if (!actor || track->Outer->IsA(UInterpGroupDirector::StaticClass()))
                    added->bAllowSpatialization = 0;
                added->VolumeMultiplier = sound.Sounds(next).Volume;
                added->PitchMultiplier = sound.Sounds(next).Pitch;
                added->SubtitlePriority = sound.bSuppressSubtitles ? 0.f : 10000.f;
                LeftLines.push_back({added, actor, added->SoundCue});
            }
        ForgetLine(this);
    }
    if (!PlayAudioComp)
        return;
    if (PlayAudioComp->bWasPlaying && !PlayAudioComp->bFinished && static_cast<UInterpTrackSound*>(track)->bContinueSoundOnMatineeEnd) {
        PlayAudioComp->bAutoDestroy = 1;
    } else {
        PlayAudioComp->Stop();
        PlayAudioComp->DetachFromAny();
    }
    PlayAudioComp = nullptr;
}

// 8240d3d0: the starts and the ends of the sounds
UBOOL UInterpTrackSound::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    if (Sounds.Num() == 0)
        return 0;
    UBOOL found = 0;
    FLOAT closest = 0.f;
    FLOAT smallest = 3.4e38f;
    for (INT i = 0; i < Sounds.Num(); i++) {
        if (ignoreKeys.FindItem(i) != -1)
            continue;
        const FLOAT start = Sounds(i).Time;
        FLOAT end = Sounds(i).Sound ? start + Sounds(i).Sound->GetCueDuration() : start;
        if (i + 1 < Sounds.Num() && ignoreKeys.FindItem(i + 1) == -1 && Sounds(i + 1).Time < end)
            end = Sounds(i + 1).Time;
        for (const FLOAT time : {start, end}) {
            if (std::fabs(time - position) < smallest) {
                smallest = std::fabs(time - position);
                closest = time;
                found = 1;
            }
        }
    }
    snapPosition = closest;
    return found;
}

UFaceFXAsset* AActor::eventGetActorFaceFXAsset()
{
    struct {
        UFaceFXAsset* ReturnValue;
    } parms{};
    ProcessEvent(FindFunctionChecked(ENGINE_GetActorFaceFXAsset), &parms);
    return parms.ReturnValue;
}
void AActor::eventStopActorFaceFXAnim() { ProcessEvent(FindFunctionChecked(ENGINE_StopActorFaceFXAnim), nullptr); }
// 8240fd50
UBOOL AActor::eventPlayActorFaceFXAnim(UFaceFXAnimSet* animSet, const FString& groupName, const FString& seqName)
{
    struct {
        UFaceFXAnimSet* AnimSet;
        FString GroupName;
        FString SeqName;
        BITFIELD ReturnValue : 1;
    } parms{animSet, groupName, seqName, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_PlayActorFaceFXAnim), &parms);
    return parms.ReturnValue;
}

// 8240e610
INT UInterpTrackFaceFX::AddKeyframe(FLOAT time, UInterpTrackInst*) { return InsertTrackKey(FaceFXSeqs, FFaceFXTrackKey{}, time); }

static void MountAnimSets(UFaceFXAsset* asset, const TArray<UFaceFXAnimSet*>& sets)
{
    for (INT i = 0; asset && i < sets.Num(); i++)
        if (sets(i))
            asset->MountFaceFXAnimSet(sets(i));
}
// 8240eb78
void UInterpTrackFaceFX::PostEditChange(UProperty*) { MountAnimSets(CachedActorFXAsset, FaceFXAnimSets); }

// 8240e770: the last sequence that has started, and the time since then
void UInterpTrackFaceFX::GetSeqInfoForTime(FLOAT time, FString& groupName, FString& seqName, FLOAT& position)
{
    if (FaceFXSeqs.Num() == 0 || time < FaceFXSeqs(0).StartTime) {
        groupName = TEXT("");
        seqName = TEXT("");
        position = 0.f;
        return;
    }
    INT i = 0;
    while (i + 1 < FaceFXSeqs.Num() && !(time < FaceFXSeqs(i + 1).StartTime))
        i++;
    groupName = FaceFXSeqs(i).FaceFXGroupName;
    seqName = FaceFXSeqs(i).FaceFXSeqName;
    position = time - FaceFXSeqs(i).StartTime;
}

// 8240e888
void UInterpTrackFaceFX::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst)
{
    AActor* const actor = GetTrackActor(trackInst);
    if (!actor)
        return;
    if (GetTrackAction(trackInst)->bIsPlaying) {
        UpdateTrack(newPosition, trackInst, 0);
        actor->PreviewUpdateFaceFX(0, TEXT(""), TEXT(""), 0.f);
    } else {
        FString groupName, seqName;
        FLOAT position;
        GetSeqInfoForTime(newPosition, groupName, seqName, position);
        actor->PreviewUpdateFaceFX(1, groupName, seqName, position);
    }
}

// the sound of a face belongs to its actor, only an actor with a skeletal mesh has one
static UAudioComponent* GetFaceSound(AActor* actor)
{
    struct {
        UAudioComponent* ReturnValue;
    } parms{};
    actor->ProcessEvent(actor->FindFunctionChecked(ENGINE_GetFaceFXAudioComponent), &parms);
    return parms.ReturnValue;
}
static INT FindFaceKey(const TArray<FFaceFXTrackKey>& keys, FLOAT time)
{
    INT i = -1;
    while (i + 1 < keys.Num() && !(time < keys(i + 1).StartTime))
        i++;
    return i;
}
// port: starts the face that is due when the line its actor speaks is over (the lines of the cutscenes belong to their faces)
static void UpdateFaceLine(const TArray<FFaceFXTrackKey>& keys, UInterpTrackInstFaceFX* inst, AActor* actor, FLOAT newPosition)
{
    const INT current = FindFaceKey(keys, newPosition);
    FTrackLine* line = FindLine(inst);
    if (!line) {
        TrackLines.push_back({inst, inst->bFirstUpdate ? -1 : FindFaceKey(keys, inst->LastUpdatePosition)});
        line = &TrackLines.back();
    }
    if (current <= line->Key)
        return;
    const INT next = GetNextKey(*line, current);
    const FFaceFXTrackKey& key = keys(next);
    const UBOOL bSame = line->Key >= 0 && key.FaceFXGroupName == keys(line->Key).FaceFXGroupName && key.FaceFXSeqName == keys(line->Key).FaceFXSeqName;
    if (!bSame) {
        const UAudioComponent* const sound = GetFaceSound(actor);
        const FLOAT needed = GetTimeNeeded(*line, sound, GetRoom(keys, line->Key, &FFaceFXTrackKey::StartTime, inst), newPosition, true);
        if (!MayBegin(*line, sound, actor, needed, (newPosition - key.StartTime) / GetPlayRate(inst), true))
            return;
    }
    NoteBegun(*line, next, current, newPosition);
    if (bSame || (line->Key == 0 && appStricmp(*key.FaceFXSeqName, TEXT("")) == 0))
        return;
    // (its script may end this matinee, the line is not looked at after it)
    inst->bFirstUpdate = 0;
    const FString group = key.FaceFXGroupName, sequence = key.FaceFXSeqName;
    actor->eventPlayActorFaceFXAnim(nullptr, group, sequence);
}

// 8240e9a8: starts a sequence when an other one is due
void UInterpTrackFaceFX::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL bJump)
{
    AActor* const actor = GetTrackActor(trackInst);
    if (!actor)
        return;
    auto* const inst = static_cast<UInterpTrackInstFaceFX*>(trackInst);
    if (!AreLinesCut()) {
        if (bJump || newPosition < inst->LastUpdatePosition)
            NoteJump(inst, inst->bFirstUpdate ? -1 : FindFaceKey(FaceFXSeqs, newPosition), newPosition);
        else if (newPosition > inst->LastUpdatePosition)
            UpdateFaceLine(FaceFXSeqs, inst, actor, newPosition);
    } else if (!(newPosition <= inst->LastUpdatePosition) && !bJump) {
        FString oldGroup, oldSeq, newGroup, newSeq;
        FLOAT position;
        GetSeqInfoForTime(inst->LastUpdatePosition, oldGroup, oldSeq, position);
        GetSeqInfoForTime(newPosition, newGroup, newSeq, position);
        if ((inst->bFirstUpdate && appStricmp(*newSeq, TEXT("")) != 0) || newGroup != oldGroup || newSeq != oldSeq) {
            actor->eventPlayActorFaceFXAnim(nullptr, newGroup, newSeq);
            inst->bFirstUpdate = 0;
        }
    }
    inst->LastUpdatePosition = newPosition;
}

// 8240eb08
void UInterpTrackFaceFX::PreviewStopPlayback(UInterpTrackInst* trackInst)
{
    if (AActor* const actor = GetTrackActor(trackInst))
        actor->PreviewActorStopFaceFX();
}

// 8240ebe0
void UInterpTrackInstFaceFX::InitTrackInst(UInterpTrack* track)
{
    if (AActor* const actor = GetTrackActor(this))
        MountAnimSets(actor->eventGetActorFaceFXAsset(), static_cast<UInterpTrackFaceFX*>(track)->FaceFXAnimSets);
    LastUpdatePosition = GetTrackAction(this)->Position;
    bFirstUpdate = 1;
    ForgetLine(this);
}
// 8240ecc0
void UInterpTrackInstFaceFX::TermTrackInst(UInterpTrack* track)
{
    if (FTrackLine* const found = FindLine(this)) {
        FTrackLine line = *found;
        ForgetLine(this);
        AActor* const actor = GetTrackActor(this);
        const TArray<FFaceFXTrackKey>& keys = static_cast<UInterpTrackFaceFX*>(track)->FaceFXSeqs;
        if (actor && IsAtEnd(this) && !line.bJumped) {
            // a line that still waits is said now, one that is not over goes on: the face ends with it
            if ((line.bWaits || line.bBehind) && line.Key + 1 < keys.Num()) {
                const FFaceFXTrackKey& next = keys(line.Key + 1);
                actor->eventPlayActorFaceFXAnim(nullptr, next.FaceFXGroupName, next.FaceFXSeqName);
                return;
            }
            UAudioComponent* const sound = GetFaceSound(actor);
            const FLOAT needed = GetTimeNeeded(line, sound, GetRoom(keys, line.Key, &FFaceFXTrackKey::StartTime, this), LastUpdatePosition, true);
            if (needed > SmallWait) {
                LeaveLine(sound, actor, needed);
                return;
            }
        }
    }
    if (AActor* const actor = GetTrackActor(this))
        actor->eventStopActorFaceFXAnim();
}
// 8240ed30
void UInterpTrackInstFaceFX::SaveActorState(UInterpTrack* track)
{
    if (AActor* const actor = GetTrackActor(this))
        static_cast<UInterpTrackFaceFX*>(track)->CachedActorFXAsset = actor->PreviewGetActorFXAsset();
}
// 8240ed90
void UInterpTrackInstFaceFX::RestoreActorState(UInterpTrack*)
{
    if (AActor* const actor = GetTrackActor(this))
        actor->PreviewUpdateFaceFX(1, TEXT(""), TEXT(""), 0.f);
}

// the colours of the keys in the editor
static FColor MakeKeyColor(BYTE r, BYTE g, BYTE b)
{
    FColor color;
    color.R = r;
    color.G = g;
    color.B = b;
    color.A = 255;
    return color;
}
static const FColor KeyNormalColor = MakeKeyColor(0, 0, 0), KeyCurveColor = MakeKeyColor(100, 0, 0);
static const FColor KeyLinearColor = MakeKeyColor(0, 100, 0), KeyConstantColor = MakeKeyColor(0, 0, 100);

template <class Curve> static FColor GetCurveKeyColor(const Curve& curve, INT keyIndex)
{
    if (keyIndex < 0 || keyIndex >= curve.Points.Num())
        return KeyNormalColor;
    const BYTE mode = curve.Points(keyIndex).InterpMode;
    return IsCurveMode(mode) ? KeyCurveColor : mode == CIM_Linear ? KeyLinearColor : KeyConstantColor;
}

FColor UInterpTrack::GetKeyframeColor(INT keyIndex) { return KeyNormalColor; } // 82581340
FColor UInterpTrackFloatBase::GetKeyframeColor(INT keyIndex) { return GetCurveKeyColor(FloatTrack, keyIndex); } // 82581f68
FColor UInterpTrackVectorBase::GetKeyframeColor(INT keyIndex) { return GetCurveKeyColor(VectorTrack, keyIndex); } // 825820f8
FColor UInterpTrackAnimControl::GetKeyframeColor(INT keyIndex) { return MakeKeyColor(0, 0, 0); } // 8240c658

// the editor finds the helpers by their class names
FString UInterpTrack::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackHelper"); } // 82408398
FString UInterpTrackFloatProp::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackFloatPropHelper"); } // 8240aa08
FString UInterpTrackVectorProp::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackVectorPropHelper"); } // 8240ad28
FString UInterpTrackEvent::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackEventHelper"); } // 8240b508
FString UInterpTrackDirector::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackDirectorHelper"); } // 8240bc08
FString UInterpTrackAnimControl::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackAnimControlHelper"); } // 8240cf60
FString UInterpTrackSound::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackSoundHelper"); } // 8240d8c0
FString UInterpTrackFaceFX::GetEdHelperClassName() const { return TEXT("UnrealEd.InterpTrackFaceFXHelper"); } // 8240eb40
