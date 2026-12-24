// baked light in textures and in vertices.
#pragma once

#include "EngineClasses.h"
#include "UnRenderResource.h"

class ULightMapTexture2D : public UTexture2D {
    DECLARE_CLASS(ULightMapTexture2D, UTexture2D, UObject, 0x10000000, "Engine", "Engine")

    void Serialize(FArchive& ar) override;
    FString GetDesc() override; // 82528ca8
};

constexpr INT NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS = 3;

class FLightMap2D : public FLightMap {
public:
    ULightMapTexture2D* Textures[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS] = {}; // 0x14
    FVector ScaleVectors[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS] = {};         // 0x20, with a w of 1 on the console
    FVector2D CoordinateScale{};                                              // 0x50
    FVector2D CoordinateBias{};                                               // 0x58

    void AddReferencedObjects(TArray<UObject*>& objects) override; // 82528d08
    void Serialize(FArchive& ar) override;                         // 82528d60
    UBOOL IsReady() const override;                                // 825299a0
    FLightMap2D* GetLightMap2D() override { return this; }
};

// the light of one vertex from the three directions
struct FQuantizedDirectionalLightSample {
    FColor Coefficients[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS];
};
struct FQuantizedDirectionalLightSampleBulkData : FUntypedBulkData {
    INT GetElementSize() const override { return sizeof(FQuantizedDirectionalLightSample); } // 824d97d0
    void SerializeElement(FArchive& ar, void* data, INT element) override;                   // 82529498
};

class FLightMap1D : public FLightMap, public FVertexBuffer, public FDeferredCleanupInterface {
public:
    UObject* Owner = nullptr;                                         // 0x30
    FQuantizedDirectionalLightSampleBulkData DirectionalSamples;      // 0x34
    void* CachedSampleData = nullptr;                                 // 0x64, for the device
    FVector ScaleVectors[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS] = {}; // 0x70

    void Serialize(FArchive& ar) override; // 82529240
    void InitResources() override;         // 82529300
    void Cleanup() override;               // 82529950
    FLightMap1D* GetLightMap1D() override { return this; }
    void InitRHI() override;               // 825293b0
    void FinishCleanup() override { delete this; }
};
