// textures.
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnLightMap.h"
#include "UnTextureLOD.h"
#include <cstring>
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
// 824c8478: goes through slot 0xe4 of the vtable, which is not read yet
void UTexture2D::InitializeIntrinsicPropertyValues() { NOT_DECOMPILED(0x824c8478); }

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
        CurrentColumn = static_cast<INT>(static_cast<FLOAT>(HorizontalImages) * static_cast<FLOAT>(rand() & 0x7fff) * 3.0518509e-05f);
        CurrentRow = static_cast<INT>(static_cast<FLOAT>(VerticalImages) * static_cast<FLOAT>(rand() & 0x7fff) * 3.0518509e-05f);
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
