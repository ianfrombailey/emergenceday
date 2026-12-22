// blend nodes that pick their weights themselves: crossfade, per bone, lists by speed, posture, physics and base.
#include "Decomp.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnScript.h"

// the blend of two rotations that goes the shorter way
static FQuat BlendRotation(const FQuat& a, const FQuat& b, FLOAT alpha)
{
    const FQuat scaledA = a * (1.f - alpha), scaledB = b * alpha;
    FQuat q = Dot(scaledA, b) < 0.f ? scaledB - scaledA : scaledB + scaledA;
    NormalizeQuat(q);
    return q;
}

static FVector BlendVector(const FVector& a, const FVector& b, FLOAT alpha) { return (b - a) * alpha + a; }

static FBoneAtom BlendAtom(const FBoneAtom& a, const FBoneAtom& b, FLOAT alpha)
{
    if (!(alpha > ZERO_ANIMWEIGHT_THRESH))
        return a;
    if (!(alpha < FULL_ANIMWEIGHT_THRESH))
        return b;
    return {BlendRotation(a.Rotation, b.Rotation, alpha), BlendVector(a.Translation, b.Translation, alpha),
            (b.Scale - a.Scale) * alpha + a.Scale};
}

// 823d8298
UAnimNodeSequence* UAnimNodeCrossfader::GetActiveChild()
{
    if (Children.Num() != 2 || !Children(0).Anim || !Children(1).Anim)
        return nullptr;
    return Cast<UAnimNodeSequence>(Children(Child2WeightTarget < 0.5f ? 0 : 1).Anim);
}

// 823d8128
void UAnimNodeCrossfader::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    UAnimNodeSequence* active = GetActiveChild();
    // the default is set on this node, which has no animation: the original does the same
    if (active && active->AnimSeqName == NAME_None)
        SetAnim(DefaultAnimSeqName);
}

// 823d81d0
void UAnimNodeCrossfader::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (!bDontBlendOutOneShot && PendingBlendOutTimeOneShot > 0.f) {
        UAnimNodeSequence* active = GetActiveChild();
        if (active && active->AnimSeq) {
            const FLOAT timeLeft = active->AnimSeq->SequenceLength - active->CurrentTime;
            if (!(timeLeft > PendingBlendOutTimeOneShot)) {
                SetBlendTarget(1.f - Child2WeightTarget, PendingBlendOutTimeOneShot);
                PendingBlendOutTimeOneShot = 0.f;
            }
        }
    }
    UAnimNodeBlend::TickAnim(deltaSeconds, totalWeight);
}

// 823d82e8
void UAnimNodeCrossfader::execPlayOneShotAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(sequence);
    P_GET_OPTX(FLOAT, blendInTime, 0.f);
    P_GET_OPTX(FLOAT, blendOutTime, 0.f);
    P_GET_UBOOL_OPTX(bDontBlendOut, 0);
    P_GET_OPTX(FLOAT, rate, 1.f);
    P_FINISH;
    if (Children.Num() != 2 || !Children(0).Anim || !Children(1).Anim || !SkelComponent || !SkelComponent->FindAnimSequence(sequence))
        return;
    // the hidden child takes the new animation
    UAnimNodeSequence* child = Cast<UAnimNodeSequence>(Children(Child2WeightTarget < 0.5f ? 1 : 0).Anim);
    if (!child)
        return;
    const FLOAT target = Child2WeightTarget < 0.5f ? 1.f : 0.f;
    PendingBlendOutTimeOneShot = blendOutTime;
    bDontBlendOutOneShot = bDontBlendOut;
    child->SetAnim(sequence);
    child->PlayAnim(0, rate, 0.f);
    SetBlendTarget(target, blendInTime);
}

// 823d8590
void UAnimNodeCrossfader::execBlendToLoopingAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(sequence);
    P_GET_OPTX(FLOAT, blendInTime, 0.f);
    P_GET_OPTX(FLOAT, rate, 1.f);
    P_FINISH;
    if (Children.Num() != 2 || !Children(0).Anim || !Children(1).Anim || !SkelComponent || !SkelComponent->FindAnimSequence(sequence))
        return;
    UAnimNodeSequence* child = Cast<UAnimNodeSequence>(Children(Child2WeightTarget < 0.5f ? 1 : 0).Anim);
    if (!child)
        return;
    const FLOAT target = Child2WeightTarget < 0.5f ? 1.f : 0.f;
    PendingBlendOutTimeOneShot = 0.f;
    bDontBlendOutOneShot = 1;
    child->SetAnim(sequence);
    child->PlayAnim(1, rate, 0.f);
    SetBlendTarget(target, blendInTime);
}

