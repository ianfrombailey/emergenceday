// what is hidden behind other things: each box is drawn against the depth and its pixels are counted.
#include "UnScenePrivate.h"
#include "UnShaderGlobal.h"
#include "UnTerrainRender.h"

#include <algorithm>
#include <cmath>

#if defined(__vita__)
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <unordered_map>
#include <vector>

#include "PortCensus.h"
#include "PortOcclusion.h"
#include "UnMaterial.h"
#endif

INT GUseLastFrameOcclusion;
FOcclusionQueryPool GOcclusionQueryPool;
FOcclusionQueryPool GOcclusionQueryPool2;
static INT GVisibleTestInterval = 4;                  // 82bbecc8, primitives that were seen are tested once in so many frames
static FLOAT GOcclusionBoundsScale = 1.1f;            // 82bc64b0
constexpr FLOAT NearClippingPlane = 10.f;             // 82bb8440

// 82083ed0, bit 2 of a corner is x, bit 1 is y and bit 0 is z
static const WORD BoxIndices[36] = {0, 2, 3, 0, 3, 1, 4, 5, 7, 4, 7, 6, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3, 0, 4, 6, 0, 6, 2, 1, 3, 7, 1, 7, 5};

// 824916c8
FRHIResource* FOcclusionQueryPool::Allocate()
{
    if (NumUsed >= Queries.Num())
        Queries.AddItem(RHICreateOcclusionQuery());
    return Queries(NumUsed++).Reference;
}

// 82491578
void FOcclusionQueryVertexShader::SetParameters(FCommandContextRHI* context, const FSceneView& view)
{
    SetVertexShaderValue(context, this, ViewProjectionMatrix, &view.ViewProjectionMatrix.XPlane.X, 4);
}

// boxes that are counted together with one query
class FOcclusionQueryBatcher {
public:
    // 82491808
    FOcclusionQueryBatcher(FCommandContextRHI* context, INT maxBoxes) : Context(context), MaxBoxes(maxBoxes)
    {
        Vertices.AddZeroed(maxBoxes * 8);
        Indices.AddZeroed(maxBoxes * 36);
        for (INT box = 0; box < maxBoxes; box++)
            for (INT i = 0; i < 36; i++)
                Indices(box * 36 + i) = static_cast<WORD>(BoxIndices[i] + box * 8);
    }
    ~FOcclusionQueryBatcher() { Flush(); }

    // gives the query that counts the box. 82491a20
    FRHIResource* AddBox(const FBoxSphereBounds& bounds)
    {
        if (!Query)
            Query = GOcclusionQueryPool.Allocate();
        FRHIResource* const query = Query;
        for (INT i = 0; i < 8; i++) {
            FVector& corner = Vertices(NumBoxes * 8 + i);
            corner.X = i & 4 ? bounds.Origin.X + bounds.BoxExtent.X : bounds.Origin.X - bounds.BoxExtent.X;
            corner.Y = i & 2 ? bounds.Origin.Y + bounds.BoxExtent.Y : bounds.Origin.Y - bounds.BoxExtent.Y;
            corner.Z = i & 1 ? bounds.Origin.Z + bounds.BoxExtent.Z : bounds.Origin.Z - bounds.BoxExtent.Z;
        }
        if (++NumBoxes >= MaxBoxes)
            Flush();
        return query;
    }

    // 82491958
    void Flush()
    {
        if (!NumBoxes)
            return;
        RHIBeginOcclusionQuery(Context, Query);
        RHIDrawIndexedPrimitiveUP(Context, PT_TriangleList, 0, NumBoxes * 8, NumBoxes * 12, &Indices(0), sizeof(WORD), &Vertices(0), sizeof(FVector));
        RHIEndOcclusionQuery(Context, Query);
        Query = nullptr;
        NumBoxes = 0;
    }

private:
    FRHIResource* Query = nullptr; // 0x00
    INT NumBoxes = 0;              // 0x08
    FCommandContextRHI* Context;   // 0x18
    INT MaxBoxes;                  // 0x0c
    TArray<FVector> Vertices;      // 0x10
    TArray<WORD> Indices;          // 0x14
};

// 82491780: a bit larger, so that a flat box is not lost in its own surface
static FBoxSphereBounds ExpandBounds(const FBoxSphereBounds& bounds)
{
    FBoxSphereBounds result = bounds;
    result.BoxExtent = {(bounds.BoxExtent.X + 1.f) * GOcclusionBoundsScale, (bounds.BoxExtent.Y + 1.f) * GOcclusionBoundsScale,
                        (bounds.BoxExtent.Z + 1.f) * GOcclusionBoundsScale};
    result.SphereRadius = (bounds.SphereRadius + 1.f) * GOcclusionBoundsScale;
    return result;
}

// a box that the near plane cuts shows only its inside, and one that is very large is never hidden
static UBOOL CanTestBounds(const FViewInfo& view, const FBoxSphereBounds& bounds)
{
    if (!view.bHasNearClippingPlane)
        return !(bounds.SphereRadius >= 262144.f);
    const FPlane& plane = view.NearClippingPlane;
    const FLOAT pushOut = std::fabs(bounds.BoxExtent.X * plane.X) + std::fabs(bounds.BoxExtent.Y * plane.Y) + std::fabs(bounds.BoxExtent.Z * plane.Z);
    const FLOAT distance = plane.X * bounds.Origin.X + plane.Y * bounds.Origin.Y + plane.Z * bounds.Origin.Z - plane.W;
    return !(distance >= -pushOut);
}

