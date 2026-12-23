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
UBOOL UPrimitiveComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
UBOOL TermRBBody(URB_BodyInstance* body, void* scene) { NOT_DECOMPILED(0x8245a988); }
void UPrimitiveComponent::InitComponentRBPhys(UBOOL bFixed) { NOT_DECOMPILED(0x82416138); }
void UpdateConstraintFramesFromActor(ARB_ConstraintActor* constraint) { NOT_DECOMPILED(0x8245e310); }
void URB_BodyInstance::SetFixed(UBOOL bNewFixed) { NOT_DECOMPILED(0x8245ab88); }
void AddImpulseToInstance(const FVector& impulse, const FVector& position, UBOOL bVelChange, URB_BodyInstance* body) { NOT_DECOMPILED(0x82415400); }
URB_BodyInstance* UPrimitiveComponent::GetBodyInstance(FName boneName) { NOT_DECOMPILED(0x82415ec0); } // slot 0x168
void USequenceOp::GetVectorVars(TArray<FVector*>& values, const TCHAR* description) { NOT_DECOMPILED(0x82349058); }
void PropagatePropertyChange(UObject* object, UProperty* property, INT offset) {} // slot 0xc of 82bbdeb0, 82482408
UBOOL GIsInSeamlessTravel = 0; // 82c0c8f8, written by the travel code that is not decompiled yet
FString GetSeamlessTravelMapName() { NOT_DECOMPILED(0x82379cf0); }

// the frame of the rigid body scene, UWorld::Tick calls them
void StartWorldRBPhysFrame(UWorld*, FLOAT) { NOT_DECOMPILED(0x82481800); }
void WaitRBPhysScene(void*) { NOT_DECOMPILED(0x82482f10); }
void DrawRBPhysDebugLines(void*, ULineBatchComponent*) { NOT_DECOMPILED(0x8247ff80); }
void WaitRBPhysCommands(void*) { NOT_DECOMPILED(0x82483040); }
UBOOL URB_BodyInstance::IsDynamicBody() const { NOT_DECOMPILED(0x8245b068); }
FVector URB_BodyInstance::GetUnrealWorldVelocity() { NOT_DECOMPILED(0x8245aee0); }
FMatrix URB_BodyInstance::GetUnrealWorldTM() { NOT_DECOMPILED(0x8245add8); }
void USVehicleSimBase::ProcessWheel(void* shape, USVehicleWheel* wheel) { NOT_DECOMPILED(0x82478fc0); }
