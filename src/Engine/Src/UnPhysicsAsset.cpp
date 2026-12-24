// the bodies and joints of a skeletal mesh.
#include "NxContactReport.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnParticleRender.h"
#include "UnScene.h"
#include "UnScript.h"
#include "UnPhysicsScene.h"
#include "UnRenderResource.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>

// the scale of the component and its actor together. bodies cannot be scaled by a different amount on each axis
static UBOOL GetUniformScale(const UPrimitiveComponent* component, FVector& scale)
{
    scale = component->Scale3D * component->Scale;
    if (const AActor* const owner = component->Owner)
        scale = MakeVector(owner->DrawScale3D.X * owner->DrawScale * scale.X, owner->DrawScale3D.Y * owner->DrawScale * scale.Y,
                           owner->DrawScale3D.Z * owner->DrawScale * scale.Z);
    return std::fabs(scale.X - scale.Y) < KINDA_SMALL_NUMBER && std::fabs(scale.Y - scale.Z) < KINDA_SMALL_NUMBER;
}

// 8245bf28
void UPhysicsAssetInstance::InitInstance(USkeletalMeshComponent* component, UPhysicsAsset* asset, UBOOL bFixed, FRBPhysScene* scene)
{
    Owner = component->Owner;
    USkeletalMesh* const mesh = component->SkeletalMesh;
    FVector scale;
    if (!scene || !mesh || !GetUniformScale(component, scale))
        return;
    if (Bodies.Num() != asset->BodySetup.Num() || Constraints.Num() != asset->ConstraintSetup.Num())
        return;

    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh);
    RootBodyIndex = INDEX_NONE;
    for (INT i = 0; i < skeleton.Num() && RootBodyIndex == INDEX_NONE; i++)
        RootBodyIndex = asset->FindBodyIndex(skeleton(i).Name);
    if (RootBodyIndex == INDEX_NONE)
        return;

    for (INT i = 0; i < Bodies.Num(); i++) {
        URB_BodyInstance* const body = Bodies(i);
        const INT bone = component->MatchRefBone(asset->BodySetup(i)->BoneName);
        if (bone == INDEX_NONE)
            continue;
        FMatrix transform = component->GetBoneMatrix(bone);
        RemoveScaling(transform);
        body->InitBody(asset->BodySetup(i), transform, scale, bFixed, component, scene);
        body->BodyIndex = i;
        if (body->bEnableBoneSpringLinear || body->bEnableBoneSpringAngular)
            body->EnableBoneSpring(body->bEnableBoneSpringLinear, body->bEnableBoneSpringAngular, transform);
    }
    for (INT i = 0; i < Constraints.Num(); i++) {
        Constraints(i)->InitConstraint(component, component, asset->ConstraintSetup(i), scale.X, Owner, component);
        Constraints(i)->ConstraintIndex = i;
    }

    for (INT i = 1; i < Bodies.Num(); i++)
        for (INT j = 0; j < i; j++) {
            FRigidBodyIndexPair pair;
            pair.Indices[0] = j;
            pair.Indices[1] = i;
            if (!CollisionDisableTable.Find(pair))
                continue;
            NxActor* const actorA = Bodies(i)->GetNxActor();
            NxActor* const actorB = Bodies(j)->GetNxActor();
            if (!actorA || !actorB)
                continue;
            NxScene* const nxScene = actorA->getScene();
            nxScene->setActorPairFlags(*actorA, *actorB, nxScene->getActorPairFlags(*actorA, *actorB) | NX_IGNORE_PAIR);
        }
}

// 8245c3d8: true when anything was in the scene that ends
UBOOL UPhysicsAssetInstance::TermInstance(FRBPhysScene* scene)
{
    UBOOL bTerminated = 0;
    for (INT i = 0; i < Constraints.Num(); i++)
        if (Constraints(i)->TermConstraint(scene, 0)) {
            bTerminated = 1;
            Constraints(i) = nullptr;
        }
    for (INT i = 0; i < Bodies.Num(); i++)
        if (Bodies(i)->TermBody(scene)) {
            bTerminated = 1;
            Bodies(i) = nullptr;
        }
    return bTerminated;
}

