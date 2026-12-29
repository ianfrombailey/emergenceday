// depth of field with bloom, alone and together with the color curves and the gamma of the display.
#include "EngineXdk.h"
#include "UnClient.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "UnScenePostProcess.h"
#include "UnWorld.h"

// 82520480: the settings of the world win over those of the effect
FDOFAndBloomSceneProxy::FDOFAndBloomSceneProxy(const UDOFAndBloomEffect& effect, const FPostProcessSettings* settings)
    : FPostProcessSceneProxy(effect), FalloffExponent(settings ? settings->DOF_FalloffExponent : effect.FalloffExponent),
      BlurKernelSize(settings ? settings->DOF_BlurKernelSize : effect.BlurKernelSize),
      MaxNearBlurAmount(settings ? settings->DOF_MaxNearBlurAmount : effect.MaxNearBlurAmount),
      MaxFarBlurAmount(settings ? settings->DOF_MaxFarBlurAmount : effect.MaxFarBlurAmount),
      ModulateBlurColor(settings ? settings->DOF_ModulateBlurColor : effect.ModulateBlurColor), FocusType(settings ? settings->DOF_FocusType : effect.FocusType),
      FocusInnerRadius(settings ? settings->DOF_FocusInnerRadius : effect.FocusInnerRadius),
      FocusDistance(settings ? settings->DOF_FocusDistance : effect.FocusDistance), FocusPosition(settings ? settings->DOF_FocusPosition : effect.FocusPosition),
      BloomScale(settings ? settings->Bloom_Scale : effect.BloomScale)
{
    if (settings && !settings->bEnableDOF)
        MaxNearBlurAmount = MaxFarBlurAmount = 0.f;
    if (settings && !settings->bEnableBloom)
        BloomScale = 0.f;
    // (cut effects: with these at nothing the blend takes the scene alone, and the small blurred picture is not drawn)
    if (!KeepsEffect("dof"))
        MaxNearBlurAmount = MaxFarBlurAmount = 0.f;
    if (!KeepsEffect("bloom"))
        BloomScale = 0.f;
}
// 825202a0
void FDOFAndBloomSceneProxy::SetFocusParameters(FCommandContextRHI* context, FShader* shader, const FDOFAndBloomShaderParameters& parameters) const
{
    const FLOAT packed[4] = {FocusDistance, 1.f / FocusInnerRadius, FalloffExponent, 0.f};
    SetPixelShaderValue(context, shader, parameters.PackedParameters, packed);
    const FLOAT clamp[4] = {MaxNearBlurAmount, MaxFarBlurAmount, 0.f, 0.f};
    SetPixelShaderValue(context, shader, parameters.MinMaxBlurClamp, clamp);
}
// the first part of 825205f8 and 82544148: the scene in the small picture, blurred
void FDOFAndBloomSceneProxy::Gather(FCommandContextRHI* context, const FViewInfo& view, DWORD smallSizeX, DWORD smallSizeY, UBOOL bEmpty) const
{
    const DWORD factor = GSceneRenderTargets.FilterDownsampleFactor;
    const DWORD bufferSizeX = GSceneRenderTargets.BufferSizeX, bufferSizeY = GSceneRenderTargets.BufferSizeY;
    SetPostProcessStates(context);
    RHISetRenderTargets(context, GFilterColorSurface, FSurfaceRHIRef());
    RHIClear(context, 1, {0.f, 0.f, 0.f, 0.f}, 0, 0.f, 0, 0);

    auto* const vertexShader = GetPostProcessShader<FDOFAndBloomGatherVertexShader>();
    // the shader takes two samples in one register, the second with its parts swapped
    const auto getOffset = [factor](DWORD texel, DWORD size) { return (static_cast<FLOAT>(texel) - static_cast<FLOAT>(factor) * 0.5f) / static_cast<FLOAT>(size); };
    const DWORD secondX = factor > 1 ? 1 : 0;
    const FLOAT offsets[4] = {getOffset(0, bufferSizeX), getOffset(0, bufferSizeY), getOffset(0, bufferSizeY), getOffset(secondX, bufferSizeX)};
    SetVertexShaderValue(context, vertexShader, vertexShader->SampleOffsets, offsets);

    auto* const pixelShader = GetPostProcessShader<FDOFAndBloomGatherPixelShader>();
    SetFocusParameters(context, pixelShader, pixelShader->DOFParameters);
    pixelShader->SceneTextures.Set(context, view, pixelShader);
    SetPixelShaderValue(context, pixelShader->BloomScale, BloomScale);
    static FBoundShaderStateRHIRef boundState; // 82c0d584
    SetPostProcessShaders(context, boundState, vertexShader, pixelShader);
    // (a frame that blurs nothing: the picture is cleared and nothing is drawn into it. the draw of no size is there because a
    // clear waits for the scene's first draw, and the picture does not last from one frame to the next)
    const FLOAT drawnX = bEmpty ? 0.f : static_cast<FLOAT>(smallSizeX), drawnY = bEmpty ? 0.f : static_cast<FLOAT>(smallSizeY);
    DrawDenormalizedQuad(context, 1.f, 1.f, drawnX, drawnY, static_cast<FLOAT>(view.RenderTargetX),
                         static_cast<FLOAT>(view.RenderTargetY), static_cast<FLOAT>(static_cast<INT>(view.SizeX)), static_cast<FLOAT>(static_cast<INT>(view.SizeY)),
                         GSceneRenderTargets.FilterBufferSizeX, GSceneRenderTargets.FilterBufferSizeY, bufferSizeX, bufferSizeY);
    RHICopyToResolveTarget(GFilterColorSurface, 0, FResolveParams());
    if (!bEmpty)
        GaussianBlurSmallPicture(context, smallSizeX, smallSizeY, BlurKernelSize);
}
// from the corners of the rectangle to the texels of the scene, for a rectangle at the same place in both
static void SetSceneCoordinates(FCommandContextRHI* context, FDOFAndBloomBlendVertexShader* shader)
{
    const FLOAT values[4] = {0.5f, -0.5f, 0.5f / static_cast<FLOAT>(GSceneRenderTargets.BufferSizeY) + 0.5f, 0.5f / static_cast<FLOAT>(GSceneRenderTargets.BufferSizeX) + 0.5f};
    SetVertexShaderValue(context, shader, shader->SceneCoordinateScaleBias, values);
}
// the scene at its place in the targets with all of the small picture over it
static void DrawBlend(FCommandContextRHI* context, const FViewInfo& view, DWORD smallSizeX, DWORD smallSizeY)
{
    DrawDenormalizedQuad(context, static_cast<FLOAT>(view.RenderTargetX), static_cast<FLOAT>(view.RenderTargetY), static_cast<FLOAT>(static_cast<INT>(view.SizeX)),
                         static_cast<FLOAT>(static_cast<INT>(view.SizeY)), 1.f, 1.f, static_cast<FLOAT>(smallSizeX), static_cast<FLOAT>(smallSizeY),
                         GSceneRenderTargets.BufferSizeX, GSceneRenderTargets.BufferSizeY, GSceneRenderTargets.FilterBufferSizeX, GSceneRenderTargets.FilterBufferSizeY);
}
static DWORD GetSmallSize(FLOAT size) { return static_cast<DWORD>(static_cast<INT>(size)) / GSceneRenderTargets.FilterDownsampleFactor; }

