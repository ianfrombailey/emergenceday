// what the vertex shaders of terrain need besides the values of the material.
#include "UnTerrainRender.h"
#include "UnVertexFactory.h"

UBOOL GUsePowerOfTwoTerrainTextures = 0; // 82bf7a98: the weight maps are larger than the terrain then

namespace {

INT GetWeightMapSize(INT numVertices)
{
    if (!GUsePowerOfTwoTerrainTextures)
        return numVertices;
    INT size = 1;
    while (size < numVertices)
        size <<= 1;
    return size;
}

// vtable 821346d4
struct FTerrainShaderParameters : FVertexFactoryShaderParameters {
    // 825e0de0
    void Bind(const FShaderParameterMap& map) override
    {
        LocalToWorld.Bind(map, TEXT("LocalToWorld"));
        WorldToLocal.Bind(map, TEXT("WorldToLocal"), 1);
        ShadowCoordinateScaleBias.Bind(map, TEXT("ShadowCoordinateScaleBias"), 1);
        InvMaxTessellationLevelZScale.Bind(map, TEXT("InvMaxTesselationLevel_ZScale"));
        InvTerrainSizeSectionBase.Bind(map, TEXT("InvTerrainSize_SectionBase"));
        LightMapCoordinateScaleBias.Bind(map, TEXT("LightMapCoordinateScaleBias"), 1);
    }
    // 825e0ea0
    void Serialize(FArchive& ar) override
    {
        ar << LocalToWorld << WorldToLocal << ShadowCoordinateScaleBias << InvMaxTessellationLevelZScale << InvTerrainSizeSectionBase
           << LightMapCoordinateScaleBias;
    }
    // 825e0f20
    void Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* factory, const FSceneView*) const override
    {
        const FTerrainVertexFactory& terrainFactory = *static_cast<const FTerrainVertexFactory*>(factory);
        const FTerrainObject& terrain = *terrainFactory.TerrainObject;
        if (InvMaxTessellationLevelZScale.IsBound()) {
            const FLOAT values[4] = { 1.f / terrainFactory.TessellationLevel, terrain.TerrainZScale, 0.f, 0.f };
            SetVertexShaderValue(context, vertexShader, InvMaxTessellationLevelZScale, values);
        }
        if (InvTerrainSizeSectionBase.IsBound()) {
            const FLOAT values[4] = { 1.f / GetWeightMapSize(terrain.NumVerticesX), 1.f / GetWeightMapSize(terrain.NumVerticesY),
                                      FLOAT(terrain.SectionBaseX), FLOAT(terrain.SectionBaseY) };
            SetVertexShaderValue(context, vertexShader, InvTerrainSizeSectionBase, values);
        }
        if (LightMapCoordinateScaleBias.IsBound()) {
            // the light map has one texel more than the section has steps
            const FLOAT resolution = FLOAT(terrain.StaticLightingResolution);
            const FLOAT values[4] = { resolution / (terrain.SectionSizeX * resolution + 1.f),
                                      resolution / (terrain.SectionSizeY * resolution + 1.f), 0.f, 0.f };
            SetVertexShaderValue(context, vertexShader, LightMapCoordinateScaleBias, values);
        }
        if (ShadowCoordinateScaleBias.IsBound()) {
            // the game does not give the scale and bias of the terrain here
            const FLOAT values[4] = { 1.f, 1.f, 1.f, 1.f };
            SetVertexShaderValue(context, vertexShader, ShadowCoordinateScaleBias, values);
        }
    }
    // 825e11f8
    void SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld,
                         const FMatrix& worldToLocal) const override
    {
        SetVertexShaderValue(context, vertexShader, LocalToWorld, &localToWorld.XPlane.X, 4);
        SetVertexShaderValue(context, vertexShader, WorldToLocal, &worldToLocal.XPlane.X, 3);
    }

    FShaderParameter LocalToWorld;                  // 0x08
    FShaderParameter WorldToLocal;                  // 0x0c
    FShaderParameter ShadowCoordinateScaleBias;     // 0x10
    FShaderParameter InvMaxTessellationLevelZScale; // 0x14
    FShaderParameter InvTerrainSizeSectionBase;     // 0x18
    FShaderParameter LightMapCoordinateScaleBias;   // 0x1c
};

// vtable 821346e8
struct FTerrainDecalShaderParameters final : FTerrainShaderParameters {
    // 825e13a0
    void Bind(const FShaderParameterMap& map) override
    {
        FTerrainShaderParameters::Bind(map);
        WorldToDecal.Bind(map, TEXT("WorldToDecal"), 1);
        DecalLocation.Bind(map, TEXT("DecalLocation"), 1);
        DecalOffset.Bind(map, TEXT("DecalOffset"), 1);
    }
    // 825e1420
    void Serialize(FArchive& ar) override
    {
        FTerrainShaderParameters::Serialize(ar);
        ar << WorldToDecal << DecalLocation << DecalOffset;
    }
    // 825e1480
    void Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* factory, const FSceneView* view) const override
    {
        FTerrainShaderParameters::Set(context, vertexShader, factory, view);
        const FTerrainDecalVertexFactory& decal = *static_cast<const FTerrainDecalVertexFactory*>(factory);
        const FVector& location = decal.DecalLocation;
        const FLOAT locationValues[4] = { location.X, location.Y, location.Z, decal.DecalOffset.X };
        const FLOAT offsetValues[4] = { decal.DecalOffset.X, decal.DecalOffset.Y, 0.f, 0.f };
        if (WorldToDecal.IsBound())
            SetVertexShaderValue(context, vertexShader, WorldToDecal, &decal.DecalMatrix.XPlane.X, 4);
        if (DecalLocation.IsBound())
            SetVertexShaderValue(context, vertexShader, DecalLocation, locationValues);
        if (DecalOffset.IsBound())
            SetVertexShaderValue(context, vertexShader, DecalOffset, offsetValues);
    }

    FShaderParameter WorldToDecal;  // 0x20
    FShaderParameter DecalLocation; // 0x24
    FShaderParameter DecalOffset;   // 0x28
};

} // namespace

FVertexFactoryShaderParameters* ConstructTerrainParameters() { return new FTerrainShaderParameters; }
FVertexFactoryShaderParameters* ConstructTerrainDecalParameters() { return new FTerrainDecalShaderParameters; }
