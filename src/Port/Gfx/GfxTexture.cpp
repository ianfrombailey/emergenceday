// textures and surfaces. the memory of a texture is tiled and big endian, the backend gets plain rows in host order.
#include "GfxPrivate.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <tuple>
#include <vector>

namespace gfx = port::gfx;

namespace {

// the parts of a device format
struct FDeviceFormat {
    DWORD Format, Endian, Sign, Swizzle;
    bool bTiled;

    explicit FDeviceFormat(DWORD value)
        : Format(value & 0x3f), Endian(value >> 6 & 3), Sign(value >> 9 & 0xff), Swizzle(value >> 18 & 0xfff), bTiled(value >> 8 & 1) {}
    DWORD GetSwizzle(DWORD channel) const { return Swizzle >> channel * 3 & 7; }
    bool IsDepth() const { return Format == Format_24_8 || Format == Format_24_8_Float; }

    enum : DWORD {
        Format_8_8_8_8 = 6,
        Format_24_8 = 22,
        Format_24_8_Float = 23,
        Format_16_16_16_16_Float = 32,
        Format_32_Float = 36,
        Format_2_10_10_10 = 54,
        Format_2_10_10_10_Float = 62,
        Format_2_10_10_10_Float_Edram = 63,
    };
};

// where a block of a tiled picture lies, in bytes
DWORD GetTiledOffset(DWORD x, DWORD y, DWORD pitch, DWORD blockShift)
{
    const DWORD macro = ((x >> 5) + (y >> 5) * (pitch >> 5)) << (blockShift + 7);
    const DWORD micro = ((x & 7) + ((y & 0xe) << 2)) << blockShift;
    const DWORD offset = macro + ((micro & ~0xfu) << 1) + (micro & 0xf) + ((y & 1) << 4);
    return ((offset & ~0x1ffu) << 3) + ((y & 16) << 7) + ((offset & 0x1c0) << 2) + (((((y & 8) >> 2) + (x >> 3)) & 3) << 6) + (offset & 0x3f);
}

template <class T, class Swap>
void SwapValues(BYTE* data, size_t size, Swap swap)
{
    for (size_t i = 0; i + sizeof(T) <= size; i += sizeof(T)) {
        T value;
        std::memcpy(&value, data + i, sizeof(T));
        value = swap(value);
        std::memcpy(data + i, &value, sizeof(T));
    }
}
void SwapBytes(BYTE* data, size_t size, DWORD endian)
{
    enum { Endian_None, Endian_8in16, Endian_8in32, Endian_16in32 };
    if (endian == Endian_8in16)
        SwapValues<uint16_t>(data, size, [](uint16_t v) { return __builtin_bswap16(v); });
    else if (endian == Endian_8in32)
        SwapValues<uint32_t>(data, size, [](uint32_t v) { return __builtin_bswap32(v); });
    else if (endian == Endian_16in32)
        SwapValues<uint32_t>(data, size, [](uint32_t v) { return v << 16 | v >> 16; });
}

bool IsResolveTarget(const FRHITexture& texture) { return texture.Flags & TexCreate_ResolveTargetable; }

gfx::Texture CreateDeviceTexture(const FRHITexture& texture)
{
    const FDeviceFormat format(texture.DeviceFormat);
    constexpr DWORD signSigned = 1, signGamma = 3;
    gfx::TextureDesc desc = {};
    desc.Width = texture.SizeX;
    desc.Height = texture.SizeY;
    desc.Depth = 1;
    desc.Levels = texture.NumMips;
    desc.Format = format.Format;
    desc.Signed = (format.Sign & 3) == signSigned;
    desc.Gamma = (format.Sign & 3) == signGamma;
    desc.Cube = dynamic_cast<const FRHITextureCube*>(&texture) != nullptr;
    for (DWORD channel = 0; channel < 4; channel++)
        desc.Swizzle[channel] = static_cast<uint8_t>(format.GetSwizzle(channel));
    desc.Samples = 1;
    if (IsResolveTarget(texture)) {
        desc.ResolveTarget = true;
        // the copy keeps the order of the channels the shader wrote, only the constants of the format stay
        for (DWORD channel = 0; channel < 4; channel++)
            if (desc.Swizzle[channel] < 4)
                desc.Swizzle[channel] = static_cast<uint8_t>(channel);
        // the depth is read as a number, and the raw copy of the scene colour has its range
        if (format.IsDepth())
            desc.Format = FDeviceFormat::Format_32_Float;
        else if (format.Format == FDeviceFormat::Format_2_10_10_10 || format.Format == FDeviceFormat::Format_2_10_10_10_Float)
            desc.Format = FDeviceFormat::Format_16_16_16_16_Float;
    }
    return gfx::CreateTexture(desc);
}

// what a processor wrote to a resolve target: rows, with blue first in 8 bit pixels
void SwapRedAndBlue(BYTE* pixels, size_t count)
{
    for (size_t i = 0; i < count; i++)
        std::swap(pixels[i * 4], pixels[i * 4 + 2]);
}
bool HasBlueFirst(const FRHITexture& texture)
{
    const FDeviceFormat format(texture.DeviceFormat);
    return format.Format == FDeviceFormat::Format_8_8_8_8 && format.GetSwizzle(0) == 2;
}
DWORD GetRowStride(const FRHITexture& texture) { return texture.GetMipTiles(0, 0).Pitch * GPixelFormats[texture.Format].BlockBytes; }

void UploadMip(const FRHITexture& texture, DWORD face, DWORD mip, std::vector<BYTE>& rows)
{
    const FPixelFormatInfo& info = GPixelFormats[texture.Format];
    const FDeviceFormat format(texture.DeviceFormat);
    const DWORD sizeX = std::max(1u, texture.SizeX >> mip), sizeY = std::max(1u, texture.SizeY >> mip);
    const DWORD blocksX = (sizeX + info.BlockSizeX - 1) / info.BlockSizeX, blocksY = (sizeY + info.BlockSizeY - 1) / info.BlockSizeY;
    const DWORD blockBytes = info.BlockBytes, rowBytes = blocksX * blockBytes;
    const FRHITexture::FMip place = texture.GetMipTiles(face, mip);
    rows.resize(static_cast<size_t>(rowBytes) * blocksY);
    const DWORD blockShift = static_cast<DWORD>(__builtin_ctz(blockBytes));
    for (DWORD y = 0; y < blocksY; y++) {
        BYTE* const row = rows.data() + static_cast<size_t>(y) * rowBytes;
        if (!format.bTiled) {
            std::memcpy(row, place.Tiles + ((place.BlockY + y) * place.Pitch + place.BlockX) * static_cast<size_t>(blockBytes), rowBytes);
            continue;
        }
        for (DWORD x = 0; x < blocksX; x++)
            std::memcpy(row + x * blockBytes, place.Tiles + GetTiledOffset(place.BlockX + x, place.BlockY + y, place.Pitch, blockShift), blockBytes);
    }
    SwapBytes(rows.data(), rows.size(), format.Endian);
    if (IsResolveTarget(texture) && HasBlueFirst(texture))
        SwapRedAndBlue(rows.data(), rows.size() / 4);
    gfx::UploadTexture(texture.DeviceTexture, mip, face, rows.data(), rowBytes, sizeX, sizeY);
}
void Upload(const FRHITexture& texture)
{
    static thread_local std::vector<BYTE> rows;
    const DWORD numFaces = dynamic_cast<const FRHITextureCube*>(&texture) ? 6 : 1;
    if (IsResolveTarget(texture)) {
        // the memory of a target is rows in host order
        const DWORD stride = GetRowStride(texture), rowBytes = texture.SizeX * GPixelFormats[texture.Format].BlockBytes;
        rows.resize(static_cast<size_t>(rowBytes) * texture.SizeY);
        for (DWORD y = 0; y < texture.SizeY; y++)
            std::memcpy(rows.data() + static_cast<size_t>(y) * rowBytes, texture.Memory + static_cast<size_t>(y) * stride, rowBytes);
        if (HasBlueFirst(texture))
            SwapRedAndBlue(rows.data(), rows.size() / 4);
        gfx::UploadTexture(texture.DeviceTexture, 0, 0, rows.data(), rowBytes, texture.SizeX, texture.SizeY);
        return;
    }
    for (DWORD face = 0; face < numFaces; face++)
        for (DWORD mip = 0; mip < texture.NumMips; mip++)
            UploadMip(texture, face, mip, rows);
}

// surfaces in the same place with the same pixels are one picture
using FSurfaceKey = std::tuple<DWORD, DWORD, DWORD, DWORD, DWORD>;
struct FSurfaceTexture {
    gfx::Texture Texture = nullptr;
    INT NumSurfaces = 0;
};
std::map<FSurfaceKey, FSurfaceTexture> SurfaceTextures;

DWORD GetHostFormat(const FRHISurface& surface)
{
    const DWORD format = FDeviceFormat(surface.DeviceFormat).Format;
    // the raw view of the scene colour is the same memory with another name for its pixels
    return format == FDeviceFormat::Format_2_10_10_10 ? DWORD(FDeviceFormat::Format_2_10_10_10_Float_Edram) : format;
}
FSurfaceKey GetKey(const FRHISurface& surface)
{
    return {surface.Parameters.Base, surface.SizeX, surface.SizeY, GetHostFormat(surface), surface.MultiSampleType};
}

}

