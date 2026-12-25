#include <cfloat>

#include "PortCensus.h"
#include "UnScenePrivate.h"

const FSceneViewFog GNoFog = {{}, {}, {}, {FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX}, {{0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}}, {}};

// 825d56b0, 825d5ab0
template <class BlendPolicy>
void TTranslucencyVertexShader<BlendPolicy>::SetParameters(FCommandContextRHI* context, const FVertexFactory* factory, const FMaterialInstance* materialInstance,
                                                           const FSceneView& view)
{
    SetView(context, factory, view, ViewProjectionMatrix, CameraPosition);
    // a decal has no fog of its own
    const FSceneViewFog& fog = materialInstance->GetMaterial()->IsDecalMaterial() ? GNoFog : static_cast<const FViewInfo&>(view).Fog;
    SetVertexShaderValue(context, this, FogMinHeight, fog.MinHeight);
    SetVertexShaderValue(context, this, FogMaxHeight, fog.MaxHeight);
    SetVertexShaderValue(context, this, FogInScattering, &fog.InScattering[0].R, 4);
    SetVertexShaderValue(context, this, FogDistanceScale, fog.DistanceScale);
    SetVertexShaderValue(context, this, FogExtinctionDistance, fog.ExtinctionDistance);
    SetVertexShaderValue(context, this, FogStartDistance, fog.StartDistance);
}

template <class ShaderType>
static ShaderType* FindShader(const FShaderMap& shaders)
{
    return static_cast<ShaderType*>(shaders.FindRef(&ShaderType::StaticType).Reference);
}
template <class BlendPolicy>
TTranslucencyDrawingPolicy<BlendPolicy>::TTranslucencyDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<TTranslucencyVertexShader<BlendPolicy>>(GetShaders())),
      PixelShader(FindShader<TTranslucencyPixelShader<BlendPolicy>>(GetShaders()))
{
}
// 825d4a58, 825d4b30, 825d4c80. the alpha of the picture stays as it is.
template <class BlendPolicy>
void TTranslucencyDrawingPolicy<BlendPolicy>::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    VertexShader->SetParameters(context, VertexFactory, MaterialInstance, view);
    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    if constexpr (BlendPolicy::BlendMode == BLEND_Translucent)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha, BO_Add, BF_Zero, BF_One>::GetRHI());
    else if constexpr (BlendPolicy::BlendMode == BLEND_Additive)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_One, BO_Add, BF_Zero, BF_One>::GetRHI()); // 825d63f8
    else
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_Zero, BF_SourceColor, BO_Add, BF_Zero, BF_One>::GetRHI()); // 825d64a8
    VertexFactory->Set(context);
    RHISetBoundShaderState(context, state);
}

template <class BlendPolicy>
static void DrawTranslucent(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh)
{
    const TTranslucencyDrawingPolicy<BlendPolicy> policy(mesh.VertexFactory, mesh.MaterialInstance);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, mesh, 0);
    policy.DrawMesh(context, mesh);
}
// 825d3f70: the back faces of a two sided mesh come with the front, a lit material is drawn by its lights
UBOOL DrawDynamicTranslucent(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog)
{
    if (!mesh.MaterialInstance || bBackFace)
        return 0;
    const FMaterial* material = mesh.MaterialInstance->GetMaterial();
    const BYTE blendMode = material->GetBlendMode();
    if (blendMode == BLEND_Opaque || blendMode == BLEND_Masked || material->GetLightingModel() != MLM_Unlit)
        return 0;
    const UBOOL decal = material->IsDecalMaterial();
    if (bPreFog && !decal)
        return 0;
    switch (blendMode) {
    case BLEND_Translucent: DrawTranslucent<FBlendTranslucentPolicy>(context, view, mesh); return 1;
    case BLEND_Additive: DrawTranslucent<FBlendAdditivePolicy>(context, view, mesh); return 1;
    case BLEND_Modulate:
        if (decal && !bPreFog)
            return 0;
        DrawTranslucent<FBlendModulatePolicy>(context, view, mesh);
        return 1;
    default: return 0;
    }
}

// 825d65b8
UBOOL DrawViewElementsTranslucent(FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup)
{
    const TArray<FViewMeshElement*>& elements = view.MeshElements[depthPriorityGroup];
    for (INT i = 0; i < elements.Num(); i++) {
        const FViewMeshElement& mesh = *elements(i);
        const INT sides = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 2 : 1;
        for (INT backFace = 0; backFace < sides; backFace++)
            DrawDynamicTranslucent(context, view, mesh, backFace, 0);
    }
    return elements.Num() != 0;
}

// the two loops of 825d4458
static UBOOL DrawSorted(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup, const TArray<FSortedPrimitive>& primitives)
{
    TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> drawer(context, view, depthPriorityGroup, {}, 0);
    UBOOL drawn = 0;
    for (INT i = 0; i < primitives.Num(); i++) {
        const FPrimitiveSceneInfo* primitive = primitives(i).Primitive;
        if (!view.PrimitiveVisibilityMap.IsSet(primitive->Id))
            continue;
        const FPrimitiveViewRelevance& relevance = view.PrimitiveViewRelevanceMap(primitive->Id);
        if (relevance.bDynamicRelevance) {
            drawer.SetPrimitive(primitive);
            primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
        }
        if (relevance.bStaticRelevance)
            for (INT j = 0; j < primitive->StaticMeshes.Num(); j++)
                drawn |= DrawDynamicTranslucent(context, view, *primitive->StaticMeshes(j), 0, 0);
    }
    return drawn | drawer.HasDrawn();
}
// 825d4458
UBOOL FTranslucentPrimitiveSet::Draw(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup) const
{
    UBOOL drawn = DrawViewElementsTranslucent(context, view, depthPriorityGroup);
    if (Primitives.Num())
        drawn |= DrawSorted(context, view, depthPriorityGroup, Primitives);
    if (SceneColorPrimitives.Num()) {
        if (drawn)
            FinishRenderingSceneColor();
        drawn |= DrawSorted(context, view, depthPriorityGroup, SceneColorPrimitives);
    }
    return drawn;
}

// 825d4868
UBOOL FSceneRenderer::RenderTranslucency(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "translucency");
    UBOOL needed = 0;
    for (INT i = 0; i < Views.Num() && !needed; i++) {
        const FTranslucentPrimitiveSet& set = Views(i).TranslucentPrimitives[depthPriorityGroup];
        needed = set.Primitives.Num() + set.SceneColorPrimitives.Num() != 0 || (Views(i).TranslucentMeshGroups >> depthPriorityGroup & 1);
    }
    if (!needed)
        return 0;
    RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
    RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        SetViewport(view);
        drawn |= view.TranslucentPrimitives[depthPriorityGroup].Draw(Context, view, depthPriorityGroup);
    }
    return drawn;
}
