// functions the movement code calls that are not decompiled yet.
#include "UnNavigation.h"
#include "UnNetwork.h"

FLOAT APawn::findPathToward(AActor* goal, FVector goalLocation, NodeEvaluator nodeEval, FLOAT bestWeight, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial) { NOT_DECOMPILED(0x8241e678); }
UBOOL APawn::IsValidTargetFor(const AController* c) const { NOT_DECOMPILED(0x823977b0); }
FBox AActor::GetComponentsBoundingBox(UBOOL bNonColliding) { NOT_DECOMPILED(0x82321240); }
UBOOL UPrimitiveComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
void AActor::physRigidBody(FLOAT deltaTime) { NOT_DECOMPILED(0x823ba838); }
void UPrimitiveComponent::SetRBFixed(UBOOL bFixed) { NOT_DECOMPILED(0x824161f8); }
void UPrimitiveComponent::WakeRigidBody(FName boneName) { NOT_DECOMPILED(0x824143b0); }
UBOOL ModelLineCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix* toWorld, FVector end, FVector start, FVector extent, DWORD flags) { NOT_DECOMPILED(0x82570220); }
void UInterpTrackMove::GetLocationAtTime(UInterpTrackInst* trackInst, FLOAT time, FVector& pos, FRotator& rot) { NOT_DECOMPILED(0x824097d0); }
UBOOL ModelPointCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix* toWorld, FVector location, FVector extent) { NOT_DECOMPILED(0x8256ea38); }
UBOOL UPrimitiveComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
void DrawWireBox(ULineBatchComponent* lines, const FBox& box, FColor color) { NOT_DECOMPILED(0x823e9f28); }
void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color) { NOT_DECOMPILED(0); } // slot 0x10 of the interface at 0x260 of lines
void NetDriverActorDestroyed(UNetDriver* driver, AActor* actor) { NOT_DECOMPILED(0x825672b8); } // slot 0xec, 824f6b40 in UTcpNetDriver
BYTE NetConnectionState(UNetConnection* connection) { NOT_DECOMPILED(0); } // 0x68 of the connection
void CloseChannel(UChannel* channel) { NOT_DECOMPILED(0x824facf8); } // slot 0xd0
UBOOL TermRBBody(URB_BodyInstance* body, void* scene) { NOT_DECOMPILED(0x8245a988); }
void UPrimitiveComponent::InitComponentRBPhys(UBOOL bFixed) { NOT_DECOMPILED(0x82416138); }
void USequence::NotifyMatchStarted(UBOOL, UBOOL, UBOOL) { NOT_DECOMPILED(0x8234b2a0); }
UBOOL ModelFastLineCheck(UModel* model, INT node, const FVector& end, const FVector& start, BYTE bOutside) { NOT_DECOMPILED(0x8256ecb8); }
void UpdateConstraintFramesFromActor(ARB_ConstraintActor* constraint) { NOT_DECOMPILED(0x8245e310); }
void UGameEngine::SetClientTravel(const TCHAR* nextURL, BYTE travelType) { NOT_DECOMPILED(0x82426c38); }
void URB_BodyInstance::SetFixed(UBOOL bNewFixed) { NOT_DECOMPILED(0x8245ab88); }
