// the order in which the parts of a frame are drawn.
#include "PortStages.h"
#include "PortCensus.h"
#include "UnRenderTarget.h"
#include "UnSceneCapture.h"
#include "UnScenePrivate.h"
#if defined(__vita__)
#include "UnBakeTour.h"
#endif
#include "UnSceneRenderTargets.h"
#include "UnShaderShadow.h"

#include <cstdlib>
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
    CENSUS_SCOPE("render/pass", "post process");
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
    CENSUS_SCOPE("render/pass", "views finished");
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
#if defined(__vita__)
        FActorVisibilityHistory* const history = view.ActorVisibilityHistory ? new FActorVisibilityHistory(256) : nullptr;
#else
        auto* const history = new FActorVisibilityHistory;
#endif
        const FLOAT time = ViewFamily.CurrentTime;
        for (FSetBitIterator it(view.PrimitiveVisibilityMap); it; ++it) {
            const FPrimitiveSceneInfo* primitive = *it < Scene->Primitives.Num() ? Scene->Primitives(*it) : nullptr;
            if (!primitive)
                continue;
            CENSUS_ADD("render/pass", "primitives seen, their time noted", 1);
            const_cast<UPrimitiveComponent*>(primitive->Component)->LastRenderTime = time;
            if (primitive->Owner) {
                if (history)
                    history->AddActor(primitive->Owner);
                const_cast<AActor*>(primitive->Owner)->LastRenderTime = time;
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

static UBOOL HasPostProcess(const TArray<FViewInfo>& views, DWORD depthPriorityGroup)
{
    for (INT i = 0; i < views.Num(); i++)
        for (INT j = 0; j < views(i).PostProcessSceneProxies.Num(); j++)
            if (const FPostProcessSceneProxy* const proxy = views(i).PostProcessSceneProxies(j); proxy && proxy->DepthPriorityGroup == depthPriorityGroup)
                return 1;
    return 0;
}

#if defined(__vita__)
// what the scene's copies into its texture were made for. each makes the next draw bring the picture back
enum ESceneCopy { SceneCopy_AfterFirstPass, SceneCopy_ForReader, SceneCopy_AfterTranslucent, SceneCopy_Owed, SceneCopy_Count };
static DWORD GSceneCopies[SDPG_UnrealEdForeground + 1][SceneCopy_Count];
static void NoteSceneCopy(DWORD group, ESceneCopy reason) { GSceneCopies[group][reason]++; }
static void NoteSceneReader(const FPrimitiveSceneInfo* primitive, DWORD group)
{
    static DWORD told;
    static const FPrimitiveSceneInfo* last;
    if (primitive == last || told >= 24)
        return;
    last = primitive;
    told++;
    std::string name;
    const FString wide = primitive->Owner ? primitive->Owner->GetName() : primitive->Component->GetName();
    for (const TCHAR* c = *wide; *c; c++)
        name += static_cast<char>(*c);
    std::fprintf(stderr, "scene colour copied for %s, which reads it, group %u\n", name.c_str(), static_cast<unsigned>(group));
}
static void LogSceneCopies()
{
    static DWORD frames;
    if (++frames < 600)
        return;
    frames = 0;
    for (DWORD group = 0; group <= SDPG_UnrealEdForeground; group++) {
        DWORD* const n = GSceneCopies[group];
        if (n[0] + n[1] + n[2] + n[3])
            std::fprintf(stderr, "scene colour copies in 600 frames, group %u: after the first pass %u, for a reader %u, after translucent things %u, owed %u\n", static_cast<unsigned>(group),
                         static_cast<unsigned>(n[0]), static_cast<unsigned>(n[1]), static_cast<unsigned>(n[2]), static_cast<unsigned>(n[3]));
        std::fill_n(n, static_cast<INT>(SceneCopy_Count), 0u);
    }
}
#define NOTE_SCENE_COPY(group, reason) NoteSceneCopy(group, reason)
#else
#define NOTE_SCENE_COPY(group, reason)
#endif

// 82553258
void FSceneRenderer::Render()
{
    CENSUS_SCOPE("render/pass", "whole frame of the scene renderer");
    const FRenderTarget& target = *ViewFamily.RenderTarget;
    GSceneRenderTargets.Allocate(target.GetSizeX(), target.GetSizeY());
    STAGE_SCOPE("render: frame whole");
    LightInFirstDraw::BeginFrame();
    // port: the first pass paints the whole picture
    if (ViewFamily.ShowFlags & SHOW_Lit)
        DeviceForget(GSceneColorSurface.Surface);
    if (IsOneSceneFrame())
        SetSceneCurve(Context);
    {
        STAGE_SCOPE("render: views set up");
        InitViews();
    }
#if defined(__vita__)
    // (the bake tour has what it wants of the world by now, and the memory for drawing it goes to the levels.
    // EDAY_TOUR_DRAWS=1: drawn all the same, a test of levels that come and go fast)
    if (IsTourUndrawn())
        return;
#endif
    if (!GUseLastFrameOcclusion) {
        GOcclusionQueryPool2.NumUsed = 0;
        GOcclusionQueryPool.NumUsed = 0;
    }

    const QWORD showFlags = ViewFamily.ShowFlags;
    // port: the groups draw into one picture. where a copy into the texture ends a scene, and the next draw brings the picture back,
    // it is made once after the last group, unless something between them reads it. EDAY_COPY_EACH_GROUP=1: after each
    static const UBOOL bEachGroup = std::getenv("EDAY_COPY_EACH_GROUP") != nullptr;
    const UBOOL bMayWait = GIsGame && !bEachGroup && DrawsInFewScenes() && !IsSceneColorReadBetween();
    UBOOL bWaits = 0;
    for (DWORD group = SDPG_UnrealEdBackground; group <= SDPG_UnrealEdForeground; group++) {
        // the outer groups belong to the editor
        if (GIsGame && (group == SDPG_UnrealEdBackground || group == SDPG_UnrealEdForeground))
            continue;
        const UBOOL bWorld = group == SDPG_World;
        const UBOOL bDrawOccluders = bWorld && !(showFlags & SHOW_Wireframe);

        {
            STAGE_SCOPE("render: shadow depths");
            RenderShadowDepthsAhead(group);
        }
        if (bWorld)
            RHIBeginMultiSampledDepthPass(GSceneColorSurface.Surface->SizeX, GSceneColorSurface.Surface->SizeY);
        RenderDepth(group, bDrawOccluders);
#if !defined(__vita__)
        if (bDrawOccluders && !GUseLastFrameOcclusion)
            for (INT i = 0; i < Views.Num(); i++)
                ReadOcclusionResults(Views(i));
#endif

        if (bWorld)
            RHIBeginMultiSampledRendering();
        else
            RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);

        UBOOL bDrawn;
        {
            STAGE_SCOPE("render: first colour pass");
            bDrawn = RenderEmissive(group);
        }
        if (bWorld) {
            RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
            RHIEndMultiSampledRendering(GSceneDepthTexture, GSceneColorTexture);
            // what follows is drawn with one sample on top of the finished picture
            RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
            RHIRestoreDepth(GSceneDepthTexture);
            RenderVelocities(group);
            if (!DrawsIntoSceneColor())
                RHICopyFromResolveTarget(GSceneColorSurface);
            RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
        } else if (bDrawn && bMayWait) {
            bWaits = 1;
            NoteSceneColorWaits(1);
        } else if (bDrawn) {
            RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
            NOTE_SCENE_COPY(group, SceneCopy_AfterFirstPass);
        }

        UBOOL bChanged = 0;
        if (showFlags & SHOW_Lit) {
            STAGE_SCOPE("render: lights and shadows");
            bChanged = RenderLights(group);
            bChanged |= RenderModulatedShadows(group);
#if defined(__vita__)
            bChanged |= RenderBlobShadows(group);
#endif
        }
        if ((bDrawn || bChanged) && (showFlags & SHOW_Decals))
            RenderDecals(group, 0, 1);
        if ((showFlags & SHOW_Fog) && bWorld)
            bChanged |= RenderFog();
        if (showFlags & SHOW_Translucency)
            bChanged |= RenderDistortion(group);
        // the console copies the scene to its texture before the translucent things, for those that read it. where a copy ends a
        // scene it is made then only when such a thing is in a view, and else once, after them
        UBOOL bReadsScene = !DrawsInFewScenes() || (!bWorld && IsSceneReadByTranslucent());
        for (INT i = 0; i < Views.Num() && !bReadsScene; i++)
            bReadsScene = Views(i).TranslucentPrimitives[group].SceneColorPrimitives.Num() > 0;
        // port: the foreground's bent picture reads this frame's scene. the world's is drawn last, from the frame before: the world is
        // not copied and begun again in the middle of a frame for it
        bReadsScene |= !bWorld && (showFlags & SHOW_Translucency) && BendsInScene(group);
        UBOOL bOwed = 0;
        if (bChanged || bWaits || (bWorld && DrawsIntoSceneColor())) {
            bWaits = 0;
            NoteSceneColorWaits(0);
            if (bReadsScene) {
#if defined(__vita__)
                NoteSceneCopy(group, SceneCopy_ForReader);
                for (INT i = 0; i < Views.Num(); i++)
                    if (const TArray<FSortedPrimitive>& readers = Views(i).TranslucentPrimitives[group].SceneColorPrimitives; readers.Num())
                        NoteSceneReader(readers(0).Primitive, group);
#endif
                RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
                NoteSceneColorResolved();
            } else {
                bOwed = 1;
            }
        }
        NoteLightsDone();
        UBOOL bTranslucent = 0;
        if (showFlags & SHOW_Translucency) {
            STAGE_SCOPE("render: translucent things");
            // port: the bent picture goes under the translucent things, as on the console
            if (!bWorld)
                bTranslucent = RenderMomentDistortion(group);
            bTranslucent |= RenderTranslucency(group);
        }
        if (bTranslucent && (showFlags & SHOW_Decals))
            RenderDecals(group, 1, 0);
        if (bWorld && (showFlags & SHOW_Translucency))
            bTranslucent |= RenderMomentDistortion(group);
        if (bWorld && bMayWait && (bTranslucent || bOwed) && !HasPostProcess(Views, group)) {
            bWaits = 1;
            NoteSceneColorWaits(1);
            continue;
        }
        if (bTranslucent) {
            NOTE_SCENE_COPY(group, SceneCopy_AfterTranslucent);
            RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
            if (bOwed)
                NoteSceneColorResolved();
            bOwed = 0;
        }
        if (bOwed) {
            NOTE_SCENE_COPY(group, SceneCopy_Owed);
            RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
            NoteSceneColorResolved();
        }
        STAGE_SCOPE("render: post process");
        RenderPostProcess(group);
    }
#if defined(__vita__)
    EndTranslucentFrame();
    LogSceneCopies();
#endif

    RenderPostProcess(SDPG_UnrealEdForeground + 1);
    for (INT i = 0; i < Views.Num(); i++)
        if (!Views(i).bGammaCorrected)
            FinishView(Views(i));
    RHISetRenderTargets(Context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
    ClearBorders();
    RHISetRenderTargets(Context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
    FinishViews();
}
