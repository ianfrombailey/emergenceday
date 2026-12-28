#include "UnScenePrivate.h"

#include <iterator>
template <class ShaderType>
static ShaderType* FindShader(const FShaderMap& shaders)
{
    return static_cast<ShaderType*>(shaders.FindRef(&ShaderType::StaticType).Reference);
}

// 825d18d8, 825d1d20, 825d21e8
template <class LightMapPolicy>
TEmissiveDrawingPolicy<LightMapPolicy>::TEmissiveDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance, const ElementDataType& elementData)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<TEmissiveVertexShader<LightMapPolicy>>(GetShaders())),
      PixelShader(FindShader<TEmissivePixelShader<LightMapPolicy>>(GetShaders()))
{
    if constexpr (LightMapPolicy::bTexture)
        std::copy(std::begin(elementData.TextureLightMap->Textures), std::end(elementData.TextureLightMap->Textures), Textures);
}
// 82556b48 with 82557060, 82556dc0 with 82557150
template <class LightMapPolicy>
void TEmissiveDrawingPolicy<LightMapPolicy>::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    VertexShader->SetParameters(context, VertexFactory, view);
    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    // w is how much of the sky and of the baked light is added
    static constexpr FLOAT plain[4] = {1.f, 1.f, 1.f, 0.f}, lit[4] = {0.f, 0.f, 0.f, 1.f};
    SetPixelShaderValue(context, PixelShader, PixelShader->AmbientColorAndSkyFactor, view.Family->ShowFlags & SHOW_Lit ? lit : plain);
    // with the light in the vertices the streams differ between the meshes
    if constexpr (!LightMapPolicy::bVertex)
        VertexFactory->Set(context);
    if constexpr (LightMapPolicy::bTexture) {
        const FShaderParameter& parameter = PixelShader->LightMapTextures;
        for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; i++) {
            FRHIPixelShader* shader = PixelShader->GetPixelShader();
            FTexture* texture = Textures[i]->Resource;
            if (parameter.IsBound()) {
                texture->LastRenderTime = GCurrentTime;
                RHISetSamplerState(context, shader, parameter.BaseIndex + i, texture->SamplerStateRHI, texture->TextureRHI);
            }
        }
    }
    RHISetBoundShaderState(context, state);
}
template <class LightMapPolicy>
void TEmissiveDrawingPolicy<LightMapPolicy>::SetMeshStreams([[maybe_unused]] FCommandContextRHI* context, [[maybe_unused]] const ElementDataType& elementData) const
{
    if constexpr (LightMapPolicy::bVertex)
        VertexFactory->SetVertexLight(context, elementData.VertexLightMap);
}
// 82556bb0, 82556c68, 82556ec8 with 82550080. the sky is set in 82556fc8 and 82557240.
template <class LightMapPolicy>
void TEmissiveDrawingPolicy<LightMapPolicy>::SetMeshRenderState(FCommandContextRHI* context, const FSceneView&, const FPrimitiveSceneInfo* primitive, const FMeshElement& mesh,
                                                                UBOOL bBackFace, const ElementDataType& elementData) const
{
    SetMeshStreams(context, elementData);
    if constexpr (LightMapPolicy::bVertex) {
        const FLightMap1D* lightMap = elementData.VertexLightMap;
        FLOAT scale[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS][4];
        for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; i++) {
            const FVector& vector = lightMap->ScaleVectors[i];
            scale[i][0] = vector.X, scale[i][1] = vector.Y, scale[i][2] = vector.Z, scale[i][3] = 1.f;
        }
        SetVertexShaderValue(context, VertexShader, VertexShader->LightMap, scale[0], NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS);
    }
    if constexpr (LightMapPolicy::bTexture) {
        const FLightMap2D* lightMap = elementData.TextureLightMap;
        const FLOAT scaleBias[4] = {lightMap->CoordinateScale.X, lightMap->CoordinateScale.Y, lightMap->CoordinateBias.Y, lightMap->CoordinateBias.X};
        SetVertexShaderValue(context, VertexShader, VertexShader->LightMap, scaleBias);
        for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; i++) {
            const FVector& vector = lightMap->ScaleVectors[i];
            const FLOAT scale[4] = {vector.X, vector.Y, vector.Z, 1.f};
            SetPixelShaderValue(context, PixelShader, PixelShader->LightMapScale, scale, i);
        }
    }
    static const FLinearColor black = {0.f, 0.f, 0.f, 1.f};
    SetPixelShaderValue(context, PixelShader, PixelShader->UpperSkyColor, &(primitive ? primitive->UpperSkyColor : black).R);
    SetPixelShaderValue(context, PixelShader, PixelShader->LowerSkyColor, &(primitive ? primitive->LowerSkyColor : black).R);
    SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace);
}
// 825d1988, 825d1dd0: the light of the vertices is a stream of three colors after those of the vertices
template <class LightMapPolicy>
FBoundShaderStateRHIRef TEmissiveDrawingPolicy<LightMapPolicy>::CreateBoundShaderState(DWORD dynamicStride) const
{
    if constexpr (!LightMapPolicy::bVertex) {
        return CreateState(VertexShader, PixelShader, dynamicStride);
    } else {
        DWORD strides[MaxVertexElementCount]{};
        for (INT i = 0; i < VertexFactory->NumStreams; i++)
            strides[i] = VertexFactory->Streams[i].Stride;
        strides[VertexFactory->NumStreams] = sizeof(FQuantizedDirectionalLightSample);
        if (dynamicStride)
            strides[0] = dynamicStride;
        FRHIPixelShader* pixel = PixelShader->GetPixelShader();
        return RHICreateBoundShaderState(VertexFactory->DirectionalVertexLightDeclaration, strides, VertexShader->GetVertexShader(), pixel);
    }
}
template <class LightMapPolicy>
INT TEmissiveDrawingPolicy<LightMapPolicy>::Compare(const TEmissiveDrawingPolicy& a, const TEmissiveDrawingPolicy& b)
{
    INT order = ComparePolicies(a, b);
    for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS && order == 0; i++)
        order = CompareAddresses(a.Textures[i], b.Textures[i]);
    return order;
}

