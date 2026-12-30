#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"

#include <cmath>

#include "EngineClasses.h"
#include "UnWorld.h"

// 82bbf728
const FLOAT FLowShadowQuality::EdgeSamples[4][2] = {
    {-0.096732f, 0.99531f}, {0.260201f, -0.965555f}, {0.901758f, 0.432242f}, {-0.976801f, -0.214147f},
};
// 82bbf748
const FLOAT FMediumShadowQuality::EdgeSamples[8][2] = {
    {-0.046244f, -0.99893f}, {0.316557f, 0.948573f}, {-0.958236f, 0.285978f}, {0.912094f, -0.409981f},
    {-0.961936f, -0.273275f}, {0.982681f, 0.185307f}, {-0.221212f, 0.975226f}, {0.794196f, -0.607661f},
};
// 82bbf788
const FLOAT FLowShadowQuality::RefiningSamples[12][2] = {
    {0.838311f, -0.535163f}, {0.250466f, -0.220627f}, {0.387744f, -0.548799f}, {-0.512371f, 0.570049f},
    {-0.907283f, 0.113584f}, {-0.738344f, -0.505436f}, {0.085194f, 0.305618f}, {-0.293107f, -0.016795f},
    {0.027704f, 0.708739f}, {0.053306f, -0.594006f}, {0.345382f, -0.909465f}, {-0.586266f, -0.229196f},
};
// 82bbf7e8
const FLOAT FMediumShadowQuality::RefiningSamples[24][2] = {
    {-0.840328f, 0.541797f}, {0.662232f, -0.656196f}, {0.559291f, 0.435458f}, {-0.025865f, -0.064991f},
    {0.83504f, 0.210535f}, {0.271059f, -0.505058f}, {0.248493f, 0.767084f}, {-0.596259f, 0.621869f},
    {-0.326291f, 0.1755f}, {0.643448f, -0.439298f}, {-0.406031f, -0.841996f}, {-0.795511f, -0.105329f},
    {0.309025f, 0.352076f}, {-0.162909f, 0.375198f}, {-0.726905f, -0.446674f}, {0.027331f, -0.337222f},
    {0.543546f, 0.735876f}, {0.309095f, -0.710946f}, {-0.58279f, 0.154986f}, {-0.20346f, -0.272108f},
    {0.491919f, -0.171667f}, {-0.405075f, -0.44773f}, {-0.416467f, -0.07239f}, {-0.025764f, 0.565929f},
};
// 82bbf8a8
const FLOAT FHighShadowQuality::RefiningSamples[32][2] = {
    {0.522456f, 0.010821f}, {0.948822f, -0.133876f}, {-0.25035f, -0.478179f}, {-0.200341f, -0.181412f},
    {-0.216907f, 0.163176f}, {0.444341f, 0.582881f}, {0.318114f, -0.339968f}, {0.323013f, 0.893671f},
    {0.103426f, 0.394928f}, {0.11775f, -0.064166f}, {-0.54017f, -0.51283f}, {0.198264f, 0.719767f},
    {-0.446541f, 0.255523f}, {-0.154845f, 0.399522f}, {-0.132838f, -0.897569f}, {-0.619868f, 0.685406f},
    {0.359397f, 0.23167f}, {-0.027417f, 0.040958f}, {-0.044174f, -0.529273f}, {0.50418f, -0.377851f},
    {0.175422f, 0.213013f}, {-0.039336f, 0.7999f}, {-0.28338f, -0.786142f}, {0.241633f, 0.61417f},
    {-0.948119f, 0.020092f}, {0.584043f, 0.276241f}, {-0.052446f, 0.235604f}, {-0.077916f, -0.310481f},
    {0.139518f, -0.312672f}, {-0.371752f, 0.465338f}, {0.28738f, -0.041448f}, {0.202267f, -0.726132f},
};
FTexture2DRHIRef GSceneColorTexture;
FTexture2DRHIRef GSceneColorRawTexture;
FTexture2DRHIRef GLightAttenuationTexture;
UBOOL GLightAttenuationIsValid = 0;
FTexture2DRHIRef GSceneDepthTexture;
FTexture2DRHIRef GShadowDepthTexture;

