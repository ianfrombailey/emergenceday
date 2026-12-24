// depth of field alone: the scene goes over to a small picture of it with the distance to the focus.
#include "UnParticle.h"
#include "UnScenePostProcess.h"

namespace {
class FDOFSceneProxy final : public FPostProcessSceneProxy {
public:
    // 82521ed0
    FDOFSceneProxy(const UDOFEffect& effect, const FPostProcessSettings* settings)
        : FPostProcessSceneProxy(effect), FalloffExponent(settings ? settings->DOF_FalloffExponent : effect.FalloffExponent),
          BlurKernelSize(settings ? settings->DOF_BlurKernelSize : effect.BlurKernelSize),
          MaxNearBlurAmount(settings ? settings->DOF_MaxNearBlurAmount : effect.MaxNearBlurAmount),
          MaxFarBlurAmount(settings ? settings->DOF_MaxFarBlurAmount : effect.MaxFarBlurAmount),
          ModulateBlurColor(settings ? settings->DOF_ModulateBlurColor : effect.ModulateBlurColor), FocusType(settings ? settings->DOF_FocusType : effect.FocusType),
          FocusInnerRadius(settings ? settings->DOF_FocusInnerRadius : effect.FocusInnerRadius),
          FocusDistance(settings ? settings->DOF_FocusDistance : effect.FocusDistance), FocusPosition(settings ? settings->DOF_FocusPosition : effect.FocusPosition)
    {
    }
    UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) override; // 82521ff8

private:
    void GetFocus(const FViewInfo& view, FLOAT& distance, FLOAT& radius) const;
    void SetParameters(FCommandContextRHI* context, FDepthOfFieldPixelShader* shader, const FViewInfo& view) const; // 82521968

    FLOAT FalloffExponent;    // 0x08
    FLOAT BlurKernelSize;     // 0x0c
    FLOAT MaxNearBlurAmount;  // 0x10
    FLOAT MaxFarBlurAmount;   // 0x14
    FColor ModulateBlurColor; // 0x18
    BYTE FocusType;           // 0x1c
    FLOAT FocusInnerRadius;   // 0x20
    FLOAT FocusDistance;      // 0x24
    FVector FocusPosition;    // 0x28
};

