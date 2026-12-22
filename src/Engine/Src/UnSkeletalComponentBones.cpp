// bones, sockets and attachments of USkeletalMeshComponent.
#include "Decomp.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnAnimUnwritten.h"
#include "UnComponentReattach.h"
#include "UnScript.h"
#include "UnWorld.h"

constexpr BYTE EX_IteratorNext = 0x31;

// 82194da8
void RemoveMatrixScaling(FMatrix& m)
{
    for (INT i = 0; i < 3; i++) {
        FVector& row = MatrixRow(m, i);
        const FLOAT squareSum = Dot(row, row);
        if (squareSum > 1e-8f)
            row = row * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
    }
}

// 82324350
FMatrix MakeRotationTranslationMatrix(const FRotator& rotation, const FVector& translation)
{
    FMatrix m = MakeRotationMatrix(rotation);
    MatrixRow(m, 3) = translation;
    return m;
}

// 823f6a10
FMatrix MakeScaleRotationTranslationMatrix(const FVector& scale, const FRotator& rotation, const FVector& translation)
{
    FMatrix m = MakeRotationTranslationMatrix(rotation, translation);
    MatrixRow(m, 0) = MatrixRow(m, 0) * scale.X;
    MatrixRow(m, 1) = MatrixRow(m, 1) * scale.Y;
    MatrixRow(m, 2) = MatrixRow(m, 2) * scale.Z;
    return m;
}

// 823ecb10
void USkeletalMeshComponent::AttachComponent(UActorComponent* component, FName boneName, FVector relativeLocation, FRotator relativeRotation,
                                             FVector relativeScale)
{
    if (IsPendingKill())
        return;
    component->DetachFromAny();
    if (ParentAnimComponent)
        return;

    FAttachment& attachment = Attachments(Attachments.AddZeroed());
    attachment.Component = component;
    attachment.BoneName = boneName;
    attachment.RelativeLocation = relativeLocation;
    attachment.RelativeRotation = relativeRotation;
    attachment.RelativeScale = relativeScale;

    if (!bAttached)
        return;
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex == -1)
        return;
    const FMatrix relative = MakeScaleRotationTranslationMatrix(relativeScale, relativeRotation, relativeLocation);
    component->ConditionalAttach(Scene, Owner, relative * SpaceBases(boneIndex) * LocalToWorld);
}

// 823ece68
void USkeletalMeshComponent::DetachComponent(UActorComponent* component)
{
    if (!component)
        return;
    for (INT i = 0; i < Attachments.Num(); i++) {
        if (Attachments(i).Component != component)
            continue;
        component->ConditionalDetach();
        Attachments.Remove(i);
        return;
    }
}

// 823f14c8
FMatrix USkeletalMeshComponent::GetBoneMatrix(INT boneIndex) const
{
    if (!ParentAnimComponent)
        return boneIndex >= 0 && boneIndex < SpaceBases.Num() ? SpaceBases(boneIndex) * LocalToWorld : MatrixIdentity;

    if (boneIndex < 0 || boneIndex >= ParentBoneMap.Num())
        return MatrixIdentity;
    const INT parentBone = ParentBoneMap(boneIndex);
    if (parentBone < 0 || parentBone >= ParentAnimComponent->SpaceBases.Num())
        return MatrixIdentity;
    return ParentAnimComponent->SpaceBases(parentBone) * LocalToWorld;
}

// 823f2690: the last sets win
UAnimSequence* USkeletalMeshComponent::FindAnimSequence(FName sequence)
{
    if (sequence == NAME_None)
        return nullptr;
    for (INT i = AnimSets.Num() - 1; i >= 0; i--)
        if (AnimSets(i))
            if (UAnimSequence* found = AnimSets(i)->FindAnimSequence(sequence))
                return found;
    return nullptr;
}

