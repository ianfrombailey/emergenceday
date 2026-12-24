// the world drawn with more than one sample for each pixel. the picture does not fit the memory of the graphics chip then,
// so it is drawn in tiles that are copied to the textures one after another.
#include "EngineXdk.h"
#include "UnSceneRenderTargets.h"
#include "UnVertexFactory.h"

#include <algorithm>
#include <cstring>

INT GTilingMode = 1; // two tiles with two samples
INT GUseTiledRendering = 1;

namespace {

constexpr INT NumTilingModes = 5;
constexpr INT MaxTiles = 3;
constexpr DWORD FormatDepthFloat = 0x1a220197;
constexpr DWORD FormatFloatRGBA = 0x1a2201bf;
constexpr DWORD EdramTileBytes = 5120;

constexpr Xdk::FTileRect TileRects[NumTilingModes][MaxTiles] = { // 82083728
    {{0, 0, 1280, 256}, {0, 256, 1280, 512}, {0, 512, 1280, 720}},
    {{0, 0, 1280, 512}, {0, 512, 1280, 720}},
    {{0, 0, 1280, 384}, {0, 384, 1280, 720}},
    {{0, 0, 1280, 256}, {0, 256, 1280, 512}, {0, 512, 1280, 720}},
    {{0, 0, 1280, 720}},
};
constexpr DWORD MultiSampleTypes[NumTilingModes] = {2, 1, 1, 1, 0}; // 82083818: 1, 2 and 4 samples
constexpr INT TileCounts[NumTilingModes] = {3, 2, 2, 3, 1};         // 82bb6b90
constexpr UBOOL HasDepthPass[NumTilingModes] = {0, 1, 1, 1, 1};     // 82bb6ba4
constexpr FLOAT SampleOffsetX[NumTilingModes] = {-0.125f, -0.25f, -0.25f, -0.25f, 0.f}; // 82bb6b68
constexpr FLOAT SampleOffsetY[NumTilingModes] = {-0.125f, 0.25f, 0.25f, 0.25f, 0.f};    // 82bb6b7c

UBOOL AreSurfacesMade;                                        // 82c0ec68
TRefCountPtr<FRHISurface> TileDepth[NumTilingModes];          // 82bfa9e0
TRefCountPtr<FRHISurface> TileColor[NumTilingModes];          // 82bfa9f4, behind the depth
TRefCountPtr<FRHISurface> LastTileDepth[NumTilingModes];      // 82bfaa08, of the size of the last tile

FRHISurface* MakeSurface(DWORD sizeX, DWORD sizeY, DWORD deviceFormat, DWORD multiSampleType, DWORD base)
{
    FSurfaceParameters parameters;
    parameters.Base = base;
    FRHISurface* const surface = new FRHISurface(sizeX, sizeY, deviceFormat, parameters);
    surface->MultiSampleType = multiSampleType;
    return surface;
}
// what the surface takes in the memory of the chip, in tiles of 80 by 16 samples with 4 bytes
DWORD GetSurfaceTiles(const FRHISurface& surface)
{
    const DWORD samplesX = surface.SizeX * (surface.MultiSampleType == 2 ? 2 : 1);
    const DWORD samplesY = surface.SizeY * (surface.MultiSampleType ? 2 : 1);
    return (samplesX + 79) / 80 * 80 * ((samplesY + 15) & ~15u) * 4 / EdramTileBytes;
}

const char RestoreVertexShader[] = // 8212f170
    "float4 Main(float4 Pos : POSITION0, out float2 OutTex : TEXCOORD0) : POSITION\n"
    "{\n"
    "    OutTex = Pos.xy;\n"
    "    return float4(2.0f * Pos.x - 1.0f, 1.0f - 2.0 * Pos.y, 0.0f, 1.0f);\n"
    "}\n";
const char RestorePixelShader[] = // 8212f230
    "sampler DepthTex : register(s0);\n"
    "float Main(float2 Tex : TEXCOORD, out float4 Dummy : COLOR0) : DEPTH0\n"
    "{\n"
    "    Dummy = 0;\n"
    "    return tex2D(DepthTex, Tex.xy).x-0.000001;\n"
    "}\n";

}

// 8254f4c0: the surfaces of all modes, made once
void RHIBeginTiledDepthPass()
{
    if (AreSurfacesMade)
        return;
    AreSurfacesMade = 1;
    for (INT mode = 0; mode < NumTilingModes; mode++) {
        INT sizeX = 0;
        INT sizeY = 0;
        for (INT i = 0; i < TileCounts[mode]; i++) {
            sizeX = std::max(sizeX, TileRects[mode][i].X2 - TileRects[mode][i].X1);
            sizeY = std::max(sizeY, TileRects[mode][i].Y2 - TileRects[mode][i].Y1);
        }
        const DWORD samples = MultiSampleTypes[mode];
        TileDepth[mode] = MakeSurface(sizeX, sizeY, FormatDepthFloat, samples, 0);
        if (HasDepthPass[mode]) {
            // the size of the last tile is that of its lower right corner
            const Xdk::FTileRect& last = TileRects[mode][TileCounts[mode] - 1];
            LastTileDepth[mode] = MakeSurface(last.X2, last.Y2, FormatDepthFloat, samples, 0);
        } else {
            LastTileDepth[mode] = TileDepth[mode];
        }
        TileColor[mode] = MakeSurface(sizeX, sizeY, FormatFloatRGBA, samples, GetSurfaceTiles(*TileDepth[mode]));
    }
}

