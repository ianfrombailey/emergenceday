// functions the game code calls that are not written yet.
#include "UnOctree.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"


UBOOL UWorld::SingleLineCheck(FCheckResult&, AActor*, const FVector&, const FVector&, DWORD, const FVector&, ULightComponent*)
{
    NOT_DECOMPILED(0x823a01b8);
}
UBOOL AController::Tick(FLOAT, INT) { NOT_DECOMPILED(0x823cb2d8); }
ANavigationPoint* APawn::GetBestAnchor(AActor*, FVector, UBOOL, UBOOL, FLOAT&) { NOT_DECOMPILED(0x8238d260); }
FVector ACoverLink::GetSlotLocation(INT) { NOT_DECOMPILED(0x823a7848); }
FRotator ACoverLink::GetSlotRotation(INT) { NOT_DECOMPILED(0x823a7968); }
void ACoverLink::GetSlotActions(INT, TArray<BYTE>&) { NOT_DECOMPILED(0x823ac3e0); }
UBOOL ACoverLink::HasFireLinkTo(INT, const FCoverInfo&) { NOT_DECOMPILED(0x823ac208); }
UBOOL ACoverLink::IsExposedTo(INT, FCoverInfo) { NOT_DECOMPILED(0x823ac358); }
UBOOL ACoverLink::IsValidClaim(AController*, INT, UBOOL, UBOOL) { NOT_DECOMPILED(0x823ac4a8); }
void FNavigationOctreeNode::RadiusCheck(const FVector&, FLOAT, const FBox&, TArray<FNavigationOctreeObject*>&, const FOctreeNodeBounds&)
{
    NOT_DECOMPILED(0x823b13a8);
}
UBOOL ANavigationPoint::IsUsableAnchorFor(APawn*) { NOT_DECOMPILED(0x823adea8); }
void ANavigationPoint::ClearForPathFinding() { NOT_DECOMPILED(0x823a5570); }
