// the nodes that play an animation sequence.
#include "Decomp.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnScript.h"

// 823d1fd8
void UAnimNodeSequence::PlayAnim(UBOOL bLoop, FLOAT rate, FLOAT startTime)
{
    CurrentTime = startTime;
    PreviousTime = startTime;
    Rate = rate;
    bLooping = bLoop;
    bPlaying = 1;
    if (bCauseActorAnimPlay && SkelComponent->Owner) {
        AActor* owner = SkelComponent->Owner;
        UAnimNodeSequence* parms = this;
        owner->ProcessEvent(owner->FindFunctionChecked(ENGINE_OnAnimPlay), &parms);
    }
}

// 823d2070
void UAnimNodeSequence::StopAnim() { bPlaying = 0; }

// 823d07a0
void UAnimNodeSequence::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNode::InitAnim(meshComp, parent);
    SetAnim(AnimSeqName);
}

// 823d0808
void UAnimNodeSequence::AnimSetsUpdated()
{
    UAnimNode::AnimSetsUpdated();
    SetAnim(AnimSeqName);
}

// 823d0830
void UAnimNodeSequence::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    // the synch node moves the nodes of a group
    if (SynchGroupName != NAME_None)
        return;
    PreviousTime = CurrentTime;
    if (bPlaying && AnimSeq)
        AdvanceBy(AnimSeq->RateScale * Rate * deltaSeconds, deltaSeconds, 1);
}

// 823d0890
void UAnimNodeSequence::AdvanceBy(FLOAT moveDelta, FLOAT deltaSeconds, UBOOL bFireNotifies)
{
    if (!AnimSeq || moveDelta == 0.f || deltaSeconds == 0.f)
        return;
    if (bFireNotifies && !bNoNotifies && !(NodeTotalWeight < NotifyWeightThreshold) && moveDelta > 0.f) {
        IssueNotifies(moveDelta);
        // a notify may have changed the sequence
        if (!AnimSeq)
            return;
    }
    CurrentTime += moveDelta;
    const FLOAT length = AnimSeq->SequenceLength;
    if (CurrentTime > length) {
        if (bLooping) {
            CurrentTime = std::fmod(CurrentTime, length);
        } else {
            const FLOAT excessTime = (CurrentTime - length) / (moveDelta / deltaSeconds);
            CurrentTime = length;
            bPlaying = 0;
            OnAnimEnd(deltaSeconds - excessTime, excessTime);
        }
    } else if (CurrentTime < 0.f) {
        if (bLooping) {
            CurrentTime = std::fmod(CurrentTime, length);
            if (CurrentTime < 0.f)
                CurrentTime += length;
        } else {
            const FLOAT excessTime = CurrentTime / std::fabs(moveDelta / deltaSeconds);
            CurrentTime = 0.f;
            bPlaying = 0;
            OnAnimEnd(excessTime + deltaSeconds, excessTime);
        }
    }
}

// 823d1c70
void UAnimNodeSequence::IssueNotifies(FLOAT deltaTime)
{
    UAnimSequence* sequence = AnimSeq;
    if (!sequence || sequence->Notifies.Num() == 0)
        return;
    const INT count = sequence->Notifies.Num();
    FLOAT timeToNext = ANIM_BIG_NUMBER;
    INT next = -1;
    for (INT i = 0; i < count; i++) {
        FLOAT time = sequence->Notifies(i).Time - CurrentTime;
        if (time < 0.f) {
            if (!bLooping)
                continue;
            time += sequence->SequenceLength;
        }
        if (time < timeToNext) {
            timeToNext = time;
            next = i;
        }
    }
    if (next == -1)
        return;

    FLOAT workTime = timeToNext + CurrentTime;
    if (workTime > sequence->SequenceLength)
        workTime -= sequence->SequenceLength;
    FLOAT timeLeft = deltaTime - timeToNext;
    bIsIssuingNotifies = 1;
    while (timeLeft > 0.f) {
        if (UAnimNotify* notify = sequence->Notifies(next).Notify)
            notify->Notify(this);
        next = (next + 1) % count;
        const FLOAT nextTime = sequence->Notifies(next).Time;
        FLOAT step = nextTime - workTime;
        if (next == 0) {
            if (!bLooping)
                break;
            step += sequence->SequenceLength;
        }
        timeLeft -= step;
        workTime = nextTime;
    }
    bIsIssuingNotifies = 0;
}

