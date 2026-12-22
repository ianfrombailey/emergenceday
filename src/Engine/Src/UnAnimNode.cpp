// the base of the animation tree: nodes, blends of child poses and mirrored children.
#include "Decomp.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnScript.h"

INT UAnimNode::CurrentSearchTag;
UBOOL UAnimNode::bNodeSearching;

// 823d5fa8
void FillWithRefPose(TArray<FBoneAtom>& atoms, const TArray<BYTE>& requiredBones, const TArray<FMeshBone>& refSkeleton)
{
    for (INT i = 0; i < requiredBones.Num(); i++) {
        const INT boneIndex = requiredBones(i);
        const FJointPos& pose = refSkeleton(boneIndex).BonePos;
        atoms(boneIndex) = MakeBoneAtom(pose.Orientation, pose.Position, 1.f);
    }
}

// 823d6040
void EnsureParentsPresent(TArray<BYTE>& boneIndices, USkeletalMesh* mesh)
{
    // a parent that is put in takes the place of the bone, so the next turn looks at the parent's parent
    for (INT i = 0; i < boneIndices.Num();) {
        const BYTE boneIndex = boneIndices(i);
        if (boneIndex > 0 && boneIndex < RefSkeleton(mesh).Num()) {
            const BYTE parentIndex = static_cast<BYTE>(RefSkeleton(mesh)(boneIndex).ParentIndex);
            if (FindItem(boneIndices, parentIndex) == -1) {
                InsertItem(boneIndices, i, parentIndex);
                continue;
            }
        }
        i++;
    }
}

// 823d5f40
void UAnimNode::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    SkelComponent = meshComp;
    ProcessEvent(FindFunctionChecked(ENGINE_OnInit), nullptr);
}

// 823d5f90
void UAnimNode::AnimSetsUpdated()
{
    if (SkelComponent)
        NodeTickTag = SkelComponent->TickTag;
}

// 823d5ea0
void UAnimNode::OnBecomeRelevant()
{
    ProcessEvent(FindFunctionChecked(ENGINE_OnBecomeRelevant), nullptr);
}

// 823d5ef0
void UAnimNode::OnCeaseRelevant()
{
    ProcessEvent(FindFunctionChecked(ENGINE_OnCeaseRelevant), nullptr);
}

// 823d6108
void UAnimNode::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    rootMotionDelta = BoneAtomIdentity;
    bHasRootMotion = 0;
    FillWithRefPose(atoms, desiredBones, RefSkeleton(SkelComponent->SkeletalMesh));
}

// 823d6158
UBOOL UAnimNode::GetCachedResults(TArray<FBoneAtom>& outAtoms, FBoneAtom& outRootMotionDelta, INT& bOutHasRootMotion)
{
    if (NodeCachedAtomsTag != SkelComponent->CachedAtomsTag || CachedBoneAtoms.Num() != outAtoms.Num())
        return 0;
    outAtoms = CachedBoneAtoms;
    outRootMotionDelta = CachedRootMotionDelta;
    bOutHasRootMotion = bCachedHasRootMotion;
    return 1;
}

// 823d61e8
void UAnimNode::SaveCachedResults(const TArray<FBoneAtom>& newAtoms, const FBoneAtom& newRootMotionDelta, INT bNewHasRootMotion)
{
    // a single parent asks only once a frame
    if (ParentNodes.Num() < 2) {
        CachedBoneAtoms.Empty();
    } else {
        CachedBoneAtoms = newAtoms;
        CachedRootMotionDelta = newRootMotionDelta;
        bCachedHasRootMotion = bNewHasRootMotion;
    }
    NodeCachedAtomsTag = SkelComponent->CachedAtomsTag;
}

// 823d62e0
void UAnimNode::GetNodesInternal(TArray<UAnimNode*>& nodes)
{
    if (SearchTag != CurrentSearchTag) {
        SearchTag = CurrentSearchTag;
        nodes.AddItem(this);
    }
}

// 823d6288
void UAnimNode::GetNodes(TArray<UAnimNode*>& nodes)
{
    bNodeSearching = 1;
    CurrentSearchTag++;
    GetNodesInternal(nodes);
    bNodeSearching = 0;
}

template <class T>
static void Reserve(TArray<T*>& array, INT count)
{
    if (count > array.ArrayMax) {
        array.ArrayMax = count;
        array.Realloc(sizeof(T*), DEFAULT_ALIGNMENT);
    }
}

// 823d6328
void UAnimNode::GetNodesByClass(TArray<UAnimNode*>& nodes, UClass* baseClass)
{
    TArray<UAnimNode*> all;
    GetNodes(all);
    Reserve(nodes, all.Num());
    for (INT i = 0; i < all.Num(); i++)
        if (all(i)->IsA(baseClass))
            nodes.AddItem(all(i));
}

