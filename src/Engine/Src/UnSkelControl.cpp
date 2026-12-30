// the controls that change single bones after the animation.
#include "Decomp.h"
#include "UnWorld.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnScript.h"

// 823f8478
void USkelControlBase::SetSkelControlActive(UBOOL bActive)
{
    for (USkelControlBase* control = this;; control = control->NextControl) {
        control->StrengthTarget = bActive ? 1.f : 0.f;
        control->BlendTimeToGo = bActive ? control->BlendInTime : control->BlendOutTime;
        if (!(control->BlendTimeToGo > 0.f)) {
            control->ControlStrength = control->StrengthTarget;
            control->BlendTimeToGo = 0.f;
        }
        if (!control->NextControl || !control->bPropagateSetActive)
            return;
    }
}

// 82263d60
void USkelControlBase::execSetSkelControlActive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bActive);
    P_FINISH;
    SetSkelControlActive(bActive);
}

// 82263e10
void USkelControlBase::execSetSkelControlStrength(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newStrength);
    P_GET_FLOAT(blendTime);
    P_FINISH;
    const FLOAT strength = newStrength < 0.f ? 0.f : newStrength < 1.f ? newStrength : 1.f;
    const FLOAT time = blendTime >= 0.f ? blendTime : 0.f;
    if (StrengthTarget != strength || time < BlendTimeToGo) {
        StrengthTarget = strength;
        BlendTimeToGo = time;
        if (!(time > 0.f)) {
            ControlStrength = strength;
            BlendTimeToGo = 0.f;
        }
    }
}

// 823f8238
void USkelControlBase::TickSkelControl(FLOAT deltaSeconds, USkeletalMeshComponent* component)
{
    if (bSetStrengthFromAnimNode && component && component->Animations) {
        if (!bInitializedCachedNodeList) {
            bInitializedCachedNodeList = 1;
            CachedNodeList.Empty();
            TArray<UAnimNode*> nodes;
            component->Animations->GetNodes(nodes);
            for (INT i = 0; i < nodes.Num(); i++)
                if (nodes(i) && nodes(i)->NodeName != NAME_None && FindItem(StrengthAnimNodeNameList, nodes(i)->NodeName) != -1)
                    CachedNodeList.AddItem(nodes(i));
        }
        FLOAT strength = 0.f;
        for (INT i = 0; i < CachedNodeList.Num(); i++)
            if (CachedNodeList(i) && CachedNodeList(i)->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH)
                strength += CachedNodeList(i)->NodeTotalWeight;
        ControlStrength = StrengthTarget = strength >= 1.f ? 1.f : strength;
    }

    if (BlendTimeToGo == 0.f && ControlStrength == StrengthTarget)
        return;
    if (BlendTimeToGo > deltaSeconds) {
        ControlStrength += (StrengthTarget - ControlStrength) / BlendTimeToGo * deltaSeconds;
        BlendTimeToGo -= deltaSeconds;
    } else {
        BlendTimeToGo = 0.f;
        ControlStrength = StrengthTarget;
    }
}

// 82196388
FLOAT USkelControlBase::GetBoneScale(INT boneIndex, USkeletalMeshComponent* component)
{
    return BoneScale;
}

// 823f84e8
FLOAT USkelControlBase::GetControlAlpha()
{
    return ControlStrength;
}

// 823f84f0
void USkelControlSingleBone::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones)
{
    bones.AddItem(boneIndex);
}

// the matrix a controller works from: its parent may be moved by the same controller
static FMatrix ParentMatrix(const USkeletalMeshComponent* component, INT boneIndex, const TArray<INT>& bones, const TArray<FMatrix>& newMatrices)
{
    if (boneIndex <= 0)
        return MatrixIdentity;
    const INT parent = RefSkeleton(component->SkeletalMesh)(boneIndex).ParentIndex;
    const INT moved = FindItem(bones, parent);
    return moved != -1 ? newMatrices(moved) : component->SpaceBases(parent);
}

static void PlaceBone(USkeletalMeshComponent* component, const TArray<FBoneAtom>& atoms, INT boneIndex)
{
    const FMatrix local = BoneAtomMatrix(atoms(boneIndex));
    if (boneIndex == 0)
        component->SpaceBases(0) = local;
    else
        component->SpaceBases(boneIndex) = local * component->SpaceBases(RefSkeleton(component->SkeletalMesh)(boneIndex).ParentIndex);
}

