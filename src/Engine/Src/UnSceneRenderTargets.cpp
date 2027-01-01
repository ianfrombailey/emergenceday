// surfaces the device draws to, the states it is given and copies between surfaces and textures.
#include "UnSceneRenderTargets.h"

#include "EngineXdk.h"

#include "UnParticle.h"
#include "UnParticleRender.h"

#include "UnBatchedElements.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnTerrainRender.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#if defined(__vita__)
namespace port::gfx {
bool IsOneScene(); // PortGfx.h
}
#endif

extern UBOOL GIsTiledScreenshot; // 82bfa0b8

FCommandContextRHI* GDirect3DDevice;
FRenderTargetsRHI GRenderTargets;
#if defined(__vita__)
INT GScreenWidth = 960;
INT GScreenHeight = 544;
#else
INT GScreenWidth = 1280;
INT GScreenHeight = 720;
#endif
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

// a part of 824a4d48
FRHISurface* RHICreateBackBufferSurface(DWORD sizeX, DWORD sizeY, DWORD deviceFormat)
{
    FSurfaceParameters parameters;
    parameters.Base = GetSurfaceBase(TEXT("DefaultBB"));
    return new FRHISurface(sizeX, sizeY, deviceFormat, parameters);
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
    // the shaders scale the colour and the copy to the texture takes it back, the surface itself has no bias
    FRHISurface* const surface = new FRHISurface(sizeX, sizeY, deviceFormat, parameters);
    if (deviceFormat == FormatFloatRGBA)
        parameters.ColorExpBias = 3;
    return {resolveTarget, surface, parameters};
}

void RHISetRenderTarget(FRHISurface* surface)
{
    GRenderTargets.RenderTarget = surface;
    GRenderTargets.Stamp++;
    if (surface)
        RHISetViewport({0, 0, surface->SizeX, surface->SizeY, 0.f, 1.f});
}
void RHISetDepthStencil(FRHISurface* surface) { GRenderTargets.DepthStencil = surface; }
void RHISetViewport(const FViewportRHI& viewport)
{
    GRenderTargets.Viewport = viewport;
    GRenderTargets.Stamp++;
    GRenderTargets.ViewportOffsetX = GRenderTargets.ViewportOffsetY = 0.f;
}
TRefCountPtr<FRHISurface> GBackBufferSurface;
FSurfaceRHIRef GSceneColorSurface, GSceneDepthSurface, GVelocitySurface, GShadowDepthSurface, GSceneColorRawSurface, GLightAttenuationSurface;
// 8238a598: a channel as it is after the way through eight bits
static FLOAT QuantizeChannel(FLOAT value)
{
    const FLOAT scaled = value * 255.f;
    return scaled >= 255.f ? 1.f : scaled > 0.f ? static_cast<INT>(scaled) / 255.f : 0.f;
}
// 8254f3d0: the console clears the stencil to 0 whatever is asked for
void RHIClear(FCommandContextRHI* context, UBOOL bClearColor, const FLinearColor& color, UBOOL bClearDepth, FLOAT depth, UBOOL bClearStencil, DWORD)
{
    const DWORD flags = (bClearColor ? DWORD(Clear_Color) : 0) | (bClearDepth ? DWORD(Clear_Depth) : 0) | (bClearStencil ? DWORD(Clear_Stencil) : 0);
    RHIClear(context, flags, 0, GInvertZ ? 1.f - depth : depth,
             {QuantizeChannel(color.R), QuantizeChannel(color.G), QuantizeChannel(color.B), QuantizeChannel(color.A)});
}
// a state of the device put in its place, with a new stamp when it is another one
template <class T>
static void SetState(FCommandContextRHI* context, T& state, const T& now)
{
    if (!std::memcmp(&state, &now, sizeof(T)))
        return;
    state = now;
    context->StateStamp++;
}
void RHISetColorWriteMask(FCommandContextRHI* context, DWORD mask) { SetState(context, context->ColorWriteMask, mask); }
void RHISetColorWriteEnable(FCommandContextRHI* context, UBOOL bEnable) { RHISetColorWriteMask(context, bEnable ? 0xf : 0); }
// 8254e848
void RHISetViewport(DWORD minX, DWORD minY, DWORD maxX, DWORD maxY)
{
    RHISetViewport({minX, minY, maxX - minX, maxY - minY, GInvertZ ? 1.f : 0.f, GInvertZ ? 0.f : 1.f});
}
// off in a tiled screenshot, the tiles do not know where they are in the picture
void RHISetScissorRect(FCommandContextRHI*, UBOOL bEnable, INT minX, INT minY, INT maxX, INT maxY)
{
    GRenderTargets.Stamp++;
    GRenderTargets.bScissorEnabled = bEnable && !GIsTiledScreenshot;
    if (GRenderTargets.bScissorEnabled) {
        GRenderTargets.ScissorRect[0] = minX;
        GRenderTargets.ScissorRect[1] = minY;
        GRenderTargets.ScissorRect[2] = maxX;
        GRenderTargets.ScissorRect[3] = maxY;
    }
}
// 8254ee20
void RHISetRenderTargets(FCommandContextRHI* context, const FSurfaceRHIRef& color, const FSurfaceRHIRef& depth)
{
    RHISetRenderTarget(color.Surface);
    RHISetDepthStencil(depth.Surface);
    if (color.Surface == GBackBufferSurface)
        RHISetViewport({0, 0, static_cast<DWORD>(GScreenWidth), static_cast<DWORD>(GScreenHeight), 0.f, 1.f});
    // only the depth in floating point is upside down
    constexpr DWORD FormatDepthFloat = 0x1a220197;
    GInvertZ = depth.Surface && depth.Surface->DeviceFormat == FormatDepthFloat;
    if (GInvertZ) {
        FViewportRHI viewport = GRenderTargets.Viewport;
        std::swap(viewport.MinZ, viewport.MaxZ);
        RHISetViewport(viewport);
    }
    for (auto& sampler : context->Samplers)
        sampler.Texture = nullptr;
    GCurrentColorExpBias = color.Parameters.ColorExpBias;
}

