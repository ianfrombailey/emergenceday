// functions the movement code calls that are not decompiled yet.
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOctree.h"

UBOOL APawn::IsValidTargetFor(const AController* c) const { NOT_DECOMPILED(0x823977b0); }
FBox AActor::GetComponentsBoundingBox(UBOOL bNonColliding) { NOT_DECOMPILED(0x82321240); }
UBOOL UPrimitiveComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
void AActor::physRigidBody(FLOAT deltaTime) { NOT_DECOMPILED(0x823ba838); }
void UPrimitiveComponent::SetRBFixed(UBOOL bFixed) { NOT_DECOMPILED(0x824161f8); }
void UPrimitiveComponent::WakeRigidBody(FName boneName) { NOT_DECOMPILED(0x824143b0); }
void UInterpTrackMove::GetLocationAtTime(UInterpTrackInst* trackInst, FLOAT time, FVector& pos, FRotator& rot) { NOT_DECOMPILED(0x824097d0); }
UBOOL UPrimitiveComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
void DrawWireBox(ULineBatchComponent* lines, const FBox& box, FColor color) { NOT_DECOMPILED(0x823e9f28); }
void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color) { NOT_DECOMPILED(0); } // slot 0x10 of the interface at 0x260 of lines
UBOOL TermRBBody(URB_BodyInstance* body, void* scene) { NOT_DECOMPILED(0x8245a988); }
void UPrimitiveComponent::InitComponentRBPhys(UBOOL bFixed) { NOT_DECOMPILED(0x82416138); }
void UpdateConstraintFramesFromActor(ARB_ConstraintActor* constraint) { NOT_DECOMPILED(0x8245e310); }
void URB_BodyInstance::SetFixed(UBOOL bNewFixed) { NOT_DECOMPILED(0x8245ab88); }
void AddImpulseToInstance(const FVector& impulse, const FVector& position, UBOOL bVelChange, URB_BodyInstance* body) { NOT_DECOMPILED(0x82415400); }
URB_BodyInstance* UPrimitiveComponent::GetBodyInstance(FName boneName) { NOT_DECOMPILED(0x82415ec0); } // slot 0x168
void USequenceOp::GetVectorVars(TArray<FVector*>& values, const TCHAR* description) { NOT_DECOMPILED(0x82349058); }
void PropagatePropertyChange(UObject* object, UProperty* property, INT offset) {} // slot 0xc of 82bbdeb0, 82482408
UBOOL GIsInSeamlessTravel = 0; // 82c0c8f8, written by the travel code that is not decompiled yet
INT* AActor::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel) { NOT_DECOMPILED(0x823190d8); }
void AActor::PreNetReceive() { NOT_DECOMPILED(0x8231e3f0); }
void AActor::PostNetReceive() { NOT_DECOMPILED(0x8231e4f0); }
void UWorld::NotifyReceivedText(UNetConnection* connection, const TCHAR* text) { NOT_DECOMPILED(0x82377410); }
