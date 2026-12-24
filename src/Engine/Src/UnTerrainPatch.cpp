// the curved surface of a terrain patch between its heights.
#include "UnTerrainEdit.h"
#include <cmath>

// weights of the four points around a place on a curve, and their slopes. (82c0d070, 824c4f68)
struct FPatchWeights {
    FLOAT Value[MaxTessellation + 1][4]; // 0x000
    FLOAT Slope[MaxTessellation + 1][4]; // 0x110

    FPatchWeights()
    {
        for (INT i = 0; i <= MaxTessellation; i++) {
            const FLOAT t = static_cast<FLOAT>(i) / MaxTessellation, t2 = t * t, t3 = t2 * t;
            const FLOAT leave = t3 - t2 * 2.f + t;
            const FLOAT arrive = t3 - t2;
            Value[i][0] = leave * -0.5f;
            Value[i][1] = t3 * 2.f - t2 * 3.f + 1.f - arrive * 0.5f;
            Value[i][2] = (3.f - t * 2.f) * t * t + leave * 0.5f;
            Value[i][3] = arrive * 0.5f;
            Slope[i][0] = (t * 4.f - 1.f - t2 * 3.f) * 0.5f;
            Slope[i][1] = (t * 2.f - t2 * 3.f) * 0.5f + (t * 6.f - 6.f) * t;
            Slope[i][2] = (1.f - t * 4.f + t2 * 3.f) * 0.5f - (t2 * 6.f - t * 6.f);
            Slope[i][3] = (t * 3.f - 2.f) * t * 0.5f;
        }
    }
};
static const FPatchWeights PatchWeights;

// 824c50b0
FLOAT FTerrainPatch::Interpolate(INT x, INT y) const
{
    const FLOAT* const wx = PatchWeights.Value[x];
    const FLOAT* const wy = PatchWeights.Value[y];
    const auto row = [&](INT k) { return wx[0] * Heights[0][k] + wx[1] * Heights[1][k] + wx[2] * Heights[2][k] + wx[3] * Heights[3][k]; };
    return row(0) * wy[0] + row(1) * wy[1] + row(2) * wy[2] + row(3) * wy[3];
}
// 824bf2e8
FTerrainPatch GetPatch(const ATerrain* terrain, INT x, INT y)
{
    const auto clamp = [](INT value, INT maximum) { return value < 0 ? 0 : value < maximum ? value : maximum; };
    FTerrainPatch patch;
    for (INT i = 0; i < 4; i++)
        for (INT k = 0; k < 4; k++)
            patch.Heights[i][k] = terrain->Heights(
                clamp(y - 1 + k, terrain->NumVerticesY - 1) * terrain->NumVerticesX + clamp(x - 1 + i, terrain->NumVerticesX - 1));
    return patch;
}
// 824bf7f8
static FLOAT GetCachedDisplacement(const ATerrain* terrain, INT x, INT y, INT subX, INT subY)
{
    const INT level = terrain->MaxTesselationLevel;
    const INT index = (terrain->NumPatchesX * level + 1) * (level * y + subY) + level * x + subX;
    if (index >= terrain->CachedDisplacements.Num())
        return 0.f;
    return (terrain->CachedDisplacements(index) - 127) * terrain->MaxCollisionDisplacement * 0.007874016f;
}
// 824bf4d8: a point of a patch, moved along its normal
FVector GetCollisionVertex(const ATerrain* terrain, const FTerrainPatch& patch, INT x, INT y, INT subX, INT subY, INT level)
{
    constexpr FLOAT zScale = 1.f / 128.f;
    const auto& h = patch.Heights;
    const FLOAT fx = static_cast<FLOAT>(subX) / MaxTessellation, fy = static_cast<FLOAT>(subY) / MaxTessellation;
    const auto blend = [&](FLOAT a, FLOAT b, FLOAT c, FLOAT d) {
        const FLOAT low = (b - a) * fx + a;
        return (((d - c) * fx + c) - low) * fy + low;
    };
    const FLOAT slopeX = blend(h[2][1] - h[0][1], h[3][1] - h[1][1], h[2][2] - h[0][2], h[3][2] - h[1][2]) * zScale;
    const FLOAT slopeY = blend(h[1][2] - h[1][0], h[2][2] - h[2][0], h[1][3] - h[1][1], h[2][3] - h[2][1]) * zScale;
    const FLOAT scale = 1.f / std::sqrt(slopeX * slopeX + slopeY * slopeY + 1.f) * GetCachedDisplacement(terrain, x, y, subX, subY);
    const FLOAT height = patch.Interpolate(subX * MaxTessellation / level, subY * MaxTessellation / level);
    return MakeVector(static_cast<FLOAT>(subX) / level + x - slopeX * scale, static_cast<FLOAT>(subY) / level + y - slopeY * scale,
        (height - 32768.f) * zScale + scale);
}

void UTerrainComponent::PostLoad()
{
    Super::PostLoad();
    if (!SectionSizeX || !SectionSizeY)
        SectionSizeX = SectionSizeY = 16;
    if (PatchBounds.Num() != SectionSizeX * SectionSizeY)
        BuildPatchBounds();
}
// for each patch its lowest and highest point, and how far a point lies outside of its square
void UTerrainComponent::BuildPatchBounds()
{
    const ATerrain* const terrain = static_cast<ATerrain*>(Outer);
    const INT level = terrain->MaxTesselationLevel;
    PatchBounds.Empty(SectionSizeX * SectionSizeY);
    for (INT row = 0; row < SectionSizeY; row++)
        for (INT column = 0; column < SectionSizeX; column++) {
            const INT x = SectionBaseX + column, y = SectionBaseY + row;
            const FTerrainPatch patch = GetPatch(terrain, x, y);
            FLOAT low = 256.f, high = -256.f, outside = 0.f;
            for (INT subY = 0; subY <= level; subY++)
                for (INT subX = 0; subX <= level; subX++) {
                    const FVector v = GetCollisionVertex(terrain, patch, x, y, subX, subY, level);
                    const auto maximum = [](FLOAT a, FLOAT b) { return a - b >= 0.f ? a : b; };
                    low = low - v.Z >= 0.f ? v.Z : low;
                    high = maximum(high, v.Z);
                    const FLOAT outX = maximum(v.X - x - 1.f, x - v.X), outY = maximum(v.Y - y - 1.f, y - v.Y);
                    outside = maximum(outside, maximum(outY, outX));
                }
            PatchBounds.AddItem(MakeVector(low, high, outside));
        }
}