// the box of a shadow in the world
static void GetShadowBox(const FMatrix& m, FVector (&corners)[8])
{
    for (INT i = 0; i < 8; i++) {
        const FLOAT x = i & 4 ? -1.f : 1.f, y = i & 2 ? -1.f : 1.f, z = i & 1 ? 1.f : 0.f;
        const FLOAT inverseW = 1.f / (x * m.XPlane.W + y * m.YPlane.W + z * m.ZPlane.W + m.WPlane.W);
        const FVector corner = TransformPoint(m, {x, y, z});
        corners[i] = {corner.X * inverseW, corner.Y * inverseW, corner.Z * inverseW};
    }
}

// 82491dd8
void FSceneRenderer::BeginOcclusionTests(FViewInfo& view)
{
    auto* const vertexShader =
        static_cast<FOcclusionQueryVertexShader*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&FOcclusionQueryVertexShader::StaticType).Reference); // 82c0cdc0
    if (!view.State)
        return;
    auto* const state = static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State));

    RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
    RHISetColorWriteEnable(Context, 0);
    RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI());
    RHISetOpaqueBlendState(Context);
    vertexShader->SetParameters(Context, view);
    static FBoundShaderStateRHIRef boundState; // 82c0ce60
    SetGlobalBoundShaderState(Context, boundState, GetPositionVertexDeclaration(), vertexShader->GetVertexShader(), nullptr);

    if (!GUseLastFrameOcclusion) {
        view.ShadowQueries.Empty(ProjectedShadows.Num());
        view.ShadowQueries.AddZeroed(ProjectedShadows.Num());
    } else
        state->OcclusionQueries->Shadows.Empty();
    for (INT i = 0; i < ProjectedShadows.Num(); i++) {
        const FProjectedShadowInfo& shadow = *ProjectedShadows(i);
        // seen from the inside nothing would be left of the box
        if (IntersectSphere(shadow.ReceiverFrustum, view.ViewOrigin, std::sqrt(3.f) * NearClippingPlane))
            continue;
        FRHIResource* const query = GOcclusionQueryPool.Allocate();
        FVector corners[8];
        GetShadowBox(shadow.InvReceiverMatrix, corners);
        RHIBeginOcclusionQuery(Context, query);
        RHIDrawIndexedPrimitiveUP(Context, PT_TriangleList, 0, 8, 12, BoxIndices, sizeof(WORD), corners, sizeof(FVector));
        if (!GUseLastFrameOcclusion)
            view.ShadowQueries(i) = query;
        else
            state->OcclusionQueries->Shadows.Set(
                {shadow.SubjectSceneInfo->Component, shadow.LightSceneInfo->LightComponent, static_cast<UBOOL>(shadow.bPreShadow)}, query);
        RHIEndOcclusionQuery(Context, query);
    }

    if (!GUseLastFrameOcclusion) {
        view.PrimitiveQueries.Empty(Scene->Primitives.Num());
        view.PrimitiveQueries.AddZeroed(Scene->Primitives.Num());
    } else
        state->OcclusionQueries->Primitives.Empty();
    DWORD testNumber = static_cast<DWORD>(appRand()) % GVisibleTestInterval;
    {
        // what was hidden is likely to stay so, those share a query
        FOcclusionQueryBatcher hiddenBoxes(Context, 8);
        FOcclusionQueryBatcher singleBoxes(Context, 1);
        for (FSetBitIterator it(GUseLastFrameOcclusion ? view.PrimitiveFrustumMap : view.PrimitiveVisibilityMap); it; ++it) {
            const FPrimitiveSceneInfo* const primitive = Scene->Primitives(*it);
            if (!primitive)
                continue;
            const UBOOL bWasVisible = !state->IsOccluded(primitive->Component);
            if (bWasVisible && primitive->bAllowApproximateOcclusion) {
                const DWORD number = testNumber;
                testNumber = (testNumber + 1) % GVisibleTestInterval;
                if (number)
                    continue;
            }
            const FBoxSphereBounds bounds = ExpandBounds(primitive->Bounds);
            if (!CanTestBounds(view, bounds))
                continue;
            FOcclusionQueryBatcher& batcher = !bWasVisible && primitive->bAllowApproximateOcclusion ? hiddenBoxes : singleBoxes;
            FRHIResource* const query = batcher.AddBox(bounds);
            if (!GUseLastFrameOcclusion)
                view.PrimitiveQueries(*it) = query;
            else
                state->OcclusionQueries->Primitives.Set(primitive->Component, query);
        }
        RHISetColorWriteEnable(Context, 1);
    }
}

// in 82492610: takes a hidden primitive out of everything the view would draw
void FSceneRenderer::HidePrimitive(FViewInfo& view, INT primitiveId, UBOOL bSkipFirstLightType)
{
    const FPrimitiveSceneInfo* primitive = Scene->Primitives(primitiveId);
    const FPrimitiveViewRelevance& relevance = view.PrimitiveViewRelevanceMap(primitiveId);
    if (relevance.bStaticRelevance) {
        for (INT i = 0; i < primitive->StaticMeshes.Num(); i++) {
            const INT meshId = primitive->StaticMeshes(i)->Id;
            if (view.StaticMeshVisibilityMap.IsSet(meshId)) {
                view.StaticMeshVisibilityMap.Clear(meshId);
                view.NumVisibleStaticMeshes--;
            }
        }
    }
    if (relevance.bDynamicRelevance)
        view.NumVisibleDynamicPrimitives--;

    for (const FLightPrimitiveInteraction* interaction = primitive->LightList; interaction; interaction = interaction->NextLight) {
        if (interaction->bLightMapped || (bSkipFirstLightType && !interaction->Light->LightType))
            continue;
        for (DWORD group = SDPG_UnrealEdBackground; group <= SDPG_UnrealEdForeground; group++)
            if (relevance.GetDPG(group))
                view.VisibleLightInfos(interaction->LightId).DPGInfo[group].NumVisiblePrimitives--;
    }
    static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State))->OccludedPrimitives.Set(primitive->Component, 1);
    view.PrimitiveVisibilityMap.Clear(primitiveId);
}

