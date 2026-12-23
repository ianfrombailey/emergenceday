// what the physics engine tells the actors, and the actors that push bodies.
#include "Decomp.h"
#include "UnMatrix.h"
#include "UnMemStack.h"
#include "UnNavigation.h"

// 823bd788
void AActor::eventRigidBodyCollision(UPrimitiveComponent* HitComponent, UPrimitiveComponent* OtherComponent, const TArray<FRigidBodyContactInfo>& RigidCollisionData,
    INT ContactIndex)
{
    struct {
        UPrimitiveComponent* HitComponent;
        UPrimitiveComponent* OtherComponent;
        TArray<FRigidBodyContactInfo> RigidCollisionData;
        INT ContactIndex;
    } parms = {HitComponent, OtherComponent, RigidCollisionData, ContactIndex};
    ProcessEvent(FindFunctionChecked(ENGINE_RigidBodyCollision), &parms);
}

// 823bcdc8: gives the speed and the place of the hit to the variables of the event
void USeqEvent_RigidBodyCollision::CheckRBCollisionActivate(const FRigidBodyCollisionInfo& originator, const FRigidBodyCollisionInfo& instigator,
    const TArray<FRigidBodyContactInfo>& contacts, FLOAT impactVelocity)
{
    if (!(impactVelocity > MinCollisionVelocity) || !CheckActivate(originator.Actor, instigator.Actor))
        return;
    TArray<FLOAT*> velocities;
    GetFloatVars(velocities, TEXT("ImpactVelocity"));
    for (INT i = 0; i < velocities.Num(); i++)
        *velocities(i) = impactVelocity;

    const FVector place = contacts.Num() > 0 ? contacts(0).ContactPosition : MakeVector(0.f, 0.f, 0.f);
    TArray<FVector*> locations;
    GetVectorVars(locations, TEXT("ImpactLocation"));
    for (INT i = 0; i < locations.Num(); i++)
        *locations(i) = place;
}

// the speed a body had before the hit, the contact has the one after it
static FVector SpeedBeforeHit(const FRigidBodyCollisionInfo& info, const FVector& contactVelocity)
{
    const URB_BodyInstance* const body = info.Component ? info.Component->GetRootBodyInstance() : nullptr;
    return body && !IsZero(body->PreviousVelocity) ? body->PreviousVelocity : contactVelocity;
}

// 823bcb20
void AActor::OnRigidBodyCollision(const FRigidBodyCollisionInfo& info0, const FRigidBodyCollisionInfo& info1, const TArray<FRigidBodyContactInfo>& contacts)
{
    const FRigidBodyContactInfo& contact = contacts(0);
    const FVector velocity0 = SpeedBeforeHit(info0, contact.ContactVelocity[0]);
    const FVector velocity1 = SpeedBeforeHit(info1, contact.ContactVelocity[1]);
    const FLOAT impactVelocity = std::fabs(Dot(contact.ContactNormal, velocity1 - velocity0));

    const UBOOL bIsFirst = info0.Actor == this;
    if (bIsFirst || info1.Actor == this) {
        const FRigidBodyCollisionInfo& mine = bIsFirst ? info0 : info1;
        const FRigidBodyCollisionInfo& other = bIsFirst ? info1 : info0;
        if (mine.Component && mine.Component->ScriptRigidBodyCollisionThreshold > 0.f && !(impactVelocity < mine.Component->ScriptRigidBodyCollisionThreshold))
            eventRigidBodyCollision(mine.Component, other.Component, contacts, !bIsFirst);
    }

    for (INT i = 0; i < GeneratedEvents.Num(); i++)
        if (USeqEvent_RigidBodyCollision* const event = Cast<USeqEvent_RigidBodyCollision>(GeneratedEvents(i)))
            event->CheckRBCollisionActivate(bIsFirst ? info0 : info1, bIsFirst ? info1 : info0, contacts, impactVelocity);
}

// 823bd1f8: pushes the bodies on the line of the arrow
void ARB_LineImpulseActor::FireLineImpulse()
{
    constexpr DWORD TRACE_ImpulseBodies = 0x2093;
    const FVector direction = TransformNormal(LocalToWorld(), MakeVector(1.f, 0.f, 0.f));
    const FVector end = Location + direction * ImpulseRange;
    const FVector impulse = direction * ImpulseStrength;

    if (bStopAtFirstHit) {
        FCheckResult hit;
        if (GWorld->SingleLineCheck(hit, this, end, Location, TRACE_ImpulseBodies))
            return;
        if (URB_BodyInstance* const body = hit.Component->GetBodyInstance())
            AddImpulseToInstance(impulse, hit.Location, bVelChange, body);
        return;
    }

    FMemMark mark(GMem);
    for (FCheckResult* hit = GWorld->MultiLineCheck(GMem, end, Location, FVector{0.f, 0.f, 0.f}, TRACE_ImpulseBodies, this); hit; hit = hit->Next)
        if (URB_BodyInstance* const body = hit->Component->GetBodyInstance(hit->BoneName))
            AddImpulseToInstance(impulse, hit->Location, bVelChange, body);
}

// 823bdc70
void AActor::execSetPhysics(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(newPhysics);
    P_FINISH;
    SetPhysics(newPhysics);
}

// 823bdfc8
void AActor::execMoveSmooth(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, delta);
    P_FINISH;
    bJustTeleported = 0;
    *static_cast<UBOOL*>(Result) = MoveSmooth(delta);
}
