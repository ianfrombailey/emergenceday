// textures.
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnLightMap.h"
#include "UnTextureLOD.h"
#include "UnTextureResource.h"
#include "UnCountMem.h"
#include "UnLinker.h"
#include "UnWorld.h"
#include <algorithm>
#include <cstring>
#include <thread>
#include "UnConfig.h"
#include "UnMisc.h"
#include "UnScript.h"

IMPLEMENT_CLASS(ULightMapTexture2D)

// 82542118
static void InitializeTextureValues(UTexture* texture)
{
    texture->SRGB = 1;
    for (FLOAT& value : texture->UnpackMin)
        value = 0.f;
    for (FLOAT& value : texture->UnpackMax)
        value = 1.f;
}

void UTextureMovie::InitializeIntrinsicPropertyValues() { InitializeTextureValues(this); }
void UTextureCube::InitializeIntrinsicPropertyValues() { InitializeTextureValues(this); }
// 824c8478
void UTexture2D::InitializeIntrinsicPropertyValues() { InitializeTextureValues(this); }

// files older than 0x10a have the data as a lazy array
static void SerializeBulk(FArchive& ar, FByteBulkData& data, UObject* owner)
{
    if (ar.ArVer < 0x10a)
        data.SerializeLazyArray(ar, owner);
    else
        data.Serialize(ar, owner);
}

// 8249e0c8
void UTexture::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeBulk(ar, SourceArt, this);
    if (ar.ArVer > 0xe5)
        return;
    if (IsA(ULightMapTexture2D::StaticClass()) || IsA(UShadowMapTexture2D::StaticClass()))
        LODGroup = 11;
    else
        LODGroup = CompressionSettings == 1 ? 1 : 0; // normal maps have a group of their own
}

// 8253f108: the size and format were native data before they were properties
void UTexture2D::SerializeMips(FArchive& ar)
{
    if (ar.ArVer < 0x129) {
        INT sizeX = 0, sizeY = 0;
        DWORD format = 0;
        ar << sizeX << sizeY << format;
        SizeX = sizeX;
        SizeY = sizeY;
        Format = static_cast<BYTE>(format);
    }
    ar.CountBytes(Mips.Items.ArrayNum * sizeof(FTexture2DMipMap*), Mips.Items.ArrayMax * sizeof(FTexture2DMipMap*)); // 82540a80
    INT count = Mips.Num();
    ar << count;
    if (ar.ArIsLoading) {
        Mips.Empty(count);
        for (INT i = 0; i < count; i++)
            Mips.Add();
    }
    for (INT i = 0; i < count; i++) { // 8253f080
        SerializeBulk(ar, Mips(i).Data, this);
        ar << Mips(i).SizeX << Mips(i).SizeY;
    }
}

// 8253f1c8
void UTexture2D::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeMips(ar);
    if (ar.ArIsLoading && ar.ArIsPersistent)
        bHasBeenLoadedFromPersistentArchive = 1;
}

// 82528c50: older light and shadow maps have their mips in front of the part of the texture
static void SerializeMapTexture(UTexture2D* texture, FArchive& ar)
{
    if (ar.ArVer >= 0x129) {
        texture->UTexture2D::Serialize(ar);
        return;
    }
    texture->SerializeMips(ar);
    texture->UTexture::Serialize(ar);
}
void ULightMapTexture2D::Serialize(FArchive& ar) { SerializeMapTexture(this, ar); }
void UShadowMapTexture2D::Serialize(FArchive& ar) { SerializeMapTexture(this, ar); }
// 82528ca8
FString ULightMapTexture2D::GetDesc() { return Printf(TEXT("Lightmap: %dx%d [%s]"), SizeX, SizeY, GPixelFormats[Format].Name); }
// 82538918
FString UShadowMapTexture2D::GetDesc() { return Printf(TEXT("Shadowmap: %dx%d [%s]"), SizeX, SizeY, GPixelFormats[Format].Name); }

// 82542158
void UTextureMovie::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeBulk(ar, Data, this);
}

// 82540db0
void UTextureCube::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x129) {
        INT sizeX = 0, sizeY = 0, numMips = 0;
        BYTE format = 0;
        ar << sizeX << sizeY << format << numMips;
    }
}