// 823f24c0
void USkeletalMeshComponent::SetPhysicsAsset(UPhysicsAsset* newPhysicsAsset)
{
    if (bHasPhysicsAssetInstance) {
        TermArticulated(nullptr);
        PhysicsAsset = newPhysicsAsset;
        if (newPhysicsAsset)
            InitArticulated(bSkelCompFixed);
    } else {
        PhysicsAsset = newPhysicsAsset;
    }
    bRequiredBonesUpToDate = 0;
}

// 823f27a0
void USkeletalMeshComponent::InstanceAnimTree(UAnimTree* animTree)
{
    Animations = animTree->CopyAnimTree(this);
    if (Animations) {
        InitAnimTree();
        AnimTreeTemplate = animTree;
    } else {
        AnimTreeTemplate = nullptr;
    }
}

// 823f2808
void USkeletalMeshComponent::UpdateParentBoneMap()
{
    ParentBoneMap.Empty();
    if (!SkeletalMesh || !ParentAnimComponent || !ParentAnimComponent->SkeletalMesh)
        return;
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkeletalMesh);
    ParentBoneMap.AddZeroed(skeleton.Num());
    for (INT i = 0; i < ParentBoneMap.Num(); i++)
        ParentBoneMap(i) = ParentAnimComponent->SkeletalMesh->MatchRefBone(skeleton(i).Name);
}

// 823f2d00
USkelControlBase* USkeletalMeshComponent::FindSkelControl(FName controlName)
{
    UAnimTree* tree = Cast<UAnimTree>(Animations);
    return tree ? tree->FindSkelControl(controlName) : nullptr;
}

// 823f2d58
UBOOL USkeletalMeshComponent::GetSocketWorldLocationAndRotation(FName socketName, FVector& location, FRotator& rotation)
{
    const USkeletalMeshSocket* socket = SkeletalMesh ? SkeletalMesh->FindSocket(socketName) : nullptr;
    if (!socket)
        return 0;
    const INT boneIndex = MatchRefBone(socket->BoneName);
    if (boneIndex == -1)
        return 0;
    const FMatrix m = MakeRotationTranslationMatrix(socket->RelativeRotation, socket->RelativeLocation) * GetBoneMatrix(boneIndex);
    location = MatrixRow(m, 3);
    rotation = MatrixRotator(m);
    return 1;
}

// 823f3ca8
FQuat USkeletalMeshComponent::GetBoneQuaternion(FName boneName, INT space)
{
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex == -1)
        return QuatIdentity;
    FMatrix m = space == 1 ? SpaceBases(boneIndex) : GetBoneMatrix(boneIndex);
    RemoveMatrixScaling(m);
    return MatrixQuat(m);
}

// 823f3eb0
FVector USkeletalMeshComponent::GetBoneLocation(FName boneName, INT space)
{
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex == -1)
        return FVector{};
    const FMatrix m = space == 1 ? SpaceBases(boneIndex) : GetBoneMatrix(boneIndex);
    return MatrixRow(m, 3);
}

// 823f4068
FVector USkeletalMeshComponent::GetBoneAxis(FName boneName, BYTE axis)
{
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex == -1 || (axis != AXIS_X && axis != AXIS_Y && axis != AXIS_Z))
        return FVector{};
    const FMatrix m = GetBoneMatrix(boneIndex);
    return SafeNormal(MatrixRow(m, axis == AXIS_X ? 0 : axis == AXIS_Y ? 1 : 2));
}

// 823f4928: the bone nearest to a place. bones that are not scaled over ignoreScale are left out.
FName USkeletalMeshComponent::FindClosestBone(FVector testLocation, FVector* boneLocation, FLOAT ignoreScale)
{
    INT closest = -1;
    if (SkeletalMesh) {
        const FVector local = TransformPoint(WorldToLocal, testLocation);
        FLOAT closestDistance = ANIM_BIG_NUMBER;
        for (INT i = 0; i < SpaceBases.Num(); i++) {
            const FMatrix& bone = SpaceBases(i);
            const FVector& xAxis = MatrixRow(bone, 0);
            if (!(ignoreScale < 0.f) && !(Dot(xAxis, xAxis) > ignoreScale * ignoreScale))
                continue;
            const FVector offset = local - MatrixRow(bone, 3);
            const FLOAT distance = Dot(offset, offset);
            if (distance < closestDistance) {
                closestDistance = distance;
                closest = i;
            }
        }
    }
    if (closest == -1) {
        if (boneLocation)
            *boneLocation = FVector{};
        return FName();
    }
    if (boneLocation)
        *boneLocation = TransformPoint(LocalToWorld, MatrixRow(SpaceBases(closest), 3));
    return RefSkeleton(SkeletalMesh)(closest).Name;
}

