// blurs the scene along the velocities of the pixels.
#include "UnScenePostProcess.h"

namespace {
class FMotionBlurSceneProxy final : public FPostProcessSceneProxy {
public:
    FMotionBlurSceneProxy(const UMotionBlurEffect& effect, const FPostProcessSettings* settings)
        : FPostProcessSceneProxy(effect), MaxVelocity(settings ? settings->MotionBlur_MaxVelocity : effect.MaxVelocity),
          Amount(settings ? settings->MotionBlur_Amount : effect.MotionBlurAmount),
          RotationThreshold(settings ? settings->MotionBlur_CameraRotationThreshold : effect.CameraRotationThreshold),
          TranslationThreshold(settings ? settings->MotionBlur_CameraTranslationThreshold : effect.CameraTranslationThreshold)
    {
    }
    UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) override; // 825307d0
    // 82530e58
    UBOOL RequiresVelocities(FMotionBlurParameters& parameters) const override
    {
        parameters = {Amount, MaxVelocity, RotationThreshold, TranslationThreshold};
        return 1;
    }

private:
    void SetParameters(FCommandContextRHI* context, FMotionBlurPixelShader* shader, const FViewInfo& view) const; // 825302d0

    FLOAT MaxVelocity;          // 0x08
    FLOAT Amount;               // 0x0c
    FLOAT RotationThreshold;    // 0x10
    FLOAT TranslationThreshold; // 0x14
};

void FMotionBlurSceneProxy::SetParameters(FCommandContextRHI* context, FMotionBlurPixelShader* shader, const FViewInfo& view) const
{
    shader->SceneTextures.Set(context, view, shader, view.bGammaCorrected, view.bGammaCorrected);
    SetTextureParameter(context, shader, shader->VelocityBuffer, TStaticSamplerState<>::GetRHI(), GVelocityTexture);

    // the longest blur is a part of the width of the picture
    const FLOAT maxVelocityX = MaxVelocity * 0.0125f;
    const FLOAT maxVelocityY = view.SizeY / view.SizeX * MaxVelocity * 0.0125f;
    const FLOAT amount = view.State->MotionBlurTimeScale * Amount;
    const FLOAT staticVelocity[4] = {amount * 0.5f, amount * -0.5f, maxVelocityX, maxVelocityY};
    SetPixelShaderValue(context, shader, shader->StaticVelocityParameters, staticVelocity);
    const FLOAT dynamicVelocity[4] = {maxVelocityX * 2.f, maxVelocityY * -2.f, -maxVelocityX, maxVelocityY};
    SetPixelShaderValue(context, shader, shader->DynamicVelocityParameters, dynamicVelocity);
    const FLOAT colorBias = view.bGammaCorrected ? 1.f : static_cast<FLOAT>(std::pow(2.0, static_cast<DOUBLE>(GCurrentColorExpBias)));
    SetPixelShaderValue(context, shader->SceneColorBiasFactor, colorBias);
    SetPixelShaderValue(context, shader, shader->PrevViewProjMatrix, view.PrevViewProjectionMatrix);
    SetPixelShaderValue(context, shader, shader->ScreenToWorld, GetScreenToWorldMatrix(view));
}

// in a split screen the blur of the upper view must not read the lower one: a black border goes between them
void ClearBorderBelowView(FCommandContextRHI* context, const FViewInfo& view)
{
    const TArray<FSceneView*>& views = view.Family->Views;
    if (views.Num() <= 1 || view.RenderTargetY != views(0)->RenderTargetY)
        return;
    const INT bottom = view.RenderTargetY + static_cast<INT>(view.SizeY);
    if (bottom > views(1)->RenderTargetY)
        return;
    constexpr INT BorderSize = 10;
    // the original compares with the width of the buffer
    const INT end = std::min(bottom + BorderSize, static_cast<INT>(GSceneRenderTargets.BufferSizeX));
    FResolveParams rectangle;
    rectangle.X1 = view.RenderTargetX;
    rectangle.Y1 = bottom;
    rectangle.X2 = view.RenderTargetX + static_cast<INT>(view.SizeX);
    rectangle.Y2 = end;
    RHISetViewport(rectangle.X1, rectangle.Y1, rectangle.X2, rectangle.Y2);
    RHIClear(context, 1, {0.f, 0.f, 0.f, 1.f}, 0, 0.f, 0, 0);
    RHICopyToResolveTarget(GLightAttenuationSurface, 1, rectangle);
}

