// the part of a texture the render thread owns.
#pragma once

#include <atomic>

#include "UnRHI.h"
#include "UnRenderTarget.h"
#include "UnRenderResource.h"

constexpr INT MaxTextureMips = 14;

// what a shader can read: a texture and how to filter it
class FTexture : public FRenderResource {
public:
    FTextureRHIRef TextureRHI;           // 0x14
    FSamplerStateRHIRef SamplerStateRHI; // 0x18
    DOUBLE LastRenderTime = 0.0;         // 0x1c

    void ReleaseRHI() override; // 823eb9b8
};
extern FTexture* GWhiteTexture; // 82c0ca5c

class FTextureResource : public FTexture {
public:
    INT ReleaseFence = 0; // 0x24, down to 0 once the render thread has let go of it
};

class FTexture2DResource : public FTextureResource {
public:
    FTexture2DResource(UTexture2D* owner, INT mipCount, const FString& filename); // 8253fad0
    ~FTexture2DResource() override;                                              // 8253fc68

    void InitRHI() override;    // 8253fe20
    void ReleaseRHI() override; // 82540140

    // a change of the number of mips goes in two steps, the files are read between them. these are for the game thread
    void BeginUpdateMipCount();   // 825401b8
    void BeginFinalizeMipCount(); // 82540310
    void BeginCancelUpdate();     // in 8253f5f0
    // port: whether its memory is the game's own and not the texture pool's. while the render thread stands still
    UBOOL IsBesidePool() const;

    // and these for the render thread
    void UpdateMipCount();   // 825404e8
    void FinalizeMipCount(); // 825408e0
    void CancelUpdate();     // 82540420
    // port: the last change of mips found no memory and left the texture as it was. asked once it is done, by the game thread
    bool TakeMipChangeRefusal() { return bMipChangeRefused.exchange(false); }

private:
    std::atomic<INT>& PendingStatus() const { return reinterpret_cast<std::atomic<INT>&>(Owner->PendingMipChangeRequestStatus.Value); }

    UTexture2D* Owner;                       // 0x28
    INT FirstMip;                            // 0x2c, of the owner's mips
    FString Filename;                        // 0x30
    void* MipData[MaxTextureMips];           // 0x3c
    QWORD IORequests[MaxTextureMips];        // 0x74
    INT IORequestCount = 0;                  // 0xe4
    FTexture2DRHIRef Texture2DRHI;             // 0xe8
    FTexture2DRHIRef IntermediateTextureRHI;   // 0xec
    std::atomic<bool> bMipChangeRefused{false};
};

class FTextureCubeResource : public FTextureResource {
public:
    explicit FTextureCubeResource(UTextureCube* owner); // 82541260

    void InitRHI() override; // 82541380

private:
    void* MipData[6][MaxTextureMips]; // 0x28
    UTextureCube* Owner;              // 0x178
};

// the texture of a render target. its picture is black on the console, the target itself is made when the scene is drawn. (82542f50)
class FTextureRenderTargetResource : public FTextureResource, public FRenderTarget {
public:
    ~FTextureRenderTargetResource() override; // 82542ff8

    // 0x28, clears the target
    virtual void UpdateResource() {}
    // updates the targets that wait for it, on the rendering thread
    static void UpdateWaiting();

protected:
    static FTextureRenderTargetResource* FirstUpdate; // 82c0ec48
    void RemoveFromUpdateList();

    // the targets that wait for their update
    FTextureRenderTargetResource* NextUpdate = nullptr;  // 0x4c
    FTextureRenderTargetResource** PrevUpdate = nullptr; // 0x50
};

class FTextureRenderTarget2DResource : public FTextureRenderTargetResource {
public:
    explicit FTextureRenderTarget2DResource(const UTextureRenderTarget2D* owner) : Owner(owner) {}

    void InitDynamicRHI() override;                          // 82542bf0
    void ReleaseDynamicRHI() override;                       // 82542d00
    void UpdateResource() override;                          // 82542dc8
    DWORD GetSizeX() const override { return Owner->SizeX; } // 82542f30
    DWORD GetSizeY() const override { return Owner->SizeY; } // 82542f40

private:
    const UTextureRenderTarget2D* Owner; // 0x54
    FTexture2DRHIRef Texture2DRHI;       // 0x58
};

class FTextureRenderTargetCubeResource : public FTextureRenderTargetResource {
public:
    explicit FTextureRenderTargetCubeResource(const UTextureRenderTargetCube* owner) : Owner(owner) {}

    void InitDynamicRHI() override;    // 82543478
    void ReleaseDynamicRHI() override; // 82543538
    void UpdateResource() override;    // 82543600
    DWORD GetSizeX() const override { return Owner->SizeX; }
    DWORD GetSizeY() const override { return Owner->SizeX; }
    void SetCurrentTargetFace(INT face)
    {
        RenderTargetSurfaceRHI = CubeFaceSurfacesRHI[face];
        CurrentTargetFace = face;
    }

private:
    const UTextureRenderTargetCube* Owner; // 0x54
    FTextureCubeRHIRef TextureCubeRHI;     // 0x58
    FSurfaceRHIRef CubeFaceSurfacesRHI[6]; // 0x5c
    INT CurrentTargetFace = 0;             // 0x104
};

// the textures whose mips come and go with the distance
extern FTextureLinkedListMirror* GStreamableTextures;       // 82bfa9a0
extern FTextureLinkedListMirror* GNextStreamableTexture;    // 82bfa9a4, where the next look at them starts
extern INT GNumStreamableTextures;                          // 82bfa9a8