// 82542a18
void UTextureRenderTarget2D::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x129) {
        INT numMips = 0;
        ar << SizeX << SizeY << Format << numMips;
    }
}

// 82543238
void UTextureRenderTargetCube::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x129) {
        INT sizeY = 0, numMips = 0;
        ar << SizeX << sizeY << Format << numMips;
    }
}

// ---- mips by texture group
FTextureLODSettings GTextureLODSettings;

static INT CeilLogTwo(DWORD x)
{
    INT log = 0;
    while (log < 32 && (1ull << log) < x)
        log++;
    return log;
}

void FTextureLODSettings::Initialize(const TCHAR* file, const TCHAR* section)
{
    memset(Groups, 0, sizeof(Groups));
    static constexpr struct { INT Group; const TCHAR* Name; } groups[] = {
        { 2, TEXT("TEXTUREGROUP_Character") }, { 3, TEXT("TEXTUREGROUP_CharacterNormalMap") }, { 8, TEXT("TEXTUREGROUP_Effects") },
        { 11, TEXT("TEXTUREGROUP_LightAndShadowMap") }, { 12, TEXT("TEXTUREGROUP_RenderTarget") }, { 9, TEXT("TEXTUREGROUP_Skybox") },
        { 10, TEXT("TEXTUREGROUP_UI") }, { 6, TEXT("TEXTUREGROUP_Vehicle") }, { 7, TEXT("TEXTUREGROUP_VehicleNormalMap") },
        { 4, TEXT("TEXTUREGROUP_Weapon") }, { 5, TEXT("TEXTUREGROUP_WeaponNormalMap") }, { 0, TEXT("TEXTUREGROUP_World") },
        { 1, TEXT("TEXTUREGROUP_WorldNormalMap") },
    };
    for (const auto& group : groups)
        ReadEntry(group.Group, group.Name, file, section);
}

// a line like (MinLODSize=256,MaxLODSize=1024,LODBias=0)
void FTextureLODSettings::ReadEntry(INT group, const TCHAR* name, const TCHAR* file, const TCHAR* section)
{
    FString line;
    if (!GConfig->GetString(section, name, line, file))
        return;
    const auto read = [&line](const TCHAR* key, INT keyLength, INT& value) {
        const TCHAR* found = appStrfind(*line, key);
        if (found)
            value = appAtoi(found + keyLength);
        return found != nullptr;
    };
    INT size = 0;
    if (read(TEXT("MinLODSize="), 11, size))
        Groups[group].MinLODMipCount = CeilLogTwo(size);
    if (read(TEXT("MaxLODSize="), 11, size))
        Groups[group].MaxLODMipCount = CeilLogTwo(size);
    read(TEXT("LODBias="), 8, Groups[group].LODBias);
}

INT FTextureLODSettings::CalculateLODBias(const UTexture* texture) const
{
    const FGroup& group = Groups[texture->LODGroup];
    const FLOAT height = texture->GetSurfaceHeight();
    const FLOAT width = texture->GetSurfaceWidth();
    const INT mips = CeilLogTwo(static_cast<INT>(width - height < 0.f ? height : width));
    INT wanted = mips - texture->LODBias - group.LODBias;
    if (wanted < group.MinLODMipCount)
        wanted = group.MinLODMipCount;
    else if (wanted >= group.MaxLODMipCount)
        wanted = group.MaxLODMipCount;
    return mips - wanted < 0 ? 0 : mips - wanted;
}

void USurface::execGetSurfaceWidth(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetSurfaceWidth();
}
void USurface::execGetSurfaceHeight(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetSurfaceHeight();
}

// 824c84b0, 824c8490, 825417c0, 825417e0 (also the width of a movie), 82542818
FLOAT UTexture2D::GetSurfaceWidth() const { return static_cast<FLOAT>(SizeX); }
FLOAT UTexture2D::GetSurfaceHeight() const { return static_cast<FLOAT>(SizeY); }
FLOAT UTextureCube::GetSurfaceWidth() const { return static_cast<FLOAT>(SizeX); }
FLOAT UTextureCube::GetSurfaceHeight() const { return static_cast<FLOAT>(SizeY); }
FLOAT UTextureMovie::GetSurfaceWidth() const { return static_cast<FLOAT>(SizeX); }
FLOAT UTextureMovie::GetSurfaceHeight() const { return static_cast<FLOAT>(SizeY); }