// 823d87a0: the first child is the source and always counts in full. one body for both classes
void UAnimNodeBlendPerBone::SetChildTotalWeight(INT childIndex, FLOAT totalWeight)
{
    FAnimBlendChild& child = Children(childIndex);
    const FLOAT weight = childIndex == 0 ? totalWeight : child.Weight * totalWeight;
    child.TotalWeight = weight;
    child.Anim->TotalWeightAccumulator += weight;
}

void UAnimNodeBlendMultiBone::SetChildTotalWeight(INT childIndex, FLOAT totalWeight)
{
    FAnimBlendChild& child = Children(childIndex);
    const FLOAT weight = childIndex == 0 ? totalWeight : child.Weight * totalWeight;
    child.TotalWeight = weight;
    child.Anim->TotalWeightAccumulator += weight;
}

// 823d8800
void UAnimNodeBlendPerBone::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("BranchStartBoneName"), 0, FNAME_Add, 1))
        BuildWeightList();
    UObject::PostEditChange(property);
}

// 823d88c8
void UAnimNodeBlendPerBone::BuildWeightList()
{
    if (!SkelComponent || !SkelComponent->SkeletalMesh)
        return;
    USkeletalMesh* mesh = SkelComponent->SkeletalMesh;
    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh);
    const INT numBones = skeleton.Num();
    Child2PerBoneWeight.Empty(numBones);
    Child2PerBoneWeight.AddZeroed(numBones);
    for (INT i = 0; i < numBones; i++) {
        UBOOL bStart = 0;
        for (INT j = 0; j < BranchStartBoneName.Num() && !bStart; j++) {
            const INT boneIndex = SkelComponent->MatchRefBone(BranchStartBoneName(j));
            bStart = boneIndex != -1 && boneIndex == i;
        }
        // everything below a start bone comes from the second child
        if (bStart)
            Child2PerBoneWeight(i) = 1.f;
        else if (i > 0)
            Child2PerBoneWeight(i) = Child2PerBoneWeight(skeleton(i).ParentIndex);
    }

    // the bones whose weight is not the root's are blended in component space
    LocalToCompReqBones.Empty();
    const FLOAT rootWeight = Child2PerBoneWeight(0);
    for (INT i = 0; i < numBones; i++)
        if (Child2PerBoneWeight(i) != rootWeight)
            LocalToCompReqBones.AddItem(static_cast<BYTE>(i));
    EnsureParentsPresent(LocalToCompReqBones, mesh);

    for (TArray<FMatrix>* bases : {&Child1CompSpace, &Child2CompSpace, &ResultCompSpace}) {
        bases->Empty(numBones);
        bases->AddZeroed(numBones);
    }
}

// 823d8c88
void IntersectBoneIndices(TArray<BYTE>& output, const TArray<BYTE>& a, const TArray<BYTE>& b)
{
    for (INT i = 0, j = 0; i < a.Num() && j < b.Num();) {
        if (b(j) > a(i)) {
            i++;
        } else if (b(j) < a(i)) {
            j++;
        } else {
            output.AddItem(a(i));
            i++;
            j++;
        }
    }
}

// 823d8d60
void UAnimNodeBlendPerBone::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    BuildWeightList();
}

void GetChildPose(UAnimNode* child, USkeletalMeshComponent* component, TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones,
                  FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (child) {
        child->GetBoneAtoms(atoms, desiredBones, rootMotionDelta, bHasRootMotion);
        return;
    }
    rootMotionDelta = BoneAtomIdentity;
    bHasRootMotion = 0;
    FillWithRefPose(atoms, desiredBones, RefSkeleton(component->SkeletalMesh));
}

