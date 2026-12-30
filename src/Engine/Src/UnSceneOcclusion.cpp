// what is hidden behind other things: each box is drawn against the depth and its pixels are counted.
#include "UnScenePrivate.h"
#include "UnShaderGlobal.h"
#include "UnTerrainRender.h"

#include <algorithm>
#include <cmath>

#if defined(__vita__)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <psp2/kernel/processmgr.h>

#include "PortCensus.h"
#include "PortOcclusion.h"
#include "UnMaterial.h"
#endif

#if defined(__vita__)
void GetOwnRange(const FStaticMesh& mesh, FMeshElement& own); // UnLevelBake.cpp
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
        GetOwnRange(sceneMesh, mesh);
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
            // (the shadow of a thing in view stays: the picture is left out for a second at a time, and the thing's shadow would come and
            // go with it, a disc on the ground in its place)
            if (!shadow.bPreShadow && shadow.SubjectSceneInfo && view.PrimitiveVisibilityMap.IsSet(shadow.SubjectSceneInfo->Id))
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

// the frame's own occlusion picture costs the rendering thread the same whatever it hides. behind the baked visibility that is a
// lot in a prison's cells and next to nothing in an open street, so it has to earn its time: when what it hid would have cost less
// than it did a few times in a row, it is left out for a while and tried again. left out, it hides nothing: all is drawn.
// what a hidden thing would have cost is the console's: 60 us a draw over its threads, 50 us a thousand indices.
// EDAY_OCCLUSION_ALWAYS=1: every frame
namespace {
struct {
    QWORD RestUntil = 0;             // left out until then, in microseconds: a time, so that it is as short at a low frame rate
    QWORD Rest = 0;                  // the last one; each that a poor picture follows is twice as long
    INT Poor = 0;                    // pictures in a row that did not pay
    DWORD Drawn = 0, Left = 0, Frames = 0;
    DOUBLE Cost = 0., Worth = 0.;    // microseconds since the last line
} GOcclusionPays;
constexpr INT PoorPictures = 4;
constexpr QWORD RestMicros = 500000, LongestRest = 2000000;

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
        GOcclusionPays.Rest = std::clamp(GOcclusionPays.Rest * 2, RestMicros, LongestRest);
        GOcclusionPays.RestUntil = sceKernelGetProcessTimeWide() + GOcclusionPays.Rest;
    } else if (!GOcclusionPays.Poor) {
        GOcclusionPays.Rest = 0;
    }
}
#endif
