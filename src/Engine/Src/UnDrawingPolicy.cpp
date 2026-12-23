#include "UnDrawingPolicy.h"

#include "UnParticleRender.h"

// 825c3c58
void FStaticMesh::LinkDrawList(FDrawListElementLink* link) { DrawListLinks.AddItem(link); }
// 825c3d10
void FStaticMesh::UnlinkDrawList(FDrawListElementLink* link)
{
    const TRefCountPtr<FDrawListElementLink> keep(link);
    for (INT i = 0; i < DrawListLinks.Num(); i++)
        if (DrawListLinks(i) == link)
            DrawListLinks.Remove(i--);
}

// 825c3e90
FMeshDrawingPolicy::FMeshDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : VertexFactory(factory), MaterialInstance(materialInstance), bIsTwoSided(materialInstance->GetMaterial()->IsTwoSided())
{
}
// 825c3ef8, the state is set by 8257bd98
void FMeshDrawingPolicy::SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const
{
    FRasterizerStateInitializerRHI initializer;
    initializer.FillMode = mesh.bWireframe ? FM_Wireframe : FM_Solid;
    initializer.CullMode = (mesh.ReverseCulling != 0) != (bBackFace != 0) ? CM_CCW : CM_CW;
    initializer.DepthBias = mesh.DepthBias;
    initializer.SlopeScaleDepthBias = mesh.SlopeScaleDepthBias;
    RHISetRasterizerStateImmediate(context, initializer);
}
// 825c3f88
void FMeshDrawingPolicy::DrawMesh(FCommandContextRHI* context, const FMeshElement& mesh) const
{
    const EPrimitiveType type = static_cast<EPrimitiveType>(mesh.Type);
    if (!mesh.UseDynamicData) {
        if (mesh.IndexBuffer)
            RHIDrawIndexedPrimitive(context, mesh.IndexBuffer, type, mesh.FirstIndex, mesh.NumPrimitives);
        else
            RHIDrawPrimitive(context, type, mesh.FirstIndex, mesh.NumPrimitives);
        return;
    }
    const auto* order = static_cast<const TArray<FParticleOrder>*>(mesh.DynamicIndexData);
    switch (mesh.ParticleType) {
    case PARTICLE_None:
        if (mesh.DynamicIndexData)
            RHIDrawIndexedPrimitiveUP(context, type, mesh.MinVertexIndex, mesh.MaxVertexIndex - mesh.MinVertexIndex + 1, mesh.NumPrimitives, mesh.DynamicIndexData,
                                      mesh.DynamicIndexStride, mesh.DynamicVertexData, mesh.DynamicVertexStride);
        else
            RHIDrawPrimitiveUP(context, type, mesh.NumPrimitives, mesh.DynamicVertexData, mesh.DynamicVertexStride);
        break;
    case PARTICLE_Sprite: RHIDrawSprites(context, *static_cast<const FDynamicSpriteEmitterData*>(mesh.DynamicVertexData), order); break;
    case PARTICLE_SubUV: RHIDrawSprites(context, *static_cast<const FDynamicSubUVEmitterData*>(mesh.DynamicVertexData), order); break;
    }
}
const FShaderMap& FMeshDrawingPolicy::GetShaders() const
{
    return MaterialInstance->GetMaterial()->ShaderMap->GetMeshShaderMap(VertexFactory->GetType())->Shaders;
}
FBoundShaderStateRHIRef FMeshDrawingPolicy::CreateState(FShader* vertexShader, FShader* pixelShader, DWORD dynamicStride) const
{
    DWORD strides[MaxVertexElementCount];
    VertexFactory->GetStreamStrides(strides);
    if (dynamicStride)
        strides[0] = dynamicStride;
    FRHIPixelShader* pixel = pixelShader->GetPixelShader();
    return RHICreateBoundShaderState(VertexFactory->Declaration, strides, vertexShader->GetVertexShader(), pixel);
}
void FMeshDrawingPolicy::SetMeshShaders(FCommandContextRHI* context, FMeshVertexShader* vertexShader, FMeshPixelShader* pixelShader, const FMeshElement& mesh,
                                        UBOOL bBackFace) const
{
    if (const FVertexFactoryShaderParameters* parameters = vertexShader->VertexFactoryParameters.Parameters)
        parameters->SetLocalToWorld(context, vertexShader, mesh.LocalToWorld, mesh.WorldToLocal);
    pixelShader->MaterialParameters.SetLocalToWorld(context, pixelShader, mesh.MaterialInstance, mesh.LocalToWorld, bBackFace);
    SetMeshRenderState(context, mesh, bBackFace);
}