// 823d8d98
void UAnimNodeBlendPerBone::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    if (!(Children(0).Weight < FULL_ANIMWEIGHT_THRESH)) {
        GetChildPose(Children(0).Anim, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
        SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
        return;
    }

    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    TArray<FBoneAtom> child1Atoms, child2Atoms;
    FBoneAtom child1RootMotion = BoneAtomIdentity, child2RootMotion = BoneAtomIdentity;
    INT bChild1HasRootMotion = 0, bChild2HasRootMotion = 0;
    child1Atoms.AddZeroed(skeleton.Num());
    GetChildPose(Children(0).Anim, SkelComponent, child1Atoms, desiredBones, child1RootMotion, bChild1HasRootMotion);
    child2Atoms.AddZeroed(skeleton.Num());
    GetChildPose(Children(1).Anim, SkelComponent, child2Atoms, desiredBones, child2RootMotion, bChild2HasRootMotion);

    INT localToCompReqIndex = 0;
    for (INT i = 0; i < desiredBones.Num(); i++) {
        const INT boneIndex = desiredBones(i);
        const FLOAT child2Weight = Child2PerBoneWeight(boneIndex) * Children(1).Weight;
        const UBOOL bNeedsCompSpace = localToCompReqIndex < LocalToCompReqBones.Num() && boneIndex == LocalToCompReqBones(localToCompReqIndex);
        const FBoneAtom &atom1 = child1Atoms(boneIndex), &atom2 = child2Atoms(boneIndex);
        FBoneAtom& atom = atoms(boneIndex);
        if (!bForceLocalSpaceBlend && bNeedsCompSpace) {
            const INT parentIndex = skeleton(boneIndex).ParentIndex;
            localToCompReqIndex++;
            FMatrix &comp1 = Child1CompSpace(boneIndex), &comp2 = Child2CompSpace(boneIndex), &result = ResultCompSpace(boneIndex);
            comp1 = BoneAtomMatrix(atom1);
            comp2 = BoneAtomMatrix(atom2);
            if (boneIndex > 0) {
                comp1 = comp1 * Child1CompSpace(parentIndex);
                comp2 = comp2 * Child2CompSpace(parentIndex);
            }
            // the rotation is blended in component space, the translation and scale stay local
            if (!(child2Weight > ZERO_ANIMWEIGHT_THRESH)) {
                result = comp1;
                atom = atom1;
            } else if (!(child2Weight < FULL_ANIMWEIGHT_THRESH)) {
                result = comp2;
                atom = atom2;
            } else {
                FBoneAtom blended = MatrixBoneAtom(comp1);
                const FQuat rotation2 = MatrixQuat(comp2);
                blended.Rotation = blended.Rotation * (1.f - child2Weight);
                if (Dot(blended.Rotation, rotation2) < 0.f)
                    blended.Rotation = blended.Rotation * -1.f;
                blended.Rotation = rotation2 * child2Weight + blended.Rotation;
                NormalizeQuat(blended.Rotation);
                result = BoneAtomMatrix(blended);
                atom.Translation = BlendVector(atom1.Translation, atom2.Translation, child2Weight);
                atom.Scale = (atom2.Scale - atom1.Scale) * child2Weight + atom1.Scale;
            }
            const FMatrix& parent = boneIndex > 0 ? ResultCompSpace(parentIndex) : MatrixIdentity;
            atom.Rotation = MatrixQuat(result * MatrixInverse(parent));
        } else {
            atom = BlendAtom(atom1, atom2, child2Weight);
        }

        // the root motion is blended as the root bone is
        if (boneIndex == 0) {
            bHasRootMotion = bChild1HasRootMotion || bChild2HasRootMotion;
            if (bChild1HasRootMotion && bChild2HasRootMotion)
                rootMotionDelta = BlendAtom(child1RootMotion, child2RootMotion, child2Weight);
            else if (bChild1HasRootMotion)
                rootMotionDelta = child1RootMotion;
            else if (bChild2HasRootMotion)
                rootMotionDelta = child2RootMotion;
        }
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// -1 to 1, 1 for NaN
static FLOAT ClampUnit(FLOAT f)
{
    if (f < -1.f)
        return -1.f;
    return f < 1.f ? f : 1.f;
}

// 823d9d78
void UAnimNodeBlendDirectional::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (const AActor* owner = SkelComponent->Owner) {
        // the way the owner moves against the way it looks, on the ground plane
        const FVector velocity = MakeVector(owner->Velocity.X, owner->Velocity.Y, 0.f);
        FLOAT targetDir = 0.f;
        if (!(std::fabs(velocity.X) < KINDA_SMALL_NUMBER) || !(std::fabs(velocity.Y) < KINDA_SMALL_NUMBER)) {
            const FVector velDir = SafeNormal(velocity);
            FVector lookDir = MakeRotationMatrix(owner->Rotation).XPlane;
            lookDir.Z = 0.f;
            lookDir = SafeNormal(lookDir);
            const FVector leftDir = SafeNormal(Cross(lookDir, MakeVector(0.f, 0.f, 1.f)));
            targetDir = std::acos(ClampUnit(Dot(lookDir, velDir)));
            if (Dot(leftDir, velDir) > 0.f)
                targetDir = -targetDir;
        }
        FLOAT deltaDir = targetDir - DirAngle;
        if (deltaDir > PI)
            deltaDir = static_cast<FLOAT>(deltaDir - 2 * PI);
        else if (deltaDir < -PI)
            deltaDir = static_cast<FLOAT>(deltaDir + 2 * PI);
        if (deltaDir != 0.f) {
            const FLOAT maxDelta = static_cast<FLOAT>(DirDegreesPerSecond * deltaSeconds * (PI / 180.0));
            deltaDir = deltaDir < -maxDelta ? -maxDelta : deltaDir < maxDelta ? deltaDir : maxDelta;
            FLOAT angle = DirAngle + deltaDir;
            while (angle > PI)
                angle -= static_cast<FLOAT>(2 * PI);
            while (angle < -PI)
                angle += static_cast<FLOAT>(2 * PI);
            DirAngle = angle;
        }
    }

    // forward, backward, left and right
    constexpr DOUBLE perQuarter = 2.0 / PI;
    if (DirAngle < -0.5 * PI) {
        Children(2).Weight = static_cast<FLOAT>(DirAngle * perQuarter + 2.0);
        Children(3).Weight = 0.f;
        Children(0).Weight = 0.f;
        Children(1).Weight = 1.f - Children(2).Weight;
    } else if (DirAngle < 0.f) {
        Children(2).Weight = static_cast<FLOAT>(-DirAngle * perQuarter);
        Children(3).Weight = 0.f;
        Children(0).Weight = 1.f - Children(2).Weight;
        Children(1).Weight = 0.f;
    } else if (DirAngle < 0.5 * PI) {
        Children(2).Weight = 0.f;
        Children(3).Weight = static_cast<FLOAT>(DirAngle * perQuarter);
        Children(0).Weight = 1.f - Children(3).Weight;
        Children(1).Weight = 0.f;
    } else {
        Children(2).Weight = 0.f;
        Children(3).Weight = static_cast<FLOAT>(-DirAngle * perQuarter + 2.0);
        Children(0).Weight = 0.f;
        Children(1).Weight = 1.f - Children(3).Weight;
    }
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}

// 823da210
void UAnimNodeBlendList::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    if (TargetWeight.Num() != Children.Num())
        InitTargetWeight();
    FLOAT weightSum = 0.f;
    for (INT i = 0; i < Children.Num(); i++)
        weightSum += Children(i).Weight;
    if (!(weightSum > ZERO_ANIMWEIGHT_THRESH))
        SetActiveChild(ActiveChildIndex, 0.f);
}

