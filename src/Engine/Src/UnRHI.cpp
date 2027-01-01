// the device functions the renderer uses.
#include "EngineClasses.h"
#include "EngineXdk.h"
#include "UnMemory.h"
#include "UnRHI.h"
#include "UnSceneRenderTargets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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

UBOOL GInvertZ;

constexpr DWORD TileBlocks = 32; // blocks of a tile on a side
constexpr DWORD TextureAlignment = 4096;

static DWORD RoundUpToPowerOfTwo(DWORD value)
{
    DWORD power = 1;
    while (power < value)
        power *= 2;
    return power;
}
// the first mip with a side of 16 pixels or less, it and all smaller ones share one tile. a single mip is packed too, like the
// terrain's small weight maps. targets and linear pictures are not, they are written from their corner.
// EDAY_SINGLE_MIP_CORNER=1: every single mip starts at its corner
static DWORD GetTailMip(const FRHITexture& texture)
{
    static const bool corner = std::getenv("EDAY_SINGLE_MIP_CORNER") != nullptr;
    if (texture.NumMips == 1 && (corner || texture.Flags & (TexCreate_ResolveTargetable | TexCreate_Linear)))
        return 1;
    DWORD mip = 0;
    for (DWORD size = RoundUpToPowerOfTwo(std::min(texture.SizeX, texture.SizeY)); size > 16; size /= 2)
        mip++;
    return mip;
}
struct FMipLayout {
    DWORD Stride;
    DWORD Size;
};
static FMipLayout GetMipLayout(const FRHITexture& texture, DWORD mip)
{
    const FPixelFormatInfo& info = GPixelFormats[texture.Format];
    const DWORD sizeX = mip ? std::max(1u, RoundUpToPowerOfTwo(texture.SizeX) >> mip) : texture.SizeX;
    const DWORD sizeY = mip ? std::max(1u, RoundUpToPowerOfTwo(texture.SizeY) >> mip) : texture.SizeY;
    const DWORD blocksX = Align((sizeX + info.BlockSizeX - 1) / info.BlockSizeX, TileBlocks);
    const DWORD blocksY = Align((sizeY + info.BlockSizeY - 1) / info.BlockSizeY, TileBlocks);
    const DWORD stride = blocksX * info.BlockBytes;
    return {stride, static_cast<DWORD>(Align(stride * blocksY, TextureAlignment))};
}
static DWORD GetFaceSize(const FRHITexture& texture)
{
    DWORD size = 0;
    for (DWORD mip = 0; mip <= std::min(GetTailMip(texture), texture.NumMips - 1); mip++)
        size += GetMipLayout(texture, mip).Size;
    return size;
}

void FRHITexture::Create(DWORD sizeX, DWORD sizeY, BYTE format, DWORD numMips, DWORD flags, DWORD numFaces, FRHISharedMemory* shared)
{
    SizeX = sizeX;
    SizeY = sizeY;
    Format = format;
    Flags = flags;
    NumFaces = numFaces;
    // the target of a resolve has only the first mip
    NumMips = std::max(1u, flags & TexCreate_ResolveTargetable ? 1u : numMips);
    DeviceFormat = GPixelFormats[format].PlatformFormat;
    if (flags & TexCreate_SRGB)
        DeviceFormat |= 0x7e00; // the sign of three components says gamma
    constexpr DWORD formatTiled = 0x100, formatEndian = 0xc0;
    if (flags & TexCreate_Linear)
        DeviceFormat &= ~(formatTiled | formatEndian);
    DWORD size = GetFaceSize(*this) * numFaces;
    if (shared) {
        SharedMemory = shared;
        shared->Textures.AddItem(this);
        MemorySource = TM_Shared;
        Memory = shared->Memory;
        return;
    }
    // the targets lie outside the pool. only the device writes them, they get memory when somebody reads them.
    if (flags & TexCreate_ResolveTargetable) {
        MemorySource = TM_Own;
        return;
    }
    if (NumMips == 1 && !GetTailMip(*this)) {
        static INT told;
        if (told++ < 40)
            std::fprintf(stderr, "small picture with one mip: %ux%u format %u, read from the packed place\n", static_cast<unsigned>(sizeX),
                         static_cast<unsigned>(sizeY), static_cast<unsigned>(format));
    }
    if (const DWORD deviceSize = Xdk::GetDeviceTextureSize(*this, numFaces)) {
        bHasDeviceLayout = 1;
        size = deviceSize;
    }
    Memory = AllocateTextureMemory(size, MemorySource, bHasDeviceLayout, (flags & TexCreate_MayFail) != 0);
    if (Memory)
        std::memset(Memory, 0, size);
}

