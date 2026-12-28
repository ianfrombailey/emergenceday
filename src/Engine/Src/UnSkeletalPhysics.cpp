// the rigid bodies and the cloth of a skeletal mesh.
#include "NpShapes.h"
#include "NxCloth.h"
#include "NxMeshes.h"
#include "VolumeIntegrals.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnPhysicsScene.h"
#include "UnSkeletalMesh.h"
#include "UnWorld.h"

#include "NxCooking.h"

#if defined(__vita__)
#include "UnBakeTour.h"
#endif
#include <cmath>

// calls the function with every body there is, and with its number
template <class Function>
static void ForEachActor(const UPhysicsAssetInstance* instance, Function function)
{
    if (!instance)
        return;
    for (INT i = 0; i < instance->Bodies.Num(); i++)
        if (NxActor* const actor = instance->Bodies(i)->GetNxActor())
            function(actor, i);
}

static bool CanBePushed(const NxActor* actor) { return actor->isDynamic() && !actor->readBodyFlag(NX_BF_KINEMATIC); }

// 82416210
NxActor* USkeletalMeshComponent::GetNxActor(FName boneName)
{
    if (!PhysicsAssetInstance)
        return BodyInstance ? BodyInstance->GetNxActor() : nullptr;
    if (!PhysicsAssetInstance->Bodies.Num())
        return nullptr;
    const INT index = boneName == FName() ? PhysicsAssetInstance->RootBodyIndex : PhysicsAsset->FindBodyIndex(boneName);
    return index == INDEX_NONE ? nullptr : PhysicsAssetInstance->Bodies(index)->GetNxActor();
}

// 824162d8
void USkeletalMeshComponent::SetRBCollisionGroup(WORD group)
{
    ForEachActor(PhysicsAssetInstance, [=, this](NxActor* actor, INT index) {
        const WORD bodyGroup = PhysicsAssetInstance->Bodies(index)->bOnlyCollideWithPawns ? static_cast<WORD>(RBGROUP_OnlyPawns) : group;
        NxShape* const* const shapes = actor->getShapes();
        for (u32 i = 0; i < actor->getNbShapes(); i++)
            shapes[i]->setGroup(bodyGroup);
    });
}

// 824163c0: the original does not scale the point
FVector USkeletalMeshComponent::GetRBPointVelocity(FVector point)
{
    const NxActor* const actor = GetNxActor();
    return actor ? N2UPosition(actor->getPointVelocity(U2NVector(point))) : FVector{};
}

// 824164a0
void USkeletalMeshComponent::WakeRigidBody(FName boneName)
{
    if (boneName == FName() && PhysicsAssetInstance)
        ForEachActor(PhysicsAssetInstance, [](NxActor* actor, INT) { actor->wakeUp(0.4f); });
    else if (NxActor* const actor = GetNxActor(boneName))
        actor->wakeUp(0.4f);
}

// 82416588
void USkeletalMeshComponent::SetBlockRigidBody(UBOOL bNewBlockRigidBody)
{
    ForEachActor(PhysicsAssetInstance, [=, this](NxActor* actor, INT index) {
        if (!PhysicsAsset->BodySetup(index)->bNoCollision && bNewBlockRigidBody)
            actor->clearActorFlag(NX_AF_DISABLE_COLLISION);
        else
            actor->raiseActorFlag(NX_AF_DISABLE_COLLISION);
    });
    BlockRigidBody = bNewBlockRigidBody & 1;
}

// 82416648
void USkeletalMeshComponent::SetNotifyRigidBodyCollision(UBOOL bNewNotifyRigidBodyCollision)
{
    ForEachActor(PhysicsAssetInstance, [=](NxActor* actor, INT) { actor->setGroup(bNewNotifyRigidBodyCollision ? ACTORGROUP_NotifyCollision : 0); });
    bNotifyRigidBodyCollision = bNewNotifyRigidBodyCollision & 1;
}

