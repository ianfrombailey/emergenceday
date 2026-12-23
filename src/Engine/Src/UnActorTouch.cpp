// which actors touch, the volumes an actor is in, and the script events for both.
#include "UnComponentReattach.h"
#include "UnMemStack.h"
#include "UnNavigation.h"
#include "UnNetwork.h"

// 823244d0
void AActor::eventUnTouch(AActor* Other)
{
    if (IsProbing(ENGINE_UnTouch))
        ProcessEvent(FindFunctionChecked(ENGINE_UnTouch), &Other);
}

// 823a2608
void AActor::eventPhysicsVolumeChange(APhysicsVolume* NewVolume)
{
    if (IsProbing(ENGINE_PhysicsVolumeChange))
        ProcessEvent(FindFunctionChecked(ENGINE_PhysicsVolumeChange), &NewVolume);
}

// 823c9fd0
void AActor::eventPostTouch(AActor* Other)
{
    if (IsProbing(ENGINE_PostTouch))
        ProcessEvent(FindFunctionChecked(ENGINE_PostTouch), &Other);
}

// events with one object as parameter that are written out where they are called
template <class T>
static inline void CallProbedEvent(AActor* actor, FName event, T* object)
{
    if (actor->IsProbing(event))
        actor->ProcessEvent(actor->FindFunctionChecked(event), &object);
}

// 823218a0: adds other to the touched actors. false when it was added and is gone again after the events
UBOOL AActor::BeginTouch(AActor* other, const FVector& hitLocation, const FVector& hitNormal)
{
    for (INT i = 0; i < Touching.Num(); i++)
        if (Touching(i) == other)
            return 1;
    if (GIsGame)
        for (INT i = 0; i < GeneratedEvents.Num(); i++)
            if (USeqEvent_Touch* const event = Cast<USeqEvent_Touch>(GeneratedEvents(i)))
                event->CheckTouchActivate(this, other, 0);
    AddUniqueItem(Touching, other);
    eventTouch(other, hitLocation, hitNormal);
    return Touching.FindItem(other) != -1;
}

// 823219c8
void AActor::EndTouch(AActor* other, UBOOL bNoNotifySelf)
{
    if (!bNoNotifySelf && Touching.FindItem(other) != -1)
        eventUnTouch(other);
    RemoveItem(Touching, other);

    if (GIsGame) {
        for (INT i = 0; i < GeneratedEvents.Num(); i++)
            if (USeqEvent_Touch* const event = Cast<USeqEvent_Touch>(GeneratedEvents(i)))
                event->CheckUnTouchActivate(this, other, 0);
        for (INT i = 0; i < other->GeneratedEvents.Num(); i++)
            if (USeqEvent_Touch* const event = Cast<USeqEvent_Touch>(other->GeneratedEvents(i)))
                event->CheckUnTouchActivate(other, this, 0);
    }

    if (other->Touching.FindItem(this) != -1) {
        other->eventUnTouch(this);
        RemoveItem(other->Touching, this);
    }
}

static UBOOL IsBasedOnThis(const AActor* other, const AActor* base)
{
    for (; other; other = other->Base)
        if (other == base)
            return 1;
    return 0;
}

// 82320c08
void AActor::UnTouchActors()
{
    for (INT i = 0; i < Touching.Num();) {
        if (Touching(i) && !IsOverlapping(Touching(i), nullptr))
            EndTouch(Touching(i), 0);
        else
            i++;
    }
}

// 82320c88
void AActor::FindTouchingActors()
{
    FMemMark mark(GMem);
    FLOAT radius, height;
    GetBoundingCylinder(radius, height);
    const UBOOL bZeroExtent = radius == 0.f && height == 0.f;
    FCheckResult* hit = GWorld->Hash ? GWorld->Hash->ActorEncroachmentCheck(GMem, this, Location, Rotation, TRACE_AllColliding) : nullptr;
    for (; hit; hit = hit->Next) {
        AActor* const other = hit->Actor;
        if (other == this || IsBasedOnThis(other, this) || other == GWorld->GetWorldInfo() || IsBlockedBy(other, hit->Component))
            continue;
        if (hit->Component && !(bZeroExtent ? hit->Component->BlockZeroExtent : hit->Component->BlockNonZeroExtent))
            continue;
        const FVector zero = MakeVector(0.f, 0.f, 0.f);
        const FVector hitLocation = hit->Location != zero ? hit->Location : Location;
        FVector hitNormal = hit->Normal != zero ? hit->Normal : Location - hitLocation;
        hitNormal = hitNormal != zero ? NormalizeOrKeep(hitNormal) : MakeVector(0.f, 0.f, 1.f);
        if (BeginTouch(other, hitLocation, hitNormal))
            other->BeginTouch(this, hitLocation, hitNormal);
    }
    mark.Pop();
}