// 823f5418: the matrix from the component to the space of a bone controller, without scale
FMatrix USkeletalMeshComponent::CalcComponentToFrameMatrix(INT boneIndex, BYTE space, FName otherBoneName)
{
    FMatrix m = MatrixIdentity;
    switch (space) {
    case BCS_WorldSpace:
        m = LocalToWorld;
        break;
    case BCS_ActorSpace:
        m = Owner ? LocalToWorld * MatrixInverse(Owner->LocalToWorld()) : LocalToWorld;
        break;
    case BCS_ParentBoneSpace:
        if (boneIndex != 0)
            m = MatrixInverse(SpaceBases(RefSkeleton(SkeletalMesh)(boneIndex).ParentIndex));
        break;
    case BCS_BoneSpace:
        m = MatrixInverse(SpaceBases(boneIndex));
        break;
    case BCS_OtherBoneSpace: {
        const INT otherBone = MatchRefBone(otherBoneName);
        if (otherBone != -1)
            m = MatrixInverse(SpaceBases(otherBone));
        break;
    }
    default:
        break;
    }
    RemoveMatrixScaling(m);
    return m;
}

// 823f5a20
URB_BodyInstance* USkeletalMeshComponent::FindBodyInstanceNamed(FName boneName)
{
    if (PhysicsAsset && PhysicsAssetInstance)
        for (INT i = 0; i < PhysicsAsset->BodySetup.Num(); i++)
            if (PhysicsAsset->BodySetup(i)->BoneName == boneName)
                return PhysicsAssetInstance->Bodies(i);
    return nullptr;
}

// 823f1828
void USkeletalMeshComponent::execGetBoneMatrix(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(boneIndex);
    P_FINISH;
    *static_cast<FMatrix*>(Result) = GetBoneMatrix(boneIndex);
}

// 823f1948
void USkeletalMeshComponent::execMatchRefBone(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_FINISH;
    *static_cast<INT*>(Result) = MatchRefBone(boneName);
}

// 823f1a20
void USkeletalMeshComponent::execGetParentBone(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_FINISH;
    FName parentName;
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex != -1) {
        // children of the root have parent 0 and get no name
        const TArray<FMeshBone>& skeleton = RefSkeleton(SkeletalMesh);
        if (skeleton(boneIndex).ParentIndex > 0)
            parentName = skeleton(skeleton(boneIndex).ParentIndex).Name;
    }
    *static_cast<FName*>(Result) = parentName;
}

// 823f1b40
void USkeletalMeshComponent::execGetBoneNames(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<FName>, boneNames, TArray<FName>());
    P_FINISH;
    if (!SkeletalMesh) {
        boneNames->Empty();
        return;
    }
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkeletalMesh);
    boneNames->Empty(skeleton.Num());
    for (INT i = 0; i < skeleton.Num(); i++)
        boneNames->AddItem(skeleton(i).Name);
}

// 823f2550
void USkeletalMeshComponent::execSetEnableClothSimulation(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bInEnable);
    P_FINISH;
    if (!ClothSim && bInEnable) {
        InitClothSim(GetWorldPhysScene());
    } else if (ClothSim && !bInEnable) {
        // without its scene the cloth is gone already, the pointer stays
        if (ReleaseCloth(ClothSim, SceneIndex, bUseHardwareScene))
            ClothSim = nullptr;
    }
    bEnableClothSimulation = bInEnable;
}

