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

// weights of the four points around a place on a curve, and their slopes. (82c0d070, 824c4f68)
static constexpr INT MaxTessellation = 16;
struct FPatchWeights {
    FLOAT Value[MaxTessellation + 1][4]; // 0x000
    FLOAT Slope[MaxTessellation + 1][4]; // 0x110

    FPatchWeights()
    {
        for (INT i = 0; i <= MaxTessellation; i++) {
            const FLOAT t = static_cast<FLOAT>(i) / MaxTessellation, t2 = t * t, t3 = t2 * t;
            const FLOAT leave = t3 - t2 * 2.f + t;
            const FLOAT arrive = t3 - t2;
            Value[i][0] = leave * -0.5f;
            Value[i][1] = t3 * 2.f - t2 * 3.f + 1.f - arrive * 0.5f;
            Value[i][2] = (3.f - t * 2.f) * t * t + leave * 0.5f;
            Value[i][3] = arrive * 0.5f;
            Slope[i][0] = (t * 4.f - 1.f - t2 * 3.f) * 0.5f;
            Slope[i][1] = (t * 2.f - t2 * 3.f) * 0.5f + (t * 6.f - 6.f) * t;
            Slope[i][2] = (1.f - t * 4.f + t2 * 3.f) * 0.5f - (t2 * 6.f - t * 6.f);
            Slope[i][3] = (t * 3.f - 2.f) * t * 0.5f;
        }
    }
};
static const FPatchWeights PatchWeights;

// the heights of a patch and of the points around it, first by x
struct FTerrainPatch {
    FLOAT Heights[4][4];

    // 824c50b0
    FLOAT Interpolate(INT x, INT y) const
    {
        const FLOAT* const wx = PatchWeights.Value[x];
        const FLOAT* const wy = PatchWeights.Value[y];
        const auto row = [&](INT k) { return wx[0] * Heights[0][k] + wx[1] * Heights[1][k] + wx[2] * Heights[2][k] + wx[3] * Heights[3][k]; };
        return row(0) * wy[0] + row(1) * wy[1] + row(2) * wy[2] + row(3) * wy[3];
    }
};
// 824bf2e8
static FTerrainPatch GetPatch(const ATerrain* terrain, INT x, INT y)
{
    const auto clamp = [](INT value, INT maximum) { return value < 0 ? 0 : value < maximum ? value : maximum; };
    FTerrainPatch patch;
    for (INT i = 0; i < 4; i++)
        for (INT k = 0; k < 4; k++)
            patch.Heights[i][k] = terrain->Heights(
                clamp(y - 1 + k, terrain->NumVerticesY - 1) * terrain->NumVerticesX + clamp(x - 1 + i, terrain->NumVerticesX - 1));
    return patch;
}
// 824bf7f8
static FLOAT GetCachedDisplacement(const ATerrain* terrain, INT x, INT y, INT subX, INT subY)
{
    const INT level = terrain->MaxTesselationLevel;
    const INT index = (terrain->NumPatchesX * level + 1) * (level * y + subY) + level * x + subX;
    if (index >= terrain->CachedDisplacements.Num())
        return 0.f;
    return (terrain->CachedDisplacements(index) - 127) * terrain->MaxCollisionDisplacement * 0.007874016f;
}
// 824bf4d8: a point of a patch, moved along its normal
static FVector GetCollisionVertex(const ATerrain* terrain, const FTerrainPatch& patch, INT x, INT y, INT subX, INT subY, INT level)
{
    constexpr FLOAT zScale = 1.f / 128.f;
    const auto& h = patch.Heights;
    const FLOAT fx = static_cast<FLOAT>(subX) / MaxTessellation, fy = static_cast<FLOAT>(subY) / MaxTessellation;
    const auto blend = [&](FLOAT a, FLOAT b, FLOAT c, FLOAT d) {
        const FLOAT low = (b - a) * fx + a;
        return (((d - c) * fx + c) - low) * fy + low;
    };
    const FLOAT slopeX = blend(h[2][1] - h[0][1], h[3][1] - h[1][1], h[2][2] - h[0][2], h[3][2] - h[1][2]) * zScale;
    const FLOAT slopeY = blend(h[1][2] - h[1][0], h[2][2] - h[2][0], h[1][3] - h[1][1], h[2][3] - h[2][1]) * zScale;
    const FLOAT scale = 1.f / std::sqrt(slopeX * slopeX + slopeY * slopeY + 1.f) * GetCachedDisplacement(terrain, x, y, subX, subY);
    const FLOAT height = patch.Interpolate(subX * MaxTessellation / level, subY * MaxTessellation / level);
    return MakeVector(static_cast<FLOAT>(subX) / level + x - slopeX * scale, static_cast<FLOAT>(subY) / level + y - slopeY * scale,
        (height - 32768.f) * zScale + scale);
}

void UTerrainComponent::PostLoad()
{
    Super::PostLoad();
    if (!SectionSizeX || !SectionSizeY)
        SectionSizeX = SectionSizeY = 16;
    if (PatchBounds.Num() != SectionSizeX * SectionSizeY)
        BuildPatchBounds();
}
// for each patch its lowest and highest point, and how far a point lies outside of its square
void UTerrainComponent::BuildPatchBounds()
{
    const ATerrain* const terrain = static_cast<ATerrain*>(Outer);
    const INT level = terrain->MaxTesselationLevel;
    PatchBounds.Empty(SectionSizeX * SectionSizeY);
    for (INT row = 0; row < SectionSizeY; row++)
        for (INT column = 0; column < SectionSizeX; column++) {
            const INT x = SectionBaseX + column, y = SectionBaseY + row;
            const FTerrainPatch patch = GetPatch(terrain, x, y);
            FLOAT low = 256.f, high = -256.f, outside = 0.f;
            for (INT subY = 0; subY <= level; subY++)
                for (INT subX = 0; subX <= level; subX++) {
                    const FVector v = GetCollisionVertex(terrain, patch, x, y, subX, subY, level);
                    const auto maximum = [](FLOAT a, FLOAT b) { return a - b >= 0.f ? a : b; };
                    low = low - v.Z >= 0.f ? v.Z : low;
                    high = maximum(high, v.Z);
                    const FLOAT outX = maximum(v.X - x - 1.f, x - v.X), outY = maximum(v.Y - y - 1.f, y - v.Y);
                    outside = maximum(outside, maximum(outY, outX));
                }
            PatchBounds.AddItem(MakeVector(low, high, outside));
        }
}