// 8254f680
void RHIBeginTiledRendering()
{
    RHIBeginTiledDepthPass();
    const INT mode = GTilingMode;
    RHISetDepthStencil(TileDepth[mode]);
    RHISetRenderTarget(TileColor[mode]);
    GInvertZ = 1;
    Xdk::BeginTiling(HasDepthPass[mode] ? Xdk::TilingOnePassDepth : 0, TileCounts[mode], TileRects[mode], nullptr, 0.f, 0);
    GRenderTargets.ViewportOffsetX += SampleOffsetX[mode];
    GRenderTargets.ViewportOffsetY += SampleOffsetY[mode];
    if (HasDepthPass[mode])
        Xdk::BeginTilingDepthPass();
    RHIClear(GDirect3DDevice, Clear_Color, 0, 0.f, FLinearColor{0.f, 0.f, 0.f, 0.f});
    Xdk::SetPredication(0);
}

// 8254f850: each tile goes to its place in the textures, and its surfaces are cleared for the next one
void RHIEndTiledRendering(const FTexture2DRHIRef& depthTexture, const FTexture2DRHIRef& colorTexture)
{
    const INT mode = GTilingMode;
    for (INT i = 0; i < TileCounts[mode]; i++) {
        Xdk::SetPredication(2u << (i * 2));
        const Xdk::FTileRect& tile = TileRects[mode][i];
        const FDeviceRect rect{tile.X1, tile.Y1, tile.X2, tile.Y2};
        constexpr DWORD minusThree = 0x3d; // the exponent bias of the colour, in 6 bits
        DeviceResolve(Resolve_RenderTarget0 | Resolve_ClearRenderTarget | minusThree << Resolve_ExponentBiasShift, &rect, colorTexture.Reference, &rect, 0);
        DeviceResolve(Resolve_DepthStencil | Resolve_Fragment0 | Resolve_ClearDepthStencil, &rect, depthTexture.Reference, &rect, 0);
    }
    Xdk::SetPredication(0);
    Xdk::EndTiling();
}

// 8254f9e0: draws the depth of the texture over the whole surface
void RHIRestoreTiledDepth(const FTexture2DRHIRef& depthTexture)
{
    static FBoundShaderStateRHIRef state;           // 82c0ec6c to 82c0ec78
    static FVertexDeclarationRHIRef declaration;
    static FVertexShaderRHIRef vertexShader;
    static FPixelShaderRHIRef pixelShader;
    if (!state) {
        const FVertexElement elements[] = {{0, 0, VET_Float4, VEU_Position, 0}};
        declaration = RHICreateVertexDeclaration(elements, 1);
        TArray<BYTE> code;
        Xdk::CompileShader(RestoreVertexShader, "vs_3_0", code);
        vertexShader = new FRHIVertexShader(code);
        code.Empty();
        Xdk::CompileShader(RestorePixelShader, "ps_3_0", code);
        pixelShader = new FRHIPixelShader(code);
        const DWORD strides[MaxVertexElementCount] = {4 * sizeof(FLOAT)};
        state = RHICreateBoundShaderState(declaration, strides, vertexShader, pixelShader);
    }
    RHIClear(GDirect3DDevice, 0, FLinearColor{0.f, 0.f, 0.f, 1.f}, 0, 1.f, 1, 0);

    FCommandContextRHI& context = *GDirect3DDevice;
    const FRHIDepthState oldDepth = context.DepthState;
    const FRHIRasterizerState oldRasterizer = context.RasterizerState;
    const DWORD oldMask = context.ColorWriteMask;
    const UBOOL oldOffset = GRenderTargets.bHalfPixelOffset;

    GRenderTargets.bHalfPixelOffset = 1;
    context.ColorWriteMask = 0;
    constexpr DWORD compareAlways = 7;
    context.DepthState.ZFunc = compareAlways;
    context.DepthState.ZWriteEnable = 1;
    context.DepthState.ZEnable = 1;
    context.RasterizerState.CullMode = 0;
    context.RasterizerState.DepthBias = 0.f;
    context.RasterizerState.SlopeScaleDepthBias = 0.f;
    RHISetBoundShaderState(GDirect3DDevice, state);
    context.Samplers[0].Texture = depthTexture.Reference;

    // a rectangle of three corners
    const FLOAT vertices[3][4] = {{0.f, 0.f, 0.f, 1.f}, {1.f, 0.f, 0.f, 1.f}, {0.f, 1.f, 0.f, 1.f}};
    RHIDrawPrimitiveUP(GDirect3DDevice, PT_RectList, 1, vertices, sizeof(vertices[0]));

    GRenderTargets.bHalfPixelOffset = oldOffset;
    context.ColorWriteMask = oldMask;
    context.DepthState = oldDepth;
    context.RasterizerState = oldRasterizer;
}

// moves the picture so that it fits the samples of the surface
void RHIAddSampleOffset()
{
    if (!GUseTiledRendering)
        return;
    GRenderTargets.ViewportOffsetX += SampleOffsetX[GTilingMode];
    GRenderTargets.ViewportOffsetY += SampleOffsetY[GTilingMode];
}
