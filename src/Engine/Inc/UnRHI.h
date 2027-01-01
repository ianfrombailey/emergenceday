// what the renderer asks of the device. each resource counts its references, the last one gives it back.
#pragma once

#include "UnTemplate.h"
#include "UnTextureMemory.h"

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
// a picture with its mips, whole faces one after another, tiled and big endian as in the files. the small mips are packed into one
// block of 32 by 32.
struct FRHITexture;
// a block that several textures lie in, one at a time has its picture there. it knows them until the block is free. (0x20 bytes)
struct FRHISharedMemory : FRHIResource {
    TArray<const FRHITexture*> Textures; // 0x04
    BYTE* Memory = nullptr;              // 0x10
    DWORD Size = 0;                      // 0x14

    ~FRHISharedMemory() override;
};
struct FRHITexture : FRHIResource {
    // a mip in its tiles, or its place in the tile that the small mips share. all in blocks of the format.
    struct FMip {
        BYTE* Tiles;
        DWORD Pitch;
        DWORD BlockX, BlockY;
    };
    DWORD SizeX = 0;
    DWORD SizeY = 0;
    DWORD NumMips = 0;
    DWORD NumFaces = 1;
    DWORD DeviceFormat = 0;
    BYTE Format = 0;
    DWORD Flags = 0; // 0x14
    BYTE* Memory = nullptr;                 // 0x0c
    ETextureMemory MemorySource = TM_Pool;  // in 0x14
    TRefCountPtr<FRHISharedMemory> SharedMemory; // 0x18

    // what the device made of the memory, and the generation it was made from. a write to the memory starts a new one.
    mutable void* DeviceTexture = nullptr;
    mutable DWORD DeviceGeneration = 0;
    DWORD Generation = 1;
    UBOOL bIsLockedToRead = 0;
    // set when the memory holds the device's own layout. a mip that is written waits in its tiles until the unlock converts it.
    UBOOL bHasDeviceLayout = 0;
    static constexpr DWORD MaxMips = 14;
    BYTE* WrittenMips[MaxMips] = {};

    ~FRHITexture() override; // 8257b560

    void Create(DWORD sizeX, DWORD sizeY, BYTE format, DWORD numMips, DWORD flags, DWORD numFaces, FRHISharedMemory* shared = nullptr);
    // where a mip of a face starts and the bytes of a row of blocks
    BYTE* GetMip(DWORD face, DWORD mip, DWORD& stride);
    FMip GetMipTiles(DWORD face, DWORD mip) const;
};
struct FRHITexture2D : FRHITexture {};
struct FRHITextureCube : FRHITexture {};
struct FRHISamplerState : FRHIResource {
    DWORD MagFilter = 0; // 0x04
    DWORD MinFilter = 0; // 0x08, 4 is anisotropic
    DWORD MipFilter = 0; // 0x0c
    DWORD AddressU = 0;  // 0x10
    DWORD AddressV = 0;  // 0x14
    DWORD AddressW = 0;  // 0x18
};
// the states hold what the registers of the device take
struct FRHIBlendState : FRHIResource {
    UBOOL AlphaBlendEnable = 0;         // 0x04
    DWORD BlendOp = 0;                  // 0x08
    DWORD SrcBlend = 0;                 // 0x0c
    DWORD DestBlend = 0;                // 0x10
    UBOOL SeparateAlphaBlendEnable = 0; // 0x14
    DWORD BlendOpAlpha = 0;             // 0x18
    DWORD SrcBlendAlpha = 0;            // 0x1c
    DWORD DestBlendAlpha = 0;           // 0x20
    UBOOL AlphaTestEnable = 0;          // 0x24
    DWORD AlphaFunc = 0;                // 0x28
    DWORD AlphaRef = 0;                 // 0x2c
};
struct FRHIDepthState : FRHIResource {
    UBOOL ZEnable = 0;      // 0x04
    UBOOL ZWriteEnable = 0; // 0x08
    DWORD ZFunc = 0;        // 0x0c
};
struct FRHIStencilState : FRHIResource {
    UBOOL StencilEnable = 0;      // 0x04
    UBOOL TwoSidedEnable = 0;     // 0x08
    DWORD StencilFunc = 0;        // 0x0c
    DWORD StencilFail = 0;        // 0x10
    DWORD StencilZFail = 0;       // 0x14
    DWORD StencilPass = 0;        // 0x18
    DWORD BackStencilFunc = 0;    // 0x1c
    DWORD BackStencilFail = 0;    // 0x20
    DWORD BackStencilZFail = 0;   // 0x24
    DWORD BackStencilPass = 0;    // 0x28
    DWORD StencilReadMask = 0;    // 0x2c, the register takes 8 bits
    DWORD StencilWriteMask = 0;   // 0x30
    DWORD StencilRef = 0;         // 0x34
};
struct FRHIRasterizerState : FRHIResource {
    DWORD FillMode = 0;             // 0x04
    DWORD CullMode = 0;             // 0x08
    FLOAT DepthBias = 0.f;          // 0x0c
    FLOAT SlopeScaleDepthBias = 0.f; // 0x10
};

