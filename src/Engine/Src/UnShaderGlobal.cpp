#include "UnShaderGlobal.h"

// 825b4328
void FSceneTextureShaderParameters::Bind(const FShaderParameterMap& map)
{
    SceneColorTexture.Bind(map, TEXT("SceneColorTexture"), 1);
    SceneDepthTexture.Bind(map, TEXT("SceneDepthTexture"), 1);
    MinZ_MaxZRatio.Bind(map, TEXT("MinZ_MaxZRatio"), 1);
    ScreenPositionScaleBias.Bind(map, TEXT("ScreenPositionScaleBias"), 1);
}
// 825b46c8
FArchive& operator<<(FArchive& ar, FSceneTextureShaderParameters& parameters)
{
    return ar << parameters.SceneColorTexture << parameters.SceneDepthTexture << parameters.MinZ_MaxZRatio << parameters.ScreenPositionScaleBias;
}

// 82520230
void FDOFAndBloomShaderParameters::Bind(const FShaderParameterMap& map)
{
    PackedParameters.Bind(map, TEXT("PackedParameters"), 1);
    MinMaxBlurClamp.Bind(map, TEXT("MinMaxBlurClamp"), 1);
}

// 824914e0
FOcclusionQueryVertexShader::FOcclusionQueryVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
}
// 825b8f40
void FOcclusionQueryVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << ViewProjectionMatrix;
}

FModShadowVolumeVertexShader::FModShadowVolumeVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
}
// 825b8f40
void FModShadowVolumeVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << ViewProjectionMatrix;
}

// 8251ffa8
FDOFAndBloomGatherVertexShader::FDOFAndBloomGatherVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SampleOffsets.Bind(initializer.ParameterMap, TEXT("SampleOffsets"), 1);
}
// 825b8f40
void FDOFAndBloomGatherVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SampleOffsets;
}

// 82520158
FDOFAndBloomBlendVertexShader::FDOFAndBloomBlendVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SceneCoordinateScaleBias.Bind(initializer.ParameterMap, TEXT("SceneCoordinateScaleBias"), 1);
}
// 825b8f40
void FDOFAndBloomBlendVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneCoordinateScaleBias;
}

// 825214c8
FDepthOfFieldVertexShader::FDepthOfFieldVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    ScreenPositionScaleBias.Bind(initializer.ParameterMap, TEXT("ScreenPositionScaleBias"));
}
// 825b8f40
void FDepthOfFieldVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << ScreenPositionScaleBias;
}

FDistortionApplyScreenVertexShader::FDistortionApplyScreenVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    Transform.Bind(initializer.ParameterMap, TEXT("Transform"));
}
// 825b8f40
void FDistortionApplyScreenVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << Transform;
}

// 825ba260
FShadowProjectionVertexShader::FShadowProjectionVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
}
// 825b8f40
void FShadowProjectionVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << ViewProjectionMatrix;
}

// 825b7ea0
template <INT NumSamples>
TFilterVertexShader<NumSamples>::TFilterVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SampleOffsets.Bind(initializer.ParameterMap, TEXT("SampleOffsets"));
}
// 825b8f40
template <INT NumSamples>
void TFilterVertexShader<NumSamples>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SampleOffsets;
}

// 825b7940
template <INT NumSamples>
TFilterPixelShader<NumSamples>::TFilterPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    FilterTexture.Bind(initializer.ParameterMap, TEXT("FilterTexture"), 1);
    SampleWeights.Bind(initializer.ParameterMap, TEXT("SampleWeights"), 1);
}
// 825b7398
template <INT NumSamples>
void TFilterPixelShader<NumSamples>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << FilterTexture << SampleWeights;
}
// 825b7108 to 825b9660, both shaders of a count share one
template <INT NumSamples>
void TFilterVertexShader<NumSamples>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("NUM_SAMPLES"), *Printf(TEXT("%u"), NumSamples));
}
template <INT NumSamples>
void TFilterPixelShader<NumSamples>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    TFilterVertexShader<NumSamples>::ModifyCompilationEnvironment(environment);
}

