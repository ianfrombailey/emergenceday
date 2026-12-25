// the decals of a frame. they lie on what is drawn already, so the depth is only read.
#include "PortCensus.h"
#include "UnScenePrivate.h"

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
        const FViewInfo& view = Views(i);
        SetViewport(view);
        bDrawn |= DrawDecals(view.VisibleDecalPrimitives[depthPriorityGroup], Context, view, static_cast<BYTE>(depthPriorityGroup), bTranslucentReceiverPass, bPreFog);
    }
    return bDrawn;
}
