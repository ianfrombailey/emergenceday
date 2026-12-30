// what each view of a frame sees: the primitives in its frustum, their meshes and lights, the fog and the movement since the last frame.
#include "PortCensus.h"
#include "PortStages.h"
#include "UnScenePrivate.h"
#include "UnDrawingPolicy.h"

#include <algorithm>
#include <cmath>

// what GetLightType gives
enum { LIGHTTYPE_Sky = 0, LIGHTTYPE_Directional = 1, LIGHTTYPE_Point = 2, LIGHTTYPE_Spot = 3 };

UBOOL FSceneRenderer::AddVisiblePrimitive(FViewInfo& view, const FPrimitiveSceneInfo* primitive, UBOOL bFirstView)
{
    FPrimitiveSceneProxy* const proxy = primitive->Proxy;
    FPrimitiveViewRelevance& relevance = view.PrimitiveViewRelevanceMap(primitive->Id);
    relevance = proxy->GetViewRelevance(&view);

    if (relevance.bDynamicRelevance) {
        view.VisibleDynamicPrimitives.AddItem(primitive);
        proxy->PreRenderView(&view, bFirstView);
        view.NumVisibleDynamicPrimitives++;
    }
    if (relevance.bStaticRelevance) {
        FLOAT distanceSquared = 0.f;
        if (view.ViewOriginW > 0.f) {
            const FVector& origin = primitive->Bounds.Origin;
            const FLOAT x = origin.X - view.ViewOrigin.X, y = origin.Y - view.ViewOrigin.Y, z = origin.Z - view.ViewOrigin.Z;
            distanceSquared = y * y + x * x + z * z;
        }
        for (INT i = 0; i < primitive->StaticMeshes.Num(); i++) {
            const FStaticMesh* const mesh = primitive->StaticMeshes(i);
            if (mesh->MinDrawDistanceSquared <= distanceSquared && distanceSquared < mesh->MaxDrawDistanceSquared) {
                view.StaticMeshVisibilityMap.Set(mesh->Id);
                view.NumVisibleStaticMeshes++;
            }
        }
    }
    if (relevance.bDecalRelevance)
        view.VisibleDecalPrimitives[proxy->GetDepthPriorityGroup(&view)].AddItem(primitive);
    if (relevance.bTranslucentRelevance) {
        FTranslucentPrimitiveSet& set = view.TranslucentPrimitives[proxy->GetDepthPriorityGroup(&view)];
        const FVector& origin = primitive->Bounds.Origin;
        const FMatrix& m = view.ViewMatrix;
        const FLOAT depth = m.YPlane.Z * origin.Y + m.XPlane.Z * origin.X + m.ZPlane.Z * origin.Z + m.WPlane.Z;
        (relevance.bUsesSceneColor ? set.SceneColorPrimitives : set.Primitives).AddItem({primitive, depth});
        if (relevance.bDistortionRelevance)
            view.DistortionPrimitives[proxy->GetDepthPriorityGroup(&view)].AddItem(primitive);
    }

    if (!relevance.IsRelevant() && !relevance.bDecalRelevance)
        return 0;
    for (const FLightPrimitiveInteraction* interaction = primitive->LightList; interaction; interaction = interaction->NextLight) {
        const BYTE lightType = interaction->Light->LightType;
        if (!(relevance.bForceDirectionalLight && lightType == LIGHTTYPE_Directional) && (interaction->bLightMapped || lightType == LIGHTTYPE_Sky))
            continue;
        FVisibleLightInfo& light = view.VisibleLightInfos(interaction->LightId);
        for (DWORD group = 0; group < 4; group++) {
            if (!relevance.GetDPG(group))
                continue;
            light.DPGInfo[group].NumVisiblePrimitives++;
            if (relevance.bDynamicRelevance)
                light.DPGInfo[group].VisibleDynamicPrimitives.AddItem(primitive);
        }
    }
    return 1;
}

static void SetModulatedShadowsVisible(FViewInfo& view, const FLightSceneInfo* light)
{
    for (FVisibleLightDPGInfo& info : view.VisibleLightInfos(light->Id).DPGInfo)
        info.bHasVisibleModulatedPrimitives = 1;
}

// 825d66a8, the farthest first
static void SortPrimitives(TArray<FSortedPrimitive>& primitives)
{
    if (primitives.Num() > 1)
        Sort(&primitives(0), primitives.Num(), [](const FSortedPrimitive& a, const FSortedPrimitive& b) { return a.SortKey < b.SortKey ? 1 : -1; });
}