// 823d64c0
void UAnimNode::GetAnimSeqNodes(TArray<UAnimNodeSequence*>& nodes, FName synchGroup)
{
    TArray<UAnimNode*> all;
    GetNodes(all);
    Reserve(nodes, all.Num());
    for (INT i = 0; i < all.Num(); i++) {
        UAnimNodeSequence* sequence = Cast<UAnimNodeSequence>(all(i));
        if (sequence && (synchGroup == NAME_None || synchGroup == sequence->SynchGroupName))
            nodes.AddItem(sequence);
    }
}

// 823d6618
UAnimNode* UAnimNode::FindAnimNode(FName nodeName)
{
    TArray<UAnimNode*> all;
    GetNodes(all);
    for (INT i = 0; i < all.Num(); i++)
        if (all(i)->NodeName == nodeName)
            return all(i);
    return nullptr;
}

// 823d6760
UBOOL UAnimNode::IsChildOf(UAnimNode* node)
{
    if (!node)
        return 0;
    if (this == node)
        return 1;
    for (INT i = 0; i < ParentNodes.Num(); i++)
        if (ParentNodes(i)->IsChildOf(node))
            return 1;
    return 0;
}

// 823d3580
FIntPoint UAnimNode::GetConnectionLocation(INT connType, INT connIndex)
{
    if (connType == 0)
        return {NodePosX - ConnectorOffset, OutDrawY};
    return {0, 0};
}

// 823d7dc8
void UAnimNodeBlendBase::PlayAnim(UBOOL bLoop, FLOAT rate, FLOAT startTime)
{
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).Anim)
            Children(i).Anim->PlayAnim(bLoop, rate, startTime);
}

// 823d7e58
void UAnimNodeBlendBase::StopAnim()
{
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).Anim)
            Children(i).Anim->StopAnim();
}

// 823d67e0
void UAnimNodeBlendBase::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNode::InitAnim(meshComp, parent);
    for (INT i = 0; i < Children.Num(); i++) {
        if (!Children(i).Anim)
            continue;
        // the first parent sets a shared child up
        if (Children(i).Anim->ParentNodes.Num() == 0)
            Children(i).Anim->InitAnim(meshComp, this);
        Children(i).Anim->ParentNodes.AddItem(this);
    }
}

// 823d69f0
void UAnimNodeBlendBase::AnimSetsUpdated()
{
    UAnimNode::AnimSetsUpdated();
    for (INT i = 0; i < Children.Num(); i++) {
        UAnimNode* child = Children(i).Anim;
        if (child && SkelComponent && child->NodeTickTag != SkelComponent->TickTag)
            child->AnimSetsUpdated();
    }
}

// 823d6900
void UAnimNodeBlendBase::BuildTickArray(TArray<UAnimNode*>& outTickArray)
{
    for (INT i = 0; i < Children.Num(); i++) {
        UAnimNode* child = Children(i).Anim;
        if (!child)
            continue;
        INT parentsDone = 0;
        for (INT j = 0; j < child->ParentNodes.Num(); j++)
            if (child->ParentNodes(j)->NodeTickTag == child->SkelComponent->TickTag)
                parentsDone++;
        // the last parent to come by puts the child in
        if (parentsDone == child->ParentNodes.Num() && child->NodeTickTag != SkelComponent->TickTag) {
            outTickArray.AddItem(child);
            child->NodeTickTag = SkelComponent->TickTag;
            child->BuildTickArray(outTickArray);
        }
    }
}

// 823d6a88
void UAnimNodeBlendBase::SetChildTotalWeight(INT childIndex, FLOAT totalWeight)
{
    FAnimBlendChild& child = Children(childIndex);
    child.TotalWeight = child.Weight * totalWeight;
    child.Anim->TotalWeightAccumulator += child.Weight * totalWeight;
}

// 823d6ac0
void UAnimNodeBlendBase::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (!SkelComponent)
        return;
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).Anim)
            SetChildTotalWeight(i, totalWeight);
}

// 823d6b48
void UAnimNodeBlendBase::GetNodesInternal(TArray<UAnimNode*>& nodes)
{
    if (SearchTag == CurrentSearchTag)
        return;
    SearchTag = CurrentSearchTag;
    nodes.AddItem(this);
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i).Anim)
            Children(i).Anim->GetNodesInternal(nodes);
}

// 823d7d68
void UAnimNodeBlendBase::OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime)
{
    for (INT i = 0; i < ParentNodes.Num(); i++)
        ParentNodes(i)->OnChildAnimEnd(child, playedTime, excessTime);
}

// 823d8020: one body for both slots
void UAnimNodeBlendBase::OnAddChild(INT childIndex) { RenameChildConnectors(); }
void UAnimNodeBlendBase::OnRemoveChild(INT childIndex) { RenameChildConnectors(); }

