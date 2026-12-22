#include "UnTerrain.h"
#include "UnLinker.h"
#include "UnMisc.h"

FArchive& operator<<(FArchive& ar, FTerrainMaterialMask& mask)
{
    ar << mask.NumBits;
    if (ar.ArVer >= 0x110)
        return ar << mask.BitMask;
    mask.BitMask = 0;
    for (INT i = 0; i < (mask.NumBits + 31) / 32; i++) {
        INT bits = 0;
        ar << bits;
        mask.BitMask |= static_cast<QWORD>(static_cast<long long>(bits)) << (i * 32);
    }
    return ar;
}

FArchive& operator<<(FArchive& ar, FTerrainMaterial& resource)
{
    if (ar.ArVer > 0x129)
        resource.Serialize(ar);
    SerializeObject(ar, resource.Material) << resource.Mask;
    if (ar.ArVer < 0x129) {
        FGuid id{};
        ar << id;
    }
    if (ar.ArVer < 0x15e)
        resource.MaterialIds.Empty();
    else
        ar << resource.MaterialIds;
    return ar;
}

FArchive& operator<<(FArchive& ar, FTerrainWeightedMaterial& material)
{
    SerializeObject(ar, material.Terrain) << material.Data;
    return SerializeObject(ar, material.Material) << material.Field1C;
}

// 824bb958
void ATerrain::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Heights;
    const INT vertices = NumVerticesX * NumVerticesY;
    const INT version = ar.ArIsLoading && Linker ? Linker->ArVer : 0x7fffffff;
    if (version >= 0x103)
        ar << InfoData;
    if (version < 0x103 || (version < 0x107 && InfoData.Num() < vertices)) {
        InfoData.Empty(vertices);
        InfoData.AddZeroed(vertices);
    }
    ar << AlphaMaps; // 824c5cd0
    if (!ar.ArIsSaving && !ar.ArIsLoading)
        ar << reinterpret_cast<TArray<FTerrainWeightedMaterial>&>(WeightedMaterials); // 824c5eb0
    if (ar.ArVer > 0x166)
        ar << WeightedTextureMaps;

    if (ar.ArIsLoading) {
        if (version < 200)
            NOT_DECOMPILED(0x824c60c8); // the materials were an array of structs
        ar << CachedMaterialCount;
        CachedMaterials = new FTerrainMaterial*[CachedMaterialCount];
        for (INT i = 0; i < CachedMaterialCount; i++) {
            CachedMaterials[i] = new FTerrainMaterial;
            ar << *CachedMaterials[i];
        }
    } else if (ar.ArIsSaving) {
        INT count = 0;
        for (INT i = 0; i < CachedMaterialCount; i++)
            count += CachedMaterials[i] != nullptr;
        ar << count;
        for (INT i = 0; i < CachedMaterialCount; i++)
            if (CachedMaterials[i])
                ar << *CachedMaterials[i];
    }
    if (ar.ArVer < 0x15e)
        MarkPackageDirty();
}