// 825411d8
UTexture2D* UTextureCube::GetFace(INT face) const
{
    UTexture2D* const faces[] = { FacePosX, FaceNegX, FacePosY, FaceNegY, FacePosZ, FaceNegZ };
    return face >= 0 && face < 6 ? faces[face] : nullptr;
}

// ---- flip book. the methods are numbered by bits: 1 goes down before it goes along, 2 from the right, 4 from the bottom, 8 is random

// 82541cf8
void UTextureFlipBook::SetStartFrame()
{
    if (FBMethod > 7)
        return;
    CurrentRow = FBMethod & 4 ? VerticalImages - 1 : 0;
    CurrentColumn = FBMethod & 2 ? HorizontalImages - 1 : 0;
}
void UTextureFlipBook::Play() { bPaused = bStopped = 0; } // 82541808
void UTextureFlipBook::Pause() { bPaused = 1; }           // 82541818
void UTextureFlipBook::Stop()                             // 82541828
{
    TimeIntoMovie = 0.f;
    TimeSinceLastFrame = 0.f;
    bStopped = 1;
    SetStartFrame();
}
void UTextureFlipBook::SetCurrentFrame(INT row, INT column) // 82541848
{
    // the two limits are the wrong way round in the original
    if (row >= HorizontalImages || column >= VerticalImages)
        return;
    CurrentRow = row;
    CurrentColumn = column;
}

// 82541870
void UTextureFlipBook::Tick(FLOAT deltaTime)
{
    if (bPaused || bStopped)
        return;
    TimeIntoMovie += deltaTime;
    TimeSinceLastFrame += deltaTime;
    if (TimeSinceLastFrame < FrameTime)
        return;
    if (FBMethod < 8) {
        // steps one way, and one line the other way at the end
        const auto step = [](INT& value, INT count, bool back) {
            const INT next = back ? value - 1 : value + 1;
            const bool inside = back ? next >= 0 : next < count;
            if (inside)
                value = next;
            return inside;
        };
        const bool left = (FBMethod & 2) != 0, up = (FBMethod & 4) != 0;
        const INT firstRow = up ? VerticalImages - 1 : 0, firstColumn = left ? HorizontalImages - 1 : 0;
        if (FBMethod & 1) {
            if (!step(CurrentRow, VerticalImages, up)) {
                if (step(CurrentColumn, HorizontalImages, left))
                    CurrentRow = firstRow;
                else if (bLooping)
                    SetStartFrame();
            }
        } else if (!step(CurrentColumn, HorizontalImages, left)) {
            if (step(CurrentRow, VerticalImages, up))
                CurrentColumn = firstColumn;
            else if (bLooping)
                SetStartFrame();
        }
    } else if (FBMethod == 8) {
        CurrentColumn = static_cast<INT>(static_cast<FLOAT>(HorizontalImages) * static_cast<FLOAT>(appRand()) * 3.0518509e-05f);
        CurrentRow = static_cast<INT>(static_cast<FLOAT>(VerticalImages) * static_cast<FLOAT>(appRand()) * 3.0518509e-05f);
    }
    TimeSinceLastFrame = 0.f;
}

void UTextureFlipBook::GetTextureOffset(FLOAT* offset) const // 82541f38
{
    offset[0] = static_cast<FLOAT>(CurrentColumn) * HorizontalScale;
    offset[1] = static_cast<FLOAT>(CurrentRow) * VerticalScale;
}
void UTextureFlipBook::GetTextureScale(FLOAT* scale) const // 82541f88
{
    scale[0] = HorizontalScale;
    scale[1] = VerticalScale;
}

void UTextureFlipBook::execPlay(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Play();
}
void UTextureFlipBook::execPause(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Pause();
}
void UTextureFlipBook::execStop(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Stop();
}
void UTextureFlipBook::execSetCurrentFrame(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(row);
    P_GET_INT(column);
    P_FINISH;
    SetCurrentFrame(row, column);
}

