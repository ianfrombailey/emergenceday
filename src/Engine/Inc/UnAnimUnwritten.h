// what the animation code needs from other parts that are not written yet.
#pragma once

#include "EngineClasses.h"

// the world info of the running world: GWorld at 82bfa09c, its persistent level, the first actor
AWorldInfo* GetWorldInfo();

// UAudioDevice::CreateComponent and UAudioComponent::Play
UAudioComponent* CreateAudioComponent(USoundCue* cue, void* scene, AActor* owner, UBOOL bPlay, UBOOL bStopWhenOwnerDestroyed);
void PlayAudioComponent(UAudioComponent* component);

// UWorld::RBPhysScene at 0x158
void* GetWorldPhysScene();
// NxScene::releaseCloth (slot 0x144) of the scene 82579560 finds by index. false when the scene is gone.
UBOOL ReleaseCloth(void* cloth, INT sceneIndex, UBOOL bHardwareScene);
void StopAudioComponent(UAudioComponent* component);
// makes the animations of a set known to the face of an asset
void MountFaceFXAnimSet(UFaceFXAsset* asset, UFaceFXAnimSet* animSet);

// slots 0x08 and 0x0c of the hash of the world
class FPrimitiveHashBase;
void AddToPrimitiveHash(FPrimitiveHashBase* hash, UPrimitiveComponent* component);
void RemoveFromPrimitiveHash(FPrimitiveHashBase* hash, UPrimitiveComponent* component);
// FRenderCommandFence::BeginFence of DetachFence
void BeginDetachFence(UPrimitiveComponent* component);
// UWorld at 0x130 and 0x138
UBOOL IsWorldInTick();
INT GetWorldTickGroup();
// ULevel at 0x164
UBOOL IsLevelBusy(const UObject* level);
UBOOL SkeletalMeshIsCPUSkinned(const USkeletalMesh* mesh);
// 8257da60 for skinning on the cpu, 8257f5f0 for the gpu
class FSkeletalMeshObject* CreateSkeletalMeshObject(USkeletalMeshComponent* component, UBOOL bCPUSkinned);
// the render thread deletes the object when it is done with it
void BeginCleanup(class FSkeletalMeshObject* object);
// the bones of a lod, FStaticLODModel at 0x24
const TArray<BYTE>& GetLODRequiredBones(const USkeletalMesh* mesh, INT lodIndex);
FBox CalcGeomAABB(const FKAggregateGeom& geom, const FMatrix& bone, const FVector& scale);
