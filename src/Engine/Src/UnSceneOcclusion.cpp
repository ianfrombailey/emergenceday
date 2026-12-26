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
#include <unordered_set>
#include <vector>

#include "PortCensus.h"
#include "PortLookedSets.h"
#include "PortOcclusion.h"
#include "UnBakeTour.h"
#include "UnMaterial.h"
#endif

#if defined(__vita__)
// UnSceneSeenTriangles.cpp
void SeenTrianglesNodes(const FVector* places, INT count, DWORD mapId);
DWORD SeenTrianglesStep(const FScene& scene, const FViewInfo& view, DWORD budgetMicros);
void SeenTrianglesOwnRange(const FStaticMesh& mesh, FMeshElement& own);
void SeenTrianglesFrame(FScene& scene, const FViewInfo& view);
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
        const FStaticMesh& sceneMesh = *candidates(i).Mesh;
        // (its own triangles, also where a list of the seen ones is drawn in their place)
        FMeshElement mesh;
        SeenTrianglesOwnRange(sceneMesh, mesh);
        FOccluderTriangles from;
        const DWORD numPoints = mesh.MaxVertexIndex - mesh.MinVertexIndex + 1;
        if (mesh.NumPrimitives > left || numPoints > points || !sceneMesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from)
            || mesh.MaxVertexIndex >= static_cast<DWORD>(from.NumVertices) || mesh.FirstIndex + mesh.NumPrimitives * 3 > static_cast<DWORD>(from.NumIndices))
            continue;
        const BYTE* const indices = static_cast<const BYTE*>(from.Indices) + mesh.FirstIndex * (from.b32Bit ? 4 : 2);
        const INT drops = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 0 : mesh.ReverseCulling ? -1 : 1;
        if (port::occlusion::Add({from.Vertices, static_cast<DWORD>(from.Stride), mesh.MinVertexIndex, mesh.MaxVertexIndex, indices, from.b32Bit != 0,
                                  mesh.NumPrimitives, &sceneMesh.LocalToWorld.XPlane.X, drops, static_cast<DWORD>(from.BaseVertex)})) {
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
// has for good, and keeps the set of nodes that were done while it was in the world: levels stream, and what was not there when
// a node was done is unknown to that node and stays shown until the node is done again. the package brings the levels' finished
// files (UnBakeTour.h).
// EDAY_NO_BAKED_VISIBILITY: off.
namespace {

constexpr FLOAT NodeReach = 500.f;  // the nodes this near to the camera speak for it
constexpr FLOAT KeepNear = 600.f;   // a thing this near is never hidden by them
constexpr FLOAT BakeReach = 4000.f; // nodes this near are worked on
constexpr FLOAT EyeHeight = 40.f;

struct FBakedNode {
    FVector Place;
    QWORD By = 0;           // the node whose pictures stand for it, itself or one close by
    std::vector<BYTE> Seen; // the numbers of the things it saw, sorted, each as its step from the last (PackNumbers)
    bool bDone = false;     // has pictures
    bool bShipped = false;  // from the package: not done again here
    bool bStale = false;
};
std::mutex GNodeLock;
std::vector<FVector> GNodePlaces; // from the game thread
DWORD GNodeSerial, GNodeMap;
std::vector<FTourNode> GTourNodes; // a tour's batch, from the game thread
DWORD GTourSerial;
std::atomic<DWORD> GTourDone{0};   // the last batch that is done
std::atomic<int> GTourSave{0};     // 1: asked for, 2: on its way to the card, 0: written
std::unordered_map<QWORD, FBakedNode> GBakedNodes;
// the things, numbered in the order they were met: a thing's number by its key, and by the number its key and the set of the
// nodes (by their numbers) that were done while it was in the world
std::unordered_map<DWORD, DWORD> GThings;
std::vector<DWORD> GThingKeys, GThingLooked;
std::unordered_map<QWORD, DWORD> GThingNodes;
port::LookedSets GThingSets;
DWORD GTakenSerial, GTakenTour;
std::vector<QWORD> GTourLeft; // nodes of the tour's batch without pictures yet
struct {
    DWORD Pictures, Hidden, Unknown, Frames, With, Micros, Hurried, Floors, Filled;
} GBakeCounts;
// the node under way
struct {
    QWORD Node = 0;
    INT Face = 0; // the next picture, 0 with none under way
    std::vector<DWORD> Seen, There; // numbers: seen so far, in the world at the first picture
} GBuild;

// what the nodes around the camera say of every thing, kept while they stay the same
enum : BYTE { ThingUnknown, ThingSeen, ThingHidden };
struct {
    std::vector<QWORD> Nodes;
    std::vector<BYTE> Things; // by number
    UBOOL bValid = 0;
} GAround;

DWORD NumberOfNode(QWORD node) { return GThingNodes.try_emplace(node, static_cast<DWORD>(GThingNodes.size())).first->second; }
DWORD NumberOfThing(DWORD key)
{
    const auto entry = GThings.try_emplace(key, static_cast<DWORD>(GThingKeys.size()));
    if (entry.second) {
        GThingKeys.push_back(key);
        GThingLooked.push_back(0);
    }
    return entry.first->second;
}
// sorted numbers as steps, seven bits a byte
std::vector<BYTE> PackNumbers(const std::vector<DWORD>& numbers)
{
    std::vector<BYTE> out;
    out.reserve(numbers.size() + numbers.size() / 4);
    DWORD last = 0;
    for (const DWORD number : numbers) {
        DWORD step = number - last;
        last = number;
        for (; step >= 0x80; step >>= 7)
            out.push_back(static_cast<BYTE>(step | 0x80));
        out.push_back(static_cast<BYTE>(step));
    }
    out.shrink_to_fit();
    return out;
}
template <class F>
void ForEachNumber(const std::vector<BYTE>& packed, F&& function)
{
    DWORD number = 0;
    for (size_t at = 0; at < packed.size();) {
        DWORD step = 0;
        for (INT shift = 0; at < packed.size() && shift < 32; shift += 7) {
            const BYTE part = packed[at++];
            step |= static_cast<DWORD>(part & 0x7f) << shift;
            if (!(part & 0x80))
                break;
        }
        number += step;
        function(number);
    }
}

// the things the nodes around the camera did not see, by the middle of their bounds, for the texture streamer: a thing the
// nodes' pictures hide is not drawn, so the detail of its textures is not wanted either (the streamer went by distance alone
// and loaded the textures of the room behind the wall). EDAY_STREAM_UNSEEN=1: it does as before
std::mutex GUnseenLock;
std::unordered_set<QWORD> GUnseenPlaces;
std::atomic<DWORD> GUnseenAsked{0}, GUnseenPassed{0};
std::atomic<DWORD> GUnseenVersion{0}; // goes up with every change of the set
QWORD PlaceKey(const FVector& place)
{
    const auto part = [](FLOAT value) { return static_cast<QWORD>(static_cast<INT>(std::floor(value / 8.f)) & 0x1fffff); };
    return part(place.X) | part(place.Y) << 21 | part(place.Z) << 42;
}
void ForgetUnseen()
{
    const std::lock_guard<std::mutex> guard(GUnseenLock);
    if (!GUnseenPlaces.empty()) {
        GUnseenPlaces.clear();
        GUnseenVersion.fetch_add(1, std::memory_order_release);
    }
}

UBOOL BakesVisibility()
{
    static const UBOOL bOn = std::getenv("EDAY_NO_BAKED_VISIBILITY") == nullptr;
    return bOn && port::occlusion::On();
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
DWORD GKeptMap, GKeptLoaded, GKeptStamp, GDoneSinceSave;
std::vector<BYTE> GSaveBytes;
std::atomic<int> GSaving{0};
char GSavePath[64];
constexpr DWORD KeptMagic = 0x32534956; // "VIS2"

int SaveThread(SceSize, void*)
{
    if (FILE* const file = std::fopen(GSavePath, "wb")) {
        std::fwrite(GSaveBytes.data(), 1, GSaveBytes.size(), file);
        std::fclose(file);
    }
    std::vector<BYTE>().swap(GSaveBytes);
    GSaving.store(0);
    return sceKernelExitDeleteThread(0);
}
void SaveBaked(UBOOL bNow)
{
    if (!GKeptMap || !GDoneSinceSave || (!bNow && GDoneSinceSave < 16) || GSaving.exchange(1))
        return;
    std::vector<BYTE>& out = GSaveBytes;
    out.clear();
    const auto put = [&](const void* data, size_t size) { out.insert(out.end(), static_cast<const BYTE*>(data), static_cast<const BYTE*>(data) + size); };
    std::unordered_map<DWORD, DWORD> sets; // a set and its place in the file, from 1 on
    std::vector<DWORD> order;
    for (const DWORD set : GThingLooked)
        if (set && sets.try_emplace(set, static_cast<DWORD>(order.size()) + 1).second)
            order.push_back(set);
    DWORD done = 0;
    for (const auto& entry : GBakedNodes)
        done += entry.second.bDone;
    const DWORD head[7] = {KeptMagic, GKeptStamp, static_cast<DWORD>(GThingKeys.size()), static_cast<DWORD>(order.size()), static_cast<DWORD>(GThingNodes.size()),
                           done, static_cast<DWORD>(GBakedNodes.size())};
    put(head, sizeof(head));
    for (size_t i = 0; i < GThingKeys.size(); i++) {
        const DWORD thing[2] = {GThingKeys[i], GThingLooked[i] ? sets[GThingLooked[i]] : 0};
        put(thing, sizeof(thing));
    }
    for (const DWORD set : order) {
        const DWORD size = static_cast<DWORD>(GThingSets.Bits(set).size());
        put(&size, sizeof(size));
        put(GThingSets.Bits(set).data(), size);
    }
    for (const auto& entry : GThingNodes) {
        put(&entry.first, sizeof(QWORD));
        put(&entry.second, sizeof(DWORD));
    }
    for (const auto& entry : GBakedNodes) {
        if (!entry.second.bDone)
            continue;
        const DWORD size = static_cast<DWORD>(entry.second.Seen.size());
        put(&entry.first, sizeof(QWORD));
        put(&size, sizeof(size));
        put(entry.second.Seen.data(), size);
    }
    for (const auto& entry : GBakedNodes) {
        put(&entry.first, sizeof(QWORD));
        put(&entry.second.By, sizeof(QWORD));
    }
    std::snprintf(GSavePath, sizeof(GSavePath), "ux0:data/emergenceday/vis-%08x.bin", static_cast<unsigned>(GKeptMap));
    GDoneSinceSave = 0;
    const SceUID thread = sceKernelCreateThread("visibility save", SaveThread, 0x10000100, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0) {
        std::fprintf(stderr, "baked visibility: no thread to write the card with (0x%08x)\n", static_cast<unsigned>(thread));
        GSaving.store(0);
    } else {
        std::fprintf(stderr, "baked visibility: %u nodes' pictures go to the card\n", static_cast<unsigned>(done));
    }
}
void ForgetBaked()
{
    GBakedNodes.clear();
    GThings.clear();
    GThingKeys.clear();
    GThingLooked.clear();
    GThingNodes.clear();
    GThingSets.Clear();
    GTourLeft.clear();
    GBuild.Face = 0;
    GAround.bValid = 0;
}
// takes a file in, into empty records. false when it is not whole
bool TakeBaked(const std::vector<BYTE>& bytes, bool shipped)
{
    size_t at = 0;
    const auto get = [&](void* to, size_t size) {
        if (size > bytes.size() - at)
            return false;
        std::memcpy(to, bytes.data() + at, size);
        at += size;
        return true;
    };
    DWORD head[7] = {};
    if (!get(head, sizeof(head)) || head[0] != KeptMagic || head[1] != GKeptStamp)
        return false;
    for (DWORD i = 0; i < head[2]; i++) {
        DWORD thing[2];
        if (!get(thing, sizeof(thing)) || thing[1] > head[3])
            return false;
        GThings[thing[0]] = i;
        GThingKeys.push_back(thing[0]);
        GThingLooked.push_back(thing[1]);
    }
    std::vector<DWORD> sets(1, 0);
    for (DWORD i = 0; i < head[3]; i++) {
        DWORD size;
        if (!get(&size, sizeof(size)) || size > bytes.size() - at)
            return false;
        sets.push_back(GThingSets.Add(std::vector<uint8_t>(bytes.begin() + static_cast<std::ptrdiff_t>(at), bytes.begin() + static_cast<std::ptrdiff_t>(at + size))));
        at += size;
    }
    for (DWORD& set : GThingLooked) {
        set = sets[set];
        GThingSets.Join(set);
    }
    QWORD key;
    for (DWORD i = 0; i < head[4]; i++) {
        DWORD number;
        if (!get(&key, sizeof(key)) || !get(&number, sizeof(number)))
            return false;
        GThingNodes[key] = number;
    }
    // (a node's place is told by its key until the game hands the node over)
    const auto record = [](QWORD node) -> FBakedNode& {
        FBakedNode& made = GBakedNodes[node];
        if (!made.By) {
            made.By = node;
            made.Place = {1e30f, 1e30f, 1e30f};
        }
        return made;
    };
    for (DWORD i = 0; i < head[5]; i++) {
        DWORD size;
        if (!get(&key, sizeof(key)) || !get(&size, sizeof(size)) || size > bytes.size() - at)
            return false;
        FBakedNode& node = record(key);
        node.Seen.assign(bytes.begin() + static_cast<std::ptrdiff_t>(at), bytes.begin() + static_cast<std::ptrdiff_t>(at + size));
        node.bDone = true;
        node.bShipped = shipped;
        at += size;
    }
    for (DWORD i = 0; i < head[6]; i++) {
        QWORD by;
        if (!get(&key, sizeof(key)) || !get(&by, sizeof(by)))
            return false;
        record(key).By = by;
    }
    return true;
}
void LoadBaked()
{
    if (!GKeptMap || GKeptLoaded == GKeptMap)
        return;
    GKeptLoaded = GKeptMap;
    GKeptStamp = 0;
    const std::vector<BYTE> shipped = BakeTourOn() ? std::vector<BYTE>() : ReadShippedBake("vis", GKeptMap);
    if (shipped.size() >= 8)
        std::memcpy(&GKeptStamp, shipped.data() + 4, sizeof(GKeptStamp));
    // the card's file holds all of the package's file it was begun with and more. one of another package is of no use
    std::vector<BYTE> bytes;
    char path[64];
    std::snprintf(path, sizeof(path), "ux0:data/emergenceday/vis-%08x.bin", static_cast<unsigned>(GKeptMap));
    if (FILE* const file = std::fopen(path, "rb")) {
        BYTE part[4096];
        for (size_t got; (got = std::fread(part, 1, sizeof(part), file)) > 0;)
            bytes.insert(bytes.end(), part, part + got);
        std::fclose(file);
    }
    const char* from = "the card";
    bool taken = !bytes.empty() && TakeBaked(bytes, !shipped.empty());
    if (!taken) {
        ForgetBaked();
        from = "the package";
        taken = !shipped.empty() && TakeBaked(shipped, true);
        if (!taken)
            ForgetBaked();
    }
    GAround.bValid = 0;
    if (taken)
        std::fprintf(stderr, "baked visibility: %u nodes read from %s for this map (%u things known)\n", static_cast<unsigned>(GBakedNodes.size()), from,
                     static_cast<unsigned>(GThingKeys.size()));
}
void TakeBakedMap(DWORD map)
{
    if (map != GKeptMap) {
        // another map: what was learnt of the last one goes to the card, nothing of it is of use here
        if (!BakeTourOn())
            SaveBaked(true);
        ForgetBaked();
        GKeptMap = map;
        GKeptLoaded = 0;
    }
    LoadBaked();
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
    SeenTrianglesNodes(places.data(), static_cast<INT>(places.size()), map);
    TakeBakedMap(map);
    // (a node of a part of the level that is not loaded now stays with what it saw: its part comes back)
    for (const FVector& place : places) {
        const QWORD key = NodeKey(place);
        FBakedNode& node = GBakedNodes[key];
        node.Place = place;
        if (!node.By)
            node.By = key;
    }
}
void TakeTour()
{
    std::vector<FTourNode> batch;
    DWORD map;
    {
        const std::lock_guard<std::mutex> lock(GNodeLock);
        if (GTourSerial == GTakenTour)
            return;
        GTakenTour = GTourSerial;
        batch = GTourNodes;
        map = GNodeMap;
    }
    SeenTrianglesTour(batch, map);
    TakeBakedMap(map);
    GTourLeft.clear();
    GBuild.Face = 0;
    for (const FTourNode& entry : batch) {
        const QWORD key = NodeKey(entry.Place), by = NodeKey(entry.By);
        FBakedNode& node = GBakedNodes[key];
        node.Place = entry.Place;
        node.By = by;
        if (key == by)
            GTourLeft.push_back(key);
    }
    GDoneSinceSave++;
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
        const FStaticMesh& sceneMesh = *candidates[i].Mesh;
        // (its own triangles, also where a list of the seen ones is drawn in their place)
        FMeshElement mesh;
        SeenTrianglesOwnRange(sceneMesh, mesh);
        FOccluderTriangles from;
        const DWORD numPoints = mesh.MaxVertexIndex - mesh.MinVertexIndex + 1;
        if (mesh.NumPrimitives > left || numPoints > points || !sceneMesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from)
            || mesh.MaxVertexIndex >= static_cast<DWORD>(from.NumVertices) || mesh.FirstIndex + mesh.NumPrimitives * 3 > static_cast<DWORD>(from.NumIndices))
            continue;
        const BYTE* const indices = static_cast<const BYTE*>(from.Indices) + mesh.FirstIndex * (from.b32Bit ? 4 : 2);
        const INT drops = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 0 : mesh.ReverseCulling ? -1 : 1;
        if (port::occlusion::Add({from.Vertices, static_cast<DWORD>(from.Stride), mesh.MinVertexIndex, mesh.MaxVertexIndex, indices, from.b32Bit != 0,
                                  mesh.NumPrimitives, &sceneMesh.LocalToWorld.XPlane.X, drops, static_cast<DWORD>(from.BaseVertex)})) {
            left -= mesh.NumPrimitives;
            points -= numPoints;
        }
    }
}

// the node's next picture and what is seen in it
void BakeFace(const FScene& scene, const FViewInfo& view, QWORD key)
{
    CENSUS_SCOPE("render/occlusion", "baked visibility: a picture from a path node");
    FBakedNode& node = GBakedNodes[key];
    if (GBuild.Face == 0 || GBuild.Node != key) {
        GBuild.Node = key;
        GBuild.Face = 0;
        GBuild.Seen.clear();
        GBuild.There.clear();
    }
    const bool ends = GBuild.Face == 5;
    std::vector<DWORD> now; // in the world at the last picture
    const FVector eye{node.Place.X, node.Place.Y, node.Place.Z + EyeHeight};
    FLOAT faceView[4][4];
    MakeFaceView(eye, GBuild.Face, faceView);
    port::occlusion::Begin(&faceView[0][0]);
    AddBakeOccluders(scene, eye, faceView);
    const UBOOL bHasPicture = port::occlusion::Make();
    for (FSetBitIterator it = scene.Primitives.Iterate(); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = scene.Primitives(*it);
        if (!primitive || !primitive->bStatic || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
            continue;
        const FBoxSphereBounds bounds = ExpandBounds(primitive->Bounds);
        const DWORD number = NumberOfThing(ThingKey(primitive->Bounds));
        if (GBuild.Face == 0)
            GBuild.There.push_back(number);
        if (ends)
            now.push_back(number);
        FVector corners[8];
        GetCorners(bounds, corners);
        if (!IsInFace(faceView, corners))
            continue;
        if (!bHasPicture || bounds.SphereRadius >= 262144.f || !IsHidden(corners))
            GBuild.Seen.push_back(number);
    }
    GBakeCounts.Pictures++;
    GBuild.Face++;
    if (!ends)
        return;
    GBuild.Face = 0;
    // what it saw before stays: those things may be out of the world for now
    ForEachNumber(node.Seen, [](DWORD number) { GBuild.Seen.push_back(number); });
    std::sort(GBuild.Seen.begin(), GBuild.Seen.end());
    GBuild.Seen.erase(std::unique(GBuild.Seen.begin(), GBuild.Seen.end()), GBuild.Seen.end());
    node.Seen = PackNumbers(GBuild.Seen);
    // (only a thing that was there for all six pictures was looked at)
    std::sort(GBuild.There.begin(), GBuild.There.end());
    std::sort(now.begin(), now.end());
    const DWORD number = NumberOfNode(key);
    std::vector<DWORD> both;
    std::set_intersection(GBuild.There.begin(), GBuild.There.end(), now.begin(), now.end(), std::back_inserter(both));
    both.erase(std::unique(both.begin(), both.end()), both.end());
    for (const DWORD thing : both)
        GThingLooked[thing] = GThingSets.With(GThingLooked[thing], number);
    node.bDone = true;
    node.bStale = false;
    GDoneSinceSave++;
}

// what the nodes say together: a thing is hidden when all of them were done with it in the world and none saw it
void AskAround()
{
    GAround.Things.assign(GThingKeys.size(), ThingHidden);
    std::vector<BYTE> known(GThingSets.Count(), 1);
    for (const QWORD key : GAround.Nodes) {
        const DWORD number = NumberOfNode(key);
        for (DWORD set = 0; set < known.size(); set++)
            known[set] = known[set] && GThingSets.Has(set, number);
    }
    for (size_t i = 0; i < GThingKeys.size(); i++)
        if (!known[GThingLooked[i]])
            GAround.Things[i] = ThingUnknown;
    for (const QWORD key : GAround.Nodes)
        ForEachNumber(GBakedNodes[key].Seen, [](DWORD number) {
            if (number < GAround.Things.size() && GAround.Things[number] == ThingHidden)
                GAround.Things[number] = ThingSeen;
        });
    GAround.bValid = 1;
}
BYTE AskThing(DWORD key)
{
    const auto found = GThings.find(key);
    return found == GThings.end() || found->second >= GAround.Things.size() ? static_cast<BYTE>(ThingUnknown) : GAround.Things[found->second];
}
}

// what the calling thread ran so far (the kernel's count, microseconds), 0 when it gives none
QWORD ThreadRunMicros()
{
    SceKernelThreadInfo info = {};
    info.size = sizeof(info);
    return sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0 ? 0 : info.runClocks;
}

void NoteVisibilityNodes(const FVector* places, INT count, DWORD mapId)
{
    const std::lock_guard<std::mutex> lock(GNodeLock);
    GNodePlaces.assign(places, places + count);
    GNodeMap = mapId;
    GNodeSerial++;
}

// a tour's side for the game thread
bool BakeTourOn()
{
    static const bool on = std::getenv("EDAY_TOUR") != nullptr;
    return on;
}
void SetTourBatch(const std::vector<FTourNode>& batch, DWORD mapId)
{
    const std::lock_guard<std::mutex> lock(GNodeLock);
    GTourNodes = batch;
    GNodeMap = mapId;
    GTourSerial++;
}
bool IsTourBatchDone()
{
    const std::lock_guard<std::mutex> lock(GNodeLock);
    return GTourDone.load() == GTourSerial;
}
void SaveTourFiles() { GTourSave.store(1); }
bool AreTourFilesSaved() { return GTourSave.load() == 0; }

std::vector<BYTE> ReadShippedBake(const char* kind, DWORD mapId)
{
    std::vector<BYTE> bytes;
    char path[64];
    std::snprintf(path, sizeof(path), "app0:bake/%s-%08x.bin", kind, static_cast<unsigned>(mapId));
    if (std::FILE* const file = std::fopen(path, "rb")) {
        std::fseek(file, 0, SEEK_END);
        bytes.resize(static_cast<size_t>(std::max(std::ftell(file), 0l)));
        std::rewind(file);
        if (std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size())
            bytes.clear();
        std::fclose(file);
    }
    return bytes;
}

namespace {
// a frame of a tour: pictures for the batch until the frame's time for them is spent, and the files when they are asked for
void TourStep(const FScene& scene, const FViewInfo& view)
{
    TakeTour();
    for (DWORD spent = 0; spent < 60000 && !GTourLeft.empty();) {
        const QWORD start = sceKernelGetProcessTimeWide();
        BakeFace(scene, view, GTourLeft.back());
        if (!GBuild.Face)
            GTourLeft.pop_back();
        spent += static_cast<DWORD>(sceKernelGetProcessTimeWide() - start);
    }
    SeenTrianglesFrame(const_cast<FScene&>(scene), view);
    if (GTourLeft.empty() && SeenTrianglesTourDone())
        GTourDone.store(GTakenTour);
    if (GTourSave.load() == 1 && !GSaving.load() && SeenTrianglesSaved()) {
        GDoneSinceSave++;
        SaveBaked(true);
        SeenTrianglesSave();
        GTourSave.store(2);
    } else if (GTourSave.load() == 2 && !GSaving.load() && SeenTrianglesSaved()) {
        GTourSave.store(0);
    }
}
}

// a picture of the nearest node that has work left, after the frame's own tests are over
void BakeVisibilityStep(const FScene& scene, const FViewInfo& view)
{
    if (!BakesVisibility() || view.ViewOriginW <= 0.f)
        return;
    if (BakeTourOn())
        return TourStep(scene, view);
    TakeNodes();
    // the node that is under way, else the nearest that has none or stale pictures
    const auto pick = [&]() -> QWORD {
        if (GBuild.Face)
            return GBuild.Node;
        QWORD next = 0;
        FLOAT nearest = BakeReach * BakeReach;
        for (const auto& entry : GBakedNodes) {
            const FBakedNode& node = entry.second;
            if (node.By != entry.first || (node.bDone && !node.bStale))
                continue;
            const FLOAT distance = DistanceSquaredTo(node.Place, view.ViewOrigin);
            if (distance < nearest) {
                nearest = distance;
                next = entry.first;
            }
        }
        return next;
    };
    const auto bake = [&](QWORD node) {
        const QWORD start = sceKernelGetProcessTimeWide();
        BakeFace(scene, view, node);
        const DWORD took = static_cast<DWORD>(sceKernelGetProcessTimeWide() - start);
        GBakeCounts.Micros += took;
        if (!GBuild.Face)
            GAround.bValid = 0;
        return took;
    };
    // while a node around the camera has no pictures nothing is hidden at all: then pictures are drawn one after the other until
    // the frame's budget for them is spent, so that a new place is covered within a second or two and not within minutes.
    // EDAY_BAKE_BUDGET_MS=n (60), 0 for the slow way alone
    static const DWORD budget = (std::getenv("EDAY_BAKE_BUDGET_MS") ? static_cast<DWORD>(std::atoi(std::getenv("EDAY_BAKE_BUDGET_MS"))) : 60u) * 1000u;
    UBOOL bUncovered = 0;
    for (const auto& entry : GBakedNodes)
        if (entry.second.By == entry.first && !entry.second.bDone && DistanceSquaredTo(entry.second.Place, view.ViewOrigin) <= NodeReach * NodeReach) {
            bUncovered = 1;
            break;
        }
    static DWORD frames;
    frames++;
    if (bUncovered && budget) {
        GBakeCounts.Hurried++;
        for (DWORD spent = 0; spent < budget;) {
            const QWORD next = pick();
            if (!next)
                break;
            spent += bake(next);
        }
    } else {
        // covered: the rest of the map in the background, in the time this thread had nothing to do in the last frame (the
        // frame's length less what the thread ran, pictures taken out): a picture when the idle time holds one, two when it
        // holds three. a frame this thread fills takes one picture in eight, or the pictures are what makes the frame long.
        // EDAY_BAKE_BY_FRAME=1: by the frame's length alone (a picture a frame from 45 ms, two from 90)
        static const bool byFrame = std::getenv("EDAY_BAKE_BY_FRAME") != nullptr;
        static QWORD lastCall, lastRan;
        static DWORD lastPictures;
        const QWORD now = sceKernelGetProcessTimeWide(), ran = ThreadRunMicros();
        const QWORD frame = lastCall ? now - lastCall : 0, busy = lastCall && ran >= lastRan ? ran - lastRan : 0;
        lastCall = now;
        lastRan = ran;
        const QWORD own = busy > lastPictures ? busy - lastPictures : 0, idle = frame > own ? frame - own : 0;
        const DWORD cost = GBakeCounts.Pictures ? static_cast<DWORD>(GBakeCounts.Micros / GBakeCounts.Pictures) : 25000u;
        INT pictures;
        if (byFrame)
            pictures = frame >= 90000 ? 2 : frame >= 45000 || (frames & 1) == 0 ? 1 : 0;
        else
            pictures = idle >= QWORD(cost) * 3 ? 2 : idle >= cost ? 1 : (frames & 7) == 0 ? 1 : 0;
        GBakeCounts.Filled += !byFrame && idle < cost;
        lastPictures = 0;
        for (INT i = 0; i < pictures; i++)
            if (const QWORD next = pick())
                lastPictures += bake(next);
        // the id pictures for the seen triangles take what idle time the node pictures left, and a little of every eighth
        // frame when there is none. EDAY_SEEN_BUDGET_MS=n: so much every frame (for a quick bake in the emulator)
        static const DWORD fixed = std::getenv("EDAY_SEEN_BUDGET_MS") ? static_cast<DWORD>(std::atoi(std::getenv("EDAY_SEEN_BUDGET_MS"))) * 1000u : 0u;
        const QWORD left = idle > lastPictures ? idle - lastPictures : 0;
        const DWORD budget = fixed ? fixed : left >= 6000 ? static_cast<DWORD>(std::min<QWORD>(left - 2000, 30000)) : (frames & 7) == 0 ? 3000u : 0u;
        lastPictures += SeenTrianglesStep(scene, view, budget);
    }
    SeenTrianglesFrame(const_cast<FScene&>(scene), view);
    if (++GBakeCounts.Frames >= 600) {
        size_t done = 0;
        for (const auto& entry : GBakedNodes)
            done += entry.second.bDone || entry.second.By != entry.first;
        SaveBaked(false);
        std::fprintf(stderr, "baked visibility in 600 frames: %u path nodes, %u with their pictures, %u pictures drawn (%.1f ms each), %u things known; hidden by it %u a frame in %u frames, unknown to the nodes %u a frame, %u frames with pictures in a hurry, floors left alone %u a frame, %u frames this thread filled\n",
                     static_cast<unsigned>(GBakedNodes.size()), static_cast<unsigned>(done), static_cast<unsigned>(GBakeCounts.Pictures),
                     GBakeCounts.Pictures ? GBakeCounts.Micros / 1000. / GBakeCounts.Pictures : 0., static_cast<unsigned>(GThingKeys.size()),
                     static_cast<unsigned>(GBakeCounts.With ? GBakeCounts.Hidden / GBakeCounts.With : 0), static_cast<unsigned>(GBakeCounts.With),
                     static_cast<unsigned>(GBakeCounts.With ? GBakeCounts.Unknown / GBakeCounts.With : 0), static_cast<unsigned>(GBakeCounts.Hurried),
                     static_cast<unsigned>(GBakeCounts.With ? GBakeCounts.Floors / GBakeCounts.With : 0), static_cast<unsigned>(GBakeCounts.Filled));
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
        const auto by = GBakedNodes.find(entry.second.By);
        if (by == GBakedNodes.end() || !by->second.bDone) {
            ForgetUnseen();
            GAround.bValid = 0;
            return;
        }
        around.push_back(entry.second.By);
    }
    if (around.empty()) {
        ForgetUnseen();
        GAround.bValid = 0;
        return;
    }
    std::sort(around.begin(), around.end());
    around.erase(std::unique(around.begin(), around.end()), around.end());
    if (!GAround.bValid || around != GAround.Nodes) {
        GAround.Nodes = around;
        AskAround();
        // (for the streamer: every thing of the scene these nodes know and did not see, in view or not)
        std::unordered_set<QWORD> unseen;
        for (INT i = 0; i < Scene->Primitives.Num(); i++) {
            const FPrimitiveSceneInfo* const primitive = Scene->Primitives(i);
            if (!primitive || !primitive->bStatic)
                continue;
            const FBoxSphereBounds& bounds = primitive->Bounds;
            if (bounds.BoxExtent.Z * 6.f < std::max(bounds.BoxExtent.X, bounds.BoxExtent.Y))
                continue;
            if (AskThing(ThingKey(bounds)) == ThingHidden)
                unseen.insert(PlaceKey(bounds.Origin));
        }
        const std::lock_guard<std::mutex> guard(GUnseenLock);
        GUnseenPlaces.swap(unseen);
        GUnseenVersion.fetch_add(1, std::memory_order_release);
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
        const BYTE said = AskThing(ThingKey(bounds));
        if (said == ThingUnknown) {
            unknown++;
        } else if (said == ThingHidden) {
            HidePrimitive(view, *it, 1);
            GBakeCounts.Hidden++;
        }
    }
    GBakeCounts.Unknown += unknown;
    GBakeCounts.With++;
    // things the nodes do not know: their pictures are drawn again, the nearest first (not the package's: those things are drawn)
    if (unknown)
        for (const QWORD key : around)
            if (FBakedNode& node = GBakedNodes[key]; !node.bShipped)
                node.bStale = true;
}

// the frame's own occlusion picture costs the rendering thread the same whatever it hides. behind the baked visibility that is a
// lot in a prison's cells and next to nothing in an open street, so it has to earn its time: when what it hid would have cost less
// than it did a few times in a row, it is left out for a while and tried again. left out, it hides nothing: all is drawn.
// what a hidden thing would have cost is the console's: 60 us a draw over its threads, 50 us a thousand indices.
// EDAY_OCCLUSION_ALWAYS=1: every frame
namespace {
struct {
    QWORD RestUntil = 0;             // left out until then, in microseconds: a time, so that it is as short at a low frame rate
    INT Poor = 0;                    // pictures in a row that did not pay
    DWORD Drawn = 0, Left = 0, Frames = 0;
    DOUBLE Cost = 0., Worth = 0.;    // microseconds since the last line
} GOcclusionPays;
constexpr INT PoorPictures = 4;
constexpr QWORD RestMicros = 500000;

DOUBLE WorthOf(const FViewInfo& view, const FPrimitiveSceneInfo& primitive, INT id)
{
    const FPrimitiveViewRelevance& relevance = view.PrimitiveViewRelevanceMap(id);
    DOUBLE worth = 0.;
    if (relevance.bStaticRelevance)
        for (INT i = 0; i < primitive.StaticMeshes.Num(); i++)
            if (const FStaticMesh* const mesh = primitive.StaticMeshes(i); view.StaticMeshVisibilityMap.IsSet(mesh->Id))
                worth += 60. + mesh->NumPrimitives * 0.15;
    // (a character: a few draws of some thousand triangles, and its skinning)
    if (relevance.bDynamicRelevance)
        worth += 600.;
    return worth;
}
}

void FSceneRenderer::HideOccluded(FViewInfo& view)
{
    CENSUS_SCOPE("render/occlusion", "primitives, whole");
    HideByBakedVisibility(view);
    static const bool always = std::getenv("EDAY_OCCLUSION_ALWAYS") != nullptr;
    if (++GOcclusionPays.Frames % 1800 == 0) {
        std::fprintf(stderr, "occlusion picture in 1800 frames: drawn in %u, left out in %u; %.2f ms each, what it hid was worth %.2f ms each\n",
                     static_cast<unsigned>(GOcclusionPays.Drawn), static_cast<unsigned>(GOcclusionPays.Left), GOcclusionPays.Cost / 1000. / std::max<DWORD>(GOcclusionPays.Drawn, 1),
                     GOcclusionPays.Worth / 1000. / std::max<DWORD>(GOcclusionPays.Drawn, 1));
        GOcclusionPays.Drawn = GOcclusionPays.Left = 0;
        GOcclusionPays.Cost = GOcclusionPays.Worth = 0.;
    }
    if (!always && sceKernelGetProcessTimeWide() < GOcclusionPays.RestUntil) {
        GOcclusionPays.Left++;
        bHasOccluders = 0;
        if (view.State)
            static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State))->OccludedPrimitives.Empty();
        return;
    }
    const QWORD start = sceKernelGetProcessTimeWide();
    DOUBLE worth = 0.;
    bHasOccluders = DrawOccluders(view, *Scene);
    if (view.State)
        static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State))->OccludedPrimitives.Empty();
    // (with nothing that hides there is nothing to test, and the time it took to find that out counts as any other.
    // HidePrimitive clears the bit the iterator stands on)
    for (FSetBitIterator it(view.PrimitiveFrustumMap); bHasOccluders && it; ++it) {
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
            worth += WorthOf(view, *primitive, *it);
            HidePrimitive(view, *it, 1);
            CENSUS_ADD("render/occlusion", "primitives hidden", 1);
        }
    }
    const DOUBLE cost = static_cast<DOUBLE>(sceKernelGetProcessTimeWide() - start);
    GOcclusionPays.Drawn++;
    GOcclusionPays.Cost += cost;
    GOcclusionPays.Worth += worth;
    GOcclusionPays.Poor = worth < cost ? GOcclusionPays.Poor + 1 : 0;
    if (GOcclusionPays.Poor >= PoorPictures) {
        // (one good picture after the rest and it is drawn every frame again)
        GOcclusionPays.Poor = PoorPictures - 1;
        GOcclusionPays.RestUntil = sceKernelGetProcessTimeWide() + RestMicros;
    }
}
#endif