// 824166e0
URB_BodyInstance* USkeletalMeshComponent::GetRootBodyInstance()
{
    if (bUseSingleBodyPhysics)
        return Super::GetRootBodyInstance();
    if (!PhysicsAssetInstance || PhysicsAssetInstance->RootBodyIndex < 0 || PhysicsAssetInstance->RootBodyIndex >= PhysicsAssetInstance->Bodies.Num())
        return nullptr;
    URB_BodyInstance* const root = PhysicsAssetInstance->Bodies(PhysicsAssetInstance->RootBodyIndex);
    return root->GetNxActor() ? root : nullptr;
}

// 824167a0
void USkeletalMeshComponent::SetRBLinearVelocity(const FVector& newVel, UBOOL bAddToCurrent)
{
    ForEachActor(PhysicsAssetInstance, [&](NxActor* actor, INT) {
        NxVec3 velocity = U2NPosition(newVel);
        if (bAddToCurrent)
            velocity = velocity + actor->getLinearVelocity();
        actor->setLinearVelocity(velocity);
    });
}

// 824168a8: all bodies turn about the root
void USkeletalMeshComponent::SetRBAngularVelocity(const FVector& newAngVel, UBOOL bAddToCurrent)
{
    const NxActor* const root = PhysicsAssetInstance ? PhysicsAssetInstance->Bodies(PhysicsAssetInstance->RootBodyIndex)->GetNxActor() : nullptr;
    if (!root)
        return;
    const NxVec3 center = root->getGlobalPosition();
    ForEachActor(PhysicsAssetInstance, [&](NxActor* actor, INT) {
        NxVec3 angular = U2NVector(newAngVel);
        NxVec3 linear = angular.Cross(actor->getCMassGlobalPosition() - center);
        if (bAddToCurrent) {
            angular = angular + actor->getAngularVelocity();
            linear = linear + actor->getLinearVelocity();
        }
        actor->setAngularVelocity(angular);
        actor->setLinearVelocity(linear);
    });
}

// 82416aa0: without a bone the root goes there and the others keep their place around it
void USkeletalMeshComponent::SetRBPosition(const FVector& newPos, FName boneName)
{
    if (boneName != FName() || bUseSingleBodyPhysics) {
        Super::SetRBPosition(newPos, boneName);
        return;
    }
    URB_BodyInstance* const root = PhysicsAssetInstance ? PhysicsAssetInstance->Bodies(PhysicsAssetInstance->RootBodyIndex) : nullptr;
    if (!root || !root->GetNxActor())
        return;
    const FVector move = newPos - MatrixRow(root->GetUnrealWorldTM(), 3);
    root->GetNxActor()->setGlobalPosition(U2NPosition(newPos));
    ForEachActor(PhysicsAssetInstance, [&](NxActor* actor, INT index) {
        if (index != PhysicsAssetInstance->RootBodyIndex)
            actor->setGlobalPosition(U2NPosition(MatrixRow(PhysicsAssetInstance->Bodies(index)->GetUnrealWorldTM(), 3) + move));
    });
    if (Owner && Owner->Physics == PHYS_RigidBody)
        Owner->SyncActorToRBPhysics();
}

// 82416cb0: every body turns where it is, by as much as the root
void USkeletalMeshComponent::SetRBRotation(const FRotator& newRot, FName boneName)
{
    if (boneName != FName() || bUseSingleBodyPhysics) {
        Super::SetRBRotation(newRot, boneName);
        return;
    }
    URB_BodyInstance* const root = PhysicsAssetInstance ? PhysicsAssetInstance->Bodies(PhysicsAssetInstance->RootBodyIndex) : nullptr;
    if (!root || !root->GetNxActor())
        return;
    const FRotator turn = newRot - MatrixRotator(root->GetUnrealWorldTM());
    root->GetNxActor()->setGlobalOrientationQuat(U2NQuat(MatrixQuat(MakeRotationMatrix(newRot))));
    ForEachActor(PhysicsAssetInstance, [&](NxActor* actor, INT index) {
        if (index == PhysicsAssetInstance->RootBodyIndex)
            return;
        const FRotator rotation = MatrixRotator(PhysicsAssetInstance->Bodies(index)->GetUnrealWorldTM()) + turn;
        actor->setGlobalOrientationQuat(U2NQuat(MatrixQuat(MakeRotationMatrix(rotation))));
    });
    if (Owner && Owner->Physics == PHYS_RigidBody)
        Owner->SyncActorToRBPhysics();
}