// 823a1058: finds the volume that rules the physics at the actor's place
void AActor::SetZone(UBOOL bTest, UBOOL bForceRefresh)
{
    if (bDeleteMe)
        return;
    const UBOOL bUseTouch = bCollideActors && !bTest && !bForceRefresh;
    APhysicsVolume* const volume = GWorld->GetWorldInfo()->GetPhysicsVolume(Location, this, bUseTouch);
    if (bTest) {
        PhysicsVolume = volume;
        return;
    }
    if (volume == PhysicsVolume)
        return;
    if (PhysicsVolume) {
        CallProbedEvent(PhysicsVolume, ENGINE_ActorLeavingVolume, this);
        eventPhysicsVolumeChange(volume);
    }
    PhysicsVolume = volume;
    CallProbedEvent(volume, ENGINE_ActorEnteredVolume, this);
}

// 823a11d0
void APhysicsVolume::SetZone(UBOOL bTest, UBOOL bForceRefresh)
{
    if (!bDeleteMe)
        PhysicsVolume = this;
}

// 823a11e8: pawns also have a volume for the head
void APawn::SetZone(UBOOL bTest, UBOOL bForceRefresh)
{
    if (bDeleteMe)
        return;
    const UBOOL bUseTouch = bCollideActors && !bTest && !bForceRefresh;
    APhysicsVolume* const volume = GWorld->GetWorldInfo()->GetPhysicsVolume(Location, this, bUseTouch);
    APhysicsVolume* const headVolume
        = GWorld->GetWorldInfo()->GetPhysicsVolume(MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight), this, bUseTouch);

    if (volume != PhysicsVolume) {
        if (!bTest) {
            if (PhysicsVolume) {
                CallProbedEvent(PhysicsVolume, ENGINE_PawnLeavingVolume, this);
                eventPhysicsVolumeChange(volume);
            }
            if (Controller)
                CallProbedEvent(Controller, ENGINE_NotifyPhysicsVolumeChange, volume);
        }
        PhysicsVolume = volume;
        if (!bTest)
            CallProbedEvent(volume, ENGINE_PawnEnteredVolume, this);
    }

    if (headVolume != HeadVolume) {
        if (!bTest) {
            // the controller can keep the event from the pawn
            struct {
                APhysicsVolume* NewHeadVolume;
                UBOOL ReturnValue;
            } parms = {headVolume, 0};
            if (Controller && Controller->IsProbing(ENGINE_NotifyHeadVolumeChange))
                Controller->ProcessEvent(Controller->FindFunctionChecked(ENGINE_NotifyHeadVolumeChange), &parms);
            if (!parms.ReturnValue)
                CallProbedEvent(this, ENGINE_HeadVolumeChange, headVolume);
        }
        HeadVolume = headVolume;
    }
}

// 823a1520: sets the volumes at the start of a level, from a list of all of them
void AActor::SetVolumes(const TArray<AActor*>& volumes)
{
    for (INT i = 0; i < volumes.Num(); i++) {
        AVolume* const volume = static_cast<AVolume*>(volumes(i));
        APhysicsVolume* const physicsVolume = volume->GetAPhysicsVolume();
        const UBOOL bBothCollide = bCollideActors && volume->bCollideActors;
        if (!(bBothCollide || physicsVolume || volume->bProcessAllActors) || !volume->Encompasses(Location))
            continue;
        if (bBothCollide) {
            AddUniqueItem<AActor*>(volume->Touching, this);
            AddUniqueItem<AActor*>(Touching, volume);
        }
        if (physicsVolume && physicsVolume->Priority > PhysicsVolume->Priority)
            PhysicsVolume = physicsVolume;
        if (volume->bProcessAllActors)
            CallProbedEvent(volume, ENGINE_ProcessActorSetVolume, this);
    }
}