// 823d0a18
void UAnimNodeSequence::OnAnimEnd(FLOAT playedTime, FLOAT excessTime)
{
    for (INT i = 0; i < ParentNodes.Num(); i++)
        ParentNodes(i)->OnChildAnimEnd(this, playedTime, excessTime);
    if (bCauseActorAnimEnd && SkelComponent->Owner) {
        AActor* owner = SkelComponent->Owner;
        struct {
            UAnimNodeSequence* SeqNode;
            FLOAT PlayedTime;
            FLOAT ExcessTime;
        } parms = {this, playedTime, excessTime};
        owner->ProcessEvent(owner->FindFunctionChecked(ENGINE_OnAnimEnd), &parms);
    }
}

// 823d1f08
void UAnimNodeSequence::SetAnim(FName sequence)
{
    // a notify may not change the sequence it was issued by
    if (bIsIssuingNotifies && AnimSeqName != sequence)
        return;
    AnimSeqName = sequence;
    AnimSeq = nullptr;
    AnimLinkupIndex = -1;
    if (sequence == NAME_None || !SkelComponent || !SkelComponent->SkeletalMesh)
        return;
    AnimSeq = SkelComponent->FindAnimSequence(AnimSeqName);
    if (AnimSeq)
        AnimLinkupIndex = static_cast<UAnimSet*>(AnimSeq->Outer)->GetMeshLinkupIndex(SkelComponent->SkeletalMesh);
}

// 823d2080
void UAnimNodeSequence::SetPosition(FLOAT newTime, UBOOL bFireNotifies)
{
    const FLOAT end = static_cast<FLOAT>((AnimSeq ? AnimSeq->SequenceLength : 0.f) + KINDA_SMALL_NUMBER);
    newTime = newTime < 0.f ? 0.f : newTime < end ? newTime : end;
    const FLOAT deltaTime = newTime - CurrentTime;
    if (bFireNotifies && deltaTime > 0.f && !bNoNotifies && !(NodeTotalWeight < NotifyWeightThreshold))
        IssueNotifies(deltaTime);
    CurrentTime = newTime;
    // without notifies it is a jump, which gives no root motion
    if (!bFireNotifies)
        PreviousTime = newTime;
}

// 823d2160
FLOAT UAnimNodeSequence::GetNormalizedPosition()
{
    if (!AnimSeq || !(AnimSeq->SequenceLength > 0.f))
        return 0.f;
    const FLOAT position = CurrentTime / AnimSeq->SequenceLength;
    return position < 0.f ? 0.f : position < 1.f ? position : 1.f;
}

// 823d21a8
FLOAT UAnimNodeSequence::GetGlobalPlayRate() { return AnimSeq ? AnimSeq->RateScale * Rate : Rate; }

// 823d21c8
FLOAT UAnimNodeSequence::GetAnimPlaybackLength()
{
    if (AnimSeq) {
        const FLOAT rate = GetGlobalPlayRate();
        if (rate != 0.f)
            return AnimSeq->SequenceLength / rate;
    }
    return 0.f;
}

// 823d2238
FLOAT UAnimNodeSequence::GetTimeLeft()
{
    if (AnimSeq) {
        const FLOAT rate = GetGlobalPlayRate();
        if (rate > 0.f) {
            const FLOAT left = AnimSeq->SequenceLength - CurrentTime;
            return (left >= 0.f ? left : 0.f) / rate;
        }
    }
    return 0.f;
}

// 823d05f0
FLOAT UAnimNodeSequence::GetSliderPosition(INT sliderIndex, INT valueIndex)
{
    return AnimSeq && AnimSeq->SequenceLength > 0.f ? CurrentTime / AnimSeq->SequenceLength : 0.f;
}

