// the last step without a post process effect: the scene goes to the target with the gamma of the display.
#include "UnClient.h"
#include "UnScenePrivate.h"
#include "UnWorld.h"
#include "UnShaderGlobal.h"
#include "UnShaderShadow.h"

// a part of 825d9f78
void FGammaCorrectionPixelShader::SetParameters(FCommandContextRHI* context, const FViewInfo& view)
{
    const FLOAT inverseGamma = 1.f / GEngine->Client->DisplayGamma;
    const FLOAT values[4] = {inverseGamma, inverseGamma, inverseGamma, inverseGamma};
    SetPixelShaderValue(context, this, InverseGamma, values);
    SetPixelShaderValue(context, this, ColorScale, &view.ColorScale.R);
    SetPixelShaderValue(context, this, OverlayColor, &view.OverlayColor.R);
    SetTextureParameter(context, this, SceneColorTexture, TStaticSamplerState<>::GetRHI(), GSceneColorTexture);
}

// 825d9f78
void FSceneRenderer::FinishView(FViewInfo& view)
{
    const FRenderTarget& target = *ViewFamily.RenderTarget;
    RHISetRenderTargets(Context, target.RenderTargetSurfaceRHI, FSurfaceRHIRef());
    // only the first view clears the target
    if (ViewFamily.bResolveScene) {
        RHIClear(Context, 1, {0.f, 0.f, 0.f, 1.f}, 0, 0.f, 0, 0);
        ViewFamily.bResolveScene = 0;
    }
    RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
    RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());

    const FShaderMap& shaders = *GetGlobalShaderMap(SP_XBOXD3D);
    FShader* const vertexShader = shaders.FindRef(&FGammaCorrectionVertexShader::StaticType);                                                 // 82c0e60c
    auto* const pixelShader = static_cast<FGammaCorrectionPixelShader*>(shaders.FindRef(&FGammaCorrectionPixelShader::StaticType).Reference); // 82c0e5b4
    static FBoundShaderStateRHIRef state; // 82c0e664
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {FilterVertexStride};
        state = RHICreateBoundShaderState(GetFilterVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    RHISetBoundShaderState(Context, state);
    pixelShader->SetParameters(Context, view);

    const auto toPixel = [](FLOAT value) { return static_cast<FLOAT>(static_cast<INT>(value)); };
    DrawDenormalizedQuad(Context, view.X, view.Y, view.SizeX, view.SizeY, static_cast<FLOAT>(view.RenderTargetX), static_cast<FLOAT>(view.RenderTargetY),
                         toPixel(view.SizeX), toPixel(view.SizeY), target.GetSizeX(), target.GetSizeY(), GSceneRenderTargets.BufferSizeX,
                         GSceneRenderTargets.BufferSizeY);
}
