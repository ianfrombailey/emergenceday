// custom animation slots, blends per bone and the copied bones of the pawns' upper bodies.
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

// 0 to 1, 1 for NaN
static FLOAT ClampWeight(FLOAT f)
{
    if (f < 0.f)
        return 0.f;
    return f < 1.f ? f : 1.f;
}

static void ResizeAtoms(TArray<FBoneAtom>& atoms, INT count)
{
    if (atoms.Num() != count) {
        atoms.Empty(count);
        atoms.AddZeroed(count);
    }
}

static void ResizeMatrices(TArray<FMatrix>& matrices, INT count)
{
    if (matrices.Num() != count) {
        matrices.Empty(count);
        matrices.AddZeroed(count);
    }
}

static UAnimNodeSequence* GetCustomSequence(const UWarAnim_Slot* slot)
{
    return slot->CustomChildIndex < 1 ? nullptr : Cast<UAnimNodeSequence>(slot->Children(slot->CustomChildIndex).Anim);
}

// 821a2420: takes the lightest child for the animation. returns its length, 0 when nothing plays.
FLOAT UWarAnim_Slot::PlayCustomAnim(FName animName, FLOAT rate, FLOAT blendInTime, FLOAT blendOutTime, UBOOL bLooping, UBOOL bOverride)
{
    if (animName == NAME_None || !(rate > 0.f))
        return 0.f;
    if (CustomChildIndex < 1 || blendInTime > 0.f) {
        INT best = -1;
        FLOAT bestWeight = 1.f;
        for (INT i = 1; i < Children.Num(); i++) {
            if (best == -1 || Children(i).Weight < bestWeight) {
                bestWeight = Children(i).Weight;
                best = i;
            }
        }
        CustomChildIndex = best;
    }
    if (CustomChildIndex <= 0 || CustomChildIndex >= Children.Num())
        return 0.f;
    UAnimNodeSequence* const sequence = GetCustomSequence(this);
    if (!sequence)
        return 0.f;
    if (bOverride || !sequence->bPlaying || static_cast<UBOOL>(sequence->bLooping) != bLooping || sequence->AnimSeqName != animName || !sequence->AnimSeq) {
        if (sequence->AnimSeqName != animName || !sequence->AnimSeq) {
            sequence->SetAnim(animName);
            if (!sequence->AnimSeq)
                return 0.f;
        }
        sequence->PlayAnim(bLooping, rate, 0.f);
    }
    SetActiveChild(CustomChildIndex, blendInTime);
    bIsPlayingCustomAnim = 1;
    // a looping animation has no end to blend out at
    PendingBlendOutTime = bLooping ? -1.f : blendOutTime;
    SetActorAnimEndNotification(0);
    return sequence->GetAnimPlaybackLength();
}

// 821a2650: only the animation that plays now tells the actor
void UWarAnim_Slot::SetActorAnimEndNotification(UBOOL bNewStatus)
{
    for (INT i = 1; i < Children.Num(); i++)
        if (UAnimNodeSequence* const sequence = Cast<UAnimNodeSequence>(Children(i).Anim))
            sequence->bCauseActorAnimEnd = bIsPlayingCustomAnim && i == CustomChildIndex && bNewStatus;
}

// 821a26e0
void UWarAnim_Slot::AddToSynchGroup(FName groupName)
{
    UAnimNodeSequence* const sequence = GetCustomSequence(this);
    if (!sequence || sequence->SynchGroupName == groupName)
        return;
    if (!SynchNode) {
        TArray<UAnimNode*> nodes;
        SkelComponent->Animations->GetNodes(nodes);
        for (INT i = 0; i < nodes.Num() && !SynchNode; i++)
            SynchNode = Cast<UAnimNodeSynch>(nodes(i));
    }
    if (!SynchNode)
        return;
    if (sequence->SynchGroupName != NAME_None)
        SynchNode->RemoveNodeFromGroup(sequence, sequence->SynchGroupName);
    if (groupName != NAME_None)
        SynchNode->AddNodeToGroup(sequence, groupName);
}

