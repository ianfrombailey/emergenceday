// what bends the picture behind it: the offsets of the meshes are added up in one target, then the scene is drawn through them.
#include "PortCensus.h"
#include "UnBatchedElements.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderGlobal.h"
#include "UnShaderShadow.h"

template <class ShaderType>
static ShaderType* FindShader(const FShaderMap& shaders)
{
    return static_cast<ShaderType*>(shaders.FindRef(&ShaderType::StaticType).Reference);
}

// 825d8358
FDistortionDrawingPolicy::FDistortionDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<TDistortionMeshVertexShader<FDistortMeshAccumulatePolicy>>(GetShaders())),
      PixelShader(FindShader<TDistortionMeshPixelShader<FDistortMeshAccumulatePolicy>>(GetShaders()))
{
}
// 825d8408
void FDistortionDrawingPolicy::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    VertexShader->SetParameters(context, VertexFactory, view);
    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    VertexFactory->Set(context);
    RHISetBoundShaderState(context, state);
}
// 825d8160
UBOOL DrawDynamicDistortion(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace)
{
    if (bBackFace)
        return 0;
    const FDistortionDrawingPolicy policy(mesh.VertexFactory, mesh.MaterialInstance);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, mesh, 0);
    policy.DrawMesh(context, mesh);
    return 1;
}

namespace {
struct FDistortionDrawingPolicyFactory {
    struct ContextType {};
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType&, const FMeshElement& mesh, UBOOL bBackFace, UBOOL,
                                 const FPrimitiveSceneInfo*, INT)
    {
        return mesh.MaterialInstance->GetMaterial()->IsDistorted() && DrawDynamicDistortion(context, view, mesh, bBackFace);
    }
};
} // namespace

// 825d8240, returns 1 when the view has meshes of its own
static UBOOL DrawViewElementsDistortion(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup)
{
    const TArray<FViewMeshElement*>& elements = view.MeshElements[depthPriorityGroup];
    for (INT i = 0; i < elements.Num(); i++) {
        const FMaterial* material = elements(i)->MaterialInstance->GetMaterial();
        const INT sides = material->IsTwoSided() ? 2 : 1;
        for (INT backFace = 0; backFace < sides; backFace++)
            if (material->IsDistorted())
                DrawDynamicDistortion(context, view, *elements(i), backFace);
    }
    return elements.Num() != 0;
}

// 825d6b30
static UBOOL DrawAccumulatedOffsets(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup)
{
    UBOOL drawn = DrawViewElementsDistortion(context, view, depthPriorityGroup);
    const TArray<const FPrimitiveSceneInfo*>& primitives = view.DistortionPrimitives[depthPriorityGroup];
    if (!primitives.Num())
        return drawn;
    TDynamicPrimitiveDrawer<FDistortionDrawingPolicyFactory> drawer(context, view, depthPriorityGroup, {}, 0);
    for (INT i = 0; i < primitives.Num(); i++) {
        const FPrimitiveSceneInfo* primitive = primitives(i);
        const FPrimitiveViewRelevance& relevance = view.PrimitiveViewRelevanceMap(primitive->Id);
        if (relevance.bDynamicRelevance) {
            drawer.SetPrimitive(primitive);
            primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
        }
        if (!relevance.bStaticRelevance)
            continue;
        for (INT j = 0; j < primitive->StaticMeshes.Num(); j++) {
            const FStaticMesh& mesh = *primitive->StaticMeshes(j);
            const FMaterial* material = mesh.MaterialInstance ? mesh.MaterialInstance->GetMaterial() : nullptr;
            if (material && material->GetBlendMode() != BLEND_Opaque && material->GetBlendMode() != BLEND_Masked && material->IsDistorted())
                drawn |= DrawDynamicDistortion(context, view, mesh, 0);
        }
    }
    return drawn | drawer.HasDrawn();
}