// 8245c4e8: the original adds up the first bodies and not the ones it has found, only their number counts
FLOAT UPhysicsAssetInstance::GetTotalMassBelowBone(FName inBoneName, UPhysicsAsset* inAsset, USkeletalMesh* inSkelMesh)
{
    if (!inAsset || !inSkelMesh)
        return 0.f;
    TArray<INT> below;
    inAsset->GetBodyIndicesBelow(below, inBoneName, inSkelMesh);
    FLOAT mass = 0.f;
    for (INT i = 0; i < below.Num(); i++)
        if (const NxActor* const actor = Bodies(i)->GetNxActor())
            mass += actor->getMass();
    return mass;
}

// 8245c5c0
void UPhysicsAssetInstance::SetNamedRBBoneSprings(UBOOL bEnable, const TArray<FName>& boneNames, FLOAT inBoneLinearSpring, FLOAT inBoneAngularSpring,
                                                  USkeletalMeshComponent* component)
{
    for (INT i = 0; i < boneNames.Num(); i++) {
        FMatrix target = component->GetBoneMatrix(component->MatchRefBone(boneNames(i)));
        URB_BodyInstance* const body = component->FindBodyInstanceNamed(boneNames(i));
        if (!body)
            continue;
        if (bEnable) {
            body->BoneLinearSpring = inBoneLinearSpring;
            body->BoneAngularSpring = inBoneAngularSpring;
        }
        body->EnableBoneSpring(bEnable, bEnable, target);
    }
}

// 82458e50
INT UPhysicsAsset::FindBodyIndex(FName boneName) const
{
    for (INT i = 0; i < BodySetup.Num(); i++)
        if (BodySetup(i)->BoneName == boneName)
            return i;
    return INDEX_NONE;
}

// 82458f10: the body of the bone counts too
void UPhysicsAsset::GetBodyIndicesBelow(TArray<INT>& indices, FName boneName, USkeletalMesh* mesh) const
{
    const INT top = mesh->MatchRefBone(boneName);
    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh);
    for (INT i = 0; i < BodySetup.Num(); i++) {
        INT bone = mesh->MatchRefBone(BodySetup(i)->BoneName);
        // a parent is always in front of its children
        if (bone > top)
            do
                bone = skeleton(bone).ParentIndex;
            while (bone != top && bone != 0);
        if (bone == top)
            indices.AddItem(i);
    }
}

// 82458728: 0 for a hit
UBOOL UPhysicsAsset::LineCheck(FCheckResult& result, USkeletalMeshComponent* component, const FVector& end, const FVector& start, const FVector& extent)
{
    FVector scale;
    if (!GetUniformScale(component, scale))
        return 1;
    const UBOOL bIsZeroExtent = extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f;
    FCheckResult hit;
    result.Time = 1.f;
    result.Item = INDEX_NONE;
    result.BoneName = FName();
    result.Component = nullptr;
    result.Material = nullptr;
    result.PhysMaterial = nullptr;
    for (INT i = 0; i < BodySetup.Num(); i++) {
        const URB_BodySetup* const setup = BodySetup(i);
        if (!(bIsZeroExtent ? setup->bBlockZeroExtent : setup->bBlockNonZeroExtent))
            continue;
        const INT bone = component->MatchRefBone(setup->BoneName);
        if (bone == INDEX_NONE)
            continue;
        FMatrix transform = component->GetBoneMatrix(bone);
        // a hidden bone is scaled to nothing
        if (!(KINDA_SMALL_NUMBER < std::fabs(MatrixDeterminant(transform))))
            continue;
        RemoveScaling(transform);
        hit.Time = 1.f;
        AggregateLineCheck(setup->AggGeom, hit, transform, scale, end, start, extent, 0);
        if (!(hit.Time < result.Time))
            continue;
        result = hit;
        result.Item = i;
        result.BoneName = setup->BoneName;
        result.Component = component;
        result.Actor = component->Owner;
        result.PhysMaterial = setup->PhysMaterial;
    }
    return !(result.Time < 1.f);
}

// 82459018: the meshes may be in use by the simulation, they go later
void URB_BodySetup::ClearShapeCache()
{
    PreCachedPhysData.Empty();
    for (INT i = 0; i < CollisionGeom.Num(); i++) {
        NxActorDesc* const actor = CollisionGeom(i);
        if (!actor)
            continue;
        for (u32 j = 0; j < actor->shapes.Size(); j++) {
            NxShapeDesc* const shape = actor->shapes[j];
            if (shape->ccdSkeleton)
                GPendingKillCCDSkeletons.AddItem(shape->ccdSkeleton);
            if (shape->type == NX_SHAPE_CONVEX)
                GPendingKillConvexMeshes.AddItem(static_cast<NxConvexShapeDesc*>(shape)->meshData);
            delete shape;
        }
        delete actor;
    }
    CollisionGeom.Empty();
    CollisionGeomScale3D.Empty();
}