static void InitTargetWeight(TArray<FLOAT>& targetWeight, INT count)
{
    targetWeight.Empty();
    if (count > 0) {
        targetWeight.AddZeroed(count);
        targetWeight(0) = 1.f;
    }
}

// 821a2810
void UWarAnim_Slot::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    if (TargetWeight.Num() != Children.Num())
        InitTargetWeight(TargetWeight, Children.Num());
    FLOAT weightSum = 0.f;
    for (INT i = 0; i < Children.Num(); i++)
        weightSum += Children(i).Weight;
    if (!(weightSum > ZERO_ANIMWEIGHT_THRESH))
        SetActiveChild(TargetChildIndex, 0.f);
    SynchNode = nullptr;
}

// 821a2918
void UWarAnim_Slot::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (bIsPlayingCustomAnim) {
        UAnimNodeSequence* const sequence = GetCustomSequence(this);
        if (!sequence || !sequence->AnimSeq) {
            bIsPlayingCustomAnim = 0;
            SetActiveChild(0, 0.f);
        } else if (PendingBlendOutTime >= 0.f) {
            const FLOAT timeLeft = sequence->GetTimeLeft();
            if (timeLeft <= PendingBlendOutTime) {
                bIsPlayingCustomAnim = 0;
                SetActiveChild(0, timeLeft);
            }
        }
    }
    if (BlendTimeToGo > 0.f) {
        if (deltaSeconds < BlendTimeToGo) {
            for (INT i = 0; i < Children.Num(); i++)
                Children(i).Weight += (TargetWeight(i) - Children(i).Weight) / BlendTimeToGo * deltaSeconds;
            BlendTimeToGo -= deltaSeconds;
        } else {
            BlendTimeToGo = 0.f;
            for (INT i = 0; i < Children.Num(); i++)
                Children(i).Weight = TargetWeight(i);
        }
    }
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}

// 821a2b18
void UWarAnim_Slot::SetActiveChild(INT childIndex, FLOAT blendTime)
{
    if (childIndex < 0 || childIndex >= Children.Num())
        childIndex = 0;
    FLOAT time = (1.f - Children(childIndex).Weight) * blendTime;
    if (time < ZERO_ANIMWEIGHT_THRESH)
        time = 0.f;
    for (INT i = 0; i < Children.Num(); i++) {
        TargetWeight(i) = i == childIndex ? 1.f : 0.f;
        if (time == 0.f)
            Children(i).Weight = TargetWeight(i);
    }
    BlendTimeToGo = time;
    TargetChildIndex = childIndex;
}

// 821a2be8: one body for both
void UWarAnim_Slot::OnAddChild(INT childIndex)
{
    RenameChildConnectors();
    InitTargetWeight(TargetWeight, Children.Num());
}

void UWarAnim_Slot::OnRemoveChild(INT childIndex)
{
    RenameChildConnectors();
    InitTargetWeight(TargetWeight, Children.Num());
}

// 821d1ba0
void UWarAnim_Slot::execPlayCustomAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(animName);
    P_GET_FLOAT(rate);
    P_GET_OPTX(FLOAT, blendInTime, 0.f);
    P_GET_OPTX(FLOAT, blendOutTime, 0.f);
    P_GET_UBOOL_OPTX(bLooping, 0);
    P_GET_UBOOL_OPTX(bOverride, 0);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = PlayCustomAnim(animName, rate, blendInTime, blendOutTime, bLooping, bOverride);
}