gfx::Texture GetDeviceTexture(FRHISurface* surface)
{
    if (!surface)
        return nullptr;
    if (surface->DeviceTexture)
        return surface->DeviceTexture;
    FSurfaceTexture& shared = SurfaceTextures[GetKey(*surface)];
    if (!shared.Texture) {
        gfx::TextureDesc desc = {};
        desc.Width = surface->SizeX;
        desc.Height = surface->SizeY;
        desc.Depth = desc.Levels = 1;
        desc.Format = GetHostFormat(*surface);
        desc.Samples = 1u << surface->MultiSampleType;
        for (uint8_t channel = 0; channel < 4; channel++)
            desc.Swizzle[channel] = channel;
        desc.DepthStencil = IsDeviceDepthFormat(surface->DeviceFormat);
        desc.RenderTarget = !desc.DepthStencil;
        shared.Texture = gfx::CreateTexture(desc);
    }
    shared.NumSurfaces++;
    return surface->DeviceTexture = shared.Texture;
}

gfx::Texture GetDeviceTexture(const FRHITexture* texture)
{
    if (!texture)
        return nullptr;
    if (!texture->DeviceTexture)
        texture->DeviceTexture = CreateDeviceTexture(*texture);
    if (texture->DeviceGeneration != texture->Generation) {
        texture->DeviceGeneration = texture->Generation;
        if (texture->Memory)
            Upload(*texture);
    }
    return texture->DeviceTexture;
}

