// the first passes of a depth group: the depth of what hides a lot, then every opaque mesh with what it shows without a light.
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"

#include <cmath>

// 82557338
UBOOL DrawViewElementsEmissive(FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup)
{
    const TArray<FViewMeshElement*>& elements = view.MeshElements[depthPriorityGroup];
    for (INT i = 0; i < elements.Num(); i++) {
        const FViewMeshElement& mesh = *elements(i);
        const INT sides = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 2 : 1;
        for (INT backFace = 0; backFace < sides; backFace++)
            FEmissiveDrawingPolicyFactory::DrawDynamicMesh(context, view, {}, mesh, backFace, 0, nullptr, mesh.HitProxyId);
    }
    return elements.Num() != 0;
}

using FEmissiveDrawer = TDynamicPrimitiveDrawer<FEmissiveDrawingPolicyFactory>;
static UBOOL DrawDynamicPrimitives(FEmissiveDrawer& drawer, const FViewInfo& view, DWORD depthPriorityGroup)
{
    for (INT i = 0; i < view.VisibleDynamicPrimitives.Num(); i++) {
        const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(i);
        if (view.PrimitiveVisibilityMap.IsSet(primitive->Id) && view.PrimitiveViewRelevanceMap(primitive->Id).GetDPG(depthPriorityGroup)) {
            drawer.SetPrimitive(primitive);
            primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
        }
    }
    return drawer.HasDrawn();
}
// 82554588
UBOOL FSceneRenderer::RenderEmissive(DWORD depthPriorityGroup)
{
    RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
    RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());

    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        const FSceneDepthPriorityGroup& group = Scene->DepthPriorityGroups[depthPriorityGroup];
        SetViewport(view);
        if (depthPriorityGroup == SDPG_World)
            RHIAddSampleOffset();

        drawn |= group.EmissiveDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
        drawn |= group.EmissiveVertexLightMapDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
        drawn |= group.EmissiveLightMapTextureDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
        // the lines of a drawer come at the end of its scope
        FEmissiveDrawer drawer(Context, view, depthPriorityGroup, {}, 1);
        drawn |= DrawDynamicPrimitives(drawer, view, depthPriorityGroup);
        drawn |= DrawViewElementsEmissive(Context, view, depthPriorityGroup);
        drawn |= view.BatchedElements[depthPriorityGroup].Draw(Context, view.ViewProjectionMatrix, static_cast<INT>(view.SizeX), static_cast<INT>(view.SizeY), 0, 1.f);

        // the depth of what is held in front of the view, so that the world behind it is not lit
        if (depthPriorityGroup == SDPG_World) {
            RHISetColorWriteEnable(Context, 0);
            drawn |= Scene->DepthPriorityGroups[SDPG_Foreground].EmissiveDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
            FEmissiveDrawer foregroundDrawer(Context, view, SDPG_Foreground, {}, 1);
            drawn |= DrawDynamicPrimitives(foregroundDrawer, view, SDPG_Foreground);
            RHISetColorWriteEnable(Context, 1);
        }
    }
    return drawn;
}

// a primitive that moves by itself is drawn with its velocity later
static UBOOL HasOwnVelocity(const FViewInfo& view, const FPrimitiveSceneInfo* primitive)
{
    const UPrimitiveComponent* component = primitive->Component;
    return view.bNeedsVelocities && !primitive->bStatic &&
           (std::fabs(component->MotionBlurScale - 1.f) > 0.0001f || !IsSameMatrix(component->LocalToWorld, component->PreviousLocalToWorld));
}
// 82553ea0
UBOOL FSceneRenderer::RenderDepth(DWORD depthPriorityGroup, UBOOL bDrawOccluders)
{
    if (!GUseTiledRendering || depthPriorityGroup != SDPG_World)
        RHISetRenderTargets(GDirect3DDevice, GVelocitySurface, GSceneDepthSurface);
    if (bDrawOccluders && GUseLastFrameOcclusion) {
        for (INT i = 0; i < Views.Num(); i++)
            ReadOcclusionResults(Views(i));
        GOcclusionQueryPool.NumUsed = 0;
    }

    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        FViewInfo& view = Views(i);
        SetViewport(view);
        if (depthPriorityGroup == SDPG_World)
            RHIAddSampleOffset();
        if (bDrawOccluders || depthPriorityGroup == SDPG_World || depthPriorityGroup == SDPG_Foreground)
            RHIClear(Context, 0, {0.f, 0.f, 0.f, 1.f}, 1, 1.f, 1, 0);
        RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
        RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());
        if (!bDrawOccluders)
            continue;

        for (INT j = 0; j < Scene->StaticMeshes.Num(); j++) {
            const FStaticMesh* mesh = Scene->StaticMeshes(j);
            if (mesh && view.StaticMeshVisibilityMap.IsSet(j) && mesh->PrimitiveSceneInfo->bUseAsOccluder && !view.IsOccluded(mesh->PrimitiveSceneInfo))
                view.StaticMeshOccluderMap.Set(j);
        }
        drawn |= Scene->DepthPriorityGroups[depthPriorityGroup].DepthDrawList.DrawVisible(Context, view, view.StaticMeshOccluderMap);
        {
            TDynamicPrimitiveDrawer<FDepthDrawingPolicyFactory> drawer(Context, view, depthPriorityGroup, {}, 1);
            for (INT j = 0; j < view.VisibleDynamicPrimitives.Num(); j++) {
                const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(j);
                if (!HasOwnVelocity(view, primitive) && view.PrimitiveViewRelevanceMap(primitive->Id).GetDPG(depthPriorityGroup) && primitive->bUseAsOccluder &&
                    !view.IsOccluded(primitive)) {
                    drawer.SetPrimitive(primitive);
                    primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
                }
            }
            drawn |= drawer.HasDrawn();
        }
        BeginOcclusionTests(view);
    }
    return drawn;
}