// 821d1db8
void UWarAnim_Slot::execPlayCustomAnimByDuration(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(animName);
    P_GET_FLOAT(duration);
    P_GET_OPTX(FLOAT, blendInTime, 0.f);
    P_GET_OPTX(FLOAT, blendOutTime, 0.f);
    P_GET_UBOOL_OPTX(bLooping, 0);
    P_GET_UBOOL_OPTX(bOverride, 1);
    P_FINISH;
    if (animName == NAME_None || !(duration > 0.f))
        return;
    if (const UAnimSequence* const sequence = SkelComponent->FindAnimSequence(animName)) {
        FLOAT rate = sequence->SequenceLength / duration;
        if (sequence->RateScale > 0.f)
            rate /= sequence->RateScale;
        PlayCustomAnim(animName, rate, blendInTime, blendOutTime, bLooping, bOverride);
    }
}

// 821d2020
void UWarAnim_Slot::execGetPlayedAnimation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UAnimNodeSequence* const sequence = GetCustomSequence(this);
    *static_cast<FName*>(Result) = sequence ? sequence->AnimSeqName : FName(NAME_None);
}

// 821d20e0
void UWarAnim_Slot::execStopCustomAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(blendOutTime);
    P_FINISH;
    if (bIsPlayingCustomAnim) {
        bIsPlayingCustomAnim = 0;
        SetActiveChild(0, blendOutTime);
    }
}

// 821d21a0
void UWarAnim_Slot::execSetCustomAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(animName);
    P_FINISH;
    if (!bIsPlayingCustomAnim)
        return;
    UAnimNodeSequence* const sequence = GetCustomSequence(this);
    if (sequence && sequence->AnimSeqName != animName)
        sequence->SetAnim(animName);
}

// 821d2358
void UWarAnim_Slot::execGetCustomAnimNodeSeq(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UAnimNodeSequence**>(Result) = GetCustomSequence(this);
}

// 821d2400
void UWarAnim_Slot::execSetRootBoneAxisOption(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(BYTE, axisX, RBA_Default);
    P_GET_OPTX(BYTE, axisY, RBA_Default);
    P_GET_OPTX(BYTE, axisZ, RBA_Default);
    P_FINISH;
    if (UAnimNodeSequence* const sequence = GetCustomSequence(this)) {
        sequence->RootBoneOption[0] = axisX;
        sequence->RootBoneOption[1] = axisY;
        sequence->RootBoneOption[2] = axisZ;
    }
}

// 821a2c30: the first child is the source, each other one has a mask
void UWarAnim_BlendPerBone::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    if (WarPawnOwner != meshComp->Owner)
        WarPawnOwner = Cast<AWarPawn>(meshComp->Owner);
    if (MaskList.Num() + 1 != Children.Num()) {
        MaskList.Empty();
        if (Children.Num() > 1)
            MaskList.AddZeroed(Children.Num() - 1);
    }
    for (INT i = 0; i < MaskList.Num(); i++)
        BuildMaskWeights(i);
    CacheWeightRuleNodes();
}

// 821a2d48
void UWarAnim_BlendPerBone::CacheWeightRuleNodes()
{
    for (INT i = 0; i < MaskList.Num(); i++) {
        for (INT k = 0; k < MaskList(i).WeightRuleList.Num(); k++) {
            FWeightRule& rule = MaskList(i).WeightRuleList(k);
            for (FWeightNodeRule* node : {&rule.FirstNode, &rule.SecondNode})
                node->CachedNode = node->NodeName != NAME_None ? Cast<UAnimNodeBlendBase>(FindAnimNode(node->NodeName)) : nullptr;
        }
    }
}