// ---- the resource of a texture
void UTexture::PreSave()
{
    if (!DeferCompression)
        return;
    Compress();
    DeferCompression = 0;
}

void UTexture::PostLoad()
{
    Super::PostLoad();
    RGBE = CompressionSettings == 5;
    if (IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject))
        return;
    CachedCombinedLODBias = GTextureLODSettings.CalculateLODBias(this);
    // the faces of a cube are read by the cube
    if (Outer && Outer->IsA(UTextureCube::StaticClass()))
        return;
    UpdateResource();
}

static void BeginReleaseTexture(UTexture* texture)
{
    BeginReleaseResource(texture->Resource);
    BeginFence(texture->Resource->ReleaseFence);
    texture->bAsyncResourceReleaseHasBeenStarted = 1;
}
void UTexture::BeginDestroy()
{
    Super::BeginDestroy();
    if (!UpdateStreamingStatus() && Resource)
        BeginReleaseTexture(this);
}
UBOOL UTexture::IsReadyForFinishDestroy()
{
    if (UpdateStreamingStatus())
        return 0;
    if (!bAsyncResourceReleaseHasBeenStarted && Resource) {
        BeginReleaseTexture(this);
        return 0;
    }
    return !Resource || Resource->ReleaseFence == 0;
}
void UTexture::FinishDestroy()
{
    Super::FinishDestroy();
    delete Resource;
    Resource = nullptr;
}

void UTexture::PreEditChange(UProperty* property)
{
    Super::PreEditChange(property);
    if (Resource)
        ReleaseResource();
}
void UTexture::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    static constexpr const TCHAR* compressionNames[] = { TEXT("RGBE"), TEXT("CompressionNoAlpha"), TEXT("CompressionNone"),
        TEXT("CompressionNoMipmaps"), TEXT("CompressionFullDynamicRange"), TEXT("CompressionSettings") };
    bool compress = !property;
    if (property) {
        const FString name = property->GetName();
        for (const TCHAR* other : compressionNames)
            compress |= appStricmp(*name, other) == 0;
    }
    if (compress) {
        const UBOOL noneBefore = CompressionNone;
        // these are small, a wait does not pay for them
        if (LODGroup != 0 && LODGroup != 1 && LODGroup != 3)
            DeferCompression = 0;
        if (DeferCompression)
            CompressionNone = 1;
        Compress();
        if (DeferCompression)
            CompressionNone = noneBefore;
    }
    CachedCombinedLODBias = GTextureLODSettings.CalculateLODBias(this);
    UpdateResource();
}

void UTexture::ReleaseResource()
{
    ReleaseResourceAndFlush(Resource);
    delete Resource;
    Resource = nullptr;
}
void UTexture::UpdateResource()
{
    if (Resource)
        ReleaseResource();
    if (HasAnyFlags(RF_ClassDefaultObject))
        return;
    Resource = CreateResource();
    if (Resource)
        BeginInitResource(Resource);
}

// ---- 2d
void UTexture2D::BeginDestroy()
{
    Super::BeginDestroy();
    CancelPendingMipChangeRequest();
    UnlinkStreaming();
}
static const TCHAR* DeferredMark(const UTexture* texture) { return texture->DeferCompression ? TEXT("*") : TEXT(""); }
FString UTexture2D::GetDesc() { return Printf(TEXT("%dx%d[%s%s]"), SizeX, SizeY, GPixelFormats[Format].Name, DeferredMark(this)); }
INT UTexture2D::GetResourceSize()
{
    INT size = static_cast<INT>(FArchiveCountMem(this).GetMax());
    for (INT i = 0; i < Mips.Num(); i++)
        size += Mips(i).Data.GetBulkDataSize();
    return size;
}
INT UTexture2D::GetSize(INT mipCount) const
{
    INT size = 0;
    for (INT i = std::max(0, Mips.Num() - mipCount); i < Mips.Num(); i++)
        size += Mips(i).Data.GetBulkDataSize();
    return size;
}
void UTexture2D::UpdateResource()
{
    // (the vita's c++ library has an empty yield)
    while (UpdateStreamingStatus())
        appSleep(0);
    Super::UpdateResource();
}

