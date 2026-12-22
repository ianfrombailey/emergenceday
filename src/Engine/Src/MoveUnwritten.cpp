// functions the movement code calls that are not decompiled yet.
#include "UnNavigation.h"

UBOOL AActor::IsOverlapping(AActor* other, FCheckResult* hit) { NOT_DECOMPILED(0x823214f0); }
UBOOL AActor::SuggestTossVelocity(FVector* tossVelocity, const FVector& destination, const FVector& start, FLOAT tossSpeed, FLOAT baseTossZ, FLOAT desiredZPct, const FVector& collisionSize, FLOAT terminalVelocity) { NOT_DECOMPILED(0x82392878); }
UBOOL APawn::ValidAnchor() { NOT_DECOMPILED(0x8241d8c0); }
FLOAT APawn::findPathToward(AActor* goal, FVector goalLocation, NodeEvaluator nodeEval, FLOAT bestWeight, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial) { NOT_DECOMPILED(0x8241e678); }
UReachSpec* ANavigationPoint::GetReachSpecTo(ANavigationPoint* nav) { NOT_DECOMPILED(0x823a3e88); }
UBOOL APawn::IsValidTargetFor(const AController* c) const { NOT_DECOMPILED(0x823977b0); }
void AActor::PostBeginPlay() { NOT_DECOMPILED(0x823a1cc8); }
FBox AActor::GetComponentsBoundingBox(UBOOL bNonColliding) { NOT_DECOMPILED(0x82321240); }
UBOOL UPrimitiveComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) { NOT_DECOMPILED(0x823e2388); }
INT UReachSpec::CostFor(APawn* p) { NOT_DECOMPILED(0x823b3920); }
void UReachSpec::PrepareForMove(AController* c) { NOT_DECOMPILED(0x823b43d0); }
UBOOL UReachSpec::NavigationOverlapCheck(const FBox& box) { NOT_DECOMPILED(0x823b53f0); }
UBOOL AVolume::Encompasses(FVector point) { NOT_DECOMPILED(0x823c6730); }
FCheckResult* UWorld::MultiLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags, AActor* source, ULightComponent* light) { NOT_DECOMPILED(0x823a02f0); }
UBOOL UWorld::FarMoveActor(AActor* actor, const FVector& dest, UBOOL bTest, UBOOL bNoCheck, UBOOL bAttachedMove) { NOT_DECOMPILED(0x8239e048); }
AActor* UWorld::SpawnActor(UClass* actorClass, FName name, const FVector& location, const FRotator& rotation, AActor* templ, UBOOL bNoCollisionFail, UBOOL bRemoteOwned, AActor* owner, APawn* instigator, UBOOL bNoFail) { NOT_DECOMPILED(0x8239c928); }
void AActor::physProjectile(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c72e0); }
void AActor::physFalling(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c4c88); }
void AActor::physWalking(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c6df8); }
void AActor::physInterpolating(FLOAT deltaTime) { NOT_DECOMPILED(0x823c96c0); }
void AActor::physRigidBody(FLOAT deltaTime) { NOT_DECOMPILED(0x823ba838); }
UBOOL UWorld::MoveActor(AActor* actor, const FVector& delta, const FRotator& newRotation, DWORD moveFlags, FCheckResult& hit) { NOT_DECOMPILED(0x8239e3f8); }
UBOOL UWorld::DestroyActor(AActor* actor, UBOOL bNetForce, UBOOL bShouldModifyLevel) { NOT_DECOMPILED(0x8239ced8); }
UBOOL USeqEvent_Touch::CheckTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest) { NOT_DECOMPILED(0x8234e7b8); }
UBOOL USeqEvent_Touch::CheckUnTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest) { NOT_DECOMPILED(0x8234e8d8); }
void UPrimitiveComponent::SetRBFixed(UBOOL bFixed) { NOT_DECOMPILED(0x824161f8); }
void UPrimitiveComponent::WakeRigidBody(FName boneName) { NOT_DECOMPILED(0x824143b0); }
void AActor::ProcessState(FLOAT deltaSeconds) { NOT_DECOMPILED(0x82370288); }
UBOOL APortalTeleporter::TransformActor(AActor* actor) { NOT_DECOMPILED(0x8250c6c0); }
void APawn::physFalling(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c3d48); }
void APawn::physSwimming(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c6890); }
void APawn::physFlying(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c5b88); }
void APawn::physSpider(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c8dd8); }
void APawn::physLadder(FLOAT deltaTime, INT iterations) { NOT_DECOMPILED(0x823c7840); }
UBOOL UWorld::FindSpot(const FVector& extent, FVector& location) { NOT_DECOMPILED(0x8239dc90); }
