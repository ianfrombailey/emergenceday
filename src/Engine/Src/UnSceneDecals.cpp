// the decals of a frame. they lie on what is drawn already, so the depth is only read.
#include "PortCensus.h"
#include "UnScenePrivate.h"

#include <algorithm>
#include <cstdlib>

// 825d99f0
static UBOOL DrawDecals(const TArray<const FPrimitiveSceneInfo*>& primitives, FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup,
                        UBOOL bTranslucentReceiverPass, UBOOL bPreFog)
{
    if (!primitives.Num())
        return 0;
    TDynamicPrimitiveDrawer<FEmissiveDrawingPolicyFactory> opaqueDrawer(context, view, depthPriorityGroup, {}, bPreFog);
    TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> translucentDrawer(context, view, depthPriorityGroup, {}, bPreFog);
    for (INT i = 0; i < primitives.Num(); i++) {
        const FPrimitiveSceneInfo* const primitive = primitives(i);
        if (!view.PrimitiveVisibilityMap.IsSet(primitive->Id))
            continue;
        opaqueDrawer.SetPrimitive(primitive);
        translucentDrawer.SetPrimitive(primitive);
        const UBOOL bTranslucentReceiver = view.PrimitiveViewRelevanceMap(primitive->Id).bTranslucentRelevance;
        if ((bTranslucentReceiverPass != 0) == (bTranslucentReceiver != 0))
            primitive->Proxy->DrawDecalElements(context, &opaqueDrawer, &translucentDrawer, &view, depthPriorityGroup, bTranslucentReceiverPass);
    }
    return opaqueDrawer.HasDrawn() || translucentDrawer.HasDrawn();
}

// 825d9b50
UBOOL FSceneRenderer::RenderDecals(DWORD depthPriorityGroup, UBOOL bTranslucentReceiverPass, UBOOL bPreFog)
{
    CENSUS_SCOPE("render/pass", "decals");
    UBOOL bHasDecals = 0;
    for (INT i = 0; i < Views.Num(); i++)
        bHasDecals |= Views(i).VisibleDecalPrimitives[depthPriorityGroup].Num() > 0;
    if (!bHasDecals)
        return 0;

    RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
    UBOOL bDrawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        FViewInfo& view = Views(i);
        SetViewport(view);
#if defined(__vita__)
        // port: a decal lies on the whole mesh, and what is drawn under it may be a thinned level of detail that is up to 0.25% of
        // the distance nearer. so decals are pulled that much toward the camera, by the part of the depth that goes with 1 / w.
        // EDAY_DECAL_PULL=n: in thousandths of the distance, 0 for none
        static const FLOAT pull = std::clamp((std::getenv("EDAY_DECAL_PULL") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_DECAL_PULL"))) : 4.f) * 0.001f, 0.f, 0.1f);
        const FLOAT depth = view.ViewProjectionMatrix.WPlane.Z;
        if (view.ViewOriginW > 0.f)
            view.ViewProjectionMatrix.WPlane.Z += view.ProjectionMatrix.WPlane.Z * pull / (1.f - pull);
#endif
        bDrawn |= DrawDecals(view.VisibleDecalPrimitives[depthPriorityGroup], Context, view, static_cast<BYTE>(depthPriorityGroup), bTranslucentReceiverPass, bPreFog);
#if defined(__vita__)
        view.ViewProjectionMatrix.WPlane.Z = depth;
#endif
    }
    return bDrawn;
}