// 825d68b0
FDistortionApplyScreenPixelShader::FDistortionApplyScreenPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    AccumulatedDistortionTexture.Bind(initializer.ParameterMap, TEXT("AccumulatedDistortionTexture"));
    SceneColorTexture.Bind(initializer.ParameterMap, TEXT("SceneColorTexture"));
}
// 825b7398
void FDistortionApplyScreenPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << AccumulatedDistortionTexture << SceneColorTexture;
}

// 82511080
FBloomBlendPixelShader::FBloomBlendPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    BlurredImage.Bind(initializer.ParameterMap, TEXT("BlurredImage"), 1);
    BloomAlpha.Bind(initializer.ParameterMap, TEXT("BloomAlpha"), 1);
}
// 82511130
void FBloomBlendPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << BlurredImage << BloomAlpha;
}

// 8251fe48
FDOFAndBloomGatherPixelShader::FDOFAndBloomGatherPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    DOFParameters.Bind(initializer.ParameterMap);
    SceneTextures.Bind(initializer.ParameterMap);
    BloomScale.Bind(initializer.ParameterMap, TEXT("BloomScale"), 1);
}
// 82520390
void FDOFAndBloomGatherPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << DOFParameters.PackedParameters << DOFParameters.MinMaxBlurClamp << SceneTextures << BloomScale;
}

// 825203e0
FDOFAndBloomBlendPixelShader::FDOFAndBloomBlendPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    DOFParameters.Bind(initializer.ParameterMap);
    SceneTextures.Bind(initializer.ParameterMap);
    BlurredImage.Bind(initializer.ParameterMap, TEXT("BlurredImage"), 1);
}
// 82520390
void FDOFAndBloomBlendPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << DOFParameters.PackedParameters << DOFParameters.MinMaxBlurClamp << SceneTextures << BlurredImage;
}

// 82543e50
FUberPostProcessBlendPixelShader::FUberPostProcessBlendPixelShader(const FCompiledShaderInitializer& initializer) : FDOFAndBloomBlendPixelShader(initializer)
{
    SceneShadowsAndDesaturation.Bind(initializer.ParameterMap, TEXT("SceneShadowsAndDesaturation"), 1);
    SceneInverseHighLights.Bind(initializer.ParameterMap, TEXT("SceneInverseHighLights"), 1);
    SceneMidTones.Bind(initializer.ParameterMap, TEXT("SceneMidTones"), 1);
    SceneScaledLuminanceWeights.Bind(initializer.ParameterMap, TEXT("SceneScaledLuminanceWeights"), 1);
    GammaColorScaleAndInverse.Bind(initializer.ParameterMap, TEXT("GammaColorScaleAndInverse"), 1);
    GammaOverlayColor.Bind(initializer.ParameterMap, TEXT("GammaOverlayColor"), 1);
}
// 82543f48
void FUberPostProcessBlendPixelShader::Serialize(FArchive& ar)
{
    FDOFAndBloomBlendPixelShader::Serialize(ar);
    ar << SceneShadowsAndDesaturation << SceneInverseHighLights << SceneMidTones << SceneScaledLuminanceWeights << GammaColorScaleAndInverse << GammaOverlayColor;
}

// 825217d8
FDepthOfFieldPixelShader::FDepthOfFieldPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SceneBlurTexture.Bind(initializer.ParameterMap, TEXT("SceneBlurTexture"));
    SceneColorTexture.Bind(initializer.ParameterMap, TEXT("SceneColorTexture"));
    SceneDepthTexture.Bind(initializer.ParameterMap, TEXT("SceneDepthTexture"), 1);
    MinZ_MaxZRatio.Bind(initializer.ParameterMap, TEXT("MinZ_MaxZRatio"), 1);
    BlurTexelSize.Bind(initializer.ParameterMap, TEXT("BlurTexelSize"));
    FocusDistance.Bind(initializer.ParameterMap, TEXT("FocusDistance"));
    FocusRadius.Bind(initializer.ParameterMap, TEXT("FocusRadius"));
    FalloffExponent.Bind(initializer.ParameterMap, TEXT("FalloffExponent"));
    BlurKernelSize.Bind(initializer.ParameterMap, TEXT("BlurKernelSize"));
    MinMaxBlurClamp.Bind(initializer.ParameterMap, TEXT("MinMaxBlurClamp"));
    ModulateBlurColor.Bind(initializer.ParameterMap, TEXT("ModulateBlurColor"));
}
// 82521e10
void FDepthOfFieldPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneBlurTexture << SceneColorTexture << SceneDepthTexture << MinZ_MaxZRatio << BlurTexelSize << FocusDistance << FocusRadius << FalloffExponent << BlurKernelSize << MinMaxBlurClamp << ModulateBlurColor;
}