// 821a2e30
void UWarAnim_BlendPerBone::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    if (!property)
        return;
    const FName name = property->GetFName();
    for (INT i = 0; i < MaskList.Num(); i++) {
        FPerBoneMaskInfo& mask = MaskList(i);
        const bool bIncrease = name == FName(TEXT("PerBoneWeightIncrease"), 0, FNAME_Add, 1);
        if (bIncrease)
            for (INT k = 0; k < mask.BranchList.Num(); k++)
                mask.BranchList(k).PerBoneWeightIncrease = ClampWeight(mask.BranchList(k).PerBoneWeightIncrease);
        mask.DesiredWeight = ClampWeight(mask.DesiredWeight);
        if (name == FName(TEXT("BlendTimeToGo"), 0, FNAME_Add, 1)) {
            mask.bPendingBlend = 1;
            mask.BlendTimeToGo = ClampWeight(mask.BlendTimeToGo);
        }
        if (bIncrease || name == FName(TEXT("BoneName"), 0, FNAME_Add, 1) || name == FName(TEXT("RotationBlendType"), 0, FNAME_Add, 1))
            BuildMaskWeights(i);
        if (name == FName(TEXT("NodeName"), 0, FNAME_Add, 1))
            CacheWeightRuleNodes();
    }
}

// 821a3250
void UWarAnim_BlendPerBone::RenameChildConnectors()
{
    if (Children.Num() <= 0)
        return;
    Children(0).Name = FName(TEXT("Source"), 0, FNAME_Add, 1);
    for (INT i = 1; i < Children.Num(); i++)
        Children(i).Name = FName(*Printf(TEXT("Mask %2d"), i - 1), 0, FNAME_Add, 1);
}

// 821a33b8
void UWarAnim_BlendPerBone::OnAddChild(INT childIndex)
{
    RenameChildConnectors();
    if (childIndex <= 0)
        return;
    INT maskIndex = childIndex - 1;
    if (maskIndex < MaskList.Num())
        MaskList.InsertItem(FPerBoneMaskInfo{}, maskIndex);
    else
        maskIndex = MaskList.AddZeroed(1);
    BuildMaskWeights(maskIndex);
}

// 821a3488
void UWarAnim_BlendPerBone::OnRemoveChild(INT childIndex)
{
    RenameChildConnectors();
    const INT maskIndex = childIndex < 1 ? 0 : childIndex - 1;
    if (maskIndex < MaskList.Num())
        MaskList.Remove(maskIndex);
}

// 821a34f8: the weight grows from a branch's first bone down the skeleton
void UWarAnim_BlendPerBone::BuildMaskWeights(INT maskIndex)
{
    FPerBoneMaskInfo& mask = MaskList(maskIndex);
    mask.PerBoneWeights.Empty();
    mask.TransformReqBone.Empty();
    if (!SkelComponent || !SkelComponent->SkeletalMesh)
        return;
    USkeletalMesh* const mesh = SkelComponent->SkeletalMesh;
    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh);
    mask.PerBoneWeights.AddZeroed(skeleton.Num());
    FLOAT lastWeight = 0.f;
    for (INT bone = 0; bone < skeleton.Num(); bone++) {
        FLOAT& weight = mask.PerBoneWeights(bone);
        for (INT k = 0; k < mask.BranchList.Num(); k++) {
            const FBranchInfo& branch = mask.BranchList(k);
            const INT branchBone = branch.BoneName != NAME_None ? mesh->MatchRefBone(branch.BoneName) : -1;
            if (branchBone == -1)
                continue;
            // parents come before their children in the skeleton
            INT parent = bone;
            while (parent > branchBone)
                parent = skeleton(parent).ParentIndex;
            if (parent == branchBone)
                weight = ClampWeight(branch.PerBoneWeightIncrease + mask.PerBoneWeights(skeleton(bone).ParentIndex) + weight);
        }
        // where the weight changes the rotation is blended in mesh space
        if (RotationBlendType == 1) {
            if (bone != 0 && weight != lastWeight)
                mask.TransformReqBone.AddItem(static_cast<BYTE>(bone));
            lastWeight = weight;
        }
    }
    EnsureParentsPresent(mask.TransformReqBone, mesh);
}