// 825d9230
void FSceneRenderer::InitFog()
{
    for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++) {
        FViewInfo& view = Views(viewIndex);
        if (!(view.Family->ShowFlags & SHOW_Fog))
            continue;

        // from the layer below the camera down to the lowest, then the others from the highest down
        INT order[4];
        INT count = 0;
        for (INT i = std::min(Scene->HeightFogs.Num(), 4) - 1; i >= 0; i--) {
            if (Scene->HeightFogs(i).Height > view.ViewOrigin.Z) {
                for (INT k = 0; k <= i; k++)
                    order[count++] = k;
                break;
            }
            order[count++] = i;
        }

        for (INT i = 0; i < count; i++) {
            const INT index = order[i];
            const FHeightFogSceneInfo& layer = Scene->HeightFogs(index);
            // (a density of 1 has no logarithm)
            view.Fog.DistanceScale[i] = static_cast<FLOAT>(std::log(static_cast<double>(std::max(1.f - layer.Density, 1.e-6f)))) / static_cast<FLOAT>(std::log(2.0));
            view.Fog.MinHeight[i] = index + 1 < count ? Scene->HeightFogs(index + 1).Height : -262144.f;
            view.Fog.MaxHeight[i] = layer.Height;
            const FLOAT scale = 1.f / static_cast<FLOAT>(std::log(0.5));
            view.Fog.InScattering[i] = {layer.LightColor.R * scale, layer.LightColor.G * scale, layer.LightColor.B * scale, layer.LightColor.A * scale};
            view.Fog.ExtinctionDistance[i] = layer.ExtinctionDistance;
            view.Fog.StartDistance[i] = -layer.StartDistance >= 0.f ? 0.f : layer.StartDistance;
        }
    }
}

void FSceneRenderViewState::ResetPreviousMatrices(const FSceneView& view)
{
    PrevProjectionMatrix = PendingPrevProjectionMatrix = view.ProjectionMatrix;
    PrevViewMatrix = PendingPrevViewMatrix = view.ViewMatrix;
    LastRenderTime = view.Family->CurrentTime;
    MotionBlurTimeScale = 1.f;
}

static FLOAT DotAxes(const FPlane& a, const FPlane& b) { return a.Y * b.Y + a.X * b.X + a.Z * b.Z; }

void FSceneRenderer::InitPreviousMatrices(FViewInfo& view) const
{
    view.bIgnoreLastFrameOcclusion = 0;
    view.bGammaCorrected = 0;
    auto* const state = static_cast<FSceneRenderViewState*>(const_cast<FSceneViewState*>(view.State));
    if (!state || !view.bNeedsVelocities)
        return;

    const FLOAT deltaTime = view.Family->CurrentTime - state->LastRenderTime;
    if (deltaTime < -0.0001f || state->LastRenderTime < 0.0001f)
        state->ResetPreviousMatrices(view);
    else if (deltaTime > 0.0001f) {
        state->PrevViewMatrix = state->PendingPrevViewMatrix;
        state->PrevProjectionMatrix = state->PendingPrevProjectionMatrix;
        state->PendingPrevProjectionMatrix = view.ProjectionMatrix;
        state->PendingPrevViewMatrix = view.ViewMatrix;
        state->LastRenderTime = view.Family->CurrentTime;
        state->MotionBlurTimeScale = 1.f / (deltaTime * 30.f);
    }

    // a cut of the camera: nothing of the last frame counts
    const FMatrix& now = view.ViewMatrix;
    const FMatrix& last = state->PrevViewMatrix;
    const FLOAT minCosine = static_cast<FLOAT>(std::cos(view.MotionBlurRotationThreshold * (3.14159265358979323846 / 180.0)));
    const FLOAT x = now.WPlane.X - last.WPlane.X, y = now.WPlane.Y - last.WPlane.Y, z = now.WPlane.Z - last.WPlane.Z;
    if (DotAxes(now.XPlane, last.XPlane) < minCosine || DotAxes(now.YPlane, last.YPlane) < minCosine || DotAxes(now.ZPlane, last.ZPlane) < minCosine ||
        std::sqrt(y * y + x * x + z * z) > view.MotionBlurTranslationThreshold) {
        state->ResetPreviousMatrices(view);
        view.bIgnoreLastFrameOcclusion = 1;
    }
    view.PrevViewProjectionMatrix = state->PrevViewMatrix * state->PrevProjectionMatrix;
}