// 82459340
void URB_BodySetup::PreCachePhysicsData()
{
    PreCachedPhysData.Empty();
    for (INT i = 0; i < PreCachedPhysScale.Num(); i++) {
        const INT index = PreCachedPhysData.AddZeroed();
        const FVector& scale = PreCachedPhysScale(i);
        // a mirrored shape is not cooked
        if (KINDA_SMALL_NUMBER < std::min(std::min(scale.X, scale.Y), scale.Z))
            MakeConvexCookedData(PreCachedPhysData(index), AggGeom, scale);
    }
    PreCachedPhysDataVersion = CurrentCachedPhysDataVersion;
}

// 8259f8e8
static void FreeRenderInfo(FKAggregateGeom& geom)
{
    auto* const info = static_cast<FKConvexGeomRenderInfo*>(geom.RenderInfo);
    if (!info)
        return;
    BeginReleaseResource(info->Vertices);
    BeginReleaseResource(info->Indices);
    BeginReleaseResource(info->VertexFactory);
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    delete info->Vertices;
    delete info->Indices;
    delete info->VertexFactory;
    delete info;
    geom.RenderInfo = nullptr;
}

// 82459548
void URB_BodySetup::BeginDestroy()
{
    Super::BeginDestroy();
    FreeRenderInfo(AggGeom);
}

// 82459580
void URB_BodySetup::FinishDestroy()
{
    ClearShapeCache();
    Super::FinishDestroy();
}

// 824595c8
void URB_BodySetup::PreSave()
{
    if (!IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject))
        PreCachePhysicsData();
}

// 82459768: the shapes are made again with or without their skeletons
void URB_BodySetup::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("bEnableContinuousCollisionDetection"))) {
        CollisionGeom.Empty();
        CollisionGeomScale3D.Empty();
    }
    Super::PostEditChange(property);
}

// calls the function with each body or joint of a component and with whether its name is in the list
template <class Function>
static void ForNamedBodies(const USkeletalMeshComponent* component, const TArray<FName>& boneNames, Function function)
{
    if (!component || !component->PhysicsAsset || !component->PhysicsAssetInstance)
        return;
    const TArray<URB_BodySetup*>& setups = component->PhysicsAsset->BodySetup;
    for (INT i = 0; i < setups.Num(); i++)
        function(component->PhysicsAssetInstance->Bodies(i), boneNames.FindItem(setups(i)->BoneName) != INDEX_NONE);
}

// 82247348
void UPhysicsAssetInstance::execSetLinearDriveScale(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newLinearSpringScale);
    P_GET_FLOAT(newLinearDampingScale);
    P_GET_FLOAT(newLinearForceLimitScale);
    P_FINISH;
    LinearSpringScale = newLinearSpringScale;
    LinearDampingScale = newLinearDampingScale;
    LinearForceLimitScale = newLinearForceLimitScale;
    for (INT i = 0; i < Constraints.Num(); i++) {
        URB_ConstraintInstance* const joint = Constraints(i);
        joint->SetLinearDriveParams(joint->LinearDriveSpring, joint->LinearDriveDamping, joint->LinearDriveForceLimit);
    }
}

// the joints read the scales of their asset
static void SetAngularScales(UPhysicsAssetInstance* instance, FLOAT spring, FLOAT damping, FLOAT forceLimit)
{
    instance->AngularSpringScale = spring;
    instance->AngularDampingScale = damping;
    instance->AngularForceLimitScale = forceLimit;
    for (INT i = 0; i < instance->Constraints.Num(); i++) {
        URB_ConstraintInstance* const joint = instance->Constraints(i);
        joint->SetAngularDriveParams(joint->AngularDriveSpring, joint->AngularDriveDamping, joint->AngularDriveForceLimit);
    }
}

// 822474a0
void UPhysicsAssetInstance::execSetAngularDriveScale(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newAngularSpringScale);
    P_GET_FLOAT(newAngularDampingScale);
    P_GET_FLOAT(newAngularForceLimitScale);
    P_FINISH;
    SetAngularScales(this, newAngularSpringScale, newAngularDampingScale, newAngularForceLimitScale);
}

