// what meshes make after loading: the parts the device draws from, and lists that are not in the file.
#include "EngineClasses.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnLinker.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnSkeletalMesh.h"
#include "UnStaticMesh.h"
#include "UnTerrain.h"
#include "UnWorld.h"
#include <cmath>

static FVertexStreamComponent Component(const FVertexBuffer& buffer, INT offset, INT stride, EVertexElementType type)
{
    FVertexStreamComponent component;
    component.VertexBuffer = &buffer;
    component.Offset = static_cast<BYTE>(offset);
    component.Stride = static_cast<BYTE>(stride);
    component.Type = static_cast<BYTE>(type);
    return component;
}

void UStaticMesh::PostLoad()
{
    Super::PostLoad();
    if (!HasAnyFlags(RF_ClassDefaultObject))
        for (INT i = 0; i < LODModels.Num(); i++)
            LODModels(i).InitResources(this);
}
void FStaticMeshRenderData::InitResources(const UStaticMesh* owner)
{
    BeginInitResource(&IndexBuffer);
    if (WireframeIndexBuffer.Indices.Num())
        BeginInitResource(&WireframeIndexBuffer);
    BeginInitResource(&VertexBuffer);

    const INT stride = VertexBuffer.Stride;
    FLocalVertexFactory::FDataType data;
    data.Position = Component(VertexBuffer, 0, stride, VET_Float3);
    for (INT i = 0; i < 3; i++)
        data.TangentBasis[i] = Component(VertexBuffer, 0x10 + i * 4, stride, VET_PackedNormal);
    const auto texCoord = [&](INT i) { return Component(VertexBuffer, 0x1c + i * 8, stride, VET_Float2); };
    for (INT i = 0; i < VertexBuffer.NumTexCoords; i++)
        data.TextureCoordinates[data.NumTextureCoordinates++] = texCoord(i);
    if (owner->LightMapCoordinateIndex >= 0 && owner->LightMapCoordinateIndex < VertexBuffer.NumTexCoords)
        data.LightMapCoordinate = texCoord(owner->LightMapCoordinateIndex);
    SetVertexFactoryData(&VertexFactory, data);
    BeginInitResource(&VertexFactory);

    if (NeedsShadowVolumes()) {
        FLocalShadowVertexFactory::FDataType shadow;
        shadow.Position = Component(VertexBuffer, 0, stride, VET_Float3);
        shadow.ShadowExtrusion = Component(VertexBuffer, 0xc, stride, VET_Float1);
        SetVertexFactoryData(&ShadowVertexFactory, shadow);
        BeginInitResource(&ShadowVertexFactory);
    }
}

void USkeletalMesh::PostLoad()
{
    Super::PostLoad();
    TIndirectArray<FStaticLODModel>& models = reinterpret_cast<TIndirectArray<FStaticLODModel>&>(LODModels);
    if (LODInfo.Num() != models.Num()) {
        LODInfo.Empty();
        LODInfo.AddZeroed(models.Num());
        for (INT i = 0; i < LODInfo.Num(); i++)
            LODInfo(i).LODHysteresis = 0.02f;
    }
    if (Linker && GetLinkerVersion() < 0xce) {
        // the other levels of such old files have no list of the bones they need
        if (LODInfo.Num() > 1) {
            LODInfo.Remove(1, LODInfo.Num() - 1);
            models.Remove(1, models.Num() - 1);
        }
        TArray<BYTE>& bones = models(0).RequiredBones;
        bones.AddZeroed(RefSkeleton.Num());
        for (INT i = 0; i < bones.Num(); i++)
            bones(i) = static_cast<BYTE>(i);
    }
    InitResources();
    CalculateInvRefMatrices();
    if (IsCPUSkinned())
        for (INT i = 0; i < models.Num(); i++)
            models(i).VertexBufferGPUSkin.bUsedByCPU = 1;

    TMap<FName, INT>& indices = reinterpret_cast<TMap<FName, INT>&>(NameIndexMap);
    if (!indices.Num()) {
        indices.Empty();
        const TArray<FMeshBone>& skeleton = ::RefSkeleton(this);
        for (INT i = 0; i < skeleton.Num(); i++)
            if (skeleton(i).Name != NAME_None)
                indices.Set(skeleton(i).Name, i);
    }
}
void USkeletalMesh::InitResources()
{
    TIndirectArray<FStaticLODModel>& models = reinterpret_cast<TIndirectArray<FStaticLODModel>&>(LODModels);
    for (INT i = 0; i < models.Num(); i++) {
        BeginInitResource(&models(i).IndexBuffer);
        if (!IsCPUSkinned())
            BeginInitResource(&models(i).VertexBufferGPUSkin);
    }
}
// the device has room for 75 bones in a draw call
UBOOL USkeletalMesh::IsCPUSkinned() const
{
    if (bForceCPUSkinning)
        return 1;
    const auto& models = reinterpret_cast<const TIndirectArray<FStaticLODModel>&>(LODModels);
    if (models.Num())
        for (INT i = 0; i < models(0).Chunks.Num(); i++)
            if (models(0).Chunks(i).BoneMap.Num() > 75)
                return 1;
    return 0;
}
void USkeletalMesh::CalculateInvRefMatrices()
{
    const TArray<FMeshBone>& skeleton = ::RefSkeleton(this);
    if (RefBasesInvMatrix.Num() == skeleton.Num())
        return;
    RefBasesInvMatrix.Empty(skeleton.Num());
    TArray<FMatrix> bases;
    for (INT i = 0; i < skeleton.Num(); i++) {
        FMatrix base = MakeQuatMatrix(skeleton(i).BonePos.Orientation, skeleton(i).BonePos.Position);
        if (i > 0)
            base = base * bases(skeleton(i).ParentIndex);
        bases.AddItem(base);
        RefBasesInvMatrix.AddItem(MatrixInverse(base));
    }
}

