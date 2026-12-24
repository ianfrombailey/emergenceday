#include "UnTerrain.h"
#include "UnWorld.h"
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
    SerializeObject(ar, resource.Terrain) << resource.Mask;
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

static const TArray<FTerrainWeightedMaterial>& Layers(const ATerrain* terrain)
{
    return reinterpret_cast<const TArray<FTerrainWeightedMaterial>&>(terrain->WeightedMaterials);
}
UMaterialInstance* FTerrainMaterial::GetLayerMaterial(INT layer) const
{
    const UTerrainMaterial* material = Layers(Terrain)(layer).Material;
    return material ? material->Material : nullptr;
}
// the first layer that knows the parameter gives it
UBOOL FTerrainMaterial::GetVectorValue(const FName& name, FLinearColor& value) const
{
    for (INT i = 0; i < Layers(Terrain).Num(); i++) {
        UMaterialInstance* material = GetLayerMaterial(i);
        if (!material)
            material = GEngine->DefaultMaterial;
        if (material && material->GetInstance(0)->GetVectorValue(name, value))
            return 1;
    }
    return 0;
}
UBOOL FTerrainMaterial::GetScalarValue(const FName& name, FLOAT& value) const
{
    for (INT i = 0; i < Layers(Terrain).Num(); i++) {
        const UMaterialInstance* material = GetLayerMaterial(i);
        if (material && material->GetInstance(0)->GetScalarValue(name, value))
            return 1;
    }
    return 0;
}
UBOOL FTerrainMaterial::GetTextureValue(const FName& name, const void*& value) const
{
    static const TCHAR weightMap[] = TEXT("TWeightMap");
    const FString text = name.ToString();
    if (const TCHAR* found = appStrstr(*text, weightMap)) {
        const INT index = appAtoi(found + appStrlen(weightMap));
        if (index < WeightMaps.Num() && WeightMaps(index) && WeightMaps(index)->Resource) {
            value = WeightMaps(index)->Resource;
            return 1;
        }
    }
    for (INT i = 0; i < Layers(Terrain).Num(); i++) {
        const UMaterialInstance* material = GetLayerMaterial(i);
        const FMaterialInstance* instance = material ? material->GetInstance(0) : nullptr;
        if (instance && instance->GetTextureValue(name, value))
            return 1;
    }
    return 0;
}
FString FTerrainMaterial::GetFriendlyName() const
{
    FString names;
    for (INT i = 0; i < Mask.NumBits; i++) {
        if (!(Mask.BitMask & 1ull << i))
            continue;
        if (names.Len())
            names += TEXT("+");
        if (i >= Layers(Terrain).Num())
            names += TEXT("***BADMATINDEX***");
        else if (const UTerrainMaterial* material = Layers(Terrain)(i).Material)
            names += *material->GetName();
        else
            names += TEXT("***NULLMAT***");
    }
    return Printf(TEXT("TerrainMaterialResource:%s"), *names);
}

static const FMaterialResource* GetResource(UMaterialInstance* instance)
{
    const UMaterial* material = instance->GetMaterial();
    return material ? material->MaterialResource : nullptr;
}
void FTerrainMaterial::InitLayerShaders()
{
    InitShaderMap();
    const auto isCurrent = [this] {
        if (MaterialIds.Num() < 1)
            return true;
        INT next = 0;
        for (INT i = 0; i < Mask.NumBits; i++) {
            if (!(Mask.BitMask & 1ull << i))
                continue;
            const UTerrainMaterial* layer = i < Layers(Terrain).Num() ? Layers(Terrain)(i).Material : nullptr;
            if (!layer)
                return false;
            if (!layer->Material)
                continue;
            const FMaterialResource* resource = GetResource(layer->Material);
            if (!resource)
                return false;
            if (next < MaterialIds.Num() && !(MaterialIds(next++) == resource->Id)) {
                MaterialIds.Empty();
                return false;
            }
        }
        return true;
    };
    if (!isCurrent() && ShaderMap)
        ShaderMap->Shaders.Empty();
    UpdateLayerInstances();
}
void FTerrainMaterial::UpdateMaterialIds()
{
    MaterialIds.Empty();
    for (INT i = 0; i < Mask.NumBits; i++) {
        if (!(Mask.BitMask & 1ull << i))
            continue;
        FGuid id{};
        if (i < Layers(Terrain).Num()) {
            if (const UTerrainMaterial* layer = Layers(Terrain)(i).Material) {
                if (!layer->Material)
                    continue;
                if (const FMaterialResource* resource = GetResource(layer->Material))
                    id = resource->Id;
            }
        }
        MaterialIds.AddItem(id);
    }
}
void FTerrainMaterial::UpdateLayerInstances()
{
    for (INT i = 0; i < Mask.NumBits; i++) {
        if (!(Mask.BitMask & 1ull << i))
            continue;
        const FMaterialInstance* instance = GEngine->DefaultMaterial->GetInstance(0);
        if (i < Layers(Terrain).Num())
            if (const UMaterialInstance* material = GetLayerMaterial(i))
                instance = material->GetInstance(0);
        LayerInstances.AddUniqueItem(instance);
    }
}

FArchive& operator<<(FArchive& ar, FTerrainWeightedMaterial& material)
{
    SerializeObject(ar, material.Terrain) << material.Data;
    return SerializeObject(ar, material.Material) << material.bHighlighted;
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
        // old files have an array that may be shorter than the count
        INT count = CachedMaterialCount;
        ar << count;
        CachedMaterialCount = version < 200 && count < CachedMaterialCount ? CachedMaterialCount : count;
        CachedMaterials = new FTerrainMaterial*[CachedMaterialCount]();
        for (INT i = 0; i < count; i++) {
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