// the part of 823ed7e0 that runs one controller of a bone
void USkeletalMeshComponent::ApplySkelControl(USkelControlBase* control, INT boneIndex, TArray<FBoneAtom>& atoms)
{
    TArray<INT> bones;
    control->GetAffectedBones(boneIndex, this, bones);
    if (!bones.Num())
        return;
    TArray<FMatrix> newMatrices;
    control->CalculateNewBoneTransforms(boneIndex, this, newMatrices);
    const FLOAT alpha = control->GetControlAlpha();
    if (!newMatrices.Num() || !(alpha > ZERO_ANIMWEIGHT_THRESH))
        return;

    for (INT i = 0; i < bones.Num(); i++) {
        const INT bone = bones(i);
        const FBoneAtom target = MatrixBoneAtom(newMatrices(i) * MatrixInverse(ParentMatrix(this, bone, bones, newMatrices)));
        FBoneAtom& atom = atoms(bone);
        if (alpha >= FULL_ANIMWEIGHT_THRESH) {
            SpaceBases(bone) = newMatrices(i);
            atom = target;
            continue;
        }
        const FBoneAtom old = atom;
        atom = old * (1.f - alpha);
        AccumulateAtom(atom, target, alpha);
        NormalizeQuat(atom.Rotation);
        PlaceBone(this, atoms, bone);
    }

    const FLOAT scale = (control->GetBoneScale(boneIndex, this) - 1.f) * alpha + 1.f;
    if (scale != 1.f) {
        atoms(boneIndex).Scale *= scale;
        for (INT row = 0; row < 3; row++)
            MatrixRow(SpaceBases(boneIndex), row) = MatrixRow(SpaceBases(boneIndex), row) * scale;
    }

    // the bones between the first one that moved and this one follow
    for (INT bone = bones(0) + 1; bone < boneIndex; bone++)
        if (FindItem(bones, bone) == -1)
            PlaceBone(this, atoms, bone);
}

static bool IsActive(const USkelControlBase* control, UBOOL bRecentlyRendered)
{
    return (bRecentlyRendered || !control->bIgnoreWhenNotRendered) && control->ControlStrength > ZERO_ANIMWEIGHT_THRESH;
}
static bool IsAnyActive(const USkelControlBase* control, UBOOL bRecentlyRendered)
{
    for (; control; control = control->NextControl)
        if (IsActive(control, bRecentlyRendered))
            return true;
    return false;
}

// port: the bones before the first one that a controller may move. they need nothing but the mesh, so a pool thread may place them.
// gives how many of the required bones are placed
INT ComposeFreeBones(USkeletalMeshComponent* mesh)
{
    const UAnimTree* const tree = Cast<UAnimTree>(mesh->Animations);
    if (!mesh->SkeletalMesh || (tree && tree->PrioritizedSkelBranches.Num() > 0))
        return 0;
    const UBOOL bRecentlyRendered = GWorld->GetTimeSeconds() - mesh->LastRenderTime < 1.f;
    const UBOOL bNoControllers = !tree || mesh->SkelControlIndex.Num() <= 0 || mesh->bIgnoreControllers
        || (GIsGame && mesh->bIgnoreControllersWhenNotRendered && !bRecentlyRendered);
    INT done = 0;
    for (; done < mesh->RequiredBones.Num(); done++) {
        const INT boneIndex = mesh->RequiredBones(done);
        // (with a list of priorities a bone that waits for no pass is left out: the plain way does it)
        if (tree && boneIndex < tree->PriorityList.Num() && tree->PriorityList(boneIndex) != 0)
            break;
        if (!bNoControllers && mesh->SkelControlIndex(boneIndex) != 255 && IsAnyActive(tree->SkelControlLists(mesh->SkelControlIndex(boneIndex)).ControlHead, bRecentlyRendered))
            break;
        PlaceBone(mesh, mesh->LocalAtoms, boneIndex);
    }
    return done;
}

// 823ed7e0. from firstBone of the required bones on: those before it are placed
void USkeletalMeshComponent::ComposeSkeleton(TArray<FBoneAtom>& atoms, const TArray<BYTE>& requiredBones, INT firstBone)
{
    if (!SkeletalMesh)
        return;
    const UAnimTree* tree = Cast<UAnimTree>(Animations);
    const UBOOL bRecentlyRendered = GWorld->GetTimeSeconds() - LastRenderTime < 1.f;
    const UBOOL bNoControllers = bIgnoreControllers || (GIsGame && bIgnoreControllersWhenNotRendered && !bRecentlyRendered);

    // the branches the tree wants first go in a pass of their own
    for (INT pass = tree && tree->PrioritizedSkelBranches.Num() > 0 ? 1 : 0; pass >= 0; pass--) {
        for (INT i = firstBone; i < requiredBones.Num(); i++) {
            const INT boneIndex = requiredBones(i);
            if (tree && boneIndex < tree->PriorityList.Num() && tree->PriorityList(boneIndex) != pass)
                continue;
            PlaceBone(this, atoms, boneIndex);
            if (!tree || bNoControllers || SkelControlIndex.Num() <= 0 || SkelControlIndex(boneIndex) == 255)
                continue;
            for (USkelControlBase* control = tree->SkelControlLists(SkelControlIndex(boneIndex)).ControlHead; control; control = control->NextControl) {
                if (IsActive(control, bRecentlyRendered))
                    ApplySkelControl(control, boneIndex, atoms);
            }
        }
    }
}
