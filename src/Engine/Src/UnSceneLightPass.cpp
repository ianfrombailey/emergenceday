// the light passes of a depth group: the shadows of each light go into the light attenuation, then what it reaches is drawn once more.
#include "PortCensus.h"
#include "UnSceneRenderTargets.h"
#include "UnScenePrivate.h"
#include "UnShaderShadow.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <vector>
#include <algorithm>

using FNoStencilState = TStaticStencilState<>; // 825becc0, 825bf180
// lets through what no shadow volume counted
using FUnshadowedStencilState = TStaticStencilState<1, CF_Equal>; // 825c2bc0, 825c3108
using FAdditiveBlendState = TStaticBlendState<BO_Add, BF_One, BF_One, BO_Add, BF_One, BF_Zero>; // 825c3058

static const FLinearColor AttenuationClearColor{1.f, 1.f, 1.f, 1.f}; // 82bbe150
static const FLinearColor StencilClearColor{0.f, 0.f, 0.f, 1.f};     // 82bbe160

static const FVisibleLightDPGInfo& GetVisibleLightInfo(const FViewInfo& view, const FLightSceneInfo* light, DWORD depthPriorityGroup)
{
    return view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup];
}
void BeginRenderingLightAttenuation() { RHISetRenderTargets(GDirect3DDevice, GLightAttenuationSurface, GSceneDepthSurface); }
// 825b3940
void BeginRenderingSceneColor(UBOOL bRestore)
{
    if (bRestore)
        RHICopyFromResolveTarget(GSceneColorSurface);
    RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
    if (IsOneSceneFrame())
        SetSceneCurve(GDirect3DDevice);
}
// 825b39e0: the attenuation lies in the same memory
static void SaveSceneColorRaw() { RHICopyToResolveTarget(GSceneColorRawSurface, 1, FResolveParams()); }
// 825b3a30
static void RestoreSceneColorRaw()
{
    RHICopyFromResolveTargetFast(GSceneColorRawSurface);
    RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
}
// 825b3b88
void FinishRenderingLightAttenuation() { RHICopyToResolveTarget(GLightAttenuationSurface, 0, FResolveParams()); }
// the shadow volumes only count in the stencil
static void ClearStencil(FCommandContextRHI* context)
{
    BeginRenderingLightAttenuation();
    RHISetColorWriteEnable(GDirect3DDevice, 0);
    RHIClear(context, 0, StencilClearColor, 0, 0.f, 1, 0);
    RHISetColorWriteEnable(GDirect3DDevice, 1); // 825b3ad8
}

// 825c03a0
UBOOL FSceneRenderer::NeedsShadowVolumes(const FLightSceneInfo* light, DWORD depthPriorityGroup) const
{
    if (!::NeedsShadowVolumes())
        return 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FVisibleLightDPGInfo& info = GetVisibleLightInfo(Views(i), light, depthPriorityGroup);
        if ((info.NumVisiblePrimitives > 0 || (light->LightShadowMode == LightShadow_Modulate && info.bHasVisibleModulatedPrimitives)) &&
            light->NumShadowVolumeInteractions)
            return 1;
    }
    return 0;
}
// 825bd8a8
UBOOL FSceneRenderer::NeedsProjectedShadows(const FLightSceneInfo* light, DWORD depthPriorityGroup) const
{
    for (INT i = 0; i < ProjectedShadows.Num(); i++) {
        const FProjectedShadowInfo* shadow = ProjectedShadows(i);
        if (shadow->LightSceneInfo != light || !shadow->HasSubjectPrimitives() || shadow->bCut)
            continue;
        for (INT j = 0; j < Views.Num(); j++)
            if (shadow->SubjectSceneInfo->Proxy->GetDepthPriorityGroup(&Views(j)) == depthPriorityGroup && Views(j).ProjectedShadowVisibilityMap.IsSet(i))
                return 1;
    }
    return 0;
}
// 825e25b0
UBOOL FSceneRenderer::NeedsLightFunction(const FLightSceneInfo* light, DWORD depthPriorityGroup) const
{
    if (!light->LightFunction || !light->LightFunction->GetMaterial()->IsLightFunction() || light->LightShadowMode == LightShadow_Modulate
        || !KeepsEffect("lightfunction"))
        return 0;
    for (INT i = 0; i < Views.Num(); i++)
        if (GetVisibleLightInfo(Views(i), light, depthPriorityGroup).NumVisiblePrimitives > 0)
            return 1;
    return 0;
}