// 823da4d8
void UAnimNodeBlendList::InitTargetWeight()
{
    TargetWeight.Empty();
    if (Children.Num() > 0) {
        TargetWeight.AddZeroed(Children.Num());
        TargetWeight(0) = 1.f;
    }
}

// 823da2f8
void UAnimNodeBlendList::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (BlendTimeToGo > 0.f) {
        if (!(BlendTimeToGo > deltaSeconds)) {
            BlendTimeToGo = 0.f;
            for (INT i = 0; i < Children.Num(); i++)
                Children(i).Weight = TargetWeight(i);
        } else {
            for (INT i = 0; i < Children.Num(); i++)
                Children(i).Weight += (TargetWeight(i) - Children(i).Weight) / BlendTimeToGo * deltaSeconds;
            BlendTimeToGo -= deltaSeconds;
        }
    }
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}

// 823da3c8
void UAnimNodeBlendList::SetActiveChild(INT childIndex, FLOAT blendTime)
{
    if (childIndex < 0 || childIndex >= Children.Num())
        childIndex = 0;
    for (INT i = 0; i < Children.Num(); i++) {
        TargetWeight(i) = i == childIndex ? 1.f : 0.f;
        if (blendTime == 0.f)
            Children(i).Weight = TargetWeight(i);
    }
    BlendTimeToGo = blendTime;
    ActiveChildIndex = childIndex;
    if (bPlayActiveChild)
        if (UAnimNodeSequence* sequence = Cast<UAnimNodeSequence>(Children(childIndex).Anim))
            sequence->PlayAnim(sequence->bLooping, sequence->Rate, 0.f);
}

// 823da578: one body for both slots
void UAnimNodeBlendList::OnAddChild(INT childIndex)
{
    RenameChildConnectors();
    InitTargetWeight();
}
void UAnimNodeBlendList::OnRemoveChild(INT childIndex) { UAnimNodeBlendList::OnAddChild(childIndex); }