// 823d7ec0
void UAnimNodeBlendBase::RenameChildConnectors()
{
    for (INT i = 0; i < Children.Num(); i++)
        Children(i).Name = FName(*Printf(TEXT("Child%d"), i + 1), 0, FNAME_Add, 1);
}

// 823d43e8
FIntPoint UAnimNodeBlendBase::GetConnectionLocation(INT connType, INT connIndex)
{
    if (connType == 0)
        return {NodePosX - ConnectorOffset, OutDrawY};
    if (connType == 1)
        return {NodePosX + DrawWidth + ConnectorOffset, Children(connIndex).DrawY};
    return {0, 0};
}

// 823d6be0
void UAnimNodeBlendBase::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    const auto useRefPose = [&](TArray<FBoneAtom>& pose, FBoneAtom& rootMotion, INT& bRootMotion) {
        rootMotion = BoneAtomIdentity;
        bRootMotion = 0;
        FillWithRefPose(pose, desiredBones, skeleton);
    };
    const auto getChildPose = [&](INT i, TArray<FBoneAtom>& pose, FBoneAtom& rootMotion, INT& bRootMotion) {
        if (!Children(i).Anim)
            useRefPose(pose, rootMotion, bRootMotion);
        else if (Children(i).bMirrorSkeleton)
            GetMirroredBoneAtoms(pose, i, desiredBones, rootMotion, bRootMotion);
        else
            Children(i).Anim->GetBoneAtoms(pose, desiredBones, rootMotion, bRootMotion);
    };
    if (Children.Num() == 0) {
        useRefPose(atoms, rootMotionDelta, bHasRootMotion);
        return;
    }

    INT lastChild = -1;
    for (INT i = 0; i < Children.Num(); i++) {
        if (!(Children(i).Weight > ZERO_ANIMWEIGHT_THRESH))
            continue;
        // one child has it all, no blend needed
        if (Children(i).Weight >= FULL_ANIMWEIGHT_THRESH) {
            getChildPose(i, atoms, rootMotionDelta, bHasRootMotion);
            SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
            return;
        }
        lastChild = i;
    }

    TArray<FBoneAtom> childAtoms;
    FLOAT rootMotionWeight = 0.f;
    INT lastRootMotionChild = -1;
    UBOOL bNoneBlended = 1;
    bHasRootMotion = 0;
    for (INT i = 0; i <= lastChild; i++) {
        FAnimBlendChild& child = Children(i);
        if (!(child.Weight > ZERO_ANIMWEIGHT_THRESH))
            continue;
        if (childAtoms.Num() == 0)
            childAtoms.AddZeroed(skeleton.Num());
        getChildPose(i, childAtoms, child.RootMotion, child.bHasRootMotion);
        if (child.bHasRootMotion) {
            bHasRootMotion = 1;
            rootMotionWeight += child.Weight;
            lastRootMotionChild = i;
        }
        for (INT j = 0; j < desiredBones.Num(); j++) {
            const INT boneIndex = desiredBones(j);
            if (bNoneBlended)
                atoms(boneIndex) = childAtoms(boneIndex) * child.Weight;
            else
                AccumulateAtom(atoms(boneIndex), childAtoms(boneIndex), child.Weight);
            if (i == lastChild)
                NormalizeQuat(atoms(boneIndex).Rotation);
        }
        bNoneBlended = 0;
    }

    // the root motion is shared out between the children that have some
    if (bHasRootMotion) {
        UBOOL bFirst = 1;
        for (INT i = 0; i <= lastRootMotionChild; i++) {
            const FAnimBlendChild& child = Children(i);
            if (!(child.Weight > ZERO_ANIMWEIGHT_THRESH) || !child.bHasRootMotion)
                continue;
            const FBoneAtom weighted = child.RootMotion * (child.Weight / rootMotionWeight);
            if (bFirst)
                rootMotionDelta = weighted;
            else
                AccumulateAtom(rootMotionDelta, weighted, 1.f);
            bFirst = 0;
        }
        NormalizeQuat(rootMotionDelta.Rotation);
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 823d7440
void UAnimNodeBlendBase::GetMirroredBoneAtoms(TArray<FBoneAtom>& atoms, INT childIndex, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    USkeletalMesh* mesh = SkelComponent->SkeletalMesh;
    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh);
    const auto getChildPose = [&](TArray<FBoneAtom>& pose, FBoneAtom& rootMotion) {
        if (UAnimNode* child = Children(childIndex).Anim) {
            child->GetBoneAtoms(pose, desiredBones, rootMotion, bHasRootMotion);
            return;
        }
        rootMotion = BoneAtomIdentity;
        bHasRootMotion = 0;
        FillWithRefPose(pose, desiredBones, skeleton);
    };
    // a mesh without a mirror table shows the child as it is
    if (mesh->SkelMirrorTable.Num() != atoms.Num()) {
        getChildPose(atoms, rootMotionDelta);
        return;
    }

    TArray<FBoneAtom> childAtoms;
    childAtoms.AddZeroed(atoms.Num());
    FBoneAtom childRootMotion;
    getChildPose(childAtoms, childRootMotion);

    // mirroring works on the bones in component space
    TArray<FMatrix> boneTM;
    boneTM.AddZeroed(skeleton.Num());
    for (INT i = 0; i < desiredBones.Num(); i++) {
        const INT boneIndex = desiredBones(i);
        boneTM(boneIndex) = BoneAtomMatrix(childAtoms(boneIndex));
        if (boneIndex > 0)
            boneTM(boneIndex) = boneTM(boneIndex) * boneTM(skeleton(boneIndex).ParentIndex);
    }

    TArray<UBOOL> mirrored;
    mirrored.AddZeroed(atoms.Num());
    const auto flipAxisOf = [&](INT boneIndex) -> BYTE {
        const BYTE axis = mesh->SkelMirrorTable(boneIndex).BoneFlipAxis;
        return axis != AXIS_NONE ? axis : static_cast<BYTE>(mesh->SkelMirrorFlipAxis);
    };
    for (INT i = 0; i < desiredBones.Num(); i++) {
        const INT boneIndex = desiredBones(i);
        if (mirrored(boneIndex))
            continue;
        const INT sourceIndex = mesh->SkelMirrorTable(boneIndex).SourceIndex;
        const BYTE flipAxis = flipAxisOf(boneIndex);
        if (boneIndex == 0) {
            rootMotionDelta = BoneAtomIdentity;
            if (bHasRootMotion && childRootMotion.Translation != MakeVector(0.f, 0.f, 0.f)) {
                FMatrix rootMotionTM = MatrixIdentity;
                MatrixRow(rootMotionTM, 3) = childRootMotion.Translation;
                MirrorMatrix(rootMotionTM, mesh->SkelMirrorAxis, flipAxis);
                rootMotionDelta.Translation = rootMotionTM.WPlane;
            }
        }
        if (boneIndex == sourceIndex) {
            MirrorMatrix(boneTM(boneIndex), mesh->SkelMirrorAxis, flipAxis);
        } else {
            // the pair changes places
            FMatrix bone = boneTM(boneIndex);
            FMatrix source = boneTM(sourceIndex);
            MirrorMatrix(bone, mesh->SkelMirrorAxis, flipAxisOf(sourceIndex));
            MirrorMatrix(source, mesh->SkelMirrorAxis, flipAxis);
            boneTM(boneIndex) = source;
            boneTM(sourceIndex) = bone;
            mirrored(sourceIndex) = 1;
        }
        mirrored(boneIndex) = 1;
    }

    for (INT i = 0; i < desiredBones.Num(); i++) {
        const INT boneIndex = desiredBones(i);
        const FMatrix& bone = boneTM(boneIndex);
        atoms(boneIndex) = MatrixBoneAtom(boneIndex == 0 ? bone : bone * MatrixInverse(boneTM(skeleton(boneIndex).ParentIndex)));
    }
}