// 825c2458
UBOOL FSceneRenderer::RenderLight(const FLightSceneInfo* light, DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "one light: its meshes");
    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        const FVisibleLightDPGInfo& info = GetVisibleLightInfo(view, light, depthPriorityGroup);
        const FLinearColor& color = light->Color;
        const UBOOL bHasLight = color.R * color.R >= 1e-5f || color.G * color.G >= 1e-5f || color.B * color.B >= 1e-5f;
        if (info.NumVisiblePrimitives <= 0 || !bHasLight)
            continue;
        SetViewport(view);
        light->SetScissorRect(Context, view);
        RHISetBlendState(Context, FAdditiveBlendState::GetRHI());
        RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
        RHISetStencilState(Context, FUnshadowedStencilState::GetRHI());

        // (the placed meshes whose first draw took this light with it are left out)
        LightInFirstDraw::BeginLightElements(light);
        drawn |= light->GetDPGInfo(depthPriorityGroup)->DrawStaticMeshes(Context, view, view.StaticMeshVisibilityMap);
        LightInFirstDraw::BeginLightElements(nullptr);
        {
            // 825c2c88
            TDynamicPrimitiveDrawer<FMeshLightingDrawingPolicyFactory> drawer(Context, view, depthPriorityGroup, light, 1);
            for (INT j = 0; j < info.VisibleDynamicPrimitives.Num(); j++) {
                const FPrimitiveSceneInfo* primitive = info.VisibleDynamicPrimitives(j);
                if (!view.PrimitiveVisibilityMap.IsSet(primitive->Id))
                    continue;
                drawer.SetPrimitive(primitive);
                // (what the first draw of the thing was joined with is left out here)
                LightInFirstDraw::SetLightPass(light, primitive);
                primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
                LightInFirstDraw::SetLightPass(nullptr, nullptr);
            }
            drawn |= drawer.HasDrawn();
        }
        RHISetScissorRect(Context, 0, 0, 0, 0, 0);
        RHISetStencilState(Context, FNoStencilState::GetRHI());
    }
    return drawn;
}

// every change between the scene colour and the attenuation is a scene, which loads and stores both pictures and the depth. the
// attenuation depends on the depths alone, so that of the first lights that have one is drawn ahead, each into a picture of its
// own, and then all lights go into the scene colour in one scene. lights add up, their order does not show. the lights past the
// pictures there are come last, one by one as on the console.
UBOOL FSceneRenderer::RenderLightsInFewScenes(DWORD depthPriorityGroup, UBOOL& bDrawn)
{
    struct FLitLight {
        const FLightSceneInfo* Light;
        UBOOL bShadows, bAttenuation;
        INT Picture; // of its attenuation, -1 without one of its own
    };
    TArray<FLitLight> lights;
    INT numPictures = 0;
    for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* light = Scene->Lights(*it);
        UBOOL bReachesView = 0;
        for (INT i = 0; i < Views.Num() && !bReachesView; i++)
            bReachesView = GetVisibleLightInfo(Views(i), light, depthPriorityGroup).NumVisiblePrimitives > 0;
        if (!bReachesView)
            continue;
        const UBOOL bShadows = (ViewFamily.ShowFlags & SHOW_DynamicShadows) && light->LightShadowMode != LightShadow_Modulate;
        // (shadow volumes count in the one stencil, light after light)
        if (bShadows && NeedsShadowVolumes(light, depthPriorityGroup))
            return 0;
        const UBOOL bAttenuation = NeedsLightFunction(light, depthPriorityGroup) || (bShadows && NeedsProjectedShadows(light, depthPriorityGroup));
        lights.AddItem({light, bShadows, bAttenuation, bAttenuation && numPictures < NumLightAttenuations ? numPictures++ : -1});
    }
    // a light draws what it reaches once more: with more lights than the frame has room for, the weakest at the camera are left out.
    // one without an end (the sun) always stays. EDAY_MAX_LIGHTS=n, 0 for all
#if defined(__vita__)
    static const INT mostLights = std::getenv("EDAY_MAX_LIGHTS") ? std::atoi(std::getenv("EDAY_MAX_LIGHTS")) : 4;
#else
    constexpr INT mostLights = 0;
