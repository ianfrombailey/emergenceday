// the body a component has in the physics scenes, and the material of its shapes.
#include "NxJoints.h"
#include "NxShapes.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnPhysicsScene.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>

constexpr FLOAT BodyWakeTime = 0.4f;
constexpr INT TG_DuringAsyncWork = 1;

static NxVec3 GetOwnerVelocity(const AActor* owner) { return owner ? U2NPosition(owner->Velocity) : NxVec3(0.f, 0.f, 0.f); }

// the shapes of a body at a scale. they are made once and kept in the setup
static const NxActorDesc* FindShapes(URB_BodySetup* setup, const FVector& scale3D, UPrimitiveComponent* component)
{
    for (INT i = 0; i < setup->CollisionGeomScale3D.Num(); i++)
        if (IsNearlyZero(setup->CollisionGeomScale3D(i) - scale3D)) {
            if (setup->CollisionGeom(i))
                return setup->CollisionGeom(i);
            break;
        }
    NxActorDesc* const shapes = InstanceNovodexGeom(setup->AggGeom, scale3D, component->GetCachedPhysData(scale3D));
    if (shapes) {
        setup->CollisionGeomScale3D.AddItem(scale3D);
        setup->CollisionGeom.AddItem(shapes);
    }
    return shapes;
}

static u16 GetCollisionGroup(const URB_BodyInstance* body, const UPrimitiveComponent* component)
{
    if (body->bOnlyCollideWithPawns)
        return RBGROUP_OnlyPawns;
    if (component->bConsiderPawnForRBCollision)
        return RBGROUP_Pawn;
    if (component->RigidBodyIgnoreVehicles)
        return RBGROUP_IgnoreVehicles;
    return component->RigidBodyIgnorePawns ? RBGROUP_IgnorePawns : RBGROUP_Default;
}

// heavy bodies are made lighter than they are, stacks of very different weights do not hold otherwise
static void SetUpMass(NxActor* actor, const URB_BodySetup* setup)
{
    const FLOAT mass = actor->getMass();
    const FLOAT massScale = std::min(std::max(setup->MassScale, 0.01f), 100.f);
    const FLOAT newMass = static_cast<FLOAT>(massScale * std::pow(static_cast<DOUBLE>(mass), 0.75));
    actor->setMassSpaceInertiaTensor(actor->getMassSpaceInertiaTensor() * (newMass / mass));
    actor->setMass(newMass);
    actor->setCMassOffsetLocalPosition(actor->getCMassLocalPosition() + U2NPosition(setup->COMNudge));
}