// 823d0620
void UAnimNodeSequence::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    if (AnimSeq && AnimSeq->SequenceLength != 0.f)
        SetPosition(AnimSeq->SequenceLength * newValue, 0);
}

// 823d0660
FString UAnimNodeSequence::GetSliderDrawValue(INT sliderIndex)
{
    if (AnimSeq && AnimSeq->SequenceLength != 0.f)
        return Printf(TEXT("Pos: %3.2f%%, Time: %3.2fs"), CurrentTime / AnimSeq->SequenceLength * 100.f, CurrentTime);
    return Printf(TEXT("N/A"));
}

// 823d0af0
void UAnimNodeSequence::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    GetAnimationPose(AnimSeq, AnimLinkupIndex, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

namespace {

UBOOL AnyOption(const BYTE (&options)[3], BYTE value) { return options[0] == value || options[1] == value || options[2] == value; }
UBOOL AllOptions(const BYTE (&options)[3], BYTE value) { return options[0] == value && options[1] == value && options[2] == value; }

}

// 823d0b60
void UAnimNodeSequence::GetAnimationPose(UAnimSequence* sequence, INT& linkupIndex, TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    rootMotionDelta = BoneAtomIdentity;
    bHasRootMotion = 0;
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    if (!sequence || linkupIndex == -1) {
        FillWithRefPose(atoms, desiredBones, skeleton);
        return;
    }
    UAnimSet* animSet = static_cast<UAnimSet*>(sequence->Outer);
    const FAnimSetMeshLinkup& linkup = animSet->LinkupCache(linkupIndex);
    const UBOOL bChangesRoot = !AllOptions(RootBoneOption, RBA_Default) || !AllOptions(RootRotationOption, RRO_Default);
    const UBOOL bUseRawData = SkelComponent->bUseRawData;
    for (INT i = 0; i < desiredBones.Num(); i++) {
        const INT boneIndex = desiredBones(i);
        const INT trackIndex = linkup.BoneToTrackTable(boneIndex);
        FBoneAtom& atom = atoms(boneIndex);
        const FJointPos& refPose = skeleton(boneIndex).BonePos;
        if (trackIndex == -1) {
            atom = MakeBoneAtom(refPose.Orientation, refPose.Position, 1.f);
            continue;
        }
        // a root that moves is not blended from its last key to its first
        sequence->GetBoneAtom(atom, trackIndex, bLooping && !(bChangesRoot && boneIndex == 0), bUseRawData, CurrentTime);
        if (animSet->bAnimRotationOnly && boneIndex > 0 && !linkup.BoneUseAnimTranslation(boneIndex))
            atom.Translation = refPose.Position;
        if (boneIndex == 0) {
            if (bZeroRootRotation)
                atom.Rotation = QuatIdentity;
            if (bChangesRoot)
                ExtractRootMotion(sequence, trackIndex, atom, rootMotionDelta, bHasRootMotion);
        } else {
            atom.Rotation.W *= -1.f;
        }
    }
}

// 823d0eb0
void UAnimNodeSequence::ExtractRootMotion(UAnimSequence* sequence, const INT& trackIndex, FBoneAtom& rootAtom, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    // the options are for the axes of the component, the root bone is in those of the mesh
    const FMatrix meshToComp = MakeRotationMatrix(SkelComponent->SkeletalMesh->RotOrigin);
    const UBOOL bUseRawData = SkelComponent->bUseRawData;
    FBoneAtom firstFrame;
    sequence->GetBoneAtom(firstFrame, trackIndex, 0, bUseRawData, 0.f);
    const UBOOL bExtractTranslation = AnyOption(RootBoneOption, RBA_Translate);
    const UBOOL bExtractRotation = AnyOption(RootRotationOption, RRO_Extract);

    if (bExtractTranslation || bExtractRotation) {
        bHasRootMotion = 1;
        FLOAT startTime = PreviousTime;
        FLOAT endTime = CurrentTime;
        // a node that did not move yet gives the motion it is about to make
        if (startTime == endTime) {
            if (bPlaying && sequence) {
                const FLOAT moveDelta = GetWorldInfo()->DeltaSeconds * Rate * sequence->RateScale;
                if (startTime > moveDelta) {
                    startTime -= moveDelta;
                } else {
                    endTime = moveDelta + endTime;
                    if (endTime > sequence->SequenceLength)
                        endTime = bLooping ? std::fmod(endTime, sequence->SequenceLength) : sequence->SequenceLength;
                }
            } else {
                bHasRootMotion = 0;
            }
        }
        if (startTime == endTime) {
            rootMotionDelta = BoneAtomIdentity;
        } else {
            const auto atomAt = [&](FLOAT time) {
                FBoneAtom atom = rootAtom;
                if (time != CurrentTime)
                    sequence->GetBoneAtom(atom, trackIndex, 0, bUseRawData, time);
                return atom;
            };
            const FBoneAtom start = atomAt(startTime);
            const FBoneAtom end = atomAt(endTime);
            rootMotionDelta.Scale = 0.f;
            if (bExtractTranslation) {
                if (startTime > endTime) {
                    // it went past the end: from the start to the last frame, then on from the first
                    FBoneAtom lastFrame;
                    sequence->GetBoneAtom(lastFrame, trackIndex, 0, bUseRawData, sequence->SequenceLength);
                    rootMotionDelta.Translation = (lastFrame.Translation - start.Translation) + (end.Translation - firstFrame.Translation);
                } else {
                    rootMotionDelta.Translation = end.Translation - start.Translation;
                }
                if (!AllOptions(RootBoneOption, RBA_Translate)) {
                    FVector v = TransformNormal(meshToComp, rootMotionDelta.Translation);
                    v.X = RootBoneOption[0] == RBA_Translate ? v.X : 0.f;
                    v.Y = RootBoneOption[1] == RBA_Translate ? v.Y : 0.f;
                    v.Z = RootBoneOption[2] == RBA_Translate ? v.Z : 0.f;
                    rootMotionDelta.Translation = InverseTransformNormal(meshToComp, v);
                }
            } else {
                rootMotionDelta.Translation = MakeVector(0.f, 0.f, 0.f);
            }

            if (bExtractRotation) {
                rootMotionDelta.Rotation = end.Rotation * Inverse(start.Rotation);
                NormalizeQuat(rootMotionDelta.Rotation);
                if (!AllOptions(RootRotationOption, RRO_Extract)) {
                    const FQuat toComp = MatrixQuat(meshToComp);
                    FQuat q = toComp * rootMotionDelta.Rotation * Inverse(toComp);
                    NormalizeQuat(q);
                    FRotator r = MatrixRotator(MakeQuatMatrix(q, MakeVector(0.f, 0.f, 0.f)));
                    r.Roll = RootRotationOption[0] == RRO_Extract ? r.Roll : 0;
                    r.Pitch = RootRotationOption[1] == RRO_Extract ? r.Pitch : 0;
                    r.Yaw = RootRotationOption[2] == RRO_Extract ? r.Yaw : 0;
                    const FQuat toMesh = MatrixQuat(MatrixInverse(meshToComp));
                    rootMotionDelta.Rotation = toMesh * MatrixQuat(MakeRotationMatrix(r)) * Inverse(toMesh);
                    NormalizeQuat(rootMotionDelta.Rotation);
                }
                // the movement is relative to the way the root faces now
                if (rootMotionDelta.Translation != MakeVector(0.f, 0.f, 0.f)) {
                    FQuat turned = rootAtom.Rotation * Inverse(firstFrame.Rotation);
                    NormalizeQuat(turned);
                    rootMotionDelta.Translation =
                        InverseTransformNormal(MakeQuatMatrix(turned, MakeVector(0.f, 0.f, 0.f)), rootMotionDelta.Translation);
                }
            } else {
                rootMotionDelta.Rotation = QuatIdentity;
            }
        }
    }

    // what is taken out or thrown away stays as in the first frame
    if (RootRotationOption[0] != RRO_Default && RootRotationOption[1] != RRO_Default && RootRotationOption[2] != RRO_Default) {
        rootAtom.Rotation = firstFrame.Rotation;
    } else if (!AllOptions(RootRotationOption, RRO_Default)) {
        const FQuat toComp = MatrixQuat(meshToComp);
        const FQuat first = toComp * firstFrame.Rotation;
        FQuat q = toComp * rootAtom.Rotation * Inverse(first);
        NormalizeQuat(q);
        FRotator r = MatrixRotator(MakeQuatMatrix(q, MakeVector(0.f, 0.f, 0.f)));
        r.Roll = RootRotationOption[0] == RRO_Default ? r.Roll : 0;
        r.Pitch = RootRotationOption[1] == RRO_Default ? r.Pitch : 0;
        r.Yaw = RootRotationOption[2] == RRO_Default ? r.Yaw : 0;
        FQuat kept = MatrixQuat(MakeRotationMatrix(r)) * first;
        NormalizeQuat(kept);
        rootAtom.Rotation = Inverse(toComp) * kept;
        NormalizeQuat(rootAtom.Rotation);
    }
    if (RootBoneOption[0] != RBA_Default && RootBoneOption[1] != RBA_Default && RootBoneOption[2] != RBA_Default) {
        rootAtom.Translation = firstFrame.Translation;
    } else if (!AllOptions(RootBoneOption, RBA_Default)) {
        FVector v = TransformNormal(meshToComp, rootAtom.Translation);
        const FVector first = TransformNormal(meshToComp, firstFrame.Translation);
        v.X = RootBoneOption[0] == RBA_Default ? v.X : first.X;
        v.Y = RootBoneOption[1] == RBA_Default ? v.Y : first.Y;
        v.Z = RootBoneOption[2] == RBA_Default ? v.Z : first.Z;
        rootAtom.Translation = InverseTransformNormal(meshToComp, v);
    }
}

// 823d2408
void UAnimNodeSequenceBlendBase::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeSequence::InitAnim(meshComp, parent);
    CheckAnimsUpToDate();
}