// 821a3738
static UBOOL IsRuleMet(const FWeightNodeRule& rule)
{
    if (!rule.CachedNode)
        return 0;
    const FLOAT weight = rule.CachedNode->Children(rule.ChildIndex).Weight;
    switch (rule.WeightCheck) {
    case EWC_ChildIndexFullWeight: return weight >= FULL_ANIMWEIGHT_THRESH;
    case EWC_ChildIndexNotFullWeight: return weight < FULL_ANIMWEIGHT_THRESH;
    case EWC_ChildIndexRelevant: return weight > ZERO_ANIMWEIGHT_THRESH;
    case EWC_ChildIndexNotRelevant: return weight <= ZERO_ANIMWEIGHT_THRESH;
    default: return 0;
    }
}

static UBOOL AreRulesMet(const TArray<FWeightRule>& rules)
{
    for (INT i = 0; i < rules.Num(); i++)
        if ((rules(i).FirstNode.CachedNode && !IsRuleMet(rules(i).FirstNode)) || (rules(i).SecondNode.CachedNode && !IsRuleMet(rules(i).SecondNode)))
            return 0;
    return 1;
}

static UBOOL CanBlend(UAnimNode* child, FLOAT delta)
{
    return !child || !((delta > 0.f && !child->CanBlendTo()) || (delta < 0.f && !child->CanBlendOutFrom()));
}

// 821a3828
void UWarAnim_BlendPerBone::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    for (INT i = 0; i < MaskList.Num(); i++) {
        FPerBoneMaskInfo& mask = MaskList(i);
        FAnimBlendChild& child = Children(i + 1);
        if (mask.bDisableForNonLocalHumanPlayers) {
            const APawn* const pawn = SkelComponent->Owner ? SkelComponent->Owner->GetAPawn() : nullptr;
            if (!pawn || !pawn->Controller || !pawn->Controller->IsLocalPlayerController()) {
                child.Weight = 0.f;
                continue;
            }
        }
        if (mask.bDisableIfCameraBoneMotionScaleIsZero && WarPawnOwner && !(WarPawnOwner->CameraBoneMotionScale > 0.0001)) {
            child.Weight = 0.f;
            continue;
        }
        if (mask.bWeightBasedOnNodeRules) {
            // the rules say when the mask is off
            if (AreRulesMet(mask.WeightRuleList)) {
                child.Weight = 0.f;
                continue;
            }
            if (mask.BlendTimeToGo == 0.f)
                child.Weight = mask.DesiredWeight;
        }
        if (mask.BlendTimeToGo == 0.f) {
            child.Weight = mask.DesiredWeight;
            continue;
        }
        const FLOAT delta = mask.DesiredWeight - child.Weight;
        if (mask.bPendingBlend && !CanBlend(child.Anim, delta))
            continue;
        mask.bPendingBlend = 0;
        if (std::fabs(delta) <= 0.0001 || mask.BlendTimeToGo <= deltaSeconds) {
            child.Weight = mask.DesiredWeight;
            mask.BlendTimeToGo = 0.f;
        } else {
            child.Weight += delta / mask.BlendTimeToGo * deltaSeconds;
            mask.BlendTimeToGo -= deltaSeconds;
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 821a3ae8
void UWarAnim_BlendPerBone::SetMaskWeight(INT maskIndex, FLOAT desiredWeight, FLOAT blendTime)
{
    if (maskIndex >= MaskList.Num())
        return;
    FPerBoneMaskInfo& mask = MaskList(maskIndex);
    FAnimBlendChild& child = Children(maskIndex + 1);
    mask.DesiredWeight = ClampWeight(desiredWeight);
    const FLOAT delta = mask.DesiredWeight - child.Weight;
    const FLOAT time = std::fabs(delta) * blendTime;
    const UBOOL bCanBlend = CanBlend(child.Anim, delta);
    if (!(time < 0.0001)) {
        mask.BlendTimeToGo = time;
        mask.bPendingBlend = 1;
    } else if (bCanBlend) {
        mask.BlendTimeToGo = 0.f;
        child.Weight = mask.DesiredWeight;
    } else {
        mask.BlendTimeToGo = 0.0001f;
    }
}

// 821a3c40 and 821a3cc8: every child that counts has to agree
UBOOL UWarAnim_BlendPerBone::CanBlendOutFrom()
{
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).bRelevant && Children(i).Anim && !Children(i).Anim->CanBlendOutFrom())
            return 0;
    return 1;
}

