#include "UnShaderMesh.h"

#include "UnShaderShadow.h"

// 825b1d60
void FMaterialPixelShaderParameters::Bind(const FMaterial* material, const FShaderParameterMap& map)
{
    const auto bindList = [&](const TCHAR* format, INT count, EType type) {
        for (INT i = 0; i < count; i++) {
            FUniform uniform{type, i, {}};
            uniform.Parameter.Bind(map, *Printf(format, i), 1);
            if (uniform.Parameter.IsBound())
                Uniforms.AddItem(uniform);
        }
    };
    bindList(TEXT("UniformScalar_%u"), material->UniformScalarExpressions.Num(), MPT_Scalar);
    bindList(TEXT("UniformVector_%u"), material->UniformVectorExpressions.Num(), MPT_Vector);
    bindList(TEXT("Texture2D_%u"), material->Uniform2DTextureExpressions.Num(), MPT_Texture2D);
    bindList(TEXT("TextureCube_%u"), material->UniformCubeTextureExpressions.Num(), MPT_TextureCube);
    LocalToWorldMatrix.Bind(map, TEXT("LocalToWorldMatrix"), 1);
    WorldToViewMatrix.Bind(map, TEXT("WorldToViewMatrix"), 1);
    SceneTextures.Bind(map);
    TwoSidedSign.Bind(map, TEXT("TwoSidedSign"), 1);
}

// three rows, the last one is not sent
static void SetMatrixRows(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FMatrix& m)
{
    for (INT row = 0; row < 3; row++)
        SetPixelShaderValue(context, shader, parameter, &(&m.XPlane)[row].X, row);
}

// 825b2530
void FMaterialPixelShaderParameters::Set(FCommandContextRHI* context, FShader* shader, const FMaterialInstance* materialInstance,
                                         const FSceneView& view) const
{
    const FMaterialRenderContext materialContext{materialInstance, view.Family->CurrentTime, view.Family->CurrentRealTime};
    const FMaterial* material = materialInstance->GetMaterial();
    const auto getTexture = [&](const FMaterial::FExpressions& expressions, INT index, FTexture* fallback) {
        const void* texture = nullptr;
        if (index < expressions.Num())
            expressions(index)->GetTextureValue(materialContext, texture);
        return texture ? static_cast<FTexture*>(const_cast<void*>(texture)) : fallback;
    };
    for (INT i = 0; i < Uniforms.Num(); i++) {
        const FUniform& uniform = Uniforms(i);
        switch (uniform.Type) {
        case MPT_Vector: {
            FLinearColor value{5.f, 0.f, 5.f, 1.f};
            if (material && uniform.Index < material->UniformVectorExpressions.Num())
                material->UniformVectorExpressions(uniform.Index)->GetNumberValue(materialContext, value);
            SetPixelShaderValue(context, shader, uniform.Parameter, &value.R);
            break;
        }
        case MPT_Scalar: {
            FLinearColor value{0.f, 0.f, 0.f, 1.f};
            if (material && uniform.Index < material->UniformScalarExpressions.Num())
                material->UniformScalarExpressions(uniform.Index)->GetNumberValue(materialContext, value);
            shader->GetPixelShader();
            SetPixelShaderValue(context, uniform.Parameter, value.R);
            break;
        }
        case MPT_Texture2D:
            SetTextureParameter(context, shader->GetPixelShader(), uniform.Parameter,
                                material ? getTexture(material->Uniform2DTextureExpressions, uniform.Index, GWhiteTexture) : GWhiteTexture);
            break;
        case MPT_TextureCube:
            SetTextureParameter(context, shader->GetPixelShader(), uniform.Parameter,
                                material ? getTexture(material->UniformCubeTextureExpressions, uniform.Index, GWhiteTextureCube) : GWhiteTextureCube);
            break;
        }
    }
    if (material && (material->Field78 & 2))
        SetMatrixRows(context, shader, WorldToViewMatrix, view.ViewMatrix);
    SceneTextures.Set(context, view, shader);
}

