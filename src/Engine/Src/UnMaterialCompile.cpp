// the code of a material's properties: from the inputs of the material, or from the layers of a terrain.
#include "UnMaterialCompiler.h"

#include <cmath>

#include "UnMaterial.h"
#include "UnTerrain.h"
#include "UnClass.h"
#include "UnWorld.h"

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

namespace {
// 82502248
INT CompileColor(const FColorMaterialInput& input, FMaterialCompiler* compiler, const FColor& defaultColor)
{
    if (!input.UseConstant && input.Expression)
        return CompileInput(input, compiler);
    const FLinearColor color = MakeLinearColor(input.UseConstant ? input.Constant : defaultColor);
    return compiler->Constant3(color.R, color.G, color.B);
}

INT CompileScalar(const FScalarMaterialInput& input, FMaterialCompiler* compiler, FLOAT defaultValue)
{
    if (input.UseConstant)
        return compiler->Constant(input.Constant);
    return input.Expression ? CompileInput(input, compiler) : compiler->Constant(defaultValue);
}

FColor Grey(BYTE value)
{
    FColor color{};
    color.R = color.G = color.B = value;
    color.A = 255;
    return color;
}
}

// 8252ab08
INT FMaterialResource::CompileProperty(BYTE property, FMaterialCompiler* compiler) const
{
    // the editor lights a selected material with this parameter
    INT selection = compiler->VectorParameter(FName(NAME_SelectionColor), FLinearColor{0.f, 0.f, 0.f, 1.f});
    selection = compiler->ComponentMask(selection, 1, 1, 1, 0);

    switch (property) {
    case MP_EmissiveColor: {
        INT emissive = CompileColor(Material->EmissiveColor, compiler, Grey(0));
        emissive = compiler->ForceCast(emissive, MCT_Float3);
        return compiler->Add(emissive, selection);
    }
    case MP_Opacity:
        return CompileScalar(Material->Opacity, compiler, 1.f);
    case MP_OpacityMask:
        return CompileScalar(Material->OpacityMask, compiler, 1.f);
    case MP_Distortion: {
        const auto& input = Material->Distortion;
        if (input.UseConstant)
            return compiler->Constant2(input.ConstantX, input.ConstantY);
        return input.Expression ? CompileInput(input, compiler) : compiler->Constant2(0.f, 0.f);
    }
    case MP_TwoSidedLightingMask: {
        const INT color = CompileColor(Material->TwoSidedLightingColor, compiler, Grey(255));
        INT mask = CompileScalar(Material->TwoSidedLightingMask, compiler, 0.f);
        mask = compiler->ForceCast(mask, MCT_Float);
        return compiler->Mul(mask, color);
    }
    case MP_DiffuseColor: {
        const INT one = compiler->Constant(1.f);
        const INT unselected = compiler->Sub(one, selection);
        INT diffuse = CompileColor(Material->DiffuseColor, compiler, Grey(128));
        diffuse = compiler->ForceCast(diffuse, MCT_Float3);
        return compiler->Mul(diffuse, unselected);
    }
    case MP_SpecularColor:
        return CompileColor(Material->SpecularColor, compiler, Grey(128));
    case MP_SpecularPower:
        return CompileScalar(Material->SpecularPower, compiler, 15.f);
    case MP_Normal: {
        const auto& input = Material->Normal;
        if (input.UseConstant)
            return compiler->Constant3(input.Constant.X, input.Constant.Y, input.Constant.Z);
        return input.Expression ? CompileInput(input, compiler) : compiler->Constant3(0.f, 0.f, 1.f);
    }
    case MP_CustomLighting:
        return CompileColor(Material->CustomLighting, compiler, Grey(0));
    }
    return -1;
}