static void SetShadowVisible(FViewInfo& view, INT shadow, UBOOL bVisible)
{
    if (bVisible)
        view.ProjectedShadowVisibilityMap.Set(shadow);
    else
        view.ProjectedShadowVisibilityMap.Clear(shadow);
}
// 82492610: a view without a state has no queries
void FSceneRenderer::ReadOcclusionResults(FViewInfo& view)
{
    if (!view.State)
        return;
    auto* const state = static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State));
    state->OccludedPrimitives.Empty();

    if (!GUseLastFrameOcclusion) {
        for (INT i = 0; i < ProjectedShadows.Num(); i++)
            if (FRHIResource* query = view.ShadowQueries(i).Reference)
                SetShadowVisible(view, i, RHIGetOcclusionQueryResult(query) != 0);
        for (INT i = 0; i < Scene->Primitives.Num(); i++) {
            if (!Scene->Primitives(i))
                continue;
            FRHIResource* query = view.PrimitiveQueries(i).Reference;
            if (query && !RHIGetOcclusionQueryResult(query))
                HidePrimitive(view, i, 1);
        }
        return;
    }

    if (view.bIgnoreLastFrameOcclusion)
        return;
    const FViewOcclusionQueries& queries = *state->OcclusionQueries;
    for (INT i = 0; i < ProjectedShadows.Num(); i++) {
        const FProjectedShadowInfo& shadow = *ProjectedShadows(i);
        const FOcclusionQueryRHIRef* query =
            queries.Shadows.Find({shadow.SubjectSceneInfo->Component, shadow.LightSceneInfo->LightComponent, static_cast<UBOOL>(shadow.bPreShadow)});
        if (query)
            SetShadowVisible(view, i, RHIGetOcclusionQueryResult(query->Reference) != 0);
    }
    for (INT i = 0; i < Scene->Primitives.Num(); i++) {
        if (!Scene->Primitives(i) || !view.PrimitiveVisibilityMap.IsSet(i))
            continue;
        const FOcclusionQueryRHIRef* query = queries.Primitives.Find(Scene->Primitives(i)->Component);
        if (query && !RHIGetOcclusionQueryResult(query->Reference))
            HidePrimitive(view, i, 0);
    }
}

#if defined(__vita__)
// the meshes that are large in the view, those that cover most for their points and triangles first. one that was hidden in the last
// frame is left out: what hid it hides what is behind it too
static void AddOccluders(const FViewInfo& view, const FScene& scene)
{
    constexpr FLOAT LeastSize = 0.05f; // radius to distance
    constexpr DWORD MostTriangles = 4000, AllTriangles = 14000, AllPoints = 8 * 1024; // of one mesh, of a view
    struct FCandidate {
        FLOAT Rank;
        const FStaticMesh* Mesh;
    };
    const auto& state = *static_cast<const FSceneRenderViewState*>(view.State);
    static TArray<FCandidate> candidates;
    candidates.Empty(candidates.Num());
    for (FSetBitIterator it(view.StaticMeshVisibilityMap); it; ++it) {
        const FStaticMesh* const mesh = scene.StaticMeshes(*it);
        if (!mesh || !mesh->PrimitiveSceneInfo->bUseAsOccluder || mesh->DepthPriorityGroup != SDPG_World || mesh->Type != PT_TriangleList || mesh->UseDynamicData
            || mesh->bWireframe || !mesh->IndexBuffer || mesh->NumPrimitives > MostTriangles)
            continue;
        const FMaterial* const material = mesh->MaterialInstance->GetMaterial();
        if (material->IsMasked() || material->GetBlendMode() != BLEND_Opaque)
            continue;
        const FBoxSphereBounds& bounds = mesh->PrimitiveSceneInfo->Bounds;
        const FVector way = bounds.Origin - view.ViewOrigin;
        const FLOAT size = bounds.SphereRadius / std::max(std::sqrt(way.X * way.X + way.Y * way.Y + way.Z * way.Z), 1.f);
        if (size < LeastSize)
            continue;
        if (state.IsOccluded(mesh->PrimitiveSceneInfo->Component)) {
            CENSUS_ADD("render/occlusion", "occluders left out, hidden in the last frame", 1);
            continue;
        }
        const FLOAT reach = std::min(size, 1.f), cost = static_cast<FLOAT>(mesh->NumPrimitives + mesh->MaxVertexIndex - mesh->MinVertexIndex + 1);
        candidates.AddItem({reach * reach / cost, mesh});
    }
    if (candidates.Num() > 1)
        std::sort(&candidates(0), &candidates(0) + candidates.Num(), [](const FCandidate& a, const FCandidate& b) { return a.Rank > b.Rank; });
    DWORD left = AllTriangles, points = AllPoints;
    for (INT i = 0; i < candidates.Num() && left; i++) {
        const FStaticMesh& mesh = *candidates(i).Mesh;
        FOccluderTriangles from;
        const DWORD numPoints = mesh.MaxVertexIndex - mesh.MinVertexIndex + 1;
        if (mesh.NumPrimitives > left || numPoints > points || !mesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from)
            || mesh.MaxVertexIndex >= static_cast<DWORD>(from.NumVertices) || mesh.FirstIndex + mesh.NumPrimitives * 3 > static_cast<DWORD>(from.NumIndices))
            continue;
        const BYTE* const indices = static_cast<const BYTE*>(from.Indices) + mesh.FirstIndex * (from.b32Bit ? 4 : 2);
        const INT drops = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 0 : mesh.ReverseCulling ? -1 : 1;
        if (port::occlusion::Add({from.Vertices, static_cast<DWORD>(from.Stride), mesh.MinVertexIndex, mesh.MaxVertexIndex, indices, from.b32Bit != 0,
                                  mesh.NumPrimitives, &mesh.LocalToWorld.XPlane.X, drops, static_cast<DWORD>(from.BaseVertex)})) {
            left -= mesh.NumPrimitives;
            points -= numPoints;
        }
    }
}

