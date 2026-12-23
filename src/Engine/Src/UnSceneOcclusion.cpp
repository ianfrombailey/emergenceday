// what is hidden behind other things: each box is drawn against the depth and its pixels are counted.
#include "UnScenePrivate.h"
#include "UnShaderGlobal.h"
#include "UnTerrainRender.h"

#include <cmath>

DWORD RHIGetOcclusionQueryResult(FRHIResource*) { NOT_PORTED(0x825a4300); }
FOcclusionQueryRHIRef RHICreateOcclusionQuery() { NOT_PORTED(0x822301f8); }
void RHIBeginOcclusionQuery(FCommandContextRHI*, FRHIResource*) { NOT_PORTED(0x822304a0); }
void RHIEndOcclusionQuery(FCommandContextRHI*, FRHIResource*) { NOT_PORTED(0x822304a0); }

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
