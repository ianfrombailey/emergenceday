// how much of each material a terrain has: the painted layers, the filters of their materials and the textures made from both.
#include "UnBulkData.h"
#include "UnClass.h"
#include "UnMap.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnRHI.h"
#include "UnRenderResource.h"
#include "UnTerrainEdit.h"
#include "UnTerrainNoise.h"
#include "UnWorld.h"
#include <cmath>

static UBOOL GPowerOfTwoTexturesOnly = 0; // 82bf7a98, for other platforms
constexpr INT MaterialsPerTexture = 4;
constexpr INT MaxFilteredMaterials = 64;

INT GetWeightMapSize(INT vertices) { return GPowerOfTwoTexturesOnly ? TerrainRoundUp(vertices) : vertices; }

// 824bf6f0: a layer without a map gets an empty one
BYTE& ATerrain::Alpha(INT& alphaMapIndex, INT x, INT y)
{
    const auto clamp = [](INT value, INT maximum) { return value < 0 ? 0 : value < maximum ? value : maximum; };
    if (alphaMapIndex == -1) {
        alphaMapIndex = AlphaMaps.AddZeroed();
        AlphaMaps(alphaMapIndex).AddZeroed(NumVerticesX * NumVerticesY);
    }
    return AlphaMaps(alphaMapIndex)(clamp(y, NumVerticesY - 1) * NumVerticesX + clamp(x, NumVerticesX - 1));
}

// 824bd5c0: drops the maps that no layer uses
void ATerrain::CompactAlphaMaps()
{
    TArray<INT> used;
    for (INT i = 0; i < Layers.Num(); i++)
        if (Layers(i).AlphaMapIndex != -1)
            used.AddItem(Layers(i).AlphaMapIndex);
    for (INT i = 0; i < DecoLayers.Num(); i++)
        if (DecoLayers(i).AlphaMapIndex != -1)
            used.AddItem(DecoLayers(i).AlphaMapIndex);
    if (used.Num() == AlphaMaps.Num())
        return;

    const TArray<TArray<BYTE>> old = AlphaMaps;
    TMap<INT, INT> newIndices;
    AlphaMaps.Empty(used.Num());
    for (INT i = 0; i < used.Num(); i++) {
        AlphaMaps.AddItem(old(used(i)));
        newIndices.Set(used(i), i);
    }
    const auto remap = [&](INT& index) {
        if (index != -1)
            index = newIndices.FindRef(index);
    };
    for (INT i = 0; i < Layers.Num(); i++)
        remap(Layers(i).AlphaMapIndex);
    for (INT i = 0; i < DecoLayers.Num(); i++)
        remap(DecoLayers(i).AlphaMapIndex);
}

// 824bdb18: the part of the terrain where a layer is painted. the first layer lies everywhere.
void ATerrain::CalcLayerBounds()
{
    if (Layers.Num()) {
        Layers(0).MinX = Layers(0).MinY = 0;
        Layers(0).MaxX = NumVerticesX - 1;
        Layers(0).MaxY = NumVerticesY - 1;
    }
    for (INT i = 1; i < Layers.Num(); i++) {
        FTerrainLayer& layer = Layers(i);
        if (layer.AlphaMapIndex == -1)
            continue;
        UBOOL bPainted = 0;
        layer.MinX = NumVerticesX - 1;
        layer.MinY = NumVerticesY - 1;
        layer.MaxX = layer.MaxY = 0;
        for (INT x = 0; x < NumVerticesX; x++)
            for (INT y = 0; y < NumVerticesY; y++) {
                if (!Alpha(layer.AlphaMapIndex, x, y))
                    continue;
                layer.MinX = x < layer.MinX ? x : layer.MinX;
                layer.MinY = y < layer.MinY ? y : layer.MinY;
                layer.MaxX = x > layer.MaxX ? x : layer.MaxX;
                layer.MaxY = y > layer.MaxY ? y : layer.MaxY;
                bPainted = 1;
            }
        if (!bPainted)
            layer.MinX = layer.MinY = layer.MaxX = layer.MaxY = 0;
    }
}