FRHITexture::~FRHITexture()
{
    Xdk::ReleaseTexture(*this);
    ReleaseTextureMemory(Memory, MemorySource);
    for (BYTE* written : WrittenMips)
        GMalloc->Free(written);
}
FRHISurface::~FRHISurface() { Xdk::ReleaseSurface(*this); }

FRHITexture::FMip FRHITexture::GetMipTiles(DWORD face, DWORD mip) const
{
    BYTE* data = Memory + GetFaceSize(*this) * face;
    const DWORD tail = GetTailMip(*this);
    for (DWORD i = 0; i < std::min(mip, tail); i++)
        data += GetMipLayout(*this, i).Size;
    const FPixelFormatInfo& info = GPixelFormats[Format];
    const DWORD pitch = GetMipLayout(*this, std::min(mip, tail)).Stride / info.BlockBytes;
    if (mip < tail)
        return {data, pitch, 0, 0};

    // inside the tile the first three mips lie beside each other, the smaller ones along the other side
    const DWORD level = mip - tail;
    const bool wide = RoundUpToPowerOfTwo(SizeX) > RoundUpToPowerOfTwo(SizeY);
    DWORD x = 0;
    DWORD y = 0;
    if (level > 2) {
        const DWORD offset = RoundUpToPowerOfTwo(std::max(SizeX, SizeY)) >> tail >> (level - 2);
        (wide ? x : y) = offset;
    }
    else {
        (wide ? y : x) = 16 >> level;
    }
    return {data, pitch, x / info.BlockSizeX, y / info.BlockSizeY};
}
BYTE* FRHITexture::GetMip(DWORD face, DWORD mip, DWORD& stride)
{
    const DWORD blockBytes = GPixelFormats[Format].BlockBytes;
    const FMip place = GetMipTiles(face, mip);
    stride = place.Pitch * blockBytes;
    return place.Tiles + place.BlockY * stride + place.BlockX * blockBytes;
}