// 82417000
void USkeletalMeshComponent::AddRadialImpulse(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange)
{
    if (bIgnoreRadialImpulse)
        return;
    ForEachActor(PhysicsAssetInstance, [&](NxActor* actor, INT) {
        if (CanBePushed(actor))
            AddRadialImpulseToActor(actor, origin, radius, strength, falloff, bVelChange);
    });
}

// 824170f8
void USkeletalMeshComponent::AddRadialForce(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff)
{
    if (bIgnoreRadialForce)
        return;
    ForEachActor(PhysicsAssetInstance, [&](NxActor* actor, INT) {
        if (CanBePushed(actor))
            AddRadialForceToActor(actor, origin, radius, strength, falloff);
    });
}

// 824171e8: the body of the first bone
URB_BodySetup* USkeletalMeshComponent::GetRBBodySetup() const
{
    if (!SkeletalMesh || !PhysicsAsset)
        return nullptr;
    const INT index = PhysicsAsset->FindBodyIndex(RefSkeleton(SkeletalMesh)(0).Name);
    return index == INDEX_NONE ? nullptr : PhysicsAsset->BodySetup(index);
}

// 82416fe8: the bones of a whole asset are moved with the pose
void USkeletalMeshComponent::UpdateRBKinematicData()
{
    if (bUseSingleBodyPhysics)
        Super::UpdateRBKinematicData();
}

// 82416ed0
void USkeletalMeshComponent::InitArticulated(UBOOL bFixed)
{
    if (!PhysicsAsset || !Owner || PhysicsAssetInstance)
        return;
    PhysicsAssetInstance = static_cast<UPhysicsAssetInstance*>(StaticConstructObject(UPhysicsAssetInstance::StaticClass(), GWorld, NAME_None,
        RF_Transactional | RF_Public, PhysicsAsset->DefaultInstance));
    PhysicsAssetInstance->CollisionDisableTable = PhysicsAsset->DefaultInstance->CollisionDisableTable;
    PhysicsAssetInstance->InitInstance(this, PhysicsAsset, bFixed, GWorld->RBPhysScene);
}

// 82416fa0
void USkeletalMeshComponent::TermArticulated(FRBPhysScene* scene)
{
    if (PhysicsAssetInstance && PhysicsAssetInstance->TermInstance(scene))
        PhysicsAssetInstance = nullptr;
}

// 82417260
void USkeletalMeshComponent::InitComponentRBPhys(UBOOL bFixed)
{
    if (!GWorld->RBPhysScene)
        return;
    bSkelCompFixed = bFixed & 1;
    if (bUseSingleBodyPhysics)
        Super::InitComponentRBPhys(bFixed);
    else if (bHasPhysicsAssetInstance)
        InitArticulated(bFixed);
    if (bEnableClothSimulation)
        InitClothSim(GWorld->RBPhysScene);
    for (INT i = 0; i < Attachments.Num(); i++)
        if (Attachments(i).Component)
            Attachments(i).Component->InitComponentRBPhys(bSkelCompFixed);
}

// 82417348: a body that is always fixed stays so
void USkeletalMeshComponent::SetComponentRBFixed(UBOOL bFixed)
{
    bSkelCompFixed = bFixed & 1;
    if (bUseSingleBodyPhysics) {
        Super::SetComponentRBFixed(bFixed);
        return;
    }
    if (!PhysicsAssetInstance)
        return;
    for (INT i = 0; i < PhysicsAssetInstance->Bodies.Num(); i++)
        PhysicsAssetInstance->Bodies(i)->SetFixed(bFixed || PhysicsAsset->BodySetup(i)->bFixed);
}

// 824179f8
static void TermClothSim(USkeletalMeshComponent* component, const FRBPhysScene* scene)
{
    if (!component->ClothSim || (scene && component->SceneIndex != scene->SceneIndex))
        return;
    if (ReleaseCloth(component->ClothSim, component->SceneIndex, component->bUseHardwareScene))
        component->ClothSim = nullptr;
}

