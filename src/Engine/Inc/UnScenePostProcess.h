// what the effects of the post process chain share.
#pragma once

#include <algorithm>
#include <cmath>

#include "UnScenePrivate.h"
#include "UnShaderGlobal.h"
#include "UnShaderShadow.h"

void SetPostProcessStates(FCommandContextRHI* context); // no depth, no culling, no blending
void DownsampleSceneColor(FCommandContextRHI* context, const FViewInfo& view); // 825b6448, to the small picture
void FilterSmallPicture(FCommandContextRHI* context, const FRHISamplerState* sampler, DWORD sizeX, DWORD sizeY, const FVector2D* offsets, const FLinearColor* weights,
                        INT numSamples);
void GaussianBlurSmallPicture(FCommandContextRHI* context, DWORD sizeX, DWORD sizeY, FLOAT radius); // 825b6ff0

template <class ShaderType>
ShaderType* GetPostProcessShader()
{
    return static_cast<ShaderType*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&ShaderType::StaticType).Reference);
}
inline void SetPostProcessShaders(FCommandContextRHI* context, FBoundShaderStateRHIRef& state, FShader* vertexShader, FShader* pixelShader)
{
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {FilterVertexStride};
        state = RHICreateBoundShaderState(GetFilterVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    RHISetBoundShaderState(context, state);
}

// blurs what is out of focus and what is bright in the same small picture
class FDOFAndBloomSceneProxy : public FPostProcessSceneProxy {
public:
    FDOFAndBloomSceneProxy(const class UDOFAndBloomEffect& effect, const FPostProcessSettings* settings); // 82520480
    UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) override; // 825205f8

protected:
    void Gather(FCommandContextRHI* context, const FViewInfo& view, DWORD smallSizeX, DWORD smallSizeY, UBOOL bEmpty = 0) const;
    void GatherSoft(FCommandContextRHI* context, const FViewInfo& view, DWORD smallSizeX, DWORD smallSizeY, FRHIPixelShader* shader) const;
    // what both pixel shaders and the one of the uber effect take
    void SetFocusParameters(FCommandContextRHI* context, FShader* shader, const FDOFAndBloomShaderParameters& parameters) const;

    FLOAT FalloffExponent;    // 0x08
    FLOAT BlurKernelSize;     // 0x0c
    FLOAT MaxNearBlurAmount;  // 0x10
    FLOAT MaxFarBlurAmount;   // 0x14
    FColor ModulateBlurColor; // 0x18
    BYTE FocusType;           // 0x1c
    FLOAT FocusInnerRadius;   // 0x20
    FLOAT FocusDistance;      // 0x24
    FVector FocusPosition;    // 0x28
    FLOAT BloomScale;         // 0x34
    // port (vita): a moment's settings are in force, and how much of a blurred picture the whole screen takes for them
    UBOOL bMomentOverride = 0;
    FLOAT MomentBlur = 0.f;
};