// 82530138
FMotionBlurPixelShader::FMotionBlurPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SceneTextures.Bind(initializer.ParameterMap);
    VelocityBuffer.Bind(initializer.ParameterMap, TEXT("VelocityBuffer"), 1);
    ScreenToWorld.Bind(initializer.ParameterMap, TEXT("ScreenToWorld"), 1);
    PrevViewProjMatrix.Bind(initializer.ParameterMap, TEXT("PrevViewProjMatrix"), 1);
    StaticVelocityParameters.Bind(initializer.ParameterMap, TEXT("StaticVelocityParameters"), 1);
    DynamicVelocityParameters.Bind(initializer.ParameterMap, TEXT("DynamicVelocityParameters"), 1);
    SceneColorBiasFactor.Bind(initializer.ParameterMap, TEXT("SceneColorBiasFactor"), 1);
}
// 82530258
void FMotionBlurPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneTextures << VelocityBuffer << ScreenToWorld << PrevViewProjMatrix << StaticVelocityParameters << DynamicVelocityParameters << SceneColorBiasFactor;
}

// 825ba360
FShadowProjectionPixelShader::FShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SceneTextures.Bind(initializer.ParameterMap);
    ScreenToShadowMatrix.Bind(initializer.ParameterMap, TEXT("ScreenToShadowMatrix"));
    ShadowDepthTexture.Bind(initializer.ParameterMap, TEXT("ShadowDepthTexture"));
    SampleOffsets.Bind(initializer.ParameterMap, TEXT("SampleOffsets"));
}
// 825babb8
void FShadowProjectionPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneTextures << ScreenToShadowMatrix << ShadowDepthTexture << SampleOffsets;
}

// 825bfa78
FShadowVolumeVertexShader::FShadowVolumeVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    ViewProjectionMatrix.Bind(initializer.ParameterMap, TEXT("ViewProjectionMatrix"));
    LightPosition.Bind(initializer.ParameterMap, TEXT("LightPosition"));
    BaseExtrusion.Bind(initializer.ParameterMap, TEXT("BaseExtrusion"));
    LocalToWorld.Bind(initializer.ParameterMap, TEXT("LocalToWorld"), 1);
}
// 825bfe98
void FShadowVolumeVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << ViewProjectionMatrix << LightPosition << BaseExtrusion << LocalToWorld;
}

// 825d8688
FHeightFogVertexShader::FHeightFogVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    ScreenPositionScaleBias.Bind(initializer.ParameterMap, TEXT("ScreenPositionScaleBias"));
    FogMinHeight.Bind(initializer.ParameterMap, TEXT("FogMinHeight"));
    FogMaxHeight.Bind(initializer.ParameterMap, TEXT("FogMaxHeight"));
    ScreenToWorld.Bind(initializer.ParameterMap, TEXT("ScreenToWorld"));
    CameraPosition.Bind(initializer.ParameterMap, TEXT("CameraPosition"));
}
// 825d8c58
void FHeightFogVertexShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << ScreenPositionScaleBias << FogMinHeight << FogMaxHeight << ScreenToWorld << CameraPosition;
}

// 825d8df0
FHeightFogPixelShader::FHeightFogPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SceneColorTexture.Bind(initializer.ParameterMap, TEXT("SceneColorTexture"), 1);
    SceneDepthTexture.Bind(initializer.ParameterMap, TEXT("SceneDepthTexture"), 1);
    MinZ_MaxZRatio.Bind(initializer.ParameterMap, TEXT("MinZ_MaxZRatio"), 1);
    FogDistanceScale.Bind(initializer.ParameterMap, TEXT("FogDistanceScale"));
    FogExtinctionDistance.Bind(initializer.ParameterMap, TEXT("FogExtinctionDistance"));
    FogInScattering.Bind(initializer.ParameterMap, TEXT("FogInScattering"));
    FogStartDistance.Bind(initializer.ParameterMap, TEXT("FogStartDistance"));
}
// 825d91a0
void FHeightFogPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneColorTexture << SceneDepthTexture << MinZ_MaxZRatio << FogDistanceScale << FogExtinctionDistance << FogInScattering << FogStartDistance;
}