// the texture streamer's question (the game thread): is the thing whose bounds have this middle and radius one that the nodes
// around the camera did not see. never for one near the camera, as the hiding itself leaves those
UBOOL IsUnseenByBakedNodes(const FVector& center, FLOAT radius, const FVector& viewOrigin)
{
#if defined(__vita__)
    static const UBOOL bOff = std::getenv("EDAY_STREAM_UNSEEN") != nullptr;
    if (bOff)
        return 0;
    const FLOAT reach = radius + KeepNear;
    if (DistanceSquaredTo(center, viewOrigin) < reach * reach)
        return 0;
    GUnseenAsked.fetch_add(1, std::memory_order_relaxed);
    // (the asking thread's own copy, taken anew when the set changed: a lock for every instance would cost the game thread)
    static std::unordered_set<QWORD> mine;
    static DWORD have = 0;
    if (const DWORD now = GUnseenVersion.load(std::memory_order_acquire); now != have) {
        const std::lock_guard<std::mutex> guard(GUnseenLock);
        mine = GUnseenPlaces;
        have = GUnseenVersion.load(std::memory_order_relaxed);
    }
    if (mine.empty() || !mine.count(PlaceKey(center)))
        return 0;
    GUnseenPassed.fetch_add(1, std::memory_order_relaxed);
    return 1;
#else
    return 0;
#endif
}
// (for the streamer's line: instances asked about and passed over since the last call)
void TakeUnseenCounts(DWORD& asked, DWORD& passed)
{
#if defined(__vita__)
    asked = GUnseenAsked.exchange(0);
    passed = GUnseenPassed.exchange(0);
#else
    asked = passed = 0;
#endif
}