void UModel::PostLoad()
{
    Super::PostLoad();
    constexpr QWORD loadFlags = 3ull << 52;
    if ((Outer->ObjectFlags & loadFlags) == loadFlags) {
        ObjectFlags |= loadFlags;
        Polys->ObjectFlags |= loadFlags;
    }
    if (!HasAnyFlags(RF_ClassDefaultObject)) {
        InitResources();
        if (!Edges.Num())
            BuildShadowData();
    }
}
void UModel::InitResources()
{
    WaitForFence(ReleaseResourcesFence);
    BeginInitResource(&VertexBuffer);

    constexpr INT stride = 0x28;
    FLocalVertexFactory::FDataType data;
    data.Position = Component(VertexBuffer, 0, stride, VET_Float3);
    for (INT i = 0; i < 3; i++)
        data.TangentBasis[i] = Component(VertexBuffer, 0xc + i * 4, stride, VET_PackedNormal);
    data.TextureCoordinates[data.NumTextureCoordinates++] = Component(VertexBuffer, 0x18, stride, VET_Float2);
    data.LightMapCoordinate = Component(VertexBuffer, 0x20, stride, VET_Float2);
    SetVertexFactoryData(&VertexFactory, data);
    BeginInitResource(&VertexFactory);
    if (NeedsShadowVolumes())
        BeginInitResource(&ShadowVertexBuffer);
}
// the edges of the nodes that throw a shadow, each with the nodes at its two sides
void UModel::BuildShadowData()
{
    if (!NeedsShadowVolumes())
        return;
    Edges.Empty();
    TMap<INT, INT> edgesFrom; // by the first point
    for (INT n = 0; n < Nodes.Num(); n++) {
        const FBspNode& node = Nodes(n);
        if (Surfs(node.iSurf).PolyFlags & 0x100)
            continue;
        for (INT v = 0; v < node.NumVertices; v++) {
            const INT from = Verts(node.iVertPool + v).pVertex;
            const INT to = Verts(node.iVertPool + (v + 1) % node.NumVertices).pVertex;
            // the neighbour runs along the same edge the other way
            TArray<INT> candidates;
            edgesFrom.MultiFind(to, candidates);
            INT i = 0;
            while (i < candidates.Num() && !(Edges(candidates(i)).Vertices[1] == from && Edges(candidates(i)).Faces[1] == -1))
                i++;
            if (i < candidates.Num()) {
                Edges(candidates(i)).Faces[1] = n;
                continue;
            }
            edgesFrom.AddPair(from, Edges.AddItem(FMeshEdge{ { from, to }, { n, -1 } }));
        }
    }
}

// lines drawn for debugging that were saved with an actor
void ULevel::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < Actors.Num(); i++) {
        if (!Actors(i))
            continue;
        TArray<UActorComponent*>& components = Actors(i)->Components;
        for (INT k = 0; k < components.Num(); k++)
            if (Cast<ULineBatchComponent>(components(k)))
                components.Remove(k--);
    }
}