// 825b29a0
void FMaterialPixelShaderParameters::SetLocalToWorld(FCommandContextRHI* context, FShader* shader, const FMaterialInstance* materialInstance,
                                                     const FMatrix& localToWorld, UBOOL bBackFace) const
{
    const FMaterial* material = materialInstance->GetMaterial();
    if (material && (material->Field78 & 3))
        SetMatrixRows(context, shader, LocalToWorldMatrix, localToWorld);
    shader->GetPixelShader();
    SetPixelShaderValue(context, TwoSidedSign, bBackFace ? -1.f : 1.f);
}

// 825b38d0
static FArchive& operator<<(FArchive& ar, FMaterialPixelShaderParameters::FUniform& uniform)
{
    ar.Serialize(&uniform.Type, 1);
    return ar << uniform.Index << uniform.Parameter;
}
// 825b2b08 and the list in 825b32b8
FArchive& operator<<(FArchive& ar, FMaterialPixelShaderParameters& parameters)
{
    INT count = parameters.Uniforms.Num();
    ar << count;
    if (ar.ArIsLoading) {
        parameters.Uniforms.Empty(count);
        for (INT i = 0; i < count; i++) {
            FMaterialPixelShaderParameters::FUniform uniform{};
            ar << uniform;
            parameters.Uniforms.AddItem(uniform);
        }
    } else {
        for (INT i = 0; i < count; i++)
            ar << parameters.Uniforms(i);
    }
    return ar << parameters.LocalToWorldMatrix << parameters.WorldToViewMatrix << parameters.SceneTextures << parameters.TwoSidedSign;
}

// 8251b028
FVertexFactoryParameterRef::FVertexFactoryParameterRef(FVertexFactoryType* type, const FShaderParameterMap& map) : VertexFactoryType(type)
{
    Parameters = type->ConstructShaderParameters();
    if (Parameters)
        Parameters->Bind(map);
}
// 8251b098
FArchive& operator<<(FArchive& ar, FVertexFactoryParameterRef& ref)
{
    ar << ref.VertexFactoryType;
    if (ar.ArIsLoading) {
        delete ref.Parameters;
        ref.Parameters = ref.VertexFactoryType->ConstructShaderParameters();
    }
    if (ref.Parameters)
        ref.Parameters->Serialize(ar);
    return ar;
}

void FMeshVertexShader::SetView(FCommandContextRHI* context, const FVertexFactory* factory, const FSceneView& view, const FShaderParameter& viewProjectionMatrix,
                                const FShaderParameter& cameraPosition)
{
    if (VertexFactoryParameters.Parameters)
        VertexFactoryParameters.Parameters->Set(context, this, factory, &view);
    SetVertexShaderValue(context, this, viewProjectionMatrix, &view.ViewProjectionMatrix.XPlane.X, 4);
    const FLOAT origin[4] = {view.ViewOrigin.X, view.ViewOrigin.Y, view.ViewOrigin.Z, view.ViewOriginW};
    SetVertexShaderValue(context, this, cameraPosition, origin);
}

static UBOOL IsOpaqueOrMasked(const FMaterial* material)
{
    const BYTE blendMode = material->GetBlendMode();
    return blendMode == BLEND_Opaque || blendMode == BLEND_Masked;
}
// 82515818
static UBOOL ShouldCacheLight(const FMaterial* material) { return IsOpaqueOrMasked(material) && material->GetLightingModel() != MLM_Unlit; }
// 825d2a80
static UBOOL ShouldCacheBakedLight(const FMaterial* material, const FVertexFactoryType* type) { return ShouldCacheLight(material) && type->bSupportsStaticLighting; }