// 825d6e08: the scene again, each pixel from where the offsets point to
static void DrawBentScene(FCommandContextRHI* context, const FViewInfo& view)
{
    const FShaderMap& shaders = *GetGlobalShaderMap(SP_XBOXD3D);
    auto* const vertexShader = FindShader<FDistortionApplyScreenVertexShader>(shaders); // 82c0e444
    SetVertexShaderValue(context, vertexShader, vertexShader->Transform, &MatrixIdentity.XPlane.X, 4);
    auto* const pixelShader = FindShader<FDistortionApplyScreenPixelShader>(shaders); // 82c0e49c
    // 825d6960
    SetTextureParameter(context, pixelShader, pixelShader->AccumulatedDistortionTexture, TStaticSamplerState<>::GetRHI(), GLightAttenuationTexture);
    SetTextureParameter(context, pixelShader, pixelShader->SceneColorTexture, TStaticSamplerState<>::GetRHI(), GSceneColorRawTexture);

    static FBoundShaderStateRHIRef state; // 82c0e4f4
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {sizeof(FBatchedVertex)};
        state = RHICreateBoundShaderState(GetSimpleElementVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    RHISetBoundShaderState(context, state);
    RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    RHISetBlendState(context, TStaticBlendState<>::GetRHI());

    // half a pixel further out, so that the middle of a pixel meets the middle of a texel
    const FLOAT width = static_cast<FLOAT>(static_cast<INT>(view.SizeX)), height = static_cast<FLOAT>(static_cast<INT>(view.SizeY));
    const FLOAT left = -1.f - 0.5f / width * 2.f, right = left + 2.f;
    const FLOAT top = 1.f + 0.5f / height * 2.f, bottom = top - 2.f;
    const FLOAT texelU = 1.f / static_cast<FLOAT>(GSceneRenderTargets.BufferSizeX), texelV = 1.f / static_cast<FLOAT>(GSceneRenderTargets.BufferSizeY);
    const FLOAT u0 = static_cast<FLOAT>(view.RenderTargetX) * texelU, u1 = texelU * width + u0;
    const FLOAT v0 = static_cast<FLOAT>(view.RenderTargetY) * texelV, v1 = texelV * height + v0;
    const auto makeVertex = [&](FLOAT x, FLOAT y, FLOAT u, FLOAT v) {
        FBatchedVertex vertex{};
        vertex.Position[0] = x;
        vertex.Position[1] = y;
        vertex.Position[3] = 1.f;
        vertex.TextureCoordinate = {u, v};
        vertex.Color = {1.f, 1.f, 1.f, 1.f};
        return vertex;
    };
    const FBatchedVertex vertices[4] = {makeVertex(left, top, u0, v0), makeVertex(right, top, u1, v0), makeVertex(right, bottom, u1, v1),
                                        makeVertex(left, bottom, u0, v1)};
    RHIDrawPrimitiveUP(context, PT_TriangleFan, 2, vertices, sizeof(FBatchedVertex));
}

// 825d7438
UBOOL FSceneRenderer::RenderDistortion(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "distortion");
    if (!KeepsEffect("distortion"))
        return 0;
    UBOOL needed = 0;
    for (INT i = 0; i < Views.Num() && !needed; i++)
        needed = Views(i).DistortionPrimitives[depthPriorityGroup].Num() > 0 || (Views(i).DistortionMeshGroups >> depthPriorityGroup & 1);
    if (!needed)
        return 0;

    RHICopyToResolveTarget(GSceneColorRawSurface, 1, FResolveParams());
    // the offsets take the memory of the light that is left by the shadows
    RHISetRenderTargets(GDirect3DDevice, GLightAttenuationSurface, GSceneDepthSurface);
    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        SetViewport(view);
        RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
        RHIClear(Context, Clear_Color, 0, GInvertZ ? 1.f : 0.f, {0.f, 0.f, 0.f, 0.f});
        RHISetBlendState(Context, TStaticBlendState<BO_Add, BF_One, BF_One, BO_Add, BF_One, BF_One>::GetRHI()); // 825d7f40
        drawn |= DrawAccumulatedOffsets(Context, view, depthPriorityGroup);
    }
    RHICopyToResolveTarget(GLightAttenuationSurface, 0, FResolveParams());

    if (!drawn) {
        if (TargetsShareMemory())
            RHICopyFromResolveTargetFast(GSceneColorRawSurface);
        RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
        return 1;
    }
    RHISetRenderTargets(GDirect3DDevice, GSceneColorRawSurface, GSceneDepthSurface);
    for (INT i = 0; i < Views.Num(); i++) {
        SetViewport(Views(i));
        RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());
        DrawBentScene(Context, Views(i));
    }
    return drawn;
}