using FSharedMemoryRHIRef = TRefCountPtr<FRHISharedMemory>;
using FTextureRHIRef = TRefCountPtr<FRHITexture>;
using FTexture2DRHIRef = TRefCountPtr<FRHITexture2D>;
using FTextureCubeRHIRef = TRefCountPtr<FRHITextureCube>;
using FStencilStateRHIRef = TRefCountPtr<FRHIStencilState>;
using FSamplerStateRHIRef = TRefCountPtr<FRHISamplerState>;
using FBlendStateRHIRef = TRefCountPtr<FRHIBlendState>;
using FDepthStateRHIRef = TRefCountPtr<FRHIDepthState>;
using FRasterizerStateRHIRef = TRefCountPtr<FRHIRasterizerState>;

// where a surface lies in the memory of the graphics chip, in tiles of 5120 bytes
struct FSurfaceParameters {
    DWORD Base = 0;             // 0x00
    DWORD HierarchicalZBase = 0; // 0x04
    INT ColorExpBias = 0;       // 0x08, the values are divided by this power of two
    DWORD HiStencilFormat = 0;  // 0x0c
};
struct FRHISurface : FRHIResource {
    DWORD SizeX;
    DWORD SizeY;
    DWORD DeviceFormat;
    FSurfaceParameters Parameters;
    DWORD MultiSampleType = 0; // 0, 1 and 2 are 1, 2 and 4 samples for a pixel

    FRHISurface(DWORD sizeX, DWORD sizeY, DWORD deviceFormat, const FSurfaceParameters& parameters)
        : SizeX(sizeX), SizeY(sizeY), DeviceFormat(deviceFormat), Parameters(parameters) {}
    ~FRHISurface() override;

    void* DeviceTexture = nullptr; // shared by the surfaces that lie in the same place
};
// a surface and the texture it is copied to when it is done
struct FSurfaceRHIRef {
    TRefCountPtr<FRHISurface> Surface;      // 0x00
    FTexture2DRHIRef ResolveTarget2D;       // 0x04
    FTextureCubeRHIRef ResolveTargetCube;   // 0x08
    FSurfaceParameters Parameters;          // 0x0c

    FSurfaceRHIRef() = default;
    FSurfaceRHIRef(const FTexture2DRHIRef& target, FRHISurface* surface, const FSurfaceParameters& parameters); // 825a9f68
};
enum ETextureCreateFlags : DWORD {
    TexCreate_SRGB = 1,
    TexCreate_ResolveTargetable = 2, // has no mip tail and lies in memory of its own
    TexCreate_Linear = 4,            // rows of pixels in the byte order of the processor
    TexCreate_MayFail = 0x100,       // port: left without memory when there is none, the caller looks
};
enum ESamplerFilter { SF_Point, SF_Bilinear, SF_Trilinear };
enum ESamplerAddressMode { AM_Wrap, AM_Clamp, AM_Mirror };
struct FSamplerStateInitializer {
    ESamplerFilter Filter;
    ESamplerAddressMode AddressU;
    ESamplerAddressMode AddressV;
    ESamplerAddressMode AddressW;
};