UBOOL FDOFAndBloomSceneProxy::Render(FCommandContextRHI* context, DWORD, FViewInfo& view, const FMatrix&)
{
    const DWORD smallSizeX = GetSmallSize(view.SizeX), smallSizeY = GetSmallSize(view.SizeY);
    Gather(context, view, smallSizeX, smallSizeY);

    RHISetRenderTargets(context, GSceneColorSurface, GSceneDepthSurface);
    auto* const vertexShader = GetPostProcessShader<FDOFAndBloomBlendVertexShader>();
    SetSceneCoordinates(context, vertexShader);
    auto* const pixelShader = GetPostProcessShader<FDOFAndBloomBlendPixelShader>();
    SetFocusParameters(context, pixelShader, pixelShader->DOFParameters);
    pixelShader->SceneTextures.Set(context, view, pixelShader);
    SetTextureParameter(context, pixelShader, pixelShader->BlurredImage, TStaticSamplerState<SF_Bilinear>::GetRHI(), GFilterColorTexture);
    static FBoundShaderStateRHIRef boundState; // 82c0d58c
    SetPostProcessShaders(context, boundState, vertexShader, pixelShader);
    DrawBlend(context, view, smallSizeX, smallSizeY);
    RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
    return 1;
}

namespace {
class FUberPostProcessSceneProxy final : public FDOFAndBloomSceneProxy {
public:
    // 82543fe8
    FUberPostProcessSceneProxy(const UUberPostProcessEffect& effect, const FPostProcessSettings* settings)
        : FDOFAndBloomSceneProxy(effect, settings), SceneShadows(settings ? settings->Scene_Shadows : effect.SceneShadows),
          SceneHighLights(settings ? settings->Scene_HighLights : effect.SceneHighLights), SceneMidTones(settings ? settings->Scene_MidTones : effect.SceneMidTones),
          SceneDesaturation(settings ? settings->Scene_Desaturation : effect.SceneDesaturation)
    {
        if (settings && !settings->bEnableSceneEffect) {
            SceneShadows = FVector{0.f, 0.f, 0.f};
            SceneHighLights = SceneMidTones = FVector{1.f, 1.f, 1.f};
            SceneDesaturation = 0.f;
        }
    }
    UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) override; // 82544148

private:
    void SetColorCurves(FCommandContextRHI* context, FUberPostProcessBlendPixelShader* shader) const; // 82543a38