UBOOL UWarAnim_BlendPerBone::CanBlendTo()
{
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).bRelevant && Children(i).Anim && !Children(i).Anim->CanBlendTo())
            return 0;
    return 1;
}

// 821a3d50: the source always has the full weight
void UWarAnim_BlendPerBone::SetChildTotalWeight(INT childIndex, FLOAT totalWeight)
{
    FAnimBlendChild& child = Children(childIndex);
    const FLOAT weight = childIndex == 0 ? totalWeight : child.Weight * totalWeight;
    child.TotalWeight = weight;
    child.Anim->TotalWeightAccumulator += weight;
}

static FBoneAtom ScaleAtom(const FBoneAtom& atom, FLOAT weight)
{
    FBoneAtom scaled = atom;
    scaled.Rotation = atom.Rotation * weight;
    scaled.Translation = atom.Translation * weight;
    scaled.Scale = atom.Scale * weight;
    return scaled;
}

// adds an atom to a sum that may still be empty
static void AddAtom(FBoneAtom& sum, const FBoneAtom& atom, FLOAT weight, bool& bHasSum, bool& bNormalize)
{
    if (bHasSum) {
        AccumulateAtom(sum, atom, weight);
        bNormalize = true;
    } else {
        sum = ScaleAtom(atom, weight);
        bHasSum = true;
    }
}