// a texture without a picture yet, of one mip
void UTexture2D::Init(INT sizeX, INT sizeY)
{
    if (Mips.Num()) {
        INT fence = 0; // the render thread may still read the old ones
        BeginFence(fence);
        WaitForFence(fence);
        Mips.Empty();
    }
    SizeX = sizeX;
    SizeY = sizeY;
    Format = PF_A8R8G8B8;
    FTexture2DMipMap& mip = Mips.Add();
    mip.SizeX = sizeX;
    mip.SizeY = sizeY;
    mip.Data.Lock();
    mip.Data.Realloc(CalculateImageBytes(sizeX, sizeY, Format));
    mip.Data.Unlock();
}

void UTexture2D::LinkStreaming()
{
    StreamableTexturesLink.Element = this;
    StreamableTexturesLink.Next = GStreamableTextures;
    StreamableTexturesLink.PrevLink = &GStreamableTextures;
    if (GStreamableTextures)
        GStreamableTextures->PrevLink = &StreamableTexturesLink.Next;
    GStreamableTextures = &StreamableTexturesLink;
    GNumStreamableTextures++;
}
void UTexture2D::UnlinkStreaming()
{
    FTextureLinkedListMirror& link = StreamableTexturesLink;
    if (GNextStreamableTexture == &link)
        GNextStreamableTexture = nullptr;
    if (link.PrevLink)
        GNumStreamableTextures--;
    if (link.Next)
        static_cast<FTextureLinkedListMirror*>(link.Next)->PrevLink = link.PrevLink;
    if (link.PrevLink)
        *static_cast<void**>(link.PrevLink) = link.Next;
    link.Next = nullptr;
    link.PrevLink = nullptr;
}

// a texture streams when its mips can be read from the file of its package later
FTextureResource* UTexture2D::CreateResource()
{
    FString file;
    bIsStreamable = 0;
    if (bHasBeenLoadedFromPersistentArchive && GPackageFileCache->FindPackageFile(*GetOutermost()->GetName(), nullptr, file))
        bIsStreamable = 1;
    if (GEngine && !GEngine->bUseTextureStreaming)
        bIsStreamable = 0;

    // the mips of the tail share one block, so they come together
    const INT tail = std::max(0, Mips.Num() - MipTailBaseIdx);
    if (Mips.Num() == 0)
        RequestedMips = 0;
    else if (bIsStreamable && !NeverStream)
        RequestedMips = std::max(std::min(Mips.Num(), 7), tail);
    else
        RequestedMips = std::max(1, std::max(std::min(Mips.Num() - CachedCombinedLODBias, 13), tail));
    ResidentMips = RequestedMips;

    UnlinkStreaming();
    if (bIsStreamable)
        LinkStreaming();
    return RequestedMips > 0 ? new FTexture2DResource(this, RequestedMips, file) : nullptr;
}

UBOOL UTexture2D::UpdateStreamingStatus()
{
    if (ResidentMips == RequestedMips)
        return 0;
    if (PendingMipChangeRequestStatus.Value == 2) {
        static_cast<FTexture2DResource*>(Resource)->BeginFinalizeMipCount();
    } else if (PendingMipChangeRequestStatus.Value == 0) {
        // (asked first: the refusal is taken off either way)
        const bool refused = Resource && static_cast<FTexture2DResource*>(Resource)->TakeMipChangeRefusal();
        if (bHasCancelationPending || refused) {
            RequestedMips = ResidentMips;
            bHasCancelationPending = 0;
        } else {
            ResidentMips = RequestedMips;
        }
        return 0;
    }
    return 1;
}
UBOOL UTexture2D::CancelPendingMipChangeRequest()
{
    if (!bHasCancelationPending && PendingMipChangeRequestStatus.Value > 1) {
        bHasCancelationPending = 1;
        static_cast<FTexture2DResource*>(Resource)->BeginCancelUpdate();
    }
    return bHasCancelationPending;
}

// ---- cube
void UTextureCube::PostLoad()
{
    Validate();
    Super::PostLoad();
}
void UTextureCube::PostEditChange(UProperty* property)
{
    Validate();
    Super::PostEditChange(property);
}
FString UTextureCube::GetDesc()
{
    return Printf(TEXT("Cube: %dx%d [%s]%s"), SizeX, SizeY, GPixelFormats[Format].Name, DeferCompression ? TEXT("DC") : TEXT(""));
}
FTextureResource* UTextureCube::CreateResource()
{
    Validate();
    return new FTextureCubeResource(this);
}

