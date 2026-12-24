// static meshes in the world: their materials, their baked light and the shapes they collide with.
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnLightMap.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"
#include "UnStaticMesh.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

#include <algorithm>

constexpr INT CurrentCachedPhysDataVersion = 0x02050007; // 82bbea40

// 82452270: not for actors that never move
void UStaticMeshComponent::SetStaticMesh(UStaticMesh* newMesh)
{
    if (newMesh == StaticMesh || (Owner && Owner->bStatic))
        return;
    TermComponentRBPhys(nullptr);
    {
        FComponentReattachContext context(this);
        StaticMesh = newMesh;
    }
    InitComponentRBPhys(Owner && Owner->Physics != PHYS_RigidBody);
}
// 82452658: its own material or that of the mesh
UMaterialInstance* UStaticMeshComponent::GetElementMaterial(INT index) const
{
    if (index < Materials.Num() && Materials(index))
        return Materials(index);
    if (StaticMesh && index < StaticMesh->LODModels(0).Elements.Num())
        return StaticMesh->LODModels(0).Elements(index).Material;
    return nullptr;
}
// 82452630
INT UStaticMeshComponent::GetNumElements() const { return StaticMesh ? StaticMesh->LODModels(0).Elements.Num() : 0; }

// 82452870
void UStaticMeshComponent::PostEditChange(UProperty* property)
{
    if (OverriddenLightMapResolution > 0) {
        INT size = 1;
        while (size < OverriddenLightMapResolution)
            size <<= 1;
        OverriddenLightMapResolution = size;
    } else
        OverriddenLightMapResolution = 0;
    // a mesh cannot be drawn with the material of a decal
    for (INT i = 0; i < Materials.Num(); i++)
        if (Materials(i) && Materials(i)->IsA(UDecalMaterial::StaticClass()))
            Materials(i) = nullptr;
    SubDivisionStepSize = std::clamp(SubDivisionStepSize, 1, 128);
    MaxSubDivisions = std::clamp(MaxSubDivisions, 2, 50);
    MinSubDivisions = std::clamp(MinSubDivisions, 2, MaxSubDivisions);
    Super::PostEditChange(property);
}
// 82452738
void UStaticMeshComponent::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < LODData.Num(); i++)
        if (LODData(i).LightMap)
            LODData(i).LightMap->AddReferencedObjects(objects);
}
// 82452848: baked light is never the same in two components
UBOOL UStaticMeshComponent::AreNativePropertiesIdenticalTo(const UComponent* other) const
{
    return !LODData.Num() && !static_cast<const UStaticMeshComponent*>(other)->LODData.Num();
}

// 82453050
void UStaticMeshComponent::Attach()
{
    // a light map with another number of vertices was made for an older mesh
    for (INT i = 0; i < LODData.Num(); i++)
        if (LODData(i).LightMap)
            if (const FLightMap1D* const lightMap = LODData(i).LightMap->GetLightMap1D())
                if (lightMap->DirectionalSamples.ElementCount != StaticMesh->LODModels(i).NumVertices)
                    LODData(i).LightMap = nullptr;
    TickGroup = TickGroup > TG_DuringAsyncWork ? TG_PostAsyncWork : BlockActors ? TG_PreAsyncWork : TG_DuringAsyncWork;
    bIsOwnerAStaticMeshActor = Cast<AStaticMeshActor>(Owner) != nullptr;
    Super::Attach();
}
// 82452fe8
UBOOL UStaticMeshComponent::IsValidComponent() const
{
    return StaticMesh && StaticMesh->LODModels.Num() && StaticMesh->LODModels(0).NumVertices && Super::IsValidComponent();
}
// 82452e60: the mesh with the simple shapes that bodies collide with
void UStaticMeshComponent::UpdateBounds()
{
    if (!StaticMesh) {
        Super::UpdateBounds();
        return;
    }
    Bounds = TransformBounds(StaticMesh->Bounds, LocalToWorld);
    if (StaticMesh->BodySetup) {
        FMatrix transform;
        FVector scale;
        GetTransformAndScale(this, transform, scale);
        Bounds = UnionBounds(Bounds, BoxBounds(CalcGeomAABB(StaticMesh->BodySetup->AggGeom, transform, scale)));
    }
    constexpr FLOAT Margin = 1.f;
    Bounds.BoxExtent = Bounds.BoxExtent + MakeVector(Margin, Margin, Margin);
    Bounds.SphereRadius += Margin;
}

