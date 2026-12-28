// cover links on things that move.
#include "UnNavigation.h"
#include "WarfareGameClasses.h"

void DestroyScout();
AScout* GetScout();

// 821937f8: every link is tested again after the cover moved
UBOOL ACoverLink_Dynamic::GetFireLinkTo(INT slotIdx, const FCoverInfo& chkCover, BYTE type, TArray<BYTE>& actions)
{
    if (!IsFireLinkValid(LastFireLinkLocation)) {
        for (INT i = 0; i < Slots.Num(); i++) {
            Slots(i).FireLinks.Empty();
            Slots(i).RejectedFireLinks.Empty();
        }
        LastFireLinkLocation = Location;
    }
    return ACoverLink::GetFireLinkTo(slotIdx, chkCover, type, actions);
}

// 82193968
UBOOL ACoverLink_Dynamic::IsFireLinkValid(const FVector& lastLinkLocation)
{
    return SizeSquared(lastLinkLocation - Location) <= InvalidateDistance * InvalidateDistance;
}

// 82192f98: puts the link and its markers at their new place in the path network
void ACoverLink_Dynamic::UpdateCoverLink()
{
    TArray<ANavigationPoint*> nodes;
    nodes.AddItem(this);
    RemoveFromNavigationOctree();
    if (bClearPaths) {
        PathList.Empty();
        for (INT i = 0; i < Slots.Num(); i++) {
            if (ACoverSlotMarker* const marker = Slots(i).SlotMarker) {
                marker->RemoveFromNavigationOctree();
                marker->PathList.Empty();
                nodes.AddItem(marker);
            }
        }
        for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
            for (INT i = 0; i < nav->PathList.Num(); i++) {
                const UReachSpec* const path = nav->PathList(i);
                INT node = 0;
                while (path && node < nodes.Num() && nodes(node) != path->End.Nav)
                    node++;
                if (path && node < nodes.Num())
                    nav->PathList.Remove(i--);
            }
        }
    }

    LastStableLocation = Location;
    for (INT i = 0; i < Slots.Num(); i++) {
        if (ACoverSlotMarker* const marker = Slots(i).SlotMarker) {
            GWorld->FarMoveActor(marker, GetSlotLocation(i), 0, 1);
            marker->ForceUpdateComponents();
        }
    }

    if (bAddToPathNetwork) {
        if (AScout* const scout = GetScout()) {
            const auto newSpec = [scout] {
                return static_cast<UReachSpec*>(UObject::StaticConstructObject(scout->GetDefaultReachSpecClass(), GWorld));
            };
            UReachSpec* spec = nullptr;
            for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
                if (nav->bBlocked)
                    continue;
                for (INT i = 0; i < nodes.Num(); i++) {
                    ANavigationPoint* const node = nodes(i);
                    if (node == nav || !node->CanConnectTo(nav, 1))
                        continue;
                    if (!spec)
                        spec = newSpec();
                    if (!spec->DefineFor(node, nav, scout))
                        continue;
                    node->PathList.AddItem(spec);
                    // a path back, when there is one
                    spec = newSpec();
                    if (spec->DefineFor(nav, node, scout)) {
                        nav->PathList.AddItem(spec);
                        spec = nullptr;
                    }
                }
            }
            BuildFireLinks(scout);
            DestroyScout();
        }
    }

    RemoveFromNavigationOctree();
    AddToNavigationOctree();
    for (INT i = 0; i < Slots.Num(); i++) {
        if (Slots(i).SlotMarker) {
            Slots(i).SlotMarker->RemoveFromNavigationOctree();
            Slots(i).SlotMarker->AddToNavigationOctree();
        }
    }
}

// 821923c0: a link that stands on something stays there
void ACoverLink_Dynamic::FindBase()
{
    if (!Base)
        Super::FindBase();
}

// 82194208: air nodes connect with each other only, as wall nodes do
UBOOL AWarAirPathNode::CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance)
{
    return Cast<AWarAirPathNode>(nav) && Super::CanConnectTo(nav, bCheckDistance);
}

// 821941b8
UBOOL AWarWallPathNode::CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance)
{
    return Cast<AWarWallPathNode>(nav) && Super::CanConnectTo(nav, bCheckDistance);
}

// 82194178
UBOOL AWarWallPathNode::IsUsableAnchorFor(APawn* pawn)
{
    return pawn->Physics == PHYS_Spider && Super::IsUsableAnchorFor(pawn);
}