// 822475f8: in parts of what the asset was made with
void UPhysicsAssetInstance::execSetAllMotorsAngularDriveStrength(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newAngularSpringStrength);
    P_GET_FLOAT(newAngularDampingStrength);
    P_GET_FLOAT(newAngularForceLimitStrength);
    P_GET_OBJECT(USkeletalMeshComponent, skelMeshComp);
    P_FINISH;
    if (!skelMeshComp)
        return;
    const UPhysicsAssetInstance* const defaults = skelMeshComp->PhysicsAsset->DefaultInstance;
    SetAngularScales(this, defaults->AngularSpringScale * newAngularSpringStrength, defaults->AngularDampingScale * newAngularDampingStrength,
                     defaults->AngularForceLimitScale * newAngularForceLimitStrength);
}

// 822478c0
void UPhysicsAssetInstance::execSetAllBodiesFixed(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewFixed);
    P_FINISH;
    for (INT i = 0; i < Bodies.Num(); i++)
        Bodies(i)->SetFixed(bNewFixed);
}

// 822479a0
void UPhysicsAssetInstance::execSetNamedBodiesFixed(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewFixed);
    P_GET_STRUCT(TArray<FName>, boneNames);
    P_GET_OBJECT(USkeletalMeshComponent, skelMesh);
    P_GET_UBOOL_OPTX(bSetOtherBodiesToComplement, 0);
    P_FINISH;
    ForNamedBodies(skelMesh, boneNames, [=](URB_BodyInstance* body, bool bIsNamed) {
        if (bIsNamed || bSetOtherBodiesToComplement)
            body->SetFixed(bIsNamed ? bNewFixed : !bNewFixed);
    });
}

// 82247bb0
void UPhysicsAssetInstance::execSetAllBodiesOnlyCollideWithPawns(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewOnlyPawns);
    P_FINISH;
    for (INT i = 0; i < Bodies.Num(); i++)
        Bodies(i)->SetOnlyCollideWithPawns(bNewOnlyPawns);
}

// 82247c90
void UPhysicsAssetInstance::execSetNamedBodiesOnlyCollideWithPawns(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewOnlyPawns);
    P_GET_STRUCT(TArray<FName>, boneNames);
    P_GET_OBJECT(USkeletalMeshComponent, skelMesh);
    P_GET_UBOOL_OPTX(bSetOtherBodiesToComplement, 0);
    P_FINISH;
    ForNamedBodies(skelMesh, boneNames, [=](URB_BodyInstance* body, bool bIsNamed) {
        if (bIsNamed || bSetOtherBodiesToComplement)
            body->SetOnlyCollideWithPawns(bIsNamed ? bNewOnlyPawns : !bNewOnlyPawns);
    });
}

// 82247ea0
void UPhysicsAssetInstance::execSetAllMotorsAngularPositionDrive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnableSwingDrive);
    P_GET_UBOOL(bEnableTwistDrive);
    P_FINISH;
    for (INT i = 0; i < Constraints.Num(); i++)
        Constraints(i)->SetAngularPositionDrive(bEnableSwingDrive, bEnableTwistDrive);
}

// 82247fd0
void UPhysicsAssetInstance::execSetNamedMotorsAngularPositionDrive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnableSwingDrive);
    P_GET_UBOOL(bEnableTwistDrive);
    P_GET_STRUCT(TArray<FName>, boneNames);
    P_GET_OBJECT(USkeletalMeshComponent, skelMeshComp);
    P_GET_UBOOL_OPTX(bSetOtherBodiesToComplement, 0);
    P_FINISH;
    if (!skelMeshComp || !skelMeshComp->PhysicsAsset || skelMeshComp->PhysicsAssetInstance != this)
        return;
    for (INT i = 0; i < Constraints.Num(); i++) {
        const URB_ConstraintSetup* const setup = skelMeshComp->PhysicsAsset->ConstraintSetup(Constraints(i)->ConstraintIndex);
        if (!setup)
            continue;
        if (boneNames.FindItem(setup->JointName) != INDEX_NONE)
            Constraints(i)->SetAngularPositionDrive(bEnableSwingDrive, bEnableTwistDrive);
        else if (bSetOtherBodiesToComplement)
            Constraints(i)->SetAngularPositionDrive(!bEnableSwingDrive, !bEnableTwistDrive);
    }
}

