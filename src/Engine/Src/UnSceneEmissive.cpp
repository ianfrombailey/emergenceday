// the first passes of a depth group: the depth of what hides a lot, then every opaque mesh with what it shows without a light.
#include "PortCensus.h"
#include "PortStages.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderShadow.h"

#include <cmath>
#include <cstdlib>
#include <unordered_map>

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
// port (vita): the first light that reaches each moving thing of the view, for the light to be drawn in the thing's first draw
// (LightInFirstDraw). a thing more lights reach has the others drawn over it in their passes as before
using FFirstLights = std::unordered_map<const FPrimitiveSceneInfo*, const FLightSceneInfo*>;
static void FindFirstLights(const FScene& scene, const FViewInfo& view, DWORD depthPriorityGroup, FFirstLights& lights)
{
    lights.clear();
    if (!LightInFirstDraw::IsOn() || !(view.Family->ShowFlags & SHOW_Lit))
        return;
    for (FSetBitIterator it = scene.Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* const light = scene.Lights(*it);
        const FLinearColor& color = light->Color;
        if (!(color.R * color.R >= 1e-5f || color.G * color.G >= 1e-5f || color.B * color.B >= 1e-5f))
            continue;
        const FVisibleLightDPGInfo& info = view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup];
        for (INT i = 0; i < info.VisibleDynamicPrimitives.Num(); i++)
            lights.insert({info.VisibleDynamicPrimitives(i), light});
    }
}
static UBOOL DrawDynamicPrimitives(FEmissiveDrawer& drawer, FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup, const FFirstLights* lights = nullptr)
{
    for (INT i = 0; i < view.VisibleDynamicPrimitives.Num(); i++) {
        const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(i);
        if (view.PrimitiveVisibilityMap.IsSet(primitive->Id) && view.PrimitiveViewRelevanceMap(primitive->Id).GetDPG(depthPriorityGroup)) {
            const auto lit = lights ? lights->find(primitive) : FFirstLights::const_iterator();
            const UBOOL bLit = lights && lit != lights->end();
            if (bLit) {
                // the light's draws of it are made and kept, not drawn; the device is left as it was before them. shadows
                // thrown onto it by that light are not in them: the light's picture of those is drawn later in the frame
                const FCommandContextRHI before = *context;
                const UBOOL bWasValid = GLightAttenuationIsValid;
                GLightAttenuationIsValid = 0;
                LightInFirstDraw::BeginCapture(primitive, lit->second);
                {
                    TDynamicPrimitiveDrawer<FMeshLightingDrawingPolicyFactory> lightDrawer(context, view, static_cast<BYTE>(depthPriorityGroup), lit->second, 1);
                    lightDrawer.SetPrimitive(primitive);
                    primitive->Proxy->DrawDynamicElements(&lightDrawer, &view, depthPriorityGroup);
                }
                LightInFirstDraw::EndCapture();
                GLightAttenuationIsValid = bWasValid;
                *context = before;
                LightInFirstDraw::SetPrimitive(primitive);
            }
            drawer.SetPrimitive(primitive);
            primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
            if (bLit)
                LightInFirstDraw::SetPrimitive(nullptr);
        }
    }
    return drawer.HasDrawn();
}
// 82554588
UBOOL FSceneRenderer::RenderEmissive(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "emissive and light maps");
    RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
    RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());

    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        const FSceneDepthPriorityGroup& group = Scene->DepthPriorityGroups[depthPriorityGroup];
        SetViewport(view);
        if (depthPriorityGroup == SDPG_World)
            RHIAddSampleOffset();

        // port (vita): the lights' draws of the placed meshes are made and kept first, so that each mesh's first draw takes its
        // light with it. a light whose shadows are drawn this frame is left to its pass: its shadow picture is not there yet,
        // and without it nothing would fall on the floor
        UBOOL bElements = 0;
        if (LightInFirstDraw::IsOn() && depthPriorityGroup == SDPG_World && (ViewFamily.ShowFlags & SHOW_Lit)) {
            STAGE_SCOPE("first pass: lights' draws kept");
            const FCommandContextRHI before = *Context;
            const UBOOL bWasValid = GLightAttenuationIsValid;
            GLightAttenuationIsValid = 0;
            for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
                const FLightSceneInfo* const light = Scene->Lights(*it);
                const FLinearColor& color = light->Color;
                if (!(color.R * color.R >= 1e-5f || color.G * color.G >= 1e-5f || color.B * color.B >= 1e-5f)
                    || view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup].NumVisiblePrimitives <= 0)
                    continue;
                const UBOOL bShadows = (ViewFamily.ShowFlags & SHOW_DynamicShadows) && light->LightShadowMode != LightShadow_Modulate;
                if (NeedsLightFunction(light, depthPriorityGroup) || (bShadows && NeedsProjectedShadows(light, depthPriorityGroup)))
                    continue;
                LightInFirstDraw::BeginCapture(nullptr, light, bElements);
                light->GetDPGInfo(depthPriorityGroup)->DrawStaticMeshes(Context, view, view.StaticMeshVisibilityMap);
                LightInFirstDraw::EndCapture();
                bElements = 1;
            }
            GLightAttenuationIsValid = bWasValid;
            *Context = before;
        }
        if (bElements)
            LightInFirstDraw::BeginElements();
        {
            STAGE_SCOPE("first pass: placed meshes");
            drawn |= group.EmissiveDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
            drawn |= group.EmissiveVertexLightMapDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
            drawn |= group.EmissiveLightMapTextureDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
        }
        if (bElements)
            LightInFirstDraw::EndElements();
        STAGE_SCOPE("first pass: moving things");
        // the lines of a drawer come at the end of its scope
        FEmissiveDrawer drawer(Context, view, depthPriorityGroup, {}, 1);
        static FFirstLights firstLights;
        FindFirstLights(*Scene, view, depthPriorityGroup, firstLights);
        drawn |= DrawDynamicPrimitives(drawer, Context, view, depthPriorityGroup, &firstLights);
        drawn |= DrawViewElementsEmissive(Context, view, depthPriorityGroup);
        drawn |= view.BatchedElements[depthPriorityGroup].Draw(Context, view.ViewProjectionMatrix, static_cast<INT>(view.SizeX), static_cast<INT>(view.SizeY), 0, 1.f);

        // the depth of what is held in front of the view, so that the world behind it is not lit
        if (depthPriorityGroup == SDPG_World) {
            RHISetColorWriteEnable(Context, 0);
            drawn |= Scene->DepthPriorityGroups[SDPG_Foreground].EmissiveDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
            FEmissiveDrawer foregroundDrawer(Context, view, SDPG_Foreground, {}, 1);
            drawn |= DrawDynamicPrimitives(foregroundDrawer, Context, view, SDPG_Foreground);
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
#if defined(__vita__)
// the vita's gpu finds the nearest solid surface of a tile before it shades one, and occlusion is tested on the cpu, so depth is not
// drawn ahead. distorted materials stay: the pass after this one leaves them out. dev aid: EDAY_DEPTH_PASS=1 draws all as the console
static UBOOL DrawsAllDepth()
{
    static const UBOOL bAll = std::getenv("EDAY_DEPTH_PASS") != nullptr;
    return bAll;
}
static UBOOL NeedsDepthAhead(const FStaticMesh* mesh)
{
    // (without the distortion pass nothing draws them after, so their depth would be a hole)
    return DrawsAllDepth() || (KeepsEffect("distortion") && mesh->MaterialInstance && mesh->MaterialInstance->GetMaterial()->IsDistorted());
}
static UBOOL NeedsDepthAhead(const FViewInfo& view, const FPrimitiveSceneInfo* primitive)
{
    return DrawsAllDepth() || (KeepsEffect("distortion") && view.PrimitiveViewRelevanceMap(primitive->Id).bDistortionRelevance);
}
#else
static UBOOL NeedsDepthAhead(const FStaticMesh*) { return 1; }
static UBOOL NeedsDepthAhead(const FViewInfo&, const FPrimitiveSceneInfo*) { return 1; }
#endif
// 82553ea0
UBOOL FSceneRenderer::RenderDepth(DWORD depthPriorityGroup, UBOOL bDrawOccluders)
{
    if (depthPriorityGroup != SDPG_World)
        RHISetRenderTargets(GDirect3DDevice, GVelocitySurface, GSceneDepthSurface);
#if !defined(__vita__)
    if (bDrawOccluders && GUseLastFrameOcclusion) {
        for (INT i = 0; i < Views.Num(); i++)
            ReadOcclusionResults(Views(i));
        GOcclusionQueryPool.NumUsed = 0;
    }
#endif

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

        CENSUS_SCOPE("render/pass", "depth of occluders");
        UBOOL bAny = 0;
        for (FSetBitIterator it(view.StaticMeshVisibilityMap); it; ++it) {
            const FStaticMesh* mesh = Scene->StaticMeshes(*it);
            if (mesh && mesh->PrimitiveSceneInfo->bUseAsOccluder && NeedsDepthAhead(mesh) && !view.IsOccluded(mesh->PrimitiveSceneInfo)) {
                view.StaticMeshOccluderMap.Set(*it);
                bAny = 1;
            }
        }
        if (bAny)
            drawn |= Scene->DepthPriorityGroups[depthPriorityGroup].DepthDrawList.DrawVisible(Context, view, view.StaticMeshOccluderMap);
        {
            TDynamicPrimitiveDrawer<FDepthDrawingPolicyFactory> drawer(Context, view, depthPriorityGroup, {}, 1);
            for (INT j = 0; j < view.VisibleDynamicPrimitives.Num(); j++) {
                const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(j);
                if (!HasOwnVelocity(view, primitive) && view.PrimitiveViewRelevanceMap(primitive->Id).GetDPG(depthPriorityGroup) && primitive->bUseAsOccluder &&
                    NeedsDepthAhead(view, primitive) && !view.IsOccluded(primitive)) {
                    drawer.SetPrimitive(primitive);
                    primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
                }
            }
            drawn |= drawer.HasDrawn();
        }
#if !defined(__vita__)
        BeginOcclusionTests(view);
#endif
    }
    return drawn;
}