#endif
    if (mostLights > 0 && lights.Num() > mostLights && Views.Num()) {
        // (a light on a moving thing always stays: it is measured at the camera, and a character went black when a turn of the
        // camera made its light the weakest. EDAY_CUT_CHARACTER_LIGHTS=1: it can be cut)
        static const bool cutsCharacters = std::getenv("EDAY_CUT_CHARACTER_LIGHTS") != nullptr;
        // (the lights of the frame before, compared only: they hold their place until another is clearly stronger. by component: one
        // that moves or flickers is a new light of the scene every frame)
        static std::vector<const ULightComponent*> keptBefore;
        const FVector eye = Views(0).ViewOrigin;
        const auto strength = [&](const FLitLight& lit) {
            const FLOAT radius = lit.Light->GetRadius();
            if (radius <= 0.f || (!cutsCharacters && GetVisibleLightInfo(Views(0), lit.Light, depthPriorityGroup).VisibleDynamicPrimitives.Num() > 0))
                return 1e30f;
            const FLOAT hold = std::find(keptBefore.begin(), keptBefore.end(), lit.Light->LightComponent) != keptBefore.end() ? 1.5f : 1.f;
            const FLinearColor& color = lit.Light->Color;
            const FLOAT x = lit.Light->Origin.X - eye.X, y = lit.Light->Origin.Y - eye.Y, z = lit.Light->Origin.Z - eye.Z;
            return hold * std::max(color.R, std::max(color.G, color.B)) * radius * radius / std::max(x * x + y * y + z * z, radius * radius * 0.25f);
        };
        TArray<FLitLight> sorted = lights;
        std::sort(&sorted(0), &sorted(0) + sorted.Num(), [&](const FLitLight& a, const FLitLight& b) { return strength(a) > strength(b); });
        const FLOAT least = strength(sorted(mostLights - 1));
        INT kept = 0, pictures = 0;
        TArray<FLitLight> left;
        for (INT i = 0; i < lights.Num(); i++)
            if (strength(lights(i)) >= least && (kept < mostLights || strength(lights(i)) >= 1e30f)) {
                FLitLight lit = lights(i);
                lit.Picture = lit.bAttenuation && pictures < NumLightAttenuations ? pictures++ : -1;
                left.AddItem(lit);
                kept++;
            }
        std::vector<const ULightComponent*> now;
        for (INT i = 0; i < left.Num(); i++)
            now.push_back(left(i).Light->LightComponent);
        // (the scene's order of lights changes with every new one)
        std::sort(now.begin(), now.end());
        // (event line: how often the set of lights changes while some are left out)
        static DWORD capped, changed;
        changed += now != keptBefore;
        if (++capped % 600 == 0)
            std::fprintf(stderr, "light cap: in %u frames with lights left out the ones kept changed %u times; now %d of %d kept\n", static_cast<unsigned>(capped),
                         static_cast<unsigned>(changed), left.Num(), lights.Num());
        keptBefore = now;
        lights = left;
    }
    CENSUS_SCOPE("render/pass", "all lights, attenuation ahead");
    const auto renderAttenuation = [&](const FLitLight& lit) {
        BeginRenderingLightAttenuation();
        RHIClear(Context, 1, AttenuationClearColor, 0, 0.f, 0, 0);
        if (lit.bShadows)
            RenderProjectedShadows(lit.Light, depthPriorityGroup);
        RenderLightFunction(lit.Light, depthPriorityGroup);
        FinishRenderingLightAttenuation();
    };
    for (INT i = 0; i < lights.Num(); i++)
        if (lights(i).Picture >= 0) {
            SelectLightAttenuation(lights(i).Picture);
            renderAttenuation(lights(i));
        }
    for (INT i = 0; i < lights.Num(); i++) {
        const FLitLight& lit = lights(i);
        if (lit.bAttenuation && lit.Picture < 0)
            continue;
        if (lit.Picture >= 0)
            SelectLightAttenuation(lit.Picture);
        GLightAttenuationIsValid = lit.bAttenuation;
        BeginRenderingSceneColor(0);
        bDrawn |= RenderLight(lit.Light, depthPriorityGroup);
    }
    SelectLightAttenuation(0);
    for (INT i = 0; i < lights.Num(); i++) {
        const FLitLight& lit = lights(i);
        if (!lit.bAttenuation || lit.Picture >= 0)
            continue;
        renderAttenuation(lit);
        GLightAttenuationIsValid = 1;
        BeginRenderingSceneColor(0);
        bDrawn |= RenderLight(lit.Light, depthPriorityGroup);
    }
    GLightAttenuationIsValid = 1;
    return 1;
}

