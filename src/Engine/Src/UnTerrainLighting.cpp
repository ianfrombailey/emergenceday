// the static light of a terrain section: traced on a grid over its patches, then blurred.
#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnRenderingThread.h"
#include "UnStaticLighting.h"
#include "UnTerrainEdit.h"
#include "UnWorld.h"
#include <cmath>

namespace {
// what throws a shadow: everything but volumes, the first hit will do
constexpr DWORD TRACE_ShadowCast = TRACE_Blocking | TRACE_LevelGeometry | TRACE_Others | TRACE_Level | TRACE_Movers | TRACE_Pawns
    | TRACE_SingleResult | 0x100;

constexpr INT FilterSize = 5;
// 82bc6448
constexpr INT Filter[FilterSize][FilterSize] = {
    {58, 85, 96, 85, 58},
    {85, 123, 140, 123, 85},
    {96, 140, 159, 140, 96},
    {85, 123, 140, 123, 85},
    {58, 85, 96, 85, 58},
};

FVector GetLightVector(const ULightComponent* light, const FVector& point)
{
    const FPlane position = light->GetPosition();
    return MakeVector(position.X - point.X * position.W, position.Y - point.Y * position.W, position.Z - point.Z * position.W);
}

// which points of a section one light reaches
struct FTerrainVisibility {
    TArray<BYTE> Points;
    INT SizeX, SizeY;
    UBOOL bAnyLit = 0;

    FTerrainVisibility(INT sizeX, INT sizeY) : SizeX(sizeX), SizeY(sizeY) { Points.AddZeroed(sizeX * sizeY); }