static UBOOL IsHidden(const FVector (&corners)[8])
{
    static_assert(sizeof(FVector) == 12);
    return port::occlusion::Hidden(reinterpret_cast<const FLOAT(&)[8][3]>(corners));
}

// 0 when the view has no picture to test against
static UBOOL DrawOccluders(const FViewInfo& view, const FScene& scene)
{
    if (!view.State || !port::occlusion::On() || view.ViewOriginW <= 0.f || (view.Family->ShowFlags & SHOW_Wireframe))
        return 0;
    port::occlusion::Begin(&view.ViewProjectionMatrix.XPlane.X);
    AddOccluders(view, scene);
    return port::occlusion::Make();
}

void FSceneRenderer::HideOccludedShadows()
{
    CENSUS_SCOPE("render/occlusion", "shadows, whole");
    for (INT viewIndex = 0; viewIndex < Views.Num() && ProjectedShadows.Num(); viewIndex++) {
        FViewInfo& view = Views(viewIndex);
        // (the picture of a single view is still there)
        if (Views.Num() > 1)
            bHasOccluders = DrawOccluders(view, *Scene);
        if (!bHasOccluders)
            continue;
        for (INT i = 0; i < ProjectedShadows.Num(); i++) {
            const FProjectedShadowInfo& shadow = *ProjectedShadows(i);
            if (IntersectSphere(shadow.ReceiverFrustum, view.ViewOrigin, std::sqrt(3.f) * NearClippingPlane))
                continue;
            FVector corners[8];
            GetShadowBox(shadow.InvReceiverMatrix, corners);
            CENSUS_ADD("render/occlusion", "shadows tested", 1);
            if (IsHidden(corners)) {
                SetShadowVisible(view, i, 0);
                CENSUS_ADD("render/occlusion", "shadows hidden", 1);
            }
        }
    }
}