// the steepest way to the vertices around, as height for each unit. two of the eight are left out, as in the original.
static FLOAT GetSlope(const ATerrain* terrain, INT x, INT y, const FVector& vertex)
{
    static constexpr INT around[][2] = {{1, 1}, {1, 0}, {1, -1}, {-1, 0}, {0, -1}, {-1, -1}};
    FLOAT steepest = 0.f;
    for (const auto& offset : around) {
        const FVector other = GetWorldVertex(terrain, x + offset[0], y + offset[1]);
        const FLOAT dx = vertex.X - other.X, dy = vertex.Y - other.Y;
        const FLOAT slope = 1.f / std::sqrt(dx * dx + dy * dy) * std::fabs(vertex.Z - other.Z);
        steepest = slope > steepest ? slope : steepest;
    }
    return steepest;
}

static UBOOL PassesFilter(const ATerrain* terrain, const FTerrainFilteredMaterial& filter, INT x, INT y, const FVector& vertex)
{
    const auto isAbove = [&](const FFilterLimit& limit, FLOAT value) {
        return FTerrainNoiseLimit{limit.Base, limit.NoiseScale, limit.NoiseAmount}.TestGreater(x, y, value);
    };
    if (filter.MaxSlope.Enabled || filter.MinSlope.Enabled) {
        const FLOAT slope = GetSlope(terrain, x, y, vertex);
        if ((filter.MaxSlope.Enabled && isAbove(filter.MaxSlope, slope)) || (filter.MinSlope.Enabled && !isAbove(filter.MinSlope, slope)))
            return 0;
    }
    if (filter.MaxHeight.Enabled && isAbove(filter.MaxHeight, vertex.Z))
        return 0;
    if (filter.MinHeight.Enabled && !isAbove(filter.MinHeight, vertex.Z))
        return 0;
    return !filter.UseNoise || FTerrainNoiseLimit{0.5f, filter.NoiseScale, 1.f}.TestGreater(x, y, filter.NoisePercent);
}

static BYTE ClampToByte(INT value) { return static_cast<BYTE>(value < 0 ? 0 : value < 255 ? value : 255); }

// 824bdd08: a material takes its share of what is left of the layer
static void AddFilteredMaterial(ATerrain* terrain, const FTerrainLayer& layer, const FTerrainFilteredMaterial& filter, TArray<BYTE>& left,
                                INT maxX, INT maxY)
{
    if (!filter.Material)
        return;
    const INT stride = GetWeightMapSize(maxX + 1);
    TArray<BYTE> alpha;
    alpha.AddZeroed(left.Num());
    for (INT y = 0; y <= maxY; y++)
        for (INT x = 0; x <= maxX; x++) {
            BYTE& source = left(y * stride + x);
            if (!source)
                continue;
            const FVector vertex = GetWorldVertex(terrain, x, y);
            if (!PassesFilter(terrain, filter, x, y, vertex))
                continue;
            const BYTE share = ClampToByte(static_cast<INT>(source * layer.Setup->GetMaterialAlpha(filter, vertex)));
            alpha(y * stride + x) = share;
            source -= share;
        }

    TArray<FTerrainWeightedMaterial>& materials = GetWeightedMaterials(terrain);
    for (INT i = 0; i < materials.Num(); i++) {
        FTerrainWeightedMaterial& material = materials(i);
        if (material.Material != filter.Material || material.bHighlighted != UBOOL(layer.Highlighted))
            continue;
        for (INT y = 0; y <= maxY; y++)
            for (INT x = 0; x <= maxX; x++)
                material.Data(material.SizeX * y + x) += alpha(y * stride + x);
        return;
    }
    // 824c4b38
    FTerrainWeightedMaterial added;
    added.Data = alpha;
    added.Terrain = terrain;
    added.bHighlighted = layer.Highlighted;
    added.HighlightColor = layer.HighlightColor;
    added.bWireframeHighlighted = layer.WireframeHighlighted;
    added.WireframeColor = layer.WireframeColor;
    added.Material = filter.Material;
    added.SizeX = GetWeightMapSize(terrain->NumVerticesX);
    added.SizeY = GetWeightMapSize(terrain->NumVerticesY);
    added.HighlightColor.A = 0x40;
    added.WireframeColor.A = 0x40;
    materials.AddItem(added);
}