namespace Xdk {

void ReleaseTexture(FRHITexture& texture)
{
    if (texture.DeviceTexture)
        gfx::DestroyTexture(texture.DeviceTexture);
    texture.DeviceTexture = nullptr;
}
void ReleaseSurface(FRHISurface& surface)
{
    if (!surface.DeviceTexture)
        return;
    const auto shared = SurfaceTextures.find(GetKey(surface));
    if (shared != SurfaceTextures.end() && --shared->second.NumSurfaces == 0) {
        gfx::DestroyTexture(shared->second.Texture);
        SurfaceTextures.erase(shared);
    }
    surface.DeviceTexture = nullptr;
}
void WriteDepth(FRHISurface* surface, const FRHITexture* depth, FLOAT offset)
{
    gfx::WriteDepth(GetDeviceTexture(surface), GetDeviceTexture(depth), offset);
}
void ReadTexture(FRHITexture& texture)
{
    const DWORD stride = GetRowStride(texture);
    gfx::ReadTexture(GetDeviceTexture(&texture), texture.Memory, stride);
    if (HasBlueFirst(texture))
        for (DWORD y = 0; y < texture.SizeY; y++)
            SwapRedAndBlue(texture.Memory + static_cast<size_t>(y) * stride, texture.SizeX);
}

// a bitmap without compression, the format of the pictures that come with the game
FRHITexture2D* CreatePicture(const void* file, DWORD size)
{
    const BYTE* const bytes = static_cast<const BYTE*>(file);
    const auto read = [&](DWORD at, auto value) {
        std::memcpy(&value, bytes + at, sizeof(value));
        return value;
    };
    constexpr DWORD headerSize = 0x36;
    if (size < headerSize || bytes[0] != 'B' || bytes[1] != 'M')
        return nullptr;
    const DWORD pixelsAt = read(0x0a, DWORD());
    const INT width = read(0x12, INT()), height = read(0x16, INT());
    const DWORD pixelBytes = read(0x1c, uint16_t()) / 8, compression = read(0x1e, DWORD());
    const DWORD sizeX = static_cast<DWORD>(width), sizeY = static_cast<DWORD>(std::abs(height));
    const size_t rowBytes = (static_cast<size_t>(sizeX) * pixelBytes + 3) & ~size_t(3);
    if (width <= 0 || !height || (pixelBytes != 3 && pixelBytes != 4) || compression || pixelsAt + rowBytes * sizeY > size)
        return nullptr;

    auto* const texture = new FRHITexture2D;
    texture->Create(sizeX, sizeY, PF_A8R8G8B8, 1, TexCreate_Linear, 1);
    DWORD stride;
    BYTE* const pixels = static_cast<BYTE*>(RHILockTexture2D(texture, 0, 1, stride));
    for (DWORD y = 0; y < sizeY; y++) {
        const BYTE* const from = bytes + pixelsAt + rowBytes * (height > 0 ? sizeY - 1 - y : y);
        BYTE* const to = pixels + static_cast<size_t>(y) * stride;
        for (DWORD x = 0; x < sizeX; x++) {
            std::memcpy(to + x * 4, from + x * pixelBytes, 3);
            to[x * 4 + 3] = 255;
        }
    }
    RHIUnlockTexture2D(texture, 0);
    return texture;
}

}
