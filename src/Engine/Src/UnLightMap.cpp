#include "UnLightMap.h"
#include "UnLinker.h"
#include "UnSkeletalMesh.h"
#include "UnVertexFactory.h"

#include <cstring>

void FLightMap::Serialize(FArchive& ar) { ar << LightGuids; }

// 82456e20 and 825295a8
FArchive& operator<<(FArchive& ar, TRefCountPtr<FLightMap>& lightMap)
{
    enum { LMT_None, LMT_1D, LMT_2D };
    DWORD type = LMT_None;
    if (ar.ArIsSaving && lightMap)
        type = lightMap->GetLightMap1D() ? LMT_1D : lightMap->GetLightMap2D() ? LMT_2D : LMT_None;
    ar << type;
    if (ar.ArIsLoading) {
        // a map of no known type leaves the old one where it is
        if (type == LMT_1D)
            lightMap = new FLightMap1D();
        else if (type == LMT_2D)
            lightMap = new FLightMap2D();
    }
    if (lightMap)
        lightMap->Serialize(ar);
    return ar;
}

void FLightMap2D::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (ULightMapTexture2D* texture : Textures)
        UObject::AddReferencedObject(objects, texture);
}

void FLightMap2D::Serialize(FArchive& ar)
{
    FLightMap::Serialize(ar);
    for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; i++) {
        SerializeObject(ar, Textures[i]);
        ar << ScaleVectors[i];
    }
    ar << CoordinateScale << CoordinateBias;
}

UBOOL FLightMap2D::IsReady() const { return Textures[0] && Textures[1] && Textures[2]; }

void FQuantizedDirectionalLightSampleBulkData::SerializeElement(FArchive& ar, void* data, INT element)
{
    for (FColor& color : static_cast<FQuantizedDirectionalLightSample*>(data)[element].Coefficients) {
        if (ar.ArVer < 0xe4) {
            ar << color.R << color.G << color.B;
            color.A = 0;
        } else {
            DWORD value;
            memcpy(&value, &color, sizeof(value));
            ar << value;
            memcpy(&color, &value, sizeof(value));
        }
    }
}

void FLightMap1D::Serialize(FArchive& ar)
{
    FLightMap::Serialize(ar);
    SerializeObject(ar, Owner);
    DirectionalSamples.FUntypedBulkData::Serialize(ar, Owner);
    for (FVector& scale : ScaleVectors)
        ar << scale;
}

void FLightMap1D::InitResources()
{
    DirectionalSamples.GetCopy(&CachedSampleData);
    BeginInitResource(this);
}

void FLightMap1D::InitRHI()
{
    const DWORD size = DirectionalSamples.GetBulkDataSize();
    const FBufferRHIRef buffer = RHICreateVertexBuffer(size);
    SetBufferRHI(VertexBufferRHI, buffer);
    std::memcpy(RHILockVertexBuffer(buffer, 0, size), CachedSampleData, size);
    appFree(CachedSampleData);
    CachedSampleData = nullptr;
    RHIUnlockBuffer(buffer);
}

void FLightMap1D::Cleanup()
{
    BeginReleaseResource(this);
    BeginCleanup(this);
}

// 82538dd8: the device reads the samples where they are
void UShadowMap1D::InitRHI()
{
    if (Samples.Num())
        SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(Samples.Num() * sizeof(FLOAT), Samples.GetData()));
}
