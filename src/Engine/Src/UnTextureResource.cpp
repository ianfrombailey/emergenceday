// what the render thread does with textures.
#include <cstdio>
#include "UnTextureResource.h"
#include "EngineEnums.h"
#include "EngineXdk.h"

#include <algorithm>
#include <cstring>

#include "UnAsyncIO.h"
#include "UnCompression.h"
#include "UnMisc.h"
#include "UnRenderingThread.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderMesh.h"

FTextureLinkedListMirror* GStreamableTextures;
FTextureLinkedListMirror* GNextStreamableTexture;
INT GNumStreamableTextures;

// one white pixel, for a material without a texture of its own
class FWhiteTexture final : public FTexture {
public:
    FWhiteTexture() { Init(); }
    ~FWhiteTexture() override { Release(); }
    void InitRHI() override // 823e7c20
    {
        const FTexture2DRHIRef texture = RHICreateTexture2D(1, 1, PF_A8R8G8B8, 1, TexCreate_ResolveTargetable);
        TextureRHI = texture;
        DWORD stride;
        *static_cast<FColor*>(RHILockTexture2D(texture, 0, 1, stride)) = FColor{255, 255, 255, 255};
        RHIUnlockTexture2D(texture, 0);
        SamplerStateRHI = RHICreateSamplerState({SF_Point, AM_Wrap, AM_Wrap, AM_Wrap});
    }
};
class FWhiteTextureCube final : public FTexture {
public:
    FWhiteTextureCube() { Init(); }
    ~FWhiteTextureCube() override { Release(); }
    void InitRHI() override // 823e7dc8
    {
        const FTextureCubeRHIRef texture = RHICreateTextureCube(1, PF_A8R8G8B8, 1, TexCreate_ResolveTargetable);
        TextureRHI = texture;
        for (DWORD face = 0; face < 6; face++) {
            DWORD stride;
            *static_cast<FColor*>(RHILockTextureCubeFace(texture, face, 0, 1, stride)) = FColor{255, 255, 255, 255};
            RHIUnlockTextureCubeFace(texture, face, 0);
        }
        SamplerStateRHI = RHICreateSamplerState({SF_Point, AM_Wrap, AM_Wrap, AM_Wrap});
    }
};
FTexture* GWhiteTexture = new FWhiteTexture;
FTexture* GWhiteTextureCube = new FWhiteTextureCube;

void FTexture::ReleaseRHI()
{
    TextureRHI = nullptr;
    SamplerStateRHI = nullptr;
}

static ESamplerFilter GetSamplerFilter(BYTE filter) { return filter == TF_Linear ? SF_Trilinear : SF_Point; }
static ESamplerAddressMode GetAddressMode(BYTE address)
{
    return address == TA_Wrap ? AM_Wrap : address == TA_Clamp ? AM_Clamp : AM_Mirror;
}
static FSamplerStateRHIRef CreateSampler(const UTexture* texture, BYTE addressX, BYTE addressY)
{
    return RHICreateSamplerState({ GetSamplerFilter(texture->Filter), GetAddressMode(addressX), GetAddressMode(addressY), AM_Wrap });
}

// a copy of a mip that is in memory. one that is left in its file or was not saved has none.
static void* CopyMip(FTexture2DMipMap& mip)
{
    void* data = nullptr;
    if (!(mip.Data.BulkDataFlags & (BULKDATA_StoreInSeparateFile | BULKDATA_Unused)))
        mip.Data.GetCopy(&data);
    return data;
}

// ---- 2d
FTexture2DResource::FTexture2DResource(UTexture2D* owner, INT mipCount, const FString& filename)
    : Owner(owner), FirstMip(owner->Mips.Num() - mipCount), Filename(filename)
{
    // below 0 until InitRHI has run, so nothing asks for other mips
    if (PendingStatus() == 0)
        PendingStatus()--;
    for (INT mip = 0; mip < MaxTextureMips; mip++)
        MipData[mip] = mip >= FirstMip && mip < Owner->Mips.Num() ? CopyMip(Owner->Mips(mip)) : nullptr;
}
FTexture2DResource::~FTexture2DResource()
{
    for (void*& data : MipData) {
        appFree(data);
        data = nullptr;
    }
}