// 823f2f28
void USkeletalMeshComponent::execFindAnimSequence(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(sequence);
    P_FINISH;
    *static_cast<UObject**>(Result) = FindAnimSequence(sequence);
}

// 823f2fd0
void USkeletalMeshComponent::execFindMorphTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(morphName);
    P_FINISH;
    *static_cast<UObject**>(Result) = FindMorphTarget(morphName);
}

// 823f3078
void USkeletalMeshComponent::execAttachComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UActorComponent, component);
    P_GET_NAME(boneName);
    P_GET_OPTX(FVector, relativeLocation, MakeVector(0.f, 0.f, 0.f));
    P_GET_OPTX(FRotator, relativeRotation, MakeRotator(0, 0, 0));
    P_GET_OPTX(FVector, relativeScale, MakeVector(1.f, 1.f, 1.f));
    P_FINISH;
    if (component)
        AttachComponent(component, boneName, relativeLocation, relativeRotation, relativeScale);
}

// 823f32e0
void USkeletalMeshComponent::execDetachComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UActorComponent, component);
    P_FINISH;
    if (component)
        DetachComponent(component);
}

// 823f3388
void USkeletalMeshComponent::execAttachComponentToSocket(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UActorComponent, component);
    P_GET_NAME(socketName);
    P_FINISH;
    if (!component || !SkeletalMesh)
        return;
    if (const USkeletalMeshSocket* socket = SkeletalMesh->FindSocket(socketName))
        AttachComponent(component, socket->BoneName, socket->RelativeLocation, socket->RelativeRotation, socket->RelativeScale);
}

// 823f34b8
void USkeletalMeshComponent::execGetSocketWorldLocationAndRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(socketName);
    P_GET_STRUCT_REF(FVector, location);
    P_GET_STRUCT_REF(FRotator, rotation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetSocketWorldLocationAndRotation(socketName, *location, *rotation);
}

// 823f3638
void USkeletalMeshComponent::execGetSocketByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(socketName);
    P_FINISH;
    *static_cast<UObject**>(Result) = SkeletalMesh ? SkeletalMesh->FindSocket(socketName) : nullptr;
}

// 823f36f8
void USkeletalMeshComponent::execFindComponentAttachedToBone(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_FINISH;
    UActorComponent* component = nullptr;
    if (boneName != NAME_None)
        for (INT i = 0; i < Attachments.Num() && !component; i++)
            if (Attachments(i).BoneName == boneName) {
                component = Attachments(i).Component;
                break;
            }
    *static_cast<UObject**>(Result) = component;
}

// 823f3810
void USkeletalMeshComponent::execIsComponentAttached(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UActorComponent, component);
    P_GET_NAME_OPTX(boneName, FName());
    P_FINISH;
    UBOOL bFound = 0;
    for (INT i = 0; i < Attachments.Num() && !bFound; i++)
        bFound = Attachments(i).Component == component && (boneName == NAME_None || Attachments(i).BoneName == boneName);
    *static_cast<UBOOL*>(Result) = bFound;
}

// 823f3a58
void USkeletalMeshComponent::execSetPhysicsAsset(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UPhysicsAsset, newPhysicsAsset);
    P_FINISH;
    SetPhysicsAsset(newPhysicsAsset);
}

// 823f3af8
void USkeletalMeshComponent::execSetParentAnimComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USkeletalMeshComponent, newParentAnimComp);
    P_FINISH;
    ParentAnimComponent = newParentAnimComp;
    UpdateParentBoneMap();
}

// 823f3b98
void USkeletalMeshComponent::execGetBoneQuaternion(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_GET_INT_OPTX(space, 0);
    P_FINISH;
    *static_cast<FQuat*>(Result) = GetBoneQuaternion(boneName, space);
}

// 823f3da8
void USkeletalMeshComponent::execGetBoneLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_GET_INT_OPTX(space, 0);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetBoneLocation(boneName, space);
}

// 823f3f70
void USkeletalMeshComponent::execGetBoneAxis(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_GET_BYTE(axis);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetBoneAxis(boneName, axis);
}