template <class LightPolicy, class ShadowPolicy>
UBOOL TLightVertexShader<LightPolicy, ShadowPolicy>::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType* type)
{
    return ShadowPolicy::bBaked ? ShouldCacheBakedLight(material, type) : ShouldCacheLight(material);
}
// 82515750, 82515888, 82532710, 8253acd8
template <class LightPolicy, class ShadowPolicy>
TLightVertexShader<LightPolicy, ShadowPolicy>::TLightVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    const FShaderParameterMap& map = initializer.ParameterMap;
    Light.Bind(map, std::is_same_v<LightPolicy, FDirectionalLightPolicy> ? TEXT("LightDirection") : TEXT("LightPositionAndInvRadius"));
    if constexpr (ShadowPolicy::bTexture)
        ShadowCoordinateScaleBias.Bind(map, TEXT("ShadowCoordinateScaleBias"), 1);
    ViewProjectionMatrix.Bind(map, TEXT("ViewProjectionMatrix"), 1);
    CameraPosition.Bind(map, TEXT("CameraPosition"), 1);
}
// 825d25a8, 8253adc0
template <class LightPolicy, class ShadowPolicy>
void TLightVertexShader<LightPolicy, ShadowPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << Light;
    if constexpr (ShadowPolicy::bTexture)
        ar << ShadowCoordinateScaleBias;
    ar << VertexFactoryParameters << ViewProjectionMatrix << CameraPosition;
}

template <class LightPolicy, class ShadowPolicy>
UBOOL TLightPixelShader<LightPolicy, ShadowPolicy>::ShouldCache(DWORD platform, const FMaterial* material, const FVertexFactoryType* type)
{
    return TLightVertexShader<LightPolicy, ShadowPolicy>::ShouldCache(platform, material, type);
}
// 82518978, 82518a68, 82534170, 82534260, 8253c758, 8253c828
template <class LightPolicy, class ShadowPolicy>
TLightPixelShader<LightPolicy, ShadowPolicy>::TLightPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
    const FShaderParameterMap& map = initializer.ParameterMap;
    if constexpr (std::is_same_v<LightPolicy, FSpotLightPolicy>) { // 82539da8
        SpotAngles.Bind(map, TEXT("SpotAngles"), 1);
        SpotDirection.Bind(map, TEXT("SpotDirection"), 1);
    }
    LightColor.Bind(map, std::is_same_v<LightPolicy, FDirectionalLightPolicy> ? TEXT("LightColor") : TEXT("LightColorAndFalloffExponent"), 1);
    if constexpr (ShadowPolicy::bTexture)
        ShadowTexture.Bind(map, TEXT("ShadowTexture"), 1);
    LightAttenuationTexture.Bind(map, TEXT("LightAttenuationTexture"), 1);
    ScreenPositionScaleBias.Bind(map, TEXT("ScreenPositionScaleBias"), 1);
}
// 82532698, 82532838, 8253abb0, 8253af80
template <class LightPolicy, class ShadowPolicy>
void TLightPixelShader<LightPolicy, ShadowPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    if constexpr (std::is_same_v<LightPolicy, FSpotLightPolicy>)
        ar << SpotAngles << SpotDirection;
    ar << LightColor;
    if constexpr (ShadowPolicy::bTexture)
        ar << ShadowTexture;
    ar << MaterialParameters << LightAttenuationTexture << ScreenPositionScaleBias;
}