// 82417408
void USkeletalMeshComponent::TermComponentRBPhys(FRBPhysScene* scene)
{
    Super::TermComponentRBPhys(scene);
    TermArticulated(scene);
    for (INT i = 0; i < Attachments.Num(); i++)
        if (Attachments(i).Component)
            Attachments(i).Component->TermComponentRBPhys(scene);
    TermClothSim(this, scene);
}
// the cloth writes into arrays of the component, so it ends with it
void USkeletalMeshComponent::FinishDestroy()
{
    TermClothSim(this, nullptr);
    Super::FinishDestroy();
}

// 824174b0
void USkeletalMeshComponent::SetHasPhysicsAssetInstance(UBOOL bHasInstance)
{
    if (bHasInstance && !bHasPhysicsAssetInstance) {
        // the bodies are made where the bones are
        UpdateSkelPose(0.f, 1);
        InitArticulated(bSkelCompFixed);
    } else if (!bHasInstance && bHasPhysicsAssetInstance) {
        TermArticulated(nullptr);
    }
    bHasPhysicsAssetInstance = bHasInstance & 1;
}

// false when the scene is gone, and the cloth with it
UBOOL ReleaseCloth(void* cloth, INT sceneIndex, UBOOL bHardwareScene)
{
    NxScene* const scene = FindNxScene(sceneIndex, bHardwareScene ? PHYS_SCENE_Hardware : PHYS_SCENE_Software);
    if (!scene)
        return 0;
    scene->releaseCloth(*static_cast<NxCloth*>(cloth));
    return 1;
}

// 823f7118: the cooked cloth of the mesh, made at the first use of a scale
static NxClothMesh* GetClothMeshForScale(USkeletalMesh* mesh, FLOAT scale)
{
    for (INT i = 0; i < mesh->ClothMesh.Num(); i++)
        if (std::fabs(scale - mesh->ClothMeshScale(i)) < KINDA_SMALL_NUMBER)
            return static_cast<NxClothMesh*>(mesh->ClothMesh(i));
    if (!mesh->ClothToGraphicsVertMap.Num())
        return nullptr;
#if defined(__vita__)
    // (such a tour keeps no vertices to make it from)
    if (IsTourUndrawn())
        return nullptr;
#endif

    TArray<NxVec3> vertices;
    const TArray<FSkelMeshChunk>& chunks = LODModels(mesh)(0).Chunks;
    for (INT i = 0; i < chunks.Num(); i++) {
        for (INT v = 0; v < chunks(i).RigidVertices.Num(); v++)
            vertices.AddItem(U2NPosition(chunks(i).RigidVertices(v).Position * scale));
        for (INT v = 0; v < chunks(i).SoftVertices.Num(); v++)
            vertices.AddItem(U2NPosition(chunks(i).SoftVertices(v).Position * scale));
    }
    TArray<NxVec3> points;
    for (INT i = 0; i < mesh->ClothToGraphicsVertMap.Num(); i++)
        points.AddItem(vertices(mesh->ClothToGraphicsVertMap(i)));

    NxSimpleTriangleMesh desc;
    desc.numVertices = points.Num();
    desc.numTriangles = mesh->ClothIndexBuffer.Num() / 3;
    desc.pointStrideBytes = sizeof(NxVec3);
    desc.triangleStrideBytes = 3 * sizeof(INT);
    desc.points = points.GetData();
    desc.triangles = mesh->ClothIndexBuffer.GetData();
    TArray<BYTE> cookedData;
    FNxMemoryBuffer buffer(&cookedData);
    NxCookClothMesh(desc, buffer);
    NxClothMesh* const cloth = GNovodexSDK->createClothMesh(buffer);
    mesh->ClothMesh.AddItem(cloth);
    mesh->ClothMeshScale.AddItem(scale);
    return cloth;
}