// 8259bc18
void UStaticMeshComponent::InvalidateLightingCache()
{
    MarkLightingRequiringRebuild();
    FComponentReattachContext context(this);
    IrrelevantLights.Empty();
    for (INT i = 0; i < LODData.Num(); i++) {
        LODData(i).ShadowMaps.Empty();
        LODData(i).ShadowVertexBuffers.Empty();
        LODData(i).LightMap = nullptr;
    }
}
// 824529c8
void UStaticMeshComponent::CheckForErrors()
{
    Super::CheckForErrors();
    const FString ownerName = Owner ? Owner->GetName() : FString(TEXT("None"));
    for (INT i = 0; i < Materials.Num(); i++) {
        UMaterialInstance* const instance = Materials(i);
        if (!instance)
            continue;
        if (instance->IsA(UDecalMaterial::StaticClass()))
            GWarn->MapCheck_Add(MCTYPE_WARNING, Owner,
                                *Printf(TEXT("%s::%s : Decal material %s is applied to a static mesh"), *GetName(), *ownerName, *instance->GetName()),
                                MCACTION_NONE, TEXT("DecalMaterialStaticMesh"));
        const UMaterial* const material = instance->GetMaterial();
        if (material && material->IsA(UDecalMaterial::StaticClass()))
            GWarn->MapCheck_Add(MCTYPE_WARNING, Owner,
                                *Printf(TEXT("%s::%s : Material instance %s refers to a decal material (%s) but is applied to a static mesh"),
                                        *GetName(), *ownerName, *instance->GetName(), *material->GetName()),
                                MCACTION_NONE, TEXT("DecalMaterialInstanceStaticMesh"));
    }
}

// 82452490
void UStaticMeshComponent::GetLightMapResolution(INT& width, INT& height) const
{
    width = height = !StaticMesh ? 0 : bOverrideLightMapResolution ? OverriddenLightMapResolution : StaticMesh->LightMapResolution;
}
// 824524f0: an estimate for light in a texture or in the vertices
void UStaticMeshComponent::GetLightAndShadowMapMemoryUsage(INT& lightMapMemory, INT& shadowMapMemory) const
{
    lightMapMemory = 0;
    shadowMapMemory = 0;
    INT width = 0, height = 0;
    GetLightMapResolution(width, height);
    if (!HasStaticShadowing() || !StaticMesh)
        return;
    const FStaticMeshRenderData& lod = StaticMesh->LODModels(0);
    if (width > 0 && height > 0 && StaticMesh->LightMapCoordinateIndex >= 0 && StaticMesh->LightMapCoordinateIndex < lod.VertexBuffer.NumTexCoords) {
        constexpr FLOAT MipFactor = 1.33f;
        constexpr FLOAT LightMapBytesPerTexel = 1.5f;
        const FLOAT texels = height * width * MipFactor;
        shadowMapMemory = static_cast<INT>(texels);
        lightMapMemory = static_cast<INT>(texels * LightMapBytesPerTexel);
    } else {
        constexpr INT LightMapBytesPerVertex = 12;
        shadowMapMemory = lod.NumVertices * static_cast<INT>(sizeof(FLOAT));
        lightMapMemory = lod.NumVertices * LightMapBytesPerVertex;
    }
}

// 82417de0
URB_BodySetup* UStaticMeshComponent::GetRBBodySetup() const { return StaticMesh ? StaticMesh->BodySetup : nullptr; }

static UBOOL IsSameScale(const FVector& a, const FVector& b)
{
    constexpr FLOAT Tolerance = 0.0001f;
    return std::fabs(a.X - b.X) < Tolerance && std::fabs(a.Y - b.Y) < Tolerance && std::fabs(a.Z - b.Z) < Tolerance;
}
// 82481418
const FKCachedConvexData* ULevel::GetStaticMeshPhysData(UStaticMesh* mesh, const FVector& scale3D) const
{
    if (CachedPhysSMDataVersion != CurrentCachedPhysDataVersion)
        return nullptr;
    TArray<FCachedPhysSMData> entries;
    CachedPhysSMDataMap.MultiFind(mesh, entries);
    for (INT i = 0; i < entries.Num(); i++)
        if (IsSameScale(entries(i).Scale3D, scale3D))
            return &CachedPhysSMDataStore(entries(i).CachedDataIndex);
    return nullptr;
}
// 82417e00: the shapes made ahead for this scale, from the mesh or from the level
const FKCachedConvexData* UStaticMeshComponent::GetCachedPhysData(const FVector& scale3D) const
{
    if (!StaticMesh)
        return nullptr;
    const URB_BodySetup* const setup = StaticMesh->BodySetup;
    if (setup && setup->PreCachedPhysDataVersion == CurrentCachedPhysDataVersion && setup->PreCachedPhysScale.Num() == setup->PreCachedPhysData.Num())
        for (INT i = 0; i < setup->PreCachedPhysScale.Num(); i++)
            if (IsSameScale(setup->PreCachedPhysScale(i), scale3D))
                return &setup->PreCachedPhysData(i);
    return Owner ? static_cast<const ULevel*>(Owner->Outer)->GetStaticMeshPhysData(StaticMesh, scale3D) : nullptr;
}