// 82514b30, 825310d8, 8253a1d0
template <class LightPolicy, class ShadowPolicy>
void TLightVertexShader<LightPolicy, ShadowPolicy>::SetLight(FCommandContextRHI* context, const FLightSceneInfo* light)
{
    if constexpr (std::is_same_v<LightPolicy, FDirectionalLightPolicy>) {
        const FMatrix& m = light->WorldToLight;
        const FLOAT direction[4] = {-m.XPlane.Z, -m.YPlane.Z, -m.ZPlane.Z, 0.f};
        SetVertexShaderValue(context, this, Light, direction);
    } else {
        const FLOAT position[4] = {light->Origin.X, light->Origin.Y, light->Origin.Z, static_cast<const FPointLightSceneInfo*>(light)->InvRadius};
        SetVertexShaderValue(context, this, Light, position);
    }
}
// 825345d0, 825347e0, 8253ddd8, 8253dfe8
template <class LightPolicy, class ShadowPolicy>
void TLightPixelShader<LightPolicy, ShadowPolicy>::SetParameters(FCommandContextRHI* context, const FMaterialInstance* materialInstance, const FSceneView& view)
{
    MaterialParameters.Set(context, this, materialInstance, view);
    SetTextureParameter(context, this, LightAttenuationTexture, TStaticSamplerState<SF_Point, AM_Wrap, AM_Wrap, AM_Wrap>::GetRHI(),
                        GLightAttenuationIsValid ? static_cast<const FRHITexture*>(GLightAttenuationTexture) : GWhiteTexture->TextureRHI);
    SetScreenPositionScaleBias(context, this, ScreenPositionScaleBias, view);
}
// 82531158, 8253a250, for a directional light in 82519318
template <class LightPolicy, class ShadowPolicy>
void TLightPixelShader<LightPolicy, ShadowPolicy>::SetLight(FCommandContextRHI* context, const FLightSceneInfo* light)
{
    if constexpr (std::is_same_v<LightPolicy, FDirectionalLightPolicy>) {
        SetPixelShaderValue(context, this, LightColor, &light->Color.R);
    } else {
        if constexpr (std::is_same_v<LightPolicy, FSpotLightPolicy>) {
            const auto* spot = static_cast<const FSpotLightSceneInfo*>(light);
            const FLOAT angles[4] = {spot->CosOuterCone, spot->InvCosConeDifference, 0.f, 0.f};
            SetPixelShaderValue(context, this, SpotAngles, angles);
            const FMatrix& m = light->WorldToLight;
            const FLOAT direction[4] = {m.XPlane.Z, m.YPlane.Z, m.ZPlane.Z, 0.f};
            SetPixelShaderValue(context, this, SpotDirection, direction);
        }
        const FLOAT color[4] = {light->Color.R, light->Color.G, light->Color.B, static_cast<const FPointLightSceneInfo*>(light)->FalloffExponent};
        SetPixelShaderValue(context, this, LightColor, color);
    }
}

// 825b9d20: without a mask the material of the engine has the same depth
static UBOOL ShouldCacheShadowDepth(const FMaterial* material) { return material->IsMasked() || material->IsSpecialEngineMaterial(); }
UBOOL FShadowDepthVertexShader::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*) { return ShouldCacheShadowDepth(material); }
UBOOL FShadowDepthPixelShader::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*) { return ShouldCacheShadowDepth(material); }
// 825b9c60
FShadowDepthVertexShader::FShadowDepthVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    ShadowMatrix.Bind(initializer.ParameterMap, TEXT("ShadowMatrix"));
    ProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ProjectionMatrix"));
}
// 825d2480
void FShadowDepthVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << VertexFactoryParameters << ShadowMatrix << ProjectionMatrix;
}
// 825b9f68
FShadowDepthPixelShader::FShadowDepthPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
    InvMaxSubjectDepth.Bind(initializer.ParameterMap, TEXT("InvMaxSubjectDepth"), 1);
    DepthBias.Bind(initializer.ParameterMap, TEXT("DepthBias"), 1);
}
// 825ba1f8
void FShadowDepthPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << MaterialParameters << InvMaxSubjectDepth;
    if (ar.ArVer > 0x16a)
        ar << DepthBias;
}

