// what meshes, models and levels do when they are edited, saved, renamed or let go.
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnModel.h"
#include "UnNavigation.h"
#include "UnRenderResource.h"
#include "UnStaticMesh.h"
#include "UnWorld.h"

// 82451128
void UStaticMesh::ReleaseResources()
{
    for (INT i = 0; i < LODModels.Num(); i++) {
        FStaticMeshRenderData& lod = LODModels(i);
        BeginReleaseResource(&lod.IndexBuffer);
        BeginReleaseResource(&lod.WireframeIndexBuffer);
        BeginReleaseResource(&lod.VertexBuffer);
        BeginReleaseResource(&lod.VertexFactory);
        BeginReleaseResource(&lod.ShadowVertexFactory);
    }
    BeginFence(ReleaseResourcesFence);
}

// 82451c28
void UStaticMesh::BeginDestroy()
{
    Super::BeginDestroy();
    ReleaseResources();
}

// 82451a30
void UStaticMesh::PreEditChange(UProperty* property)
{
    Super::PreEditChange(property);
    ReleaseResources();
    WaitForFence(ReleaseResourcesFence);
}

// 824577a8: every component that shows the mesh attaches again
static void ReattachMeshComponents(const UStaticMesh* mesh)
{
    TArray<FComponentReattachContext*> contexts;
    for (FObjectIterator it(UStaticMeshComponent::StaticClass()); it; ++it) {
        UStaticMeshComponent* const component = static_cast<UStaticMeshComponent*>(*it);
        if (component->HasAnyFlags(RF_ClassDefaultObject) || component->StaticMesh != mesh)
            continue;
        contexts.AddItem(new FComponentReattachContext(component));
        if (component->bAttached)
            component->InvalidateLightingCache();
    }
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    for (INT i = 0; i < contexts.Num(); i++)
        delete contexts(i);
}

static INT RoundUpToPowerOfTwo(INT value)
{
    INT power = 1;
    while (power < value)
        power *= 2;
    return power;
}

// 82451a70: the levels of detail take their materials from what was edited
void UStaticMesh::PostEditChange(UProperty* property)
{
    LightMapResolution = LightMapResolution < 1 ? 0 : RoundUpToPowerOfTwo(LightMapResolution);
    UBOOL bCollisionChanged = 0;
    for (INT i = 0; i < LODModels.Num(); i++)
        for (INT j = 0; j < LODModels(i).Elements.Num(); j++) {
            FStaticMeshElement& element = LODModels(i).Elements(j);
            const FStaticMeshLODElement& edited = LODInfo(i).Elements(j);
            element.Material = edited.Material;
            element.EnableCollision = edited.bEnableCollision;
            if (element.OldEnableCollision != edited.bEnableCollision) {
                bCollisionChanged = 1;
                element.OldEnableCollision = edited.bEnableCollision;
            }
            if (element.Material && element.Material->IsA(UDecalMaterial::StaticClass()))
                element.Material = nullptr;
        }
    if (!bCollisionChanged) {
        for (INT i = 0; i < LODModels.Num(); i++)
            LODModels(i).InitResources(this);
        ReattachMeshComponents(this);
    }
    Super::PostEditChange(property);
}

// 82451f50: the triangles as they were imported and the lines of the wire frame
void UStaticMesh::StripData()
{
    for (INT i = 0; i < LODModels.Num(); i++) {
        LODModels(i).RawTriangles.RemoveBulkData();
        LODModels(i).WireframeIndexBuffer.Indices.Empty();
    }
}

// 824519a8
void UStaticMesh::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < LODModels.Num(); i++)
        for (INT j = 0; j < LODModels(i).Elements.Num(); j++)
            AddReferencedObject(objects, LODModels(i).Elements(j).Material);
}

