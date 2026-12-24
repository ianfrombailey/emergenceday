// the bsp of a level in the physics scenes.
#include "NxCooking.h"
#include "UnModel.h"
#include "UnPhysicsScene.h"
#include "UnWorld.h"

struct FPhysTriangle {
    INT Indices[3];
};

constexpr DWORD PF_NotSolid = 0x8;

// 82480868: the triangles of all nodes under one. the material of a triangle is not kept, all get number 0
static void AddNodeTriangles(const UModel& model, INT iNode, TArray<FPhysTriangle>& triangles, TArray<WORD>& materials)
{
    while (iNode != INDEX_NONE) {
        const FBspNode& front = model.Nodes(iNode);
        for (; iNode != INDEX_NONE; iNode = model.Nodes(iNode).iPlane) {
            const FBspNode& node = model.Nodes(iNode);
            if (model.Surfs(node.iSurf).PolyFlags & PF_NotSolid)
                continue;
            for (INT i = 2; i < node.NumVertices; i++) {
                const FPhysTriangle triangle = { { model.Verts(node.iVertPool).pVertex, model.Verts(node.iVertPool + i - 1).pVertex,
                                                   model.Verts(node.iVertPool + i).pVertex } };
                triangles.AddItem(triangle);
                materials.AddItem(0);
            }
        }
        if (front.iBack != INDEX_NONE)
            AddNodeTriangles(model, front.iBack, triangles, materials);
        iNode = front.iFront;
    }
}

// 82480af0
void ULevel::BuildPhysBSPData()
{
    if (Model->Nodes.Num() <= 0)
        return;
    TArray<NxVec3> points;
    points.AddZeroed(Model->Points.Num());
    for (INT i = 0; i < points.Num(); i++)
        points(i) = U2NPosition(Model->Points(i));
    TArray<FPhysTriangle> triangles;
    TArray<WORD> materials;
    AddNodeTriangles(*Model, 0, triangles, materials);

    NxTriangleMeshDesc desc;
    desc.numVertices = points.Num();
    desc.numTriangles = triangles.Num();
    desc.pointStrideBytes = sizeof(NxVec3);
    desc.triangleStrideBytes = sizeof(FPhysTriangle);
    desc.points = points.GetData();
    desc.triangles = triangles.GetData();
    desc.convexEdgeThreshold = 0.001f;
    CookTriangleMesh(desc, CachedPhysBSPData);
    CachedPhysBSPDataVersion = CurrentCachedPhysDataVersion;
}

// 82480d98
void ULevel::InitLevelRBPhys()
{
    if (LevelBSPActor[PHYS_SCENE_Software])
        return;
    const INT sceneCount = HasHardwareScene() ? 2 : 1;
    if (!LevelBSPTriMesh[PHYS_SCENE_Software]) {
        if (GWorld->RBPhysScene && Model->Nodes.Num() > 0) {
            if (!CachedPhysBSPData.Num() || CachedPhysBSPDataVersion != CurrentCachedPhysDataVersion)
                BuildPhysBSPData();
            const FNxMemoryBuffer buffer(&CachedPhysBSPData);
            for (INT i = 0; i < sceneCount; i++) {
                LevelBSPTriMesh[i] = GNovodexSDK->createTriangleMesh(buffer);
                LevelBSPTriMesh[i]->UseCount = 2;
                GNumPhysXTriMeshes++;
            }
        }
        CachedPhysBSPData.Empty();
    }
    if (!LevelBSPTriMesh[PHYS_SCENE_Software])
        return;

    for (INT i = 0; i < sceneCount; i++) {
        NxTriangleMeshShapeDesc shape;
        shape.meshData = LevelBSPTriMesh[i];
        shape.materialIndex = GWorld->RBPhysScene->FindPhysMaterialIndex(GEngine->DefaultPhysMaterial);
        NxActorDesc desc;
        desc.shapes.PushBack(&shape);
        LevelBSPActor[i] = GWorld->RBPhysScene->GetNxScene(i)->createActor(desc);
        if (!LevelBSPActor[i])
            continue;
        LevelBSPActor[i]->userData = nullptr;
        if (i == PHYS_SCENE_Hardware)
            MapMeshPages(LevelBSPActor[i]);
    }
    SceneIndex = GWorld->RBPhysScene->SceneIndex;
}

// 82481268
void ULevel::TermLevelRBPhys(FRBPhysScene* scene)
{
    if (scene && scene->SceneIndex != SceneIndex)
        return;
    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        NxScene* const nxScene = FindNxScene(SceneIndex, i);
        if (!nxScene || !LevelBSPActor[i])
            continue;
        nxScene->releaseActor(*LevelBSPActor[i]);
        LevelBSPActor[i] = nullptr;
    }
}
