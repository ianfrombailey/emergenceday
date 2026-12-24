// the heights and layers of a terrain, for what changes, saves and collides with it.
#pragma once

#include "UnTerrain.h"

constexpr INT MaxTessellation = 16;
constexpr FLOAT TerrainZScale = 1.f / 128.f;
enum ETerrainInfo : BYTE { TID_Hole = 1 };

// the heights of a patch and of the points around it, first by x
struct FTerrainPatch {
    FLOAT Heights[4][4];

    FLOAT Interpolate(INT x, INT y) const;
};
FTerrainPatch GetPatch(const ATerrain* terrain, INT x, INT y);
FVector GetCollisionVertex(const ATerrain* terrain, const FTerrainPatch& patch, INT x, INT y, INT subX, INT subY, INT level);

FVector GetWorldVertex(const ATerrain* terrain, INT x, INT y); // 824bf168
UBOOL IsHole(const ATerrain* terrain, INT x, INT y);           // the nearest patch for a place outside
inline TArray<FTerrainWeightedMaterial>& GetWeightedMaterials(ATerrain* terrain)
{
    return reinterpret_cast<TArray<FTerrainWeightedMaterial>&>(terrain->WeightedMaterials);
}
inline INT TerrainRoundUp(INT value)
{
    INT power = 1;
    while (power < value)
        power *= 2;
    return power;
}
// a side of a weight texture for this many vertices
INT GetWeightMapSize(INT vertices);