// 8252d470
void UModel::ReleaseResources()
{
    for (INT i = 0; i < MaterialIndexBuffers.Pairs.Num(); i++)
        BeginReleaseResource(MaterialIndexBuffers.Pairs(i).Value);
    BeginReleaseResource(&VertexBuffer);
    BeginReleaseResource(&VertexFactory);
    BeginReleaseResource(&ShadowVertexBuffer);
    BeginFence(ReleaseResourcesFence);
}

// 8252cd78
void UModel::BeginDestroy()
{
    Super::BeginDestroy();
    ReleaseResources();
}

// 8252cdc0
void UModel::Modify(UBOOL alwaysMarkDirty)
{
    if (Polys)
        Polys->Modify(alwaysMarkDirty);
}

// 8252cd28
void UModel::PostDuplicate()
{
    if (Polys)
        Polys = static_cast<UPolys*>(StaticDuplicateObject(Polys, Polys, Outer, nullptr));
}

// 8252cc48: the polygons move along
UBOOL UModel::Rename(const TCHAR* newName, UObject* newOuter, DWORD flags)
{
    if (newOuter && Polys && Polys->Outer == Outer
        && !Polys->Rename(*MakeUniqueObjectName(newOuter, Polys->Class).ToString(), newOuter, flags))
        return 0;
    return Super::Rename(newName, newOuter, flags);
}

// 8243ef90: the textures that are streamed for the level
void ULevel::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < TextureToInstancesMap.Pairs.Num(); i++)
        AddReferencedObject(objects, TextureToInstancesMap.Pairs(i).Key);
}

static UBOOL IsInOtherPackage(const UObject* a, const UObject* b) { return a->GetOutermost() != b->GetOutermost(); }

// 8243f848: a level is saved without pointers into other levels. actors stand on nothing there, and paths keep the guid of their end
void ULevel::PreSave()
{
    for (const UObject* object = this; object; object = object->Outer)
        if (object->ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject))
            return;
    for (FObjectIterator it(ULightComponent::StaticClass()); it; ++it)
        for (const UObject* outer = it->Outer; outer; outer = outer->Outer)
            if (outer == this) {
                static_cast<ULightComponent*>(*it)->ValidateLightGUIDs();
                break;
            }
    NOT_DECOMPILED(0x82480af0); // makes the data of the physics engine for the meshes of the level
    GWorld->RemoveLevelLists(this);

    for (INT i = 0; i < Actors.Num(); i++) {
        AActor* const actor = Actors(i);
        if (!actor)
            continue;
        if (actor->Base && IsInOtherPackage(actor, actor->Base))
            actor->SetBase(nullptr, MakeVector(0.f, 0.f, 1.f), 1);
        ANavigationPoint* const nav = Cast<ANavigationPoint>(actor);
        for (INT j = 0; nav && j < nav->PathList.Num(); j++) {
            UReachSpec* const spec = nav->PathList(j);
            const FGuid none = {};
            if (!spec || !spec->Start || (!spec->End.Nav && spec->End.Guid == none) || spec->Start != nav) {
                nav->PathList.Remove(j--, 1);
            } else if (spec->End.Nav && IsInOtherPackage(spec->Start, spec->End.Nav)) {
                nav->bHasCrossLevelPaths = 1;
                spec->End.Guid = spec->End.Nav->NavGuid;
            }
        }
    }

    CrossLevelActors.Empty();
    for (INT i = 0; i < Actors.Num(); i++) {
        AActor* const actor = Actors(i);
        if (!actor || actor->IsPendingKill())
            continue;
        TArray<FNavReference*> references;
        actor->GetActorReferences(references, 1);
        actor->GetActorReferences(references, 0);
        UBOOL bCrossesLevels = 0;
        for (INT j = 0; j < references.Num(); j++)
            if (!references(j)->Nav || Cast<ULevel>(references(j)->Nav->Outer) != this) {
                bCrossesLevels = 1;
                references(j)->Nav = nullptr;
            }
        if (bCrossesLevels)
            CrossLevelActors.AddItem(actor);
    }
}
