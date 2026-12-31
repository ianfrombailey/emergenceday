// moves an actor to where the physics put its body.
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnOutputDevices.h"
#include "UnPhysicsScene.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

#include <cmath>
#include <cstdlib>

// the body that leads the actor. null when the actor does not follow a body.
static URB_BodyInstance* FindLeadingBody(UPrimitiveComponent* component, UBOOL& bKeepsStill)
{
    const USkeletalMeshComponent* const skeletal = Cast<USkeletalMeshComponent>(component);
    if (!skeletal || skeletal->bUseSingleBodyPhysics)
        return component->BodyInstance;
    if (!skeletal->bSyncActorLocationToRootRigidBody) {
        bKeepsStill = 1;
        return nullptr;
    }
    const UPhysicsAssetInstance* const asset = skeletal->PhysicsAssetInstance;
    return asset && asset->RootBodyIndex != -1 ? asset->Bodies(asset->RootBodyIndex) : nullptr;
}

// whether a component stands where its body does, to less than a rotation's own steps (1 of 65536). the component's scale does not count
static bool StandsAt(const FMatrix& component, const FMatrix& body, FLOAT MostApart = 0.01f, FLOAT MostTurned = 2e-4f)
{
    const auto isNear = [](const FPlane& a, const FPlane& b, FLOAT most) {
        return std::fabs(a.X - b.X) <= most && std::fabs(a.Y - b.Y) <= most && std::fabs(a.Z - b.Z) <= most;
    };
    const auto isTurnedAlike = [](const FPlane& a, const FPlane& b, FLOAT most) {
        const FLOAT size = std::sqrt(a.X * a.X + a.Y * a.Y + a.Z * a.Z);
        return std::fabs(a.X - b.X * size) <= most * size && std::fabs(a.Y - b.Y * size) <= most * size && std::fabs(a.Z - b.Z * size) <= most * size;
    };
    return isNear(component.WPlane, body.WPlane, MostApart) && isTurnedAlike(component.XPlane, body.XPlane, MostTurned)
        && isTurnedAlike(component.YPlane, body.YPlane, MostTurned) && isTurnedAlike(component.ZPlane, body.ZPlane, MostTurned);
}

#if defined(__vita__) && defined(EDAY_CENSUS)
// how many steps of loose things waited and how many were made, with the way they went, every 1000 steps
static void TellSteps(bool waited, FLOAT way)
{
    static INT held = 0, made = 0, tiny = 0;
    static FLOAT whole = 0.f;
    held += waited;
    made += !waited;
    tiny += !waited && way <= 0.15f;
    whole += way;
    if (held + made < 1000)
        return;
    std::fprintf(stderr, "loose things: of 1000 steps %d waited, %d made (%d of them turned but went under 0.15 units), %.2f units a step made\n", held, made, tiny, static_cast<double>(made ? whole / made : 0.f));
    held = made = tiny = 0;
    whole = 0.f;
}
#endif