void FTexture2DResource::InitRHI()
{
    const FTexture2DMipMap& first = Owner->Mips(FirstMip);
    Texture2DRHI = RHICreateTexture2D(first.SizeX, first.SizeY, Owner->Format, Owner->ResidentMips, Owner->SRGB ? TexCreate_SRGB : 0);
    TextureRHI = Texture2DRHI.Reference;
    for (INT mip = FirstMip; mip < Owner->Mips.Num(); mip++) {
        if (!MipData[mip])
            continue;
        DWORD stride;
        void* dest = RHILockTexture2D(Texture2DRHI, mip - FirstMip, 1, stride);
        memcpy(dest, MipData[mip], Owner->Mips(mip).Data.GetBulkDataSize());
        appFree(MipData[mip]);
        MipData[mip] = nullptr;
        RHIUnlockTexture2D(Texture2DRHI, mip - FirstMip);
    }
    SamplerStateRHI = CreateSampler(Owner, Owner->AddressX, Owner->AddressY);
    PendingStatus()++;
}
void FTexture2DResource::ReleaseRHI()
{
    FTexture::ReleaseRHI();
    Texture2DRHI = nullptr;
}

template <void (FTexture2DResource::*Call)()>
class TMipCountCommand final : public FRenderCommand {
public:
    TMipCountCommand(FTexture2DResource* resource, const TCHAR* name) : Resource(resource), Name(name) {}
    DWORD Execute() override
    {
        (Resource->*Call)();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return Name; }

private:
    FTexture2DResource* Resource; // 0x04
    const TCHAR* Name;
};
template <void (FTexture2DResource::*Call)()>
static void RunMipCountCommand(FTexture2DResource* resource, const TCHAR* name)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<TMipCountCommand<Call>>(resource, name);
    else
        (resource->*Call)();
}

// the status is 3 and the number of reads at first. it is 2 when all of them are done, 1 while the second step waits, then 0
void FTexture2DResource::BeginUpdateMipCount()
{
    PendingStatus() += 3;
    RunMipCountCommand<&FTexture2DResource::UpdateMipCount>(this, TEXT("FUpdateMipCountCommand"));
}
void FTexture2DResource::BeginFinalizeMipCount()
{
    PendingStatus()--;
    RunMipCountCommand<&FTexture2DResource::FinalizeMipCount>(this, TEXT("FFinalineMipCountCommand"));
}
UBOOL FTexture2DResource::IsBesidePool() const { return Texture2DRHI && Texture2DRHI->Memory && Texture2DRHI->MemorySource == TM_Own; }
void FTexture2DResource::BeginCancelUpdate()
{
    RunMipCountCommand<&FTexture2DResource::CancelUpdate>(this, TEXT("FCancelUpdateCommand"));
}

// port: when the render thread last did without more detail for want of memory, and how often
std::atomic<DWORD> GTextureDetailRefusedMs{0}; // 0: never
std::atomic<INT> GTextureDetailRefusals{0};