    FVector SceneShadows;    // 0x38
    FVector SceneHighLights; // 0x44
    FVector SceneMidTones;   // 0x50
    FLOAT SceneDesaturation; // 0x5c
};
void FUberPostProcessSceneProxy::SetColorCurves(FCommandContextRHI* context, FUberPostProcessBlendPixelShader* shader) const
{
    const FLOAT highLights[4] = {1.f / SceneHighLights.X, 1.f / SceneHighLights.Y, 1.f / SceneHighLights.Z, 0.f};
    SetPixelShaderValue(context, shader, shader->SceneInverseHighLights, highLights);
    const FLOAT shadows[4] = {SceneShadows.X, SceneShadows.Y, SceneShadows.Z, 1.f - SceneDesaturation};
    SetPixelShaderValue(context, shader, shader->SceneShadowsAndDesaturation, shadows);
    const FLOAT midTones[4] = {SceneMidTones.X, SceneMidTones.Y, SceneMidTones.Z, 1.f};
    SetPixelShaderValue(context, shader, shader->SceneMidTones, midTones);
    const FLOAT luminance[4] = {SceneDesaturation * 0.3f, SceneDesaturation * 0.59f, SceneDesaturation * 0.11f, 0.f};
    SetPixelShaderValue(context, shader, shader->SceneScaledLuminanceWeights, luminance);
}
// 82543bf8: the overlay is laid over the picture before the gamma
void SetGammaParameters(FCommandContextRHI* context, FUberPostProcessBlendPixelShader* shader, const FLinearColor& colorScale, const FLinearColor& overlay, FLOAT gamma)
{
    const FLOAT opacity = 1.f - overlay.A;
    const FLOAT scale[4] = {colorScale.R * opacity, colorScale.G * opacity, colorScale.B * opacity, 1.f / gamma};
    SetPixelShaderValue(context, shader, shader->GammaColorScaleAndInverse, scale);
    // port: a screen faded to black scales by 0, and the division then gives no number (the console's gpu clamps it to 0)
    const auto over = [&](FLOAT colour, FLOAT by) { return by != 0.f ? colour / by * overlay.A : 0.f; };
    const FLOAT overlayColor[4] = {over(overlay.R, scale[0]), over(overlay.G, scale[1]), over(overlay.B, scale[2]), 0.f};
    SetPixelShaderValue(context, shader, shader->GammaOverlayColor, overlayColor);
}
// x to the power as a sum of its fourth root, its square root and itself: the least squares over 0 to 1
static void FitGamma(FLOAT power, FLOAT (&out)[3])
{
    DOUBLE sums[3][4] = {};
    for (INT i = 0; i <= 400; i++) {
        const DOUBLE x = i / 400., root = std::sqrt(x), basis[3] = {std::sqrt(root), root, x}, wanted = std::pow(x, static_cast<DOUBLE>(power));
        for (INT r = 0; r < 3; r++) {
            for (INT col = 0; col < 3; col++)
                sums[r][col] += basis[r] * basis[col];
            sums[r][3] += basis[r] * wanted;
        }
    }
    for (INT i = 0; i < 3; i++)
        for (INT r = 0; r < 3; r++)
            if (r != i) {
                const DOUBLE by = sums[r][i] / sums[i][i];
                for (INT col = i; col < 4; col++)
                    sums[r][col] -= by * sums[i][col];
            }
    for (INT i = 0; i < 3; i++)
        out[i] = static_cast<FLOAT>(sums[i][3] / sums[i][i]);
}
UBOOL FUberPostProcessSceneProxy::Render(FCommandContextRHI* context, DWORD, FViewInfo& view, const FMatrix&)
{
    const DWORD smallSizeX = GetSmallSize(view.SizeX), smallSizeY = GetSmallSize(view.SizeY);
    // (the one scene frame blurs nothing: its picture is through the curve already and has nothing past white)
    const UBOOL bOneScene = IsOneSceneFrame();
    const UBOOL bNothingBlurred = bOneScene || (MaxNearBlurAmount <= 0.f && MaxFarBlurAmount <= 0.f && BloomScale <= 0.f && DrawsInFewScenes());
    if (bNothingBlurred)
        Gather(context, view, smallSizeX, smallSizeY, 1);
    else if (GathersThisFrame())
        Gather(context, view, smallSizeX, smallSizeY);

    const FRenderTarget& target = *view.Family->RenderTarget;
    if (bTerminatesPostProcessChain) {
        // port: one view over the whole target paints all of it
        if (view.Family->Views.Num() == 1 && !(view.X > 0.f) && !(view.Y > 0.f) && !(view.SizeX < static_cast<FLOAT>(target.GetSizeX())) &&
            !(view.SizeY < static_cast<FLOAT>(target.GetSizeY())))
            DeviceForget(target.RenderTargetSurfaceRHI.Surface);
#if defined(__vita__)
        else {
            // (its old picture is copied back then: which number says that the view leaves some of it)
            static DWORD told;
            if (told++ % 3600 == 0)
                std::fprintf(stderr, "final pass: %d views, this one %g %g, %g by %g, in a target of %u by %u: what it held is kept\n", static_cast<int>(view.Family->Views.Num()),
                             static_cast<double>(view.X), static_cast<double>(view.Y), static_cast<double>(view.SizeX), static_cast<double>(view.SizeY),
                             static_cast<unsigned>(target.GetSizeX()), static_cast<unsigned>(target.GetSizeY()));
        }
#endif
        RHISetRenderTargets(context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
    }
    else if (DrawsInFewScenes())
        // (nothing here tests the depth, and a scene with it loads it)
        RHISetRenderTargets(context, GLightAttenuationSurface, FSurfaceRHIRef());
    else
        RHISetRenderTargets(context, GLightAttenuationSurface, GSceneDepthSurface);
    view.bGammaCorrected = 1;
    const auto fillValues = [&](FLOAT (*values)[4]) {
        const FLOAT opacity = 1.f - view.OverlayColor.A, gamma = GEngine->Client->DisplayGamma;
        const FLOAT scale[3] = {view.ColorScale.R * opacity, view.ColorScale.G * opacity, view.ColorScale.B * opacity};
        // (a screen faded to black scales by 0: the disc's division gives no number there, which its gpu clamps to 0)
        const auto over = [&](FLOAT colour, FLOAT by) { return by != 0.f ? colour / by * view.OverlayColor.A : 0.f; };
        const FLOAT filled[6][4] = {
            {SceneShadows.X, SceneShadows.Y, SceneShadows.Z, 1.f - SceneDesaturation},
            {1.f / SceneHighLights.X, 1.f / SceneHighLights.Y, 1.f / SceneHighLights.Z, 0.f},
            {SceneMidTones.X, SceneMidTones.Y, SceneMidTones.Z, 1.f},
            {SceneDesaturation * 0.3f, SceneDesaturation * 0.59f, SceneDesaturation * 0.11f, 0.f},
            {scale[0], scale[1], scale[2], 1.f / gamma},
            {over(view.OverlayColor.R, scale[0]), over(view.OverlayColor.G, scale[1]), over(view.OverlayColor.B, scale[2]), 0.f}};
        std::memcpy(values, filled, sizeof(filled));
    };
    // the one scene frame: the scene's pixel shaders did this pass's work with the numbers of the frame before. this frame's
    // are kept for the next, and the scene's picture goes into the target as it is (the device swaps their storage when it can)
    if (bOneScene) {
        FLOAT values[6][4];
        fillValues(values);
        KeepSceneCurve(values);
        DeviceCopyToTarget(GSceneColorSurface.Surface);
        return 1;
    }

    auto* const vertexShader = GetPostProcessShader<FDOFAndBloomBlendVertexShader>();
    auto* const pixelShader = GetPostProcessShader<FUberPostProcessBlendPixelShader>();
    // port (vita): with nothing blurred the disc's shader still reads the depth and the small picture and works out the focus for
    // every pixel of the screen. the port's own does what is left of it, with the same numbers: the scene's colour, the curves,
    // the desaturation, the overlay and the gamma. EDAY_FINAL_AS_DISC=1: the disc's
    FRHIPixelShader* own = nullptr;
    INT form = 0;
    if (bNothingBlurred) {
        static const UBOOL bAsDisc = std::getenv("EDAY_FINAL_AS_DISC") != nullptr;
        static const char* const text =
            "#define c pixelConstants\n"
            "uniform float4 c[7];\n"
            "uniform float4 tv0;\n"
            "uniform sampler2D t0 : TEXUNIT0;\n"
            "void main(\n"
            "    float4 v1 : TEXCOORD1,\n"
            "    float4 out outColor : COLOR)\n"
            "{\n"
            "    float3 scene = tex2D(t0, min(v1.xy * tv0.xy, tv0.zw)).xyz;\n"
            "    float3 curved = pow(max(saturate(scene - c[0].xyz) * c[1].xyz, float3(1.0e-30, 1.0e-30, 1.0e-30)), c[2].xyz);\n"
            "    float3 mixed = curved * c[0].w + c[5].xyz + dot(curved, c[3].xyz);\n"
            "    outColor = float4(pow(max(saturate(mixed * c[4].xyz), float3(1.0e-30, 1.0e-30, 1.0e-30)), c[4].www), 0.0);\n"
            "}\n";
        // the powers cost most of this pass. two of its settings leave one of them out: no desaturation and no overlay make them
        // one, middle tones of 1 are no power at all. the gamma's own is two square roots and a sum fitted to it, less than one
        // step of 255 off. EDAY_FINAL_POWERS=1: both powers for every pixel
        static const UBOOL bPowers = std::getenv("EDAY_FINAL_POWERS") != nullptr;
#define FINAL_HEAD                                                                    \
    "#define c pixelConstants\n"                                                      \
    "uniform float4 c[7];\n"                                                          \
    "uniform float4 tv0;\n"                                                           \
    "uniform sampler2D t0 : TEXUNIT0;\n"                                              \
    "void main(\n"                                                                    \
    "    float4 v1 : TEXCOORD1,\n"                                                    \
    "    float4 out outColor : COLOR)\n"                                              \
    "{\n"                                                                             \
    "    float3 scene = tex2D(t0, min(v1.xy * tv0.xy, tv0.zw)).xyz;\n"                \
    "    float3 lit = saturate(scene - c[0].xyz) * c[1].xyz;\n"
#define FINAL_TAIL                                                                    \
    "    float3 mixed = curved * c[0].w + c[5].xyz + dot(curved, c[3].xyz);\n"        \
    "    float3 root = sqrt(saturate(mixed * c[4].xyz));\n"                           \
    "    outColor = float4(sqrt(root) * c[6].x + root * (c[6].y + root * c[6].z), 0.0);\n" \
    "}\n"
        static const char* const onePower = FINAL_HEAD
            "    outColor = float4(pow(max(lit, float3(1.0e-30, 1.0e-30, 1.0e-30)), c[2].xyz) * c[4].xyz, 0.0);\n"
            "}\n";
        static const char* const noMiddle = FINAL_HEAD "    float3 curved = lit;\n" FINAL_TAIL;
        static const char* const allOfIt = FINAL_HEAD "    float3 curved = pow(max(lit, float3(1.0e-30, 1.0e-30, 1.0e-30)), c[2].xyz);\n" FINAL_TAIL;
#undef FINAL_HEAD
#undef FINAL_TAIL
        if (!bAsDisc && !bPowers) {
            const FLinearColor& overlay = view.OverlayColor;
            const bool noOverlay = !(overlay.A * (overlay.R + overlay.G + overlay.B) > 0.f);
            form = SceneDesaturation == 0.f && noOverlay ? 1 : SceneMidTones.X == 1.f && SceneMidTones.Y == 1.f && SceneMidTones.Z == 1.f ? 2 : 3;
            own = Xdk::GetOwnPixelShader(form == 1 ? onePower : form == 2 ? noMiddle : allOfIt, 7, 1, 2);
            static INT told = 0;
            if (own && told != form) {
                told = form;
                std::fprintf(stderr, "final pass: form %d, middle tones %g %g %g, desaturation %g\n", static_cast<int>(form), static_cast<double>(SceneMidTones.X),
                             static_cast<double>(SceneMidTones.Y), static_cast<double>(SceneMidTones.Z), static_cast<double>(SceneDesaturation));
            }
        }
        if (!bAsDisc && !own) {
            form = 0;
            own = Xdk::GetOwnPixelShader(text, 7, 1, 2);
        }
    }
    if (own) {
        FLOAT values[7][4] = {};
        fillValues(values);
#if defined(__vita__)
        // (a picture that goes dark or bright: what this pass was told, when it changes by a tenth)
        static FLOAT last[5];
        static DWORD changes;
        const FLOAT now[5] = {view.ColorScale.R, view.OverlayColor.A, SceneHighLights.X, SceneShadows.X, SceneMidTones.X};
        bool isOther = false;
        for (INT i = 0; i < 5; i++)
            isOther |= std::fabs(now[i] - last[i]) >= 0.1f;
        if (isOther) {
            std::memcpy(last, now, sizeof(now));
            if (++changes <= 400)
                std::fprintf(stderr, "final pass: change %u, form %d, scale %.2f, overlay %.2f, high lights %.2f, shadows %.3f, middle tones %.2f\n", static_cast<unsigned>(changes), static_cast<int>(form),
                             static_cast<double>(now[0]), static_cast<double>(now[1]), static_cast<double>(now[2]), static_cast<double>(now[3]), static_cast<double>(now[4]));
        }
#endif
        if (form == 1) {
            // (what is scaled by the light's colour before the power is scaled by its power after it)
            for (INT i = 0; i < 3; i++) {
                values[2][i] *= values[4][3];
                values[4][i] = std::pow(std::max(values[4][i], 0.f), values[4][3]);
            }
        } else {
            static FLOAT fittedTo = 0.f, fitted[3];
            if (fittedTo != values[4][3]) {
                fittedTo = values[4][3];
                FitGamma(fittedTo, fitted);
            }
            std::memcpy(values[6], fitted, sizeof(fitted));
        }
        static FBoundShaderStateRHIRef ownStates[4];
        FBoundShaderStateRHIRef& ownState = ownStates[form];
        if (!ownState) {
            const DWORD strides[MaxVertexElementCount] = {FilterVertexStride};
            ownState = RHICreateBoundShaderState(GetFilterVertexDeclaration(), strides, vertexShader->GetVertexShader(), own);
        }
        RHISetBoundShaderState(context, ownState);
        FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, 0, values[0], 7);
        RHISetSamplerState(context, own, 0, TStaticSamplerState<>::GetRHI(), GSceneColorTexture);
    } else {
        SetFocusParameters(context, pixelShader, pixelShader->DOFParameters);
        SetColorCurves(context, pixelShader);
        SetGammaParameters(context, pixelShader, view.ColorScale, view.OverlayColor, GEngine->Client->DisplayGamma);
        pixelShader->SceneTextures.Set(context, view, pixelShader);
        SetTextureParameter(context, pixelShader, pixelShader->BlurredImage, TStaticSamplerState<SF_Bilinear>::GetRHI(), GFilterColorTexture);
        static FBoundShaderStateRHIRef boundState; // 82c0d820
        SetPostProcessShaders(context, boundState, vertexShader, pixelShader);
    }

    if (bTerminatesPostProcessChain) {
        // the view has another place in the target than in the picture of the scene
        const FLOAT targetSizeX = static_cast<FLOAT>(target.GetSizeX()), targetSizeY = static_cast<FLOAT>(target.GetSizeY());
        const FLOAT bufferSizeX = static_cast<FLOAT>(GSceneRenderTargets.BufferSizeX), bufferSizeY = static_cast<FLOAT>(GSceneRenderTargets.BufferSizeY);
        const FLOAT scaleX = targetSizeX / bufferSizeX * 0.5f, scaleY = targetSizeY / bufferSizeY;
        const FLOAT scaleBias[4] = {scaleX, scaleY * -0.5f,
                                    scaleY * 0.5f + 0.5f / bufferSizeY - (view.Y - static_cast<FLOAT>(view.RenderTargetY)) / bufferSizeY,
                                    0.5f / bufferSizeX + scaleX - (view.X - static_cast<FLOAT>(view.RenderTargetX)) / bufferSizeX};
        SetVertexShaderValue(context, vertexShader, vertexShader->SceneCoordinateScaleBias, scaleBias);
        DrawDenormalizedQuad(context, view.X, view.Y, view.SizeX, view.SizeY, 1.f, 1.f, static_cast<FLOAT>(smallSizeX), static_cast<FLOAT>(smallSizeY),
                             target.GetSizeX(), target.GetSizeY(), GSceneRenderTargets.FilterBufferSizeX, GSceneRenderTargets.FilterBufferSizeY);
        return 1;
    }
    SetSceneCoordinates(context, vertexShader);
    DrawBlend(context, view, smallSizeX, smallSizeY);
    FResolveParams rectangle;
    rectangle.X1 = view.RenderTargetX;
    rectangle.Y1 = view.RenderTargetY;
    rectangle.X2 = view.RenderTargetX + static_cast<INT>(view.SizeX);
    rectangle.Y2 = view.RenderTargetY + static_cast<INT>(view.SizeY);
    RHICopyToResolveTarget(GLightAttenuationSurface, 1, rectangle);
    return 1;
}
} // namespace

// 82521040
FPostProcessSceneProxy* UDOFAndBloomEffect::CreateSceneProxy(const FPostProcessSettings* settings)
{
    if (settings && !settings->bEnableDOF && !settings->bEnableBloom)
        return nullptr;
    return new FDOFAndBloomSceneProxy(*this, settings);
}
// 82544e78
FPostProcessSceneProxy* UUberPostProcessEffect::CreateSceneProxy(const FPostProcessSettings* settings)
{
    return new FUberPostProcessSceneProxy(*this, settings);
}

// 82543980: it ends the scene, so it cannot come earlier
void UUberPostProcessEffect::PostEditChange(UProperty* property)
{
    SceneDPG = SDPG_PostProcess;
    Super::PostEditChange(property);
}