// 82417600
void USkeletalMeshComponent::InitClothSim(FRBPhysScene* scene)
{
    if (!SkeletalMesh || !scene || ClothSim)
        return;
    FVector scale = Scale3D * Scale;
    if (Owner)
        scale = MakeVector(Owner->DrawScale3D.X * Owner->DrawScale * scale.X, Owner->DrawScale3D.Y * Owner->DrawScale * scale.Y,
                           Owner->DrawScale3D.Z * Owner->DrawScale * scale.Z);
    if (!(std::fabs(scale.X - scale.Y) < KINDA_SMALL_NUMBER && std::fabs(scale.Y - scale.Z) < KINDA_SMALL_NUMBER))
        return;
    NxClothDesc desc;
    desc.clothMesh = GetClothMeshForScale(SkeletalMesh, scale.X);
    if (!desc.clothMesh)
        return;

    // the sdk writes into these after every step
    const INT numVertices = SkeletalMesh->ClothToGraphicsVertMap.Num();
    const INT numIndices = SkeletalMesh->ClothIndexBuffer.Num();
    ClothMeshPosData.Empty();
    ClothMeshPosData.AddZeroed(numVertices);
    ClothMeshNormalData.Empty();
    ClothMeshNormalData.AddZeroed(numVertices);
    ClothMeshIndexData.Empty();
    ClothMeshIndexData.AddZeroed(numIndices);
    desc.meshData.verticesPosBegin = ClothMeshPosData.GetData();
    desc.meshData.verticesNormalBegin = ClothMeshNormalData.GetData();
    desc.meshData.verticesPosByteStride = sizeof(FVector);
    desc.meshData.verticesNormalByteStride = sizeof(FVector);
    desc.meshData.maxVertices = ClothMeshPosData.Num();
    desc.meshData.numVerticesPtr = reinterpret_cast<u32*>(&NumClothMeshVerts);
    desc.meshData.indicesBegin = ClothMeshIndexData.GetData();
    desc.meshData.indicesByteStride = sizeof(INT);
    desc.meshData.maxIndices = ClothMeshIndexData.Num();
    desc.meshData.numIndicesPtr = reinterpret_cast<u32*>(&NumClothMeshIndices);
    desc.density = SkeletalMesh->ClothDensity;
    FMatrix transform = LocalToWorld;
    RemoveScaling(transform);
    desc.globalPose = U2NTransform(transform);

    ClothSim = FindNxScene(scene->SceneIndex, bUseHardwareScene ? PHYS_SCENE_Hardware : PHYS_SCENE_Software)->createCloth(desc);
    SceneIndex = scene->SceneIndex;
    UpdateClothParams();
    SetClothExternalForce(ClothExternalForce);
}

static FLOAT ClampToOne(FLOAT value) { return value >= 0.f ? (value >= 1.f ? 1.f : value) : 0.f; }

// 82417a88
void USkeletalMeshComponent::UpdateClothParams()
{
    NxCloth* const cloth = static_cast<NxCloth*>(ClothSim);
    if (!cloth || !SkeletalMesh)
        return;
    cloth->setThickness(SkeletalMesh->ClothThickness * U2PScale);
    cloth->setBendingStiffness(ClampToOne(SkeletalMesh->ClothBendStiffness));
    cloth->setStretchingStiffness(ClampToOne(SkeletalMesh->ClothStretchStiffness));
    cloth->setDampingCoefficient(SkeletalMesh->ClothDamping);
    cloth->setSolverIterations(SkeletalMesh->ClothIterations);
    cloth->setFriction(SkeletalMesh->ClothFriction);
    u32 flags = cloth->getFlags() & ~(NX_CLF_BENDING | NX_CLF_DAMPING);
    if (SkeletalMesh->bEnableClothBendConstraints)
        flags |= NX_CLF_BENDING;
    if (SkeletalMesh->bEnableClothDamping)
        flags |= NX_CLF_DAMPING;
    cloth->setFlags(flags);
}

// 82417ca8
void USkeletalMeshComponent::SetClothExternalForce(const FVector& inForce)
{
    if (NxCloth* const cloth = static_cast<NxCloth*>(ClothSim))
        cloth->setExternalAcceleration(U2NPosition(inForce));
    ClothExternalForce = inForce;
}