// 825cdf18: the editor picks with it, only the first platform has one
static UBOOL ShouldCacheHitProxy(DWORD platform, const FMaterial* material)
{
    return platform == SP_PCD3D_SM3 && (material->IsSpecialEngineMaterial() || material->IsMasked() || material->IsTwoSided());
}
UBOOL FHitProxyVertexShader::ShouldCache(DWORD platform, const FMaterial* material, const FVertexFactoryType*) { return ShouldCacheHitProxy(platform, material); }
UBOOL FHitProxyPixelShader::ShouldCache(DWORD platform, const FMaterial* material, const FVertexFactoryType*) { return ShouldCacheHitProxy(platform, material); }
// 825ce440
FHitProxyVertexShader::FHitProxyVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
}
// 825ce500
void FHitProxyVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << VertexFactoryParameters << ViewProjectionMatrix;
}
// 825cde48
FHitProxyPixelShader::FHitProxyPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
    HitProxyId.Bind(initializer.ParameterMap, TEXT("HitProxyId"));
}
// 825ce098
void FHitProxyPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << MaterialParameters << HitProxyId;
}

// 825ce4e8
UBOOL FDepthOnlyVertexShader::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*) { return material->IsSpecialEngineMaterial(); }
UBOOL FDepthOnlyPixelShader::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*) { return material->IsSpecialEngineMaterial(); }
FDepthOnlyVertexShader::FDepthOnlyVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
}
void FDepthOnlyVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << VertexFactoryParameters << ViewProjectionMatrix;
}
// 825d7ad0
FDepthOnlyPixelShader::FDepthOnlyPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer) {}
// 825d5068
void FDepthOnlyPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << MaterialParameters;
}

// 825cf200
static UBOOL ShouldCacheVelocity(const FMaterial* material)
{
    return (material->IsSpecialEngineMaterial() || material->IsMasked() || material->IsTwoSided()) && !material->IsDecalMaterial();
}
UBOOL FVelocityVertexShader::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*) { return ShouldCacheVelocity(material); }
UBOOL FVelocityPixelShader::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*) { return ShouldCacheVelocity(material); }
// 825cf120
FVelocityVertexShader::FVelocityVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
    PrevViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("PrevViewProjectionMatrix"));
    PreviousLocalToWorld.Bind(initializer.ParameterMap, TEXT("PreviousLocalToWorld"), 1);
}
// 825cf2a0
void FVelocityVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << VertexFactoryParameters << ViewProjectionMatrix << PrevViewProjectionMatrix << PreviousLocalToWorld;
}
// 825cf548
FVelocityPixelShader::FVelocityPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
    VelocityScaleOffset.Bind(initializer.ParameterMap, TEXT("VelocityScaleOffset"), 1);
    IndividualVelocityScale.Bind(initializer.ParameterMap, TEXT("IndividualVelocityScale"), 1);
}
// 825cf750
void FVelocityPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << MaterialParameters << VelocityScaleOffset << IndividualVelocityScale;
}