constexpr FLOAT ShadowBufferTexel = 1.f / 864.f; // 821367b8
constexpr FLOAT InvZPrecision = 0.999f;          // 821364e8, keeps the far end in front of infinity

// 8251abc0
void SetPixelShaderValue(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FLOAT* values, INT offset)
{
    shader->GetPixelShader();
    if (!parameter.IsBound())
        return;
    const INT index = parameter.BaseIndex + offset;
    FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, index, values, 1);
    context->DirtyPixelConstants |= 0x8000000000000000ull >> (index >> 2);
}
void SetPixelShaderValue(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FMatrix& value)
{
    for (INT row = 0; row < 4; row++)
        SetPixelShaderValue(context, shader, parameter, &(&value.XPlane)[row].X, row);
}
void SetTextureParameter(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FRHISamplerState* state,
                         const FRHITexture* texture)
{
    FRHIPixelShader* pixelShader = shader->GetPixelShader();
    if (parameter.IsBound())
        RHISetSamplerState(context, pixelShader, parameter.BaseIndex, state, texture);
}

void GetScreenPositionScaleBias(const FSceneView& view, FLOAT (&scaleBias)[4])
{
    const FLOAT width = static_cast<FLOAT>(GSceneRenderTargets.BufferSizeX), height = static_cast<FLOAT>(GSceneRenderTargets.BufferSizeY);
    scaleBias[0] = view.SizeX / width * 0.5f;
    scaleBias[1] = view.SizeY / height * -0.5f;
    scaleBias[2] = ((view.SizeY + 1.f) * 0.5f + view.RenderTargetY) / height;
    scaleBias[3] = ((view.SizeX + 1.f) * 0.5f + view.RenderTargetX) / width;
}
void SetScreenPositionScaleBias(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FSceneView& view)
{
    if (parameter.IsBound()) {
        FLOAT scaleBias[4];
        GetScreenPositionScaleBias(view, scaleBias);
        SetPixelShaderValue(context, shader, parameter, scaleBias);
    }
}

// 825b43b8
void FSceneTextureShaderParameters::Set(FCommandContextRHI* context, const FSceneView& view, FShader* shader, UBOOL bilinearFilter, UBOOL rawSceneColor) const
{
    if (SceneColorTexture.IsBound()) {
        if (!rawSceneColor)
            NoteSceneColorRead(shader, SceneColorTexture.BaseIndex);
        const FRHISamplerState* state =
            bilinearFilter == 1 ? TStaticSamplerState<SF_Bilinear>::GetRHI() : TStaticSamplerState<>::GetRHI();
        SetTextureParameter(context, shader, SceneColorTexture, state, rawSceneColor ? GLightAttenuationTexture : GSceneColorTexture);
    }
    if (SceneDepthTexture.IsBound() && GSceneDepthTexture)
        SetTextureParameter(context, shader, SceneDepthTexture, TStaticSamplerState<>::GetRHI(), GSceneDepthTexture);
    SetPixelShaderValue(context, shader, MinZ_MaxZRatio, view.InvDeviceZToWorldZ);
    SetScreenPositionScaleBias(context, shader, ScreenPositionScaleBias, view);
}

static FPlane MakeRow(FLOAT x, FLOAT y, FLOAT z, FLOAT w)
{
    FPlane row;
    row.X = x, row.Y = y, row.Z = z, row.W = w;
    return row;
}
static FMatrix MakeRows(const FPlane& x, const FPlane& y, const FPlane& z, const FPlane& w)
{
    FMatrix m;
    m.XPlane = x, m.YPlane = y, m.ZPlane = z, m.WPlane = w;
    return m;
}