// 823da5c0
void UAnimNodeBlendByPosture::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (APawn* owner = SkelComponent ? Cast<APawn>(SkelComponent->Owner) : nullptr) {
        const INT child = owner->bIsCrouched ? 1 : 0;
        if (ActiveChildIndex != child)
            SetActiveChild(child, 0.1f);
    }
    UAnimNodeBlendList::TickAnim(deltaSeconds, totalWeight);
}

// 823da678
void UAnimNodeBlendBySpeed::OnBecomeRelevant()
{
    UAnimNode::OnBecomeRelevant();
    LastChannel = -1;
}

// 823da6d0
void UAnimNodeBlendBySpeed::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    const INT numChildren = Children.Num();
    if (numChildren >= 2 && Constraints.Num() >= numChildren) {
        Speed = CalcSpeed();
        INT channel = 0;
        while (channel < numChildren - 1 && Speed > Constraints(channel))
            channel++;
        // close to the lower limit it is not worth the change
        if (channel > 0) {
            const FLOAT lower = Constraints(channel - 1);
            if (!((Speed - lower) / (Constraints(channel) - lower) > BlendDownPerc))
                channel--;
        }
        if (channel != LastChannel) {
            SetActiveChild(channel, channel < LastChannel ? BlendDownTime : BlendUpTime);
            LastChannel = channel;
        }
    }
    UAnimNodeBlendList::TickAnim(deltaSeconds, totalWeight);
}

// 823da880
FLOAT UAnimNodeBlendBySpeed::CalcSpeed()
{
    const AActor* owner = SkelComponent ? SkelComponent->Owner : nullptr;
    if (!owner)
        return Speed;
    const FVector& v = bUseAcceleration ? owner->Acceleration : owner->Velocity;
    return std::sqrt(Dot(v, v));
}

// 823da8f0
void UAnimNodeMirror::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    if (bEnableMirroring)
        GetMirroredBoneAtoms(atoms, 0, desiredBones, rootMotionDelta, bHasRootMotion);
    else
        GetChildPose(Children(0).Anim, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 823dbc08
void UAnimNodeBlendMultiBone::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    for (INT i = 0; i < BlendTargetList.Num(); i++)
        if (BlendTargetList(i).InitTargetStartBone != NAME_None)
            SetTargetStartBone(i, BlendTargetList(i).InitTargetStartBone, BlendTargetList(i).InitPerBoneIncrease);
}

// 823dbc98
void UAnimNodeBlendMultiBone::PostEditChange(UProperty* property)
{
    for (INT i = 0; i < BlendTargetList.Num(); i++)
        if (property && (property->GetFName() == FName(TEXT("InitTargetStartBone"), 0, FNAME_Add, 1) ||
                         property->GetFName() == FName(TEXT("InitPerBoneIncrease"), 0, FNAME_Add, 1)))
            SetTargetStartBone(i, BlendTargetList(i).InitTargetStartBone, BlendTargetList(i).InitPerBoneIncrease);
    UObject::PostEditChange(property);
}

// 823dbe10
void UAnimNodeBlendMultiBone::SetTargetStartBone(INT targetIndex, FName startBoneName, FLOAT perBoneIncrease)
{
    FChildBoneBlendInfo& info = BlendTargetList(targetIndex);
    if (!SkelComponent)
        return;
    if (info.OldStartBone == startBoneName && info.OldBoneIncrease == perBoneIncrease && info.TargetRequiredBones.Num() > 0 &&
        SourceRequiredBones.Num() > 0)
        return;
    info.OldBoneIncrease = info.InitPerBoneIncrease = perBoneIncrease;
    info.OldStartBone = info.InitTargetStartBone = startBoneName;
    if (startBoneName == NAME_None) {
        info.TargetPerBoneWeight.Empty();
        return;
    }
    const INT startBone = SkelComponent->MatchRefBone(startBoneName);
    if (startBone == -1)
        return;

    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    info.TargetRequiredBones.Empty();
    info.TargetPerBoneWeight.Empty();
    info.TargetPerBoneWeight.AddZeroed(skeleton.Num());
    SourceRequiredBones.Empty();
    info.TargetPerBoneWeight(startBone) = perBoneIncrease;
    for (INT i = 0; i < info.TargetPerBoneWeight.Num(); i++) {
        // the weight grows from bone to bone down from the start bone
        if (i != startBone) {
            const FLOAT parentWeight = info.TargetPerBoneWeight(skeleton(i).ParentIndex);
            const FLOAT weight = parentWeight + perBoneIncrease;
            info.TargetPerBoneWeight(i) = parentWeight == 0.f ? 0.f : weight - 1.f >= 0.f ? 1.f : weight;
        }
        const FLOAT weight = info.TargetPerBoneWeight(i);
        if (weight > ZERO_ANIMWEIGHT_THRESH)
            info.TargetRequiredBones.AddItem(static_cast<BYTE>(i));
        else if (!(weight > FULL_ANIMWEIGHT_THRESH))
            SourceRequiredBones.AddItem(static_cast<BYTE>(i));
    }
}