// 825d2368 without a light map, 825d2a80 with one
template <class LightMapPolicy>
UBOOL TEmissiveVertexShader<LightMapPolicy>::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType* type)
{
    return LightMapPolicy::bVertex || LightMapPolicy::bTexture ? ShouldCacheBakedLight(material, type) : IsOpaqueOrMasked(material);
}
// 825d23c0, 825d2878, 825d2b10, shared by the vertex and the pixel shader
template <class LightMapPolicy>
void TEmissiveVertexShader<LightMapPolicy>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("NUM_LIGHTMAP_COEFFICIENTS"), *Printf(TEXT("%u"), 3));
    LightMapPolicy::ModifyCompilationEnvironment(environment);
}
template <class LightMapPolicy>
void TEmissivePixelShader<LightMapPolicy>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    TEmissiveVertexShader<LightMapPolicy>::ModifyCompilationEnvironment(environment);
}
template <class LightMapPolicy>
UBOOL TEmissivePixelShader<LightMapPolicy>::ShouldCache(DWORD platform, const FMaterial* material, const FVertexFactoryType* type)
{
    return TEmissiveVertexShader<LightMapPolicy>::ShouldCache(platform, material, type);
}
// 825d79f8, 825d24e0, 825d2610
template <class LightMapPolicy>
TEmissiveVertexShader<LightMapPolicy>::TEmissiveVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    const FShaderParameterMap& map = initializer.ParameterMap;
    if constexpr (LightMapPolicy::bVertex)
        LightMap.Bind(map, TEXT("LightMapScale"));
    if constexpr (LightMapPolicy::bTexture)
        LightMap.Bind(map, TEXT("ShadowCoordinateScaleBias"), 1);
    ViewProjectionMatrix.Bind(map, TEXT("ViewProjectionMatrix"));
    CameraPosition.Bind(map, TEXT("CameraPosition"));
}
template <class LightMapPolicy>
void TEmissiveVertexShader<LightMapPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    if constexpr (LightMapPolicy::bVertex || LightMapPolicy::bTexture)
        ar << LightMap;
    ar << VertexFactoryParameters << ViewProjectionMatrix << CameraPosition;
}
// 825d31e8, 825d32d0
template <class LightMapPolicy>
TEmissivePixelShader<LightMapPolicy>::TEmissivePixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
    const FShaderParameterMap& map = initializer.ParameterMap;
    if constexpr (LightMapPolicy::bTexture) {
        LightMapTextures.Bind(map, TEXT("LightMapTextures"), 1);
        LightMapScale.Bind(map, TEXT("LightMapScale"), 1);
    }
    AmbientColorAndSkyFactor.Bind(map, TEXT("AmbientColorAndSkyFactor"), 1);
    UpperSkyColor.Bind(map, TEXT("UpperSkyColor"), 1);
    LowerSkyColor.Bind(map, TEXT("LowerSkyColor"), 1);
}
// 825d2738, 825d2bd8
template <class LightMapPolicy>
void TEmissivePixelShader<LightMapPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    if constexpr (LightMapPolicy::bTexture)
        ar << LightMapTextures << LightMapScale;
    ar << MaterialParameters << AmbientColorAndSkyFactor << UpperSkyColor << LowerSkyColor;
}

// 825d3dc8
static UBOOL IsUnlitTranslucent(const FMaterial* material) { return material->GetLightingModel() == MLM_Unlit && !IsOpaqueOrMasked(material); }
// 825d3e38, 825d3ea0, 825d3f08
template <class BlendPolicy>
UBOOL TTranslucencyVertexShader<BlendPolicy>::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*)
{
    return material && material->GetBlendMode() == BlendPolicy::BlendMode && IsUnlitTranslucent(material);
}
template <class BlendPolicy>
UBOOL TTranslucencyPixelShader<BlendPolicy>::ShouldCache(DWORD platform, const FMaterial* material, const FVertexFactoryType* type)
{
    return TTranslucencyVertexShader<BlendPolicy>::ShouldCache(platform, material, type);
}
// 825d5eb0
template <class BlendPolicy>
TTranslucencyVertexShader<BlendPolicy>::TTranslucencyVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    const FShaderParameterMap& map = initializer.ParameterMap;
    ViewProjectionMatrix.Bind(map, TEXT("ViewProjectionMatrix"));
    CameraPosition.Bind(map, TEXT("CameraPosition"));
    FogMinHeight.Bind(map, TEXT("FogMinHeight"));
    FogMaxHeight.Bind(map, TEXT("FogMaxHeight"));
    FogDistanceScale.Bind(map, TEXT("FogDistanceScale"));
    FogExtinctionDistance.Bind(map, TEXT("FogExtinctionDistance"));
    FogInScattering.Bind(map, TEXT("FogInScattering"));
    FogStartDistance.Bind(map, TEXT("FogStartDistance"));
}
// 825d51e0
template <class BlendPolicy>
void TTranslucencyVertexShader<BlendPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << VertexFactoryParameters << ViewProjectionMatrix << CameraPosition << FogDistanceScale << FogExtinctionDistance << FogMinHeight << FogMaxHeight
       << FogInScattering << FogStartDistance;
}
template <class BlendPolicy>
TTranslucencyPixelShader<BlendPolicy>::TTranslucencyPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
}
template <class BlendPolicy>
void TTranslucencyPixelShader<BlendPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << MaterialParameters;
}

