// the bodies of static meshes, brushes and terrain. they are made of all triangles, or of the hulls of a brush.
#include "UnClass.h"
#include "UnInit.h"
#include "UnConvexHull.h"
#include "UnModel.h"
#include "UnPhysicsScene.h"
#include "UnStaticMesh.h"
#include "UnStaticMeshRender.h"
#include "UnTerrain.h"
#include "UnWorld.h"

#include "NxCooking.h"

#include <cmath>
#include <cstring>

static void StartBodyInstance(UPrimitiveComponent* component)
{
    component->BodyInstance = NewBodyInstance();
    component->BodyInstance->OwnerComponent = component;
    component->BodyInstance->SceneIndex = GWorld->RBPhysScene->SceneIndex;
}

static void CreateBody(UPrimitiveComponent* component, const NxActorDesc& desc, INT scene)
{
    NxActor* const actor = GWorld->RBPhysScene->GetNxScene(scene)->createActor(desc);
    if (!actor)
        return;
    if (scene == PHYS_SCENE_Hardware)
        MapMeshPages(actor);
    component->BodyInstance->BodyData[scene] = actor;
    actor->userData = component->BodyInstance;
}

static NxTriangleMesh* LoadTriangleMesh(const FNxMemoryBuffer& buffer)
{
    NxTriangleMesh* const mesh = GNovodexSDK->createTriangleMesh(buffer);
    if (mesh) {
        // nobody but the engine releases it
        mesh->UseCount = 2;
        GNumPhysXTriMeshes++;
    }
    return mesh;
}

// 82481560: what the level has for a mesh at a scale
static TArray<BYTE>* FindCookedMesh(ULevel* level, UStaticMesh* mesh, const FVector& scale)
{
    if (level->CachedPhysSMDataVersion != CurrentCachedPhysDataVersion)
        return nullptr;
    TArray<FCachedPhysSMData> entries;
    level->CachedPhysPerTriSMDataMap.MultiFind(mesh, entries);
    for (INT i = 0; i < entries.Num(); i++)
        if (IsNearlyZero(entries(i).Scale3D - scale))
            return &level->CachedPhysPerTriSMDataStore(entries(i).CachedDataIndex).CachedPerTriData;
    return nullptr;
}

// 82417ee8: a mesh without simple shapes cannot move by itself, so it is only made for fixed components
void UStaticMeshComponent::InitComponentRBPhys(UBOOL bFixed)
{
    FRBPhysScene* const physScene = GWorld->RBPhysScene;
    const bool bIsStatic = Owner && Owner->bStatic;
    if (!StaticMesh || !physScene || BodyInstance || (bIsStatic && !BlockRigidBody))
        return;
    if (StaticMesh->UseSimpleRigidBodyCollision) {
        Super::InitComponentRBPhys(bFixed);
        return;
    }
    if (!bFixed)
        return;

    FMatrix transform;
    FVector scale;
    GetTransformAndScale(this, transform, scale);
    const bool bInHardware = HasHardwareScene() && bIsStatic;
    NxTriangleMesh* meshes[PHYS_SCENE_Count] = {};
    StartBodyInstance(this);

    for (INT i = 0; i < StaticMesh->PhysMeshScale3D.Num() && !meshes[PHYS_SCENE_Software]; i++) {
        if (!IsNearlyZero(StaticMesh->PhysMeshScale3D(i) - scale))
            continue;
        meshes[PHYS_SCENE_Software] = StaticMesh->PhysMesh(i);
        // it could not be made before
        if (!meshes[PHYS_SCENE_Software])
            return;
        if (bInHardware)
            meshes[PHYS_SCENE_Hardware] = StaticMesh->PhysMeshHW(i);
    }
    if (!meshes[PHYS_SCENE_Software]) {
        TArray<BYTE> ownData;
        TArray<BYTE>* cookedData = Owner ? FindCookedMesh(static_cast<ULevel*>(Owner->Outer), StaticMesh, scale) : nullptr;
        if (!cookedData) {
            if (!GIsEpicInternal)
                MakeStaticMeshCookedData(ownData, StaticMesh, scale);
            cookedData = &ownData;
        }
        const FNxMemoryBuffer buffer(cookedData);
        meshes[PHYS_SCENE_Software] = cookedData->Num() ? LoadTriangleMesh(buffer) : nullptr;
        StaticMesh->PhysMesh.AddItem(meshes[PHYS_SCENE_Software]);
        if (bInHardware) {
            meshes[PHYS_SCENE_Hardware] = cookedData->Num() ? LoadTriangleMesh(buffer) : nullptr;
            StaticMesh->PhysMeshHW.AddItem(meshes[PHYS_SCENE_Hardware]);
        }
        StaticMesh->PhysMeshScale3D.AddItem(scale);
    }

    UPhysicalMaterial* material = GEngine->DefaultPhysMaterial;
    if (PhysMaterialOverride)
        material = PhysMaterialOverride;
    else if (StaticMesh->BodySetup && StaticMesh->BodySetup->PhysMaterial)
        material = StaticMesh->BodySetup->PhysMaterial;

    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        if (!meshes[i])
            continue;
        NxTriangleMeshShapeDesc shape;
        shape.meshData = meshes[i];
        shape.materialIndex = physScene->FindPhysMaterialIndex(material);
        NxBodyDesc body;
        body.flags |= NX_BF_KINEMATIC;
        NxActorDesc desc;
        desc.shapes.PushBack(&shape);
        desc.globalPose = U2NTransform(transform);
        desc.density = 1.f;
        if (!bIsStatic)
            desc.body = &body;
        if (!BlockRigidBody)
            desc.flags = NX_AF_DISABLE_COLLISION;
        CreateBody(this, desc, i);
    }
}

