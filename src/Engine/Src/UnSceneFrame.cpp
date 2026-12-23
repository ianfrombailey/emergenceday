// the order in which the parts of a frame are drawn.
#include "UnRenderTarget.h"
#include "UnSceneCapture.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderShadow.h"

#include <algorithm>

std::mutex GActorVisibilityMutex;

// in 82553258
void FSceneRenderTargets::Allocate(DWORD minSizeX, DWORD minSizeY)
{
    if (BufferSizeX >= minSizeX && BufferSizeY >= minSizeY)
        return;
    BufferSizeX = std::max(BufferSizeX, minSizeX);
    BufferSizeY = std::max(BufferSizeY, minSizeY);
    FilterDownsampleFactor = 4;
    FilterBufferSizeX = BufferSizeX / 4 + 2;
    FilterBufferSizeY = BufferSizeY / 4 + 2;
    ReleaseRHI();
    InitRHI();
}

static void ClearToBlack(FCommandContextRHI* context, DWORD minX, DWORD minY, DWORD maxX, DWORD maxY)
{
    RHISetViewport(minX, minY, maxX, maxY);
    RHIClear(context, 1, {0.f, 0.f, 0.f, 1.f}, 0, 0.f, 0, 0);
}
// in 82553258
void FSceneRenderer::ClearBorders()
{
    const FRenderTarget& target = *ViewFamily.RenderTarget;
    DWORD minX = target.GetSizeX(), minY = target.GetSizeY(), maxX = 0, maxY = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        minX = std::min(minX, static_cast<DWORD>(static_cast<INT>(view.X)));
        minY = std::min(minY, static_cast<DWORD>(static_cast<INT>(view.Y)));
        maxX = std::max(maxX, static_cast<DWORD>(static_cast<INT>(view.X + view.SizeX)));
        maxY = std::max(maxY, static_cast<DWORD>(static_cast<INT>(view.Y + view.SizeY)));
    }
    if (minX > 0)
        ClearToBlack(Context, 0, 0, minX, target.GetSizeY());
    if (maxX < target.GetSizeX())
        ClearToBlack(Context, maxX, 0, target.GetSizeX(), target.GetSizeY());
    if (minY > 0)
        ClearToBlack(Context, 0, 0, target.GetSizeX(), minY);
    if (maxY < target.GetSizeY())
        ClearToBlack(Context, 0, maxY, target.GetSizeX(), target.GetSizeY());
}

// 82554b68: the console gives the pixel shaders more registers here
void FSceneRenderer::RenderPostProcess(DWORD depthPriorityGroup)
{
    for (INT i = 0; i < Views.Num(); i++) {
        FViewInfo& view = Views(i);
        for (INT j = 0; j < view.PostProcessSceneProxies.Num(); j++) {
            FPostProcessSceneProxy* proxy = view.PostProcessSceneProxies(j);
            if (proxy && proxy->DepthPriorityGroup == depthPriorityGroup)
                proxy->Render(Context, depthPriorityGroup, view, CanvasTransform);
        }
    }
}

// 82554c68
void FSceneRenderer::FinishViews()
{
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        auto* const history = new FActorVisibilityHistory;
        for (INT j = 0; j < Scene->Primitives.Num(); j++) {
            const FPrimitiveSceneInfo* primitive = Scene->Primitives(j);
            if (!primitive || !view.PrimitiveVisibilityMap.IsSet(j))
                continue;
            const_cast<UPrimitiveComponent*>(primitive->Component)->LastRenderTime = ViewFamily.CurrentTime;
            if (primitive->Owner) {
                history->AddActor(primitive->Owner);
                const_cast<AActor*>(primitive->Owner)->LastRenderTime = ViewFamily.CurrentTime;
            }
        }
        if (!view.ActorVisibilityHistory) {
            delete history;
            continue;
        }
        const std::lock_guard<std::mutex> lock(GActorVisibilityMutex);
        delete static_cast<FActorVisibilityHistory*>(view.ActorVisibilityHistory->State);
        view.ActorVisibilityHistory->State = history;
    }
}

// 82553258
void FSceneRenderer::Render()
{
    const FRenderTarget& target = *ViewFamily.RenderTarget;
    GSceneRenderTargets.Allocate(target.GetSizeX(), target.GetSizeY());
    InitViews();
    if (!GUseLastFrameOcclusion) {
        GOcclusionQueryPool2.NumUsed = 0;
        GOcclusionQueryPool.NumUsed = 0;
    }

    const QWORD showFlags = ViewFamily.ShowFlags;
    UBOOL bClearColor = !GUseTiledRendering; // the tiles are cleared one by one
    for (DWORD group = SDPG_UnrealEdBackground; group <= SDPG_UnrealEdForeground; group++) {
        // the outer groups belong to the editor
        if (GIsGame && (group == SDPG_UnrealEdBackground || group == SDPG_UnrealEdForeground))
            continue;
        const UBOOL bWorld = group == SDPG_World;
        const UBOOL bTiled = GUseTiledRendering && bWorld;
        const UBOOL bDrawOccluders = bWorld && !(showFlags & SHOW_Wireframe);

        if (bTiled)
            RHIBeginTiledDepthPass();
        RenderDepth(group, bDrawOccluders);
        if (bDrawOccluders && !GUseLastFrameOcclusion)
            for (INT i = 0; i < Views.Num(); i++)
                ReadOcclusionResults(Views(i));

        if (bTiled) {
            RHIBeginTiledRendering();
        } else {
            if (bWorld)
                RenderVelocities(group);
            RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
        }
        if (bClearColor) {
            ClearToBlack(Context, 0, 0, target.GetSizeX(), target.GetSizeY());
            bClearColor = 0;
        }

        const UBOOL bDrawn = RenderEmissive(group);
        if (bTiled) {
            RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
            RHIEndTiledRendering(GSceneDepthTexture, GSceneColorTexture);
            // the surfaces were used for the tiles, they get the finished picture back
            RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
            RHIRestoreTiledDepth(GSceneDepthTexture);
            RenderVelocities(group);
            RHICopyFromResolveTarget(GSceneColorSurface);
            RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
        } else {
            if (bDrawn || bWorld)
                RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
            if (bWorld)
                RHICopyToResolveTarget(GSceneDepthSurface, 1, FResolveParams());
        }

        UBOOL bChanged = 0;
        if (showFlags & SHOW_Lit) {
            bChanged = RenderLights(group);
            bChanged |= RenderModulatedShadows(group);
        }
        if ((bDrawn || bChanged) && (showFlags & SHOW_Decals))
            RenderDecals(group, 0, 1);
        if ((showFlags & SHOW_Fog) && bWorld)
            bChanged |= RenderFog();
        if (showFlags & SHOW_Translucency)
            bChanged |= RenderDistortion(group);
        if (bChanged)
            RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
        if ((showFlags & SHOW_Translucency) && RenderTranslucency(group)) {
            if (showFlags & SHOW_Decals)
                RenderDecals(group, 1, 0);
            RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
        }
        RenderPostProcess(group);
    }

    RenderPostProcess(SDPG_UnrealEdForeground + 1);
    for (INT i = 0; i < Views.Num(); i++)
        if (!Views(i).bDrawnToFamilyTarget)
            FinishView(Views(i));
    RHISetRenderTargets(Context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
    ClearBorders();
    RHISetRenderTargets(Context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
    FinishViews();
}
