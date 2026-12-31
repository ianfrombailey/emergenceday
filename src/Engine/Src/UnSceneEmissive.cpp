// the first passes of a depth group: the depth of what hides a lot, then every opaque mesh with what it shows without a light.
#include "PortCensus.h"
#include "PortStages.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderShadow.h"

#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>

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
// port (vita): the lights that reach each moving thing of the view, the strongest first, to be drawn in the thing's first draw
// (LightInFirstDraw). a thing more lights reach has the others drawn over it in their passes as before
struct FFirstLightsOf {
    const FLightSceneInfo* Lights[3];
    FLOAT Strength[3];
    INT Num;
};
// found by the primitive's id. its memory is kept from frame to frame
struct FFirstLights {
    std::vector<INT> Places; // by id, -1 for a primitive without lights
    std::vector<const FPrimitiveSceneInfo*> Lit;
    std::vector<FFirstLightsOf> Of;

    void Clear()
    {
        std::fill(Places.begin(), Places.end(), -1);
        Lit.clear();
        Of.clear();
    }
    const FFirstLightsOf* Find(const FPrimitiveSceneInfo* primitive) const
    {
        const size_t id = static_cast<size_t>(primitive->Id);
        if (id >= Places.size() || Places[id] < 0 || Lit[static_cast<size_t>(Places[id])] != primitive)
            return nullptr;
        return &Of[static_cast<size_t>(Places[id])];
    }
    FFirstLightsOf& FindOrAdd(const FPrimitiveSceneInfo* primitive)
    {
        const size_t id = static_cast<size_t>(primitive->Id);
        if (id >= Places.size())
            Places.resize(id + 1, -1);
        if (Places[id] < 0) {
            Places[id] = static_cast<INT>(Of.size());
            Lit.push_back(primitive);
            Of.push_back({});
        }
        return Of[static_cast<size_t>(Places[id])];
    }
};
static UBOOL GivesLight(const FLightSceneInfo* light)
{
    const FLinearColor& color = light->Color;
    return color.R * color.R >= 1e-5f || color.G * color.G >= 1e-5f || color.B * color.B >= 1e-5f;
}
static FLOAT GetStrength(const FLightSceneInfo* light, const FVector& at)
{
    const FLOAT radius = light->GetRadius(), color = std::max(light->Color.R, std::max(light->Color.G, light->Color.B));
    if (radius <= 0.f)
        return color;
    const FVector offset = light->Origin - at;
    const FLOAT distance = Dot(offset, offset) / (radius * radius);
    return color * std::max(1.f - distance, 0.01f);
}
void FSceneRenderer::FindFirstLights(const FViewInfo& view, DWORD depthPriorityGroup, FFirstLights& lights) const
{
    lights.Clear();
    if (!LightInFirstDraw::IsOn() || !(ViewFamily.ShowFlags & SHOW_Lit))
        return;
    for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* const light = Scene->Lights(*it);
        // (a light that is seen through a material needs its picture)
        if (!GivesLight(light) || NeedsLightFunction(light, depthPriorityGroup))
            continue;
        const FVisibleLightDPGInfo& info = view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup];
        for (INT i = 0; i < info.VisibleDynamicPrimitives.Num(); i++) {
            const FPrimitiveSceneInfo* const primitive = info.VisibleDynamicPrimitives(i);
            FFirstLightsOf& of = lights.FindOrAdd(primitive);
            const FLOAT strength = GetStrength(light, primitive->Bounds.Origin);
            INT place = of.Num;
            while (place > 0 && of.Strength[place - 1] < strength)
                place--;
            if (place >= 3)
                continue;
            of.Num = std::min(of.Num + 1, 3);
            for (INT j = of.Num - 1; j > place; j--) {
                of.Lights[j] = of.Lights[j - 1];
                of.Strength[j] = of.Strength[j - 1];
            }
            of.Lights[place] = light;
            of.Strength[place] = strength;
        }
    }
}
// the placed meshes of the view that no shadow of the light can fall on: what their shadows leave of the light is all of it
UBOOL FSceneRenderer::FindUnshadowed(const FViewInfo& view, const FLightSceneInfo* light, FBitArray& meshes) const
{
    static const UBOOL bOff = std::getenv("EDAY_SHADOWED_LIGHT_PASS") != nullptr;
    if (bOff)
        return 0;
    TArray<const FProjectedShadowInfo*> shadows;
    for (INT i = 0; i < ProjectedShadows.Num(); i++)
        if (const FProjectedShadowInfo* const shadow = ProjectedShadows(i); shadow->LightSceneInfo == light && shadow->HasSubjectPrimitives() && !shadow->bCut)
            shadows.AddItem(shadow);
    meshes = view.StaticMeshVisibilityMap;
    for (FSetBitIterator it(view.StaticMeshVisibilityMap); it; ++it) {
        const FStaticMesh* const mesh = Scene->StaticMeshes(*it);
        for (INT i = 0; mesh && i < shadows.Num(); i++)
            if (shadows(i)->ReceiverFrustum.IntersectBox(mesh->PrimitiveSceneInfo->Bounds.Origin, mesh->PrimitiveSceneInfo->Bounds.BoxExtent)) {
                meshes.Clear(*it);
                break;
            }
    }
    return 1;
}
static UBOOL DrawDynamicPrimitives(FEmissiveDrawer& drawer, FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup, const FFirstLights* lights = nullptr,
                                   [[maybe_unused]] UBOOL bShared = 0)
{
    for (INT i = 0; i < view.VisibleDynamicPrimitives.Num(); i++) {
#if defined(__vita__)
        if (bShared)
            TwoRecorders::Poll();
#endif
        const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(i);
        if (view.PrimitiveVisibilityMap.IsSet(primitive->Id) && view.PrimitiveViewRelevanceMap(primitive->Id).GetDPG(depthPriorityGroup)) {
            const FFirstLightsOf* const lit = lights ? lights->Find(primitive) : nullptr;
            const UBOOL bLit = lit != nullptr;
            if (bLit) {
                // the light's draws of it are made and kept, not drawn; the device is left as it was before them. shadows
                // thrown onto it by that light are not in them: the light's picture of those is drawn later in the frame
                const FCommandContextRHI before = *context;
                const UBOOL bWasValid = GLightAttenuationIsValid;
                GLightAttenuationIsValid = 0;
                for (INT j = 0; j < lit->Num; j++) {
                    LightInFirstDraw::BeginCapture(primitive, lit->Lights[j], j > 0);
                    TDynamicPrimitiveDrawer<FMeshLightingDrawingPolicyFactory> lightDrawer(context, view, static_cast<BYTE>(depthPriorityGroup), lit->Lights[j], 1);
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
#if defined(__vita__)
// the placed meshes of the first pass in chunks, for two threads to record (TwoRecorders)
struct FFirstPassChunks {
    struct FChunk {
        INT List, First, End; // policies of one of the three lists
        UBOOL bDrawn;
    };
    const FSceneDepthPriorityGroup* Group;
    const FViewInfo* View;
    std::vector<FChunk> Chunks;

    template <class Function>
    static auto WithList(const FSceneDepthPriorityGroup& group, INT list, Function function)
    {
        return list == 0 ? function(group.EmissiveDrawList) : list == 1 ? function(group.EmissiveVertexLightMapDrawList) : function(group.EmissiveLightMapTextureDrawList);
    }
    // about so many draws each as they had the last time. 0 when there is too little to share
    UBOOL Make(const FSceneDepthPriorityGroup& group, const FViewInfo& view)
    {
        constexpr INT drawsOfChunk = 12, mostChunks = 64;
        // (a policy that drew nothing is still gone through)
        constexpr INT costOfDraw = 16;
        Group = &group;
        View = &view;
        Chunks.clear();
        INT total = 0;
        for (INT list = 0; list < 3; list++)
            WithList(group, list, [&](const auto& meshes) {
                for (INT i = 0; i < meshes.NumPolicies(); i++)
                    total += 1 + meshes.NumLastDrawn(i) * costOfDraw;
                return 0;
            });
        if (total < 4 * drawsOfChunk * costOfDraw)
            return 0;
        const INT most = std::max(drawsOfChunk * costOfDraw, total / mostChunks + 1);
        for (INT list = 0; list < 3; list++)
            WithList(group, list, [&](const auto& meshes) {
                const INT num = meshes.NumPolicies();
                for (INT i = 0, first = 0, cost = 0; i < num; i++) {
                    cost += 1 + meshes.NumLastDrawn(i) * costOfDraw;
                    if (cost < most && i + 1 < num)
                        continue;
                    Chunks.push_back({list, first, i + 1, 0});
                    first = i + 1;
                    cost = 0;
                }
                return 0;
            });
        return Chunks.size() > 1;
    }
    static void Draw(void* of, INT chunk, FCommandContextRHI* context)
    {
        FFirstPassChunks& all = *static_cast<FFirstPassChunks*>(of);
        FChunk& at = all.Chunks[static_cast<size_t>(chunk)];
        at.bDrawn = WithList(*all.Group, at.List, [&](const auto& meshes) { return meshes.DrawPolicies(context, *all.View, all.View->StaticMeshVisibilityMap, at.First, at.End); });
    }
    UBOOL HasDrawn() const
    {
        return std::any_of(Chunks.begin(), Chunks.end(), [](const FChunk& chunk) { return chunk.bDrawn; });
    }
};
#endif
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
        // light with it. what the shadows of a light may fall on is left to its pass: its shadow picture is not there yet
        UBOOL bElements = 0;
        if (LightInFirstDraw::IsOn() && depthPriorityGroup == SDPG_World && (ViewFamily.ShowFlags & SHOW_Lit)) {
            STAGE_SCOPE("first pass: lights' draws kept");
            const FCommandContextRHI before = *Context;
            const UBOOL bWasValid = GLightAttenuationIsValid;
            GLightAttenuationIsValid = 0;
            // the strongest at the camera first: a mesh takes three with it
            static std::vector<std::pair<FLOAT, const FLightSceneInfo*>> order;
            order.clear();
            for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it)
                if (const FLightSceneInfo* const light = Scene->Lights(*it); GivesLight(light) && view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup].NumVisiblePrimitives > 0)
                    order.push_back({GetStrength(light, view.ViewOrigin), light});
            std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            for (const auto& entry : order) {
                const FLightSceneInfo* const light = entry.second;
                const UBOOL bShadows = (ViewFamily.ShowFlags & SHOW_DynamicShadows) && light->LightShadowMode != LightShadow_Modulate;
                if (NeedsLightFunction(light, depthPriorityGroup))
                    continue;
                static FBitArray unshadowed;
                const FBitArray* meshes = &view.StaticMeshVisibilityMap;
                if (bShadows && NeedsProjectedShadows(light, depthPriorityGroup)) {
                    if (!FindUnshadowed(view, light, unshadowed))
                        continue;
                    meshes = &unshadowed;
                }
                LightInFirstDraw::BeginCapture(nullptr, light, bElements);
                light->GetDPGInfo(depthPriorityGroup)->DrawStaticMeshes(Context, view, *meshes);
                LightInFirstDraw::EndCapture();
                bElements = 1;
            }
            GLightAttenuationIsValid = bWasValid;
            *Context = before;
        }
        if (bElements)
            LightInFirstDraw::BeginElements();
        UBOOL bShared = 0;
#if defined(__vita__)
        // a second thread draws the placed meshes while this one goes on with the moving things
        static FFirstPassChunks chunks;
        if (chunks.Make(group, view))
            bShared = TwoRecorders::Begin(Context, static_cast<INT>(chunks.Chunks.size()), FFirstPassChunks::Draw, &chunks);
#endif
        if (!bShared) {
            STAGE_SCOPE("first pass: placed meshes");
            drawn |= group.EmissiveDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
            drawn |= group.EmissiveVertexLightMapDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
            drawn |= group.EmissiveLightMapTextureDrawList.DrawVisible(Context, view, view.StaticMeshVisibilityMap);
        }
        if (bElements && !bShared)
            LightInFirstDraw::EndElements();
        STAGE_SCOPE("first pass: moving things");
        // the lines of a drawer come at the end of its scope
        FEmissiveDrawer drawer(Context, view, depthPriorityGroup, {}, 1);
        static FFirstLights firstLights;
        FindFirstLights(view, depthPriorityGroup, firstLights);
        drawn |= DrawDynamicPrimitives(drawer, Context, view, depthPriorityGroup, &firstLights, bShared);
#if defined(__vita__)
        if (bShared) {
            STAGE_SCOPE("first pass: rest of the placed meshes, shared");
            TwoRecorders::End();
            drawn |= chunks.HasDrawn();
            if (bElements)
                LightInFirstDraw::EndElements();
        }
#endif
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
#if defined(__vita__)
    // (the depth is only cleared here for the other groups: with the velocity picture bound its 4 MB were made again after each
    // time they were given back as idle)
    if (depthPriorityGroup != SDPG_World)
        RHISetRenderTargets(GDirect3DDevice, FSurfaceRHIRef(), GSceneDepthSurface);
#else
    if (depthPriorityGroup != SDPG_World)
        RHISetRenderTargets(GDirect3DDevice, GVelocitySurface, GSceneDepthSurface);
#endif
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
