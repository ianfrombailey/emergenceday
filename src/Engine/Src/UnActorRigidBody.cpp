// moves an actor to where the physics put its body.
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnWorld.h"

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

// 823ba240
void AActor::SyncActorToRBPhysics()
{
    if (!CollisionComponent)
        return;
    UBOOL bKeepsStill = 0;
    URB_BodyInstance* const body = FindLeadingBody(CollisionComponent, bKeepsStill);
    if (bKeepsStill)
        Velocity = MakeVector(0.f, 0.f, 0.f);
    if (!body || !body->IsDynamicBody())
        return;

    const FMatrix bodyToWorld = body->GetUnrealWorldTM();
    body->PreviousVelocity = body->Velocity;
    body->Velocity = body->GetUnrealWorldVelocity();
    Velocity = body->Velocity;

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
        FCheckResult hit;
        GWorld->MoveActor(this, delta, newRotation, 0, hit);
        bIsMoving = 1;
    } else if (bIsMoving) {
        // one last update after the actor came to rest
        ForceUpdateComponents(0);
        bIsMoving = 0;
    }
}
