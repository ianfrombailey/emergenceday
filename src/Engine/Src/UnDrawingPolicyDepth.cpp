#include <cmath>

#include "PortCensus.h"
#include "UnScenePrivate.h"
#include "UnWorld.h"
#include "UnParticleRender.h"

template <class ShaderType>
static ShaderType* FindShader(const FShaderMap& shaders)
{
    return static_cast<ShaderType*>(shaders.FindRef(&ShaderType::StaticType).Reference);
}
static void SetFactoryView(FCommandContextRHI* context, FMeshVertexShader* shader, const FVertexFactory* factory, const FSceneView& view)
{
    if (const FVertexFactoryShaderParameters* parameters = shader->VertexFactoryParameters.Parameters)
        parameters->Set(context, shader, factory, &view);
}
const FMaterialInstance* GetDefaultMaterialInstance() { return GEngine->DefaultMaterial->GetInstance(0); }

// 825bafe8
FShadowDepthDrawingPolicy::FShadowDepthDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance, const FProjectedShadowInfo* shadow)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<FShadowDepthVertexShader>(GetShaders())),
      PixelShader(FindShader<FShadowDepthPixelShader>(GetShaders())), Shadow(shadow)
{
}
FBoundShaderStateRHIRef FShadowDepthDrawingPolicy::CreateBoundShaderState(DWORD dynamicStride) const
{
    FRHIPixelShader* const own = GetShadowDepthPixelShader(*Shadow);
    if (!own)
        return CreateState(VertexShader, PixelShader, dynamicStride);
    DWORD strides[MaxVertexElementCount];
    VertexFactory->GetStreamStrides(strides);
    if (dynamicStride)
        strides[0] = dynamicStride;
    return RHICreateBoundShaderState(VertexFactory->Declaration, strides, VertexShader->GetVertexShader(), own);
}
// 825bb0a0 with 825b9d88 for the vertices and 825ba050 for the pixels
void FShadowDepthDrawingPolicy::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    SetFactoryView(context, VertexShader, VertexFactory, view);
    SetVertexShaderValue(context, VertexShader, VertexShader->ShadowMatrix, &Shadow->SubjectAndReceiverMatrix.XPlane.X, 4);
    SetVertexShaderValue(context, VertexShader, VertexShader->ProjectionMatrix, &Shadow->SubjectMatrix.XPlane.X, 4);

    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    PixelShader->GetPixelShader();
    SetPixelShaderValue(context, PixelShader->InvMaxSubjectDepth, 1.f / Shadow->MaxSubjectDepth);
    FLOAT depthBias = GEngine->DepthBias;
    if (ShouldUseBranchingShadows(Shadow->LightSceneInfo->ShadowTechnique))
        depthBias += 0.005f;
    SetPixelShaderValue(context, PixelShader->DepthBias, depthBias);

    VertexFactory->Set(context);
    RHISetBoundShaderState(context, state);
}

// 825ce0e8
FHitProxyDrawingPolicy::FHitProxyDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<FHitProxyVertexShader>(GetShaders())),
      PixelShader(FindShader<FHitProxyPixelShader>(GetShaders()))
{
}
// 825ce198
void FHitProxyDrawingPolicy::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    SetFactoryView(context, VertexShader, VertexFactory, view);
    SetVertexShaderValue(context, VertexShader, VertexShader->ViewProjectionMatrix, &view.ViewProjectionMatrix.XPlane.X, 4);
    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    VertexFactory->Set(context);
    RHISetBoundShaderState(context, state);
}
// 825cdfb8 for the colour, the rest is in 825ce2a0
void FHitProxyDrawingPolicy::SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace, INT hitProxyId) const
{
    SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace);
    constexpr FLOAT scale = 1.f / 255.f;
    const FLOAT color[4] = {(hitProxyId >> 16 & 0xff) * scale, (hitProxyId >> 8 & 0xff) * scale, (hitProxyId & 0xff) * scale, 0.f};
    SetPixelShaderValue(context, PixelShader, PixelShader->HitProxyId, color);
}

// 825ce550
FDepthDrawingPolicy::FDepthDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<FDepthOnlyVertexShader>(GetShaders())),
      PixelShader(FindShader<FDepthOnlyPixelShader>(GetShaders()))
{
}
// 825ce600
void FDepthDrawingPolicy::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    SetFactoryView(context, VertexShader, VertexFactory, view);
    SetVertexShaderValue(context, VertexShader, VertexShader->ViewProjectionMatrix, &view.ViewProjectionMatrix.XPlane.X, 4);
    if (MaterialInstance->GetMaterial()->GetBlendMode() != BLEND_Opaque)
        PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    VertexFactory->Set(context);
    RHISetBoundShaderState(context, state);
}
// 825ce738: a solid material needs no pixel shader
FBoundShaderStateRHIRef FDepthDrawingPolicy::CreateBoundShaderState(DWORD dynamicStride) const
{
    if (MaterialInstance->GetMaterial()->GetBlendMode() != BLEND_Opaque)
        return CreateState(VertexShader, PixelShader, dynamicStride);
    DWORD strides[MaxVertexElementCount];
    VertexFactory->GetStreamStrides(strides);
    if (dynamicStride)
        strides[0] = dynamicStride;
    return RHICreateBoundShaderState(VertexFactory->Declaration, strides, VertexShader->GetVertexShader(), nullptr);
}