// 8257a9c8
FTexture2DRHIRef RHICreateTexture2D(DWORD sizeX, DWORD sizeY, BYTE format, DWORD numMips, DWORD flags)
{
    FTexture2DRHIRef texture = new FRHITexture2D;
    texture->Create(sizeX, sizeY, format, numMips, flags, 1);
    return texture;
}
// 8257b128: a tiled picture covers whole tiles
DWORD RHICalculateSharedSize(DWORD sizeX, DWORD sizeY, BYTE format)
{
    constexpr DWORD FormatTiled = 0x100;
    if (GPixelFormats[format].PlatformFormat & FormatTiled) {
        sizeX = Align(sizeX, TileBlocks);
        sizeY = Align(sizeY, TileBlocks);
    }
    return Align(CalculateImageBytes(sizeX, sizeY, format), TextureAlignment);
}
// 8257b2a0
FTexture2DRHIRef RHICreateSharedTexture2D(DWORD sizeX, DWORD sizeY, BYTE format, DWORD flags, const FSharedMemoryRHIRef& shared)
{
    FTexture2DRHIRef texture = new FRHITexture2D;
    texture->Create(sizeX, sizeY, format, 1, flags | TexCreate_ResolveTargetable, 1, shared.Reference);
    return texture;
}
// 8257adb8
FTextureCubeRHIRef RHICreateTextureCube(DWORD size, BYTE format, DWORD numMips, DWORD flags)
{
    FTextureCubeRHIRef texture = new FRHITextureCube;
    texture->Create(size, size, format, numMips, flags, 6);
    return texture;
}
#if defined(__vita__)
namespace host {
void* TryGpuBlock(size_t bytes); // HostVita.h
}
#endif
// a mip of a texture in the device's layout is written into memory of its own, in the console's tiles
static BYTE* BeginWrittenMip(FRHITexture& texture, DWORD mip, DWORD& stride)
{
    const FMipLayout layout = GetMipLayout(texture, std::min(mip, GetTailMip(texture)));
    BYTE*& written = texture.WrittenMips[mip];
    if (!written) {
        written = static_cast<BYTE*>(GMalloc->Malloc(layout.Size, 16));
        std::memset(written, 0, layout.Size);
    }
    stride = layout.Stride;
    const FRHITexture::FMip place = texture.GetMipTiles(0, mip);
    return mip <= GetTailMip(texture) ? written : written + place.BlockY * stride + place.BlockX * GPixelFormats[texture.Format].BlockBytes;
}
// the tail is locked as one, from the start of its tile
static void* LockMip(FRHITexture& texture, DWORD face, DWORD mip, UBOOL write, DWORD& stride)
{
    texture.bIsLockedToRead = !write;
    if (texture.bHasDeviceLayout) {
        // (a reader gets what the texture holds: its mip turned back into tiles. the unlock lets go of that copy)
        const bool fresh = !texture.WrittenMips[mip];
        BYTE* const tiles = BeginWrittenMip(texture, mip, stride);
        if (!write && fresh && texture.Memory)
            Xdk::ReadDeviceMip(texture, mip, texture.WrittenMips[mip], mip == GetTailMip(texture));
        return tiles;
    }
    if (texture.Flags & TexCreate_ResolveTargetable) {
        if (!texture.Memory)
            texture.Memory = static_cast<BYTE*>(GMalloc->PhysicalAlloc(GetFaceSize(texture) * texture.NumFaces, 1));
        if (!write)
            Xdk::ReadTexture(texture);
    }
    if (texture.Flags & TexCreate_ResolveTargetable || mip != GetTailMip(texture))
        return texture.GetMip(face, mip, stride);
    BYTE* data = texture.Memory + GetFaceSize(texture) * face;
    for (DWORD i = 0; i < mip; i++)
        data += GetMipLayout(texture, i).Size;
    stride = GetMipLayout(texture, mip).Stride;
    return data;
}
// 8257ac98
void* RHILockTexture2D(FRHITexture2D* texture, DWORD mip, UBOOL write, DWORD& stride) { return LockMip(*texture, 0, mip, write, stride); }
// 8257b080
void* RHILockTextureCubeFace(FRHITextureCube* texture, DWORD face, DWORD mip, UBOOL write, DWORD& stride)
{
    return LockMip(*texture, face, mip, write, stride);
}
// the streaming writes without a lock and calls this at its end
static void UnlockMip(FRHITexture& texture, DWORD mip)
{
    if (BYTE*& written = texture.WrittenMips[mip]) {
        if (!texture.bIsLockedToRead)
            Xdk::WriteDeviceMip(texture, mip, written, mip == GetTailMip(texture));
        GMalloc->Free(written);
        written = nullptr;
    }
    if (!texture.bIsLockedToRead)
        texture.Generation++;
    texture.bIsLockedToRead = 0;
}
void RHIUnlockTexture2D(FRHITexture2D* texture, DWORD mip) { UnlockMip(*texture, mip); }
void RHIUnlockTextureCubeFace(FRHITextureCube* texture, DWORD, DWORD mip) { UnlockMip(*texture, mip); }
UBOOL RHIReserveTexture2DMips([[maybe_unused]] FRHITexture2D* texture, [[maybe_unused]] DWORD count)
{
#if defined(__vita__)
    for (DWORD mip = 0; texture->bHasDeviceLayout && mip < count; mip++) {
        const DWORD size = GetMipLayout(*texture, std::min(mip, GetTailMip(*texture))).Size;
        // (the texture frees those it got)
        if (!texture->WrittenMips[mip] && !(texture->WrittenMips[mip] = static_cast<BYTE*>(host::TryGpuBlock(size))))
            return 0;
        std::memset(texture->WrittenMips[mip], 0, size);
    }
#endif
    return 1;
}
void* RHIGetTexture2DMipAddress(FRHITexture2D* texture, DWORD mip)
{
    DWORD stride;
    return texture->bHasDeviceLayout ? BeginWrittenMip(*texture, mip, stride) : texture->GetMip(0, mip, stride);
}

static DWORD GetDeviceAddress(ESamplerAddressMode mode) { return mode == AM_Clamp ? 2 : mode == AM_Mirror; }
// 8257baa8
FSamplerStateRHIRef RHICreateSamplerState(const FSamplerStateInitializer& initializer)
{
    FSamplerStateRHIRef state = new FRHISamplerState;
    state->AddressU = GetDeviceAddress(initializer.AddressU);
    state->AddressV = GetDeviceAddress(initializer.AddressV);
    state->AddressW = 0; // always wraps
    switch (initializer.Filter) {
    case SF_Point: break;
    case SF_Bilinear: state->MagFilter = state->MinFilter = 1; break;
    case SF_Trilinear: state->MagFilter = 1; state->MinFilter = 4; break;
    }
    return state;
}