// 825d6aa8
UBOOL FDistortMeshAccumulatePolicy::ShouldCache(const FMaterial* material) { return IsUnlitTranslucent(material) && material->IsDistorted(); }
// 825d7ab8
template <class DistortMeshPolicy>
UBOOL TDistortionMeshVertexShader<DistortMeshPolicy>::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*)
{
    return material && DistortMeshPolicy::ShouldCache(material);
}
template <class DistortMeshPolicy>
UBOOL TDistortionMeshPixelShader<DistortMeshPolicy>::ShouldCache(DWORD, const FMaterial* material, const FVertexFactoryType*)
{
    return material && DistortMeshPolicy::ShouldCache(material);
}
template <class DistortMeshPolicy>
TDistortionMeshVertexShader<DistortMeshPolicy>::TDistortionMeshVertexShader(const FMeshMaterialShaderInitializer& initializer) : FMeshVertexShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
    CameraPosition.Bind(initializer.ParameterMap, TEXT("CameraPosition"));
}
template <class DistortMeshPolicy>
void TDistortionMeshVertexShader<DistortMeshPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << VertexFactoryParameters << ViewProjectionMatrix << CameraPosition;
}
template <class DistortMeshPolicy>
TDistortionMeshPixelShader<DistortMeshPolicy>::TDistortionMeshPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
}
template <class DistortMeshPolicy>
void TDistortionMeshPixelShader<DistortMeshPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << MaterialParameters;
}

// 825e1900
UBOOL FLightFunctionVertexShader::ShouldCache(DWORD, const FMaterial* material) { return material->IsLightFunction(); }
// 825e1a58
FLightFunctionPixelShader::FLightFunctionPixelShader(const FMeshMaterialShaderInitializer& initializer) : FMeshPixelShader(initializer)
{
    SceneTextures.Bind(initializer.ParameterMap);
    ScreenToLight.Bind(initializer.ParameterMap, TEXT("ScreenToLight"), 1);
}
// 825e21c0
void FLightFunctionPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneTextures << ScreenToLight << MaterialParameters;
}

#define IMPLEMENT_MESH_SHADER(Prefix, Class, Name, MinPackageVersion)                                                                             \
    Prefix FMeshMaterialShaderType Class::StaticType(TEXT(Name), MinPackageVersion, Class::ConstructSerializedInstance, Class::ShouldCache,       \
                                                     Class::ConstructCompiledInstance);
