// what a component does with its rigid body.
#include "NpShapes.h"
#include "UnClass.h"
#include "UnPhysicsScene.h"
#include "UnScript.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

#include <cmath>

// 8241aea0
URB_BodyInstance* NewBodyInstance()
{
    return static_cast<URB_BodyInstance*>(UObject::StaticConstructObject(URB_BodyInstance::StaticClass(), GWorld, NAME_None, RF_Transactional));
}

// 82416138
void UPrimitiveComponent::InitComponentRBPhys(UBOOL bFixed)
{
    if (!GWorld->RBPhysScene || BodyInstance)
        return;
    URB_BodySetup* const setup = GetRBBodySetup();
    if (!setup)
        return;
    FMatrix transform;
    FVector scale;
    GetTransformAndScale(this, transform, scale);
    BodyInstance = NewBodyInstance();
    BodyInstance->InitBody(setup, transform, scale, bFixed, this, GWorld->RBPhysScene);
}

// 824161f8
void UPrimitiveComponent::SetComponentRBFixed(UBOOL bFixed)
{
    if (BodyInstance)
        BodyInstance->SetFixed(bFixed);
}

// 824143b0
void UPrimitiveComponent::WakeRigidBody(FName)
{
    if (NxActor* const actor = GetNxActor())
        actor->wakeUp(0.4f);
}

// 824144d0
void UPrimitiveComponent::SetBlockRigidBody(UBOOL bNewBlockRigidBody)
{
    if (NxActor* const actor = GetNxActor()) {
        const URB_BodySetup* const setup = GetRBBodySetup();
        if ((!setup || !setup->bNoCollision) && bNewBlockRigidBody)
            actor->clearActorFlag(NX_AF_DISABLE_COLLISION);
        else
            actor->raiseActorFlag(NX_AF_DISABLE_COLLISION);
    }
    BlockRigidBody = bNewBlockRigidBody & 1;
}

// 82415ed8
void UPrimitiveComponent::SetRBCollisionGroup(WORD group)
{
    if (NxActor* const actor = GetNxActor()) {
        NxShape* const* const shapes = actor->getShapes();
        for (u32 i = 0; i < actor->getNbShapes(); i++)
            shapes[i]->setGroup(group);
    }
}

// the group of a component that nothing special is set for
static WORD GetOwnCollisionGroup(const UPrimitiveComponent* component) { return Cast<ASVehicle>(component->Owner) ? RBGROUP_Vehicle : RBGROUP_Default; }

// 82414770
void UPrimitiveComponent::SetRigidBodyIgnorePawns(UBOOL bNewRigidBodyIgnorePawns)
{
    SetRBCollisionGroup(bNewRigidBodyIgnorePawns ? static_cast<WORD>(RBGROUP_IgnorePawns) : GetOwnCollisionGroup(this));
    RigidBodyIgnorePawns = bNewRigidBodyIgnorePawns & 1;
}

// 82414640
void UPrimitiveComponent::execSetRigidBodyIgnoreVehicles(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewRigidBodyIgnoreVehicles);
    P_FINISH;
    SetRBCollisionGroup(bNewRigidBodyIgnoreVehicles ? static_cast<WORD>(RBGROUP_IgnoreVehicles) : GetOwnCollisionGroup(this));
    RigidBodyIgnoreVehicles = bNewRigidBodyIgnoreVehicles & 1;
}

// 824148c0
void UPrimitiveComponent::execSetConsiderPawnForRBCollision(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bConsiderPawn);
    P_FINISH;
    SetRBCollisionGroup(bConsiderPawn ? static_cast<WORD>(RBGROUP_Pawn) : GetOwnCollisionGroup(this));
    bConsiderPawnForRBCollision = bConsiderPawn & 1;
}

// 824149f0
void UPrimitiveComponent::SetNotifyRigidBodyCollision(UBOOL bNewNotifyRigidBodyCollision)
{
    if (NxActor* const actor = BodyInstance ? BodyInstance->GetNxActor() : nullptr)
        actor->setGroup(bNewNotifyRigidBodyCollision ? ACTORGROUP_NotifyCollision : 0);
    bNotifyRigidBodyCollision = bNewNotifyRigidBodyCollision & 1;
}

// 82414b28
URB_BodyInstance* UPrimitiveComponent::GetRootBodyInstance() { return BodyInstance && BodyInstance->GetNxActor() ? BodyInstance : nullptr; }

// 82414c18
void UPrimitiveComponent::SetRBLinearVelocity(const FVector& newVel, UBOOL bAddToCurrent)
{
    if (NxActor* const actor = GetNxActor()) {
        NxVec3 velocity = U2NPosition(newVel);
        if (bAddToCurrent)
            velocity = velocity + actor->getLinearVelocity();
        actor->setLinearVelocity(velocity);
    }
}

// 82414df8
void UPrimitiveComponent::SetRBAngularVelocity(const FVector& newAngVel, UBOOL bAddToCurrent)
{
    if (NxActor* const actor = GetNxActor()) {
        NxVec3 velocity = U2NVector(newAngVel);
        if (bAddToCurrent)
            velocity = velocity + actor->getAngularVelocity();
        actor->setAngularVelocity(velocity);
    }
}

static void SyncOwner(const UPrimitiveComponent* component)
{
    if (component->Owner && component->Owner->Physics == PHYS_RigidBody)
        component->Owner->SyncActorToRBPhysics();
}

// 82414fc8
void UPrimitiveComponent::SetRBPosition(const FVector& newPos, FName boneName)
{
    if (NxActor* const actor = GetNxActor(boneName)) {
        actor->setGlobalPosition(U2NPosition(newPos));
        SyncOwner(this);
    }
}

