// surfaces the device draws to, the states and samplers that never change, and copies between surfaces and textures.
#pragma once

#include "UnShader.h"
#include "UnTextureResource.h"
#include "UnVertexFactory.h"

// the part that is copied, all of it when a side is negative
struct FResolveParams {
    DWORD CubeFace = 0; // 0x00
    INT X1 = -1;        // 0x04
    INT Y1 = -1;        // 0x08
    INT X2 = -1;        // 0x0c
    INT Y2 = -1;        // 0x10
};

extern DOUBLE GCurrentTime; // 82bf7a70

DWORD GetDeviceSurfaceFormat(BYTE format);     // 825a89e8
UBOOL IsDeviceDepthFormat(DWORD deviceFormat); // 825a8a80
// the usage gives the surface its place in the memory of the graphics chip
FSurfaceRHIRef RHICreateTargetableSurface(DWORD sizeX, DWORD sizeY, BYTE format, const FTexture2DRHIRef& resolveTarget, DWORD flags,
                                          const TCHAR* usage); // 825a8b00
void RHICopyToResolveTarget(const FSurfaceRHIRef& surface, UBOOL keepOriginalSurface, const FResolveParams& params); // 825a90d0
// the last point is part of it
void RHIReadSurfaceData(FSurfaceRHIRef& surface, DWORD minX, DWORD minY, DWORD maxX, DWORD maxY, TArray<BYTE>& data); // 825a8da0
void RHICopyFromResolveTargetFast(const FSurfaceRHIRef& surface); // 825a94c0
void RHICopyFromResolveTarget(const FSurfaceRHIRef& surface);     // 825a9818

struct FViewportRHI {
    DWORD X, Y, Width, Height;
    FLOAT MinZ, MaxZ;
};
// the surfaces and the viewport as they are and as they are put back
struct FRenderTargetsRHI {
    TRefCountPtr<FRHISurface> RenderTarget; // 0x2f88
    TRefCountPtr<FRHISurface> DepthStencil; // 0x2f98
    FViewportRHI Viewport{};                // 0x3058
};
extern FRenderTargetsRHI GRenderTargets;
void RHISetRenderTarget(FRHISurface* surface); // 8222b068, sets the viewport to all of it
void RHISetDepthStencil(FRHISurface* surface); // 8222b398
void RHISetViewport(const FViewportRHI& viewport); // 8222abf8

extern FCommandContextRHI* GDirect3DDevice; // 82becba0
extern INT GCurrentColorExpBias; // 82bfa54c, of the target that is drawn to
extern INT GScreenWidth;  // 82bb6fec
extern INT GScreenHeight; // 82bb6ff0

void RHISetBlendState(FCommandContextRHI* context, const FRHIBlendState* state);           // 8254ed40
void RHISetDepthState(FCommandContextRHI* context, const FRHIDepthState* state);           // 8254eb30
void RHISetRasterizerState(FCommandContextRHI* context, const FRHIRasterizerState* state); // 8254e7a0
void RHISetSamplerState(FCommandContextRHI* context, FRHIPixelShader* shader, INT index, const FRHISamplerState* state, const FRHITexture* texture); // 8254e9e0
void RHISetBoundShaderState(FCommandContextRHI* context, const FBoundShaderStateRHIRef& state); // 8254e948
// draws vertices the device copies, nothing when they are too many for its buffer
void RHIDrawPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT numPrimitives, const void* vertices, INT stride); // 8254f168
// the vertices are left out when they or the indices do not fit the buffer
void RHIDrawIndexedPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT minVertex, INT numVertices, INT numPrimitives, const void* indices,
                               INT indexStride, const void* vertices, INT vertexStride); // 8254f2b0
// the value in all four parts of the register
void SetPixelShaderValue(FCommandContextRHI* context, const FShaderParameter& parameter, FLOAT value);
// also says that the texture was used now
void SetTextureParameter(FCommandContextRHI* context, FRHIPixelShader* shader, const FShaderParameter& parameter, FTexture* texture);

// a state that is made once for all who name the same values
template<class RefType, auto Create, auto... Values>
class TStaticStateRHI {
public:
    static decltype(RefType().Reference) GetRHI()
    {
        static FStateResource resource;
        return resource.State.Reference;
    }

private:
    struct FStateResource final : FRenderResource {
        RefType State; // 0x14

        FStateResource() { Init(); }
        ~FStateResource() override { Release(); }
        void InitRHI() override { State = Create({Values...}); }
        void ReleaseRHI() override { State = nullptr; }
    };
};
template<ESamplerFilter Filter = SF_Point, ESamplerAddressMode U = AM_Clamp, ESamplerAddressMode V = AM_Clamp, ESamplerAddressMode W = AM_Clamp>
using TStaticSamplerState = TStaticStateRHI<FSamplerStateRHIRef, RHICreateSamplerState, Filter, U, V, W>;
template<ERasterizerFillMode Fill = FM_Solid, ERasterizerCullMode Cull = CM_None>
using TStaticRasterizerState = TStaticStateRHI<FRasterizerStateRHIRef, RHICreateRasterizerState, Fill, Cull>;
template<UBOOL Write = 1, ECompareFunction Test = CF_LessEqual>
using TStaticDepthState = TStaticStateRHI<FDepthStateRHIRef, RHICreateDepthState, Write, Test>;
template<EBlendOperation ColorOp = BO_Add, EBlendFactor ColorSource = BF_One, EBlendFactor ColorDest = BF_Zero, EBlendOperation AlphaOp = BO_Add,
         EBlendFactor AlphaSource = BF_One, EBlendFactor AlphaDest = BF_Zero, ECompareFunction AlphaTest = CF_Always, BYTE AlphaRef = 255>
using TStaticBlendState =
    TStaticStateRHI<FBlendStateRHIRef, RHICreateBlendState, ColorOp, ColorSource, ColorDest, AlphaOp, AlphaSource, AlphaDest, AlphaTest, AlphaRef>;