// 824be510: from the topmost layer down, each layer covers what is below it. only the whole terrain is asked for.
void ATerrain::CacheWeightMaps(INT, INT, INT maxX, INT maxY)
{
    const INT stride = GetWeightMapSize(maxX + 1), size = GetWeightMapSize(maxY + 1) * stride;
    TArray<FTerrainWeightedMaterial>& materials = GetWeightedMaterials(this);
    for (INT i = 0; i < materials.Num(); i++) {
        if (!materials(i).Data.Num())
            materials(i).Data.AddZeroed(size);
        for (INT y = 0; y <= maxY; y++)
            for (INT x = 0; x <= maxX; x++)
                materials(i).Data(materials(i).SizeX * y + x) = 0;
    }

    TArray<BYTE> remaining;
    remaining.AddZeroed(size);
    for (INT y = 0; y <= maxY; y++)
        for (INT x = 0; x <= maxX; x++)
            remaining(y * stride + x) = 255;
    for (INT i = Layers.Num() - 1; i >= 0; i--) {
        TArray<BYTE> left;
        left.AddZeroed(size);
        for (INT y = 0; y <= maxY; y++)
            for (INT x = 0; x <= maxX; x++) {
                const FLOAT painted = i ? Alpha(Layers(i).AlphaMapIndex, x, y) * (1.f / 255.f) : 1.f;
                BYTE& below = remaining(y * stride + x);
                const BYTE covered = ClampToByte(static_cast<INT>(below * painted));
                left(y * stride + x) = covered;
                below -= covered;
            }
        const FTerrainLayer& layer = Layers(i);
        if (layer.Setup && !layer.Hidden)
            for (INT j = 0; j < layer.Setup->Materials.Num(); j++)
                AddFilteredMaterial(this, layer, layer.Setup->Materials(j), left, maxX, maxY);
        // what no material wanted goes to the layers below
        for (INT y = 0; y <= maxY; y++)
            for (INT x = 0; x <= maxX; x++)
                remaining(y * stride + x) += left(y * stride + x);
    }
}

// 824bea40: only for the whole terrain
void ATerrain::CacheDisplacements(INT maxX, INT maxY)
{
    if (maxX != NumVerticesX - 1 || maxY != NumVerticesY - 1)
        return;
    const INT size = (NumPatchesY * MaxTesselationLevel + 1) * (NumPatchesX * MaxTesselationLevel + 1);
    CachedDisplacements.Empty(size);
    CachedDisplacements.AddZeroed(size); // the console leaves them as the memory was
    MaxCollisionDisplacement = 0.f;
}

void ATerrain::ClearWeightMaps()
{
    if (!WeightedMaterials.Num())
        return;
    for (INT i = 0; i < WeightedMaterials.Num(); i += MaterialsPerTexture)
        if (i / MaterialsPerTexture < WeightedTextureMaps.Num() && WeightedTextureMaps(i / MaterialsPerTexture))
            WeightedTextureMaps(i / MaterialsPerTexture)->ReleaseResource();
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    GetWeightedMaterials(this).Empty();
}