// 82415078
void UPrimitiveComponent::SetRBRotation(const FRotator& newRot, FName boneName)
{
    if (NxActor* const actor = GetNxActor(boneName)) {
        actor->setGlobalOrientationQuat(U2NQuat(MatrixQuat(MakeRotationMatrix(newRot))));
        SyncOwner(this);
    }
}

static bool CanBePushed(const NxActor* actor) { return actor->isDynamic() && !actor->readBodyFlag(NX_BF_KINEMATIC); }

// where a push from origin goes. false when the body is out of reach
static bool GetRadialPush(const NxActor* actor, const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, NxVec3& push)
{
    const NxVec3 delta = actor->getCMassGlobalPosition() - U2NPosition(origin);
    const FLOAT length = std::sqrt(delta.Dot(delta));
    const FLOAT distance = length * P2UScale;
    if (distance > radius)
        return false;
    if (falloff == RIF_Linear)
        strength *= 1.f - distance / radius;
    push = (length != 0.f ? delta * (1.f / length) : delta) * strength;
    return true;
}

// 82414120
void AddRadialImpulseToActor(NxActor* actor, const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange)
{
    NxVec3 impulse;
    if (!actor || !GetRadialPush(actor, origin, radius, strength * U2PScale, falloff, impulse))
        return;
    actor->addForce(impulse, bVelChange ? NX_VELOCITY_CHANGE : NX_IMPULSE);
    actor->wakeUp(0.4f);
}

// 82414280
void AddRadialForceToActor(NxActor* actor, const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff)
{
    NxVec3 force;
    if (actor && GetRadialPush(actor, origin, radius, strength, falloff, force))
        actor->addForce(force, NX_FORCE);
}

// 82415758
void UPrimitiveComponent::AddRadialImpulse(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange)
{
    if (bIgnoreRadialImpulse)
        return;
    NxActor* const actor = GetNxActor();
    if (actor && CanBePushed(actor))
        AddRadialImpulseToActor(actor, origin, radius, strength, falloff, bVelChange);
}

// 824159d0
void UPrimitiveComponent::AddRadialForce(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff)
{
    if (bIgnoreRadialForce)
        return;
    NxActor* const actor = GetNxActor();
    if (actor && CanBePushed(actor))
        AddRadialForceToActor(actor, origin, radius, strength, falloff);
}

// 82415400: at the origin of the world the push goes to the center of the body
void AddImpulseToInstance(const FVector& impulse, const FVector& position, UBOOL bVelChange, NxActor* body)
{
    if (!CanBePushed(body))
        return;
    const NxForceMode mode = bVelChange ? NX_VELOCITY_CHANGE : NX_IMPULSE;
    if (position.X == 0.f && position.Y == 0.f && position.Z == 0.f)
        body->addForce(U2NPosition(impulse), mode);
    else
        body->addForceAtPos(U2NPosition(impulse), U2NPosition(position), mode);
    body->wakeUp(0.4f);
}

// 82415be8
void AddForceToInstance(const FVector& force, const FVector& position, NxActor* body)
{
    if (!CanBePushed(body))
        return;
    if (position.X == 0.f && position.Y == 0.f && position.Z == 0.f)
        body->addForce(U2NVector(force), NX_FORCE);
    else
        body->addForceAtPos(U2NVector(force), U2NPosition(position), NX_FORCE);
    body->wakeUp(0.4f);
}

// 82415560
void UPrimitiveComponent::execAddImpulse(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, impulse);
    P_GET_OPTX(FVector, position, FVector{});
    P_GET_NAME_OPTX(boneName, FName());
    P_GET_UBOOL_OPTX(bVelChange, 0);
    P_FINISH;
    if (NxActor* const body = GetNxActor(boneName))
        AddImpulseToInstance(impulse, position, bVelChange, body);
}

// 82415d18: the original gives an impulse here too, not a force
void UPrimitiveComponent::execAddForce(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, force);
    P_GET_OPTX(FVector, position, FVector{});
    P_GET_NAME_OPTX(boneName, FName());
    P_FINISH;
    if (NxActor* const body = GetNxActor(boneName))
        AddImpulseToInstance(force, position, 0, body);
}

// 82415308: the name of the bone is not used
void UPrimitiveComponent::execRigidBodyIsAwake(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME_OPTX(boneName, FName());
    P_FINISH;
    const NxActor* const actor = GetNxActor();
    *static_cast<UBOOL*>(Result) = actor && !actor->isSleeping();
}

// 82579d50
bool IsSamePose(const NxMat34& a, const NxMat34& b)
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (KINDA_SMALL_NUMBER < std::fabs(a.M.m[i][j] - b.M.m[i][j]))
                return false;
    const NxVec3 move = a.t - b.t;
    return !(KINDA_SMALL_NUMBER < std::fabs(move.x) || KINDA_SMALL_NUMBER < std::fabs(move.y) || KINDA_SMALL_NUMBER < std::fabs(move.z));
}

// 82415f80: a body that the engine moves goes to where the component is
void UPrimitiveComponent::UpdateRBKinematicData()
{
    NxActor* const actor = GetNxActor();
    if (!actor || !actor->isDynamic() || !actor->readBodyFlag(NX_BF_KINEMATIC) || actor->readBodyFlag(NX_BF_FROZEN))
        return;
    FMatrix transform;
    FVector scale;
    GetTransformAndScale(this, transform, scale);
    const NxMat34 pose = U2NTransform(transform);
    if (!IsNearlyZero(scale) && pose.M.Determinant() > KINDA_SMALL_NUMBER && !IsSamePose(pose, actor->getGlobalPose()))
        actor->moveGlobalPose(pose);
}