// 825d9db8
FGammaCorrectionPixelShader::FGammaCorrectionPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
{
    SceneColorTexture.Bind(initializer.ParameterMap, TEXT("SceneColorTexture"));
    InverseGamma.Bind(initializer.ParameterMap, TEXT("InverseGamma"));
    ColorScale.Bind(initializer.ParameterMap, TEXT("ColorScale"));
    OverlayColor.Bind(initializer.ParameterMap, TEXT("OverlayColor"));
}
// 825d9ea0
void FGammaCorrectionPixelShader::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneColorTexture << InverseGamma << ColorScale << OverlayColor;
}

// 82531018
void FPointLightPolicy::ModShadowPixelParamsType::Bind(const FShaderParameterMap& map)
{
    LightPosition.Bind(map, TEXT("LightPosition"));
    FalloffExponent.Bind(map, TEXT("FalloffExponent"));
}
// 82539e20
void FSpotLightPolicy::ModShadowPixelParamsType::Bind(const FShaderParameterMap& map)
{
    LightPosition.Bind(map, TEXT("LightPosition"));
    FalloffExponent.Bind(map, TEXT("FalloffExponent"));
    SpotDirection.Bind(map, TEXT("SpotDirection"), 1);
    SpotAngles.Bind(map, TEXT("SpotAngles"), 1);
}

// 825bac20: the constructor of the modulated part
template <class LightPolicy>
TModShadowProjectionPixelShader<LightPolicy>::TModShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer) : FShadowProjectionPixelShader(initializer)
{
    ShadowModulateColor.Bind(initializer.ParameterMap, TEXT("ShadowModulateColor"));
    ScreenToWorld.Bind(initializer.ParameterMap, TEXT("ScreenToWorld"), 1);
    LightParameters.Bind(initializer.ParameterMap);
}
template <class LightPolicy>
void TModShadowProjectionPixelShader<LightPolicy>::Serialize(FArchive& ar)
{
    FShadowProjectionPixelShader::Serialize(ar);
    ar << ShadowModulateColor << ScreenToWorld;
    LightParameters.Serialize(ar);
}

// 825c06f8
template <class LightPolicy>
TModShadowVolumePixelShader<LightPolicy>::TModShadowVolumePixelShader(const FCompiledShaderInitializer& initializer) : FModShadowVolumePixelShader(initializer)
{
    SceneTextures.Bind(initializer.ParameterMap);
    ShadowModulateColor.Bind(initializer.ParameterMap, TEXT("ShadowModulateColor"));
    ScreenToWorld.Bind(initializer.ParameterMap, TEXT("ScreenToWorld"), 1);
    LightParameters.Bind(initializer.ParameterMap);
}
// 825c0a08
template <class LightPolicy>
void TModShadowVolumePixelShader<LightPolicy>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneTextures << ShadowModulateColor << ScreenToWorld;
    LightParameters.Serialize(ar);
}