// 823f41d0
void USkeletalMeshComponent::execTransformToBoneSpace(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_GET_STRUCT(FVector, inPosition);
    P_GET_STRUCT(FRotator, inRotation);
    P_GET_STRUCT_REF(FVector, outPosition);
    P_GET_STRUCT_REF(FRotator, outRotation);
    P_FINISH;
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex == -1)
        return;
    const FMatrix m = MakeRotationTranslationMatrix(inRotation, inPosition) * MatrixInverse(GetBoneMatrix(boneIndex));
    *outPosition = MatrixRow(m, 3);
    *outRotation = MatrixRotator(m);
}

// 823f4598
void USkeletalMeshComponent::execTransformFromBoneSpace(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_GET_STRUCT(FVector, inPosition);
    P_GET_STRUCT(FRotator, inRotation);
    P_GET_STRUCT_REF(FVector, outPosition);
    P_GET_STRUCT_REF(FRotator, outRotation);
    P_FINISH;
    const INT boneIndex = MatchRefBone(boneName);
    if (boneIndex == -1)
        return;
    const FMatrix m = MakeRotationTranslationMatrix(inRotation, inPosition) * GetBoneMatrix(boneIndex);
    *outPosition = MatrixRow(m, 3);
    *outRotation = MatrixRotator(m);
}

// 823f4c08
void USkeletalMeshComponent::execFindClosestBone(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, testLocation);
    P_GET_STRUCT_REF(FVector, boneLocation);
    P_GET_OPTX(FLOAT, ignoreScale, -1.f);
    P_FINISH;
    *static_cast<FName*>(Result) = FindClosestBone(testLocation, boneLocation, ignoreScale);
}

// 823f4d70
void USkeletalMeshComponent::execSetAnimTreeTemplate(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UAnimTree, newTemplate);
    P_FINISH;
    Animations = nullptr;
    AnimTickArray.Empty();
    if (newTemplate)
        InstanceAnimTree(newTemplate);
    else
        AnimTreeTemplate = nullptr;
}

// 823f4e50
void USkeletalMeshComponent::execUpdateParentBoneMap(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateParentBoneMap();
}

// 823f4ec0
void USkeletalMeshComponent::execInitSkelControls(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    InitSkelControls();
}

// 823f4f30
void USkeletalMeshComponent::execFindSkelControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(controlName);
    P_FINISH;
    *static_cast<UObject**>(Result) = FindSkelControl(controlName);
}

// 823f4ff8
void USkeletalMeshComponent::execFindAnimNode(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(nodeName);
    P_FINISH;
    *static_cast<UObject**>(Result) = Animations ? Animations->FindAnimNode(nodeName) : nullptr;
}

// 823f50b8
void USkeletalMeshComponent::execAllAnimNodes(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(UAnimNode*, node, nullptr);
    P_FINISH;
    if (!Animations) {
        const INT endOffset = Stack.ReadWord();
        Stack.Code = &Stack.Node->Script(endOffset + 1);
        return;
    }
    TArray<UAnimNode*> nodes;
    if (baseClass && baseClass != UAnimNode::StaticClass())
        Animations->GetNodesByClass(nodes, baseClass);
    else
        Animations->GetNodes(nodes);

    const INT endOffset = Stack.ReadWord();
    BYTE* loopStart = Stack.Code;
    for (INT i = 0; i < nodes.Num(); i++) {
        *node = nodes(i);
        while (*Stack.Code != EX_IteratorPop && *Stack.Code != EX_IteratorNext) {
            alignas(16) BYTE buffer[64];
            Stack.Step(Stack.Object, buffer);
        }
        const BYTE token = *Stack.Code++;
        if (token == EX_IteratorPop)
            return;
        Stack.Code = loopStart;
    }
    *node = nullptr;
    Stack.Code = &Stack.Node->Script(endOffset + 1);
}