// 821a3db0: goes from the last mask to the source. each takes its part of the weight that is left.
void UWarAnim_BlendPerBone::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion) || !SkelComponent || !SkelComponent->SkeletalMesh)
        return;
    if (!Children.Num()) {
        GetChildPose(nullptr, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
        return;
    }
    INT lastChild = 0;
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).Weight > ZERO_ANIMWEIGHT_THRESH)
            lastChild = i;
    if (lastChild == 0) {
        GetChildPose(Children(0).Anim, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
        SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
        return;
    }

    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    const INT numBones = skeleton.Num();
    const bool bMeshSpace = RotationBlendType == 1;
    for (INT i = lastChild; i > 0; i--) {
        if (!(Children(i).Weight > ZERO_ANIMWEIGHT_THRESH))
            continue;
        FPerBoneMaskInfo& mask = MaskList(i - 1);
        ResizeAtoms(mask.MaskAtoms, numBones);
        if (bMeshSpace) {
            mask.TransformReqBoneIndex = 0;
            ResizeMatrices(mask.MeshSpaceTM, numBones);
        }
        GetChildPose(Children(i).Anim, SkelComponent, mask.MaskAtoms, desiredBones, Children(i).RootMotion, Children(i).bHasRootMotion);
    }
    ResizeAtoms(SourceAtoms, numBones);
    if (bMeshSpace) {
        ResizeMatrices(SourceMeshSpaceTM, numBones);
        ResizeMatrices(ResultMeshSpaceTM, numBones);
    }
    GetChildPose(Children(0).Anim, SkelComponent, SourceAtoms, desiredBones, Children(0).RootMotion, Children(0).bHasRootMotion);

    // the part of a child, from what the ones after it left
    const auto takeWeight = [this](INT childIndex, INT bone, FLOAT& used) {
        if (childIndex == 0)
            return ClampWeight(1.f - used);
        const FLOAT weight = ClampWeight(Children(childIndex).Weight * MaskList(childIndex - 1).PerBoneWeights(bone) * (1.f - used));
        used += weight;
        return weight;
    };

    INT lastRootMotionChild = -1;
    FLOAT rootMotionWeight = 0.f;
    bHasRootMotion = 0;
    for (INT b = 0; b < desiredBones.Num(); b++) {
        const INT bone = desiredBones(b);
        bool bInMeshSpace = false;
        for (INT i = lastChild; bMeshSpace && i > 0; i--) {
            if (!(Children(i).Weight > ZERO_ANIMWEIGHT_THRESH))
                continue;
            FPerBoneMaskInfo& mask = MaskList(i - 1);
            if (mask.TransformReqBoneIndex < mask.TransformReqBone.Num() && mask.TransformReqBone(mask.TransformReqBoneIndex) == bone) {
                bInMeshSpace = true;
                mask.TransformReqBoneIndex++;
            }
        }

        bool bHasSum = false, bNormalize = false;
        FLOAT used = 0.f;
        for (INT i = lastChild; i >= 0; i--) {
            if (!(Children(i).Weight > ZERO_ANIMWEIGHT_THRESH))
                continue;
            const FLOAT weight = takeWeight(i, bone, used);
            if (bone == 0 && Children(i).bHasRootMotion) {
                rootMotionWeight += weight;
                bHasRootMotion = 1;
                lastRootMotionChild = i;
            }
            FBoneAtom& atom = i > 0 ? MaskList(i - 1).MaskAtoms(bone) : SourceAtoms(bone);
            TArray<FMatrix>& meshSpace = i > 0 ? MaskList(i - 1).MeshSpaceTM : SourceMeshSpaceTM;
            if (bInMeshSpace) {
                meshSpace(bone) = MakeQuatMatrix(atom.Rotation, FVector{});
                if (bone != 0)
                    meshSpace(bone) = meshSpace(bone) * meshSpace(skeleton(bone).ParentIndex);
            }
            if (!(weight > ZERO_ANIMWEIGHT_THRESH))
                continue;
            if (bInMeshSpace && bone != 0)
                atom.Rotation = MatrixQuat(meshSpace(bone));
            if (weight < FULL_ANIMWEIGHT_THRESH)
                AddAtom(atoms(bone), atom, weight, bHasSum, bNormalize);
            else
                atoms(bone) = atom;
        }
        if (bNormalize)
            NormalizeQuat(atoms(bone).Rotation);
        if (bInMeshSpace) {
            ResultMeshSpaceTM(bone) = MakeQuatMatrix(atoms(bone).Rotation, FVector{});
            if (bone != 0)
                atoms(bone).Rotation = MatrixQuat(ResultMeshSpaceTM(bone) * MatrixInverse(ResultMeshSpaceTM(skeleton(bone).ParentIndex)));
        }

        if (bone == 0 && bHasRootMotion) {
            bool bHasMotion = false, bNormalizeMotion = false;
            used = 0.f;
            // only the first child with root motion is left here, with the weight of all
            for (INT i = lastRootMotionChild; i >= 0; i--) {
                if (!(Children(i).Weight > ZERO_ANIMWEIGHT_THRESH) || !Children(i).bHasRootMotion)
                    continue;
                AddAtom(rootMotionDelta, Children(i).RootMotion, takeWeight(i, 0, used) / rootMotionWeight, bHasMotion, bNormalizeMotion);
            }
            if (bNormalizeMotion)
                NormalizeQuat(rootMotionDelta.Rotation);
        }
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 821a0828
void UWarAnim_UpperBodyIKHack::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    UpdateListOfRequiredBones();
    MirrorNode = nullptr;
    TArray<UAnimNode*> nodes;
    meshComp->Animations->GetNodesByClass(nodes, UWarAnim_Mirror_Master::StaticClass());
    for (INT i = 0; i < nodes.Num() && !MirrorNode; i++)
        MirrorNode = Cast<UWarAnim_Mirror_Master>(nodes(i));
}

// 821a07f0
void UWarAnim_UpperBodyIKHack::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    UpdateListOfRequiredBones();
}