// where a bone is in the world without scale, worked out once for each blend
struct FWorldBone {
    FMatrix Transform;
    INT Update;
};
static TArray<FWorldBone> WorldBones; // 82c0d35c
static INT WorldBoneUpdate;           // 82bfa8cc

static FMatrix GetUnscaledTransform(const USkeletalMeshComponent* component)
{
    FMatrix transform = component->LocalToWorld;
    RemoveScaling(transform);
    return transform;
}

// 8250fc20: a bone without a body follows its parent
static void UpdateWorldBone(INT bone, USkeletalMeshComponent* component, FLOAT scale)
{
    if (WorldBones(bone).Update == WorldBoneUpdate)
        return;
    FMatrix parent;
    if (bone == 0) {
        parent = GetUnscaledTransform(component);
    } else {
        const INT parentIndex = RefSkeleton(component->SkeletalMesh)(bone).ParentIndex;
        UpdateWorldBone(parentIndex, component, scale);
        parent = WorldBones(parentIndex).Transform;
    }
    FMatrix local = BoneAtomMatrix(component->LocalAtoms(bone));
    MatrixRow(local, 3) = MatrixRow(local, 3) * scale;
    WorldBones(bone).Transform = local * parent;
    WorldBones(bone).Update = WorldBoneUpdate;
}

// 8250fe30: moves the bones with a body from the animation towards the simulation
void USkeletalMeshComponent::BlendPhysicsBones(const TArray<BYTE>& requiredBones, FLOAT weight)
{
    const FVector scale = TotalScale(this);
    if (!(std::fabs(scale.X - scale.Y) < KINDA_SMALL_NUMBER && std::fabs(scale.Y - scale.Z) < KINDA_SMALL_NUMBER) || !PhysicsAssetInstance || !PhysicsAsset)
        return;
    const FLOAT inverseScale = 1.f / scale.X;
    if (WorldBones.Num() < SpaceBases.Num())
        WorldBones.AddZeroed(SpaceBases.Num() - WorldBones.Num());
    WorldBoneUpdate++;
    for (INT i = 0; i < requiredBones.Num(); i++) {
        const INT bone = requiredBones(i);
        const FMeshBone& info = RefSkeleton(SkeletalMesh)(bone);
        const INT body = PhysicsAsset->FindBodyIndex(info.Name);
        if (body == INDEX_NONE || body >= PhysicsAssetInstance->Bodies.Num() || !PhysicsAssetInstance->Bodies(body)
            || !PhysicsAssetInstance->Bodies(body)->GetNxActor())
            continue;
        WorldBones(bone).Transform = PhysicsAssetInstance->Bodies(body)->GetUnrealWorldTM();
        WorldBones(bone).Update = WorldBoneUpdate;
        FMatrix parent;
        if (bone == 0) {
            parent = GetUnscaledTransform(this);
        } else {
            UpdateWorldBone(info.ParentIndex, this, scale.X);
            parent = WorldBones(info.ParentIndex).Transform;
        }
        const FMatrix relative = WorldBones(bone).Transform * MatrixInverse(parent);
        FBoneAtom& atom = LocalAtoms(bone);
        const FBoneAtom physics = {MatrixQuat(relative), MatrixRow(relative, 3) * inverseScale, atom.Scale};

        const FLOAT alpha = bEnableFullAnimWeightBodies && PhysicsAsset->BodySetup(body)->bAlwaysFullAnimWeight ? 1.f : weight;
        if (!(1e-5f < alpha))
            continue;
        if (!(alpha < 0.99999f)) {
            atom = physics;
            continue;
        }
        atom.Translation = atom.Translation + (physics.Translation - atom.Translation) * alpha;
        const FQuat old = atom.Rotation * (1.f - alpha);
        const FQuat added = physics.Rotation * alpha;
        atom.Rotation = 0.f <= Dot(physics.Rotation, old) ? added + old : added - old;
        NormalizeQuat(atom.Rotation);
    }
}