// 823d2440
void UAnimNodeSequenceBlendBase::AnimSetsUpdated()
{
    UAnimNodeSequence::AnimSetsUpdated();
    CheckAnimsUpToDate();
}

// 823d22f0
void UAnimNodeSequenceBlendBase::CheckAnimsUpToDate()
{
    UBOOL bFoundOne = 0;
    for (INT i = 0; i < Anims.Num(); i++) {
        FAnimBlendInfo& anim = Anims(i);
        FAnimInfo& info = anim.AnimInfo;
        info.AnimSeq = nullptr;
        if (anim.AnimName != NAME_None && SkelComponent && SkelComponent->SkeletalMesh)
            info.AnimSeq = SkelComponent->FindAnimSequence(anim.AnimName);
        if (info.AnimSeq) {
            info.AnimSeqName = anim.AnimName;
            info.AnimLinkupIndex = static_cast<UAnimSet*>(info.AnimSeq->Outer)->GetMeshLinkupIndex(SkelComponent->SkeletalMesh);
        } else {
            info.AnimSeqName = NAME_None;
            info.AnimLinkupIndex = -1;
        }
        // the node itself keeps time with the first one found
        if (!bFoundOne && info.AnimSeq) {
            SetAnim(anim.AnimName);
            bFoundOne = AnimSeq != nullptr;
        }
    }
}

