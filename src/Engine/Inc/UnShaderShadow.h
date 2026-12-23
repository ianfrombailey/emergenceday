// the shaders that put projected shadows into the scene, and the values the renderer gives them.
#pragma once

#include "UnMatrix.h"
#include "UnParticleRender.h"
#include "UnSceneCapture.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderGlobal.h"

struct FProjectedShadowInfo;

struct FDirectionalLightSceneInfo : FLightSceneInfo {
    using FLightSceneInfo::FLightSceneInfo;
    UBOOL GetProjectedShadowInitializer(const FPlane& subject, FProjectedShadowInitializer& initializer) const override; // 82514c20
};
struct FPointLightSceneInfo : FLightSceneInfo {
    explicit FPointLightSceneInfo(const UPointLightComponent* component);
    FLOAT GetRadius() const override { return Radius; }                    // 82531ab8
    UBOOL AffectsBounds(const FBoxSphereBounds& bounds) const override;    // 8253bb00
    void SetScissorRect(FCommandContextRHI* context, const FSceneView& view) const override; // 82531ac0
    UBOOL GetProjectedShadowInitializer(const FPlane& subject, FProjectedShadowInitializer& initializer) const override; // 8253bb58

    FLOAT Radius;                // 0x190
    FLOAT InvRadius;             // 0x194
    FLOAT FalloffExponent;       // 0x198
    FLOAT ShadowFalloffExponent; // 0x19c
};
struct FSpotLightSceneInfo : FPointLightSceneInfo {
    explicit FSpotLightSceneInfo(const USpotLightComponent* component);
    UBOOL AffectsBounds(const FBoxSphereBounds& bounds) const override; // 8253a088

    FLOAT CosInnerCone;         // 0x300
    FLOAT CosOuterCone;         // 0x304
    FLOAT InvCosConeDifference; // 0x308
    FLOAT SinOuterCone;         // 0x30c
};

// what the scene was resolved to
extern FTexture2DRHIRef GSceneColorTexture;    // 82c0de50
extern FTexture2DRHIRef GSceneColorRawTexture;    // 82c0de74, the bits of the scene color as they are
extern FTexture2DRHIRef GLightAttenuationTexture; // 82c0df28, what the shadows leave of a light. distortion adds up its offsets here.
extern FTexture2DRHIRef GSceneDepthTexture;    // 82c0de98
extern UBOOL GLightAttenuationIsValid;         // 82c0df70, the raw color has the light that is left by the shadows
extern FTexture2DRHIRef GShadowDepthTexture;   // 82c0debc
extern FTexture2DRHIRef GVelocityTexture;      // 82c0df4c
extern FTexture2DRHIRef GFilterColorTexture;   // 82c0de2c, small pictures for blurs
extern FSurfaceRHIRef GFilterColorSurface;     // 82c0de30

FMatrix GetScreenToWorldMatrix(const FSceneView& view); // from the position on the screen with the depth of the scene

// one register, or some from the offset on
void SetPixelShaderValue(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FLOAT* values, INT offset = 0); // 8251abc0
void SetPixelShaderValue(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FMatrix& value); // 82222460
void SetTextureParameter(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FRHISamplerState* state,
                         const FRHITexture* texture);

// from the position on the screen to the place in the picture of the scene
void GetScreenPositionScaleBias(const FSceneView& view, FLOAT (&scaleBias)[4]);
void SetScreenPositionScaleBias(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FSceneView& view);

// the samples of a shadow with a soft edge. the edge samples find out if the others are needed.
struct FLowShadowQuality {
    static constexpr INT NumEdgeSamples = 4, NumRefiningSamples = 12;
    static const FLOAT EdgeSamples[NumEdgeSamples][2], RefiningSamples[NumRefiningSamples][2];
};
struct FMediumShadowQuality {
    static constexpr INT NumEdgeSamples = 8, NumRefiningSamples = 24;
    static const FLOAT EdgeSamples[NumEdgeSamples][2], RefiningSamples[NumRefiningSamples][2];
};
struct FHighShadowQuality {
    static constexpr INT NumEdgeSamples = 8, NumRefiningSamples = 32;
    static constexpr const FLOAT (&EdgeSamples)[NumEdgeSamples][2] = FMediumShadowQuality::EdgeSamples;
    static const FLOAT RefiningSamples[NumRefiningSamples][2];
};

UBOOL ShouldUseBranchingShadows(BYTE platform);
INT GetBranchingShadowQuality(BYTE technique); // 0 low, 1 medium, 2 high
FShader* ChooseBranchingShadowShader(BYTE platform, FShader* low, FShader* medium, FShader* high);

class FBranchingShadowProjectionPixelShader : public FShader {
public:
    using FShader::FShader;
    virtual void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow) = 0; // 0x24
};
template <class Quality>
class TBranchingShadowProjectionPixelShader : public FBranchingShadowProjectionPixelShader {
    DECLARE_SHADER_TYPE(TBranchingShadowProjectionPixelShader)
    explicit TBranchingShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override;
    void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow) override;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);

    // the console has a copy of the samples here
    FSceneTextureShaderParameters SceneTextures;
    FShaderParameter ScreenToShadowMatrix;
    FShaderParameter ShadowDepthTexture;
    FShaderParameter RandomAngleTexture;
    FShaderParameter RefiningSampleOffsets;
    FShaderParameter EdgeSampleOffsets;
    FShaderParameter InvRandomAngleTextureSize;
};

template <class LightPolicy, class Quality>
class TBranchingModShadowProjectionPixelShader final : public TBranchingShadowProjectionPixelShader<Quality> {
    DECLARE_SHADER_TYPE(TBranchingModShadowProjectionPixelShader)
    explicit TBranchingModShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer);
    void Serialize(FArchive& ar) override;
    void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow) override;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);

    FShaderParameter ShadowModulateColor;
    FShaderParameter ScreenToWorld;
    typename LightPolicy::ModShadowPixelParamsType LightParameters;
};