// 82459860
void URB_BodyInstance::InitBody(URB_BodySetup* setup, const FMatrix& transform, const FVector& scale3D, UBOOL bInFixed, UPrimitiveComponent* component,
                                FRBPhysScene* scene)
{
    OwnerComponent = component;
    if (BodyData[PHYS_SCENE_Software] || !scene || IsNearlyZero(scale3D))
        return;
    const NxActorDesc* const shapes = FindShapes(setup, scale3D, component);
    if (!shapes)
        return;

    AActor* const owner = component->Owner;
    UPhysicalMaterial* material = component->PhysMaterialOverride ? component->PhysMaterialOverride : setup->PhysMaterial;
    if (!material)
        material = GEngine->DefaultPhysMaterial;
    const u16 materialIndex = scene->FindPhysMaterialIndex(material);
    const u16 group = GetCollisionGroup(this, component);

    NxActorDesc desc;
    for (u32 i = 0; i < shapes->shapes.Size(); i++) {
        NxShapeDesc* const shape = shapes->shapes[i];
        shape->materialIndex = materialIndex;
        shape->group = group;
        desc.shapes.PushBack(shape);
    }
    desc.globalPose = U2NTransform(transform);
    desc.density = material->Density;
    if (setup->bNoCollision || !component->BlockRigidBody)
        desc.flags = NX_AF_DISABLE_COLLISION;

    const bool bIsStatic = owner && owner->bStatic;
    const bool bIsFixed = setup->bFixed || bInFixed;
    NxBodyDesc bodyDesc;
    if (!bIsStatic) {
        bodyDesc.angularDamping = material->AngularDamping;
        bodyDesc.linearDamping = material->LinearDamping;
        bodyDesc.sleepEnergyThreshold = 0.5f;
        bodyDesc.sleepDamping = 0.2f;
        bodyDesc.solverIterationCount = 8;
        bodyDesc.linearVelocity = GetOwnerVelocity(owner);
        if (bIsFixed)
            bodyDesc.flags |= NX_BF_KINEMATIC;
        desc.body = &bodyDesc;
    }
    if (owner)
        owner->ModifyNxActorDesc(desc, component);
    if (!desc.isValid())
        return;

    const bool bInHardware = component->bUseHardwareScene && HasHardwareScene();
    const bool bIsInScene[PHYS_SCENE_Count] = { !bInHardware || bIsStatic, bInHardware };
    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        if (!bIsInScene[i])
            continue;
        NxActor* const actor = scene->GetNxScene(i)->createActor(desc);
        if (!actor)
            continue;
        if (!bIsStatic) {
            SetUpMass(actor, setup);
            // the flag has to be set again after the mass
            if (bIsFixed) {
                actor->clearBodyFlag(NX_BF_KINEMATIC);
                actor->raiseBodyFlag(NX_BF_KINEMATIC);
            }
            if (!owner || std::sqrt(Dot(owner->Velocity, owner->Velocity)) <= KINDA_SMALL_NUMBER)
                actor->putToSleep();
            else
                actor->wakeUp(BodyWakeTime);
        }
        if (component->bNotifyRigidBodyCollision)
            actor->setGroup(ACTORGROUP_NotifyCollision);
        BodyData[i] = actor;
        actor->userData = this;
        SceneIndex = scene->SceneIndex;
        if (owner)
            owner->PostInitRigidBody(actor, desc, component);
    }
}

// 8245a988: false when the body is in another scene
UBOOL URB_BodyInstance::TermBody(FRBPhysScene* scene)
{
    if (scene && SceneIndex != scene->SceneIndex)
        return 0;
    NxActor* const body = BodyData[PHYS_SCENE_Software] ? BodyData[PHYS_SCENE_Software] : BodyData[PHYS_SCENE_Hardware];
    if (FindNxScene(SceneIndex, PHYS_SCENE_Software) && body && BoneSpring)
        body->getScene()->releaseJoint(*BoneSpring);
    BoneSpring = nullptr;

    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        if (!BodyData[i])
            continue;
        AActor* const owner = OwnerComponent ? OwnerComponent->Owner : nullptr;
        if (owner && !owner->IsPendingKill())
            owner->PreTermRigidBody(BodyData[i]);
        if (NxScene* const nxScene = FindNxScene(SceneIndex, i)) {
            if (GWorld && GWorld->InTick && GWorld->TickGroup == TG_DuringAsyncWork) {
                // (stays in the scene until the next frame, and this instance can be collected before that)
                BodyData[i]->userData = nullptr;
                GPendingKillActors.AddItem(BodyData[i]);
            } else {
                nxScene->releaseActor(*BodyData[i]);
            }
        }
        BodyData[i] = nullptr;
    }
    return 1;
}

// 8245ab40
void URB_BodyInstance::FinishDestroy()
{
    TermBody(nullptr);
    Super::FinishDestroy();
}

// 8245ab88: a body that is let go moves on with its actor
void URB_BodyInstance::SetFixed(UBOOL bNewFixed)
{
    for (NxActor* const actor : BodyData) {
        if (!actor || !actor->isDynamic())
            continue;
        const bool bIsFixed = actor->readBodyFlag(NX_BF_KINEMATIC);
        if (bNewFixed) {
            if (!bIsFixed)
                actor->raiseBodyFlag(NX_BF_KINEMATIC);
        } else if (bIsFixed) {
            actor->clearBodyFlag(NX_BF_KINEMATIC);
            if (OwnerComponent && OwnerComponent->Owner)
                actor->setLinearVelocity(GetOwnerVelocity(OwnerComponent->Owner));
        }
    }
}