// the console's surfaces are smaller than the screen and are drawn tile by tile, here they hold all of it
static TRefCountPtr<FRHISurface> GMultiSampledDepth; // 82bfa9e0
static TRefCountPtr<FRHISurface> GMultiSampledColor; // 82bfa9f4

static UBOOL GDrawsIntoSceneColor;
static UBOOL GIsSceneColorReadEarly;
static UBOOL GIsInFirstCopy; // from the first pass's end to the resolve after the lights: whoever reads the picture now reads the first pass alone

UBOOL TargetsShareMemory()
{
#if defined(__vita__)
    static const UBOOL bShare = std::getenv("EDAY_CONSOLE_COPIES") != nullptr;
    return bShare;
#else
    return 1;
#endif
}
UBOOL IsOneSceneFrame()
{
#if defined(__vita__)
    static const UBOOL bOn = port::gfx::IsOneScene() && DrawsInFewScenes();
    return bOn;
#else
    return 0;
#endif
}
// (until a frame's final pass was met: nothing taken off, nothing scaled, the usual gamma)
static FLOAT GSceneCurve[6][4] = {{0.f, 0.f, 0.f, 1.f}, {1.f, 1.f, 1.f, 0.f}, {1.f, 1.f, 1.f, 1.f}, {0.f, 0.f, 0.f, 0.f}, {1.f, 1.f, 1.f, 1.f / 2.2f}, {0.f, 0.f, 0.f, 0.f}};
void KeepSceneCurve(const FLOAT (*values)[4])
{
    std::memcpy(GSceneCurve, values, sizeof(GSceneCurve));
    // for what a blend adds to the picture (the backend's CurveAdded): the level taken to lie under it, in the fourth number
    // of register 3, and what the curve makes of that level alone, in the fourth numbers of registers 1, 2 and 5.
    // EDAY_ONE_SCENE_UNDER=n: the level in hundredths (12)
    static const FLOAT under = (std::getenv("EDAY_ONE_SCENE_UNDER") ? static_cast<FLOAT>(std::atoi(std::getenv("EDAY_ONE_SCENE_UNDER"))) : 12.f) * 0.01f;
    const FLOAT (*c)[4] = values;
    FLOAT curved[3], result[3];
    for (INT i = 0; i < 3; i++)
        curved[i] = std::pow(std::max(std::clamp(under - c[0][i], 0.f, 1.f) * c[1][i], 1.e-30f), c[2][i]);
    const FLOAT grey = curved[0] * c[3][0] + curved[1] * c[3][1] + curved[2] * c[3][2];
    for (INT i = 0; i < 3; i++)
        result[i] = std::pow(std::max(std::clamp((curved[i] * c[0][3] + grey + c[5][i]) * c[4][i], 0.f, 1.f), 1.e-30f), c[4][3]);
    GSceneCurve[3][3] = under;
    GSceneCurve[1][3] = result[0];
    GSceneCurve[2][3] = result[1];
    GSceneCurve[5][3] = result[2];
}
const FLOAT (*GetSceneCurve())[4] { return GSceneCurve; }
void SetSceneCurve(FCommandContextRHI* context)
{
    constexpr INT first = 250; // xenos::CurveRegister
    FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, first, GSceneCurve[0], 6);
}