#define IMPLEMENT_LIGHT_SHADERS(Light, Shadow)                                                                                                    \
    using Light##Shadow##Vertex = TLightVertexShader<Light, Shadow>;                                                                              \
    using Light##Shadow##Pixel = TLightPixelShader<Light, Shadow>;                                                                                \
    IMPLEMENT_MESH_SHADER(template <>, Light##Shadow##Vertex, "TLightVertexShader EMBED_TEMPLATE_PARAMETERS(" #Light "," #Shadow ")", 0x168)      \
    IMPLEMENT_MESH_SHADER(template <>, Light##Shadow##Pixel, "TLightPixelShader EMBED_TEMPLATE_PARAMETERS(" #Light "," #Shadow ")", 0x168)      \
    template class TLightVertexShader<Light, Shadow>;                                                                                             \
    template class TLightPixelShader<Light, Shadow>;
#define IMPLEMENT_LIGHT(Light)                         \
    IMPLEMENT_LIGHT_SHADERS(Light, FNoStaticShadowingPolicy) \
    IMPLEMENT_LIGHT_SHADERS(Light, FShadowTexturePolicy)     \
    IMPLEMENT_LIGHT_SHADERS(Light, FShadowVertexBufferPolicy)
IMPLEMENT_LIGHT(FDirectionalLightPolicy)
IMPLEMENT_LIGHT(FPointLightPolicy)
IMPLEMENT_LIGHT(FSpotLightPolicy)

IMPLEMENT_MESH_SHADER(, FShadowDepthVertexShader, "FShadowDepthVertexShader", 0x168)
IMPLEMENT_MESH_SHADER(, FShadowDepthPixelShader, "FShadowDepthPixelShader", 0x16b)
IMPLEMENT_MESH_SHADER(, FHitProxyVertexShader, "FHitProxyVertexShader", 0x168)
IMPLEMENT_MESH_SHADER(, FHitProxyPixelShader, "FHitProxyPixelShader", 0x168)
IMPLEMENT_MESH_SHADER(, FDepthOnlyVertexShader, "FDepthOnlyVertexShader", 0x168)
IMPLEMENT_MESH_SHADER(, FDepthOnlyPixelShader, "FDepthOnlyPixelShader", 0x168)
IMPLEMENT_MESH_SHADER(, FVelocityVertexShader, "FVelocityVertexShader", 0x16f)
IMPLEMENT_MESH_SHADER(, FVelocityPixelShader, "FVelocityPixelShader", 0x16f)
IMPLEMENT_MESH_SHADER(template <>, TEmissiveVertexShader<FNoLightMapPolicy>, "TEmissiveVertexShader<FNoLightMapPolicy>", 0)
IMPLEMENT_MESH_SHADER(template <>, TEmissiveVertexShader<FVertexLightMapPolicy>, "TEmissiveVertexShader<FVertexLightMapPolicy>", 0x13e)
IMPLEMENT_MESH_SHADER(template <>, TEmissiveVertexShader<FLightMapTexturePolicy>, "TEmissiveVertexShader<FLightMapTexturePolicy>", 0)
IMPLEMENT_MESH_SHADER(template <>, TEmissivePixelShader<FNoLightMapPolicy>, "TEmissivePixelShader<FNoLightMapPolicy>", 0x168)
IMPLEMENT_MESH_SHADER(template <>, TEmissivePixelShader<FVertexLightMapPolicy>, "TEmissivePixelShader<FVertexLightMapPolicy>", 0x168)
IMPLEMENT_MESH_SHADER(template <>, TEmissivePixelShader<FLightMapTexturePolicy>, "TEmissivePixelShader<FLightMapTexturePolicy>", 0x168)
#define IMPLEMENT_TRANSLUCENCY(Blend)                                                                                         \
    IMPLEMENT_MESH_SHADER(template <>, TTranslucencyVertexShader<Blend>, "TTranslucencyVertexShader<" #Blend ">", 0)          \
    IMPLEMENT_MESH_SHADER(template <>, TTranslucencyPixelShader<Blend>, "TTranslucencyPixelShader<" #Blend ">", 0x158)
IMPLEMENT_TRANSLUCENCY(FBlendTranslucentPolicy)
IMPLEMENT_TRANSLUCENCY(FBlendAdditivePolicy)
IMPLEMENT_TRANSLUCENCY(FBlendModulatePolicy)
IMPLEMENT_MESH_SHADER(template <>, TDistortionMeshVertexShader<FDistortMeshAccumulatePolicy>, "TDistortionMeshVertexShader<FDistortMeshAccumulatePolicy>", 0x168)
IMPLEMENT_MESH_SHADER(template <>, TDistortionMeshPixelShader<FDistortMeshAccumulatePolicy>, "TDistortionMeshPixelShader<FDistortMeshAccumulatePolicy>", 0x168)

FMaterialShaderType FLightFunctionVertexShader::StaticType(TEXT("FLightFunctionVertexShader"), 0x168, ConstructSerializedInstance, ShouldCache, ConstructCompiledInstance);
FMaterialShaderType FLightFunctionPixelShader::StaticType(TEXT("FLightFunctionPixelShader"), 0x153, ConstructSerializedInstance, FLightFunctionVertexShader::ShouldCache,
                                                          ConstructCompiledInstance);