// port: what the lights that reach the view are, for the world lit ahead: which stand still and keep their colour (they can be
// worked into the light maps), which change, which move. a line a light every 1,800 frames, the most seen first.
// EDAY_LIGHT_CENSUS=0: none
namespace {
struct FLightSeen {
    FVector Origin;
    FLinearColor Color;
    FLOAT Radius = 0.f, Moved = 0.f, ColorChange = 0.f;
    DWORD Frames = 0, Primitives = 0, StillLit = 0, MovingLit = 0;
    BYTE Type = 0, ShadowMode = 0;
    bool bFunction = false, bStaticShadowing = false, bCastDynamicShadow = false, bStaticLighting = false;
};
std::unordered_map<QWORD, FLightSeen> GLightsSeen;
}
static void NoteLightsOfFrame(const FScene& scene, const FViewInfo& view, DWORD depthPriorityGroup)
{
    static const bool on = !std::getenv("EDAY_LIGHT_CENSUS") || std::atoi(std::getenv("EDAY_LIGHT_CENSUS")) != 0;
    if (!on)
        return;
    for (FSetBitIterator it = scene.Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* const light = scene.Lights(*it);
        const INT reached = GetVisibleLightInfo(view, light, depthPriorityGroup).NumVisiblePrimitives;
        if (reached <= 0)
            continue;
        const QWORD key = static_cast<QWORD>(static_cast<DWORD>(light->LightGuid.A)) << 32 | static_cast<DWORD>(light->LightGuid.B ^ light->LightGuid.C ^ light->LightGuid.D);
        FLightSeen& seen = GLightsSeen[key];
        if (!seen.Frames) {
            seen.Origin = light->Origin;
            seen.Color = light->Color;
            seen.Radius = light->GetRadius();
            seen.Type = light->LightType;
            seen.ShadowMode = light->LightShadowMode;
            seen.bFunction = light->LightFunction != nullptr;
            seen.bStaticShadowing = light->bStaticShadowing;
            seen.bCastDynamicShadow = light->bCastDynamicShadow;
            seen.bStaticLighting = light->bStaticLighting;
        }
        const FLOAT x = light->Origin.X - seen.Origin.X, y = light->Origin.Y - seen.Origin.Y, z = light->Origin.Z - seen.Origin.Z;
        seen.Moved = std::max(seen.Moved, std::sqrt(x * x + y * y + z * z));
        seen.ColorChange = std::max(seen.ColorChange, std::max(std::fabs(light->Color.R - seen.Color.R), std::max(std::fabs(light->Color.G - seen.Color.G), std::fabs(light->Color.B - seen.Color.B))));
        seen.Frames++;
        seen.Primitives += static_cast<DWORD>(reached);
        // (what it lights by drawing, once in a while: things that stand still and things that move)
        if (seen.Frames % 300 == 1) {
            seen.StillLit = seen.MovingLit = 0;
            for (const FLightPrimitiveInteraction* at = light->DynamicPrimitiveList; at; at = at->NextPrimitive)
                (at->Primitive->bStatic ? seen.StillLit : seen.MovingLit)++;
        }
    }
    static DWORD frames;
    if (++frames % 1800)
        return;
    std::vector<const FLightSeen*> order;
    for (const auto& entry : GLightsSeen)
        order.push_back(&entry.second);
    std::sort(order.begin(), order.end(), [](const FLightSeen* a, const FLightSeen* b) { return a->Frames > b->Frames; });
    DWORD still = 0, changing = 0, moving = 0;
    for (const FLightSeen* seen : order)
        (seen->Moved > 4.f ? moving : seen->ColorChange > 0.02f || seen->bFunction ? changing : still)++;
    std::fprintf(stderr, "light census in 1800 frames: %u lights reached the view: %u stand still with one colour, %u stand still and change, %u move\n",
                 static_cast<unsigned>(order.size()), static_cast<unsigned>(still), static_cast<unsigned>(changing), static_cast<unsigned>(moving));
    for (size_t i = 0; i < order.size() && i < 24; i++) {
        const FLightSeen& seen = *order[i];
        std::fprintf(stderr,
                     "light census: kind %u at %.0f %.0f %.0f radius %.0f, in %u frames reaching %.1f things; draws its light on %u still and %u moving things; moved "
                     "%.0f, colour changed %.2f of %.2f %.2f %.2f; function %d, static shadowing %d, static lighting %d, casts dynamic shadows %d, shadow mode %u\n",
                     static_cast<unsigned>(seen.Type), seen.Origin.X, seen.Origin.Y, seen.Origin.Z, seen.Radius, static_cast<unsigned>(seen.Frames),
                     static_cast<double>(seen.Primitives) / seen.Frames, static_cast<unsigned>(seen.StillLit), static_cast<unsigned>(seen.MovingLit), seen.Moved,
                     seen.ColorChange, seen.Color.R, seen.Color.G, seen.Color.B, int(seen.bFunction), int(seen.bStaticShadowing), int(seen.bStaticLighting),
                     int(seen.bCastDynamicShadow), static_cast<unsigned>(seen.ShadowMode));
    }
    GLightsSeen.clear();
}