// 825191e0, 825195c8, 82519ad0 and the same for the other lights
template <class LightPolicy, class ShadowPolicy>
TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::TMeshLightingDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance,
                                                                                  const FLightSceneInfo* light, const FLightInteraction& interaction)
    : FMeshDrawingPolicy(factory, materialInstance), Light(light)
{
    if constexpr (ShadowPolicy::bBaked)
        Shadow = ShadowPolicy::bTexture ? static_cast<const void*>(interaction.ShadowTexture) : interaction.ShadowVertexBuffer;
    const FShaderMap& shaders = GetShaders();
    VertexShader = static_cast<FVertexShaderType*>(shaders.FindRef(&FVertexShaderType::StaticType).Reference);
    PixelShader = static_cast<FPixelShaderType*>(shaders.FindRef(&FPixelShaderType::StaticType).Reference);
}
// 82519318, 82519750, 82519b88 and the same for the other lights. 825148f0 sets the shadow texture.
template <class LightPolicy, class ShadowPolicy>
void TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    if constexpr (ShadowPolicy::bBaked && !ShadowPolicy::bTexture)
        VertexFactory->SetVertexShadow(context, static_cast<const FVertexBuffer*>(Shadow));
    else
        VertexFactory->Set(context);
    if constexpr (ShadowPolicy::bTexture)
        SetTextureParameter(context, PixelShader->GetPixelShader(), PixelShader->ShadowTexture, static_cast<const UTexture2D*>(Shadow)->Resource);
    VertexShader->SetParameters(context, VertexFactory, view);
    VertexShader->SetLight(context, Light);
    PixelShader->SetParameters(context, MaterialInstance, view);
    PixelShader->SetLight(context, Light);
    RHISetBoundShaderState(context, state);
}
// 82519290, 82519680 with 82514990, 82533c20
template <class LightPolicy, class ShadowPolicy>
void TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::SetMeshRenderState(FCommandContextRHI* context, const FSceneView&, const FPrimitiveSceneInfo*, const FMeshElement& mesh,
                                                                               UBOOL bBackFace, const ElementDataType& elementData) const
{
    if constexpr (ShadowPolicy::bTexture) {
        const FLOAT scaleBias[4] = {elementData.ShadowCoordinateScale.X, elementData.ShadowCoordinateScale.Y, elementData.ShadowCoordinateBias.Y,
                                    elementData.ShadowCoordinateBias.X};
        SetVertexShaderValue(context, VertexShader, VertexShader->ShadowCoordinateScaleBias, scaleBias);
    }
    SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace);
}
// 825d1988, 82519c50 with 82514a70: the shadow is a stream of one float after those of the vertices
template <class LightPolicy, class ShadowPolicy>
FBoundShaderStateRHIRef TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::CreateBoundShaderState(DWORD dynamicStride) const
{
    if constexpr (ShadowPolicy::bTexture || !ShadowPolicy::bBaked) {
        return CreateState(VertexShader, PixelShader, dynamicStride);
    } else {
        DWORD strides[MaxVertexElementCount]{};
        for (INT i = 0; i < VertexFactory->NumStreams; i++)
            strides[i] = VertexFactory->Streams[i].Stride;
        strides[VertexFactory->NumStreams] = sizeof(FLOAT);
        if (dynamicStride)
            strides[0] = dynamicStride;
        FRHIPixelShader* pixel = PixelShader->GetPixelShader();
        return RHICreateBoundShaderState(VertexFactory->VertexShadowDeclaration, strides, VertexShader->GetVertexShader(), pixel);
    }
}
template <class LightPolicy, class ShadowPolicy>
INT TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::Compare(const TMeshLightingDrawingPolicy& a, const TMeshLightingDrawingPolicy& b)
{
    if (const INT order = ComparePolicies(a, b))
        return order;
    return CompareAddresses(a.Shadow, b.Shadow);
}