// 823f5350
void USkeletalMeshComponent::execFindMorphNode(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(nodeName);
    P_FINISH;
    UAnimTree* tree = Cast<UAnimTree>(Animations);
    *static_cast<UObject**>(Result) = tree ? tree->FindMorphNode(nodeName) : nullptr;
}

// 823f57c8
void USkeletalMeshComponent::execFindConstraintIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(constraintName);
    P_FINISH;
    *static_cast<INT*>(Result) = PhysicsAsset ? PhysicsAsset->FindConstraintIndex(constraintName) : -1;
}

// 823f5888
void USkeletalMeshComponent::execFindConstraintBoneName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(constraintIndex);
    P_FINISH;
    FName boneName;
    if (PhysicsAsset && constraintIndex >= 0 && constraintIndex < PhysicsAsset->ConstraintSetup.Num())
        boneName = PhysicsAsset->ConstraintSetup(constraintIndex)->JointName;
    *static_cast<FName*>(Result) = boneName;
}

// 823f5978
void USkeletalMeshComponent::execFindBodyInstanceNamed(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(boneName);
    P_FINISH;
    *static_cast<UObject**>(Result) = FindBodyInstanceNamed(boneName);
}

// 823f5a98: what was drawn in the last second is up to date
void USkeletalMeshComponent::execForceSkelUpdate(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    if (bUpdateSkelWhenNotRendered || !Owner || Owner->LastRenderTime > Owner->WorldInfo->TimeSeconds - 1.f)
        return;
    UpdateSkelPose(0.f, 1);
    if (bAttached)
        UpdateTransform();
}

// 823f5b78
void USkeletalMeshComponent::execUpdateAnimations(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    if (!Animations)
        return;
    TickTag++;
    Animations->AnimSetsUpdated();
}

// how a mesh lies in its component. bForceRawOffset leaves out the origin only.
static FMatrix MeshOffsetMatrix(const USkeletalMesh* mesh, UBOOL bForceRawOffset)
{
    const FMatrix rotation = MakeRotationMatrix(mesh->RotOrigin);
    if (bForceRawOffset)
        return rotation;
    FMatrix translation = MatrixIdentity;
    MatrixRow(translation, 3) = mesh->Origin;
    return translation * rotation;
}

// 823f1d40
void USkeletalMeshComponent::SetSkeletalMesh(USkeletalMesh* newMesh, UBOOL bKeepSpaceBases)
{
    if (!newMesh || newMesh == SkeletalMesh)
        return;
    USkeletalMesh* oldMesh = SkeletalMesh;
    TArray<FMatrix> oldSpaceBases;
    if (bKeepSpaceBases && oldMesh)
        oldSpaceBases = SpaceBases;
    {
        FComponentReattachContext reattach(this);
        const FMatrix oldOffset = oldMesh ? MeshOffsetMatrix(oldMesh, bForceRawOffset) : MatrixIdentity;
        SkeletalMesh = newMesh;
        SpaceBases.Empty();
        InitAnimTree();

        LocalToWorld = MeshOffsetMatrix(newMesh, bForceRawOffset) * (MatrixInverse(oldOffset) * LocalToWorld);
        WorldToLocal = MatrixInverse(LocalToWorld);
        UpdateParentBoneMap();
        bRequiredBonesUpToDate = 0;
    }

    if (oldSpaceBases.Num() > 0 && SpaceBases.Num() > 0) {
        const TArray<FMeshBone>& oldSkeleton = RefSkeleton(oldMesh);
        for (INT i = 0; i < oldSkeleton.Num(); i++) {
            const INT boneIndex = SkeletalMesh->MatchRefBone(oldSkeleton(i).Name);
            if (boneIndex != -1)
                SpaceBases(boneIndex) = oldSpaceBases(i);
        }
    }
}

// 823f3960
void USkeletalMeshComponent::execSetSkeletalMesh(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USkeletalMesh, newMesh);
    P_GET_UBOOL_OPTX(bKeepSpaceBases, 0);
    P_FINISH;
    SetSkeletalMesh(newMesh, bKeepSpaceBases);
}