void ATerrain::UpdateWeightMapTextures()
{
    TArray<FTerrainWeightedMaterial>& materials = GetWeightedMaterials(this);
    const auto take = [&](UTerrainWeightMapTexture* texture, INT first) {
        for (INT i = first; i < first + MaterialsPerTexture && i < materials.Num(); i++)
            texture->WeightedMaterials.AddItem(&materials(i));
    };
    for (INT first = 0; first < materials.Num(); first += MaterialsPerTexture) {
        if (first / MaterialsPerTexture < WeightedTextureMaps.Num()) {
            UTerrainWeightMapTexture* texture = WeightedTextureMaps(first / MaterialsPerTexture);
            if (texture->SizeX != NumVerticesX || texture->SizeY != NumVerticesY) {
                if (texture->Resource) {
                    texture->ReleaseResource();
                    INT fence = 0;
                    BeginFence(fence);
                    WaitForFence(fence);
                }
                texture->Init(this);
            }
            texture->WeightedMaterials.Empty();
            take(texture, first);
        } else {
            auto* texture = static_cast<UTerrainWeightMapTexture*>(StaticConstructObject(UTerrainWeightMapTexture::StaticClass(), this));
            take(texture, first);
            texture->Init(this);
            WeightedTextureMaps.AddItem(texture);
        }
    }
    for (INT first = 0; first < materials.Num(); first += MaterialsPerTexture)
        if (first / MaterialsPerTexture < WeightedTextureMaps.Num())
            if (UTerrainWeightMapTexture* texture = WeightedTextureMaps(first / MaterialsPerTexture)) {
                texture->UpdateData();
                texture->UpdateResource();
            }
}

// 824bf870: the materials are compiled again when they are next drawn
void ATerrain::RecacheMaterials()
{
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    for (INT i = 0; i < CachedMaterialCount; i++) {
        delete CachedMaterials[i];
        CachedMaterials[i] = nullptr;
    }
    ClearWeightMaps();
    CacheWeightMaps(0, 0, NumVerticesX - 1, NumVerticesY - 1);
    UpdateWeightMapTextures();
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i))
            TerrainComponents(i)->ConditionalDetach();
    if (!bDeleteMe && !(ObjectFlags & (RF_PendingKill | RF_ClassDefaultObject | RF_ArchetypeObject)))
        UpdateComponents(0);
}

// 824bfa10: compiles the cached materials that this one is part of
void ATerrain::RecompileMaterial(UMaterial* material)
{
    if (!material)
        return;
    const TArray<FTerrainWeightedMaterial>& materials = GetWeightedMaterials(this);
    const auto uses = [material](const UTerrainMaterial* layer) { return layer && layer->Material == material; };
    for (INT i = 0; i < Layers.Num(); i++) {
        if (!Layers(i).Setup)
            continue;
        for (INT j = 0; j < Layers(i).Setup->Materials.Num(); j++) {
            if (!uses(Layers(i).Setup->Materials(j).Material))
                continue;
            for (INT k = 0; k < CachedMaterialCount; k++) {
                FTerrainMaterial* cached = CachedMaterials[k];
                for (INT bit = 0; cached && bit < cached->Mask.NumBits; bit++)
                    if ((cached->Mask.BitMask & 1ull << bit) && bit < materials.Num() && uses(materials(bit).Material)) {
                        cached->CacheShaders();
                        break;
                    }
            }
        }
    }
}

FString UTerrainWeightMapTexture::GetDesc()
{
    return Printf(TEXT("WeightMap: %dx%d [%s]"), SizeX, SizeY, GPixelFormats[Format].Name);
}
// 824c4ca0
void UTerrainWeightMapTexture::Init(ATerrain* terrain)
{
    ParentTerrain = terrain;
    RequestedMips = 1;
    SRGB = 0;
    CompressionNone = 1;
    NeverStream = 1;
    UTexture2D::Init(GetWeightMapSize(terrain->NumVerticesX), GetWeightMapSize(terrain->NumVerticesY));
}
// 824c4d50: a byte of the pixel for each material
void UTerrainWeightMapTexture::UpdateData()
{
    FTexture2DMipMap& mip = Mips(0);
    mip.Data.Lock();
    BYTE* row = static_cast<BYTE*>(mip.Data.BulkData);
    for (INT y = 0; y < ParentTerrain->NumVerticesY; y++, row += mip.SizeX * MaterialsPerTexture)
        for (INT x = 0; x < ParentTerrain->NumVerticesX; x++)
            for (INT i = 0; i < MaterialsPerTexture; i++) {
                const auto* material = i < WeightedMaterials.Num() ? static_cast<const FTerrainWeightedMaterial*>(WeightedMaterials(i)) : nullptr;
                row[x * MaterialsPerTexture + i] = material ? material->Data(SizeX * y + x) : 0;
            }
    mip.Data.Unlock();
}

