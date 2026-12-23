// the device functions the renderer uses.
#include "EngineClasses.h"
#include "UnRHI.h"

FPixelFormatInfo GPixelFormats[NumPixelFormats] = {
    {TEXT("unknown"), 0, 0, 0, 0, 0, 0, 0, 0},
    {TEXT("A32B32G32R32F"), 1, 1, 1, 16, 4, 0, 0, 1},
    {TEXT("A8R8G8B8"), 1, 1, 1, 4, 4, 0, 0, 1},
    {TEXT("G8"), 1, 1, 1, 1, 1, 0, 0, 1},
    {TEXT("G16"), 1, 1, 1, 2, 1, 0, 0, 1},
    {TEXT("DXT1"), 4, 4, 1, 8, 3, 0, 0, 1},
    {TEXT("DXT3"), 4, 4, 1, 16, 4, 0, 0, 1},
    {TEXT("DXT5"), 4, 4, 1, 16, 4, 0, 0, 1},
    {TEXT("UYVY"), 2, 1, 1, 4, 4, 0, 0, 0},
    {TEXT("FloatRGB"), 1, 1, 1, 0, 3, 0, 0, 0},
    {TEXT("FloatRGBA"), 1, 1, 1, 0, 4, 0, 0, 0},
    {TEXT("DepthStencil"), 1, 1, 1, 0, 1, 0, 0, 0},
    {TEXT("ShadowDepth"), 1, 1, 1, 0, 1, 0, 0, 0},
    {TEXT("R32F"), 1, 1, 1, 4, 1, 0, 0, 1},
    {TEXT("FloatRGBA_FUll"), 1, 1, 1, 0, 4, 0, 0, 0},
    {TEXT("G16R16"), 1, 1, 1, 4, 2, 0, 0, 1},
    {TEXT("G16R16F"), 1, 1, 1, 4, 2, 0, 0, 1},
    {TEXT("G32R32F"), 1, 1, 1, 8, 2, 0, 0, 1},
    {TEXT("A2B10G10R10"), 1, 1, 1, 4, 4, 0, 0, 1},
};

FTexture2DRHIRef RHICreateTexture2D(DWORD, DWORD, BYTE, DWORD, DWORD) { NOT_DECOMPILED(0x8257a9c8); }
void* RHILockTexture2D(FRHITexture2D*, DWORD, UBOOL, DWORD&) { NOT_DECOMPILED(0x8257ac98); }
void RHIUnlockTexture2D(FRHITexture2D*, DWORD) { NOT_DECOMPILED(0x8222e758); }
FTextureCubeRHIRef RHICreateTextureCube(DWORD, BYTE, DWORD, DWORD) { NOT_DECOMPILED(0x8257adb8); }
void* RHILockTextureCubeFace(FRHITextureCube*, DWORD, DWORD, UBOOL, DWORD&) { NOT_DECOMPILED(0x8257b080); }
void RHIUnlockTextureCubeFace(FRHITextureCube*, DWORD, DWORD) { NOT_DECOMPILED(0x8222e758); }
FSamplerStateRHIRef RHICreateSamplerState(const FSamplerStateInitializer&) { NOT_DECOMPILED(0x8257baa8); }
void* RHIGetTexture2DMipAddress(FRHITexture2D*, DWORD) { NOT_DECOMPILED(0x8221f8b0); }
