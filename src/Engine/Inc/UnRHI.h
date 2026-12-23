// what the renderer asks of the device. each resource counts its references, the last one gives it back.
#pragma once

#include "UnTemplate.h"

class FRHIResource {
public:
    INT NumRefs = 0;

    virtual ~FRHIResource() = default;
    void AddRef() { NumRefs++; }
    void Release()
    {
        if (--NumRefs == 0)
            delete this;
    }
};
struct FRHITexture : FRHIResource {};
struct FRHITexture2D : FRHITexture {
    void* Resource = nullptr; // 0x08, of the device
    DWORD Flags = 0;          // 0x14
};
struct FRHITextureCube : FRHITexture {
    void* Resource = nullptr; // 0x08
    DWORD Flags = 0;          // 0x14
};
struct FRHISamplerState : FRHIResource {};
struct FRHISurface : FRHIResource {};

using FTextureRHIRef = TRefCountPtr<FRHITexture>;
using FTexture2DRHIRef = TRefCountPtr<FRHITexture2D>;
using FTextureCubeRHIRef = TRefCountPtr<FRHITextureCube>;
using FSamplerStateRHIRef = TRefCountPtr<FRHISamplerState>;

enum ETextureCreateFlags : DWORD {
    TexCreate_SRGB = 1,
    TexCreate_ResolveTargetable = 2, // has no mip tail and lies in memory of its own
};
enum ESamplerFilter { SF_Point, SF_Bilinear, SF_Trilinear };
enum ESamplerAddressMode { AM_Wrap, AM_Clamp, AM_Mirror };
struct FSamplerStateInitializer {
    ESamplerFilter Filter;
    ESamplerAddressMode AddressU;
    ESamplerAddressMode AddressV;
    ESamplerAddressMode AddressW;
};

FTexture2DRHIRef RHICreateTexture2D(DWORD sizeX, DWORD sizeY, BYTE format, DWORD numMips, DWORD flags); // 8257a9c8
void* RHILockTexture2D(FRHITexture2D* texture, DWORD mip, UBOOL write, DWORD& stride);                   // 8257ac98
void RHIUnlockTexture2D(FRHITexture2D* texture, DWORD mip); // in each caller on the console: writes the cache back
FTextureCubeRHIRef RHICreateTextureCube(DWORD size, BYTE format, DWORD numMips, DWORD flags);            // 8257adb8
void* RHILockTextureCubeFace(FRHITextureCube* texture, DWORD face, DWORD mip, UBOOL write, DWORD& stride); // 8257b080
void RHIUnlockTextureCubeFace(FRHITextureCube* texture, DWORD face, DWORD mip);
FSamplerStateRHIRef RHICreateSamplerState(const FSamplerStateInitializer& initializer);                  // 8257baa8
// where a mip lies in the memory of a texture
void* RHIGetTexture2DMipAddress(FRHITexture2D* texture, DWORD mip);

// how the pixels of a format lie in memory (82bb7928, 0x24 bytes each)
struct FPixelFormatInfo {
    const TCHAR* Name;
    DWORD BlockSizeX;
    DWORD BlockSizeY;
    DWORD BlockSizeZ;
    DWORD BlockBytes;
    DWORD NumComponents;
    DWORD PlatformFormat; // set by the device
    DWORD Flags;
    UBOOL Supported;
};
constexpr INT NumPixelFormats = 19;
extern FPixelFormatInfo GPixelFormats[NumPixelFormats];

// the bytes of a picture of this size, counting whole blocks only
inline DWORD CalculateImageBytes(DWORD sizeX, DWORD sizeY, BYTE format)
{
    const FPixelFormatInfo& info = GPixelFormats[format];
    return sizeX / info.BlockSizeX * (sizeY / info.BlockSizeY) * info.BlockBytes;
}