// 823ba240
void AActor::SyncActorToRBPhysics()
{
    if (!CollisionComponent)
        return;
    UBOOL bKeepsStill = 0;
    URB_BodyInstance* const body = FindLeadingBody(CollisionComponent, bKeepsStill);
    if (bKeepsStill)
        Velocity = MakeVector(0.f, 0.f, 0.f);
    if (!body || !body->GetNxActor())
        return;

    const FMatrix bodyToWorld = body->GetUnrealWorldTM();
    body->PreviousVelocity = body->Velocity;
    body->Velocity = body->GetUnrealWorldVelocity();
    Velocity = body->Velocity;

    // a body at rest that its actor has reached: no way to go, so no need to work it out
    static const bool noShortWay = std::getenv("EDAY_SYNC_RESTING") != nullptr;
    if (!noShortWay && !bAlwaysEncroachCheck && Physics == PHYS_RigidBody && body->GetNxActor()->isSleeping()
        && StandsAt(CollisionComponent->LocalToWorld, bodyToWorld)) {
        CheckStillInWorld();
        if (!bDeleteMe && bIsMoving) {
            ForceUpdateComponents(0);
            bIsMoving = 0;
        }
        return;
    }

#if defined(__vita__)
    // a loose thing that has hardly moved since its actor was last moved waits: the way adds up from there, and the last of it is
    // made when the body sleeps. EDAY_SYNC_SMALL_STEPS=1: every step at once
    static const bool everyStep = std::getenv("EDAY_SYNC_SMALL_STEPS") != nullptr;
    const USkeletalMeshComponent* const skeletal = Cast<USkeletalMeshComponent>(CollisionComponent);
    if (!everyStep && !bAlwaysEncroachCheck && Physics == PHYS_RigidBody && !body->GetNxActor()->isSleeping() && (!skeletal || skeletal->bUseSingleBodyPhysics)
        && StandsAt(CollisionComponent->LocalToWorld, bodyToWorld, 0.15f, 1e-3f)) {
#if defined(EDAY_CENSUS)
        TellSteps(true, 0.f);
#endif
        CheckStillInWorld();
        return;
    }
#endif

    // the component can stand away from the actor, the body belongs to the component
    const FMatrix componentToActor = CollisionComponent->LocalToWorld * MatrixInverse(LocalToWorld());
    const FMatrix actorToWorld = MatrixInverse(componentToActor) * bodyToWorld;
    const FVector delta = actorToWorld.WPlane - Location;

    CheckStillInWorld();
    if (bDeleteMe || Physics != PHYS_RigidBody)
        return;
    const FRotator newRotation = MatrixRotator(actorToWorld);
    const FLOAT distanceSquared = delta.X * delta.X + delta.Y * delta.Y + delta.Z * delta.Z;
    const UBOOL bTurned = newRotation.Pitch != Rotation.Pitch || newRotation.Yaw != Rotation.Yaw || newRotation.Roll != Rotation.Roll;
    if (bAlwaysEncroachCheck || distanceSquared > 0.0001f || bTurned) {
#if defined(__vita__) && defined(EDAY_CENSUS)
        TellSteps(false, std::sqrt(distanceSquared));
        // (now and then one that only turns: which it is and what differs)
        static INT turning = 0, told = 0;
        if (distanceSquared <= 0.0001f && ++turning % 997 == 0 && told++ < 40) {
            const FMatrix& stands = CollisionComponent->LocalToWorld;
            GLog->Logf(TEXT("loose thing turns in place: %s, its body %s, asleep %d, encroach check %d, turned from %d %d %d to %d %d %d; rows %.5f %.5f %.5f / %.5f %.5f %.5f, the body's %.5f %.5f %.5f / %.5f %.5f %.5f"),
                       *GetName(), *CollisionComponent->GetName(), static_cast<INT>(body->GetNxActor()->isSleeping()), static_cast<INT>(bAlwaysEncroachCheck), Rotation.Pitch, Rotation.Yaw,
                       Rotation.Roll, newRotation.Pitch, newRotation.Yaw, newRotation.Roll, static_cast<DOUBLE>(stands.XPlane.X), static_cast<DOUBLE>(stands.XPlane.Y),
                       static_cast<DOUBLE>(stands.XPlane.Z), static_cast<DOUBLE>(stands.ZPlane.X), static_cast<DOUBLE>(stands.ZPlane.Y), static_cast<DOUBLE>(stands.ZPlane.Z),
                       static_cast<DOUBLE>(bodyToWorld.XPlane.X), static_cast<DOUBLE>(bodyToWorld.XPlane.Y), static_cast<DOUBLE>(bodyToWorld.XPlane.Z), static_cast<DOUBLE>(bodyToWorld.ZPlane.X),
                       static_cast<DOUBLE>(bodyToWorld.ZPlane.Y), static_cast<DOUBLE>(bodyToWorld.ZPlane.Z));
        }
#endif
        FCheckResult hit;
        GWorld->MoveActor(this, delta, newRotation, 0, hit);
        bIsMoving = 1;
    } else if (bIsMoving) {
        // one last update after the actor came to rest
        ForceUpdateComponents(0);
        bIsMoving = 0;
    }
}

// the units a body is sent in
constexpr FLOAT VelocityToNet = 10.f;
constexpr FLOAT AngularVelocityToNet = 1000.f;

// 823bb368: false when there is no body or it sleeps
UBOOL AActor::GetCurrentRBState(FRigidBodyState& state)
{
    if (Physics != PHYS_RigidBody || !CollisionComponent)
        return 0;
    const NxActor* const actor = CollisionComponent->GetNxActor();
    if (!actor || actor->isSleeping())
        return 0;
    ReadBodyState(actor, state);
    return 1;
}

void ReadBodyState(const NxActor* actor, FRigidBodyState& state)
{
    state.Position = N2UPosition(actor->getGlobalPosition());
    const NxQuat rotation = actor->getGlobalOrientationQuat();
    state.Quaternion = MakeQuat(rotation.x, rotation.y, rotation.z, rotation.w);
    state.LinVel = N2UPosition(actor->getLinearVelocity() * VelocityToNet);
    state.AngVel = N2UVector(actor->getAngularVelocity() * AngularVelocityToNet);
}