// 82510458
void USkeletalMeshComponent::BlendInPhysics()
{
    if (!SkeletalMesh || !PhysicsAssetInstance)
        return;
    if (!(1e-5f < PhysicsWeight) && !(bEnableFullAnimWeightBodies && !bNotUpdatingKinematicDueToDistance))
        return;
    BlendPhysicsBones(RequiredBones, PhysicsWeight);
    for (INT i = 0; i < RequiredBones.Num(); i++) {
        const INT bone = RequiredBones(i);
        const FMatrix local = BoneAtomMatrix(LocalAtoms(bone));
        SpaceBases(bone) = bone == 0 ? local : local * SpaceBases(RefSkeleton(SkeletalMesh)(bone).ParentIndex);
    }
}

// 82510678: the bodies the engine moves go to their bones, the springs pull the others there
void USkeletalMeshComponent::UpdateRBBonesFromSpaceBases(UBOOL bMoveUnfixedBodies, UBOOL bTeleport)
{
    if (!PhysicsAsset || !PhysicsAssetInstance || !SkeletalMesh)
        return;
    for (INT i = 0; i < PhysicsAssetInstance->Bodies.Num(); i++) {
        URB_BodyInstance* const body = PhysicsAssetInstance->Bodies(i);
        NxActor* const actor = body->GetNxActor();
        if (!actor || actor->readBodyFlag(NX_BF_FROZEN))
            continue;
        const INT bone = SkeletalMesh->MatchRefBone(PhysicsAsset->BodySetup(i)->BoneName);
        if (bone == INDEX_NONE)
            continue;
        const bool kinematic = actor->readBodyFlag(NX_BF_KINEMATIC);
        if (kinematic || bMoveUnfixedBodies) {
            FMatrix transform = GetBoneMatrix(bone);
            RemoveScaling(transform);
            const NxMat34 pose = U2NTransform(transform);
            if (KINDA_SMALL_NUMBER < pose.M.Determinant() && !IsSamePose(pose, actor->getGlobalPose())) {
                if (!kinematic || bTeleport)
                    actor->setGlobalPose(pose);
                else
                    actor->moveGlobalPose(pose);
            }
        }
        if (!kinematic && (body->bEnableBoneSpringLinear || body->bEnableBoneSpringAngular)) {
            FMatrix target = GetBoneMatrix(bone);
            body->SetBoneSpringTarget(target);
        }
    }
}

// 825109f0: the joints with a motor turn towards the pose of the animation
void USkeletalMeshComponent::UpdateRBJointMotors()
{
    if (!PhysicsAsset || !PhysicsAssetInstance || !SkeletalMesh)
        return;
    const TArray<FMeshBone>& bones = RefSkeleton(SkeletalMesh);
    for (INT i = 0; i < PhysicsAssetInstance->Constraints.Num(); i++) {
        URB_ConstraintInstance* const instance = PhysicsAssetInstance->Constraints(i);
        const URB_ConstraintSetup* const setup = PhysicsAsset->ConstraintSetup(i);
        const INT bone = SkeletalMesh->MatchRefBone(setup->JointName);
        if (bone == INDEX_NONE || bone == 0 || (!instance->bSwingPositionDrive && !instance->bTwistPositionDrive))
            continue;
        // the bones between the two bodies count too
        FMatrix between = MatrixIdentity;
        INT parent = bones(bone).ParentIndex;
        UBOOL found = 1;
        while (bones(parent).Name != setup->ConstraintBone2) {
            between = between * BoneAtomMatrix(LocalAtoms(parent));
            parent = bones(parent).ParentIndex;
            if (parent == 0) {
                found = 0;
                break;
            }
        }
        if (!found)
            continue;
        const FMatrix rotation = MakeQuatMatrix(LocalAtoms(bone).Rotation, MakeVector(0.f, 0.f, 0.f));
        FMatrix parentFrame = setup->GetRefFrameMatrix(1);
        MatrixRow(parentFrame, 3) = MakeVector(0.f, 0.f, 0.f);
        instance->SetAngularPositionTarget(MatrixQuat(setup->GetRefFrameMatrix(0) * (rotation * between) * MatrixInverse(parentFrame)));
    }
}
