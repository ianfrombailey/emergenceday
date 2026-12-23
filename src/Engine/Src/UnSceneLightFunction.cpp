// a material in front of a light: its color is multiplied into what is left of the light before the light is drawn.
#include "UnScenePrivate.h"
#include "UnShaderMesh.h"
#include "UnShaderShadow.h"

// 825e1b60
void FLightFunctionPixelShader::SetParameters(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light)
{
    SceneTextures.Set(context, view, this);
    if (ScreenToLight.IsBound()) {
        FMatrix scale = MatrixIdentity;
        scale.XPlane.X = 1.f / light->LightFunctionScale.X;
        scale.YPlane.Y = 1.f / light->LightFunctionScale.Y;
        scale.ZPlane.Z = 1.f / light->LightFunctionScale.Z;
        SetPixelShaderValue(context, this, ScreenToLight, GetScreenToWorldMatrix(view) * (light->WorldToLight * scale));
    }
    MaterialParameters.Set(context, this, light->LightFunction, view);
}

// all of the viewport, 825e2378 and 825e24a8
static const FLOAT GViewportCorners[4][2] = {{-1.f, -1.f}, {-1.f, 1.f}, {1.f, 1.f}, {1.f, -1.f}};
static const WORD GViewportIndices[6] = {0, 1, 2, 0, 2, 3};

// 825e22a0
FRHIVertexDeclaration* GetViewportVertexDeclaration()
{
    static FVertexDeclarationRHIRef declaration; // 82bc51ac
    if (!declaration) {
        const FVertexElement elements[] = {{0, 0, VET_Float2, VEU_Position, 0}};
        declaration = RHICreateVertexDeclaration(elements, 1);
    }
    return declaration;
}

void DrawViewportQuad(FCommandContextRHI* context)
{
    RHIDrawIndexedPrimitiveUP(context, PT_TriangleList, 0, 4, 2, GViewportIndices, sizeof(WORD), GViewportCorners, ViewportVertexStride);
}

// 825e2680
UBOOL FSceneRenderer::RenderLightFunction(const FLightSceneInfo* light, DWORD depthPriorityGroup)
{
    if (!light->LightFunction || !light->LightFunction->GetMaterial()->IsLightFunction() || light->LightShadowMode == LightShadow_Modulate)
        return 0;
    const FShaderMap& shaders = light->LightFunction->GetMaterial()->ShaderMap->Shaders;
    FShader* const vertexShader = shaders.FindRef(&FLightFunctionVertexShader::StaticType);                                            // 82c0e7f8
    auto* const pixelShader = static_cast<FLightFunctionPixelShader*>(shaders.FindRef(&FLightFunctionPixelShader::StaticType).Reference); // 82c0e850

    RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetColorWriteEnable(Context, 1);
    RHISetBlendState(Context, TStaticBlendState<BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_One, BF_Zero>::GetRHI());
    RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    // not where a shadow volume has taken all of the light
    RHISetStencilState(Context, TStaticStencilState<1, CF_Equal>::GetRHI());
    FBoundShaderStateRHIRef& state = light->LightFunctionBoundShaderState;
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {ViewportVertexStride};
        state = RHICreateBoundShaderState(GetViewportVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }

    UBOOL drawn = 0;
    BeginRenderingLightAttenuation();
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        if (view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup].NumVisiblePrimitives <= 0)
            continue;
        SetViewport(view);
        light->SetScissorRect(Context, view);
        pixelShader->SetParameters(Context, view, light);
        RHISetBoundShaderState(Context, state);
        DrawViewportQuad(Context);
        drawn = 1;
    }
    FinishRenderingLightAttenuation();
    RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());
    RHISetColorWriteEnable(Context, 1);
    RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
    RHISetStencilState(Context, TStaticStencilState<>::GetRHI());
    RHISetScissorRect(Context, 0, 0, 0, 0, 0);
    return drawn;
}