// the light map of a mesh when it is there and loaded
static FLightMap* GetReadyLightMap(const FMeshElement& mesh)
{
    FLightMap* lightMap = mesh.LightCacheInterface ? mesh.LightCacheInterface->GetLightMap() : nullptr;
    return lightMap && lightMap->IsReady() ? lightMap : nullptr;
}

template <class LightMapPolicy>
static void DrawEmissive(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, const FPrimitiveSceneInfo* primitive,
                         const typename TEmissiveDrawingPolicy<LightMapPolicy>::ElementDataType& elementData)
{
    const TEmissiveDrawingPolicy<LightMapPolicy> policy(mesh.VertexFactory, mesh.MaterialInstance, elementData);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, view, primitive, mesh, bBackFace, elementData);
    policy.DrawMesh(context, mesh);
}
// 825d1268
UBOOL DrawDynamicEmissive(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, const FPrimitiveSceneInfo* primitive)
{
    const FMaterial* material = mesh.MaterialInstance->GetMaterial();
    if (material->IsDistorted())
        return 0;
    FLightMap* lightMap = nullptr;
    if (material->GetLightingModel() != MLM_Unlit && (view.Family->ShowFlags & SHOW_Lit))
        lightMap = GetReadyLightMap(mesh);
    if (!lightMap)
        DrawEmissive<FNoLightMapPolicy>(context, view, mesh, bBackFace, primitive, {});
    else if (const FLightMap1D* vertexLightMap = lightMap->GetLightMap1D())
        DrawEmissive<FVertexLightMapPolicy>(context, view, mesh, bBackFace, primitive, {vertexLightMap, nullptr});
    else if (const FLightMap2D* textureLightMap = lightMap->GetLightMap2D())
        DrawEmissive<FLightMapTexturePolicy>(context, view, mesh, bBackFace, primitive, {nullptr, textureLightMap});
    return 1;
}

template class TEmissiveDrawingPolicy<FNoLightMapPolicy>;
template class TEmissiveDrawingPolicy<FVertexLightMapPolicy>;
template class TEmissiveDrawingPolicy<FLightMapTexturePolicy>;

template class TStaticMeshDrawList<TEmissiveDrawingPolicy<FNoLightMapPolicy>>;
template class TStaticMeshDrawList<TEmissiveDrawingPolicy<FVertexLightMapPolicy>>;
template class TStaticMeshDrawList<TEmissiveDrawingPolicy<FLightMapTexturePolicy>>;

// 825d1068 with the lists in 825d1620, 825d1a58 and 825d1f18
void FScene::AddStaticMeshToEmissiveLists(FStaticMesh* mesh)
{
    const FMaterialInstance* instance = mesh->MaterialInstance;
    if (instance && instance->GetMaterial()->IsDistorted())
        return;
    FSceneDepthPriorityGroup& group = DepthPriorityGroups[mesh->DepthPriorityGroup];
    FLightMap* lightMap = GetReadyLightMap(*mesh);
    if (!lightMap || instance->GetMaterial()->GetLightingModel() == MLM_Unlit) {
        group.EmissiveDrawList.AddMesh(mesh, {}, {mesh->VertexFactory, instance, {}});
        return;
    }
    const FLightMap2D* textureLightMap = lightMap->GetLightMap2D();
    if (const FLightMap1D* vertexLightMap = lightMap->GetLightMap1D())
        group.EmissiveVertexLightMapDrawList.AddMesh(mesh, {vertexLightMap, nullptr}, {mesh->VertexFactory, instance, {vertexLightMap, nullptr}});
    else if (textureLightMap)
        group.EmissiveLightMapTextureDrawList.AddMesh(mesh, {nullptr, textureLightMap}, {mesh->VertexFactory, instance, {nullptr, textureLightMap}});
}