    // the share of the light around a point
    FLOAT GetFiltered(INT x, INT y) const
    {
        INT lit = 0, total = 0;
        for (INT filterY = 0; filterY < FilterSize; filterY++)
            for (INT filterX = 0; filterX < FilterSize; filterX++) {
                const INT pointX = x - FilterSize / 2 + filterX, pointY = y - FilterSize / 2 + filterY;
                if (pointX < 0 || pointX >= SizeX || pointY < 0 || pointY >= SizeY)
                    continue;
                lit += Points(pointY * SizeX + pointX) * Filter[filterX][filterY];
                total += 255 * Filter[filterX][filterY];
            }
        return static_cast<FLOAT>(lit) / static_cast<FLOAT>(total);
    }
};

// a place in the grid of a section
struct FTerrainLightPoint {
    INT PatchX, PatchY; // in the section
    INT SubX, SubY;     // in the patch, up to the resolution
    INT X, Y;           // in the section
};

// calls visit(patch, point) for each point of the grid
template <class TVisitor>
void ForEachLightPoint(const ATerrain* terrain, const UTerrainComponent* component, INT sizeX, INT sizeY, TVisitor&& visit)
{
    const INT resolution = terrain->StaticLightingResolution;
    for (INT patchY = 0; patchY <= component->SectionSizeY; patchY++)
        for (INT patchX = 0; patchX <= component->SectionSizeX; patchX++) {
            const FTerrainPatch patch = GetPatch(terrain, component->SectionBaseX + patchX, component->SectionBaseY + patchY);
            for (INT subX = 0; subX < resolution; subX++)
                for (INT subY = 0; subY < resolution; subY++) {
                    const FTerrainLightPoint point{patchX, patchY, subX, subY, resolution * patchX + subX, resolution * patchY + subY};
                    if (point.X < sizeX && point.Y < sizeY)
                        visit(patch, point);
                }
        }
}

// the place on the triangles that are drawn when the grid is finer than they are
FVector GetPointOnTriangles(const ATerrain* terrain, const UTerrainComponent* component, const FTerrainPatch& patch,
    const FTerrainLightPoint& point, INT sizeX, INT sizeY, const FMatrix& localToWorld)
{
    const INT level = terrain->MaxTesselationLevel;
    const FLOAT ratio = static_cast<FLOAT>(level) / static_cast<FLOAT>(terrain->StaticLightingResolution);
    const FLOAT x = static_cast<FLOAT>(point.SubX) * ratio, y = static_cast<FLOAT>(point.SubY) * ratio;
    const INT x0 = static_cast<INT>(std::floor(x)), y0 = static_cast<INT>(std::floor(y));
    const INT x1 = point.X + 1 < sizeX ? x0 + 1 : x0, y1 = point.Y + 1 < sizeY ? y0 + 1 : y0;
    const auto getVertex = [&](INT subX, INT subY) {
        return TransformPoint(localToWorld, GetCollisionVertex(terrain, patch, component->SectionBaseX + point.PatchX,
            component->SectionBaseY + point.PatchY, subX, subY, level));
    };
    const FVector v00 = getVertex(x0, y0), v10 = getVertex(x1, y0), v01 = getVertex(x0, y1), v11 = getVertex(x1, y1);
    const FLOAT blendX = x - static_cast<FLOAT>(x0), blendY = y - static_cast<FLOAT>(y0);
    if (blendY < blendX)
        return (v00 - v10) * (1.f - blendX) + (v11 - v10) * blendY + v10;
    return (v00 - v01) * (1.f - blendY) + (v11 - v01) * blendX + v01;
}

FTerrainVisibility TraceLight(const ATerrain* terrain, UTerrainComponent* component, ULightComponent* light, UBOOL bCastsShadow, INT sizeX, INT sizeY)
{
    FTerrainVisibility visibility(sizeX, sizeY);
    const FMatrix localToWorld = terrain->LocalToWorld();
    const INT level = terrain->MaxTesselationLevel;
    const INT step = level / terrain->StaticLightingResolution;
    ForEachLightPoint(terrain, component, sizeX, sizeY, [&](const FTerrainPatch& patch, const FTerrainLightPoint& point) {
        const FVector position = terrain->bIsOverridingLightResolution && level < terrain->StaticLightingResolution
            ? GetPointOnTriangles(terrain, component, patch, point, sizeX, sizeY, localToWorld)
            : TransformPoint(localToWorld, GetCollisionVertex(terrain, patch, component->SectionBaseX + point.PatchX,
                component->SectionBaseY + point.PatchY, step * point.SubX, step * point.SubY, level));
        if (!light->AffectsBounds(FBoxSphereBounds{position, FVector{}, 0.f}))
            return;

        // starts a little above the surface
        const FVector lightVector = GetLightVector(light, position);
        const FVector end = position + SafeNormal(lightVector) * 5.f;
        const FVector start = position + lightVector;
        FCheckResult hit;
        const UBOOL bSectionIsClear = component->LineCheck(hit, end, start, FVector{}, TRACE_SingleResult);
        const UBOOL bWorldIsClear = GWorld->SingleLineCheck(hit, nullptr, end, start,
            TRACE_ShadowCast, FVector{}, light);
        if (bCastsShadow && (!bSectionIsClear || !bWorldIsClear))
            return;
        visibility.bAnyLit = 1;
        visibility.Points(point.Y * sizeX + point.X) = 255;
    });
    return visibility;
}

// 824bf7f8
FLOAT GetDisplacement(const ATerrain* terrain, INT x, INT y, INT subX, INT subY)
{
    const INT level = terrain->MaxTesselationLevel;
    const INT index = (terrain->NumPatchesX * level + 1) * (level * y + subY) + level * x + subX;
    if (index >= terrain->CachedDisplacements.Num())
        return 0.f;
    return static_cast<FLOAT>(terrain->CachedDisplacements(index) - 127) * terrain->MaxCollisionDisplacement * 0.007874016f;
}

void AddToLightMap(FLightMapData2D& lightMap, const ATerrain* terrain, const UTerrainComponent* component, const ULightComponent* light,
    const FTerrainVisibility& visibility)
{
    const INT level = terrain->MaxTesselationLevel, resolution = terrain->StaticLightingResolution;
    const INT step = level / resolution;
    const INT sizeX = component->SectionSizeX * resolution + 1, sizeY = component->SectionSizeY * resolution + 1;
    ForEachLightPoint(terrain, component, sizeX, sizeY, [&](const FTerrainPatch& patch, const FTerrainLightPoint& point) {
        const FLOAT share = visibility.GetFiltered(point.X, point.Y);
        const INT subX = step * point.SubX, subY = step * point.SubY;

        // the slopes of the patch, as for its collision
        const auto& h = patch.Heights;
        const FLOAT blendX = static_cast<FLOAT>(subX) / MaxTessellation, blendY = static_cast<FLOAT>(subY) / MaxTessellation;
        const auto blend = [&](FLOAT a, FLOAT b, FLOAT c, FLOAT d) {
            const FLOAT low = (b - a) * blendX + a;
            return (((d - c) * blendX + c) - low) * blendY + low;
        };
        const FLOAT slopeX = blend(h[2][1] - h[0][1], h[3][1] - h[1][1], h[2][2] - h[0][2], h[3][2] - h[1][2]) * TerrainZScale;
        const FLOAT slopeY = blend(h[1][2] - h[1][0], h[2][2] - h[2][0], h[1][3] - h[1][1], h[2][3] - h[2][1]) * TerrainZScale;
        const FLOAT lengthX = 1.f / std::sqrt(slopeX * slopeX + 1.f), lengthY = 1.f / std::sqrt(slopeY * slopeY + 1.f);
        const FVector tangentX = MakeVector(lengthX, 0.f, lengthX * slopeX);
        const FVector tangentY = MakeVector(0.f, lengthY, lengthY * slopeY);
        FVector normal = Cross(tangentX, tangentY);
        normal = normal * (1.f / std::sqrt(Dot(normal, normal)));

        const FLOAT displacement = GetDisplacement(terrain, component->SectionBaseX + point.PatchX, component->SectionBaseY + point.PatchY, subX, subY);
        const FLOAT height = patch.Interpolate(MaxTessellation * subX / level, MaxTessellation * subY / level);
        const FVector position = TransformPoint(component->LocalToWorld,
            MakeVector(static_cast<FLOAT>(point.PatchX) + static_cast<FLOAT>(point.SubX) / resolution + displacement * normal.X,
                static_cast<FLOAT>(point.PatchY) + static_cast<FLOAT>(point.SubY) / resolution + displacement * normal.Y,
                (height - 32768.f) * TerrainZScale + displacement * normal.Z));

        const FVector localLight = TransformNormal(component->WorldToLocal, GetLightVector(light, position));
        const FVector direction =
            SafeNormal(MakeVector(Dot(tangentX, localLight), Dot(tangentY, localLight), Dot(normal, localLight)));
        const FLinearColor intensity = light->GetDirectIntensity(position);
        FLightSample& sample = lightMap(point.X, point.Y);
        sample.AddLight(FLinearColor{intensity.R * share, intensity.G * share, intensity.B * share, intensity.A * share}, direction);
        sample.bIsMapped = 1;
    });
}
}