// ---- visibility baked from the path nodes ----
// the per frame test above has a few thousand points and triangles to hide things with. a place a player can stand is known
// ahead: the path network's nodes. from each node six pictures are drawn with all the occluders the pictures hold, one picture a
// frame, and the node keeps the static things seen in any of them. near a node whose pictures are done, a static thing that is
// far and that none of the nodes around the camera saw is not drawn. a thing is named by its box, which is all a static thing
// has for good. what came into the world after a node was done is unknown to it and stays shown until the node is done again.
// EDAY_NO_BAKED_VISIBILITY: off.
namespace {

constexpr FLOAT NodeReach = 500.f;  // the nodes this near to the camera speak for it
constexpr FLOAT KeepNear = 600.f;   // a thing this near is never hidden by them
constexpr FLOAT BakeReach = 4000.f; // nodes this near are worked on
constexpr FLOAT EyeHeight = 40.f;

struct FBakedNode {
    FVector Place;
    DWORD Epoch = 0;          // of the pictures in Seen, 0 without any
    std::vector<DWORD> Seen;  // sorted
    std::vector<DWORD> Building;
    DWORD BuildEpoch = 0;
    INT Face = 0;             // the next picture, 6 when done
    UBOOL bStale = 0;
    DWORD Stamp = 0;          // the hand over it was last part of
};
std::mutex GNodeLock;
std::vector<FVector> GNodePlaces; // from the game thread
DWORD GNodeSerial, GNodeMap;
std::unordered_map<QWORD, FBakedNode> GBakedNodes;
std::unordered_map<DWORD, DWORD> GKnownThings; // the epoch each was first tested in
DWORD GBakeEpoch = 1, GTakenSerial;
struct {
    DWORD Pictures, Hidden, Unknown, Frames, With, Micros, Hurried, Floors;
} GBakeCounts;

// what the nodes around the camera saw, kept while they stay the same
struct {
    std::vector<QWORD> Nodes;
    std::vector<DWORD> Seen;
    DWORD Epoch = 0; // the oldest of them
    UBOOL bValid = 0;
} GAround;

UBOOL BakesVisibility()
{
    static const UBOOL bOn = std::getenv("EDAY_NO_BAKED_VISIBILITY") == nullptr;
    return bOn && port::occlusion::On();
}
QWORD NodeKey(const FVector& place)
{
    const auto part = [](FLOAT value) { return static_cast<QWORD>(static_cast<INT>(std::floor(value / 16.f)) & 0x1fffff); };
    return part(place.X) | part(place.Y) << 21 | part(place.Z) << 42;
}
DWORD ThingKey(const FBoxSphereBounds& bounds)
{
    DWORD hash = 2166136261u;
    const FLOAT values[6] = {bounds.Origin.X, bounds.Origin.Y, bounds.Origin.Z, bounds.BoxExtent.X, bounds.BoxExtent.Y, bounds.BoxExtent.Z};
    for (const FLOAT value : values) {
        DWORD bits;
        std::memcpy(&bits, &value, sizeof(bits));
        hash = (hash ^ bits) * 16777619u;
        hash ^= hash >> 15;
    }
    return hash ? hash : 1;
}
FLOAT DistanceSquaredTo(const FVector& a, const FVector& b)
{
    const FLOAT x = a.X - b.X, y = a.Y - b.Y, z = a.Z - b.Z;
    return x * x + y * y + z * z;
}

// what the nodes saw is kept on the card, a file for each map, so that the pictures are drawn once and not in every session. the
// file is written by a thread of its own: the card can hold a write for a tenth of a second
DWORD GKeptMap, GKeptLoaded, GDoneSinceSave;
std::vector<DWORD> GSaveWords;
std::atomic<int> GSaving{0};
char GSavePath[64];
constexpr DWORD KeptMagic = 0x31534956; // "VIS1"

int SaveThread(SceSize, void*)
{
    if (FILE* const file = std::fopen(GSavePath, "wb")) {
        std::fwrite(GSaveWords.data(), 4, GSaveWords.size(), file);
        std::fclose(file);
    }
    GSaving.store(0);
    return sceKernelExitDeleteThread(0);
}
void SaveBaked(UBOOL bNow)
{
    if (!GKeptMap || !GDoneSinceSave || (!bNow && GDoneSinceSave < 16) || GSaving.exchange(1))
        return;
    std::vector<DWORD>& out = GSaveWords;
    out.clear();
    out.push_back(KeptMagic);
    out.push_back(GBakeEpoch);
    DWORD nodes = 0;
    out.push_back(0);
    for (const auto& entry : GBakedNodes) {
        const FBakedNode& node = entry.second;
        if (!node.Epoch)
            continue;
        out.push_back(static_cast<DWORD>(entry.first));
        out.push_back(static_cast<DWORD>(entry.first >> 32));
        out.push_back(node.Epoch);
        out.push_back(static_cast<DWORD>(node.Seen.size()));
        out.insert(out.end(), node.Seen.begin(), node.Seen.end());
        nodes++;
    }
    out[2] = nodes;
    out.push_back(static_cast<DWORD>(GKnownThings.size()));
    for (const auto& known : GKnownThings) {
        out.push_back(known.first);
        out.push_back(known.second);
    }
    std::snprintf(GSavePath, sizeof(GSavePath), "ux0:data/emergenceday/vis-%08x.bin", static_cast<unsigned>(GKeptMap));
    GDoneSinceSave = 0;
    const SceUID thread = sceKernelCreateThread("visibility save", SaveThread, 0x10000100, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0) {
        std::fprintf(stderr, "baked visibility: no thread to write the card with (0x%08x)\n", static_cast<unsigned>(thread));
        GSaving.store(0);
    } else {
        std::fprintf(stderr, "baked visibility: %u nodes' pictures go to the card\n", static_cast<unsigned>(nodes));
    }
}
void LoadBaked()
{
    if (!GKeptMap || GKeptLoaded == GKeptMap)
        return;
    GKeptLoaded = GKeptMap;
    char path[64];
    std::snprintf(path, sizeof(path), "ux0:data/emergenceday/vis-%08x.bin", static_cast<unsigned>(GKeptMap));
    FILE* const file = std::fopen(path, "rb");
    if (!file)
        return;
    std::vector<DWORD> words;
    DWORD part[1024];
    for (size_t got; (got = std::fread(part, 4, 1024, file)) > 0;)
        words.insert(words.end(), part, part + got);
    std::fclose(file);
    if (words.size() < 4 || words[0] != KeptMagic)
        return;
    size_t at = 3;
    DWORD taken = 0;
    for (DWORD i = 0; i < words[2] && at + 4 <= words.size(); i++) {
        const QWORD key = words[at] | static_cast<QWORD>(words[at + 1]) << 32;
        const DWORD epoch = words[at + 2], count = words[at + 3];
        at += 4;
        if (count > words.size() - at)
            return;
        FBakedNode& node = GBakedNodes[key];
        if (!node.Epoch) {
            node.Seen.assign(words.begin() + static_cast<std::ptrdiff_t>(at), words.begin() + static_cast<std::ptrdiff_t>(at + count));
            node.Epoch = epoch;
            node.Face = 6;
            // (its place is told by its key until the game hands the node over)
            if (!node.Stamp)
                node.Place = {1e30f, 1e30f, 1e30f};
            taken++;
        }
        at += count;
    }
    if (at < words.size()) {
        const DWORD count = words[at++];
        for (DWORD i = 0; i < count && at + 2 <= words.size(); i++, at += 2)
            if (!GKnownThings.count(words[at]))
                GKnownThings[words[at]] = words[at + 1];
    }
    GBakeEpoch = std::max(GBakeEpoch, words[1]);
    GAround.bValid = 0;
    std::fprintf(stderr, "baked visibility: %u nodes' pictures read from the card for this map (%u things known)\n", static_cast<unsigned>(taken),
                 static_cast<unsigned>(GKnownThings.size()));
}

// the nodes the game thread handed over become records
void TakeNodes()
{
    std::vector<FVector> places;
    DWORD map;
    {
        const std::lock_guard<std::mutex> lock(GNodeLock);
        if (GNodeSerial == GTakenSerial)
            return;
        GTakenSerial = GNodeSerial;
        places = GNodePlaces;
        map = GNodeMap;
    }
    if (map != GKeptMap) {
        // another map: what was learnt of the last one goes to the card, nothing of it is of use here
        SaveBaked(true);
        GBakedNodes.clear();
        GKnownThings.clear();
        GAround.bValid = 0;
        GKeptMap = map;
        GKeptLoaded = 0;
    }
    for (const FVector& place : places) {
        FBakedNode& node = GBakedNodes[NodeKey(place)];
        node.Place = place;
        node.Stamp = GTakenSerial;
    }
    // (a node of a part of the level that is not loaded now stays with what it saw: its part comes back)
    LoadBaked();
}

// one picture: the view from a node along a face of a cube, a quarter turn wide
void MakeFaceView(const FVector& eye, INT face, FLOAT (&view)[4][4])
{
    static const FLOAT axes[6][3][3] = {
        // forward, right, up: right x up = forward, as the game's views
        {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}},  {{-1, 0, 0}, {0, -1, 0}, {0, 0, 1}}, {{0, 1, 0}, {-1, 0, 0}, {0, 0, 1}},
        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}}, {{0, 0, 1}, {0, 1, 0}, {-1, 0, 0}},  {{0, 0, -1}, {0, 1, 0}, {1, 0, 0}},
    };
    const FLOAT* const f = axes[face][0];
    const FLOAT* const r = axes[face][1];
    const FLOAT* const u = axes[face][2];
    const FLOAT place[3] = {eye.X, eye.Y, eye.Z};
    FLOAT alongF = 0.f, alongR = 0.f, alongU = 0.f;
    for (INT i = 0; i < 3; i++) {
        view[i][0] = r[i];
        view[i][1] = u[i];
        view[i][2] = f[i];
        view[i][3] = f[i];
        alongF += place[i] * f[i];
        alongR += place[i] * r[i];
        alongU += place[i] * u[i];
    }
    view[3][0] = -alongR;
    view[3][1] = -alongU;
    view[3][2] = -alongF - NearClippingPlane;
    view[3][3] = -alongF;
}