// 82418700: the simulation may still use them
void UStaticMesh::ClearPhysMeshCache()
{
    for (TArray<NxTriangleMesh*>* const meshes : { &PhysMesh, &PhysMeshHW }) {
        for (INT i = 0; i < meshes->Num(); i++)
            if ((*meshes)(i))
                GPendingKillTriMeshes.AddItem((*meshes)(i));
        meshes->Empty();
    }
    PhysMeshScale3D.Empty();
}

// 82451c60
UBOOL UStaticMesh::IsReadyForFinishDestroy()
{
    ClearPhysMeshCache();
    return ReleaseResourcesFence == 0;
}

// 824188d8
void UBrushComponent::BuildSimpleBrushCollision()
{
    if (!Owner)
        return;
    std::memset(static_cast<void*>(&BrushAggGeom), 0, sizeof(BrushAggGeom));
    if (!Brush)
        return;
    TArray<FPlane> planes;
    if (!ModelToHulls(BrushAggGeom, Brush, 0, Brush->RootOutside, planes))
        BrushAggGeom.ConvexElems.Empty();
}

// 82418a70
void UBrushComponent::InitComponentRBPhys(UBOOL)
{
    FRBPhysScene* const physScene = GWorld->RBPhysScene;
    if (!Brush || !physScene || BodyInstance)
        return;
    const APhysicsVolume* const volume = Cast<APhysicsVolume>(Owner);
    const bool bIsWater = volume && volume->bWaterVolume;
    const bool bIsStatic = Owner && Owner->bStatic;
    if (bIsStatic && !BlockRigidBody && !bIsWater)
        return;

    if (!BrushPhysDesc) {
        auto& cookedData = reinterpret_cast<FKCachedConvexData&>(CachedPhysBrushData);
        if (!cookedData.CachedConvexElements.Num() || CachedPhysBrushDataVersion != CurrentCachedPhysDataVersion) {
            BuildSimpleBrushCollision();
            BuildPhysBrushData();
        }
        if (cookedData.CachedConvexElements.Num() > 0)
            BrushPhysDesc = InstanceNovodexGeom(BrushAggGeom, MakeVector(1.f, 1.f, 1.f), &cookedData);
        cookedData.CachedConvexElements.Empty();
    }
    if (!BrushPhysDesc)
        return;

    FMatrix transform = LocalToWorld;
    RemoveScaling(transform);
    NxActorDesc desc;
    desc.globalPose = U2NTransform(transform);
    desc.density = 1.f;
    const u16 materialIndex = physScene->FindPhysMaterialIndex(PhysMaterialOverride ? PhysMaterialOverride : GEngine->DefaultPhysMaterial);
    const NxActorDesc* const shapes = static_cast<const NxActorDesc*>(BrushPhysDesc);
    for (u32 i = 0; i < shapes->shapes.Size(); i++) {
        NxShapeDesc* const shape = shapes->shapes[i];
        shape->materialIndex = materialIndex;
        shape->group = bIsWater ? RBGROUP_Water : RBGROUP_Default;
        desc.shapes.PushBack(shape);
    }
    NxBodyDesc body;
    if (!bIsStatic) {
        body.flags |= NX_BF_KINEMATIC;
        desc.body = &body;
    }
    if (!BlockRigidBody && !bIsWater)
        desc.flags = NX_AF_DISABLE_COLLISION;

    StartBodyInstance(this);
    const bool bInHardware = bUseHardwareScene && HasHardwareScene();
    const bool bIsInScene[PHYS_SCENE_Count] = { !bInHardware || bIsStatic, bInHardware };
    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        if (!bIsInScene[i])
            continue;
        if (NxActor* const actor = physScene->GetNxScene(i)->createActor(desc)) {
            BodyInstance->BodyData[i] = actor;
            actor->userData = BodyInstance;
        }
    }
}

