// vehicles: the wreck that takes the place of the mesh.
#include "UnAnim.h"
#include "UnMath.h"
#include "UnWorld.h"

// 8247b380: the wreck is placed so that its first bone is where the one of the old mesh was
void ASVehicle::InitVehicleRagdoll(USkeletalMesh* ragdollMesh, UPhysicsAsset* ragdollPhysAsset, FVector actorMove)
{
    if (bDeleteMe || !ragdollMesh || !ragdollPhysAsset)
        return;
    FVector oldRoot = {};
    if (Mesh->SkeletalMesh)
        oldRoot = RefSkeleton(Mesh->SkeletalMesh)(0).BonePos.Position;
    const FVector move = actorMove + TransformNormal(Mesh->LocalToWorld, RefSkeleton(ragdollMesh)(0).BonePos.Position - oldRoot);

    Mesh->TermComponentRBPhys(nullptr);
    Mesh->Animations = nullptr;
    Mesh->AnimTickArray.Empty();
    Mesh->AnimTreeTemplate = nullptr;
    Mesh->SetSkeletalMesh(ragdollMesh, 0);
    Mesh->SetPhysicsAsset(ragdollPhysAsset);
    Mesh->bUseSingleBodyPhysics = 0;
    Mesh->PhysicsWeight = 1.f;
    Mesh->bIgnoreControllers = 1;
    Mesh->bForceDiscardRootMotion = 0;
    Mesh->bHasPhysicsAssetInstance = 1;

    FCheckResult hit;
    GWorld->MoveActor(this, move, Rotation, 0, hit);
    Mesh->InitComponentRBPhys(0);
    Mesh->WakeRigidBody();
}