// 824c2cc8
void UTerrainComponent::CacheLighting(const FLightingCacheOptions& options)
{
    FlushRenderingCommands();
    FComponentReattachContext reattach(this);
    if (!options.bKeepCache) {
        InvalidateLightingCache();
        IrrelevantLights.Empty();
    }
    InvalidateLightingCache();
    if (!HasStaticShadowing())
        return;

    const ATerrain* const terrain = static_cast<const ATerrain*>(Outer);
    const INT sizeX = SectionSizeX * terrain->StaticLightingResolution + 1, sizeY = SectionSizeY * terrain->StaticLightingResolution + 1;
    FLightMapData2D* lightMapData = nullptr;
    TArray<ULightComponent*> lights;
    GetRelevantLights(this, 0, lights);
    for (INT i = 0; i < lights.Num(); i++) {
        ULightComponent* const light = lights(i);
        const UBOOL bCastsShadow = light->HasProjectedShadowing(this);
        const UBOOL bInLightMap = light->UsesDirectLightMap(bForceDirectLightMap);
        if ((!bInLightMap && !bCastsShadow) || !light->HasStaticShadowing())
            continue;

        const FTerrainVisibility visibility = bInLightMap && !light->bEnabled ? FTerrainVisibility(sizeX, sizeY)
                                                                             : TraceLight(terrain, this, light, bCastsShadow, sizeX, sizeY);
        if (!visibility.bAnyLit) {
            IrrelevantLights.AddItem(light->LightGuid);
        } else if (bInLightMap) {
            if (!lightMapData)
                lightMapData = new FLightMapData2D(sizeX, sizeY);
            AddToLightMap(*lightMapData, terrain, this, light, visibility);
            light->bHasLightEverBeenBuiltIntoLightMap = 1;
            lightMapData->LightGuids.AddItem(light->LightmapGuid);
        } else {
            FShadowMapData2D shadowMapData(sizeX, sizeY);
            for (INT y = 0; y < sizeY; y++)
                for (INT x = 0; x < sizeX; x++) {
                    shadowMapData(x, y).Visibility = visibility.GetFiltered(x, y);
                    shadowMapData(x, y).bIsMapped = 1;
                }
            ShadowMaps.AddItem(CreateShadowMap2D(GetOutermost(), shadowMapData, light->LightGuid));
        }
    }
    // the console cannot pack light maps, what was gathered is dropped
    if (lightMapData) {
        LightMap = nullptr;
        delete lightMapData;
    }
}