// part of 825ba4e8 and 825161a8
FMatrix FProjectedShadowInfo::GetScreenToShadowMatrix(const FSceneView& view) const
{
    const FMatrix& projection = view.ProjectionMatrix;
    const FMatrix screenToClip = MakeRows(MakeRow(1.f, 0.f, 0.f, 0.f), MakeRow(0.f, 1.f, 0.f, 0.f), MakeRow(0.f, 0.f, projection.ZPlane.Z, 1.f),
                                          MakeRow(0.f, 0.f, projection.WPlane.Z, 0.f));
    const FLOAT halfSize = static_cast<FLOAT>(Resolution) * (0.5f * ShadowBufferTexel);
    const FLOAT biasX = (static_cast<FLOAT>(X + Border) + 0.5f) * ShadowBufferTexel + halfSize;
    const FLOAT biasY = (static_cast<FLOAT>(Y + Border) + 0.5f) * ShadowBufferTexel + halfSize;
    const FMatrix clipToTexture = MakeRows(MakeRow(halfSize, 0.f, 0.f, 0.f), MakeRow(0.f, -halfSize, 0.f, 0.f),
                                           MakeRow(0.f, 0.f, 1.f / MaxSubjectDepth, 0.f), MakeRow(biasX, biasY, 0.f, 1.f));
    return screenToClip * view.InvViewProjectionMatrix * SubjectAndReceiverMatrix * clipToTexture;
}

// for the modulated shadows, which find the place in the world to fade with the distance from the light
FMatrix GetScreenToWorldMatrix(const FSceneView& view)
{
    return MakeRows(MakeRow(1.f, 0.f, 0.f, 0.f), MakeRow(0.f, 1.f, 0.f, 0.f), MakeRow(0.f, 0.f, InvZPrecision, 1.f),
                    MakeRow(0.f, 0.f, view.NearClippingDistance * -InvZPrecision, 0.f)) *
           view.InvViewProjectionMatrix;
}

// white where the shadow has faded out
static void SetShadowModulateColor(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FProjectedShadowInfo& shadow)
{
    const FLinearColor& c = shadow.LightSceneInfo->ModShadowColor;
    const FLOAT alpha = shadow.FadeAlpha;
    const FLOAT color[4] = {(c.R - 1.f) * alpha + 1.f, (c.G - 1.f) * alpha + 1.f, (c.B - 1.f) * alpha + 1.f, (c.A - 1.f) * alpha + 1.f};
    SetPixelShaderValue(context, shader, parameter, color);
}

// 82514bc0
void FDirectionalLightPolicy::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("MODSHADOW_LIGHTTYPE_DIRECTIONAL"), TEXT("1"));
}
// 82531078
void FPointLightPolicy::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("MODSHADOW_LIGHTTYPE_POINT"), TEXT("1"));
}
// 82539f18
void FSpotLightPolicy::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("MODSHADOW_LIGHTTYPE_SPOT"), TEXT("1"));
}
static void SetPointLight(FCommandContextRHI* context, FShader* shader, const FShaderParameter& position, const FShaderParameter& exponent,
                          const FPointLightSceneInfo& light)
{
    const FLOAT positionAndInvRadius[4] = {light.Origin.X, light.Origin.Y, light.Origin.Z, 1.f / light.Radius};
    SetPixelShaderValue(context, shader, position, positionAndInvRadius);
    SetPixelShaderValue(context, exponent, light.ShadowFalloffExponent);
}
// 825311d8
void FPointLightPolicy::ModShadowPixelParamsType::Set(FCommandContextRHI* context, FShader* shader, const FLightSceneInfo* light) const
{
    SetPointLight(context, shader, LightPosition, FalloffExponent, *static_cast<const FPointLightSceneInfo*>(light));
}
// 8253a380
void FSpotLightPolicy::ModShadowPixelParamsType::Set(FCommandContextRHI* context, FShader* shader, const FLightSceneInfo* light) const
{
    const FSpotLightSceneInfo& spot = *static_cast<const FSpotLightSceneInfo*>(light);
    SetPointLight(context, shader, LightPosition, FalloffExponent, spot);
    // the console leaves the inverse radius in the last value, the shader reads three
    const FLOAT direction[4] = {spot.WorldToLight.XPlane.Z, spot.WorldToLight.YPlane.Z, spot.WorldToLight.ZPlane.Z, 1.f / spot.Radius};
    SetPixelShaderValue(context, shader, SpotDirection, direction);
    const FLOAT angles[4] = {spot.CosOuterCone, spot.InvCosConeDifference, 0.f, 0.f};
    SetPixelShaderValue(context, shader, SpotAngles, angles);
}

// 825ba2d8
void FShadowProjectionVertexShader::SetParameters(FCommandContextRHI* context, const FSceneView& view)
{
    SetVertexShaderValue(context, this, ViewProjectionMatrix, &view.ViewProjectionMatrix.XPlane.X, 4);
}

