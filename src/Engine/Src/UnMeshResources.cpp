// what meshes make after loading: the parts the device draws from, and lists that are not in the file.
#include "EngineClasses.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <vector>
#if defined(__vita__)
#include "PortSimplify.h"
#endif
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
#if defined(__vita__)
// the gpu takes a few million triangles a second, and the disc's meshes have one level of detail made for a screen four times the
// size. each element that is large enough gets a thinned index list when its mesh is set up: edges are collapsed onto vertices the
// mesh has, within a distance of 1.5% of its radius, so that the vertex buffer stays as it is. the first load of a chapter
// takes longer for it, once. EDAY_THIN=0: none, EDAY_THIN_ERROR=percent
static std::unordered_map<const FStaticMeshElement*, FThinLevel> GThinLevels;
static struct {
    DWORD Meshes, Elements, Before, After, Micros;
} GThinTotals;

const FThinLevel* FindThinLevel(const FStaticMeshElement* element)
{
    const auto found = GThinLevels.find(element);
    return found == GThinLevels.end() ? nullptr : &found->second;
}

// what the thinning gave is kept on the card, a record for each element by what it is made of, so that a mesh is thinned once
// and not at every load: `ux0:data/emergenceday/thin.bin`
static std::unordered_map<QWORD, std::vector<WORD>> GThinKept;
static const char* const ThinPath = "ux0:data/emergenceday/thin.bin";
static void LoadThinKept()
{
    static UBOOL bLoaded;
    if (bLoaded)
        return;
    bLoaded = 1;
    FILE* const file = std::fopen(ThinPath, "rb");
    if (!file)
        return;
    for (;;) {
        QWORD key;
        DWORD count;
        if (std::fread(&key, 8, 1, file) != 1 || std::fread(&count, 4, 1, file) != 1 || count > 0x200000)
            break;
        std::vector<WORD> indices(count);
        if (count && std::fread(indices.data(), 2, count, file) != count)
            break;
        GThinKept[key].swap(indices);
    }
    std::fclose(file);
    std::fprintf(stderr, "thin levels: %u elements' lists read from the card\n", static_cast<unsigned>(GThinKept.size()));
}
static void KeepThin(QWORD key, const std::vector<WORD>& indices)
{
    GThinKept[key] = indices;
    if (FILE* const file = std::fopen(ThinPath, "ab")) {
        const DWORD count = static_cast<DWORD>(indices.size());
        std::fwrite(&key, 8, 1, file);
        std::fwrite(&count, 4, 1, file);
        if (count)
            std::fwrite(indices.data(), 2, count, file);
        std::fclose(file);
    }
}