namespace {
// a layer's material reads its textures at the place on the terrain that the terrain material gives
class FTerrainMaterialCompiler final : public FProxyMaterialCompiler {
public:
    FTerrainMaterialCompiler(FMaterialCompiler* compiler, const UTerrainMaterial* material)
        : FProxyMaterialCompiler(compiler), TerrainMaterial(material) {}
    INT TextureCoordinate(DWORD index) override;

private:
    const UTerrainMaterial* TerrainMaterial; // 0x08
};

// 825aa9f8
INT FTerrainMaterialCompiler::TextureCoordinate(DWORD)
{
    INT position;
    switch (TerrainMaterial->MappingType) {
    case TMT_Auto:
    case TMT_XY:
        position = Compiler->TextureCoordinate(2);
        break;
    case TMT_XZ:
        position = Compiler->TextureCoordinate(3);
        break;
    case TMT_YZ:
        position = Compiler->TextureCoordinate(4);
        break;
    default:
        return -1;
    }
    const FLOAT scale = TerrainMaterial->MappingScale == 0.f ? 1.f : TerrainMaterial->MappingScale;
    const FLOAT inverseScale = 1.f / scale;
    const FLOAT angle = FLOAT(TerrainMaterial->MappingRotation * (PI / 180.0));
    const FLOAT sine = sinf(angle), cosine = cosf(angle);
    const INT pan = Compiler->Constant2(TerrainMaterial->MappingPanU, TerrainMaterial->MappingPanV);
    const INT rowV = Compiler->Constant2(-(sine * inverseScale), cosine * inverseScale);
    const INT v = Compiler->Dot(position, rowV);
    const INT rowU = Compiler->Constant2(cosine * inverseScale, sine * inverseScale);
    const INT u = Compiler->Dot(position, rowU);
    const INT uv = Compiler->AppendVector(u, v);
    return Compiler->Add(uv, pan);
}

EMaterialValueType GetPropertyType(BYTE property)
{
    switch (property) {
    case MP_EmissiveColor:
    case MP_TwoSidedLightingMask:
    case MP_DiffuseColor:
    case MP_SpecularColor:
    case MP_Normal:
    case MP_CustomLighting:
        return MCT_Float3;
    case MP_Opacity:
    case MP_OpacityMask:
    case MP_SpecularPower:
        return MCT_Float;
    case MP_Distortion:
        return MCT_Float2;
    }
    return MCT_Unknown;
}

// 825aa7f8: one layer. the terrain editor can give it a highlight.
INT CompileTerrainMaterial(BYTE property, FMaterialCompiler* compiler, const UTerrainMaterial* terrainMaterial, UBOOL bHighlighted, const FColor& highlight)
{
    UMaterialInstance* instance = terrainMaterial ? terrainMaterial->Material : nullptr;
    if (!instance)
        instance = GEngine->DefaultMaterial;
    const UMaterial* material = instance->GetMaterial();

    FTerrainMaterialCompiler layerCompiler(compiler, terrainMaterial);
    INT code = material->MaterialResource->CompileProperty(property, &layerCompiler);
    code = compiler->ForceCast(code, GetPropertyType(property));
    if (!bHighlighted)
        return code;

    const FLOAT r = highlight.R * (1.f / 255.f), g = highlight.G * (1.f / 255.f), b = highlight.B * (1.f / 255.f);
    if (property == MP_EmissiveColor) {
        const INT color = compiler->Constant3(r, g, b);
        return compiler->Add(code, color);
    }
    if (property == MP_DiffuseColor) {
        const INT color = compiler->Constant3(1.f - r, 1.f - g, 1.f - b);
        return compiler->Mul(code, color);
    }
    return code;
}

INT CompileTerrainMaterial(BYTE property, FMaterialCompiler* compiler, const FTerrainWeightedMaterial& material)
{
    return CompileTerrainMaterial(property, compiler, material.Material, material.bHighlighted, material.HighlightColor);
}

// only what is in memory already: this never loads
UTexture2D* FindDefaultWeightMap()
{
    UObject* package = nullptr;
    FString name(TEXT("EngineMaterials.DefaultDiffuse"));
    UObject::ResolveName(package, name, 1, 1);
    if (!package)
        return nullptr;
    return static_cast<UTexture2D*>(UObject::StaticFindObjectFast(UTexture2D::StaticClass(), package, FName(*name), 0, 0,
        GIsAsyncLoading ? 0 : RF_AsyncLoading));
}
}

// 825aac18
INT FTerrainMaterial::CompileProperty(BYTE property, FMaterialCompiler* compiler) const
{
    const auto& materials = reinterpret_cast<const TArray<FTerrainWeightedMaterial>&>(Terrain->WeightedMaterials);
    const auto isUsed = [&](INT i) { return (Mask.BitMask & (1ull << (i & 63))) != 0; };

    INT numUsed = 0;
    for (INT i = 0; i < Mask.NumBits; i++)
        numUsed += isUsed(i);
    if (numUsed == 0)
        return GEngine->DefaultMaterial->GetInstance(0)->GetMaterial()->CompileProperty(property, compiler);
    if (numUsed == 1) {
        for (INT i = 0; i < Mask.NumBits; i++)
            if (isUsed(i) && i < materials.Num())
                return CompileTerrainMaterial(property, compiler, materials(i));
        return -1;
    }

    // one layer can give the normal of all of them
    const INT normalLayer = Terrain->NormalMapLayer;
    if (property == MP_Normal && normalLayer != -1 && normalLayer < Terrain->Layers.Num()) {
        const UTerrainLayerSetup* setup = Terrain->Layers(normalLayer).Setup;
        if (setup && setup->Materials.Num() > 0)
            for (INT i = 0; i < materials.Num(); i++)
                if (materials(i).Material == setup->Materials(0).Material)
                    return CompileTerrainMaterial(MP_Normal, compiler, materials(i));
    }

    // every layer times its weight. four weights are in each texture, the first one in blue.
    UTexture2D* const defaultWeightMap = FindDefaultWeightMap();
    INT result = -1;
    const INT uv = compiler->TextureCoordinate(0);
    for (INT i = 0; i < Mask.NumBits; i++) {
        if (!isUsed(i) || i >= materials.Num())
            continue;
        const FString name = Printf(TEXT("TWeightMap%d"), i / 4);
        const INT texture = compiler->TextureParameter(FName(*name), defaultWeightMap);
        const INT sample = compiler->TextureSample(texture, uv);
        const INT channel = i % 4;
        const INT weight = compiler->ComponentMask(sample, channel == 2, channel == 1, channel == 0, channel == 3);
        const INT layer = CompileTerrainMaterial(property, compiler, materials(i));
        const INT weighted = compiler->Mul(weight, layer);
        result = result == -1 ? weighted : compiler->Add(result, weighted);
    }
    return result;
}
