// the view as the rendering thread fills it.
#include "UnScenePrivate.h"

// 82550968
FViewInfo::FViewInfo(const FSceneView& view) : FSceneView(view), TranslucentMeshGroups(0), Fog(GNoFog)
{
    PrevViewProjectionMatrix = MatrixIdentity;
    MotionBlurAmount = 1.f;
    MotionBlurMaxVelocity = 1.f;
    if (!PostProcessChain)
        return;

    for (INT i = 0; i < PostProcessChain->Effects.Num(); i++) {
        UPostProcessEffect* const effect = PostProcessChain->Effects(i);
        if (!(view.Family->ShowFlags & SHOW_PostProcess) || !(view.Family->ShowFlags & SHOW_Editor ? effect->bShowInEditor : effect->bShowInGame))
            continue;
        FPostProcessSceneProxy* const proxy = effect->CreateSceneProxy(effect->bUseWorldSettings ? PostProcessSettings : nullptr);
        if (!proxy)
            continue;
        PostProcessSceneProxies.AddItem(proxy);
        if (!bNeedsVelocities) {
            FMotionBlurParameters parameters{MotionBlurAmount, MotionBlurMaxVelocity, MotionBlurRotationThreshold, MotionBlurTranslationThreshold};
            bNeedsVelocities = proxy->RequiresVelocities(parameters) != 0;
            MotionBlurAmount = parameters.Amount;
            MotionBlurMaxVelocity = parameters.MaxVelocity;
            MotionBlurRotationThreshold = parameters.RotationThreshold;
            MotionBlurTranslationThreshold = parameters.TranslationThreshold;
        }
    }
    FPostProcessSceneProxy* last = nullptr;
    for (INT i = 0; i < PostProcessSceneProxies.Num(); i++)
        if (PostProcessSceneProxies(i)->DepthPriorityGroup == 4) // behind all depth groups of the world
            last = PostProcessSceneProxies(i);
    if (last)
        last->bTerminatesPostProcessChain = 1;
}
// 82550460
FViewInfo::FViewInfo(const FSceneViewFamily* family, FSceneViewStateInterface* state, FSynchronizedActorVisibilityHistory* visibility, AActor* viewActor,
                     const UPostProcessChain* chain, const FPostProcessSettings* settings, FViewElementDrawer* drawer, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY,
                     const FMatrix& view, const FMatrix& projection, const FLinearColor& background, const FLinearColor& overlay, const FLinearColor& colorScale,
                     const TArray<const FPrimitiveSceneInfo*>& hidden)
    : FSceneView(family, state, visibility, viewActor, chain, settings, drawer, x, y, sizeX, sizeY, view, projection, background, overlay, colorScale, hidden),
      TranslucentMeshGroups(0), Fog(GNoFog)
{
    PrevViewProjectionMatrix = MatrixIdentity;
    MotionBlurAmount = 1.f;
    MotionBlurMaxVelocity = 1.f;
}
// 825511d8
FViewInfo::~FViewInfo()
{
    for (INT i = 0; i < DynamicResources.Num(); i++)
        delete DynamicResources(i);
    for (INT i = 0; i < PostProcessSceneProxies.Num(); i++)
        delete PostProcessSceneProxies(i);
    for (const TArray<FViewMeshElement*>& elements : MeshElements)
        for (INT i = 0; i < elements.Num(); i++)
            delete elements(i);
}
