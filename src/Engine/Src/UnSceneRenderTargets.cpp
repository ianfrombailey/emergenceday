// surfaces the device draws to, the states it is given and copies between surfaces and textures.
#include "UnSceneRenderTargets.h"

#include "UnBatchedElements.h"
#include "UnMisc.h"
#include "UnTerrainRender.h"

#include <algorithm>
#include <cstring>

FCommandContextRHI* GDirect3DDevice;
FRenderTargetsRHI GRenderTargets;
INT GScreenWidth = 1280;
INT GScreenHeight = 720;
INT GCurrentColorExpBias;
DOUBLE GCurrentTime;

constexpr DWORD FormatFloatRGBA = 0x1a2201bf; // 10 bits with an exponent for each colour, 2 bits alpha
constexpr DWORD EdramTileBytes = 5120;

// 825a89e8
DWORD GetDeviceSurfaceFormat(BYTE format)
{
    switch (format) {
    case PF_FloatRGB:
    case PF_FloatRGBA: return FormatFloatRGBA;
    case PF_FloatRGBA_Full: return 0x1a22ab60;
    case PF_G16R16: return 0x2d20ab8d;
    case PF_G16R16F: return 0x2d22ab9f;
    default: return GPixelFormats[format].PlatformFormat;
    }
}
// 825a8a80
UBOOL IsDeviceDepthFormat(DWORD deviceFormat)
{
    switch (deviceFormat) {
    case 0x1a220097:
    case 0x1a2200a1:
    case 0x1a220197:
    case 0x1a2201a1:
    case 0x2d200096:
    case 0x2d200196:
    case 0x2da00096:
    case 0x2da00196: return 1;
    default: return 0;
    }
}