enum ERasterizerFillMode { FM_Point, FM_Wireframe, FM_Solid };
enum ERasterizerCullMode { CM_None, CM_CW, CM_CCW };
struct FRasterizerStateInitializerRHI {
    ERasterizerFillMode FillMode = FM_Solid;
    ERasterizerCullMode CullMode = CM_None;
    FLOAT DepthBias = 0.f; // the console leaves it out
    FLOAT SlopeScaleDepthBias = 0.f;
};
enum ECompareFunction { CF_Less, CF_LessEqual, CF_Greater, CF_GreaterEqual, CF_Equal, CF_NotEqual, CF_Never, CF_Always };
struct FDepthStateInitializerRHI {
    UBOOL bEnableDepthWrite = 1;
    ECompareFunction DepthTest = CF_LessEqual;
};
enum EStencilOp { SO_Keep, SO_Zero, SO_Replace, SO_SaturatedIncrement, SO_SaturatedDecrement, SO_Invert, SO_Increment, SO_Decrement };
struct FStencilStateInitializerRHI {
    UBOOL bEnableFrontFaceStencil = 0;
    ECompareFunction FrontFaceStencilTest = CF_Always;
    EStencilOp FrontFaceStencilFailStencilOp = SO_Keep;
    EStencilOp FrontFaceDepthFailStencilOp = SO_Keep;
    EStencilOp FrontFacePassStencilOp = SO_Keep;
    UBOOL bEnableBackFaceStencil = 0;
    ECompareFunction BackFaceStencilTest = CF_Always;
    EStencilOp BackFaceStencilFailStencilOp = SO_Keep;
    EStencilOp BackFaceDepthFailStencilOp = SO_Keep;
    EStencilOp BackFacePassStencilOp = SO_Keep;
    DWORD StencilReadMask = 0xffffffff;
    DWORD StencilWriteMask = 0xffffffff;
    DWORD StencilRef = 0;
};
enum EBlendOperation { BO_Add, BO_Subtract, BO_Min, BO_Max };
enum EBlendFactor {
    BF_Zero, BF_One, BF_SourceColor, BF_InverseSourceColor, BF_SourceAlpha, BF_InverseSourceAlpha,
    BF_DestAlpha, BF_InverseDestAlpha, BF_DestColor, BF_InverseDestColor,
};
struct FBlendStateInitializerRHI {
    EBlendOperation ColorBlendOperation = BO_Add;
    EBlendFactor ColorSourceBlendFactor = BF_One;
    EBlendFactor ColorDestBlendFactor = BF_Zero;
    EBlendOperation AlphaBlendOperation = BO_Add;
    EBlendFactor AlphaSourceBlendFactor = BF_One;
    EBlendFactor AlphaDestBlendFactor = BF_Zero;
    ECompareFunction AlphaTest = CF_Always;
    BYTE AlphaRef = 255;
};
enum EPrimitiveType { PT_TriangleList, PT_TriangleFan, PT_TriangleStrip, PT_LineList, PT_QuadList, PT_RectList };

extern UBOOL GInvertZ; // 82bfa554, near is 1 and far 0 in the depth buffer

FTexture2DRHIRef RHICreateTexture2D(DWORD sizeX, DWORD sizeY, BYTE format, DWORD numMips, DWORD flags); // 8257a9c8
// the bytes a target takes in a shared block, whole pages (8257b128)
DWORD RHICalculateSharedSize(DWORD sizeX, DWORD sizeY, BYTE format);
FSharedMemoryRHIRef RHICreateSharedMemory(DWORD size); // 8257b198
FTexture2DRHIRef RHICreateSharedTexture2D(DWORD sizeX, DWORD sizeY, BYTE format, DWORD flags, const FSharedMemoryRHIRef& shared); // 8257b2a0
void* RHILockTexture2D(FRHITexture2D* texture, DWORD mip, UBOOL write, DWORD& stride);                   // 8257ac98
void RHIUnlockTexture2D(FRHITexture2D* texture, DWORD mip); // 8257ad48, writes the cache of the console back
FTextureCubeRHIRef RHICreateTextureCube(DWORD size, BYTE format, DWORD numMips, DWORD flags);            // 8257adb8
void* RHILockTextureCubeFace(FRHITextureCube* texture, DWORD face, DWORD mip, UBOOL write, DWORD& stride); // 8257b080
void RHIUnlockTextureCubeFace(FRHITextureCube* texture, DWORD face, DWORD mip);
FSamplerStateRHIRef RHICreateSamplerState(const FSamplerStateInitializer& initializer);                  // 8257baa8
void FillRasterizerState(FRHIRasterizerState& state, const FRasterizerStateInitializerRHI& initializer);
FRasterizerStateRHIRef RHICreateRasterizerState(const FRasterizerStateInitializerRHI& initializer);      // 8257bc38
FDepthStateRHIRef RHICreateDepthState(const FDepthStateInitializerRHI& initializer);                    // 8257be88
FStencilStateRHIRef RHICreateStencilState(const FStencilStateInitializerRHI& initializer);              // 8257bfb8
FBlendStateRHIRef RHICreateBlendState(const FBlendStateInitializerRHI& initializer);                    // 8257c178
// where a mip lies in the memory of a texture
void* RHIGetTexture2DMipAddress(FRHITexture2D* texture, DWORD mip);
// port: takes the memory that the first mips are written into ahead. 0 when there is none: nothing of it is kept then
UBOOL RHIReserveTexture2DMips(FRHITexture2D* texture, DWORD count);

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
