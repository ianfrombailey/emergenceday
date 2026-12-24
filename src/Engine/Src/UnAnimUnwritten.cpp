// functions the animation code calls that have no body yet. none of them are claimed.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnScene.h"
#include "UnSkeletalMesh.h"
#include "UnWorld.h"

AWorldInfo* GetWorldInfo() { return GWorld->GetWorldInfo(); }
FRBPhysScene* GetWorldPhysScene() { return GWorld->RBPhysScene; }
void AddToPrimitiveHash(FPrimitiveHashBase* hash, UPrimitiveComponent* component) { hash->AddPrimitive(component); }
void RemoveFromPrimitiveHash(FPrimitiveHashBase* hash, UPrimitiveComponent* component) { hash->RemovePrimitive(component); }
void BeginDetachFence(UPrimitiveComponent* component) { BeginFence(component->DetachFence); }
UBOOL IsWorldInTick() { return GWorld->InTick; }
INT GetWorldTickGroup() { return GWorld->TickGroup; }
UBOOL IsLevelBusy(const UObject* level) { return static_cast<const ULevel*>(level)->Field164; }
const TArray<BYTE>& GetLODRequiredBones(const USkeletalMesh* mesh, INT lodIndex) { return LODModels(const_cast<USkeletalMesh*>(mesh))(lodIndex).RequiredBones; }
