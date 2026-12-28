// the height fog: one rectangle over each view, the pixel shader takes the depth of the scene and up to four layers.
#include <algorithm>
#include <cstdlib>
#include <string>

#include "EngineXdk.h"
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

#if defined(__vita__)
namespace {

constexpr INT MostOwnLayers = 2; // no level of the game has more
constexpr INT CurveAt = 1 + 2 * MostOwnLayers, MostOwnRegisters = CurveAt + 6;

INT CountLayers(const FSceneViewFog& fog)
{
    INT count = 0;
    for (INT i = 0; i < 4; i++)
        if (fog.DistanceScale[i] != 0.f || fog.ExtinctionDistance[i] != GNoFog.ExtinctionDistance[i])
            count = i + 1;
    return count;
}

// the disc's shader works out four layers for every pixel of the screen. this one does those that are there, with the same numbers
FRHIPixelShader* GetOwnFogShader(INT layers, UBOOL bCurve)
{
    static const UBOOL bAsDisc = std::getenv("EDAY_FOG_AS_DISC") != nullptr;
    if (bAsDisc)
        return nullptr;
    static std::string texts[MostOwnLayers][2];
    std::string& text = texts[layers - 1][bCurve];
    if (text.empty()) {
        text = "#define c pixelConstants\n"
               "uniform float4 c[" + std::to_string(bCurve ? MostOwnRegisters : 1 + 2 * layers) + "];\n"
               "uniform float4 tv0;\n"
               "uniform float u_scale;\n"
               "uniform sampler2D t0 : TEXUNIT0;\n"
               "float Through(float z, float inverse, float4 a, float end)\n"
               "{\n"
               "    float2 at = saturate(a.xy * inverse);\n"
               "    float inside = abs(at.y - at.x) * max(z - a.w, 0.0);\n"
               "    return end > inside ? exp2(max(inside * a.z, -120.0)) : 0.0;\n"
               "}\n"
               "void main(\n"
               "    float4 v0 : TEXCOORD0,\n"
               "    float4 v1 : TEXCOORD1,\n"
               "    float4 out outColor : COLOR)\n"
               "{\n"
               "    float z = clamp(1.0 / (tex2D(t0, min(v0.xy * tv0.xy, tv0.zw)).x * c[0].z - c[0].w), 1.0, 65535.0);\n"
               "    float rise = z * v1.z;\n"
               "    float inverse = 1.0 / (abs(rise) < 0.001 ? 0.001 : rise);\n"
               "    float through = Through(z, inverse, c[1], c[2].w);\n"
               "    float4 color = float4((through - 1.0) * c[2].xyz, through);\n";
        if (layers == 2)
            text += "    through = Through(z, inverse, c[3], c[4].w);\n"
                    "    color = color * through + float4((through - 1.0) * c[4].xyz, 0.0);\n";
        text += "    color = color * u_scale;\n";
        if (bCurve)
            text += "    float3 least = float3(1.0e-30, 1.0e-30, 1.0e-30);\n"
                    "    float3 curved = pow(max(saturate(color.xyz - c[5].xyz) * c[6].xyz, least), c[7].xyz);\n"
                    "    curved = curved * c[5].w + dot(curved, c[8].xyz) + c[10].xyz;\n"
                    "    color.xyz = pow(max(saturate(curved * c[9].xyz), least), c[9].www);\n"
                    "    outColor = color;\n"
                    "}\n";
        else
            text += "    outColor = min(max(color, 0.0), 31.875);\n"
                    "}\n";
    }
    return Xdk::GetOwnPixelShader(text.c_str(), static_cast<DWORD>(bCurve ? MostOwnRegisters : 1 + 2 * layers), 1, 3);
}

// 0 where the disc's shader has to do it
UBOOL SetOwnFog(FCommandContextRHI* context, const FViewInfo& view, INT layers, FHeightFogVertexShader* vertexShader)
{
    if (layers > MostOwnLayers)
        return 0;
    const UBOOL bCurve = IsOneSceneFrame();
    FRHIPixelShader* const own = GetOwnFogShader(layers, bCurve);
    if (!own)
        return 0;
    static FBoundShaderStateRHIRef states[MostOwnLayers][2];
    FBoundShaderStateRHIRef& state = states[layers - 1][bCurve];
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {ViewportVertexStride};
        state = RHICreateBoundShaderState(GetViewportVertexDeclaration(), strides, vertexShader->GetVertexShader(), own);
    }
    RHISetBoundShaderState(context, state);
    FLOAT values[MostOwnRegisters][4] = {{0.f, 0.f, view.InvDeviceZToWorldZ[2], view.InvDeviceZToWorldZ[3]}};
    for (INT i = 0; i < layers; i++) {
        FLOAT(&place)[4] = values[1 + 2 * i], (&light)[4] = values[2 + 2 * i];
        place[0] = view.Fog.MinHeight[i] - view.ViewOrigin.Z;
        place[1] = view.Fog.MaxHeight[i] - view.ViewOrigin.Z;
        place[2] = view.Fog.DistanceScale[i];
        place[3] = view.Fog.StartDistance[i];
        // (8: the exponent the console's target takes off again)
        light[0] = view.Fog.InScattering[i].R * 8.f;
        light[1] = view.Fog.InScattering[i].G * 8.f;
        light[2] = view.Fog.InScattering[i].B * 8.f;
        light[3] = view.Fog.ExtinctionDistance[i];
    }
    if (bCurve)
        std::copy_n(&GetSceneCurve()[0][0], 6 * 4, &values[CurveAt][0]);
    FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, 0, values[0], bCurve ? MostOwnRegisters : 1 + 2 * layers);
    RHISetSamplerState(context, own, 0, TStaticSamplerState<>::GetRHI(), GSceneDepthTexture);
    return 1;
}

}
#endif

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
#if defined(__vita__)
        const INT layers = CountLayers(view.Fog);
        if (!layers)
            continue;
        if (!SetOwnFog(Context, view, layers, vertexShader)) {
            RHISetBoundShaderState(Context, state);
            pixelShader->SetParameters(Context, view);
        }
        vertexShader->SetParameters(Context, view);
#else
        vertexShader->SetParameters(Context, view);
        pixelShader->SetParameters(Context, view);
#endif
        RHISetColorWriteMask(Context, 7);
        DrawViewportQuad(Context);
        RHISetColorWriteEnable(Context, 1);
    }
    return 1;
}