// 823a3688
void ANavigationPoint::SetVolumes(const TArray<AActor*>& volumes)
{
    AActor::SetVolumes(volumes);
    if (PhysicsVolume)
        bMayCausePain = PhysicsVolume->DamagePerSec != 0.f;
}

// 82320f68
void AActor::SetCollisionSize(FLOAT radius, FLOAT height)
{
    if (UCylinderComponent* const cylinder = Cast<UCylinderComponent>(CollisionComponent))
        cylinder->SetSize(height, radius);
    UnTouchActors();
    FindTouchingActors();
    ProcessEvent(FindFunctionChecked(ENGINE_CollisionChanged), nullptr);
    bNetDirty = 1;
}

// 82400910
void UCylinderComponent::SetSize(FLOAT newHeight, FLOAT newRadius)
{
    FComponentReattachContext context(this);
    CollisionHeight = newHeight;
    CollisionRadius = newRadius;
}

void AActor::eventCollisionChanged() { ProcessEvent(FindFunctionChecked(ENGINE_CollisionChanged), nullptr); }

// 82320a08
void AActor::SetCollision(UBOOL bNewCollideActors, UBOOL bNewBlockActors, UBOOL bNewIgnoreEncroachers)
{
    const UBOOL bOldCollideActors = bCollideActors;
    if (bCollideActors == bNewCollideActors && bBlockActors == bNewBlockActors && bIgnoreEncroachers == bNewIgnoreEncroachers)
        return;

    if (bOldCollideActors && !bNewCollideActors) {
        for (INT i = 0; i < Touching.Num();) {
            if (Touching(i))
                Touching(i)->EndTouch(this, 0);
            else
                i++;
        }
    }

    // the components are in the hash only while the actor collides
    const UBOOL bReattach = bCollideActors != bNewCollideActors;
    if (bReattach)
        for (INT i = 0; i < Components.Num(); i++)
            if (UPrimitiveComponent* primitive = Cast<UPrimitiveComponent>(Components(i)))
                primitive->ConditionalDetach();

    bCollideActors = bNewCollideActors;
    bBlockActors = bNewBlockActors;
    bIgnoreEncroachers = bNewIgnoreEncroachers;
    if (bReattach && !IsPendingKill() && !(ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject)))
        UpdateComponents();

    if (bNewCollideActors && !bOldCollideActors)
        FindTouchingActors();
    eventCollisionChanged();
    bNetDirty = 1;
}

// 821917f0: the player at the end of the chain of owners
APlayerController* AActor::GetOwningPlayerController()
{
    AActor* top = this;
    while (top->Owner)
        top = top->Owner;
    return top->GetAPlayerController();
}

// 8236ff40: lets the players of the clients and the local players hear a sound
void AActor::PlaySound(USoundCue* cue, UBOOL bNotReplicated, UBOOL bNoRepToOwner, UBOOL bStopWhenOwnerDestroyed, const FVector* location)
{
    if (!cue)
        return;
    const FVector& place = location ? *location : Location;
    if (!bNotReplicated && WorldInfo->NetMode != NM_Standalone && GWorld->NetDriver) {
        for (INT i = 0; i < GWorld->NetDriver->ClientConnections.Num(); i++) {
            const UNetConnection* const connection = GWorld->NetDriver->ClientConnections(i);
            APlayerController* const listener = connection ? connection->Actor : nullptr;
            if (!listener)
                continue;
            // only one player can be the owner
            if (bNoRepToOwner && GetOwningPlayerController() == listener)
                bNoRepToOwner = 0;
            else
                listener->HearSound(cue, this, place, bStopWhenOwnerDestroyed);
        }
    }
    if (GWorld->GetWorldInfo()->NetMode == NM_DedicatedServer)
        return;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        const ULocalPlayer* const player = GEngine->GamePlayers(i);
        if (player && player->Actor && player->Actor->IsLocalPlayerController())
            player->Actor->HearSound(cue, this, place, bStopWhenOwnerDestroyed);
    }
}