// 8245aca8
void URB_BodyInstance::SetOnlyCollideWithPawns(UBOOL bNewOnlyPawns)
{
    u16 group = RBGROUP_Default;
    if (bNewOnlyPawns)
        group = RBGROUP_OnlyPawns;
    else if (OwnerComponent && OwnerComponent->bConsiderPawnForRBCollision)
        group = RBGROUP_Pawn;
    if (NxActor* const actor = GetNxActor()) {
        NxShape* const* const shapes = actor->getShapes();
        for (u32 i = 0; i < actor->getNbShapes(); i++)
            shapes[i]->setGroup(group);
    }
    bOnlyCollideWithPawns = bNewOnlyPawns & 1;
}

// 8245ad78
void URB_BodyInstance::SetBlockRigidBody(UBOOL bNewBlockRigidBody)
{
    for (NxActor* const actor : BodyData) {
        if (!actor)
            continue;
        if (bNewBlockRigidBody)
            actor->clearActorFlag(NX_AF_DISABLE_COLLISION);
        else
            actor->raiseActorFlag(NX_AF_DISABLE_COLLISION);
    }
}

// 8245b068
NxActor* URB_BodyInstance::GetNxActor() const
{
    // (a body is read or written: a step that runs across the frames ends here)
    SettleRBPhys();
    return BodyData[PHYS_SCENE_Software] ? BodyData[PHYS_SCENE_Software] : BodyData[PHYS_SCENE_Hardware];
}

// 82415ec0
NxActor* UPrimitiveComponent::GetNxActor(FName) { return BodyInstance ? BodyInstance->GetNxActor() : nullptr; }

// 8245add8
FMatrix URB_BodyInstance::GetUnrealWorldTM() { return N2UTransform(GetNxActor()->getGlobalPose()); }

// 8245aee0
FVector URB_BodyInstance::GetUnrealWorldVelocity()
{
    const NxActor* const actor = GetNxActor();
    return actor->isDynamic() ? N2UPosition(actor->getLinearVelocity()) : MakeVector(0.f, 0.f, 0.f);
}

// 8245afb0: radians in a second
FVector URB_BodyInstance::GetUnrealWorldAngularVelocity()
{
    const NxActor* const actor = GetNxActor();
    return actor->isDynamic() ? N2UVector(actor->getAngularVelocity()) : MakeVector(0.f, 0.f, 0.f);
}

// 8245b128: the spring is a joint to the world. it pulls the body to where the animation has the bone
void URB_BodyInstance::EnableBoneSpring(UBOOL bInEnableLinear, UBOOL bInEnableAngular, FMatrix& inBoneTarget)
{
    if (!bInEnableLinear && !bInEnableAngular) {
        if (BoneSpring) {
            if (NxActor* const actor = GetNxActor())
                actor->getScene()->releaseJoint(*BoneSpring);
            BoneSpring = nullptr;
        }
    } else if (NxActor* const actor = BoneSpring ? nullptr : GetNxActor()) {
        NxD6JointDesc desc;
        desc.actor[0] = actor;
        for (INT i = 0; i < 2; i++) {
            desc.localAxis[i] = NxVec3(1.f, 0.f, 0.f);
            desc.localNormal[i] = NxVec3(0.f, 1.f, 0.f);
        }
        desc.flags = NX_D6JOINT_SLERP_DRIVE;
        if (NxScene* const scene = actor->getScene())
            BoneSpring = scene->createJoint(desc);
        SetBoneSpringParams(BoneLinearSpring, BoneLinearDamping, BoneAngularSpring, BoneAngularDamping);
        SetBoneSpringTarget(inBoneTarget);
    }

    if (NxD6Joint* const joint = GetD6Joint(BoneSpring)) {
        NxD6JointDesc desc;
        joint->saveToDesc(desc);
        if (bInEnableAngular)
            desc.slerpDrive.driveType = NX_D6JOINT_DRIVE_POSITION;
        if (bInEnableLinear)
            desc.xDrive.driveType = desc.yDrive.driveType = desc.zDrive.driveType = NX_D6JOINT_DRIVE_POSITION;
        joint->loadFromDesc(desc);
    }
    bEnableBoneSpringLinear = bInEnableLinear & 1;
    bEnableBoneSpringAngular = bInEnableAngular & 1;
}

