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