// 825c2138
UBOOL FSceneRenderer::RenderLights(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "all lights");
    if (depthPriorityGroup == SDPG_World && Views.Num())
        NoteLightsOfFrame(*Scene, Views(0), depthPriorityGroup);
    UBOOL drawn = 0;
    if (DrawsInFewScenes() && !TargetsShareMemory() && RenderLightsInFewScenes(depthPriorityGroup, drawn))
        return drawn;
    UBOOL bStencilDirty = 0;
    for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* light = Scene->Lights(*it);
        UBOOL bReachesView = 0;
        for (INT i = 0; i < Views.Num() && !bReachesView; i++)
            bReachesView = GetVisibleLightInfo(Views(i), light, depthPriorityGroup).NumVisiblePrimitives > 0;
        if (!bReachesView)
            continue;

        if (bStencilDirty) {
            ClearStencil(Context);
            bStencilDirty = 0;
        }
        const UBOOL bShadows = (ViewFamily.ShowFlags & SHOW_DynamicShadows) && light->LightShadowMode != LightShadow_Modulate;
        const UBOOL bShadowVolumes = bShadows && NeedsShadowVolumes(light, depthPriorityGroup);
        const UBOOL bAttenuation = NeedsLightFunction(light, depthPriorityGroup) || (bShadows && NeedsProjectedShadows(light, depthPriorityGroup));
        const UBOOL bSaveSceneColor = bAttenuation && drawn && TargetsShareMemory();
        if (bAttenuation) {
            if (bSaveSceneColor)
                SaveSceneColorRaw();
            BeginRenderingLightAttenuation();
            RHIClear(Context, 1, AttenuationClearColor, 0, 0.f, 0, 0);
            if (bShadows)
                RenderProjectedShadows(light, depthPriorityGroup);
        }
        if (bShadowVolumes)
            bStencilDirty |= RenderShadowVolumes(light, depthPriorityGroup);
        if (bAttenuation) {
            RenderLightFunction(light, depthPriorityGroup);
            FinishRenderingLightAttenuation();
        }
        GLightAttenuationIsValid = bAttenuation;

        if (bSaveSceneColor)
            RestoreSceneColorRaw();
        BeginRenderingSceneColor(bAttenuation && !bSaveSceneColor && TargetsShareMemory());
        drawn |= RenderLight(light, depthPriorityGroup);
    }
    GLightAttenuationIsValid = 1;
    return drawn;
}

// 825c28b0: lights that only darken what their shadows reach
UBOOL FSceneRenderer::RenderModulatedShadows(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "modulated shadows");
    UBOOL drawn = 0;
    UBOOL bStencilDirty = 1;
    for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* light = Scene->Lights(*it);
        if (light->LightShadowMode != LightShadow_Modulate)
            continue;
        UBOOL bReachesView = 0;
        for (INT i = 0; i < Views.Num(); i++) {
            const FVisibleLightDPGInfo& info = GetVisibleLightInfo(Views(i), light, depthPriorityGroup);
            bReachesView |= info.NumVisiblePrimitives > 0 || info.bHasVisibleModulatedPrimitives;
        }
        if (!bReachesView)
            continue;

        const UBOOL bShadowVolumes = NeedsShadowVolumes(light, depthPriorityGroup);
        if (bStencilDirty && DrawsInFewScenes()) {
            // the scene colour has the same depth: no scene of the attenuation for it
            BeginRenderingSceneColor(0);
            RHIClear(Context, 0, StencilClearColor, 0, 0.f, 1, 0);
            bStencilDirty = 0;
        } else if (bStencilDirty) {
            ClearStencil(Context);
            bStencilDirty = 0;
        }
        BeginRenderingSceneColor(0);
        drawn |= RenderProjectedShadows(light, depthPriorityGroup);
        if (bShadowVolumes) {
            bStencilDirty |= RenderShadowVolumes(light, depthPriorityGroup);
            if (bStencilDirty) {
                BeginRenderingSceneColor(0);
                drawn |= ModulateShadowVolumes(light);
            }
        }
    }
    return drawn;
}