// 823d8030
void UAnimNodeBlend::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (Children.Num() != 2)
        return;
    if (BlendTimeToGo != 0.f) {
        const FLOAT blendDelta = Child2WeightTarget - Child2Weight;
        if (std::fabs(blendDelta) > KINDA_SMALL_NUMBER && BlendTimeToGo > deltaSeconds) {
            Child2Weight += blendDelta / BlendTimeToGo * deltaSeconds;
            BlendTimeToGo -= deltaSeconds;
        } else {
            Child2Weight = Child2WeightTarget;
            BlendTimeToGo = 0.f;
        }
    }
    Children(0).Weight = 1.f - Child2Weight;
    Children(1).Weight = Child2Weight;
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}

// 823d80c8
void UAnimNodeBlend::SetBlendTarget(FLOAT blendTarget, FLOAT blendTime)
{
    Child2WeightTarget = blendTarget < 0.f ? 0.f : blendTarget < 1.f ? blendTarget : 1.f;
    if (!(blendTime > 0.f)) {
        Child2Weight = Child2WeightTarget;
        Children(0).Weight = 1.f - Child2Weight;
        Children(1).Weight = Child2Weight;
    }
    BlendTimeToGo = blendTime;
}

// 823d4aa0
FLOAT UAnimNodeBlend::GetSliderPosition(INT sliderIndex, INT valueIndex) { return Child2Weight; }

// 823d4aa8
void UAnimNodeBlend::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    Child2WeightTarget = newValue;
    Child2Weight = newValue;
}

// 823d4ab8
FString UAnimNodeBlend::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%3.2f"), Child2Weight); }