// 825ba428
void FShadowProjectionPixelShader::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("NUM_SAMPLE_CHUNKS"), *Printf(TEXT("%u"), 4));
}
// 825ba4e8
void FShadowProjectionPixelShader::SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow)
{
    SceneTextures.Set(context, view, this);
    SetPixelShaderValue(context, this, ScreenToShadowMatrix, shadow.GetScreenToShadowMatrix(view));
    SetTextureParameter(context, this, ShadowDepthTexture, TStaticSamplerState<>::GetRHI(), GShadowDepthTexture);

    // a grid of 4 by 4 texels that is turned against the grid of the depth picture, 82c127e0
    static const FLOAT grid[16][2] = {{-1.5f, -1.5f}, {-0.5f, -1.5f}, {0.5f, -1.5f}, {1.5f, -1.5f}, {-1.5f, -0.5f}, {-0.5f, -0.5f},
                                      {0.5f, -0.5f},  {1.5f, -0.5f},  {-1.5f, 0.5f}, {-0.5f, 0.5f}, {0.5f, 0.5f},   {1.5f, 0.5f},
                                      {-1.5f, 1.5f},  {-0.5f, 1.5f},  {0.5f, 1.5f},  {1.5f, 1.5f}};
    constexpr DOUBLE angle = 0.7853981852531433; // an eighth of a turn
    const FLOAT cosine = static_cast<FLOAT>(std::cos(angle)), sine = static_cast<FLOAT>(std::sin(angle));
    for (INT i = 0; i < 16; i += 2) {
        const FLOAT *a = grid[i], *b = grid[i + 1];
        // the shader reads the second one from the end
        const FLOAT offsets[4] = {
            (a[1] * sine + a[0] * cosine) * ShadowBufferTexel,
            (a[1] * cosine - a[0] * sine) * ShadowBufferTexel,
            (b[1] * cosine - b[0] * sine) * ShadowBufferTexel,
            (b[1] * sine + b[0] * cosine) * ShadowBufferTexel,
        };
        SetPixelShaderValue(context, this, SampleOffsets, offsets, i / 2);
    }
}

// 825bacb0
template <class LightPolicy>
void TModShadowProjectionPixelShader<LightPolicy>::SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow)
{
    FShadowProjectionPixelShader::SetParameters(context, view, shadow);
    SetShadowModulateColor(context, this, ShadowModulateColor, shadow);
    SetPixelShaderValue(context, this, ScreenToWorld, GetScreenToWorldMatrix(view));
    LightParameters.Set(context, this, shadow.LightSceneInfo);
}
template <class LightPolicy>
void TModShadowProjectionPixelShader<LightPolicy>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    FShadowProjectionPixelShader::ModifyCompilationEnvironment(environment);
    LightPolicy::ModifyCompilationEnvironment(environment);
}

// 825c07a8
template <class LightPolicy>
void TModShadowVolumePixelShader<LightPolicy>::SetParameters(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light)
{
    SceneTextures.Set(context, view, this);
    SetPixelShaderValue(context, this, ShadowModulateColor, &light->ModShadowColor.R);
    SetPixelShaderValue(context, this, ScreenToWorld, GetScreenToWorldMatrix(view));
    LightParameters.Set(context, this, light);
}
template <class LightPolicy>
void TModShadowVolumePixelShader<LightPolicy>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    LightPolicy::ModifyCompilationEnvironment(environment);
}

// 825c1560
UBOOL ShouldUseBranchingShadows(BYTE platform)
{
    return (platform == SP_PCD3D_SM3 && GEngine->bEnableBranchingPCFShadows) || platform == 3 || platform == 4 || platform == 5;
}
// the choice of the user on the first platform, a fixed one on the others
INT GetBranchingShadowQuality(BYTE technique)
{
    if (technique == SP_PCD3D_SM3)
        return GEngine->BranchingPCFQuality == 0 ? 0 : GEngine->BranchingPCFQuality == 1 ? 1 : 2;
    return technique == 3 ? 0 : technique == 4 ? 1 : 2;
}
// 825c15a8
FShader* ChooseBranchingShadowShader(BYTE platform, FShader* low, FShader* medium, FShader* high)
{
    FShader* const shaders[3] = {low, medium, high};
    return shaders[GetBranchingShadowQuality(platform)];
}