// makes the new texture, copies the mips both have and starts to read the others
void FTexture2DResource::UpdateMipCount()
{
    const INT requested = Owner->RequestedMips;
    const INT resident = Owner->ResidentMips;
    const INT shared = std::min(requested, resident);
    FirstMip = Owner->Mips.Num() - requested;
    const FTexture2DMipMap& first = Owner->Mips(FirstMip);
    // port: more detail is done without when there is no memory for it. less detail is always made: it gives memory back
    const DWORD mayFail = requested > resident ? TexCreate_MayFail : 0;
    IntermediateTextureRHI = RHICreateTexture2D(first.SizeX, first.SizeY, Owner->Format, requested, (Owner->SRGB ? TexCreate_SRGB : 0) | mayFail);
    if (mayFail && (!IntermediateTextureRHI->Memory || !RHIReserveTexture2DMips(IntermediateTextureRHI, requested - shared))) {
        IntermediateTextureRHI = nullptr;
        IORequestCount = 0;
        bMipChangeRefused = true;
        GTextureDetailRefusedMs = std::max<DWORD>(1, static_cast<DWORD>(static_cast<QWORD>(appSeconds() * 1000.)));
        GTextureDetailRefusals++;
        PendingStatus()--;
        return;
    }

    const INT source = std::max(0, resident - requested);
    const INT dest = std::max(0, requested - resident);
    const INT lastSource = Owner->MipTailBaseIdx - Owner->Mips.Num() + resident; // the tail is copied as one
    const bool copied = Xdk::CopyDeviceMips(*Texture2DRHI, *IntermediateTextureRHI, source, dest, shared);
    if (!copied && shared > 0) {
        // (one of the two is not in the gpu's layout: the mips go through the console's tiles. a line at 1, 2, 4, 8 ... of them)
        static DWORD times;
        times++;
        if ((times & (times - 1)) == 0)
            std::fprintf(stderr, "texture detail: a change of %dx%d to %d mips copied its %d kept ones through tiles (time %u)\n", Owner->Mips(0).SizeX, Owner->Mips(0).SizeY,
                         requested, shared, static_cast<unsigned>(times));
    }
    for (INT i = 0; !copied && i < shared && source + i <= lastSource; i++) {
        DWORD stride;
        const void* from = RHILockTexture2D(Texture2DRHI, source + i, 0, stride);
        void* to = RHILockTexture2D(IntermediateTextureRHI, dest + i, 1, stride);
        memcpy(to, from, Owner->Mips(FirstMip + dest + i).Data.GetBulkDataSize());
        RHIUnlockTexture2D(Texture2DRHI, source + i);
    }

    IORequestCount = 0;
    for (INT i = 0; i < requested - shared; i++) {
        const FByteBulkData& data = Owner->Mips(FirstMip + i).Data;
        void* to = RHIGetTexture2DMipAddress(IntermediateTextureRHI, i);
        PendingStatus()++;
        if (data.BulkDataFlags & (BULKDATA_SerializeCompressedZLIB | BULKDATA_SerializeCompressedLZO)) {
            const DWORD flags = data.BulkDataFlags & BULKDATA_SerializeCompressedZLIB ? COMPRESS_ZLIB : COMPRESS_LZO;
            IORequests[IORequestCount++] = GetAsyncIOSystem()->LoadCompressedData(Filename, data.BulkDataOffsetInFile,
                data.BulkDataSizeOnDisk, data.GetBulkDataSize(), to, flags, &PendingStatus(), AIOP_Low);
        } else {
            IORequests[IORequestCount++] = GetAsyncIOSystem()->LoadData(Filename, data.BulkDataOffsetInFile, data.GetBulkDataSize(), to,
                &PendingStatus(), AIOP_Low);
        }
    }
    PendingStatus()--;
}

void FTexture2DResource::FinalizeMipCount()
{
    const INT lastMip = Owner->MipTailBaseIdx - Owner->Mips.Num() + Owner->RequestedMips;
    for (INT mip = 0; IntermediateTextureRHI && mip < Owner->RequestedMips && mip <= lastMip; mip++)
        RHIUnlockTexture2D(IntermediateTextureRHI, mip);
    if (IntermediateTextureRHI && !Owner->bHasCancelationPending) {
        TextureRHI = IntermediateTextureRHI.Reference;
        Texture2DRHI = IntermediateTextureRHI;
    }
    IntermediateTextureRHI = nullptr;
    PendingStatus()--;
}

// the canceled reads do not count down on their own
void FTexture2DResource::CancelUpdate()
{
    if (IORequestCount && GetAsyncIOSystem()->CancelRequests(IORequests, IORequestCount))
        for (INT i = 0; i < IORequestCount; i++)
            PendingStatus()--;
}

// ---- cube
FTextureCubeResource::FTextureCubeResource(UTextureCube* owner) : MipData{}, Owner(owner)
{
    for (INT face = 0; face < 6; face++) {
        UTexture2D* texture = Owner->GetFace(face);
        if (!texture)
            continue;
        const INT count = texture->Mips.Num();
        for (INT mip = std::max(0, count - Owner->NumMips); mip < std::min(count, MaxTextureMips); mip++)
            MipData[face][mip] = CopyMip(texture->Mips(mip));
    }
}