// the focus lies on the line through the middle of the picture
void FDOFSceneProxy::GetFocus(const FViewInfo& view, FLOAT& distance, FLOAT& radius) const
{
    FVector direction{view.ViewMatrix.XPlane.Z, view.ViewMatrix.YPlane.Z, view.ViewMatrix.ZPlane.Z};
    NormalizeInPlace(direction);
    const FVector& origin = view.ViewOrigin;
    const auto alongView = [&direction](const FVector& start, FLOAT length) {
        return FVector{start.X + direction.X * length, start.Y + direction.Y * length, start.Z + direction.Z * length};
    };
    FVector point{0.f, 0.f, 0.f};
    if (FocusType == FOCUS_Distance)
        point = alongView(origin, FocusDistance);
    else if (FocusType == FOCUS_Position)
        point = alongView(origin, (FocusPosition.X - origin.X) * direction.X + (FocusPosition.Y - origin.Y) * direction.Y + (FocusPosition.Z - origin.Z) * direction.Z);

    const FLOAT focus = view.WorldToScreen(point).W;
    distance = -focus >= 0.f ? 0.f : focus;
    const FLOAT edge = view.WorldToScreen(alongView(point, FocusInnerRadius)).W;
    const FLOAT difference = std::fabs(distance - (distance - edge >= 0.f ? distance : edge));
    radius = 1.e-4f - difference >= 0.f ? 1.e-4f : difference;
}
void FDOFSceneProxy::SetParameters(FCommandContextRHI* context, FDepthOfFieldPixelShader* shader, const FViewInfo& view) const
{
    FLOAT focusDistance, focusRadius;
    GetFocus(view, focusDistance, focusRadius);
    SetTextureParameter(context, shader, shader->SceneBlurTexture, TStaticSamplerState<SF_Bilinear>::GetRHI(), GFilterColorTexture);
    SetTextureParameter(context, shader, shader->SceneColorTexture, TStaticSamplerState<>::GetRHI(), GSceneColorTexture);
    SetTextureParameter(context, shader, shader->SceneDepthTexture, TStaticSamplerState<>::GetRHI(), GSceneDepthTexture);
    SetPixelShaderValue(context, shader, shader->MinZ_MaxZRatio, view.InvDeviceZToWorldZ);
    const FLOAT texelSize[4] = {1.f / static_cast<FLOAT>(GSceneRenderTargets.FilterBufferSizeX), 1.f / static_cast<FLOAT>(GSceneRenderTargets.FilterBufferSizeY), 0.f, 0.f};
    SetPixelShaderValue(context, shader, shader->BlurTexelSize, texelSize);
    SetPixelShaderValue(context, shader->FocusDistance, focusDistance);
    SetPixelShaderValue(context, shader->FocusRadius, focusRadius);
    SetPixelShaderValue(context, shader->FalloffExponent, FalloffExponent);
    SetPixelShaderValue(context, shader->BlurKernelSize, BlurKernelSize);
    const FLOAT clamp[4] = {MaxNearBlurAmount, MaxFarBlurAmount, 0.f, 0.f};
    SetPixelShaderValue(context, shader, shader->MinMaxBlurClamp, clamp);
    const FLinearColor modulate = MakeLinearColor(ModulateBlurColor);
    SetPixelShaderValue(context, shader, shader->ModulateBlurColor, &modulate.R);
}
// 82521560
void SetVertexParameters(FCommandContextRHI* context, FDepthOfFieldVertexShader* shader, const FViewInfo& view)
{
    const FLOAT bufferSizeX = static_cast<FLOAT>(GSceneRenderTargets.BufferSizeX), bufferSizeY = static_cast<FLOAT>(GSceneRenderTargets.BufferSizeY);
    const FLOAT scaleBias[4] = {view.SizeX / bufferSizeX * 0.5f, view.SizeY / bufferSizeY * -0.5f,
                                ((view.SizeY + 1.f) * 0.5f + static_cast<FLOAT>(view.RenderTargetY)) / bufferSizeY,
                                ((view.SizeX + 1.f) * 0.5f + static_cast<FLOAT>(view.RenderTargetX)) / bufferSizeX};
    SetVertexShaderValue(context, shader, shader->ScreenPositionScaleBias, scaleBias);
}
UBOOL FDOFSceneProxy::Render(FCommandContextRHI* context, DWORD, FViewInfo& view, const FMatrix&)
{
    DownsampleSceneColor(context, view);
    RHISetRenderTargets(context, GSceneColorSurface, GSceneDepthSurface);

    auto* const vertexShader = GetPostProcessShader<FDepthOfFieldVertexShader>();
    auto* const pixelShader = GetPostProcessShader<FDepthOfFieldPixelShader>();
    static FBoundShaderStateRHIRef boundState; // 82c0d644
    SetPostProcessShaders(context, boundState, vertexShader, pixelShader);
    SetVertexParameters(context, vertexShader, view);
    SetParameters(context, pixelShader, view);
    SetPostProcessStates(context);

    // the original takes the size of the view for the far corner, wherever the view starts
    const DWORD sizeX = static_cast<DWORD>(static_cast<INT>(view.SizeX)), sizeY = static_cast<DWORD>(static_cast<INT>(view.SizeY));
    RHISetViewport(view.RenderTargetX, view.RenderTargetY, sizeX, sizeY);
    const FLOAT factor = static_cast<FLOAT>(GSceneRenderTargets.FilterDownsampleFactor);
    DrawDenormalizedQuad(context, 0.f, 0.f, static_cast<FLOAT>(sizeX), static_cast<FLOAT>(sizeY), 1.f, 1.f, static_cast<FLOAT>(sizeX) / factor,
                         static_cast<FLOAT>(sizeY) / factor, sizeX, sizeY, GSceneRenderTargets.FilterBufferSizeX, GSceneRenderTargets.FilterBufferSizeY);
    RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams());
    return 1;
}
} // namespace

// 825226c8
FPostProcessSceneProxy* UDOFEffect::CreateSceneProxy(const FPostProcessSettings* settings)
{
    if (settings && !settings->bEnableDOF)
        return nullptr;
    return new FDOFSceneProxy(*this, settings);
}

// 82522668: a value that is no number becomes 1
void UDOFEffect::PostEditChange(UProperty* property)
{
    const auto toUnit = [](FLOAT value) { return value < 0.f ? 0.f : value < 1.f ? value : 1.f; };
    MaxNearBlurAmount = toUnit(MaxNearBlurAmount);
    MaxFarBlurAmount = toUnit(MaxFarBlurAmount);
    Super::PostEditChange(property);
}