static bool SameName(const TCHAR* a, const TCHAR* b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
// 825a9d98. depth of the scene lies at the start, colour behind it. the shadows reuse the memory of both.
static DWORD GetSurfaceBase(const TCHAR* usage)
{
    const DWORD screenTiles = static_cast<DWORD>(Align(GScreenHeight, 16) * ((GScreenWidth + 79) / 80 * 80)) * 4 / EdramTileBytes;
    if (SameName(usage, TEXT("DefaultDepth")))
        return 0;
    if (SameName(usage, TEXT("ShadowDepthZ")) || SameName(usage, TEXT("ShadowVariance")) || SameName(usage, TEXT("FilterColor")))
        return 2 * screenTiles;
    if (SameName(usage, TEXT("ShadowDepthRT")))
        return 2 * screenTiles + 0x252;
    return screenTiles;
}
// 825a9ec8
static DWORD GetHierarchicalZBase(const TCHAR* usage)
{
    if (SameName(usage, TEXT("DefaultDepth")))
        return 0;
    if (SameName(usage, TEXT("ShadowDepthZ")))
        return static_cast<DWORD>(Align(GScreenHeight, 16) * Align(GScreenWidth, 32)) >> 9;
    return SameName(usage, TEXT("AuxDepth")) ? 0 : ~0u;
}

// 825a9f68
FSurfaceRHIRef::FSurfaceRHIRef(const FTexture2DRHIRef& target, FRHISurface* surface, const FSurfaceParameters& parameters)
    : Surface(surface), ResolveTarget2D(target), Parameters(parameters)
{
}

// 825a8b00
FSurfaceRHIRef RHICreateTargetableSurface(DWORD sizeX, DWORD sizeY, BYTE format, const FTexture2DRHIRef& resolveTarget, DWORD, const TCHAR* usage)
{
    const DWORD deviceFormat = GetDeviceSurfaceFormat(format);
    FSurfaceParameters parameters;
    // the console also works out how many tiles the surface takes, nothing uses that
    parameters.Base = GetSurfaceBase(usage);
    if (IsDeviceDepthFormat(deviceFormat))
        parameters.HierarchicalZBase = GetHierarchicalZBase(usage);
    if (deviceFormat == FormatFloatRGBA)
        parameters.ColorExpBias = 3;
    return {resolveTarget, new FRHISurface(sizeX, sizeY, deviceFormat, parameters), parameters};
}

void RHISetRenderTarget(FRHISurface* surface)
{
    GRenderTargets.RenderTarget = surface;
    if (surface)
        GRenderTargets.Viewport = {0, 0, surface->SizeX, surface->SizeY, 0.f, 1.f};
}
void RHISetDepthStencil(FRHISurface* surface) { GRenderTargets.DepthStencil = surface; }
void RHISetViewport(const FViewportRHI& viewport) { GRenderTargets.Viewport = viewport; }

struct FDeviceRect {
    INT X1, Y1, X2, Y2;
};
enum EResolveFlags : DWORD { Resolve_RenderTarget0 = 0, Resolve_DepthStencil = 4, Resolve_ExponentBiasShift = 26 };
// copies from the surface that is set now. a null rectangle is all of it.
static void DeviceResolve(DWORD, const FDeviceRect*, FRHITexture*, const FDeviceRect*, DWORD) { NOT_PORTED(0x82235528); }

// 825a90d0
void RHICopyToResolveTarget(const FSurfaceRHIRef& source, UBOOL, const FResolveParams& params)
{
    if (!source.ResolveTarget2D && !source.ResolveTargetCube)
        return;
    const FViewportRHI viewport = GRenderTargets.Viewport;
    FRHISurface& surface = *source.Surface;

    // the device copies blocks of 8 by 8 from the surface to tiles of 32 by 32 in the texture
    FDeviceRect rect;
    const FDeviceRect* part = nullptr;
    if (params.X1 >= 0 && params.X2 >= 0 && params.Y1 >= 0 && params.Y2 >= 0) {
        rect.X1 = std::max((params.X1 - 1) & ~7, 0);
        rect.Y1 = std::max((params.Y1 - 1) & ~7, 0);
        rect.X2 = std::min(rect.X1 + Align(params.X2 - rect.X1, 32), static_cast<INT>(surface.SizeX));
        rect.Y2 = std::min(rect.Y1 + Align(params.Y2 - rect.Y1, 32), static_cast<INT>(surface.SizeY));
        part = &rect;
    }
    FRHITexture* const target = source.ResolveTarget2D ? static_cast<FRHITexture*>(source.ResolveTarget2D.Reference) : source.ResolveTargetCube.Reference;
    const DWORD face = !source.ResolveTarget2D && params.CubeFace <= 5 ? params.CubeFace : 0;

    if (IsDeviceDepthFormat(surface.DeviceFormat)) {
        const TRefCountPtr<FRHISurface> old = GRenderTargets.DepthStencil;
        RHISetDepthStencil(&surface);
        DeviceResolve(Resolve_DepthStencil, part, target, part, face);
        RHISetDepthStencil(old);
    }
    else {
        const TRefCountPtr<FRHISurface> old = GRenderTargets.RenderTarget;
        RHISetRenderTarget(&surface);
        const DWORD bias = static_cast<DWORD>(-source.Parameters.ColorExpBias) & 0x3f;
        DeviceResolve(Resolve_RenderTarget0 | bias << Resolve_ExponentBiasShift, part, target, part, face);
        RHISetRenderTarget(old);
    }
    RHISetViewport(viewport);
}

// 825a8da0
void RHIReadSurfaceData(FSurfaceRHIRef& source, DWORD minX, DWORD minY, DWORD maxX, DWORD maxY, TArray<BYTE>& data)
{
    const UBOOL temporary = !source.ResolveTarget2D;
    if (temporary)
        source.ResolveTarget2D = RHICreateTexture2D(source.Surface->SizeX, source.Surface->SizeY, PF_A8R8G8B8, 1, TexCreate_ResolveTargetable);
    FRHITexture2D* const texture = source.ResolveTarget2D;
    RHICopyToResolveTarget(source, 1, FResolveParams());

    const DWORD rowBytes = (maxX - minX + 1) * 4;
    data.Empty((maxY - minY + 1) * rowBytes);
    DWORD stride;
    const BYTE* const pixels = static_cast<const BYTE*>(RHILockTexture2D(texture, 0, 0, stride));
    for (DWORD y = minY; y <= maxY; y++) {
        const INT row = data.Num();
        data.AddZeroed(rowBytes);
        std::memcpy(&data(row), pixels + y * stride + minX * 4, rowBytes);
    }
    RHIUnlockTexture2D(texture, 0);
    if (temporary)
        source.ResolveTarget2D = nullptr;
}

// the corners of the surface in the space after projection, half a pixel up and left where the device samples
struct FScreenCorners {
    FLOAT Left, Top, Right, Bottom;

    explicit FScreenCorners(const FRHISurface& surface)
    {
        const FLOAT halfX = static_cast<FLOAT>(surface.SizeX) * 0.5f;
        const FLOAT halfY = static_cast<FLOAT>(surface.SizeY) * 0.5f;
        Left = -1.f - 0.5f / halfX;
        Top = 1.f - -0.5f / halfY;
        Right = (static_cast<FLOAT>(surface.SizeX) - 0.5f) / halfX - 1.f;
        Bottom = 1.f - (static_cast<FLOAT>(surface.SizeY) - 0.5f) / halfY;
    }
};

class FScreenVertexShader final : public FShader {};
class FScreenPixelShader final : public FShader {
public:
    FShaderParameter TextureParameter; // 0x50

    void Serialize(FArchive& ar) override
    {
        FShader::Serialize(ar);
        ar << TextureParameter;
    }
};
static FShaderType GScreenVertexShaderType(TEXT("FScreenVertexShader"), 0, []() -> FShader* { return new FScreenVertexShader; }); // 82c0e6e8
static FShaderType GScreenPixelShaderType(TEXT("FScreenPixelShader"), 0, []() -> FShader* { return new FScreenPixelShader; });   // 82c0e748

// 825e0ab0
static void DrawScreenQuad(FCommandContextRHI* context, const FScreenCorners& corners, FTexture* texture)
{
    FShader* const vertexShader = GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&GScreenVertexShaderType);
    auto* const pixelShader = static_cast<FScreenPixelShader*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&GScreenPixelShaderType).Reference);
    SetTextureParameter(context, pixelShader->GetPixelShader(), pixelShader->TextureParameter, texture);

    static FVertexDeclarationRHIRef declaration; // of the simple vertices at 82bc4c80
    static FBoundShaderStateRHIRef state;        // 82c0e740
    if (!state) {
        // 825e0880
        const FVertexElement elements[] = {{0, 0, VET_Float2, VEU_Position, 0}, {0, 8, VET_Float2, VEU_TextureCoordinate, 0}};
        declaration = RHICreateVertexDeclaration(elements, 2);
        const DWORD strides[MaxVertexElementCount] = {4 * sizeof(FLOAT)};
        state = RHICreateBoundShaderState(declaration, strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    RHISetBoundShaderState(context, state);

    const FLOAT vertices[4][4] = {
        {corners.Right, corners.Top, 1.f, 0.f},
        {corners.Right, corners.Bottom, 1.f, 1.f},
        {corners.Left, corners.Top, 0.f, 0.f},
        {corners.Left, corners.Bottom, 0.f, 1.f},
    };
    RHIDrawPrimitiveUP(context, PT_TriangleStrip, 2, vertices, sizeof(vertices[0]));
}

static void SetCopyStates()
{
    RHISetBlendState(GDirect3DDevice, TStaticBlendState<>::GetRHI());
    RHISetDepthState(GDirect3DDevice, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetRasterizerState(GDirect3DDevice, TStaticRasterizerState<>::GetRHI());
}

// 825a94c0
void RHICopyFromResolveTargetFast(const FSurfaceRHIRef& source)
{
    if (!source.ResolveTarget2D)
        return;
    const FViewportRHI viewport = GRenderTargets.Viewport;
    SetCopyStates();
    const TRefCountPtr<FRHISurface> old = GRenderTargets.RenderTarget;
    RHISetRenderTarget(source.Surface);

    FTexture texture;
    texture.TextureRHI = source.ResolveTarget2D.Reference;
    texture.SamplerStateRHI = TStaticSamplerState<>::GetRHI();
    DrawScreenQuad(GDirect3DDevice, FScreenCorners(*source.Surface), &texture);

    RHISetRenderTarget(old);
    RHISetViewport(viewport);
}

// 825a9818
void RHICopyFromResolveTarget(const FSurfaceRHIRef& source)
{
    if (!source.ResolveTarget2D)
        return;
    const FViewportRHI viewport = GRenderTargets.Viewport;
    FTexture texture;
    texture.TextureRHI = source.ResolveTarget2D.Reference;
    texture.SamplerStateRHI = TStaticSamplerState<>::GetRHI();

    const FScreenCorners corners(*source.Surface);
    FBatchedElements elements;
    const auto add = [&](FLOAT x, FLOAT y, FLOAT u, FLOAT v) {
        return elements.AddVertex({x, y, 0.f, 1.f}, FVector2D{u, v}, FLinearColor{1.f, 1.f, 1.f, 1.f}, 0);
    };
    const INT leftTop = add(corners.Left, corners.Top, 0.f, 0.f);
    const INT rightTop = add(corners.Right, corners.Top, 1.f, 0.f);
    const INT leftBottom = add(corners.Left, corners.Bottom, 0.f, 1.f);
    const INT rightBottom = add(corners.Right, corners.Bottom, 1.f, 1.f);

    SetCopyStates();
    const TRefCountPtr<FRHISurface> old = GRenderTargets.RenderTarget;
    const INT oldBias = GCurrentColorExpBias;
    GCurrentColorExpBias = source.Parameters.ColorExpBias;
    RHISetRenderTarget(source.Surface);
    elements.AddTriangle(leftTop, rightTop, rightBottom, &texture, BLEND_Opaque);
    elements.AddTriangle(leftTop, rightBottom, leftBottom, &texture, BLEND_Opaque);
    elements.Draw(GDirect3DDevice, MatrixIdentity, source.Surface->SizeX, source.Surface->SizeY, 0, 1.f);

    GCurrentColorExpBias = oldBias;
    RHISetRenderTarget(old);
    RHISetViewport(viewport);
}

// 8254ed40
void RHISetBlendState(FCommandContextRHI* context, const FRHIBlendState* state) { context->BlendState = *state; }

void RHISetOpaqueBlendState(FCommandContextRHI* context) { RHISetBlendState(context, TStaticBlendState<>::GetRHI()); }

// 8254eac0
static DWORD InvertCompare(DWORD function)
{
    static constexpr BYTE inverted[] = {0, 4, 2, 6, 1, 5, 3, 7};
    return GInvertZ && function < 8 ? inverted[function] : function;
}
// 8254eb30
void RHISetDepthState(FCommandContextRHI* context, const FRHIDepthState* state)
{
    context->DepthState = *state;
    context->DepthState.ZEnable = state->ZEnable && GRenderTargets.DepthStencil;
    context->DepthState.ZFunc = InvertCompare(state->ZFunc);
}
// 8254e7a0
void RHISetRasterizerState(FCommandContextRHI* context, const FRHIRasterizerState* state)
{
    context->RasterizerState = *state;
    if (GInvertZ) {
        context->RasterizerState.DepthBias = -state->DepthBias;
        context->RasterizerState.SlopeScaleDepthBias = -state->SlopeScaleDepthBias;
    }
}
// 8254e9e0
void RHISetSamplerState(FCommandContextRHI* context, FRHIPixelShader*, INT index, const FRHISamplerState* state, const FRHITexture* texture)
{
    context->Samplers[index].Texture = texture;
    context->Samplers[index].State = *state;
}
void SetTextureParameter(FCommandContextRHI* context, FRHIPixelShader* shader, const FShaderParameter& parameter, FTexture* texture)
{
    if (!parameter.IsBound())
        return;
    texture->LastRenderTime = GCurrentTime;
    RHISetSamplerState(context, shader, parameter.BaseIndex, texture->SamplerStateRHI, texture->TextureRHI);
}
// 8254e948
void RHISetBoundShaderState(FCommandContextRHI* context, const FBoundShaderStateRHIRef& state)
{
    context->VertexShader = state->VertexShader;
    context->PixelShader = state->PixelShader;
}

// 8254f040
static DWORD GetDevicePrimitiveType(EPrimitiveType type)
{
    switch (type) {
    case PT_TriangleFan: return 5;
    case PT_TriangleStrip: return 6;
    case PT_LineList: return 2;
    case PT_QuadList: return 13;
    default: return 4;
    }
}
// 8254f108
static INT GetVertexCount(EPrimitiveType type, INT numPrimitives)
{
    switch (type) {
    case PT_TriangleList: return numPrimitives * 3;
    case PT_TriangleFan:
    case PT_TriangleStrip: return numPrimitives + 2;
    case PT_LineList: return numPrimitives * 2;
    case PT_QuadList: return numPrimitives * 4;
    default: return 0;
    }
}
constexpr INT MaxImmediateBytes = 0x64000; // 82bb6b48
// room in the command buffer, the draw starts when the vertices are there
static void* DeviceBeginVertices(FCommandContextRHI*, DWORD, INT, INT) { NOT_PORTED(0x8222cff8); }
// 8254f168
void RHIDrawPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT numPrimitives, const void* vertices, INT stride)
{
    const INT count = GetVertexCount(type, numPrimitives);
    if (count * stride > MaxImmediateBytes)
        return;
    if (void* dest = DeviceBeginVertices(context, GetDevicePrimitiveType(type), count, stride))
        std::memcpy(dest, vertices, count * stride);
}
constexpr INT MaxImmediateIndexBytes = 0x64000; // 82bb6b4c
static bool DeviceBeginIndexedVertices(FCommandContextRHI*, DWORD, INT, INT, INT, INT, INT, void*&, void*&) { NOT_PORTED(0x8222d4f8); }
// 8254f2b0
void RHIDrawIndexedPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT minVertex, INT numVertices, INT numPrimitives, const void* indices,
                               INT indexStride, const void* vertices, INT vertexStride)
{
    const INT count = GetVertexCount(type, numPrimitives);
    if (count * indexStride > MaxImmediateIndexBytes || numVertices * vertexStride > MaxImmediateBytes)
        return;
    void* vertexDest;
    void* indexDest;
    if (!DeviceBeginIndexedVertices(context, GetDevicePrimitiveType(type), -minVertex, numVertices, count, indexStride, vertexStride, vertexDest, indexDest))
        return;
    std::memcpy(vertexDest, static_cast<const BYTE*>(vertices) + minVertex * vertexStride, numVertices * vertexStride);
    std::memcpy(indexDest, indices, count * indexStride);
}
void SetPixelShaderValue(FCommandContextRHI* context, const FShaderParameter& parameter, FLOAT value)
{
    if (!parameter.IsBound())
        return;
    std::fill_n(context->PixelShaderConstants[parameter.BaseIndex], 4, value);
    context->DirtyPixelConstants |= 0x8000000000000000ull >> (parameter.BaseIndex >> 2);
}