// 825cf7a8
FVelocityDrawingPolicy::FVelocityDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<FVelocityVertexShader>(GetShaders())),
      PixelShader(FindShader<FVelocityPixelShader>(GetShaders()))
{
}
// 825cf8d0 with 825cf300 for the vertices
void FVelocityDrawingPolicy::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    RHISetBoundShaderState(context, state);
    SetFactoryView(context, VertexShader, VertexFactory, view);
    SetVertexShaderValue(context, VertexShader, VertexShader->ViewProjectionMatrix, &view.ViewProjectionMatrix.XPlane.X, 4);
    SetVertexShaderValue(context, VertexShader, VertexShader->PrevViewProjectionMatrix, &view.PrevViewProjectionMatrix.XPlane.X, 4);
    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    VertexFactory->Set(context);
}
// 825cf968 with 825cf618 for the pixels. the console keeps the view in the pixel shader.
void FVelocityDrawingPolicy::SetMeshRenderState(FCommandContextRHI* context, const FSceneView& view, const FPrimitiveSceneInfo* primitive, const FMeshElement& mesh,
                                                UBOOL bBackFace) const
{
    SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace);
    SetVertexShaderValue(context, VertexShader, VertexShader->PreviousLocalToWorld, &mesh.PreviousLocalToWorld.XPlane.X, 4);

    const FLOAT maxVelocity = view.MotionBlurMaxVelocity * 0.0125f;
    const FLOAT amount = view.State->MotionBlurTimeScale * view.MotionBlurAmount * primitive->Component->MotionBlurScale;
    FLOAT scale[4] = {0.f, 0.f, 0.0002f, 0.9998f};
    if (maxVelocity > 0.0001f) {
        scale[0] = amount / maxVelocity * 0.5f;
        scale[1] = amount * 0.5f / (maxVelocity / view.SizeX * view.SizeY);
    }
    SetPixelShaderValue(context, PixelShader, PixelShader->IndividualVelocityScale, scale);
}

// 825bb1a0
UBOOL DrawDynamicShadowDepth(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo* shadow, const FMeshElement& mesh, UBOOL bBackFace)
{
    const FMaterialInstance* instance = mesh.MaterialInstance;
    if (!instance->GetMaterial()->IsMasked())
        instance = GetDefaultMaterialInstance();
    const FShadowDepthDrawingPolicy policy(mesh.VertexFactory, instance, shadow);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, mesh, bBackFace);
    policy.DrawMesh(context, mesh);
    return 1;
}
// 825ce2a0
UBOOL DrawDynamicHitProxy(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, INT hitProxyId)
{
    const FMaterialInstance* instance = mesh.MaterialInstance;
    const FMaterial* material = instance->GetMaterial();
    if (!material->IsMasked() && !material->IsTwoSided())
        instance = GetDefaultMaterialInstance();
    const FHitProxyDrawingPolicy policy(mesh.VertexFactory, instance);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, mesh, 0, hitProxyId);
    policy.DrawMesh(context, mesh);
    return 1;
}
// 825ce858
UBOOL DrawDynamicDepth(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace)
{
    if (mesh.MaterialInstance->GetMaterial()->GetBlendMode() != BLEND_Opaque)
        return 0;
    const FDepthDrawingPolicy policy(mesh.VertexFactory, GetDefaultMaterialInstance());
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, mesh, bBackFace);
    policy.DrawMesh(context, mesh);
    return 1;
}
// 825574a0
UBOOL IsSameMatrix(const FMatrix& a, const FMatrix& b)
{
    for (INT row = 0; row < 4; row++)
        for (INT column = 0; column < 4; column++)
            if (std::fabs((&(&a.XPlane)[row].X)[column] - (&(&b.XPlane)[row].X)[column]) > 0.0001f)
                return 0;
    return 1;
}
// 825cfb70
UBOOL DrawDynamicVelocity(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, const FPrimitiveSceneInfo* primitive)
{
    const FMaterialInstance* instance = mesh.MaterialInstance;
    const FMaterial* material = instance->GetMaterial();
    const BYTE blendMode = material->GetBlendMode();
    if (blendMode != BLEND_Opaque && (blendMode != BLEND_Masked || material->IsDecalMaterial()))
        return 0;
    // a mesh that stands still has the velocity of the camera, unless its own scale differs
    if (!(std::fabs(primitive->Component->MotionBlurScale - 1.f) > 0.0001f) && IsSameMatrix(mesh.LocalToWorld, mesh.PreviousLocalToWorld))
        return 0;
    if (!material->IsMasked() && !material->IsTwoSided())
        instance = GetDefaultMaterialInstance();
    const FVelocityDrawingPolicy policy(mesh.VertexFactory, instance);
    if (!policy.IsSupported())
        return 0;
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, view, primitive, mesh, bBackFace);
    policy.DrawMesh(context, mesh);
    return 1;
}

