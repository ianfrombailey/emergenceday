// functions the animation code calls that have no body yet. none of them are claimed.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnScene.h"
#include "UnSkeletalMesh.h"
#include "UnWorld.h"

AWorldInfo* GetWorldInfo() { return GWorld->GetWorldInfo(); }
UAudioComponent* CreateAudioComponent(USoundCue* cue, void* scene, AActor* owner, UBOOL bPlay, UBOOL bStopWhenOwnerDestroyed) { NOT_DECOMPILED(0x822e46e8); }
void PlayAudioComponent(UAudioComponent* component) { NOT_DECOMPILED(0x822e5148); }
void USkeletalMeshComponent::InitArticulated(UBOOL bFixed) { NOT_DECOMPILED(0x82416ed0); }
void USkeletalMeshComponent::TermArticulated(void* scene) { NOT_DECOMPILED(0x82416fa0); }
void USkeletalMeshComponent::InitClothSim(void* physScene) { NOT_DECOMPILED(0x82417600); }
void* GetWorldPhysScene() { return GWorld->RBPhysScene; }
UBOOL ReleaseCloth(void* cloth, INT sceneIndex, UBOOL bHardwareScene) { NOT_DECOMPILED(0x82579560); }
void StopAudioComponent(UAudioComponent* component) { NOT_DECOMPILED(0x822e5258); }
void MountFaceFXAnimSet(UFaceFXAsset* asset, UFaceFXAnimSet* animSet) { NOT_DECOMPILED(0x824ffe08); }
void UPrimitiveComponent::UpdateBounds() { NOT_DECOMPILED(0x823fdb90); }
void UPrimitiveComponent::SetTransformedToWorld() { NOT_DECOMPILED(0x823fef98); }
void UPrimitiveComponent::SetBlockRigidBody(UBOOL bNewBlockRigidBody) { NOT_DECOMPILED(0x824144d0); }
void UPrimitiveComponent::UpdateRBKinematicData() { NOT_DECOMPILED(0x82415f80); }
UMaterialInstance* UMeshComponent::GetElementMaterial(INT index) const { NOT_DECOMPILED(0x823ff9c0); }
void USkeletalMeshComponent::UpdateFaceFX(TArray<FBoneAtom>& atoms, UBOOL bTickFaceFX) { NOT_DECOMPILED(0x823ee668); }
void USkeletalMeshComponent::BlendInPhysics() { NOT_DECOMPILED(0x82510458); }
void USkeletalMeshComponent::UpdateRBBonesFromSpaceBases(UBOOL bMoveUnfixedBodies, UBOOL bTeleport) { NOT_DECOMPILED(0x82510678); }
void USkeletalMeshComponent::UpdateRBJointMotors() { NOT_DECOMPILED(0x825109f0); }
void AddToPrimitiveHash(FPrimitiveHashBase* hash, UPrimitiveComponent* component) { hash->AddPrimitive(component); }
void RemoveFromPrimitiveHash(FPrimitiveHashBase* hash, UPrimitiveComponent* component) { hash->RemovePrimitive(component); }
void BeginDetachFence(UPrimitiveComponent* component) { BeginFence(component->DetachFence); }
UBOOL IsWorldInTick() { return GWorld->InTick; }
INT GetWorldTickGroup() { return GWorld->TickGroup; }
UBOOL IsLevelBusy(const UObject* level) { return static_cast<const ULevel*>(level)->Field164; }
UBOOL SkeletalMeshIsCPUSkinned(const USkeletalMesh* mesh) { NOT_DECOMPILED(0x82473bf0); }
FSkeletalMeshObject* CreateSkeletalMeshObject(USkeletalMeshComponent* component, UBOOL bCPUSkinned) { NOT_DECOMPILED(0x8257da60); }
void BeginCleanup(FSkeletalMeshObject* object) { NOT_DECOMPILED(0x82445500); }
const TArray<BYTE>& GetLODRequiredBones(const USkeletalMesh* mesh, INT lodIndex) { return LODModels(const_cast<USkeletalMesh*>(mesh))(lodIndex).RequiredBones; }
FBox CalcGeomAABB(const FKAggregateGeom& geom, const FMatrix& bone, const FVector& scale) { NOT_DECOMPILED(0x82571168); }