// whether a box has a part inside a picture's view
UBOOL IsInFace(const FLOAT (&view)[4][4], const FVector (&corners)[8])
{
    INT behind = 0, left = 0, right = 0, below = 0, above = 0;
    for (const FVector& corner : corners) {
        FLOAT clip[4];
        for (INT k = 0; k < 4; k++)
            clip[k] = corner.X * view[0][k] + corner.Y * view[1][k] + corner.Z * view[2][k] + view[3][k];
        behind += clip[3] <= 0.f;
        left += clip[0] < -clip[3];
        right += clip[0] > clip[3];
        below += clip[1] < -clip[3];
        above += clip[1] > clip[3];
    }
    return behind < 8 && left < 8 && right < 8 && below < 8 && above < 8;
}

void GetCorners(const FBoxSphereBounds& bounds, FVector (&corners)[8])
{
    for (INT i = 0; i < 8; i++)
        corners[i] = {i & 4 ? bounds.Origin.X + bounds.BoxExtent.X : bounds.Origin.X - bounds.BoxExtent.X,
                      i & 2 ? bounds.Origin.Y + bounds.BoxExtent.Y : bounds.Origin.Y - bounds.BoxExtent.Y,
                      i & 1 ? bounds.Origin.Z + bounds.BoxExtent.Z : bounds.Origin.Z - bounds.BoxExtent.Z};
}

// the occluders of a picture: every static mesh that may be one, those that cover most for their cost first
void AddBakeOccluders(const FScene& scene, const FVector& eye, const FLOAT (&faceView)[4][4])
{
    constexpr DWORD MostTriangles = 4000, AllTriangles = 16000, AllPoints = 23 * 1024;
    struct FCandidate {
        FLOAT Rank;
        const FStaticMesh* Mesh;
    };
    static std::vector<FCandidate> candidates;
    candidates.clear();
    for (FSetBitIterator it = scene.StaticMeshes.Iterate(); it; ++it) {
        const FStaticMesh* const mesh = scene.StaticMeshes(*it);
        if (!mesh || !mesh->PrimitiveSceneInfo || !mesh->PrimitiveSceneInfo->bUseAsOccluder || !mesh->PrimitiveSceneInfo->bStatic || mesh->DepthPriorityGroup != SDPG_World
            || mesh->Type != PT_TriangleList || mesh->UseDynamicData || mesh->bWireframe || !mesh->IndexBuffer || mesh->NumPrimitives > MostTriangles)
            continue;
        const FMaterial* const material = mesh->MaterialInstance->GetMaterial();
        if (material->IsMasked() || material->GetBlendMode() != BLEND_Opaque)
            continue;
        const FBoxSphereBounds& bounds = mesh->PrimitiveSceneInfo->Bounds;
        FVector corners[8];
        GetCorners(bounds, corners);
        if (!IsInFace(faceView, corners))
            continue;
        const FLOAT size = bounds.SphereRadius / std::max(std::sqrt(DistanceSquaredTo(bounds.Origin, eye)), 1.f);
        if (size < 0.03f)
            continue;
        const FLOAT reach = std::min(size, 1.f), cost = static_cast<FLOAT>(mesh->NumPrimitives + mesh->MaxVertexIndex - mesh->MinVertexIndex + 1);
        candidates.push_back({reach * reach / cost, mesh});
    }
    std::sort(candidates.begin(), candidates.end(), [](const FCandidate& a, const FCandidate& b) { return a.Rank > b.Rank; });
    DWORD left = AllTriangles, points = AllPoints;
    for (size_t i = 0; i < candidates.size() && left; i++) {
        const FStaticMesh& mesh = *candidates[i].Mesh;
        FOccluderTriangles from;
        const DWORD numPoints = mesh.MaxVertexIndex - mesh.MinVertexIndex + 1;
        if (mesh.NumPrimitives > left || numPoints > points || !mesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from)
            || mesh.MaxVertexIndex >= static_cast<DWORD>(from.NumVertices) || mesh.FirstIndex + mesh.NumPrimitives * 3 > static_cast<DWORD>(from.NumIndices))
            continue;
        const BYTE* const indices = static_cast<const BYTE*>(from.Indices) + mesh.FirstIndex * (from.b32Bit ? 4 : 2);
        const INT drops = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 0 : mesh.ReverseCulling ? -1 : 1;
        if (port::occlusion::Add({from.Vertices, static_cast<DWORD>(from.Stride), mesh.MinVertexIndex, mesh.MaxVertexIndex, indices, from.b32Bit != 0,
                                  mesh.NumPrimitives, &mesh.LocalToWorld.XPlane.X, drops, static_cast<DWORD>(from.BaseVertex)})) {
            left -= mesh.NumPrimitives;
            points -= numPoints;
        }
    }
}