// all six faces must be there and be alike. a cube that is not valid is one black pixel.
void UTextureCube::Validate()
{
    bIsCubemapValid = 0;
    if (FacePosX && FaceNegX && FacePosY && FaceNegY && FacePosZ && FaceNegZ) {
        Format = FacePosX->Format;
        SizeX = FacePosX->SizeX;
        SizeY = FacePosX->SizeY;
        NumMips = FacePosX->Mips.Num();
        bool alike = SizeX == SizeY && SizeX > 0;
        for (INT i = 1; i < 6; i++) {
            const UTexture2D* face = GetFace(i);
            alike &= face->Format == Format && face->SizeX == SizeX && face->SizeY == SizeY && face->Mips.Num() == NumMips;
        }
        bIsCubemapValid = alike;
    }
    if (!bIsCubemapValid) {
        SizeX = SizeY = NumMips = 1;
        Format = PF_A8R8G8B8;
        return;
    }
    NumMips = std::min(NumMips, 13);
    for (INT i = 0; i < 6; i++) {
        const UTexture2D* face = GetFace(i);
        const INT count = face->Mips.Num();
        NumMips = std::min(NumMips, count - GTextureLODSettings.CalculateLODBias(face));
        if (NumMips > 0 && count - NumMips >= 0)
            SizeX = std::min(SizeX, face->Mips(count - NumMips).SizeX);
    }
}

// ---- flip book
void UTextureFlipBook::UpdateScales()
{
    FrameTime = 1.f / FrameRate;
    HorizontalScale = 1.f / static_cast<FLOAT>(HorizontalImages);
    VerticalScale = 1.f / static_cast<FLOAT>(VerticalImages);
    SetStartFrame();
}
void UTextureFlipBook::PostLoad()
{
    Super::PostLoad();
    UpdateScales();
    if (!bAutoPlay) {
        bPaused = 1;
        bStopped = 0;
    }
}
void UTextureFlipBook::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    UpdateScales();
}
FString UTextureFlipBook::GetDesc()
{
    return Printf(TEXT("%dx%d[%s%s] %dx%d"), SizeX, SizeY, GPixelFormats[Format].Name, DeferredMark(this), HorizontalImages, VerticalImages);
}

// ---- movie
static bool IsPowerOfTwo(INT value) { return (value & (value - 1)) == 0; }

// only sizes that are a power of two can repeat
void UTextureMovie::ClampAddress()
{
    if (!IsPowerOfTwo(SizeX))
        AddressX = TA_Clamp;
    if (!IsPowerOfTwo(SizeY))
        AddressY = TA_Clamp;
}
void UTextureMovie::InitDecoder()
{
    Format = Decoder->GetFormat();
    const INT size = CalculateImageBytes(SizeX, SizeY, Format);
    CurrentFrame.Empty(size);
    CurrentFrame.AddZeroed(size);
}
void UTextureMovie::PostLoad()
{
    Super::PostLoad();
    if (!HasAnyFlags(RF_ClassDefaultObject)) {
        Decoder = static_cast<UCodecMovie*>(StaticConstructObject(DecoderClass, GObjTransientPkg));
        UBOOL opened = 0;
        if (Decoder && Linker && MovieStreamSource == MovieStream_File) {
            opened = Decoder->Open(Linker->Filename, Data.BulkDataOffsetInFile, Data.GetBulkDataSize());
        } else if (Decoder) {
            void* movie = nullptr;
            Data.GetCopy(&movie);
            opened = Decoder->Open(movie, Data.GetBulkDataSize());
        }
        if (!opened) {
            Decoder = static_cast<UCodecMovie*>(StaticConstructObject(UCodecMovieFallback::StaticClass(), GObjTransientPkg));
            Decoder->Open(nullptr, 0);
        }
        SizeX = Decoder->GetSizeX();
        SizeY = Decoder->GetSizeY();
        InitDecoder();
        Decoder->GetFrameData(CurrentFrame.GetData(), CurrentFrame.Num());
        Decoder->GetMovieTime();
        Stopped = !AutoPlay;
    }
    ClampAddress();
}
void UTextureMovie::FinishDestroy()
{
    if (!HasAnyFlags(RF_ClassDefaultObject))
        Decoder->Close();
    Super::FinishDestroy();
}
void UTextureMovie::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    ClampAddress();
}
FString UTextureMovie::GetDesc()
{
    return Printf(TEXT("%dx%d [%s], %.1f sec"), SizeX, SizeY, GPixelFormats[Format].Name, static_cast<DOUBLE>(Decoder->GetDuration()));
}
// 82541fa0
void UTextureMovie::Tick(FLOAT deltaTime)
{
    if (Paused || Stopped || GWorld->IsPaused())
        return;
    TimeIntoMovie += deltaTime;
    TimeSinceLastFrame += deltaTime;
}