NxVec3 GetNetLinearVelocity(const FRigidBodyState& state) { return U2NPosition(state.LinVel * (1.f / VelocityToNet)); }
NxVec3 GetNetAngularVelocity(const FRigidBodyState& state) { return U2NVector(state.AngVel * (1.f / AngularVelocityToNet)); }

// a small part of the way from one rotation to another
static NxQuat MoveTowards(const NxQuat& from, const NxQuat& to, FLOAT part)
{
    FLOAT cosine = from.w * to.w + from.x * to.x + from.z * to.z + from.y * to.y;
    const FLOAT sign = cosine < 0.f ? -1.f : 1.f;
    cosine *= sign;
    const FLOAT sineSquared = 1.f - cosine * cosine;
    if (sineSquared < 1e-16f)
        return from;
    const FLOAT sine = std::sqrt(sineSquared);
    const FLOAT angle = std::asin(sine);
    const FLOAT fromPart = std::sin(angle * (1.f - part)) / sine;
    const FLOAT toPart = std::sin(angle * part) / sine * sign;
    NxQuat q;
    q.x = from.x * fromPart + to.x * toPart;
    q.y = from.y * fromPart + to.y * toPart;
    q.z = from.z * fromPart + to.z * toPart;
    q.w = from.w * fromPart + to.w * toPart;
    return q;
}

// 823badf8: a body that is almost right only goes a part of the way, its speed brings it there
void AActor::ApplyNewRBState(const FRigidBodyState& state)
{
    constexpr FLOAT MaxDistanceSquared = 5.f;
    constexpr FLOAT MinSpeedSquared = 0.2f;
    constexpr FLOAT MaxAngle = 0.6283185f;
    constexpr FLOAT PositionPart = 0.2f;
    constexpr FLOAT RotationPart = 0.1f;
    NxActor* const actor = CollisionComponent ? CollisionComponent->GetNxActor() : nullptr;
    if (!actor)
        return;
    const FQuat& q = state.Quaternion;
    const FLOAT size = q.W * q.W + q.Z * q.Z + q.X * q.X + q.Y * q.Y;
    if (!(size >= KINDA_SMALL_NUMBER) || std::fabs(size - 1.f) > KINDA_SMALL_NUMBER)
        return;
    if (!actor->isDynamic() || actor->readBodyFlag(NX_BF_KINEMATIC))
        return;
    if (actor->isSleeping())
        actor->wakeUp(0.4f);

    const NxVec3 position = actor->getGlobalPosition();
    const NxVec3 newPosition = U2NPosition(state.Position);
    const NxQuat rotation = actor->getGlobalOrientationQuat();
    const NxQuat newRotation = U2NQuat(q);
    const NxVec3 speed = actor->getLinearVelocity();
    const bool bIsMoving = speed.Dot(speed) > MinSpeedSquared;

    NxVec3 setPosition = newPosition;
    NxVec3 fixVelocity(0.f, 0.f, 0.f);
    const NxVec3 distance = newPosition - position;
    if (distance.Dot(distance) < MaxDistanceSquared && bIsMoving) {
        setPosition = newPosition * PositionPart + position * 0.8f;
        fixVelocity = newPosition - setPosition;
    }
    actor->setGlobalPosition(setPosition);
    actor->setLinearVelocity(fixVelocity + GetNetLinearVelocity(state));

    // the turn that is missing, as an axis and an angle
    const NxQuat& r = rotation;
    const NxQuat& n = newRotation;
    const FLOAT cosine = r.w * n.w + r.x * n.x + r.y * n.y + r.z * n.z;
    const NxVec3 imaginary(r.w * n.x - n.w * r.x - n.y * r.z + n.z * r.y, r.w * n.y - n.w * r.y - n.z * r.x + n.x * r.z,
                           r.w * n.z - n.w * r.z - n.x * r.y + n.y * r.x);
    const FLOAT angle = std::acos(cosine) * 2.f;
    const FLOAT sine = std::sqrt(1.f - cosine * cosine);
    NxVec3 axis = sine < KINDA_SMALL_NUMBER ? NxVec3(1.f, 0.f, 0.f) : imaginary * (1.f / sine);

    NxQuat setRotation = newRotation;
    NxVec3 fixAngular(0.f, 0.f, 0.f);
    if (angle < MaxAngle && bIsMoving) {
        setRotation = MoveTowards(rotation, newRotation, RotationPart);
        const FLOAT length = std::sqrt(axis.Dot(axis));
        if (length != 0.f)
            axis = axis * (1.f / length);
        fixAngular = axis * angle * (1.f - RotationPart);
    }
    actor->setGlobalOrientationQuat(setRotation);
    actor->setAngularVelocity(fixAngular + GetNetAngularVelocity(state));
}