// the node's next picture and what is seen in it
void BakeFace(const FScene& scene, const FViewInfo& view, FBakedNode& node)
{
    CENSUS_SCOPE("render/occlusion", "baked visibility: a picture from a path node");
    if (node.Face == 0) {
        node.BuildEpoch = ++GBakeEpoch;
        node.Building.clear();
    }
    const FVector eye{node.Place.X, node.Place.Y, node.Place.Z + EyeHeight};
    FLOAT faceView[4][4];
    MakeFaceView(eye, node.Face, faceView);
    port::occlusion::Begin(&faceView[0][0]);
    AddBakeOccluders(scene, eye, faceView);
    const UBOOL bHasPicture = port::occlusion::Make();
    for (FSetBitIterator it = scene.Primitives.Iterate(); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = scene.Primitives(*it);
        if (!primitive || !primitive->bStatic || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
            continue;
        const FBoxSphereBounds bounds = ExpandBounds(primitive->Bounds);
        const DWORD key = ThingKey(primitive->Bounds);
        // (one that turns up between a node's pictures counts as newer than the node)
        const auto known = GKnownThings.find(key);
        if (known == GKnownThings.end())
            GKnownThings[key] = node.Face == 0 ? node.BuildEpoch : node.BuildEpoch + 1;
        FVector corners[8];
        GetCorners(bounds, corners);
        if (!IsInFace(faceView, corners))
            continue;
        if (!bHasPicture || bounds.SphereRadius >= 262144.f || !IsHidden(corners))
            node.Building.push_back(key);
    }
    GBakeCounts.Pictures++;
    if (++node.Face < 6)
        return;
    // what it saw before stays: those things may be out of the world for now
    node.Building.insert(node.Building.end(), node.Seen.begin(), node.Seen.end());
    std::sort(node.Building.begin(), node.Building.end());
    node.Building.erase(std::unique(node.Building.begin(), node.Building.end()), node.Building.end());
    node.Seen.swap(node.Building);
    node.Building = std::vector<DWORD>();
    node.Epoch = node.BuildEpoch;
    node.bStale = 0;
    GDoneSinceSave++;
}

}

void NoteVisibilityNodes(const FVector* places, INT count, DWORD mapId)
{
    const std::lock_guard<std::mutex> lock(GNodeLock);
    GNodePlaces.assign(places, places + count);
    GNodeMap = mapId;
    GNodeSerial++;
}

// a picture of the nearest node that has work left, after the frame's own tests are over
void BakeVisibilityStep(const FScene& scene, const FViewInfo& view)
{
    if (!BakesVisibility() || view.ViewOriginW <= 0.f)
        return;
    TakeNodes();
    // the node that is under way, else the nearest that has none or stale pictures
    const auto pick = [&]() -> FBakedNode* {
        FBakedNode* next = nullptr;
        FLOAT nearest = BakeReach * BakeReach;
        for (auto& entry : GBakedNodes) {
            FBakedNode& node = entry.second;
            if (node.Face > 0 && node.Face < 6)
                return &node;
            if (node.Epoch && !node.bStale)
                continue;
            const FLOAT distance = DistanceSquaredTo(node.Place, view.ViewOrigin);
            if (distance < nearest) {
                nearest = distance;
                next = &node;
            }
        }
        return next;
    };
    const auto bake = [&](FBakedNode& node) {
        if (node.Face >= 6)
            node.Face = 0;
        const QWORD start = sceKernelGetProcessTimeWide();
        BakeFace(scene, view, node);
        const DWORD took = static_cast<DWORD>(sceKernelGetProcessTimeWide() - start);
        GBakeCounts.Micros += took;
        if (node.Face >= 6)
            GAround.bValid = 0;
        return took;
    };
    // while a node around the camera has no pictures nothing is hidden at all: then pictures are drawn one after the other until
    // the frame's budget for them is spent, so that a new place is covered within a second or two and not within minutes.
    // EDAY_BAKE_BUDGET_MS=n (60), 0 for the slow way alone
    static const DWORD budget = (std::getenv("EDAY_BAKE_BUDGET_MS") ? static_cast<DWORD>(std::atoi(std::getenv("EDAY_BAKE_BUDGET_MS"))) : 60u) * 1000u;
    UBOOL bUncovered = 0;
    for (const auto& entry : GBakedNodes)
        if (!entry.second.Epoch && DistanceSquaredTo(entry.second.Place, view.ViewOrigin) <= NodeReach * NodeReach) {
            bUncovered = 1;
            break;
        }
    static DWORD frames;
    frames++;
    if (bUncovered && budget) {
        GBakeCounts.Hurried++;
        for (DWORD spent = 0; spent < budget;) {
            FBakedNode* const next = pick();
            if (!next)
                break;
            spent += bake(*next);
        }
    } else {
        // covered: the rest of the map in the background. the render thread waits for the gpu most of a slow frame, so a frame of
        // 45 ms or more takes a picture every frame and one of 90 ms two; a fast one every second frame as before
        static QWORD lastCall;
        const QWORD now = sceKernelGetProcessTimeWide();
        const QWORD frame = lastCall ? now - lastCall : 0;
        lastCall = now;
        const INT pictures = frame >= 90000 ? 2 : frame >= 45000 || (frames & 1) == 0 ? 1 : 0;
        for (INT i = 0; i < pictures; i++)
            if (FBakedNode* const next = pick())
                bake(*next);
    }
    if (++GBakeCounts.Frames >= 600) {
        size_t done = 0;
        for (const auto& entry : GBakedNodes)
            done += entry.second.Epoch != 0;
        SaveBaked(false);
        std::fprintf(stderr, "baked visibility in 600 frames: %u path nodes, %u with their pictures, %u pictures drawn (%.1f ms each), %u things known; hidden by it %u a frame in %u frames, unknown to the nodes %u a frame, %u frames with pictures in a hurry, floors left alone %u a frame\n",
                     static_cast<unsigned>(GBakedNodes.size()), static_cast<unsigned>(done), static_cast<unsigned>(GBakeCounts.Pictures),
                     GBakeCounts.Pictures ? GBakeCounts.Micros / 1000. / GBakeCounts.Pictures : 0., static_cast<unsigned>(GKnownThings.size()),
                     static_cast<unsigned>(GBakeCounts.With ? GBakeCounts.Hidden / GBakeCounts.With : 0), static_cast<unsigned>(GBakeCounts.With),
                     static_cast<unsigned>(GBakeCounts.With ? GBakeCounts.Unknown / GBakeCounts.With : 0), static_cast<unsigned>(GBakeCounts.Hurried),
                     static_cast<unsigned>(GBakeCounts.With ? GBakeCounts.Floors / GBakeCounts.With : 0));
        GBakeCounts = {};
    }
}

