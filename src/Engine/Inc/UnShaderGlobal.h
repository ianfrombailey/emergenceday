// the shaders that exist once for all materials: filters, post process effects, shadow projection, fog.
// each one reads its parameters from the shader cache, or finds them by name after a compile.
#pragma once

#include "UnShader.h"

struct FSceneView;
struct FProjectedShadowInfo;
struct FLightSceneInfo;

#define DECLARE_SHADER_TYPE(Class)                                             \
public:                                                                        \
    static FShaderType StaticType;                                             \
    static FShader* ConstructSerializedInstance() { return new Class; }        \
    static FShader* ConstructCompiledInstance(const FCompiledShaderInitializer& initializer) { return new Class(initializer); } \
    Class() = default;

#define IMPLEMENT_SHADER_TYPE(Prefix, Class, Name, MinPackageVersion)          \
    Prefix FShaderType Class::StaticType(TEXT(Name), MinPackageVersion, Class::ConstructSerializedInstance, Class::ConstructCompiledInstance);

// how a shader reads the colors and depths of the scene that are resolved so far
struct FSceneTextureShaderParameters {
    FShaderParameter SceneColorTexture;
    FShaderParameter SceneDepthTexture;
    FShaderParameter MinZ_MaxZRatio;
    FShaderParameter ScreenPositionScaleBias;

    void Bind(const FShaderParameterMap& map); // 825b4328
    // 825b43b8: the raw colors are the bits of the surface, without a conversion
    void Set(FCommandContextRHI* context, const FSceneView& view, FShader* shader, UBOOL bilinearFilter = 0, UBOOL rawSceneColor = 0) const;
};
FArchive& operator<<(FArchive& ar, FSceneTextureShaderParameters& parameters); // 825b46c8

struct FDOFAndBloomShaderParameters {
    FShaderParameter PackedParameters;
    FShaderParameter MinMaxBlurClamp;

    void Bind(const FShaderParameterMap& map); // 82520230
};

// a shader without parameters
class FPlainShader : public FShader {
public:
    using FShader::FShader;
};
class FBloomBlendVertexShader final : public FPlainShader {
    DECLARE_SHADER_TYPE(FBloomBlendVertexShader)
    using FPlainShader::FPlainShader;
};
class FMotionBlurVertexShader final : public FPlainShader {
    DECLARE_SHADER_TYPE(FMotionBlurVertexShader)
    using FPlainShader::FPlainShader;
};
class FGammaCorrectionVertexShader final : public FPlainShader {
    DECLARE_SHADER_TYPE(FGammaCorrectionVertexShader)
    using FPlainShader::FPlainShader;
};

class FOcclusionQueryVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FOcclusionQueryVertexShader)
    explicit FOcclusionQueryVertexShader(const FCompiledShaderInitializer& initializer);
    void SetParameters(FCommandContextRHI* context, const FSceneView& view); // 82491578
    void Serialize(FArchive& ar) override; // 825b8f40

    FShaderParameter ViewProjectionMatrix; // 0x50
};

class FModShadowVolumeVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FModShadowVolumeVertexShader)
    explicit FModShadowVolumeVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b8f40

    FShaderParameter ViewProjectionMatrix; // 0x50
};

class FDOFAndBloomGatherVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FDOFAndBloomGatherVertexShader)
    explicit FDOFAndBloomGatherVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b8f40

    FShaderParameter SampleOffsets; // 0x50
};

class FDOFAndBloomBlendVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FDOFAndBloomBlendVertexShader)
    explicit FDOFAndBloomBlendVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b8f40

    FShaderParameter SceneCoordinateScaleBias; // 0x50
};

class FDepthOfFieldVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FDepthOfFieldVertexShader)
    explicit FDepthOfFieldVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b8f40

    FShaderParameter ScreenPositionScaleBias; // 0x50
};

struct FViewInfo;

class FDistortionApplyScreenVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FDistortionApplyScreenVertexShader)
    explicit FDistortionApplyScreenVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b8f40

    FShaderParameter Transform; // 0x50
};

class FShadowProjectionVertexShader : public FShader {
    DECLARE_SHADER_TYPE(FShadowProjectionVertexShader)
    explicit FShadowProjectionVertexShader(const FCompiledShaderInitializer& initializer); // 825ba260
    void Serialize(FArchive& ar) override; // 825b8f40
    void SetParameters(FCommandContextRHI* context, const FSceneView& view); // 825ba2d8

    FShaderParameter ViewProjectionMatrix; // 0x50
};

class FModShadowProjectionVertexShader final : public FShadowProjectionVertexShader {
    DECLARE_SHADER_TYPE(FModShadowProjectionVertexShader)
    using FShadowProjectionVertexShader::FShadowProjectionVertexShader; // 825b9b48
};

