// blurs of the scene color and the bloom effect.
#include "UnScenePostProcess.h"

// 825b6448
void DownsampleSceneColor(FCommandContextRHI* context, const FViewInfo& view)
{
    const DWORD factor = GSceneRenderTargets.FilterDownsampleFactor;
    const DWORD bufferSizeX = GSceneRenderTargets.BufferSizeX, bufferSizeY = GSceneRenderTargets.BufferSizeY;
    const DWORD filterSizeX = GSceneRenderTargets.FilterBufferSizeX, filterSizeY = GSceneRenderTargets.FilterBufferSizeY;
    const DWORD downsampledSizeX = static_cast<DWORD>(static_cast<INT>(view.SizeX)) / factor;
    const DWORD downsampledSizeY = static_cast<DWORD>(static_cast<INT>(view.SizeY)) / factor;

    SetPostProcessStates(context);

    // every texel of the square with the same weight
    FVector2D offsets[MaxFilterSamples];
    FLinearColor weights[MaxFilterSamples];
    const DWORD numSamples = factor * factor;
    const FLOAT weight = 1.f / static_cast<FLOAT>(numSamples);
    for (DWORD y = 0; y < factor; y++)
        for (DWORD x = 0; x < factor; x++) {
            const DWORD i = y * factor + x;
            offsets[i] = FVector2D{static_cast<FLOAT>(x) / static_cast<FLOAT>(bufferSizeX), static_cast<FLOAT>(y) / static_cast<FLOAT>(bufferSizeY)};
            weights[i] = {weight, weight, weight, weight};
        }

    RHISetRenderTargets(context, GFilterColorSurface, FSurfaceRHIRef());
    RHIClear(context, 1, {0.f, 0.f, 0.f, 0.f}, 0, 0.f, 0, 0);
    SetFilterShaders(context, TStaticSamplerState<>::GetRHI(), GSceneColorTexture, offsets, weights, numSamples);
    DrawDenormalizedQuad(context, 1.f, 1.f, static_cast<FLOAT>(downsampledSizeX), static_cast<FLOAT>(downsampledSizeY), static_cast<FLOAT>(view.RenderTargetX),
                         static_cast<FLOAT>(view.RenderTargetY), static_cast<FLOAT>(static_cast<INT>(view.SizeX)), static_cast<FLOAT>(static_cast<INT>(view.SizeY)),
                         filterSizeX, filterSizeY, bufferSizeX, bufferSizeY);
    RHICopyToResolveTarget(GFilterColorSurface, 0, FResolveParams());
}
// draws the small picture through the filter onto itself
void FilterSmallPicture(FCommandContextRHI* context, const FRHISamplerState* sampler, DWORD sizeX, DWORD sizeY, const FVector2D* offsets, const FLinearColor* weights,
                        INT numSamples)
{
    const DWORD filterSizeX = GSceneRenderTargets.FilterBufferSizeX, filterSizeY = GSceneRenderTargets.FilterBufferSizeY;
    SetFilterShaders(context, sampler, GFilterColorTexture, offsets, weights, numSamples);
    DrawDenormalizedQuad(context, 1.f, 1.f, static_cast<FLOAT>(sizeX), static_cast<FLOAT>(sizeY), 1.f, 1.f, static_cast<FLOAT>(sizeX), static_cast<FLOAT>(sizeY), filterSizeX,
                         filterSizeY, filterSizeX, filterSizeY);
    RHICopyToResolveTarget(GFilterColorSurface, 0, FResolveParams());
}
// 825b6b48: one direction of a blur with a bell curve, two texels for each sample
static void GaussianBlurPass(FCommandContextRHI* context, DWORD sizeX, DWORD sizeY, const FVector2D& direction, FLOAT radius)
{
    constexpr FLOAT MaxRadius = 15.f, TwoPi = 6.2831855f;
    const FLOAT clampedRadius = radius < 1.e-5f ? 1.e-5f : radius < MaxRadius ? radius : MaxRadius;
    const INT integerRadius = std::min(static_cast<INT>(std::ceil(clampedRadius)), MaxFilterSamples - 1);
    const FLOAT exponentScale = -1.f / (clampedRadius * 2.f);
    const FLOAT normalization = std::sqrt(TwoPi) * std::sqrt(clampedRadius);
    const auto getWeight = [&](INT texel) { return std::exp(exponentScale * static_cast<FLOAT>(texel) * static_cast<FLOAT>(texel)) / normalization; };

    FVector2D offsets[MaxFilterSamples];
    FLinearColor weights[MaxFilterSamples];
    INT numSamples = 0;
    FLOAT weightSum = 0.f;
    for (INT texel = -integerRadius; texel <= integerRadius; texel += 2) {
        const FLOAT secondWeight = getWeight(texel + 1);
        const FLOAT weight = getWeight(texel) + secondWeight;
        // (two texels out of a tiny radius' reach weigh nothing)
        if (weight <= 0.f)
            continue;
        // between the two texels, so that the sampler mixes them
        const FLOAT offset = static_cast<FLOAT>(texel) + secondWeight / weight;
        offsets[numSamples] = FVector2D{direction.X * offset, direction.Y * offset};
        weights[numSamples] = {weight, weight, weight, weight};
        weightSum += weight;
        numSamples++;
    }
    const FLOAT scale = 1.f / weightSum;
    for (INT i = 0; i < numSamples; i++)
        weights[i] = {weights[i].R * scale, weights[i].G * scale, weights[i].B * scale, weights[i].A * scale};

    RHISetRenderTargets(context, GFilterColorSurface, FSurfaceRHIRef());
    FilterSmallPicture(context, TStaticSamplerState<SF_Bilinear>::GetRHI(), sizeX, sizeY, offsets, weights, numSamples);
}
// 825b6ff0
void GaussianBlurSmallPicture(FCommandContextRHI* context, DWORD sizeX, DWORD sizeY, FLOAT radius)
{
    // the radius belongs to a picture 1280 pixels wide
    const DWORD factor = GSceneRenderTargets.FilterDownsampleFactor;
    const FLOAT resolutionScale = static_cast<FLOAT>(factor * sizeX) * (1.f / 1280.f);
    const FLOAT smallRadius = radius / static_cast<FLOAT>(factor);
    const FLOAT scaledRadius = (smallRadius >= 16.f ? 16.f : smallRadius) * resolutionScale;
    GaussianBlurPass(context, sizeX, sizeY, FVector2D{1.f / static_cast<FLOAT>(GSceneRenderTargets.FilterBufferSizeX), 0.f}, scaledRadius);
    GaussianBlurPass(context, sizeX, sizeY, FVector2D{0.f, 1.f / static_cast<FLOAT>(GSceneRenderTargets.FilterBufferSizeY)}, scaledRadius);
}
void SetPostProcessStates(FCommandContextRHI* context)
{
    RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    RHISetBlendState(context, TStaticBlendState<>::GetRHI());
}