// the states the renderer names. each has a getter and an InitRHI of its own.
template class TStaticStateRHI<FSamplerStateRHIRef, RHICreateSamplerState, SF_Point, AM_Clamp, AM_Clamp, AM_Clamp>;   // 82515688, 82519d28
template class TStaticStateRHI<FSamplerStateRHIRef, RHICreateSamplerState, SF_Point, AM_Wrap, AM_Wrap, AM_Wrap>;      // 82519dc0, 8251a2d8
template class TStaticStateRHI<FSamplerStateRHIRef, RHICreateSamplerState, SF_Bilinear, AM_Wrap, AM_Wrap, AM_Wrap>;   // 82512130, 825122c0
template class TStaticStateRHI<FSamplerStateRHIRef, RHICreateSamplerState, SF_Bilinear, AM_Clamp, AM_Clamp, AM_Clamp>; // 825121f8, 82512358
template class TStaticStateRHI<FRasterizerStateRHIRef, RHICreateRasterizerState, FM_Solid, CM_None>;                  // 82521188, 825212e0
template class TStaticStateRHI<FRasterizerStateRHIRef, RHICreateRasterizerState, FM_Solid, CM_CW>;                    // 82493840, 82493b78
template class TStaticStateRHI<FDepthStateRHIRef, RHICreateDepthState, 0, CF_Always>;                                 // 825210c0, 82521250
template class TStaticStateRHI<FDepthStateRHIRef, RHICreateDepthState, 0, CF_LessEqual>;                              // 82493778, 82493ae8
template class TStaticStateRHI<FDepthStateRHIRef, RHICreateDepthState, 1, CF_LessEqual>;                              // 82555bc8, 825569f0