// 8257b910
static DWORD GetDeviceCompare(ECompareFunction function)
{
    static constexpr BYTE functions[] = {1, 3, 4, 6, 2, 5, 0, 7};
    return function <= CF_Always ? functions[function] : 7;
}
// 8257ba10
static DWORD GetDeviceBlend(EBlendFactor factor)
{
    static constexpr BYTE factors[] = {0, 1, 4, 5, 6, 7, 10, 11, 8, 9};
    return factor <= BF_InverseDestColor ? factors[factor] : 0;
}
static DWORD GetDeviceBlendOp(EBlendOperation operation) { return operation <= BO_Max ? operation : 0; }

// 8257bc38
void FillRasterizerState(FRHIRasterizerState& state, const FRasterizerStateInitializerRHI& initializer)
{
    state.CullMode = initializer.CullMode == CM_CW ? 2 : initializer.CullMode == CM_CCW ? 6 : 0;
    state.FillMode = initializer.FillMode == FM_Point ? 1 : initializer.FillMode == FM_Wireframe ? 0x25 : 0;
    state.SlopeScaleDepthBias = initializer.SlopeScaleDepthBias;
}
FRasterizerStateRHIRef RHICreateRasterizerState(const FRasterizerStateInitializerRHI& initializer)
{
    FRasterizerStateRHIRef state = new FRHIRasterizerState;
    FillRasterizerState(*state, initializer);
    return state;
}
// 8257be88
FDepthStateRHIRef RHICreateDepthState(const FDepthStateInitializerRHI& initializer)
{
    FDepthStateRHIRef state = new FRHIDepthState;
    state->ZEnable = initializer.DepthTest != CF_Always || initializer.bEnableDepthWrite;
    state->ZWriteEnable = initializer.bEnableDepthWrite;
    state->ZFunc = GetDeviceCompare(initializer.DepthTest);
    return state;
}
// 8257b990
static DWORD GetDeviceStencilOp(EStencilOp op) { return op <= SO_Decrement ? op : 0; }
// 8257bfb8
FStencilStateRHIRef RHICreateStencilState(const FStencilStateInitializerRHI& initializer)
{
    FStencilStateRHIRef state = new FRHIStencilState;
    state->StencilEnable = initializer.bEnableFrontFaceStencil || initializer.bEnableBackFaceStencil;
    state->TwoSidedEnable = initializer.bEnableBackFaceStencil;
    state->StencilFunc = GetDeviceCompare(initializer.FrontFaceStencilTest);
    state->StencilFail = GetDeviceStencilOp(initializer.FrontFaceStencilFailStencilOp);
    state->StencilZFail = GetDeviceStencilOp(initializer.FrontFaceDepthFailStencilOp);
    state->StencilPass = GetDeviceStencilOp(initializer.FrontFacePassStencilOp);
    state->BackStencilFunc = GetDeviceCompare(initializer.BackFaceStencilTest);
    state->BackStencilFail = GetDeviceStencilOp(initializer.BackFaceStencilFailStencilOp);
    state->BackStencilZFail = GetDeviceStencilOp(initializer.BackFaceDepthFailStencilOp);
    state->BackStencilPass = GetDeviceStencilOp(initializer.BackFacePassStencilOp);
    state->StencilReadMask = initializer.StencilReadMask;
    state->StencilWriteMask = initializer.StencilWriteMask;
    state->StencilRef = initializer.StencilRef;
    return state;
}
// 8257c178
FBlendStateRHIRef RHICreateBlendState(const FBlendStateInitializerRHI& initializer)
{
    FBlendStateRHIRef state = new FRHIBlendState;
    state->AlphaBlendEnable = initializer.ColorDestBlendFactor != BF_Zero || initializer.ColorSourceBlendFactor != BF_One;
    state->BlendOp = GetDeviceBlendOp(initializer.ColorBlendOperation);
    state->SrcBlend = GetDeviceBlend(initializer.ColorSourceBlendFactor);
    state->DestBlend = GetDeviceBlend(initializer.ColorDestBlendFactor);
    state->SeparateAlphaBlendEnable = initializer.AlphaDestBlendFactor != BF_Zero || initializer.AlphaSourceBlendFactor != BF_One;
    state->BlendOpAlpha = GetDeviceBlendOp(initializer.AlphaBlendOperation);
    state->SrcBlendAlpha = GetDeviceBlend(initializer.AlphaSourceBlendFactor);
    state->DestBlendAlpha = GetDeviceBlend(initializer.AlphaDestBlendFactor);
    state->AlphaTestEnable = initializer.AlphaTest != CF_Always;
    state->AlphaFunc = GetDeviceCompare(initializer.AlphaTest);
    state->AlphaRef = initializer.AlphaRef;
    return state;
}