// 82551d40
void FSceneRenderer::InitViews()
{
    CENSUS_SCOPE("render/visibility", "views set up");
    for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++) {
        FViewInfo& view = Views(viewIndex);
        for (INT i = 0; i < view.DynamicResources.Num(); i++)
            view.DynamicResources(i)->InitPrimitiveResource();

        view.PrimitiveVisibilityMap.Init(1, Scene->Primitives.Num());
        view.PrimitiveFrustumMap.Init(0, Scene->Primitives.Num());
        view.StaticMeshVisibilityMap.Init(0, Scene->StaticMeshes.Num());
        view.StaticMeshOccluderMap.Init(0, Scene->StaticMeshes.Num());
        view.StaticMeshVelocityMap.Init(0, Scene->StaticMeshes.Num());
        view.VisibleLightInfos.Empty(Scene->Lights.Num());
        for (INT i = 0; i < Scene->Lights.Num(); i++)
            view.VisibleLightInfos.AddItem(FVisibleLightInfo());
        view.PrimitiveViewRelevanceMap.Empty(Scene->Primitives.Num());
        view.PrimitiveViewRelevanceMap.AddZeroed(Scene->Primitives.Num());

        for (INT i = 0; i < view.HiddenPrimitives.Num(); i++)
            view.PrimitiveVisibilityMap.Clear(view.HiddenPrimitives(i)->Id);
    }

    {
        CENSUS_SCOPE("render/visibility", "primitives held against the frustum");
#if defined(__vita__)
        STAGE_SCOPE("views: primitives held against the frustum");
        for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++) {
            FViewInfo& view = Views(viewIndex);
            // (EDAY_HIDE_AFTER=1: everything in the frustum is set up first and what the bake hides is taken out again)
            static const UBOOL bAfter = std::getenv("EDAY_HIDE_AFTER") != nullptr;
            const UBOOL bBaked = AsksBakedVisibility(view), bAsks = bBaked && !bAfter;
            for (FSetBitIterator it = Scene->Primitives.Iterate(); it; ++it) {
                const FScene::FPlace& place = Scene->Places(*it);
                if (view.PrimitiveVisibilityMap.IsSet(*it) && view.ViewFrustum.IntersectBox(place.Origin, place.Extent)) {
                    const FPrimitiveSceneInfo* const primitive = Scene->Primitives(*it);
                    if (!(bAsks && IsHiddenByBake(view, primitive, place)) && AddVisiblePrimitive(view, primitive, viewIndex == 0)) {
                        view.PrimitiveFrustumMap.Set(*it);
                        continue;
                    }
                }
                view.PrimitiveVisibilityMap.Clear(*it);
            }
            for (FSetBitIterator it(view.PrimitiveFrustumMap); bBaked && bAfter && it; ++it)
                if (IsHiddenByBake(view, Scene->Primitives(*it), Scene->Places(*it)))
                    HidePrimitive(view, *it, 1);
        }
#else
        for (FSetBitIterator it = Scene->Primitives.Iterate(); it; ++it) {
            const FPrimitiveSceneInfo* const primitive = Scene->Primitives(*it);
            for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++) {
                FViewInfo& view = Views(viewIndex);
                if (view.PrimitiveVisibilityMap.IsSet(*it) && view.ViewFrustum.IntersectBox(primitive->Bounds.Origin, primitive->Bounds.BoxExtent) &&
                    AddVisiblePrimitive(view, primitive, viewIndex == 0)) {
                    view.PrimitiveVisibilityMap.Set(*it);
                    view.PrimitiveFrustumMap.Set(*it);
                } else {
                    view.PrimitiveVisibilityMap.Clear(*it);
                    view.PrimitiveFrustumMap.Clear(*it);
                }
            }
        }
#endif
    }

#if defined(__vita__)
    // (before the shadows, which need less for a thing that is not seen)
    {
        STAGE_SCOPE("views: hidden things looked for");
        for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++)
            HideOccluded(Views(viewIndex));
    }
#endif

    for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* const light = Scene->Lights(*it);
        if (light->LightShadowMode != LightShadow_Modulate)
            continue;
        for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++) {
            FViewInfo& view = Views(viewIndex);
            if (light->LightType == LIGHTTYPE_Directional ||
                ((light->LightType == LIGHTTYPE_Point || light->LightType == LIGHTTYPE_Spot) &&
                 IntersectSphere(view.ViewFrustum, light->Origin, light->GetRadius())))
                SetModulatedShadowsVisible(view, light);
        }
    }

    for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++)
        for (FTranslucentPrimitiveSet& set : Views(viewIndex).TranslucentPrimitives)
            SortPrimitives(set.Primitives);

    if (ViewFamily.ShowFlags & SHOW_DynamicShadows) {
        CENSUS_SCOPE("render/visibility", "shadows set up");
        STAGE_SCOPE("views: shadows set up");
        InitDynamicShadows();
    }
#if defined(__vita__)
    HideOccludedShadows();
    if (Views.Num() == 1)
        LevelBakeStep(*Scene, Views(0));
#endif
    InitFog();
    for (INT viewIndex = 0; viewIndex < Views.Num(); viewIndex++)
        InitPreviousMatrices(Views(viewIndex));
}