// 8251a368, 8251a588, 8251a7a8
template <class Quality>
TBranchingShadowProjectionPixelShader<Quality>::TBranchingShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer) : FBranchingShadowProjectionPixelShader(initializer)
{
    const FShaderParameterMap& map = initializer.ParameterMap;
    SceneTextures.Bind(map);
    ScreenToShadowMatrix.Bind(map, TEXT("ScreenToShadowMatrix"), 1);
    InvRandomAngleTextureSize.Bind(map, TEXT("InvRandomAngleTextureSize"), 1);
    ShadowDepthTexture.Bind(map, TEXT("ShadowDepthTexture"), 1);
    RandomAngleTexture.Bind(map, TEXT("RandomAngleTexture"), 1);
    RefiningSampleOffsets.Bind(map, TEXT("RefiningSampleOffsets"), 1);
    EdgeSampleOffsets.Bind(map, TEXT("EdgeSampleOffsets"), 1);
}
// 82516958, 82517608, 825182b8
template <class Quality>
void TBranchingShadowProjectionPixelShader<Quality>::Serialize(FArchive& ar)
{
    FShader::Serialize(ar);
    ar << SceneTextures << ScreenToShadowMatrix << InvRandomAngleTextureSize << ShadowDepthTexture << RandomAngleTexture << RefiningSampleOffsets
       << EdgeSampleOffsets;
}
// 82518b38, 82518c98, 82518df8
template <class Quality>
void TBranchingShadowProjectionPixelShader<Quality>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    environment.SetDefine(TEXT("NUM_REFINING_SAMPLE_CHUNKS"), *Printf(TEXT("%u"), Quality::NumRefiningSamples / 4));
    environment.SetDefine(TEXT("NUM_EDGE_SAMPLE_CHUNKS"), *Printf(TEXT("%u"), Quality::NumEdgeSamples / 2));
    environment.CompilerFlags.AddItem(CFLAG_PreferFlowControl);
}

// two samples in a register
static void SetSampleOffsets(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FLOAT (*samples)[2], INT count, FLOAT radius)
{
    for (INT i = 0; i < count; i += 2) {
        const FLOAT offsets[4] = {samples[i][0] * radius, samples[i][1] * radius, samples[i + 1][0] * radius, samples[i + 1][1] * radius};
        SetPixelShaderValue(context, shader, parameter, offsets, i / 2);
    }
}
// 825161a8, 82516e58, 82517b08
template <class Quality>
void TBranchingShadowProjectionPixelShader<Quality>::SetParameters(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow)
{
    SceneTextures.Set(context, view, this);
    SetPixelShaderValue(context, this, ScreenToShadowMatrix, shadow.GetScreenToShadowMatrix(view));

    const UTexture2D* angles = GEngine->RandomAngleTexture;
    const FLOAT invSize[4] = {1.f / static_cast<FLOAT>(angles->SizeX), 1.f / static_cast<FLOAT>(angles->SizeY), 0.f, 0.f};
    SetPixelShaderValue(context, this, InvRandomAngleTextureSize, invSize);
    SetTextureParameter(context, this, ShadowDepthTexture, TStaticSamplerState<>::GetRHI(), GShadowDepthTexture);
    SetTextureParameter(context, this, RandomAngleTexture, TStaticSamplerState<SF_Point, AM_Wrap, AM_Wrap, AM_Wrap>::GetRHI(), angles->Resource->TextureRHI);

    const FLOAT radius = GEngine->BranchingPCFRadius * ShadowBufferTexel;
    SetSampleOffsets(context, this, EdgeSampleOffsets, Quality::EdgeSamples, Quality::NumEdgeSamples, radius);
    SetSampleOffsets(context, this, RefiningSampleOffsets, Quality::RefiningSamples, Quality::NumRefiningSamples, radius);
}