void FTextureCubeResource::InitRHI()
{
    FTextureCubeRHIRef cube = RHICreateTextureCube(Owner->SizeX, Owner->Format, Owner->NumMips, Owner->SRGB ? TexCreate_SRGB : 0);
    TextureRHI = cube.Reference;
    for (INT face = 0; face < 6; face++) {
        const UTexture2D* texture = Owner->GetFace(face);
        if (!texture)
            continue;
        const INT first = texture->Mips.Num() - Owner->NumMips;
        for (INT mip = 0; mip < Owner->NumMips; mip++) {
            void*& data = MipData[face][first + mip];
            if (!data)
                continue;
            DWORD stride;
            void* dest = RHILockTextureCubeFace(cube, face, mip, 1, stride);
            if (Owner->bIsCubemapValid) {
                memcpy(dest, data, texture->Mips(first + mip).Data.GetBulkDataSize());
                appFree(data);
                data = nullptr;
            } else {
                memset(dest, 0, 4); // one black pixel
            }
            RHIUnlockTextureCubeFace(cube, face, mip);
        }
    }
    const ESamplerFilter filter = Owner->bIsCubemapValid ? GetSamplerFilter(Owner->FacePosX->Filter) : SF_Point;
    SamplerStateRHI = RHICreateSamplerState({ filter, AM_Wrap, AM_Wrap, AM_Wrap });
}

// ---- render targets
FTextureRenderTargetResource* FTextureRenderTargetResource::FirstUpdate;
void FTextureRenderTargetResource::UpdateWaiting()
{
    while (FTextureRenderTargetResource* resource = FirstUpdate) {
        resource->UpdateResource();
        resource->RemoveFromUpdateList();
    }
}
void FTextureRenderTargetResource::RemoveFromUpdateList()
{
    if (NextUpdate)
        NextUpdate->PrevUpdate = PrevUpdate;
    if (PrevUpdate)
        *PrevUpdate = NextUpdate;
    NextUpdate = nullptr;
    PrevUpdate = nullptr;
}
FTextureRenderTargetResource::~FTextureRenderTargetResource() = default;

void FTextureRenderTarget2DResource::InitDynamicRHI()
{
    TextureRHI = GWhiteTexture->TextureRHI;
    SamplerStateRHI = CreateSampler(Owner, Owner->AddressX, Owner->AddressY);
}
void FTextureRenderTarget2DResource::ReleaseDynamicRHI()
{
    ReleaseRHI();
    Texture2DRHI = nullptr;
    RenderTargetSurfaceRHI = FSurfaceRHIRef();
    RemoveFromUpdateList();
}
// green shows where nothing has been drawn yet
static const FLinearColor RenderTargetClearColor = {0.f, 1.f, 0.f, 1.f};
void FTextureRenderTarget2DResource::UpdateResource()
{
    RHISetRenderTargets(GDirect3DDevice, RenderTargetSurfaceRHI, FSurfaceRHIRef());
    RHISetViewport(0, 0, Owner->SizeX, Owner->SizeY);
    RHIClear(GDirect3DDevice, 1, RenderTargetClearColor, 0, 0.f, 0, 0);
    RHICopyToResolveTarget(RenderTargetSurfaceRHI, 1, FResolveParams());
}

void FTextureRenderTargetCubeResource::InitDynamicRHI()
{
    TextureRHI = GWhiteTexture->TextureRHI;
    SamplerStateRHI = CreateSampler(Owner, TA_Wrap, TA_Wrap);
}
void FTextureRenderTargetCubeResource::ReleaseDynamicRHI()
{
    ReleaseRHI();
    for (auto& surface : CubeFaceSurfacesRHI)
        surface = FSurfaceRHIRef();
    TextureCubeRHI = nullptr;
    RenderTargetSurfaceRHI = FSurfaceRHIRef();
    RemoveFromUpdateList();
}
void FTextureRenderTargetCubeResource::UpdateResource()
{
    for (DWORD face = 0; face < 6; face++) {
        RHISetRenderTargets(GDirect3DDevice, CubeFaceSurfacesRHI[face], FSurfaceRHIRef());
        RHISetViewport(0, 0, Owner->SizeX, Owner->SizeX);
        RHIClear(GDirect3DDevice, 1, RenderTargetClearColor, 0, 0.f, 0, 0);
        FResolveParams params;
        params.CubeFace = face;
        RHICopyToResolveTarget(CubeFaceSurfacesRHI[face], 1, params);
    }
}
