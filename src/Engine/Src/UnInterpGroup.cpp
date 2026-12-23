// the groups of a matinee: they move the time of their tracks on and own the state of the actor they work on.
#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnInterpCurve.h"

void AActor::eventBeginAnimControl(const TArray<UAnimSet*>& animSets)
{
    struct {
        TArray<UAnimSet*> InAnimSets;
    } parms = {animSets};
    ProcessEvent(FindFunctionChecked(ENGINE_BeginAnimControl), &parms);
}

void AActor::eventSetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos)
{
    struct {
        TArray<FAnimSlotInfo> SlotInfos;
    } parms = {slotInfos};
    ProcessEvent(FindFunctionChecked(ENGINE_SetAnimWeights), &parms);
}

void AActor::eventFinishAnimControl() { ProcessEvent(FindFunctionChecked(ENGINE_FinishAnimControl), nullptr); }

// 82407aa8
void UInterpGroup::UpdateGroup(FLOAT newPosition, UInterpGroupInst* groupInst, UBOOL bPreview, UBOOL bJump)
{
    for (INT i = 0; i < InterpTracks.Num(); i++) {
        if (bPreview)
            InterpTracks(i)->PreviewUpdateTrack(newPosition, groupInst->TrackInst(i));
        else
            InterpTracks(i)->UpdateTrack(newPosition, groupInst->TrackInst(i), bJump);
    }
    UpdateAnimWeights(newPosition, groupInst, bPreview);
    if (bPreview && HasAnimControlTrack())
        groupInst->UpdateAttachedActors();
}

// 82407cd8
UBOOL UInterpGroup::HasAnimControlTrack() const
{
    UBOOL bFound = 0;
    for (INT i = 0; i < InterpTracks.Num(); i++)
        if (InterpTracks(i)->IsA(UInterpTrackAnimControl::StaticClass()))
            bFound = 1;
    return bFound;
}

// 82407b78: tracks of the same slot are its channels, in the order of the tracks
static void AddChannelWeight(TArray<FAnimSlotInfo>& slotInfos, FName slotName, FLOAT weight)
{
    for (INT i = 0; i < slotInfos.Num(); i++) {
        if (slotInfos(i).SlotName == slotName) {
            slotInfos(i).ChannelWeights.AddItem(weight);
            return;
        }
    }
    FAnimSlotInfo info;
    info.SlotName = slotName;
    info.ChannelWeights.AddItem(weight);
    slotInfos.AddItem(info);
}

// 82407d60
void UInterpGroup::UpdateAnimWeights(FLOAT newPosition, UInterpGroupInst* groupInst, UBOOL bPreview)
{
    AActor* const actor = groupInst->GroupActor;
    if (!actor || actor->bDeleteMe)
        return;
    TArray<FAnimSlotInfo> slotInfos;
    for (INT i = 0; i < InterpTracks.Num(); i++)
        if (auto* const track = Cast<UInterpTrackAnimControl>(InterpTracks(i)))
            AddChannelWeight(slotInfos, track->SlotName, EvalCurve(track->FloatTrack, newPosition, 0.f));
    if (bPreview)
        actor->PreviewSetAnimWeights(slotInfos);
    else
        actor->eventSetAnimWeights(slotInfos);
}

// 82407ea8
void UInterpGroup::FindTracksByClass(UClass* trackClass, TArray<UInterpTrack*>& tracks) const
{
    for (INT i = 0; i < InterpTracks.Num(); i++)
        if (InterpTracks(i)->IsA(trackClass))
            tracks.AddItem(InterpTracks(i));
}

// 82407f88
void UInterpGroupInst::SaveGroupActorState()
{
    for (INT i = 0; i < TrackInst.Num(); i++)
        TrackInst(i)->SaveActorState(Group->InterpTracks(i));
}

// 82407ff0
void UInterpGroupInst::RestoreGroupActorState()
{
    for (INT i = 0; i < TrackInst.Num(); i++)
        TrackInst(i)->RestoreActorState(Group->InterpTracks(i));
}

// 82408058
void UInterpGroupInst::InitGroupInst(UInterpGroup* group, AActor* actor)
{
    Group = group;
    GroupActor = actor;
    for (INT i = 0; i < group->InterpTracks.Num(); i++) {
        auto* const instance = static_cast<UInterpTrackInst*>(StaticConstructObject(group->InterpTracks(i)->TrackInstClass, this, NAME_None, RF_Transactional));
        TrackInst.AddItem(instance);
        instance->InitTrackInst(group->InterpTracks(i));
    }
    if (Group->HasAnimControlTrack() && GroupActor)
        GroupActor->eventBeginAnimControl(Group->GroupAnimSets);
}

// 824081f0
void UInterpGroupInst::TermGroupInst(UBOOL)
{
    for (INT i = 0; i < TrackInst.Num(); i++)
        TrackInst(i)->TermTrackInst(Group->InterpTracks(i));
    TrackInst.Empty();
    const UBOOL bHasAnimControl = Group->HasAnimControlTrack();
    if (GroupActor && !GroupActor->IsPendingKill() && bHasAnimControl)
        GroupActor->eventFinishAnimControl();
}

// 82408328: a new pose moves what is attached, but not the actors the matinee moves itself
void UInterpGroupInst::UpdateAttachedActors()
{
    if (!GroupActor)
        return;
    TArray<AActor*> movedActors;
    static_cast<USeqAct_Interp*>(Outer)->FindMovedActors(movedActors);
    GroupActor->EditorUpdateAttachedActors(movedActors);
}