// 823dc0a0
void UAnimNodeBlendMultiBone::execSetTargetStartBone(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(targetIndex);
    P_GET_NAME(startBoneName);
    P_GET_OPTX(FLOAT, perBoneIncrease, 1.f);
    P_FINISH;
    SetTargetStartBone(targetIndex, startBoneName, perBoneIncrease);
}

// 823dc1d0
void UAnimNodeBlendMultiBone::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    if (Children.Num() == 0) {
        GetChildPose(nullptr, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
        return;
    }
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    INT lastChild = -1;
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).Weight > ZERO_ANIMWEIGHT_THRESH)
            lastChild = i;
    if (lastChild == 0) {
        GetChildPose(Children(0).Anim, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
        SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
        return;
    }

    TArray<FBoneAtom> childAtoms;
    for (INT i = 0; i < desiredBones.Num(); i++) {
        const INT boneIndex = desiredBones(i);
        // the targets first, the source gets what they leave
        FLOAT accumulatedWeight = 0.f;
        UBOOL bNoneBlended = 1;
        for (INT j = lastChild; j >= 0; j--) {
            FAnimBlendChild& child = Children(j);
            if (!(child.Weight > ZERO_ANIMWEIGHT_THRESH))
                continue;
            const FLOAT weight = j > 0 ? BlendTargetList(j - 1).TargetPerBoneWeight(boneIndex) * child.Weight : 1.f - accumulatedWeight;
            if (childAtoms.Num() == 0)
                childAtoms.AddZeroed(skeleton.Num());
            if (child.Anim) {
                child.Anim->GetBoneAtoms(childAtoms, desiredBones, child.RootMotion, child.bHasRootMotion);
                bHasRootMotion = bHasRootMotion || child.bHasRootMotion;
                const FBoneAtom weighted = child.RootMotion * child.Weight;
                if (bNoneBlended) {
                    rootMotionDelta = weighted;
                } else {
                    rootMotionDelta.Rotation = rootMotionDelta.Rotation + weighted.Rotation;
                    rootMotionDelta.Translation = rootMotionDelta.Translation + weighted.Translation;
                    rootMotionDelta.Scale += weighted.Scale;
                }
            } else {
                FillWithRefPose(childAtoms, desiredBones, skeleton);
            }
            FBoneAtom &childAtom = childAtoms(boneIndex), &atom = atoms(boneIndex);
            if (Dot(childAtom.Rotation, atom.Rotation) < 0.f)
                childAtom.Rotation = childAtom.Rotation * -1.f;
            const FBoneAtom weighted = childAtom * weight;
            if (bNoneBlended) {
                atom = weighted;
            } else {
                atom.Rotation = atom.Rotation + weighted.Rotation;
                atom.Translation = atom.Translation + weighted.Translation;
                atom.Scale += weighted.Scale;
            }
            if (j == 0)
                NormalizeQuat(atom.Rotation);
            else
                accumulatedWeight += weight;
            bNoneBlended = 0;
        }
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 82260810
void UAnimNodeBlend::execSetBlendTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(blendTarget);
    P_GET_FLOAT(blendTime);
    P_FINISH;
    SetBlendTarget(blendTarget, blendTime);
}

// 822619e8
void UAnimNodeBlendList::execSetActiveChild(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(childIndex);
    P_GET_FLOAT(blendTime);
    P_FINISH;
    SetActiveChild(childIndex, blendTime);
}

// 82260a30
void UAnimNodeCrossfader::execGetAnimName(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UAnimNodeSequence* active = GetActiveChild();
    *static_cast<FName*>(Result) = active ? active->AnimSeqName : FName(NAME_None);
}

// 82260b18
void UAnimNodeCrossfader::execGetActiveChild(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UAnimNodeSequence**>(Result) = GetActiveChild();
}
