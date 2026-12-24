// groups of cover links, door markers and the small answers of reach specs and vehicles.
#include "UnNavigation.h"
#include "UnNavigationOctree.h"

void RemoveFromNode(FNavigationOctreeObject* object);

// calls visit for every cover link of the group, references that are not loaded are dropped
template <class T> static void ForEachLink(TArray<FNavReference>& links, T visit)
{
    for (INT i = 0; i < links.Num(); i++) {
        if (ACoverLink* const link = Cast<ACoverLink>(links(i).Nav))
            visit(link);
        else
            links.Remove(i--);
    }
}

// 823ac8e0
void ACoverGroup::EnableGroup()
{
    ForEachLink(CoverLinkRefs, [](ACoverLink* link) { link->bDisabled = 0; });
}

// 823ac968
void ACoverGroup::DisableGroup()
{
    ForEachLink(CoverLinkRefs, [](ACoverLink* link) { link->bDisabled = 1; });
}

// 823ac9f0
void ACoverGroup::ToggleGroup()
{
    ForEachLink(CoverLinkRefs, [](ACoverLink* link) { link->bDisabled = !link->bDisabled; });
}

// 823acb70
void ACoverGroup::GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel)
{
    for (INT i = 0; i < CoverLinkRefs.Num(); i++) {
        FNavReference& link = CoverLinkRefs(i);
        if ((link.Guid.A | link.Guid.B | link.Guid.C | link.Guid.D) && (link.Nav != nullptr) == (bIsRemovingLevel != 0))
            actorRefs.AddItem(&link);
    }
}

// 823a7798: where the pawn stands beside the cover
FVector ACoverLink::GetDestination(AController* c)
{
    FVector destination = Location;
    if (c && c->Pawn)
        destination = destination + c->Pawn->GetCoverDestinationOffset(this);
    return destination;
}

// 823af028
UBOOL ADoorMarker::HasAssociatedLevelGeometry(AActor* other) { return other && other == MyDoor; }

// 823af048: the door is out of the way while the paths are built
void ADoorMarker::PrePath()
{
    if (!MyDoor)
        return;
    MyDoor->MyMarker = this;
    if (MyDoor->bBlockActors && MyDoor->bCollideActors) {
        MyDoor->SetCollision(0, MyDoor->bBlockActors, MyDoor->bIgnoreEncroachers);
        bTempDisabledCollision = 1;
    }
}

// 823af0c0
void ADoorMarker::PostPath()
{
    if (bTempDisabledCollision && MyDoor)
        MyDoor->SetCollision(1, MyDoor->bBlockActors, MyDoor->bIgnoreEncroachers);
}

// 823af100
void ADoorMarker::FindBase()
{
    if (GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay)
        return;
    PrePath();
    Super::FindBase();
    PostPath();
}

// 823b4760
UBOOL UForcedReachSpec::PrepareForMove(AController* c)
{
    if (Super::PrepareForMove(c))
        return 1;
    if (!c || !c->Pawn || !End.Nav->bSpecialForced)
        return 0;
    End.Nav->eventSuggestMovePreparation(c->Pawn);
    return 1;
}

// 823b5a30
void UReachSpec::FinishDestroy()
{
    if (auto* const object = static_cast<FNavigationOctreeObject*>(NavOctreeObject)) {
        if (object->OctreeNode && GWorld && GWorld->NavigationOctree)
            RemoveFromNode(object);
        delete object;
        NavOctreeObject = nullptr;
    }
    Super::FinishDestroy();
}

static FPlane MakeColor(FLOAT r, FLOAT g, FLOAT b)
{
    FPlane color;
    color.X = r;
    color.Y = g;
    color.Z = b;
    color.W = 0.f;
    return color;
}

// 823b47d8: flying is orange, special moves are pink, the other paths go by the size of who fits through
FPlane UReachSpec::PathColor()
{
    if ((reachFlags & R_FLY) && !(reachFlags & R_WALK))
        return MakeColor(1.f, 0.5f, PathColorIndex == 0 ? 0.f : 0.3f);
    if (reachFlags & R_SPECIAL)
        return MakeColor(1.f, 0.5f, 1.f);
    switch (PathColorIndex) {
    case 1:
        return MakeColor(0.f, 1.f, 0.f);
    case 2:
        return MakeColor(1.f, 1.f, 1.f);
    case 3:
        return MakeColor(1.f, 0.5f, 1.f);
    default:
        return MakeColor(0.f, 0.f, 1.f);
    }
}

// 823b94e8
UBOOL AActor::BlockedByVehicle()
{
    const AGameInfo* const game = GWorld->GetWorldInfo()->Game;
    if (!game || !game->bAllowVehicles || !bCollideActors)
        return 0;
    for (INT i = 0; i < Touching.Num(); i++)
        if (Touching(i) && Touching(i)->GetAPawn() && Cast<AVehicle>(Touching(i)))
            return 1;
    return 0;
}

// 823b9b40: the driver sees what the vehicle owns
UBOOL AVehicle::IsRelevancyOwnerFor(AActor*, AActor* actorOwner)
{
    return actorOwner == this || (Driver && actorOwner == Driver);
}

// 82326b18
FPlane ULadderReachSpec::PathColor() { return MakeColor(1.f, 0.5f, 1.f); }
// 82326a58
FPlane UProscribedReachSpec::PathColor() { return MakeColor(1.f, 0.f, 0.f); }
// 82326580
FPlane UForcedReachSpec::PathColor() { return MakeColor(1.f, 1.f, 0.f); }
// 82326be0
FPlane UAdvancedReachSpec::PathColor() { return MakeColor(1.f, 0.f, 1.f); }