// 82419048
void UBrushComponent::FinishDestroy()
{
    if (NxActorDesc* const shapes = static_cast<NxActorDesc*>(BrushPhysDesc)) {
        for (u32 i = 0; i < shapes->shapes.Size(); i++) {
            NxShapeDesc* const shape = shapes->shapes[i];
            if (shape->type == NX_SHAPE_CONVEX)
                GPendingKillConvexMeshes.AddItem(static_cast<NxConvexShapeDesc*>(shape)->meshData);
            delete shape;
        }
        delete shapes;
        BrushPhysDesc = nullptr;
    }
    Super::FinishDestroy();
}

// 82419188
void UTerrainComponent::BuildPhysTerrainData()
{
    if (!Owner)
        return;
    TArray<FVector> vertices;
    TArray<INT> indices;
    GetCollisionData(vertices, indices, Owner->DrawScale3D * Owner->DrawScale * U2PScale);
    CachedPhysTerrainData.Empty();
    if (indices.Num() > 0) {
        NxTriangleMeshDesc desc;
        desc.numVertices = vertices.Num();
        desc.numTriangles = indices.Num() / 3;
        desc.pointStrideBytes = sizeof(FVector);
        desc.triangleStrideBytes = 3 * sizeof(INT);
        desc.points = vertices.GetData();
        desc.triangles = indices.GetData();
        desc.convexEdgeThreshold = 0.001f;
        CookTriangleMesh(desc, CachedPhysTerrainData);
    }
    CachedPhysTerrainDataVersion = CurrentCachedPhysDataVersion;
}

// 82419328
void UTerrainComponent::InitComponentRBPhys(UBOOL)
{
    FRBPhysScene* const physScene = GWorld->RBPhysScene;
    if (!BlockRigidBody || !physScene || BodyInstance || !CollisionVertices.Num())
        return;
    FMatrix transform = Owner->LocalToWorld();
    RemoveScaling(transform);
    const INT numScenes = HasHardwareScene() ? 2 : 1;
    if (!TerrainPhysMesh[0]) {
        if (!CachedPhysTerrainData.Num() || CachedPhysTerrainDataVersion != CurrentCachedPhysDataVersion)
            BuildPhysTerrainData();
        if (CachedPhysTerrainData.Num() > 0) {
            const FNxMemoryBuffer buffer(&CachedPhysTerrainData);
            for (INT i = 0; i < numScenes; i++)
                TerrainPhysMesh[i] = LoadTriangleMesh(buffer);
        }
        CachedPhysTerrainData.Empty();
    }
    if (!TerrainPhysMesh[0])
        return;

    StartBodyInstance(this);
    for (INT i = 0; i < numScenes; i++) {
        NxTriangleMeshShapeDesc shape;
        shape.meshData = static_cast<NxTriangleMesh*>(TerrainPhysMesh[i]);
        shape.materialIndex = physScene->FindPhysMaterialIndex(GEngine->DefaultPhysMaterial);
        NxActorDesc desc;
        desc.shapes.PushBack(&shape);
        desc.globalPose = U2NTransform(transform);
        CreateBody(this, desc, i);
    }
}

// 824197f8
void UTerrainComponent::FinishDestroy()
{
    for (void*& mesh : TerrainPhysMesh)
        if (mesh) {
            GPendingKillTriMeshes.AddItem(static_cast<NxTriangleMesh*>(mesh));
            mesh = nullptr;
        }
    Super::FinishDestroy();
}

// 824812f8: the simulation may still use the meshes, they go later
void ULevel::FinishDestroy()
{
    TermLevelRBPhys(nullptr);
    for (NxTriangleMesh*& mesh : LevelBSPTriMesh) {
        if (mesh)
            GPendingKillTriMeshes.AddItem(mesh);
        mesh = nullptr;
    }
    Super::FinishDestroy();
}