// hides the far static things that no node around the camera saw. the frame's own test comes after it and has less to do.
void FSceneRenderer::HideByBakedVisibility(FViewInfo& view)
{
    if (!BakesVisibility() || view.ViewOriginW <= 0.f || GBakedNodes.empty())
        return;
    CENSUS_SCOPE("render/occlusion", "baked visibility: things hidden by the nodes' pictures");
    static std::vector<QWORD> around;
    around.clear();
    for (auto& entry : GBakedNodes) {
        if (DistanceSquaredTo(entry.second.Place, view.ViewOrigin) > NodeReach * NodeReach)
            continue;
        // one of them without pictures could see more than the others did
        if (!entry.second.Epoch)
            return;
        around.push_back(entry.first);
    }
    if (around.empty())
        return;
    std::sort(around.begin(), around.end());
    if (!GAround.bValid || around != GAround.Nodes) {
        GAround.Nodes = around;
        GAround.Seen.clear();
        GAround.Epoch = ~0u;
        for (const QWORD key : around) {
            const FBakedNode& node = GBakedNodes[key];
            GAround.Seen.insert(GAround.Seen.end(), node.Seen.begin(), node.Seen.end());
            GAround.Epoch = std::min(GAround.Epoch, node.Epoch);
        }
        std::sort(GAround.Seen.begin(), GAround.Seen.end());
        GAround.Seen.erase(std::unique(GAround.Seen.begin(), GAround.Seen.end()), GAround.Seen.end());
        GAround.bValid = 1;
    }
    DWORD unknown = 0;
    for (FSetBitIterator it(view.PrimitiveFrustumMap); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = Scene->Primitives(*it);
        if (!primitive || !primitive->bStatic || !view.PrimitiveVisibilityMap.IsSet(*it) || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
            continue;
        const FBoxSphereBounds& bounds = primitive->Bounds;
        const FLOAT reach = bounds.SphereRadius + KeepNear;
        if (DistanceSquaredTo(bounds.Origin, view.ViewOrigin) < reach * reach)
            continue;
        // a floor is never hidden by the nodes: their pictures are taken from a man's height at the node, where a low wall hides
        // the ground behind it, and the camera stands higher and farther back and sees that ground (a courtyard's floor went
        // black behind its cover). a floor: a thing far wider than it is high
        if (bounds.BoxExtent.Z * 6.f < std::max(bounds.BoxExtent.X, bounds.BoxExtent.Y)) {
            GBakeCounts.Floors++;
            continue;
        }
        const DWORD key = ThingKey(bounds);
        const auto known = GKnownThings.find(key);
        if (known == GKnownThings.end() || known->second > GAround.Epoch) {
            unknown++;
            continue;
        }
        if (!std::binary_search(GAround.Seen.begin(), GAround.Seen.end(), key)) {
            HidePrimitive(view, *it, 1);
            GBakeCounts.Hidden++;
        }
    }
    GBakeCounts.Unknown += unknown;
    GBakeCounts.With++;
    // things the nodes do not know: their pictures are drawn again, the nearest first
    if (unknown)
        for (const QWORD key : around)
            GBakedNodes[key].bStale = 1;
}

void FSceneRenderer::HideOccluded(FViewInfo& view)
{
    CENSUS_SCOPE("render/occlusion", "primitives, whole");
    HideByBakedVisibility(view);
    bHasOccluders = DrawOccluders(view, *Scene);
    if (view.State)
        static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State))->OccludedPrimitives.Empty();
    if (!bHasOccluders)
        return;
    // (HidePrimitive clears the bit the iterator stands on)
    for (FSetBitIterator it(view.PrimitiveFrustumMap); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = Scene->Primitives(*it);
        // (the groups after the world's are drawn over it)
        if (!primitive || !view.PrimitiveVisibilityMap.IsSet(*it) || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
            continue;
        const FBoxSphereBounds bounds = ExpandBounds(primitive->Bounds);
        if (!CanTestBounds(view, bounds))
            continue;
        FVector corners[8];
        for (INT i = 0; i < 8; i++)
            corners[i] = {i & 4 ? bounds.Origin.X + bounds.BoxExtent.X : bounds.Origin.X - bounds.BoxExtent.X,
                          i & 2 ? bounds.Origin.Y + bounds.BoxExtent.Y : bounds.Origin.Y - bounds.BoxExtent.Y,
                          i & 1 ? bounds.Origin.Z + bounds.BoxExtent.Z : bounds.Origin.Z - bounds.BoxExtent.Z};
        CENSUS_ADD("render/occlusion", "primitives tested", 1);
        if (IsHidden(corners)) {
            HidePrimitive(view, *it, 1);
            CENSUS_ADD("render/occlusion", "primitives hidden", 1);
        }
    }
}
#endif