// 82248238
void UPhysicsAssetInstance::execSetAllMotorsAngularDriveParams(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newSpring);
    P_GET_FLOAT(newDamping);
    P_GET_FLOAT(newForceLimit);
    P_FINISH;
    for (INT i = 0; i < Constraints.Num(); i++)
        Constraints(i)->SetAngularDriveParams(newSpring, newDamping, newForceLimit);
}

// 82248390
void UPhysicsAssetInstance::execSetNamedRBBoneSprings(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnable);
    P_GET_STRUCT(TArray<FName>, boneNames);
    P_GET_FLOAT(inBoneLinearSpring);
    P_GET_FLOAT(inBoneAngularSpring);
    P_GET_OBJECT(USkeletalMeshComponent, skelMeshComp);
    P_FINISH;
    if (skelMeshComp)
        SetNamedRBBoneSprings(bEnable, boneNames, inBoneLinearSpring, inBoneAngularSpring, skelMeshComp);
}

// 82248530
void UPhysicsAssetInstance::execSetNamedBodiesBlockRigidBody(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewBlockRigidBody);
    P_GET_STRUCT(TArray<FName>, boneNames);
    P_GET_OBJECT(USkeletalMeshComponent, skelMesh);
    P_FINISH;
    ForNamedBodies(skelMesh, boneNames, [=](URB_BodyInstance* body, bool bIsNamed) {
        if (bIsNamed)
            body->SetBlockRigidBody(bNewBlockRigidBody);
    });
}

// 82458a00: 0 when the last body with a bone touches
UBOOL UPhysicsAsset::PointCheck(FCheckResult& result, USkeletalMeshComponent* component, const FVector& location, const FVector& extent)
{
    FVector scale;
    GetUniformScale(component, scale);
    result.Time = 1.f;
    FCheckResult hit;
    UBOOL touches = 0;
    for (INT i = 0; i < BodySetup.Num(); i++) {
        const URB_BodySetup* const setup = BodySetup(i);
        if (setup->BoneName == NAME_None || !component->SkeletalMesh)
            continue;
        const INT bone = component->SkeletalMesh->MatchRefBone(setup->BoneName);
        if (bone == INDEX_NONE)
            continue;
        FMatrix transform = component->GetBoneMatrix(bone);
        RemoveScaling(transform);
        touches = !AggregatePointCheck(setup->AggGeom, hit, transform, scale, location, extent);
        if (!touches)
            continue;
        result = hit;
        result.Item = i;
        result.BoneName = setup->BoneName;
        result.Component = component;
        result.Actor = component->Owner;
        result.PhysMaterial = setup->PhysMaterial;
    }
    return !touches;
}
// 825a17a8
FString UPhysicsAsset::GetDesc() { return Printf(TEXT("%d Bodies, %d Constraints"), BodySetup.Num(), ConstraintSetup.Num()); }

// 823ed5c8
UBOOL USkeletalMeshComponent::IsShown(const FSceneView* view) const { return (view->Family->ShowFlags & SHOW_SkeletalMeshes) != 0; }
// 8257d658
UBOOL USkeletalMeshComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD)
{
    return !PhysicsAsset || PhysicsAsset->PointCheck(result, this, location, extent);
}
// 8257d4d0: a box is stopped a little before it touches
UBOOL USkeletalMeshComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD)
{
    if (!PhysicsAsset || PhysicsAsset->LineCheck(result, this, end, start, extent))
        return 1;
    if (extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f)
        return 0;
    const FVector delta = MakeVector(end.X - start.X, end.Y - start.Y, end.Z - start.Z);
    const FLOAT size = std::sqrt(delta.X * delta.X + delta.Y * delta.Y + delta.Z * delta.Z);
    const FLOAT least = 0.1f / size;
    const FLOAT most = 4.f / size;
    const FLOAT back = least > 0.1f ? least : most > 0.1f ? 0.1f : most;
    const FLOAT time = result.Time - back;
    result.Time = time < 0.f ? 0.f : time < 1.f ? time : 1.f;
    result.Location = MakeVector(start.X + delta.X * result.Time, start.Y + delta.Y * result.Time, start.Z + delta.Z * result.Time);
    return 0;
}