static void FindCopiedBones(TArray<FBoneCopyInfo>& copies, TArray<BYTE>& requiredBones, const USkeletalMesh* mesh)
{
    for (INT i = 0; i < copies.Num(); i++) {
        FBoneCopyInfo& copy = copies(i);
        copy.SrcBoneIndex = copy.SrcBoneName != NAME_None && mesh ? mesh->MatchRefBone(copy.SrcBoneName) : -1;
        copy.DstBoneIndex = copy.DstBoneName != NAME_None && mesh ? mesh->MatchRefBone(copy.DstBoneName) : -1;
        if (copy.SrcBoneIndex != -1 && copy.DstBoneIndex != -1) {
            requiredBones.AddItem(static_cast<BYTE>(copy.SrcBoneIndex));
            requiredBones.AddItem(static_cast<BYTE>(copy.DstBoneIndex));
        }
    }
}

// 821a0900
void UWarAnim_UpperBodyIKHack::UpdateListOfRequiredBones()
{
    RequiredBones.Empty();
    RequiredBonesMirrored.Empty();
    USkeletalMesh* const mesh = SkelComponent->SkeletalMesh;
    FindCopiedBones(BoneCopyArray, RequiredBones, mesh);
    FindCopiedBones(BoneCopyArrayMirrored, RequiredBonesMirrored, mesh);
    EnsureParentsPresent(RequiredBones, mesh);
    EnsureParentsPresent(RequiredBonesMirrored, mesh);
}

// 821a0ce0: puts bones where others are, the hands on the weapon's bones for example
void UWarAnim_UpperBodyIKHack::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    Super::GetBoneAtoms(atoms, desiredBones, rootMotionDelta, bHasRootMotion);
    const bool bMirrored = MirrorNode && MirrorNode->bIsMirrored;
    const TArray<BYTE>& requiredBones = bMirrored ? RequiredBonesMirrored : RequiredBones;
    const TArray<FBoneCopyInfo>& copies = bMirrored ? BoneCopyArrayMirrored : BoneCopyArray;
    if (requiredBones.Num() && copies.Num()) {
        const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
        ResizeMatrices(BoneTM, skeleton.Num());
        for (INT i = 0; i < requiredBones.Num(); i++) {
            const INT bone = requiredBones(i);
            BoneTM(bone) = BoneAtomMatrix(atoms(bone));
            if (bone != 0)
                BoneTM(bone) = BoneTM(bone) * BoneTM(skeleton(bone).ParentIndex);
        }
        for (INT i = 0; i < copies.Num(); i++) {
            const INT source = copies(i).SrcBoneIndex, target = copies(i).DstBoneIndex;
            if (source == -1 || target == -1)
                continue;
            MatrixRow(BoneTM(target), 3) = MatrixRow(BoneTM(source), 3);
            const FMatrix local = BoneTM(target) * MatrixInverse(BoneTM(skeleton(target).ParentIndex));
            atoms(target).Rotation = MatrixQuat(local);
            atoms(target).Translation = MatrixRow(local, 3);
        }
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 821a4f30: a blend time is in seconds of the animation at its normal speed
void UWarAnimNotify_ToggleSkelControl::Notify(UAnimNodeSequence* nodeSequence)
{
    if (!nodeSequence || !nodeSequence->SkelComponent || !nodeSequence->AnimSeq)
        return;
    for (INT i = 0; i < Controls.Num(); i++) {
        if (Controls(i).SeqNodeName != NAME_None && nodeSequence->NodeName != Controls(i).SeqNodeName)
            continue;
        USkelControlBase* const control = nodeSequence->SkelComponent->FindSkelControl(Controls(i).ControlName);
        if (!control)
            continue;
        const FLOAT rate = nodeSequence->AnimSeq->RateScale * nodeSequence->Rate;
        const FLOAT time = rate > 0.f ? BlendTime / rate : BlendTime;
        (bTurnOn ? control->BlendInTime : control->BlendOutTime) = time;
        control->SetSkelControlActive(bTurnOn);
    }
}