FPostProcessSceneProxy::FPostProcessSceneProxy(const UPostProcessEffect& effect) : DepthPriorityGroup(effect.SceneDPG), bTerminatesPostProcessChain(0) {}

namespace {
class FBloomSceneProxy final : public FPostProcessSceneProxy {
public:
    using FPostProcessSceneProxy::FPostProcessSceneProxy;
    UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) override; // 82511180
};

// a tail to both sides that falls with a power, two texels for each sample
void SetBloomKernel(FVector2D (&offsets)[MaxFilterSamples], FLinearColor (&weights)[MaxFilterSamples], UBOOL vertical, FLOAT falloffX, FLOAT falloffY)
{
    constexpr DOUBLE Attenuation = 0.15f;
    const auto power = [](FLOAT exponent) { return static_cast<FLOAT>(std::pow(Attenuation, static_cast<DOUBLE>(exponent))); };
    const FLinearColor texel = vertical ? FLinearColor{0.f, 1.f / static_cast<FLOAT>(GSceneRenderTargets.FilterBufferSizeY), 0.f, 0.f}
                                         : FLinearColor{1.f / static_cast<FLOAT>(GSceneRenderTargets.FilterBufferSizeX), 0.f, 0.f, 0.f};
    const FLOAT firstTexel = 1.f / (power(vertical ? falloffY : falloffX) + 1.f);
    constexpr INT HalfSamples = MaxFilterSamples / 2;
    FLOAT weightSum = 0.f;
    for (INT side = 0; side < 2; side++)
        for (INT i = 0; i < HalfSamples; i++) {
            const INT distance = i * 2;
            const FLOAT offset = side ? static_cast<FLOAT>(distance) + 1.f - firstTexel : firstTexel - (static_cast<FLOAT>(distance) + 1.f);
            // the original mixes both falloffs in both directions
            const FLOAT weight = power(static_cast<FLOAT>(distance) * falloffX) + power(static_cast<FLOAT>(distance + 1) * falloffY);
            const INT sample = side * HalfSamples + i;
            offsets[sample] = FVector2D{offset * texel.R, offset * texel.G};
            weights[sample] = {weight, weight, weight, 0.f};
            weightSum += weight;
        }
    const FLOAT scale = 1.f / weightSum;
    for (FLinearColor& weight : weights)
        weight = {weight.R * scale, weight.G * scale, weight.B * scale, 0.f};
}
UBOOL FBloomSceneProxy::Render(FCommandContextRHI* context, DWORD, FViewInfo& view, const FMatrix&)
{
    const DWORD factor = GSceneRenderTargets.FilterDownsampleFactor;
    const DWORD sizeX = static_cast<DWORD>(static_cast<INT>(view.SizeX)) / factor;
    const DWORD sizeY = static_cast<DWORD>(static_cast<INT>(view.SizeY)) / factor;
    const FLOAT falloffX = 1.f / static_cast<FLOAT>(sizeX) / view.ProjectionMatrix.XPlane.X * 128.f;
    const FLOAT falloffY = 1.f / static_cast<FLOAT>(sizeY) / view.ProjectionMatrix.YPlane.Y * 128.f;
    DownsampleSceneColor(context, view);

    FVector2D offsets[MaxFilterSamples];
    FLinearColor weights[MaxFilterSamples];
    for (UBOOL vertical = 0; vertical < 2; vertical++) {
        SetBloomKernel(offsets, weights, vertical, falloffX, falloffY);
        RHISetRenderTargets(context, GFilterColorSurface, FSurfaceRHIRef());
        RHIClear(context, 1, {0.f, 0.f, 0.f, 1.f}, 0, 0.f, 0, 0);
        FilterSmallPicture(context, TStaticSamplerState<SF_Bilinear, AM_Wrap, AM_Wrap, AM_Wrap>::GetRHI(), sizeX, sizeY, offsets, weights, MaxFilterSamples);
    }

    // over the scene
    RHISetRenderTargets(context, GSceneColorSurface, GSceneDepthSurface);
    static FBoundShaderStateRHIRef boundState; // 82c0d41c
    auto* const pixelShader = GetPostProcessShader<FBloomBlendPixelShader>();
    SetPostProcessShaders(context, boundState, GetPostProcessShader<FBloomBlendVertexShader>(), pixelShader);
    SetTextureParameter(context, pixelShader, pixelShader->BlurredImage, TStaticSamplerState<SF_Bilinear>::GetRHI(), GFilterColorTexture);
    SetPixelShaderValue(context, pixelShader->BloomAlpha, 0.15f);
    RHISetBlendState(context, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha>::GetRHI());
    DrawDenormalizedQuad(context, static_cast<FLOAT>(view.RenderTargetX), static_cast<FLOAT>(view.RenderTargetY), static_cast<FLOAT>(static_cast<INT>(view.SizeX)),
                         static_cast<FLOAT>(static_cast<INT>(view.SizeY)), 1.f, 1.f, static_cast<FLOAT>(sizeX), static_cast<FLOAT>(sizeY),
                         GSceneRenderTargets.BufferSizeX, GSceneRenderTargets.BufferSizeY, GSceneRenderTargets.FilterBufferSizeX, GSceneRenderTargets.FilterBufferSizeY);
    RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
    return 0;
}
} // namespace

// 825120a8
FPostProcessSceneProxy* UBloomEffect::CreateSceneProxy(const FPostProcessSettings*)
{
    return new FBloomSceneProxy(*this);
}
