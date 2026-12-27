// the height fog: one rectangle over each view, the pixel shader takes the depth of the scene and up to four layers.
#include "PortCensus.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderGlobal.h"
#include "UnShaderShadow.h"

// 825d8770
void FHeightFogVertexShader::SetParameters(FCommandContextRHI* context, const FViewInfo& view)
{
    FLOAT scaleBias[4];
    GetScreenPositionScaleBias(view, scaleBias);
    SetVertexShaderValue(context, this, ScreenPositionScaleBias, scaleBias);
    SetVertexShaderValue(context, this, FogMinHeight, view.Fog.MinHeight);
    SetVertexShaderValue(context, this, FogMaxHeight, view.Fog.MaxHeight);
    const FMatrix screenToWorld = GetScreenToWorldMatrix(view);
    SetVertexShaderValue(context, this, ScreenToWorld, &screenToWorld.XPlane.X, 4);
    SetVertexShaderValue(context, this, CameraPosition, &view.ViewOrigin.X);
}

// 825d8f10
void FHeightFogPixelShader::SetParameters(FCommandContextRHI* context, const FViewInfo& view)
{
    if (SceneColorTexture.IsBound())
        NoteSceneColorRead(this, SceneColorTexture.BaseIndex);
    SetTextureParameter(context, this, SceneColorTexture, TStaticSamplerState<>::GetRHI(), GSceneColorTexture);
    SetTextureParameter(context, this, SceneDepthTexture, TStaticSamplerState<>::GetRHI(), GSceneDepthTexture);
    SetPixelShaderValue(context, this, MinZ_MaxZRatio, view.InvDeviceZToWorldZ);
    // the shader may have dropped the layers it does not use
    for (INT i = 0; i < 4 && i < FogInScattering.NumRegisters; i++)
        SetPixelShaderValue(context, this, FogInScattering, &view.Fog.InScattering[i].R, i);
    SetPixelShaderValue(context, this, FogDistanceScale, view.Fog.DistanceScale);
    SetPixelShaderValue(context, this, FogExtinctionDistance, view.Fog.ExtinctionDistance);
    SetPixelShaderValue(context, this, FogStartDistance, view.Fog.StartDistance);
}

// 825d94a0
UBOOL FSceneRenderer::RenderFog()
{
    CENSUS_SCOPE("render/pass", "fog");
    if (Scene->HeightFogs.Num() == 0)
        return 0;
    const FShaderMap& shaders = *GetGlobalShaderMap(SP_XBOXD3D);
    auto* const vertexShader = static_cast<FHeightFogVertexShader*>(shaders.FindRef(&FHeightFogVertexShader::StaticType).Reference); // 82c0e4fc
    auto* const pixelShader = static_cast<FHeightFogPixelShader*>(shaders.FindRef(&FHeightFogPixelShader::StaticType).Reference);    // 82c0e554
    static FBoundShaderStateRHIRef state; // 82c0e5ac
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {ViewportVertexStride};
        state = RHICreateBoundShaderState(GetViewportVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    RHISetBoundShaderState(Context, state);
    RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);

    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        SetViewport(view);
        RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());
        RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
        // the alpha is what the fog lets through
        RHISetBlendState(Context, TStaticBlendState<BO_Add, BF_One, BF_SourceAlpha>::GetRHI());
        vertexShader->SetParameters(Context, view);
        pixelShader->SetParameters(Context, view);
        RHISetColorWriteMask(Context, 7);
        DrawViewportQuad(Context);
        RHISetColorWriteEnable(Context, 1);
    }
    return 1;
}