// 8257a110: a force does not keep a body awake longer than it would be
static void AddForceNoWake(NxActor* actor, const NxVec3& force)
{
    if (actor->isSleeping())
        return;
    NxBodyDesc body;
    actor->saveBodyToDesc(body);
    actor->addForce(force, NX_FORCE);
    actor->wakeUp(body.wakeUpCounter);
}

// what the volume an actor is in does to its bodies
struct FVolumeForces
{
    FLOAT ExtraGravity;
    FLOAT Damping;
    FLOAT MaxDampingForce;
    NxVec3 Velocity;

    void Apply(NxActor* actor, FLOAT gravityFactor) const
    {
        AddForceNoWake(actor, { 0.f, 0.f, ExtraGravity * actor->getMass() * gravityFactor });
        if (!(Damping > 0.f))
            return;
        NxVec3 force = (actor->getLinearVelocity() - Velocity) * -Damping * actor->getMass();
        const FLOAT sizeSquared = force.Dot(force);
        if (MaxDampingForce * MaxDampingForce < sizeSquared)
            force = force * (MaxDampingForce / std::sqrt(sizeSquared));
        if (KINDA_SMALL_NUMBER < std::fabs(force.x) || KINDA_SMALL_NUMBER < std::fabs(force.y) || KINDA_SMALL_NUMBER < std::fabs(force.z))
            actor->addForce(force, NX_FORCE);
    }
};

static bool IsMovedByForces(const NxActor* actor) { return actor && actor->isDynamic() && !actor->readBodyFlag(NX_BF_KINEMATIC); }

// 823ba838
void AActor::physRigidBody(FLOAT)
{
    SyncActorToRBPhysics();
    if (IsPendingKill())
        return;
    FVolumeForces forces = {};
    FMatrix volumeToWorld;
    FVector volumeScale;
    if (PhysicsVolume) {
        forces.Damping = PhysicsVolume->RigidBodyDamping >= 0.f ? PhysicsVolume->RigidBodyDamping : 0.f;
        forces.MaxDampingForce = PhysicsVolume->MaxDampingForce;
        forces.Velocity = U2NPosition(PhysicsVolume->ZoneVelocity);
    }
    const FLOAT extraGravity = GetGravityZ() - GWorld->GetRBGravityZ();
    if (!(std::fabs(extraGravity) > KINDA_SMALL_NUMBER) && !(forces.Damping > 0.f))
        return;
    forces.ExtraGravity = extraGravity * U2PScale;
    if (!CollisionComponent)
        return;

    USkeletalMeshComponent* const skeletal = Cast<USkeletalMeshComponent>(CollisionComponent);
    if (!skeletal || skeletal->bUseSingleBodyPhysics) {
        URB_BodyInstance* const body = CollisionComponent->BodyInstance;
        NxActor* const actor = body ? body->GetNxActor() : nullptr;
        if (IsMovedByForces(actor))
            forces.Apply(actor, body->CustomGravityFactor);
        return;
    }
    if (!skeletal->PhysicsAssetInstance)
        return;
    if (PhysicsVolume && PhysicsVolume->BrushComponent)
        GetTransformAndScale(PhysicsVolume->BrushComponent, volumeToWorld, volumeScale);
    const FLOAT scale = DrawScale * skeletal->Scale;
    const FVector scale3D = MakeVector(skeletal->Scale3D.X * DrawScale3D.X * scale, skeletal->Scale3D.Y * DrawScale3D.Y * scale, skeletal->Scale3D.Z * DrawScale3D.Z * scale);
    for (INT i = 0; i < skeletal->PhysicsAssetInstance->Bodies.Num(); i++) {
        URB_BodyInstance* const body = skeletal->PhysicsAssetInstance->Bodies(i);
        NxActor* const actor = body->GetNxActor();
        if (!IsMovedByForces(actor))
            continue;
        if (PhysicsVolume && PhysicsVolume->BrushComponent && skeletal->bPerBoneVolumeEffects) {
            // a bone outside of the volume does not feel it
            const FBox box = CalcGeomAABB(skeletal->PhysicsAsset->BodySetup(i)->AggGeom, body->GetUnrealWorldTM(), scale3D);
            FCheckResult result;
            if (AggregatePointCheck(PhysicsVolume->BrushComponent->BrushAggGeom, result, volumeToWorld, volumeScale, (box.Min + box.Max) * 0.5f,
                                    (box.Max - box.Min) * 0.5f))
                continue;
        }
        forces.Apply(actor, body->CustomGravityFactor);
    }
}