UBOOL DrawsInFewScenes()
{
#if defined(__vita__)
    static const UBOOL bConsole = std::getenv("EDAY_CONSOLE_SCENES") != nullptr;
    return !bConsole;
#else
    return 0;
#endif
}
UBOOL KeepsEffect([[maybe_unused]] const char* name)
{
#if defined(__vita__)
    static const char* const kept = std::getenv("EDAY_KEEP_EFFECTS");
    return kept && (std::strstr(kept, "all") || std::strstr(kept, name));
#else
    return 1;
#endif
}
UBOOL IsMomentFxOn()
{
#if defined(__vita__)
    static const UBOOL bOn = !std::getenv("EDAY_MOMENT_FX") || std::atoi(std::getenv("EDAY_MOMENT_FX")) != 0;
    return bOn;
#else
    return 0;
#endif
}
static UBOOL GIsMomentOverride;
void NoteMomentOverride(UBOOL bActive) { GIsMomentOverride = bActive; }
UBOOL IsMomentOverride() { return GIsMomentOverride; }
FLOAT GetDetailBias()
{
#if defined(__vita__)
    static const FLOAT bias = std::getenv("EDAY_LOD_BIAS") ? std::max(static_cast<FLOAT>(std::atof(std::getenv("EDAY_LOD_BIAS"))), 0.25f) : 2.f;
    return bias;
#else
    return 1.f;
#endif
}
UBOOL GathersThisFrame()
{
#if defined(__vita__)
    // (off unless asked for: the picture came out white in play with it, the small picture does not outlast a frame as it is)
    static const UBOOL bSecond = std::getenv("EDAY_GATHER_EVERY_SECOND") != nullptr;
    static DWORD frames;
    return !bSecond || (frames++ & 1) == 0;
#else
    return 1;
#endif
}
UBOOL DrawsIntoSceneColor() { return GDrawsIntoSceneColor; }
// port: the frames since something read the scene's colour ahead of its lights. a copy after the first pass costs the picture
// brought back for whatever is drawn on (4 MB, and a scene more): it is made only while it is needed, and one read
// long ago does not make it for good
static DWORD GFramesSinceEarlyRead;
static UBOOL GSceneColorWaits;
static DWORD GFramesReadBetween;
void NoteSceneColorWaits(UBOOL bWaits) { GSceneColorWaits = bWaits; }
UBOOL IsSceneColorReadBetween() { return GFramesReadBetween != 0 && GFramesReadBetween-- != 0; }
static DWORD GGroupsReadScene;
void NoteTranslucentSceneRead(FShader* shader)
{
    GGroupsReadScene = 60;
    static INT told;
    if (told++ < 12)
        GLog->Logf(TEXT("a translucent thing reads the scene by %s: it is copied before the translucent things while that goes on"), shader->GetTypeName() ? shader->GetTypeName() : TEXT("a shader"));
}
// (asked once for each depth group of a frame)
UBOOL IsSceneReadByTranslucent() { return GGroupsReadScene != 0 && GGroupsReadScene-- != 0; }
void NoteSceneColorRead(FShader* shader, INT sampler)
{
    if (GSceneColorWaits && Xdk::ReadsTexture(shader->GetPixelShader(), static_cast<DWORD>(sampler))) {
        GFramesReadBetween = 600;
        static INT told;
        if (told++ < 12)
            GLog->Logf(TEXT("scene colour read between the groups by %s: copied after each for 600 frames"), shader->GetTypeName() ? shader->GetTypeName() : TEXT("a shader"));
    }
    // (many shaders name the picture among their parameters and never read it)
    if (!GIsInFirstCopy || !Xdk::ReadsTexture(shader->GetPixelShader(), static_cast<DWORD>(sampler)))
        return;
    GFramesSinceEarlyRead = 0;
    if (GIsSceneColorReadEarly)
        return;
    // it needs the picture without lights: from the next frame on it is made again
    GIsSceneColorReadEarly = 1;
    static INT told;
    if (told++ < 12)
        GLog->Logf(TEXT("scene colour read before the lights are done by %s: copied after the first pass while that goes on"), shader->GetTypeName() ? shader->GetTypeName() : TEXT("a shader"));
}
void NoteLightsDone() { GIsInFirstCopy = 0; }
void NoteSceneColorResolved()
{
    GIsInFirstCopy = 0;
}

