// the material of a terrain: some of its layers put together for the patches that need them.
#pragma once

#include "EngineEnums.h"
#include "UnMaterial.h"

// which of the weighted materials are used
struct FTerrainMaterialMask {
    QWORD BitMask = 0; // 0x00
    INT NumBits = 0;   // 0x08
};
FArchive& operator<<(FArchive& ar, FTerrainMaterialMask& mask); // 825aa040

class FTerrainMaterial : public FMaterial, public FMaterialInstance {
public:
    TArray<UTexture2D*> WeightMaps;  // 0x8c, how much of each layer, four to a texture
    ATerrain* Terrain = nullptr;     // 0x98
    FTerrainMaterialMask Mask;       // 0x9c
    TArray<FGuid> MaterialIds;       // 0xa8, the materials it was made from

    UBOOL GetVectorValue(const FName& name, FLinearColor& value) const override; // 825ab410
    UBOOL GetScalarValue(const FName& name, FLOAT& value) const override; // 825ab4e0
    UBOOL GetTextureValue(const FName& name, const void*& value) const override; // 825ab590
    const FMaterial* GetMaterial() const override { return this; } // 824b94f8

    INT CompileProperty(BYTE property, FMaterialCompiler* compiler) const override { NOT_DECOMPILED(0x825aac18); }
    UBOOL IsTwoSided() const override { return 0; }
    UBOOL IsLightFunction() const override { return 0; }
    UBOOL IsWireframe() const override { return 0; }
    UBOOL IsDistorted() const override { return 0; }
    UBOOL IsSpecialEngineMaterial() const override { return 0; }
    UBOOL IsTerrainMaterial() const override { return 1; } // 823e2388
    UBOOL IsMasked() const override { return 0; }
    BYTE GetBlendMode() const override { return BLEND_Opaque; }
    BYTE GetLightingModel() const override { return MLM_Phong; }
    FLOAT GetOpacityMaskClipValue() const override { return 0.f; } // 825147c0
    FString GetFriendlyName() const override; // 825ab1f0

private:
    UMaterialInstance* GetLayerMaterial(INT layer) const;
};
FArchive& operator<<(FArchive& ar, FTerrainMaterial& resource); // 825ab7a0

// how much of a material each vertex has
struct FTerrainWeightedMaterial {
    virtual ~FTerrainWeightedMaterial() = default;
    TArray<BYTE> Data;              // 0x04
    INT Field10 = 0;
    INT Field14 = 0;
    UObject* Terrain = nullptr;     // 0x18
    INT Field1C = 0;                // 0x1c
    INT Field20[3]{};
    UTerrainMaterial* Material = nullptr; // 0x2c
};
FArchive& operator<<(FArchive& ar, FTerrainWeightedMaterial& material); // 824c4ee8