// 824c46e8
void UTerrainMaterial::UpdateMappingProjection()
{
    FMatrix projection = MatrixIdentity;
    if (MappingType == TMT_XZ)
        projection = {{1.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 1.f, 0.f}, {0.f, 1.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 1.f}};
    else if (MappingType == TMT_YZ)
        projection = {{0.f, 0.f, 1.f, 0.f}, {1.f, 0.f, 0.f, 0.f}, {0.f, 1.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 1.f}};
    const FLOAT angle = MappingRotation * 0.017453292f, c = std::cos(angle), s = std::sin(angle);
    const FLOAT scale = MappingScale == 0.f ? 1.f : 1.f / MappingScale;
    const FMatrix scaling{{scale, 0.f, 0.f, 0.f}, {0.f, scale, 0.f, 0.f}, {0.f, 0.f, scale, 0.f}, {0.f, 0.f, 0.f, 1.f}};
    const FMatrix turnAndPan{{c, -s, 0.f, 0.f}, {s, c, 0.f, 0.f}, {0.f, 0.f, 1.f, 0.f}, {MappingPanU, MappingPanV, 0.f, 1.f}};
    LocalToMapping = projection * scaling * turnAndPan;
}

void UTerrainMaterial::PostEditChange(UProperty* property)
{
    for (FObjectIterator it(UTerrainLayerSetup::StaticClass()); it; ++it) {
        UTerrainLayerSetup* setup = static_cast<UTerrainLayerSetup*>(*it);
        for (INT i = 0; i < setup->Materials.Num(); i++)
            if (setup->Materials(i).Material == this)
                setup->PostEditChange(property);
    }
    Super::PostEditChange(property);
}

void UTerrainLayerSetup::PostLoad()
{
    Super::PostLoad();
    if (Materials.Num() > MaxFilteredMaterials)
        Materials.Remove(MaxFilteredMaterials, Materials.Num() - MaxFilteredMaterials);
    for (INT i = 0; i < Materials.Num(); i++)
        if (UTerrainMaterial* material = Materials(i).Material) {
            material->ConditionalPostLoad();
            if (material->Material)
                material->Material->ConditionalPostLoad();
        }
}

void UTerrainLayerSetup::PostEditChange(UProperty* property)
{
    UBOOL bNewWeights = 0, bNewMaterials = 1;
    if (property) {
        const FString name = property->GetName();
        for (const TCHAR* filter : {TEXT("UseNoise"), TEXT("NoiseScale"), TEXT("NoisePercent"), TEXT("Base"), TEXT("NoiseAmount"), TEXT("Alpha")})
            if (name == filter) {
                bNewWeights = 1;
                bNewMaterials = 0;
            }
        if (name == TEXT("Enabled"))
            bNewWeights = 1;
    }
    if (Materials.Num() > MaxFilteredMaterials) {
        appMsgf(0, TEXT("Cannot use more than 64 materials"));
        Materials.Remove(MaxFilteredMaterials, Materials.Num() - MaxFilteredMaterials);
    }
    for (FActorIterator it; it; ++it) {
        ATerrain* terrain = Cast<ATerrain>(*it);
        if (!terrain)
            continue;
        for (INT i = 0; i < terrain->Layers.Num(); i++) {
            if (terrain->Layers(i).Setup != this)
                continue;
            if (bNewWeights) {
                terrain->ClearWeightMaps();
                terrain->CacheWeightMaps(0, 0, terrain->NumVerticesX - 1, terrain->NumVerticesY - 1);
                terrain->UpdateWeightMapTextures();
            }
            for (INT j = 0; bNewMaterials && j < Materials.Num(); j++)
                if (Materials(j).Material && Materials(j).Material->Material)
                    terrain->RecompileMaterial(Materials(j).Material->Material->GetMaterial());
            break;
        }
    }
    Super::PostEditChange(property);
}