void RHIBeginMultiSampledDepthPass(DWORD sizeX, DWORD sizeY)
{
    if (GIsSceneColorReadEarly && ++GFramesSinceEarlyRead > 60)
        GIsSceneColorReadEarly = 0;
    GDrawsIntoSceneColor = !TargetsShareMemory() && !GIsSceneColorReadEarly;
    if (GDrawsIntoSceneColor) {
        GMultiSampledColor = GSceneColorSurface.Surface;
        if (!GMultiSampledDepth || GMultiSampledDepth->SizeX != sizeX || GMultiSampledDepth->SizeY != sizeY) {
            constexpr DWORD FormatDepthFloat = 0x1a220197;
            GMultiSampledDepth = new FRHISurface(sizeX, sizeY, FormatDepthFloat, FSurfaceParameters());
            GMultiSampledDepth->MultiSampleType = 1;
        }
    } else if (!GMultiSampledColor || GMultiSampledColor == GSceneColorSurface.Surface || GMultiSampledColor->SizeX != sizeX || GMultiSampledColor->SizeY != sizeY) {
        constexpr DWORD FormatDepthFloat = 0x1a220197, twoSamples = 1;
        GMultiSampledDepth = new FRHISurface(sizeX, sizeY, FormatDepthFloat, FSurfaceParameters());
        GMultiSampledColor = new FRHISurface(sizeX, sizeY, FormatFloatRGBA, FSurfaceParameters());
        GMultiSampledDepth->MultiSampleType = GMultiSampledColor->MultiSampleType = twoSamples;
    }
    RHISetDepthStencil(GMultiSampledDepth);
    RHISetRenderTarget(GMultiSampledColor);
    GInvertZ = 1;
    GCurrentColorExpBias = 3;
    for (auto& sampler : GDirect3DDevice->Samplers)
        sampler.Texture = nullptr;
}
// the depth of the occluders stays
void RHIBeginMultiSampledRendering()
{
    RHISetRenderTarget(GMultiSampledColor);
    RHIAddSampleOffset();
    RHIClear(GDirect3DDevice, Clear_Color, 0, 0.f, FLinearColor{0.f, 0.f, 0.f, 0.f});
}
void RHIAddSampleOffset()
{
    GRenderTargets.Stamp++;
    GRenderTargets.ViewportOffsetX += -0.25f; // 82bb6b68
    GRenderTargets.ViewportOffsetY += 0.25f;  // 82bb6b7c
}
void RHIEndMultiSampledRendering(const FTexture2DRHIRef& depthTexture, const FTexture2DRHIRef& colorTexture)
{
    constexpr DWORD minusThree = 0x3d; // the exponent bias of the colour, in 6 bits
    GIsInFirstCopy = 1;
    if (!GDrawsIntoSceneColor)
        DeviceResolve(Resolve_RenderTarget0 | minusThree << Resolve_ExponentBiasShift, nullptr, colorTexture, nullptr, 0);
    DeviceResolve(Resolve_DepthStencil | Resolve_Fragment0, nullptr, depthTexture, nullptr, 0);
}
void RHIRestoreDepth(const FTexture2DRHIRef& depthTexture)
{
    // a little farther away, so that what is drawn again passes the test
    Xdk::WriteDepth(GRenderTargets.DepthStencil, depthTexture, -0.000001f);
}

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
void RHISetBlendState(FCommandContextRHI* context, const FRHIBlendState* state) { SetState(context, context->BlendState, *state); }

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
    FRHIDepthState now = *state;
    now.ZEnable = state->ZEnable && GRenderTargets.DepthStencil;
    now.ZFunc = InvertCompare(state->ZFunc);
    SetState(context, context->DepthState, now);
}
// 8254ebc8
void RHIBeginHiStencilRecord(FCommandContextRHI* context) { context->HiStencil = FCommandContextRHI::HS_Record; }
void RHIBeginHiStencilPlayback(FCommandContextRHI* context) { context->HiStencil = FCommandContextRHI::HS_Playback; }
void RHIEndHiStencil(FCommandContextRHI* context) { context->HiStencil = FCommandContextRHI::HS_Off; }
void RHISetStencilState(FCommandContextRHI* context, const FRHIStencilState* state)
{
    FRHIStencilState now = *state;
    now.StencilEnable = state->StencilEnable && GRenderTargets.DepthStencil;
    SetState(context, context->StencilState, now);
}
// 8254e7a0
void RHISetRasterizerState(FCommandContextRHI* context, const FRHIRasterizerState* state)
{
    FRHIRasterizerState now = *state;
    if (GInvertZ) {
        now.DepthBias = -state->DepthBias;
        now.SlopeScaleDepthBias = -state->SlopeScaleDepthBias;
    }
    SetState(context, context->RasterizerState, now);
}
// 8254e9e0
void RHISetSamplerState(FCommandContextRHI* context, FRHIPixelShader*, INT index, const FRHISamplerState* state, const FRHITexture* texture)
{
    FCommandContextRHI::FSampler& sampler = context->Samplers[index];
    sampler.Texture = texture;
    if (std::memcmp(&sampler.State, state, sizeof(sampler.State))) {
        sampler.State = *state;
        context->ChangedSamplers |= 1u << index;
    }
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
    context->Declaration = state->Declaration;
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
    case PT_RectList: return 8;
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
    case PT_RectList: return numPrimitives * 3;
    default: return 0;
    }
}
INT GMaxImmediateBytes = 0x64000; // 82bb6b48
// 8254f168
void RHIDrawPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT numPrimitives, const void* vertices, INT stride)
{
    const INT count = GetVertexCount(type, numPrimitives);
    if (count * stride > GMaxImmediateBytes)
        return;
    Xdk::DrawImmediateVertices(context, GetDevicePrimitiveType(type), count, vertices, stride);
}
INT GMaxImmediateIndexBytes = 0x64000; // 82bb6b4c
// 8254f2b0
void RHIDrawIndexedPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT minVertex, INT numVertices, INT numPrimitives, const void* indices,
                               INT indexStride, const void* vertices, INT vertexStride)
{
    const INT count = GetVertexCount(type, numPrimitives);
    if (count * indexStride > GMaxImmediateIndexBytes || numVertices * vertexStride > GMaxImmediateBytes)
        return;
    Xdk::DrawImmediateIndexedVertices(context, GetDevicePrimitiveType(type), minVertex, numVertices, count, indices, indexStride,
                                      static_cast<const BYTE*>(vertices) + minVertex * vertexStride, vertexStride);
}
// 8257bd98: the same registers as with a state object
void RHISetRasterizerStateImmediate(FCommandContextRHI* context, const FRasterizerStateInitializerRHI& initializer)
{
    // (every mesh comes here, on two threads: a state of the call's own, not one from the heap for each)
    FRHIRasterizerState made;
    FillRasterizerState(made, initializer);
    RHISetRasterizerState(context, &made);
}
void RHIDrawPrimitive(FCommandContextRHI* context, EPrimitiveType type, INT firstVertex, INT numPrimitives)
{
    Xdk::DrawVertices(context, GetDevicePrimitiveType(type), firstVertex, GetVertexCount(type, numPrimitives));
}
void RHIDrawIndexedPrimitive(FCommandContextRHI* context, const FIndexBuffer* indices, EPrimitiveType type, INT firstIndex, INT numPrimitives)
{
#if defined(__vita__)
    const INT baseVertex = indices->GetBaseVertex(firstIndex);
#else
    constexpr INT baseVertex = 0;
#endif
    Xdk::DrawIndexedVertices(context, static_cast<const FRHIBuffer*>(indices->IndexBufferRHI), GetDevicePrimitiveType(type), firstIndex,
                             GetVertexCount(type, numPrimitives), baseVertex);
}
// a part of 825c3f88
template <class VertexType, class DataType>
static void DrawSprites(FCommandContextRHI* context, const DataType& data, const TArray<FParticleOrder>* order)
{
    INT count = data.ActiveParticles;
    if (data.MaxDrawCount >= 0 && data.MaxDrawCount < count)
        count = data.MaxDrawCount;
    if (count * 4 * static_cast<INT>(sizeof(VertexType)) > GMaxImmediateBytes)
        return;
    static std::vector<VertexType> vertices; // only the rendering thread draws
    vertices.resize(count * 4);
    data.FillVertices(vertices.data(), nullptr, order);
    Xdk::DrawImmediateVertices(context, GetDevicePrimitiveType(PT_QuadList), count * 4, vertices.data(), sizeof(VertexType));
}
void RHIDrawSprites(FCommandContextRHI* context, const FDynamicSpriteEmitterData& data, const TArray<FParticleOrder>* order)
{
    DrawSprites<FParticleSpriteVertex>(context, data, order);
}
void RHIDrawSprites(FCommandContextRHI* context, const FDynamicSubUVEmitterData& data, const TArray<FParticleOrder>* order)
{
    DrawSprites<FParticleSpriteSubUVVertex>(context, data, order);
}

void SetPixelShaderValue(FCommandContextRHI* context, const FShaderParameter& parameter, FLOAT value)
{
    if (!parameter.IsBound())
        return;
    const FLOAT values[4] = {value, value, value, value};
    FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, parameter.BaseIndex, values, 1);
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