// 823d24e8
void UAnimNodeSequenceBlendBase::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    INT lastAnim = -1;
    for (INT i = 0; i < Anims.Num(); i++) {
        FAnimBlendInfo& anim = Anims(i);
        if (!(anim.Weight > ZERO_ANIMWEIGHT_THRESH))
            continue;
        if (anim.Weight >= FULL_ANIMWEIGHT_THRESH) {
            GetAnimationPose(anim.AnimInfo.AnimSeq, anim.AnimInfo.AnimLinkupIndex, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
            return;
        }
        lastAnim = i;
    }
    // the original saves an unset flag when no animation has a weight
    if (lastAnim < 0)
        bHasRootMotion = 0;

    TArray<FBoneAtom> animAtoms;
    UBOOL bNoneBlended = 1;
    for (INT i = 0; i <= lastAnim; i++) {
        FAnimBlendInfo& anim = Anims(i);
        if (!(anim.Weight > ZERO_ANIMWEIGHT_THRESH))
            continue;
        if (animAtoms.Num() == 0)
            animAtoms.AddZeroed(RefSkeleton(SkelComponent->SkeletalMesh).Num());
        FBoneAtom animRootMotion;
        GetAnimationPose(anim.AnimInfo.AnimSeq, anim.AnimInfo.AnimLinkupIndex, animAtoms, desiredBones, animRootMotion, bHasRootMotion);
        if (bHasRootMotion) {
            if (bNoneBlended)
                rootMotionDelta = animRootMotion * anim.Weight;
            else
                AccumulateAtom(rootMotionDelta, animRootMotion, anim.Weight);
            if (i == lastAnim)
                NormalizeQuat(rootMotionDelta.Rotation);
        }
        for (INT j = 0; j < desiredBones.Num(); j++) {
            const INT boneIndex = desiredBones(j);
            if (bNoneBlended)
                atoms(boneIndex) = animAtoms(boneIndex) * anim.Weight;
            else
                AccumulateAtom(atoms(boneIndex), animAtoms(boneIndex), anim.Weight);
            if (i == lastAnim)
                NormalizeQuat(atoms(boneIndex).Rotation);
        }
        bNoneBlended = 0;
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 823d22c0
void AActor::execPollFinishAnim(FFrame& Stack, RESULT_DECL)
{
    if (!LatentSeqNode || !LatentSeqNode->bPlaying) {
        StateFrame->LatentAction = 0;
        LatentSeqNode = nullptr;
    }
}

// 82260398: one body for the three classes
void UAnimNode::execPlayAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bLoop, 0);
    P_GET_OPTX(FLOAT, rate, 1.f);
    P_GET_OPTX(FLOAT, startTime, 0.f);
    P_FINISH;
    PlayAnim(bLoop, rate, startTime);
}
void UAnimNodeSequence::execPlayAnim(FFrame& Stack, RESULT_DECL) { UAnimNode::execPlayAnim(Stack, Result); }
void UAnimNodeBlendBase::execPlayAnim(FFrame& Stack, RESULT_DECL) { UAnimNode::execPlayAnim(Stack, Result); }