UBOOL FMotionBlurSceneProxy::Render(FCommandContextRHI* context, DWORD, FViewInfo& view, const FMatrix&)
{
    if (!view.State || !view.bNeedsVelocities || !KeepsEffect("motionblur"))
        return 0;
    const DWORD bufferSizeX = GSceneRenderTargets.BufferSizeX, bufferSizeY = GSceneRenderTargets.BufferSizeY;
    DWORD targetSizeX = bufferSizeX, targetSizeY = bufferSizeY;
    SetPostProcessStates(context);
    if (!view.bGammaCorrected)
        RHISetRenderTargets(context, GSceneColorSurface, GSceneDepthSurface);
    else if (!bTerminatesPostProcessChain)
        RHISetRenderTargets(context, GLightAttenuationSurface, GSceneDepthSurface);
    else {
        ClearBorderBelowView(context, view);
        const FRenderTarget& target = *view.Family->RenderTarget;
        RHISetRenderTargets(context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
        targetSizeX = target.GetSizeX();
        targetSizeY = target.GetSizeY();
    }

    auto* const vertexShader = GetPostProcessShader<FMotionBlurVertexShader>();
    auto* const pixelShader = GetPostProcessShader<FMotionBlurPixelShader>();
    static FBoundShaderStateRHIRef boundState; // 82c12a78
    SetPostProcessShaders(context, boundState, vertexShader, pixelShader);
    SetParameters(context, pixelShader, view);

    RHISetColorWriteMask(context, 7); // the alpha stays
    const FLOAT sceneX = static_cast<FLOAT>(view.RenderTargetX), sceneY = static_cast<FLOAT>(view.RenderTargetY);
    const FLOAT sceneSizeX = static_cast<FLOAT>(static_cast<INT>(view.SizeX)), sceneSizeY = static_cast<FLOAT>(static_cast<INT>(view.SizeY));
    const bool coversTarget = !(view.X > 0.f) && !(view.Y > 0.f) && !(view.SizeX < static_cast<FLOAT>(targetSizeX)) && !(view.SizeY < static_cast<FLOAT>(targetSizeY));
    if (view.bGammaCorrected && !coversTarget)
        DrawDenormalizedQuad(context, view.X, view.Y, view.SizeX, view.SizeY, sceneX, sceneY, sceneSizeX, sceneSizeY, targetSizeX, targetSizeY, targetSizeX, targetSizeY);
    else
        DrawDenormalizedQuad(context, sceneX, sceneY, sceneSizeX, sceneSizeY, sceneX, sceneY, sceneSizeX, sceneSizeY, targetSizeX, targetSizeY, bufferSizeX, bufferSizeY);
    RHISetColorWriteMask(context, 0xf);

    if (!view.bGammaCorrected)
        FinishRenderingSceneColor();
    else if (!bTerminatesPostProcessChain)
        RHICopyToResolveTarget(GLightAttenuationSurface, 1, FResolveParams());
    return 1;
}
} // namespace

// 82530e88
FPostProcessSceneProxy* UMotionBlurEffect::CreateSceneProxy(const FPostProcessSettings* settings)
{
    if (settings && !settings->bEnableMotionBlur)
        return nullptr;
    // port: an effect that never draws must not be the chain's last, the one before it draws to the target of the family then
    if (!KeepsEffect("motionblur"))
        return nullptr;
    return new FMotionBlurSceneProxy(*this, settings);
}
