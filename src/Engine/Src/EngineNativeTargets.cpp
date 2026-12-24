// methods the script natives call that are not written yet.
#include "EngineClasses.h"

FLOAT UPhysicsAssetInstance::GetTotalMassBelowBone(FName inBoneName, class UPhysicsAsset* inAsset, class USkeletalMesh* inSkelMesh) { NOT_DECOMPILED(0x8245c4e8); }
FQuat URB_Handle::GetOrientation() { NOT_DECOMPILED(0x8241a600); }
FVector URB_ConstraintInstance::GetConstraintLocation() { NOT_DECOMPILED(0x82460278); }
class URB_BodyInstance* UPrimitiveComponent::GetRootBodyInstance() { NOT_DECOMPILED(0x82414b28); }
void AKAsset::GetAssetPhysicsState() { NOT_DECOMPILED(0x823bc700); }
void AKAsset::SetAssetPhysicsState(UBOOL bWakeBodies) { NOT_DECOMPILED(0x823bc938); }
void ARB_ConstraintActor::SetDisableCollision(UBOOL newDisableCollision) { NOT_DECOMPILED(0x8245ece8); }
void UFaceFXAsset::MountFaceFXAnimSet(class UFaceFXAnimSet* animSet) { NOT_DECOMPILED(0x824ffe08); }
void UFaceFXAsset::UnmountFaceFXAnimSet(class UFaceFXAnimSet* animSet) { NOT_DECOMPILED(0x824fff50); }
void UPrimitiveComponent::AddRadialForce(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff) { NOT_DECOMPILED(0x824159d0); }
void UPrimitiveComponent::AddRadialImpulse(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange) { NOT_DECOMPILED(0x82415758); }
void UPrimitiveComponent::SetNotifyRigidBodyCollision(UBOOL bNewNotifyRigidBodyCollision) { NOT_DECOMPILED(0x824149f0); }
void UPrimitiveComponent::SetRBAngularVelocity(const FVector& newAngVel, UBOOL bAddToCurrent) { NOT_DECOMPILED(0x82414df8); }
void UPrimitiveComponent::SetRBLinearVelocity(const FVector& newVel, UBOOL bAddToCurrent) { NOT_DECOMPILED(0x82414c18); }
void UPrimitiveComponent::SetRBPosition(const FVector& newPos, FName boneName) { NOT_DECOMPILED(0x82414fc8); }
void UPrimitiveComponent::SetRigidBodyIgnorePawns(UBOOL bNewRigidBodyIgnorePawns) { NOT_DECOMPILED(0x82414770); }
void URB_BodyInstance::EnableBoneSpring(UBOOL bInEnableLinear, UBOOL bInEnableAngular, FMatrix& inBoneTarget) { NOT_DECOMPILED(0x8245b128); }
void URB_BodyInstance::SetBlockRigidBody(UBOOL bNewBlockRigidBody) { NOT_DECOMPILED(0x8245ad78); }
void URB_BodyInstance::SetBoneSpringParams(FLOAT inLinearSpring, FLOAT inLinearDamping, FLOAT inAngularSpring, FLOAT inAngularDamping) { NOT_DECOMPILED(0x8245b6b0); }
void URB_BodyInstance::SetBoneSpringTarget(FMatrix& inBoneTarget) { NOT_DECOMPILED(0x8245b988); }
void URB_BodyInstance::SetOnlyCollideWithPawns(UBOOL bNewOnlyPawns) { NOT_DECOMPILED(0x8245aca8); }
void URB_ConstraintInstance::SetAngularDOFLimitScale(FLOAT inSwing1LimitScale, FLOAT inSwing2LimitScale, FLOAT inTwistLimitScale, class USkeletalMeshComponent* skelMeshComp) { NOT_DECOMPILED(0x824618c8); }
void URB_ConstraintInstance::SetAngularDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit) { NOT_DECOMPILED(0x824615a8); }
void URB_ConstraintInstance::SetAngularPositionDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive) { NOT_DECOMPILED(0x82460938); }
void URB_ConstraintInstance::SetAngularPositionTarget(FQuat inPosTarget) { NOT_DECOMPILED(0x824613d8); }
void URB_ConstraintInstance::SetAngularVelocityDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive) { NOT_DECOMPILED(0x82460c38); }
void URB_ConstraintInstance::SetAngularVelocityTarget(FVector inVelTarget) { NOT_DECOMPILED(0x82461498); }
void URB_ConstraintInstance::SetLinearDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit) { NOT_DECOMPILED(0x824610b8); }
void URB_ConstraintInstance::SetLinearPositionDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive) { NOT_DECOMPILED(0x82460308); }
void URB_ConstraintInstance::SetLinearPositionTarget(FVector inPosTarget) { NOT_DECOMPILED(0x82460f38); }
void URB_ConstraintInstance::SetLinearVelocityDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive) { NOT_DECOMPILED(0x82460620); }
void URB_ConstraintInstance::SetLinearVelocityTarget(FVector inVelTarget) { NOT_DECOMPILED(0x82460ff8); }
void URB_Handle::GrabComponent(class UPrimitiveComponent* component, FName inBoneName, FVector grabLocation, UBOOL bConstrainRotation) { NOT_DECOMPILED(0x82419b18); }
void URB_Handle::ReleaseComponent() { NOT_DECOMPILED(0x8241a240); }
void URB_Handle::SetLocation(FVector newLocation) { NOT_DECOMPILED(0x8241a2e8); }
void URB_Handle::SetOrientation(FQuat newOrientation) { NOT_DECOMPILED(0x8241a508); }
void URB_Handle::SetSmoothLocation(FVector newLocation, FLOAT moveTime) { NOT_DECOMPILED(0x8241a378); }
void URB_RadialImpulseComponent::FireImpulse(FVector origin) { NOT_DECOMPILED(0x824198b8); }
void URB_Spring::Clear() { NOT_DECOMPILED(0x8241aa88); }
void URB_Spring::SetComponents(class UPrimitiveComponent* inComponent1, FName inBoneName1, FVector position1, class UPrimitiveComponent* inComponent2, FName inBoneName2, FVector position2) { NOT_DECOMPILED(0x8241a6b0); }
void USkeletalMeshComponent::SetClothExternalForce(const FVector& inForce) { NOT_DECOMPILED(0x82417ca8); }
void USkeletalMeshComponent::SetHasPhysicsAssetInstance(UBOOL bHasInstance) { NOT_DECOMPILED(0x824174b0); }
void USkeletalMeshComponent::UpdateClothParams() { NOT_DECOMPILED(0x82417a88); }
void UPrimitiveComponent::SetRBRotation(const FRotator& newRot, FName boneName) { NOT_DECOMPILED(0x82415078); }