// 8245b6b0
void URB_BodyInstance::SetBoneSpringParams(FLOAT inLinearSpring, FLOAT inLinearDamping, FLOAT inAngularSpring, FLOAT inAngularDamping)
{
    if (NxD6Joint* const joint = GetD6Joint(BoneSpring)) {
        NxD6JointDesc desc;
        joint->saveToDesc(desc);
        for (NxJointDriveDesc* const drive : { &desc.xDrive, &desc.yDrive, &desc.zDrive }) {
            drive->spring = inLinearSpring;
            drive->damping = inLinearDamping;
        }
        desc.slerpDrive.spring = inAngularSpring;
        desc.slerpDrive.damping = inAngularDamping;
        joint->loadFromDesc(desc);
    }
    BoneLinearSpring = inLinearSpring;
    BoneLinearDamping = inLinearDamping;
    BoneAngularSpring = inAngularSpring;
    BoneAngularDamping = inAngularDamping;
}

// 8245b988: a body that is left too far behind loses its spring or is brought along
void URB_BodyInstance::SetBoneSpringTarget(FMatrix& inBoneTarget)
{
    NxD6Joint* const joint = GetD6Joint(BoneSpring);
    if (!joint)
        return;
    FMatrix target = inBoneTarget;
    RemoveScaling(target);
    const FVector targetPosition = MatrixRow(target, 3);
    NxD6JointDesc desc;
    joint->saveToDesc(desc);
    desc.localAnchor[1] = U2NPosition(targetPosition);
    desc.localAxis[1] = U2NVector(MatrixRow(target, 0));
    desc.localNormal[1] = U2NVector(MatrixRow(target, 1));
    joint->loadFromDesc(desc);

    if (!bDisableOnOverextension && !bTeleportOnOverextension)
        return;
    NxActor* actors[2];
    joint->getActors(&actors[0], &actors[1]);
    const FVector distance = targetPosition - N2UPosition(actors[0]->getGlobalPosition());
    if (!(OverextensionThreshold < std::sqrt(Dot(distance, distance))))
        return;
    if (bDisableOnOverextension) {
        FMatrix identity = MatrixIdentity;
        EnableBoneSpring(0, 0, identity);
        return;
    }
    const UPhysicsAssetInstance* const instance = Cast<UPhysicsAssetInstance>(Outer);
    if (!instance)
        return;
    for (INT i = 0; i < instance->Bodies.Num(); i++)
        if (NxActor* const actor = instance->Bodies(i)->GetNxActor())
            actor->setGlobalPosition(U2NPosition(N2UPosition(actor->getGlobalPosition()) + distance));
}

// 8245c6a8
void UPhysicalMaterial::PostEditChange(UProperty* property)
{
    if (FRBPhysScene* const physScene = GWorld->RBPhysScene) {
        const u16 index = physScene->FindPhysMaterialIndex(this);
        for (INT i = 0; i < PHYS_SCENE_Count; i++) {
            NxScene* const scene = physScene->GetNxScene(i);
            if (!scene)
                continue;
            NxMaterial* const material = scene->getMaterialFromIndex(index);
            material->setDynamicFriction(Friction);
            material->setStaticFriction(Friction);
            material->setRestitution(Restitution);
        }
    }

    // one goes up two parents for each one of the other, they only meet in a circle
    const UPhysicalMaterial* slow = this;
    const UPhysicalMaterial* fast = this;
    while (fast->Parent && fast->Parent->Parent) {
        fast = fast->Parent->Parent;
        slow = slow->Parent;
        if (fast == slow) {
            appMsgf(0, *Localize(TEXT("UnrealEd"), TEXT("Error_PhysicalMaterialCycleInHierarchy"), TEXT("UnrealEd")));
            Parent = nullptr;
            break;
        }
    }
    Super::PostEditChange(property);
}