// 82518490
template <class LightPolicy>
UBOOL TLightSceneDPGInfo<LightPolicy>::DrawStaticMeshes(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap) const
{
    UBOOL drawn = NoStaticShadowingDrawList.DrawVisible(context, view, visibilityMap);
    drawn |= ShadowTextureDrawList.DrawVisible(context, view, visibilityMap);
    drawn |= ShadowVertexBufferDrawList.DrawVisible(context, view, visibilityMap);
    return drawn;
}
// 825184f8
template <class LightPolicy>
INT TLightSceneDPGInfo<LightPolicy>::AttachStaticMesh(const FLightSceneInfo* light, FStaticMesh* mesh)
{
    FLightInteraction interaction;
    if (mesh->LightCacheInterface)
        interaction = mesh->LightCacheInterface->GetInteraction(light);
    switch (interaction.Type) {
    case LIT_CachedShadowMap1D:
        ShadowVertexBufferDrawList.AddMesh(mesh, {}, {mesh->VertexFactory, mesh->MaterialInstance, light, interaction});
        break;
    case LIT_CachedShadowMap2D:
        ShadowTextureDrawList.AddMesh(mesh, {interaction.ShadowCoordinateScale, interaction.ShadowCoordinateBias},
                                      {mesh->VertexFactory, mesh->MaterialInstance, light, interaction});
        break;
    case LIT_Uncached:
        NoStaticShadowingDrawList.AddMesh(mesh, {}, {mesh->VertexFactory, mesh->MaterialInstance, light, interaction});
        break;
    }
    return interaction.Type;
}
template <class Policy>
static UBOOL DrawWithPolicy(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh, UBOOL bBackFace,
                            const FPrimitiveSceneInfo* primitive, const FLightInteraction& interaction)
{
    const Policy policy(mesh.VertexFactory, mesh.MaterialInstance, light, interaction);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, view, primitive, mesh, bBackFace, {interaction.ShadowCoordinateScale, interaction.ShadowCoordinateBias});
    policy.DrawMesh(context, mesh);
    return 1;
}
// 82518660
template <class LightPolicy>
UBOOL TLightSceneDPGInfo<LightPolicy>::DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh,
                                                       UBOOL bBackFace, UBOOL, const FPrimitiveSceneInfo* primitive) const
{
    FLightInteraction interaction;
    if (mesh.LightCacheInterface)
        interaction = mesh.LightCacheInterface->GetInteraction(light);
    switch (interaction.Type) {
    case LIT_CachedShadowMap1D: return DrawWithPolicy<TPolicy<FShadowVertexBufferPolicy>>(context, view, light, mesh, bBackFace, primitive, interaction);
    case LIT_CachedShadowMap2D: return DrawWithPolicy<TPolicy<FShadowTexturePolicy>>(context, view, light, mesh, bBackFace, primitive, interaction);
    case LIT_Uncached: return DrawWithPolicy<TPolicy<FNoStaticShadowingPolicy>>(context, view, light, mesh, bBackFace, primitive, interaction);
    default: return 0;
    }
}
template struct TLightSceneDPGInfo<FDirectionalLightPolicy>;
template struct TLightSceneDPGInfo<FPointLightPolicy>;
template struct TLightSceneDPGInfo<FSpotLightPolicy>;
