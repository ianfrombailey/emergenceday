// makes the device, its buffers and the formats of the pictures.
#include "EngineXdk.h"
#include "SystemSettings.h"
#include "UnConfig.h"
#include "UnRenderResource.h"
#include "UnSceneRenderTargets.h"
#include "UnSystem.h"

extern UBOOL GIsRHIInitialized; // 82bfa550
TRefCountPtr<FRHITexture2D> GFrontBufferTexture; // 82becb98
extern INT GMaxImmediateBytes;      // 82bb6b48
extern INT GMaxImmediateIndexBytes; // 82bb6b4c

// the buffer of the commands for the graphics chip
static INT RingBufferPrimarySize = 0x8000;      // 82bb7000
static INT RingBufferSecondarySize = 0x300000;  // 82bb7004
static INT RingBufferSegmentCount = 48;         // 82bb7008

static void SetFormat(INT format, DWORD deviceFormat, DWORD blockBytes = 0, UBOOL isSupported = 0)
{
    FPixelFormatInfo& info = GPixelFormats[format];
    info.PlatformFormat = deviceFormat;
    if (blockBytes)
        info.BlockBytes = blockBytes;
    if (isSupported)
        info.Supported = 1;
}

// 824a4d48
void RHIInit(UBOOL isHighDefinition)
{
    GScreenWidth = isHighDefinition ? 1280 : 960;
    GScreenHeight = 720;
    if (!isHighDefinition)
        GUseTiledRendering = 0;

    Xdk::FPresentParameters parameters{};
    parameters.BackBufferWidth = GScreenWidth;
    parameters.BackBufferHeight = GScreenHeight;
    parameters.BackBufferCount = 1;
    parameters.RingBufferPrimarySize = RingBufferPrimarySize;
    parameters.RingBufferSecondarySize = RingBufferSecondarySize;
    parameters.RingBufferSegmentCount = RingBufferSegmentCount;
    GDirect3DDevice = Xdk::CreateDevice(parameters);

    constexpr DWORD formatBackBuffer = 0x18280186;
    constexpr DWORD formatFrontBuffer = 0x28280106;
    GBackBufferSurface = RHICreateBackBufferSurface(GScreenWidth, GScreenHeight, formatBackBuffer);
    GFrontBufferTexture = RHICreateTexture2D(GScreenWidth, GScreenHeight, PF_A8R8G8B8, 1, TexCreate_ResolveTargetable);
    GFrontBufferTexture->DeviceFormat = formatFrontBuffer;
    RHISetRenderTarget(GBackBufferSurface);
    RHISetDepthStencil(nullptr);
    GRenderTargets.bHalfPixelOffset = 0;

    constexpr DWORD formatNone = 0xffffffff;
    SetFormat(PF_Unknown, formatNone);
    SetFormat(PF_A32B32G32R32F, 0x1a22aba6);
    SetFormat(PF_A8R8G8B8, 0x18280186);
    SetFormat(PF_G8, 0x28000102);
    SetFormat(PF_G16, formatNone);
    SetFormat(PF_DXT1, 0x1a200152);
    SetFormat(PF_DXT3, 0x1a200153);
    SetFormat(PF_DXT5, 0x1a200154);
    SetFormat(PF_UYVY, 0x1a20014c);
    SetFormat(PF_FloatRGB, 0x1a22ab60, 8, 1);
    SetFormat(PF_FloatRGBA, 0x1a22ab5d, 8, 1);
    SetFormat(PF_DepthStencil, 0x1a220197, 4);
    SetFormat(PF_ShadowDepth, 0x2da00196, 4);
    SetFormat(PF_R32F, 0x2da2aba4);
    SetFormat(PF_FloatRGBA_Full, 0x1a22ab5d, 8);
    SetFormat(PF_G16R16, 0x2d200199);
    SetFormat(PF_G16R16F, 0x2d22ab9c);
    SetFormat(PF_G32R32F, 0x2d22aba5);
    SetFormat(PF_A2B10G10R10, 0x1a2001b6);

    FRenderResource::InitAllRHI();
    RHIClear(GDirect3DDevice, Clear_Color, 0, 1.f, FLinearColor{0.f, 0.f, 0.f, 0.f});
    RHIPresent(1);
    GIsRHIInitialized = 1;
}

// 824a5208: the sizes the settings ask for
static void UpdateRingBuffer()
{
    if (!GConfig)
        return;
    UBOOL isChanged = 0;
    INT value = 0;
    if (GConfig->GetInt(TEXT("XeD3D"), TEXT("RBPrimarySize"), value, GEngineIni) == 1 && !((value - 1) & value) && RingBufferPrimarySize != value) {
        RingBufferPrimarySize = value;
        isChanged = 1;
    }
    if (GConfig->GetInt(TEXT("XeD3D"), TEXT("RBSecondarySize"), value, GEngineIni) == 1 && RingBufferSecondarySize != value) {
        RingBufferSecondarySize = value;
        isChanged = 1;
    }
    if (GConfig->GetInt(TEXT("XeD3D"), TEXT("RBSegmentCount"), value, GEngineIni) == 1 && RingBufferSegmentCount != value) {
        RingBufferSegmentCount = value;
        isChanged = 1;
    }
    if (!isChanged || (RingBufferPrimarySize > 0 && ((RingBufferPrimarySize - 1) & RingBufferPrimarySize)))
        return;
    RingBufferPrimarySize = (RingBufferPrimarySize + 31) & ~31;
    RingBufferSecondarySize = (RingBufferSecondarySize + 31) & ~31;
    Xdk::SetRingBufferParameters(RingBufferPrimarySize, RingBufferSecondarySize, RingBufferSegmentCount);
}
// the part of 8245d248 that belongs to the device
void RHIReadSettings()
{
    if (GConfig) {
        INT value = 0;
        if (GConfig->GetInt(TEXT("XeD3D"), TEXT("DrawUPVertexCheckCount"), value, GEngineIni) == 1)
            GMaxImmediateBytes = value;
        if (GConfig->GetInt(TEXT("XeD3D"), TEXT("DrawUPIndexCheckCount"), value, GEngineIni) == 1)
            GMaxImmediateIndexBytes = value;
    }
    UpdateRingBuffer();
}