IMPLEMENT_SHADER_TYPE(, FBloomBlendVertexShader, "FBloomBlendVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FMotionBlurVertexShader, "FMotionBlurVertexShader", 0x152)
IMPLEMENT_SHADER_TYPE(, FGammaCorrectionVertexShader, "FGammaCorrectionVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FOcclusionQueryVertexShader, "FOcclusionQueryVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FModShadowVolumeVertexShader, "FModShadowVolumeVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomGatherVertexShader, "FDOFAndBloomGatherVertexShader", 0x175)
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomBlendVertexShader, "FDOFAndBloomBlendVertexShader", 0x175)
IMPLEMENT_SHADER_TYPE(, FDepthOfFieldVertexShader, "FDepthOfFieldVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FDistortionApplyScreenVertexShader, "FDistortionApplyScreenVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FShadowProjectionVertexShader, "FShadowProjectionVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FModShadowProjectionVertexShader, "FModShadowProjectionVertexShader", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<1>, "TFilterVertexShader<1>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<2>, "TFilterVertexShader<2>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<3>, "TFilterVertexShader<3>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<4>, "TFilterVertexShader<4>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<5>, "TFilterVertexShader<5>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<6>, "TFilterVertexShader<6>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<7>, "TFilterVertexShader<7>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<8>, "TFilterVertexShader<8>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<9>, "TFilterVertexShader<9>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<10>, "TFilterVertexShader<10>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<11>, "TFilterVertexShader<11>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<12>, "TFilterVertexShader<12>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<13>, "TFilterVertexShader<13>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<14>, "TFilterVertexShader<14>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<15>, "TFilterVertexShader<15>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterVertexShader<16>, "TFilterVertexShader<16>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<1>, "TFilterPixelShader<1>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<2>, "TFilterPixelShader<2>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<3>, "TFilterPixelShader<3>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<4>, "TFilterPixelShader<4>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<5>, "TFilterPixelShader<5>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<6>, "TFilterPixelShader<6>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<7>, "TFilterPixelShader<7>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<8>, "TFilterPixelShader<8>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<9>, "TFilterPixelShader<9>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<10>, "TFilterPixelShader<10>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<11>, "TFilterPixelShader<11>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<12>, "TFilterPixelShader<12>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<13>, "TFilterPixelShader<13>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<14>, "TFilterPixelShader<14>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<15>, "TFilterPixelShader<15>", 0)
IMPLEMENT_SHADER_TYPE(template <>, TFilterPixelShader<16>, "TFilterPixelShader<16>", 0)
IMPLEMENT_SHADER_TYPE(, FDistortionApplyScreenPixelShader, "FDistortionApplyScreenPixelShader", 0x175)
IMPLEMENT_SHADER_TYPE(, FBloomBlendPixelShader, "FBloomBlendPixelShader", 0x149)
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomGatherPixelShader, "FDOFAndBloomGatherPixelShader", 0x161)
IMPLEMENT_SHADER_TYPE(, FDOFAndBloomBlendPixelShader, "FDOFAndBloomBlendPixelShader", 0x149)
IMPLEMENT_SHADER_TYPE(, FUberPostProcessBlendPixelShader, "FUberPostProcessBlendPixelShader", 0x16e)
IMPLEMENT_SHADER_TYPE(, FDepthOfFieldPixelShader, "FDepthOfFieldPixelShader", 0x149)
IMPLEMENT_SHADER_TYPE(, FMotionBlurPixelShader, "FMotionBlurPixelShader", 0x152)
IMPLEMENT_SHADER_TYPE(, FShadowProjectionPixelShader, "FShadowProjectionPixelShader", 0x15a)
IMPLEMENT_SHADER_TYPE(, FShadowVolumeVertexShader, "FShadowVolumeVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FHeightFogVertexShader, "FHeightFogVertexShader", 0)
IMPLEMENT_SHADER_TYPE(, FHeightFogPixelShader, "FHeightFogPixelShader", 0x163)
IMPLEMENT_SHADER_TYPE(, FGammaCorrectionPixelShader, "FGammaCorrectionPixelShader", 0x148)
IMPLEMENT_SHADER_TYPE(template <>, TModShadowProjectionPixelShader<FDirectionalLightPolicy>, "TModShadowProjectionPixelShader<FDirectionalLightPolicy>", 0x15a)
IMPLEMENT_SHADER_TYPE(template <>, TModShadowProjectionPixelShader<FPointLightPolicy>, "TModShadowProjectionPixelShader<FPointLightPolicy>", 0x15a)
IMPLEMENT_SHADER_TYPE(template <>, TModShadowProjectionPixelShader<FSpotLightPolicy>, "TModShadowProjectionPixelShader<FSpotLightPolicy>", 0x15a)
IMPLEMENT_SHADER_TYPE(template <>, TModShadowVolumePixelShader<FDirectionalLightPolicy>, "TModShadowVolumePixelShader<FDirectionalLightPolicy>", 0x15a)
IMPLEMENT_SHADER_TYPE(template <>, TModShadowVolumePixelShader<FPointLightPolicy>, "TModShadowVolumePixelShader<FPointLightPolicy>", 0x15a)
IMPLEMENT_SHADER_TYPE(template <>, TModShadowVolumePixelShader<FSpotLightPolicy>, "TModShadowVolumePixelShader<FSpotLightPolicy>", 0x15a)