// 822604f8: one body for these and Interaction's Init
void UAnimNode::execStopAnim(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StopAnim();
}
void UAnimNodeSequence::execStopAnim(FFrame& Stack, RESULT_DECL) { UAnimNode::execStopAnim(Stack, Result); }
void UAnimNodeBlendBase::execStopAnim(FFrame& Stack, RESULT_DECL) { UAnimNode::execStopAnim(Stack, Result); }

// 822602f0
void UAnimNode::execFindAnimNode(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(nodeName);
    P_FINISH;
    *static_cast<UAnimNode**>(Result) = FindAnimNode(nodeName);
}

// 82260d20
void UAnimNodeSequence::execSetAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(sequence);
    P_FINISH;
    SetAnim(sequence);
}

// 82260dd0
void UAnimNodeSequence::execSetPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newTime);
    P_GET_UBOOL(bFireNotifies);
    P_FINISH;
    SetPosition(newTime, bFireNotifies);
}

// 82260ec8
void UAnimNodeSequence::execGetNormalizedPosition(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetNormalizedPosition();
}

// 82260f58
void UAnimNodeSequence::execGetGlobalPlayRate(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetGlobalPlayRate();
}

// 82260fe8
void UAnimNodeSequence::execGetAnimPlaybackLength(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetAnimPlaybackLength();
}

// 82261078
void UAnimNodeSequence::execGetTimeLeft(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetTimeLeft();
}