// 821939b8: from the walls to the jump points and cover in reach. a node on the ceiling only drops to what lies below it
void AWarWallPathNode::AddForcedSpecs(AScout* scout)
{
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        if (!Cast<AJumpPoint>(nav) && !Cast<ACoverLink>(nav))
            continue;
        FCheckResult hit;
        if (!GWorld->SingleLineCheck(hit, this, Location, nav->Location, 0x2286, MakeVector(0.f, 0.f, 0.f)))
            continue;
        const FLOAT up = RotatorVector(Rotation).Z;
        const FVector offset = nav->Location - Location;
        const UBOOL bInReach = SizeSquared(offset) < MaxJumpDist * MaxJumpDist;
        UClass* specClass = nullptr;
        if (up >= scout->WalkableFloorZ || up <= -scout->WalkableFloorZ) {
            const FLOAT radius = nav->CylinderComponent->CollisionRadius;
            if (offset.X * offset.X + offset.Y * offset.Y <= radius * radius && bInReach)
                specClass = UFloorToCeilingReachSpec::StaticClass();
        } else if (bInReach) {
            specClass = UWallTransReachSpec::StaticClass();
        }
        if (specClass) {
            ForcePathTo(nav, scout, specClass);
            nav->ForcePathTo(this, scout, specClass);
        }
    }
}

// 821c8ba8: the scout moves like the pawns of the game
void AWarScout::InitForPathing(ANavigationPoint* start, ANavigationPoint* end)
{
    JumpZ = TestJumpZ;
    Physics = PHYS_Walking;
    GroundSpeed = TestGroundSpeed;
    MaxFallSpeed = TestMaxFallSpeed;
    bJumpCapable = bCanJump = bCanWalk = bCanSwim = bCanClimbLadders = 1;
    bCanFly = 0;
    if (const AWarPawn* const pawn = Cast<AWarPawn>(AWarPawn::StaticClass()->GetDefaultObject())) {
        bJumpCapable = pawn->bJumpCapable;
        bCanJump = pawn->bCanJump;
        bStopAtLedges = pawn->bStopAtLedges;
        bAvoidLedges = pawn->bAvoidLedges;
        MaxStepHeight = pawn->MaxStepHeight;
    }
    if (Cast<AWarWallPathNode>(start) && Cast<AWarWallPathNode>(end))
        Physics = PHYS_Spider;
    else if (Cast<AWarAirPathNode>(start) && Cast<AWarAirPathNode>(end))
        Physics = PHYS_Flying;
    else
        Physics = PHYS_Walking;
}

// 821c8cd8
FVector AWarScout::GetSize(FName desc)
{
    return Super::GetSize(desc == FName(TEXT("Human")) ? FName(TEXT("Common")) : desc);
}

// 821c8db8: by the height of the path
void AWarScout::SetPathColor(UReachSpec* spec)
{
    const FLOAT common = GetSize(FName(TEXT("Common"), FNAME_Find)).Y;
    const FLOAT largest = GetSize(FName(TEXT("Max"), FNAME_Find)).Y;
    const FLOAT height = static_cast<FLOAT>(spec->CollisionHeight);
    if (height <= common)
        spec->PathColorIndex = common <= height ? 1 : 0;
    else
        spec->PathColorIndex = height == largest ? 2 : 3;
}

// 821c8cc0
UClass* AWarScout::GetDefaultReachSpecClass()
{
    return Physics == PHYS_Spider ? UCeilingReachSpec::StaticClass() : DefaultReachSpecClass;
}

// 82192e68: each slot gets a marker of its own
UBOOL ACoverLink_Dynamic::AddMyMarker(AActor*)
{
    for (INT i = 0; i < Slots.Num(); i++) {
        ACoverSlotMarker* const marker = Cast<ACoverSlotMarker>(
            GWorld->SpawnActor(ACoverSlotMarker_Dynamic::StaticClass(), NAME_None, GetSlotLocation(i), GetSlotRotation(i), nullptr, 1, 0, this));
        Slots(i).SlotMarker = marker;
        if (marker) {
            marker->OwningSlot.Link = this;
            marker->OwningSlot.SlotIdx = i;
        }
    }
    return Slots.Num();
}

// 82193918
UBOOL ACoverLink_Dynamic::HasFireLinkTo(INT slotIdx, const FCoverInfo& chkCover)
{
    TArray<BYTE> actions;
    return ACoverLink::GetFireLinkTo(slotIdx, chkCover, 0, actions);
}