void UTextureMovie::Play() { Paused = Stopped = 0; }
void UTextureMovie::Pause() { Paused = 1; }
void UTextureMovie::Stop()
{
    TimeIntoMovie = 0.f;
    TimeSinceLastFrame = 0.f;
    Stopped = 1;
    Decoder->ResetStream();
}
// copies the picture to memory whose lines are stride bytes apart
void UTextureMovie::GetFrame(void* dest, INT, DWORD stride)
{
    const FPixelFormatInfo& info = GPixelFormats[Format];
    const DWORD line = static_cast<DWORD>(SizeX) / info.BlockSizeX * info.BlockBytes;
    const DWORD lines = static_cast<DWORD>(SizeY) / info.BlockSizeY;
    for (DWORD i = 0; i < lines; i++)
        memcpy(static_cast<BYTE*>(dest) + i * stride, CurrentFrame.GetData() + i * line, line);
}

// ---- the movie that is shown when there is no decoder: one pixel that changes its color
UBOOL UCodecMovieFallback::Open(void*, DWORD)
{
    PlaybackDuration = 1.f;
    CurrentTime = 0.f;
    return 1;
}
UBOOL UCodecMovieFallback::Open(const FString&, DWORD, DWORD) { return Open(nullptr, 0); }
UBOOL UCodecMovieFallback::GetFrameData(void* dest, DWORD)
{
    CurrentTime += 1.f / GetFrameRate();
    if (CurrentTime > PlaybackDuration)
        return 0;
    const FLOAT ratio = PlaybackDuration / CurrentTime;
    const DWORD green = static_cast<BYTE>(static_cast<INT>((ratio - static_cast<FLOAT>(static_cast<INT>(ratio))) * 255.f));
    const DWORD color = 0xffff0000 | green << 8;
    memcpy(dest, &color, sizeof(color));
    return 1;
}

// ---- render targets
static INT LimitTargetSize(INT size, DWORD blockSize)
{
    return std::clamp(static_cast<INT>(static_cast<DWORD>(size) / blockSize * blockSize), 1, 2048);
}
void UTextureRenderTarget2D::PostEditChange(UProperty* property)
{
    SizeX = LimitTargetSize(SizeX, GPixelFormats[Format].BlockSizeX);
    SizeY = LimitTargetSize(SizeY, GPixelFormats[Format].BlockSizeY);
    Super::PostEditChange(property);
}
FString UTextureRenderTarget2D::GetDesc() { return Printf(TEXT("Render to Texture %dx%d[%s]"), SizeX, SizeY, GPixelFormats[Format].Name); }
FTextureResource* UTextureRenderTarget2D::CreateResource() { return new FTextureRenderTarget2DResource(this); }

void UTextureRenderTargetCube::PostEditChange(UProperty* property)
{
    SizeX = LimitTargetSize(SizeX, GPixelFormats[Format].BlockSizeX);
    Super::PostEditChange(property);
}
FString UTextureRenderTargetCube::GetDesc()
{
    return Printf(TEXT("Render to Texture Cube %dx%d[%s]"), SizeX, SizeX, GPixelFormats[Format].Name);
}
FTextureResource* UTextureRenderTargetCube::CreateResource() { return new FTextureRenderTargetCubeResource(this); }