// blurs a picture with this many samples
template <INT NumSamples>
class TFilterVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(TFilterVertexShader)
    explicit TFilterVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b8f40
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);
    void SetParameters(FCommandContextRHI* context, const FVector2D* offsets);

    FShaderParameter SampleOffsets; // 0x50
};

template <INT NumSamples>
class TFilterPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(TFilterPixelShader)
    explicit TFilterPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b7398
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);
    void SetParameters(FCommandContextRHI* context, const FRHISamplerState* state, const FRHITexture* texture, const FLinearColor* weights);

    FShaderParameter FilterTexture; // 0x50
    FShaderParameter SampleWeights; // 0x54
};

class FDistortionApplyScreenPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FDistortionApplyScreenPixelShader)
    explicit FDistortionApplyScreenPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825b7398

    FShaderParameter AccumulatedDistortionTexture; // 0x50
    FShaderParameter SceneColorTexture; // 0x54
};

class FBloomBlendPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FBloomBlendPixelShader)
    explicit FBloomBlendPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 82511130

    FShaderParameter BlurredImage; // 0x50
    FShaderParameter BloomAlpha; // 0x54
};

class FDOFAndBloomGatherPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FDOFAndBloomGatherPixelShader)
    explicit FDOFAndBloomGatherPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 82520390

    FDOFAndBloomShaderParameters DOFParameters; // 0x50
    FSceneTextureShaderParameters SceneTextures; // 0x58
    FShaderParameter BloomScale; // 0x68
};

class FDOFAndBloomBlendPixelShader : public FShader {
    DECLARE_SHADER_TYPE(FDOFAndBloomBlendPixelShader)
    explicit FDOFAndBloomBlendPixelShader(const FCompiledShaderInitializer& initializer); // 825203e0
    void Serialize(FArchive& ar) override; // 82520390

    FDOFAndBloomShaderParameters DOFParameters; // 0x50
    FSceneTextureShaderParameters SceneTextures; // 0x58
    FShaderParameter BlurredImage; // 0x68
};

// depth of field, bloom, the color curves and gamma in one pass
class FUberPostProcessBlendPixelShader final : public FDOFAndBloomBlendPixelShader {
    DECLARE_SHADER_TYPE(FUberPostProcessBlendPixelShader)
    explicit FUberPostProcessBlendPixelShader(const FCompiledShaderInitializer& initializer); // 82543e50
    void Serialize(FArchive& ar) override; // 82543f48

    FShaderParameter SceneShadowsAndDesaturation; // 0x6c
    FShaderParameter SceneInverseHighLights; // 0x70
    FShaderParameter SceneMidTones; // 0x74
    FShaderParameter SceneScaledLuminanceWeights; // 0x78
    FShaderParameter GammaColorScaleAndInverse; // 0x7c
    FShaderParameter GammaOverlayColor; // 0x80
};

class FDepthOfFieldPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FDepthOfFieldPixelShader)
    explicit FDepthOfFieldPixelShader(const FCompiledShaderInitializer& initializer); // 825217d8
    void Serialize(FArchive& ar) override; // 82521e10

    FShaderParameter SceneBlurTexture; // 0x50
    FShaderParameter SceneColorTexture; // 0x54
    FShaderParameter SceneDepthTexture; // 0x58
    FShaderParameter MinZ_MaxZRatio; // 0x5c
    FShaderParameter BlurTexelSize; // 0x60
    FShaderParameter FocusDistance; // 0x64
    FShaderParameter FocusRadius; // 0x68
    FShaderParameter FalloffExponent; // 0x6c
    FShaderParameter BlurKernelSize; // 0x70
    FShaderParameter MinMaxBlurClamp; // 0x74
    FShaderParameter ModulateBlurColor; // 0x78
};

class FMotionBlurPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FMotionBlurPixelShader)
    explicit FMotionBlurPixelShader(const FCompiledShaderInitializer& initializer); // 82530138
    void Serialize(FArchive& ar) override; // 82530258

    FSceneTextureShaderParameters SceneTextures; // 0x50
    FShaderParameter VelocityBuffer; // 0x60
    FShaderParameter ScreenToWorld; // 0x64
    FShaderParameter PrevViewProjMatrix; // 0x68
    FShaderParameter StaticVelocityParameters; // 0x6c
    FShaderParameter DynamicVelocityParameters; // 0x70
    FShaderParameter SceneColorBiasFactor; // 0x74
};

// darkens the pixels that a shadow depth picture hides from the light
class FShadowProjectionPixelShader : public FShader {
    DECLARE_SHADER_TYPE(FShadowProjectionPixelShader)
    explicit FShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer); // 825ba360
    void Serialize(FArchive& ar) override; // 825babb8
    virtual void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow); // 825ba4e8
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment); // 825ba428

    FSceneTextureShaderParameters SceneTextures; // 0x50
    FShaderParameter ScreenToShadowMatrix; // 0x60
    FShaderParameter ShadowDepthTexture; // 0x64
    FShaderParameter SampleOffsets; // 0x68
};

class FShadowVolumeVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FShadowVolumeVertexShader)
    explicit FShadowVolumeVertexShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825bfe98

    FShaderParameter ViewProjectionMatrix; // 0x50
    FShaderParameter LightPosition; // 0x54
    FShaderParameter BaseExtrusion; // 0x58
    FShaderParameter LocalToWorld; // 0x60
};

class FHeightFogVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FHeightFogVertexShader)
    explicit FHeightFogVertexShader(const FCompiledShaderInitializer& initializer); // 825d8688
    void Serialize(FArchive& ar) override; // 825d8c58
    void SetParameters(FCommandContextRHI* context, const FViewInfo& view); // 825d8770

    FShaderParameter ScreenPositionScaleBias; // 0x50
    FShaderParameter FogMinHeight; // 0x54
    FShaderParameter FogMaxHeight; // 0x58
    FShaderParameter ScreenToWorld; // 0x5c
    FShaderParameter CameraPosition; // 0x60
};

class FHeightFogPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FHeightFogPixelShader)
    explicit FHeightFogPixelShader(const FCompiledShaderInitializer& initializer); // 825d8df0
    void Serialize(FArchive& ar) override; // 825d91a0
    void SetParameters(FCommandContextRHI* context, const FViewInfo& view); // 825d8f10

    FShaderParameter SceneColorTexture; // 0x50
    FShaderParameter SceneDepthTexture; // 0x54
    FShaderParameter MinZ_MaxZRatio; // 0x58
    FShaderParameter FogDistanceScale; // 0x60
    FShaderParameter FogExtinctionDistance; // 0x64
    FShaderParameter FogInScattering; // 0x68
    FShaderParameter FogStartDistance; // 0x6c
};

class FGammaCorrectionPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FGammaCorrectionPixelShader)
    explicit FGammaCorrectionPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override; // 825d9ea0
    void SetParameters(FCommandContextRHI* context, const FViewInfo& view);

    FShaderParameter SceneColorTexture; // 0x50
    FShaderParameter InverseGamma; // 0x54
    FShaderParameter ColorScale; // 0x58
    FShaderParameter OverlayColor; // 0x5c
};

// what a modulated shadow needs of its light
struct FDirectionalLightPolicy {
    struct ModShadowPixelParamsType {
        void Bind(const FShaderParameterMap&) {}
        void Serialize(FArchive&) {}
        void Set(FCommandContextRHI*, FShader*, const FLightSceneInfo*) const {}
    };
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment); // 82514bc0
};
struct FPointLightPolicy {
    struct ModShadowPixelParamsType {
        FShaderParameter LightPosition;
        FShaderParameter FalloffExponent;
        void Bind(const FShaderParameterMap& map); // 82531018
        void Serialize(FArchive& ar) { ar << LightPosition << FalloffExponent; }
        void Set(FCommandContextRHI* context, FShader* shader, const FLightSceneInfo* light) const; // 825311d8
    };
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment); // 82531078
};
struct FSpotLightPolicy {
    struct ModShadowPixelParamsType {
        FShaderParameter LightPosition;
        FShaderParameter FalloffExponent;
        FShaderParameter SpotDirection;
        FShaderParameter SpotAngles;
        void Bind(const FShaderParameterMap& map); // 82539e20
        void Serialize(FArchive& ar) { ar << LightPosition << FalloffExponent << SpotDirection << SpotAngles; } // 82539eb0
        void Set(FCommandContextRHI* context, FShader* shader, const FLightSceneInfo* light) const; // 8253a380
    };
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment); // 82539f18
};

// multiplies the scene with the color of a shadow
template <class LightPolicy>
class TModShadowProjectionPixelShader final : public FShadowProjectionPixelShader {
    DECLARE_SHADER_TYPE(TModShadowProjectionPixelShader)
    explicit TModShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override;
    void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow) override;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);

    FShaderParameter ShadowModulateColor; // 0x6c
    FShaderParameter ScreenToWorld;
    typename LightPolicy::ModShadowPixelParamsType LightParameters;
};

// the same for the pixels that a shadow volume marked
class FModShadowVolumePixelShader : public FShader {
public:
    using FShader::FShader;
    virtual void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light) = 0; // 0x24
};
template <class LightPolicy>
class TModShadowVolumePixelShader final : public FModShadowVolumePixelShader {
    DECLARE_SHADER_TYPE(TModShadowVolumePixelShader)
    explicit TModShadowVolumePixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override;
    void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light) override;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);

    FSceneTextureShaderParameters SceneTextures; // 0x50
    FShaderParameter ShadowModulateColor;        // 0x60
    FShaderParameter ScreenToWorld;
    typename LightPolicy::ModShadowPixelParamsType LightParameters;
};