static void MakeThinLevels(FStaticMeshRenderData& model, const UStaticMesh* owner)
{
    static const FLOAT percent = std::getenv("EDAY_THIN_ERROR") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_THIN_ERROR"))) : 1.5f;
    static const UBOOL bOff = std::getenv("EDAY_THIN") && std::atoi(std::getenv("EDAY_THIN")) == 0;
    constexpr INT LeastTriangles = 96, MostVertices = 16000;
    FStaticMeshVertexArray& vertices = model.VertexBuffer.Vertices;
    const FLOAT radius = owner->Bounds.SphereRadius;
    if (bOff || !vertices.Num() || !(radius > 0.f) || model.VertexBuffer.NumTexCoords < 1)
        return;
    LoadThinKept();
    const auto start = std::chrono::steady_clock::now();
    UBOOL bAny = 0;
    for (INT e = 0; e < model.Elements.Num(); e++) {
        const FStaticMeshElement& element = model.Elements(e);
        const INT first = element.MinVertexIndex, count = element.MaxVertexIndex - element.MinVertexIndex + 1;
        if (element.NumTriangles < LeastTriangles || count < 3 || count > MostVertices || first < 0 || element.MaxVertexIndex >= vertices.Num()
            || element.FirstIndex < 0 || element.FirstIndex + element.NumTriangles * 3 > model.IndexBuffer.Indices.Num() || GThinLevels.count(&element))
            continue;
        // the element's own vertices, counted from its first. the texture coordinates weigh as much as a move across the mesh
        std::vector<FLOAT> places(static_cast<size_t>(count) * 3), others(static_cast<size_t>(count) * 2);
        for (INT i = 0; i < count; i++) {
            const FStaticMeshVertex& vertex = vertices(first + i);
            places[i * 3] = vertex.Position.X;
            places[i * 3 + 1] = vertex.Position.Y;
            places[i * 3 + 2] = vertex.Position.Z;
            others[i * 2] = vertex.UVs[0].X * radius;
            others[i * 2 + 1] = vertex.UVs[0].Y * radius;
        }
        std::vector<uint32_t> indices(static_cast<size_t>(element.NumTriangles) * 3);
        UBOOL bInside = 1;
        for (size_t i = 0; i < indices.size(); i++) {
            const INT index = model.IndexBuffer.Indices(element.FirstIndex + static_cast<INT>(i)) - first;
            bInside = bInside && index >= 0 && index < count;
            indices[i] = static_cast<uint32_t>(index);
        }
        if (!bInside)
            continue;
        // (by its triangles, its first and last place and the bound: the same element in any level's file)
        QWORD key = 0xcbf29ce484222325ull;
        const auto mix = [&key](const void* data, size_t bytes) {
            for (size_t i = 0; i < bytes; i++)
                key = (key ^ static_cast<const BYTE*>(data)[i]) * 0x100000001b3ull;
        };
        mix(&model.IndexBuffer.Indices(element.FirstIndex), indices.size() * sizeof(WORD));
        mix(places.data(), 12);
        mix(&places[places.size() - 3], 12);
        mix(&percent, sizeof(percent));
        if (const auto kept = GThinKept.find(key); kept != GThinKept.end()) {
            GThinTotals.Elements++;
            GThinTotals.Before += element.NumTriangles;
            GThinTotals.After += kept->second.empty() ? element.NumTriangles : static_cast<DWORD>(kept->second.size() / 3);
            if (kept->second.empty())
                continue;
            const INT firstIndex = model.IndexBuffer.Indices.Num();
            for (const WORD index : kept->second)
                model.IndexBuffer.Indices.AddItem(index);
            GThinLevels[&element] = {firstIndex, static_cast<INT>(kept->second.size() / 3)};
            bAny = 1;
            continue;
        }
        port::SimplifyMesh mesh;
        mesh.Positions = places.data();
        mesh.Attributes = others.data();
        mesh.AttributeCount = 2;
        mesh.AttributeStride = 8;
        mesh.VertexCount = static_cast<uint32_t>(count);
        mesh.Indices = indices.data();
        mesh.IndexCount = static_cast<uint32_t>(indices.size());
        const std::vector<uint32_t> thin = port::SimplifyWithin(mesh, radius * percent * 0.01f);
        GThinTotals.Elements++;
        GThinTotals.Before += element.NumTriangles;
        // (worth a second draw list entry only when a quarter of it went)
        if (thin.size() < 3 || thin.size() * 4 > indices.size() * 3) {
            GThinTotals.After += element.NumTriangles;
            KeepThin(key, {});
            continue;
        }
        const INT firstIndex = model.IndexBuffer.Indices.Num();
        std::vector<WORD> list;
        for (const uint32_t index : thin)
            list.push_back(static_cast<WORD>(index + static_cast<uint32_t>(first)));
        for (const WORD index : list)
            model.IndexBuffer.Indices.AddItem(index);
        KeepThin(key, list);
        GThinLevels[&element] = {firstIndex, static_cast<INT>(thin.size() / 3)};
        GThinTotals.After += static_cast<DWORD>(thin.size() / 3);
        bAny = 1;
    }
    GThinTotals.Micros += static_cast<DWORD>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
    GThinTotals.Meshes++;
    if (bAny && GThinTotals.Meshes % 50 == 0)
        std::fprintf(stderr, "thin levels so far: %u meshes, %u elements tried, %u triangles to %u, %u ms\n", static_cast<unsigned>(GThinTotals.Meshes),
                     static_cast<unsigned>(GThinTotals.Elements), static_cast<unsigned>(GThinTotals.Before), static_cast<unsigned>(GThinTotals.After),
                     static_cast<unsigned>(GThinTotals.Micros / 1000));
}
#else
const FThinLevel* FindThinLevel(const FStaticMeshElement*) { return nullptr; }
#endif

void FStaticMeshRenderData::InitResources(const UStaticMesh* owner)
{
#if defined(__vita__)
    MakeThinLevels(*this, owner);
#endif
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
#if defined(__vita__)
    // dev switch: bones applied on the cpu, the mesh drawn with the short vertex programs of static meshes. off until the log says how
    // much of a frame's indices is skinned, and until the pack holds those programs for the characters' materials
    static const UBOOL bOnCpu = std::getenv("EDAY_CPU_SKIN") != nullptr;
    if (bOnCpu)
        return 1;
#endif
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
