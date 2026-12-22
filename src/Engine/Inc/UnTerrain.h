// the material of a terrain: some of its layers put together for the patches that need them.
#pragma once

#include "UnMaterial.h"

// which of the weighted materials are used
struct FTerrainMaterialMask {
    QWORD BitMask = 0; // 0x00
    INT NumBits = 0;   // 0x08
};
FArchive& operator<<(FArchive& ar, FTerrainMaterialMask& mask); // 825aa040

class FTerrainMaterial : public FMaterial, public FMaterialInstance {
public:
    ATerrain* Terrain = nullptr;     // 0x8c
    INT Field90 = 0;
    INT Field94 = 0;
    UObject* Material = nullptr;     // 0x98
    FTerrainMaterialMask Mask;       // 0x9c
    TArray<FGuid> MaterialIds;       // 0xa8, the materials it was made from

    UBOOL GetVectorValue(const FName& name, FLinearColor& value) const override { NOT_DECOMPILED(0x82118e48); }
    UBOOL GetScalarValue(const FName& name, FLOAT& value) const override { NOT_DECOMPILED(0x82118e48); }
    UBOOL GetTextureValue(const FName& name, const void*& value) const override { NOT_DECOMPILED(0x82118e48); }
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
    UObject* Material = nullptr;    // 0x2c
};
FArchive& operator<<(FArchive& ar, FTerrainWeightedMaterial& material); // 824c4ee8