// 8251a0a8, 8251a138, 8251a1c8
template <class LightPolicy, class Quality>
TBranchingModShadowProjectionPixelShader<LightPolicy, Quality>::TBranchingModShadowProjectionPixelShader(const FCompiledShaderInitializer& initializer)
    : TBranchingShadowProjectionPixelShader<Quality>(initializer)
{
    ShadowModulateColor.Bind(initializer.ParameterMap, TEXT("ShadowModulateColor"));
    ScreenToWorld.Bind(initializer.ParameterMap, TEXT("ScreenToWorld"), 1);
    LightParameters.Bind(initializer.ParameterMap);
}
template <class LightPolicy, class Quality>
void TBranchingModShadowProjectionPixelShader<LightPolicy, Quality>::Serialize(FArchive& ar)
{
    TBranchingShadowProjectionPixelShader<Quality>::Serialize(ar);
    ar << ShadowModulateColor << ScreenToWorld;
    LightParameters.Serialize(ar);
}
// 82515e70, 82516b20, 82517820
template <class LightPolicy, class Quality>
void TBranchingModShadowProjectionPixelShader<LightPolicy, Quality>::SetParameters(FCommandContextRHI* context, const FSceneView& view,
                                                                                    const FProjectedShadowInfo& shadow)
{
    TBranchingShadowProjectionPixelShader<Quality>::SetParameters(context, view, shadow);
    SetShadowModulateColor(context, this, ShadowModulateColor, shadow);
    SetPixelShaderValue(context, this, ScreenToWorld, GetScreenToWorldMatrix(view));
    LightParameters.Set(context, this, shadow.LightSceneInfo);
}
template <class LightPolicy, class Quality>
void TBranchingModShadowProjectionPixelShader<LightPolicy, Quality>::ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment)
{
    TBranchingShadowProjectionPixelShader<Quality>::ModifyCompilationEnvironment(environment);
    LightPolicy::ModifyCompilationEnvironment(environment);
}

#define INSTANTIATE_MOD_SHADOW(Policy)                                                                                                       \
    template void TModShadowProjectionPixelShader<Policy>::SetParameters(FCommandContextRHI*, const FSceneView&, const FProjectedShadowInfo&); \
    template void TModShadowProjectionPixelShader<Policy>::ModifyCompilationEnvironment(FShaderCompilerEnvironment&);                         \
    template void TModShadowVolumePixelShader<Policy>::SetParameters(FCommandContextRHI*, const FSceneView&, const FLightSceneInfo*);         \
    template void TModShadowVolumePixelShader<Policy>::ModifyCompilationEnvironment(FShaderCompilerEnvironment&);
INSTANTIATE_MOD_SHADOW(FDirectionalLightPolicy)
INSTANTIATE_MOD_SHADOW(FPointLightPolicy)
INSTANTIATE_MOD_SHADOW(FSpotLightPolicy)

// the names the original registers, without the name of the class
#define IMPLEMENT_BRANCHING_SHADOW(Quality, Name)                                                                                   \
    template class TBranchingShadowProjectionPixelShader<Quality>;                                                                  \
    template <> IMPLEMENT_SHADER_TYPE(, TBranchingShadowProjectionPixelShader<Quality>, Name "QualityShaderName", 0)
#define IMPLEMENT_BRANCHING_MOD_SHADOW(Policy, Quality, Name)                                                                       \
    using Policy##Quality##Shader = TBranchingModShadowProjectionPixelShader<Policy, Quality>;                                      \
    template class TBranchingModShadowProjectionPixelShader<Policy, Quality>;                                                       \
    template <> IMPLEMENT_SHADER_TYPE(, Policy##Quality##Shader, Name "QualityShaderName", 0)
#define IMPLEMENT_BRANCHING_SHADOWS(Quality, Name)                                          \
    IMPLEMENT_BRANCHING_SHADOW(Quality, Name)                                               \
    IMPLEMENT_BRANCHING_MOD_SHADOW(FDirectionalLightPolicy, Quality, "DirMod" Name)         \
    IMPLEMENT_BRANCHING_MOD_SHADOW(FPointLightPolicy, Quality, "PointMod" Name)             \
    IMPLEMENT_BRANCHING_MOD_SHADOW(FSpotLightPolicy, Quality, "SpotMod" Name)
IMPLEMENT_BRANCHING_SHADOWS(FLowShadowQuality, "Low")
IMPLEMENT_BRANCHING_SHADOWS(FMediumShadowQuality, "Medium")
IMPLEMENT_BRANCHING_SHADOWS(FHighShadowQuality, "High")
