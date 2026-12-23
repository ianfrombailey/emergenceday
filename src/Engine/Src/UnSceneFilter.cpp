// the shaders of blurs and downsampling: a pair for each number of samples.
#include "UnScenePrivate.h"
#include "UnShaderGlobal.h"
#include "UnShaderShadow.h"

// 825b72c0 for one sample, 825b7610 to 825b97f8 for more: a register holds two offsets, the second one with its parts swapped
template <INT NumSamples>
void TFilterVertexShader<NumSamples>::SetParameters(FCommandContextRHI* context, const FVector2D* offsets)
{
    constexpr INT numRegisters = (NumSamples + 1) / 2;
    FLOAT values[numRegisters][4];
    for (INT i = 0; i < numRegisters; i++) {
        const FVector2D& first = offsets[i * 2];
        values[i][0] = first.X;
        values[i][1] = first.Y;
        values[i][2] = 0.f;
        values[i][3] = 1.f;
        if (i * 2 + 1 < NumSamples) {
            values[i][2] = offsets[i * 2 + 1].Y;
            values[i][3] = offsets[i * 2 + 1].X;
        }
    }
    SetVertexShaderValue(context, this, SampleOffsets, values[0], numRegisters);
}
// 825b71c8 for one sample, 825b8328 to 825b9720 for more
template <INT NumSamples>
void TFilterPixelShader<NumSamples>::SetParameters(FCommandContextRHI* context, const FRHISamplerState* state, const FRHITexture* texture, const FLinearColor* weights)
{
    SetTextureParameter(context, this, FilterTexture, state, texture);
    for (INT i = 0; i < NumSamples; i++)
        SetPixelShaderValue(context, this, SampleWeights, &weights[i].R, i);
}

template <INT NumSamples>
static void SetFilterShader(FCommandContextRHI* context, const FRHISamplerState* state, const FRHITexture* texture, const FVector2D* offsets, const FLinearColor* weights,
                            INT numSamples)
{
    if (numSamples != NumSamples) {
        if constexpr (NumSamples < MaxFilterSamples)
            SetFilterShader<NumSamples + 1>(context, state, texture, offsets, weights, numSamples);
        return;
    }
    const FShaderMap& shaders = *GetGlobalShaderMap(SP_XBOXD3D);
    auto* const vertexShader = static_cast<TFilterVertexShader<NumSamples>*>(shaders.FindRef(&TFilterVertexShader<NumSamples>::StaticType).Reference);
    auto* const pixelShader = static_cast<TFilterPixelShader<NumSamples>*>(shaders.FindRef(&TFilterPixelShader<NumSamples>::StaticType).Reference);
    vertexShader->SetParameters(context, offsets);
    pixelShader->SetParameters(context, state, texture, weights);
    static FBoundShaderStateRHIRef boundState;
    if (!boundState) {
        const DWORD strides[MaxVertexElementCount] = {FilterVertexStride};
        boundState = RHICreateBoundShaderState(GetFilterVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    RHISetBoundShaderState(context, boundState);
}
// 825b48b8
void SetFilterShaders(FCommandContextRHI* context, const FRHISamplerState* state, const FRHITexture* texture, const FVector2D* offsets, const FLinearColor* weights,
                      INT numSamples)
{
    SetFilterShader<1>(context, state, texture, offsets, weights, numSamples);
}