template class TStaticMeshDrawList<FDepthDrawingPolicy>;
template class TStaticMeshDrawList<FVelocityDrawingPolicy>;
template class TStaticMeshDrawList<FShadowDepthDrawingPolicy>;

template class TDynamicPrimitiveDrawer<FShadowDepthDrawingPolicyFactory>;

// 825bc8a0 with the list in 825be050
void FProjectedShadowInfo::AddSubjectPrimitive(const FPrimitiveSceneInfo* primitive)
{
    if (primitive->StaticMeshes.Num() == 0) {
        DynamicSubjectPrimitives.AddItem(primitive);
        return;
    }
    for (INT i = 0; i < primitive->StaticMeshes.Num(); i++) {
        FStaticMesh* mesh = primitive->StaticMeshes(i);
        const FMaterialInstance* instance = mesh->MaterialInstance;
        if (!instance->GetMaterial()->IsMasked())
            instance = GetDefaultMaterialInstance();
        SubjectStaticMeshes.AddMesh(mesh, {}, FShadowDepthDrawingPolicy(mesh->VertexFactory, instance, this));
    }
}
// 825cfa68 with the list in 825d0458. a policy without its shaders is kept as well.
void FScene::AddStaticMeshToVelocityList(FStaticMesh* mesh)
{
    const FMaterialInstance* instance = mesh->MaterialInstance;
    const FMaterial* material = instance->GetMaterial();
    const BYTE blendMode = material->GetBlendMode();
    if ((blendMode != BLEND_Opaque && blendMode != BLEND_Masked) || material->IsDecalMaterial())
        return;
    if (!material->IsMasked() && !material->IsTwoSided())
        instance = GetDefaultMaterialInstance();
    DepthPriorityGroups[mesh->DepthPriorityGroup].VelocityDrawList.AddMesh(mesh, {}, FVelocityDrawingPolicy(mesh->VertexFactory, instance));
}

static UBOOL IsInDPG(const FPrimitiveViewRelevance& relevance, DWORD depthPriorityGroup)
{
    switch (depthPriorityGroup) {
    case SDPG_UnrealEdBackground: return relevance.bUnrealEdBackgroundDPG;
    case SDPG_World: return relevance.bWorldDPG;
    case SDPG_Foreground: return relevance.bForegroundDPG;
    case SDPG_UnrealEdForeground: return relevance.bUnrealEdForegroundDPG;
    default: return 0;
    }
}
// 825cfd58
void FSceneRenderer::RenderVelocities(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "velocities");
    // (only the motion blur reads them)
    if (!KeepsEffect("motionblur"))
        return;
    RHISetRenderTargets(GDirect3DDevice, GVelocitySurface, GSceneDepthSurface);
    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        FViewInfo& view = Views(i);
        if (!view.bNeedsVelocities)
            continue;
        SetViewport(view);
        RHIClear(Context, Clear_Color, 0, GInvertZ ? 0.f : 1.f, {0.f, 0.f, 0.f, 1.f});
        RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
        RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());

        for (INT j = 0; j < Scene->StaticMeshes.Num(); j++) {
            const FStaticMesh* mesh = Scene->StaticMeshes(j);
            if (mesh && view.StaticMeshVisibilityMap.IsSet(j) && (!view.State || !mesh->PrimitiveSceneInfo->bStatic))
                view.StaticMeshVelocityMap.Set(j);
        }
        Scene->DepthPriorityGroups[depthPriorityGroup].VelocityDrawList.DrawVisible(Context, view, view.StaticMeshVelocityMap);
        drawn = 1;

        TDynamicPrimitiveDrawer<FVelocityDrawingPolicyFactory> drawer(Context, view, depthPriorityGroup, {}, 0);
        for (INT j = 0; j < view.VisibleDynamicPrimitives.Num(); j++) {
            const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(j);
            if (view.PrimitiveVisibilityMap.IsSet(primitive->Id) && !primitive->bStatic &&
                IsInDPG(view.PrimitiveViewRelevanceMap(primitive->Id), depthPriorityGroup)) {
                drawer.SetPrimitive(primitive);
                primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
            }
        }

        // what is held in front of the view gets no blur, whatever is behind it
        RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());
        const FLOAT maxVelocity = view.MotionBlurMaxVelocity;
        view.MotionBlurMaxVelocity = 0.f;
        TDynamicPrimitiveDrawer<FVelocityDrawingPolicyFactory> foregroundDrawer(Context, view, SDPG_Foreground, {}, 0);
        for (INT j = 0; j < view.VisibleDynamicPrimitives.Num(); j++) {
            const FPrimitiveSceneInfo* primitive = view.VisibleDynamicPrimitives(j);
            if (!primitive->bStatic && view.PrimitiveViewRelevanceMap(primitive->Id).bForegroundDPG) {
                foregroundDrawer.SetPrimitive(primitive);
                primitive->Proxy->DrawDynamicElements(&foregroundDrawer, &view, SDPG_Foreground);
            }
        }
        view.MotionBlurMaxVelocity = maxVelocity;
        RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());
    }
    if (drawn)
        RHICopyToResolveTarget(GVelocitySurface, 1, FResolveParams());
}
