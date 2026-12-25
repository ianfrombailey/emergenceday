// the static light of a static mesh: in a texture when it has coordinates for one, else in its vertices.
#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnSkeletalMesh.h"
#include "UnStaticLighting.h"
#include "UnStaticMesh.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"
#include "UnkDOPTree.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr DWORD TRACE_ShadowCast = TRACE_Blocking | TRACE_LevelGeometry | TRACE_Others | TRACE_Level | TRACE_Movers | TRACE_Pawns
    | TRACE_SingleResult | 0x100;
constexpr FLOAT TraceOffset = 0.25f; // how far above the surface a trace starts
constexpr INT FilterSize = 5;
// 82bc64b8
constexpr INT Filter[FilterSize][FilterSize] = {
    {58, 85, 96, 85, 58},
    {85, 123, 140, 123, 85},
    {96, 140, 159, 140, 96},
    {85, 123, 140, 123, 85},
    {58, 85, 96, 85, 58},
};

FVector GetLightVector(const FPlane& light, const FVector& point)
{
    return MakeVector(light.X - point.X * light.W, light.Y - point.Y * light.W, light.Z - point.Z * light.W);
}

// a place with its w, 0 for a direction
FPlane TransformPosition(const FMatrix& m, const FPlane& v)
{
    const FVector place = TransformNormal(m, MakeVector(v.X, v.Y, v.Z)) + MatrixRow(m, 3) * v.W;
    FPlane result = v;
    result.X = place.X;
    result.Y = place.Y;
    result.Z = place.Z;
    result.W = v.X * m.XPlane.W + v.Y * m.YPlane.W + v.Z * m.ZPlane.W + v.W * m.WPlane.W;
    return result;
}

// true when neither the world nor the mesh itself stands between a point and the light
UBOOL IsLit(UStaticMeshComponent* component, ULightComponent* light, const FVector& point, const FVector& lightVector, INT level)
{
    const FVector start = point + SafeNormal(lightVector) * TraceOffset, end = point + lightVector;
    FCheckResult hit;
    if (!GWorld->SingleLineCheck(hit, nullptr, end, start, TRACE_ShadowCast, FVector{}, light))
        return 0;
    return !component->CastShadow || component->LineCheckLevel(hit, end, start, FVector{}, TRACE_ShadowCast, level);
}

// a triangle of the mesh in the world
struct FWorldTriangle {
    FVector Vertices[3];
    const WORD* Indices;

    FWorldTriangle(const UStaticMeshComponent* component, const FStaticMeshRenderData& mesh, const FStaticMeshElement& element, DWORD triangle)
        : Indices(&mesh.IndexBuffer.Indices(element.FirstIndex + triangle * 3))
    {
        for (INT i = 0; i < 3; i++)
            Vertices[i] = TransformPoint(component->LocalToWorld, mesh.VertexBuffer.Vertices(Indices[i]).Position);
    }
    // determinant is the sign of the mesh's transform
    UBOOL FacesAway(const ULightComponent* light, const UDirectionalLightComponent* directionalLight, FLOAT determinant) const
    {
        const FVector normal = Cross(Vertices[2] - Vertices[0], Vertices[1] - Vertices[0]);
        const FPlane position = light->GetPosition();
        const FVector direction = directionalLight
            ? MakeVector(-directionalLight->WorldToLight.XPlane.Z, -directionalLight->WorldToLight.YPlane.Z, -directionalLight->WorldToLight.ZPlane.Z)
            : MakeVector(position.X, position.Y, position.Z) - Vertices[0];
        return Dot(direction, normal) * determinant < 0.f;
    }
};

UBOOL IsTwoSided(const UStaticMeshComponent* component, INT element)
{
    UMaterialInstance* const material = component->GetElementMaterial(element);
    return material && material->GetMaterial()->TwoSided;
}

// a point on a triangle: its place in the world and the way to the light in tangent space
struct FLightingVertex {
    FVector WorldPosition;
    FVector LightVector;

    // 82598c10
    FLightingVertex operator+(const FLightingVertex& other) const { return {WorldPosition + other.WorldPosition, LightVector + other.LightVector}; }
    // 82598ca8
    FLightingVertex operator-(const FLightingVertex& other) const { return {WorldPosition - other.WorldPosition, LightVector - other.LightVector}; }
    FLightingVertex operator*(FLOAT scale) const { return {WorldPosition * scale, LightVector * scale}; }
};

// one light on the texels of a mesh
class FMeshRasterizer {
public:
    FMeshRasterizer(UStaticMeshComponent* component, ULightComponent* light, INT sizeX, INT sizeY, UBOOL bBlocks, INT level)
        : SizeX(sizeX), SizeY(sizeY), Component(component), bCastsShadow(light->HasProjectedShadowing(component)), bBlocks(bBlocks), Light(light),
          LightPosition(light->GetPosition()), Level(level)
    {
        Samples.AddZeroed(sizeX * sizeY);
    }

    struct FSample {
        INT Visibility;     // 0x00
        INT Coverage;       // 0x04, the triangles that lie on it
        FVector LightVector; // 0x08, in tangent space
        FLinearColor Intensity; // 0x14
    };
    const INT SizeX, SizeY; // 0x10

    const FSample& GetSample(INT x, INT y) const { return Samples(y * SizeX + x); }

    // 82598d40: the share of the light around a texel. false when no triangle covers it
    UBOOL GetFiltered(INT x, INT y, FLOAT& visibility) const
    {
        INT lit = 0, total = 0;
        for (INT filterY = 0; filterY < FilterSize; filterY++)
            for (INT filterX = 0; filterX < FilterSize; filterX++) {
                const INT sampleX = x - FilterSize / 2 + filterX, sampleY = y - FilterSize / 2 + filterY;
                if (sampleX < 0 || sampleX >= SizeX || sampleY < 0 || sampleY >= SizeY)
                    continue;
                const FSample& sample = GetSample(sampleX, sampleY);
                lit += Filter[filterX][filterY] * sample.Visibility;
                total += Filter[filterX][filterY] * sample.Coverage;
            }
        if (GetSample(x, y).Coverage <= 0) {
            visibility = 0.f;
            return 0;
        }
        visibility = static_cast<FLOAT>(static_cast<double>(lit) / static_cast<double>(total));
        return 1;
    }

    // 8259be90: the vertices and their places in the map
    void DrawTriangle(FLightingVertex v0, FLightingVertex v1, FLightingVertex v2, FVector2D p0, FVector2D p1, FVector2D p2, UBOOL bFacesAway)
    {
        const auto swap = [](FLightingVertex& vertexA, FVector2D& a, FLightingVertex& vertexB, FVector2D& b) {
            std::swap(vertexA, vertexB);
            std::swap(a, b);
        };
        if (p1.Y < p0.Y && !(p1.Y > p2.Y))
            swap(v0, p0, v1, p1);
        else if (p2.Y < p0.Y && !(p2.Y > p1.Y))
            swap(v0, p0, v2, p2);
        if (p1.Y > p2.Y)
            swap(v1, p1, v2, p2);

        const FLOAT height01 = p1.Y - p0.Y, height02 = p2.Y - p0.Y, height12 = p2.Y - p1.Y;
        const FSide longSide{v0, (v2 - v0) * (1.f / height02), p0.X, (p2.X - p0.X) / height02};
        DrawTrapezoid({v0, (v1 - v0) * (1.f / height01), p0.X, (p1.X - p0.X) / height01}, longSide, p0.Y, p1.Y, bFacesAway);
        DrawTrapezoid({v1, (v2 - v1) * (1.f / height12), p1.X, (p2.X - p1.X) / height12},
            {longSide.Vertex + longSide.Step * height01, longSide.Step, height01 * longSide.XStep + longSide.X, longSide.XStep}, p1.Y, p2.Y,
            bFacesAway);
    }

private:
    static constexpr INT BlockSize = 2; // 0x20

    // a side that goes down from the top of a trapezoid
    struct FSide {
        FLightingVertex Vertex, Step;
        FLOAT X, XStep;
    };

    static INT ClampCeil(FLOAT value, INT maximum)
    {
        const INT result = static_cast<INT>(std::ceil(value));
        return result < 0 ? 0 : result < maximum ? result : maximum;
    }

    // 8259c4e0
    void DrawTrapezoid(const FSide& sideA, const FSide& sideB, FLOAT minY, FLOAT maxY, UBOOL bFacesAway)
    {
        const INT endY = ClampCeil(maxY, SizeY);
        for (INT y = ClampCeil(minY, SizeY); y < endY; y++) {
            const FLOAT down = static_cast<FLOAT>(y) - minY;
            FLOAT minX = down * sideA.XStep + sideA.X, maxX = down * sideB.XStep + sideB.X;
            FLightingVertex minVertex = sideA.Vertex + sideA.Step * down, maxVertex = sideB.Vertex + sideB.Step * down;
            if (minX > maxX) {
                std::swap(minX, maxX);
                std::swap(minVertex, maxVertex);
            }
            if (!(maxX > minX))
                continue;
            const FLightingVertex step = (maxVertex - minVertex) * (1.f / (maxX - minX));
            const INT endX = ClampCeil(maxX, SizeX);
            for (INT x = ClampCeil(minX, SizeX); x < endX; x++)
                TraceSample(x, y, minVertex + step * (static_cast<FLOAT>(x) - minX), bFacesAway);
        }
    }

    // 82599058: one texel, or a block of them with the light of its first
    void TraceSample(INT x, INT y, const FLightingVertex& vertex, UBOOL bFacesAway)
    {
        INT blockSize = 1;
        if (bBlocks) {
            blockSize = std::min(BlockSize, std::min(SizeX, SizeY));
            if (x + blockSize >= SizeX || y + blockSize >= SizeY)
                blockSize = 1;
            if (x % blockSize || y % blockSize)
                return;
        }
        const auto forBlock = [&](auto&& set) {
            for (INT blockY = 0; blockY < blockSize; blockY++)
                for (INT blockX = 0; blockX < blockSize; blockX++)
                    set(Samples((y + blockY) * SizeX + x + blockX));
        };
        const FSample first = GetSample(x, y);
        const FVector lightVector = SafeNormal(vertex.LightVector);
        const FLinearColor intensity = Light->GetDirectIntensity(vertex.WorldPosition);
        forBlock([&](FSample& sample) {
            sample.LightVector = lightVector;
            sample.Intensity = intensity;
            sample.Coverage = first.Coverage + 1;
        });
        if (bFacesAway || !Light->AffectsBounds(FBoxSphereBounds{vertex.WorldPosition, FVector{}, 0.f}))
            return;
        if (bCastsShadow && !IsLit(Component, Light, vertex.WorldPosition, GetLightVector(LightPosition, vertex.WorldPosition), Level))
            return;
        forBlock([&](FSample& sample) { sample.Visibility = first.Visibility + 1; });
    }

    UStaticMeshComponent* Component; // 0x00
    TArray<FSample> Samples;         // 0x04
    UBOOL bCastsShadow;              // 0x18
    UBOOL bBlocks;                   // 0x1c
    ULightComponent* Light;          // 0x24
    FPlane LightPosition;            // 0x30
    INT Level;                       // 0x40
};

void MarkBuiltIntoLightMap(ULightComponent* light, TArray<FGuid>& lightGuids)
{
    light->bHasLightEverBeenBuiltIntoLightMap = 1;
    lightGuids.AddItem(light->LightmapGuid);
}

// 82599d90: one light in a texture, a new light map is made for the first
void CacheTextureLight(UStaticMeshComponent* component, ULightComponent* light, FLOAT determinant, UBOOL bInLightMap, FLightMapData2D*& lightMap,
    const FStaticMeshRenderData& mesh, FStaticMeshComponentLODInfo& levelInfo, const FLightingCacheOptions& options, INT level)
{
    const auto* const directionalLight = Cast<UDirectionalLightComponent>(light);
    const FPlane localLight = TransformPosition(component->WorldToLocal, light->GetPosition());
    INT sizeX = 0, sizeY = 0;
    component->GetLightMapResolution(sizeX, sizeY);
    FMeshRasterizer rasterizer(component, light, sizeX, sizeY, !options.bHighQuality, level);

    for (INT elementIndex = 0; elementIndex < mesh.Elements.Num(); elementIndex++) {
        const FStaticMeshElement& element = mesh.Elements(elementIndex);
        const UBOOL bTwoSided = IsTwoSided(component, elementIndex);
        for (DWORD i = 0; i < static_cast<DWORD>(element.NumTriangles); i++) {
            const FWorldTriangle triangle(component, mesh, element, i);
            FLightingVertex vertices[3];
            FVector2D points[3];
            for (INT k = 0; k < 3; k++) {
                const FStaticMeshVertex& vertex = mesh.VertexBuffer.Vertices(triangle.Indices[k]);
                const auto* const tangents = reinterpret_cast<const FPackedNormal*>(mesh.VertexBuffer.Vertices.Tangents(triangle.Indices[k]));
                const FVector lightVector = GetLightVector(localLight, vertex.Position);
                vertices[k] = {triangle.Vertices[k],
                    MakeVector(Dot(tangents[0].Unpack(), lightVector), Dot(tangents[1].Unpack(), lightVector), Dot(tangents[2].Unpack(), lightVector))};
                const FVector2D coordinates = mesh.VertexBuffer.Vertices.UV(triangle.Indices[k], component->StaticMesh->LightMapCoordinateIndex);
                points[k].X = coordinates.X * static_cast<FLOAT>(sizeX) - 0.5f;
                points[k].Y = coordinates.Y * static_cast<FLOAT>(sizeY) - 0.5f;
            }
            const UBOOL bFacesAway = triangle.FacesAway(light, directionalLight, determinant) && !bTwoSided;
            rasterizer.DrawTriangle(vertices[0], vertices[1], vertices[2], points[0], points[1], points[2], bFacesAway);
        }
    }

    UBOOL bAnyLit = 0;
    if (bInLightMap) {
        if (!lightMap)
            lightMap = new FLightMapData2D(sizeX, sizeY);
        for (INT y = 0; y < sizeY; y++)
            for (INT x = 0; x < sizeX; x++) {
                FLOAT visibility = 0.f;
                if (!rasterizer.GetFiltered(x, y, visibility))
                    continue;
                if (visibility > 0.f) {
                    const FMeshRasterizer::FSample& sample = rasterizer.GetSample(x, y);
                    const FLinearColor& intensity = sample.Intensity;
                    (*lightMap)(x, y).AddLight(
                        FLinearColor{intensity.R * visibility, intensity.G * visibility, intensity.B * visibility, intensity.A * visibility},
                        sample.LightVector);
                    bAnyLit = 1;
                }
                (*lightMap)(x, y).bIsMapped = 1;
            }
        if (bAnyLit)
            MarkBuiltIntoLightMap(light, lightMap->LightGuids);
    } else {
        FShadowMapData2D shadowMap(sizeX, sizeY);
        for (INT y = 0; y < sizeY; y++)
            for (INT x = 0; x < sizeX; x++) {
                FShadowSample& sample = shadowMap(x, y);
                if (!rasterizer.GetFiltered(x, y, sample.Visibility))
                    continue;
                if (sample.Visibility > 0.f)
                    bAnyLit = 1;
                sample.bIsMapped = 1;
            }
        if (bAnyLit)
            levelInfo.ShadowMaps.AddItem(CreateShadowMap2D(component->GetOutermost(), shadowMap, light->LightGuid,
                mesh.Elements.Num() == 1 ? component->GetElementMaterial(0) : nullptr));
    }
    if (!bAnyLit)
        component->IrrelevantLights.AddItem(light->LightGuid);
}

// 8259a988: the same in the vertices
void CacheVertexLight(UStaticMeshComponent* component, ULightComponent* light, FLOAT determinant, UBOOL bCastsShadow, UBOOL bInLightMap,
    FLightMapData1D*& lightMap, const FStaticMeshRenderData& mesh, const FLightingCacheOptions& options, FStaticMeshComponentLODInfo& levelInfo,
    INT level)
{
    const auto* const directionalLight = Cast<UDirectionalLightComponent>(light);
    const auto* const pointLight = Cast<UPointLightComponent>(light);
    const FPlane lightPosition = light->GetPosition();
    const FPlane localLight = TransformPosition(component->WorldToLocal, lightPosition);
    const FLOAT radiusSquared = pointLight ? pointLight->Radius * pointLight->Radius : 0.f;
    const auto isInReach = [&](const FVector& lightVector) { return !pointLight || !(Dot(lightVector, lightVector) > radiusSquared); };

    TArray<FLOAT> visibilities, weights;
    visibilities.AddZeroed(mesh.NumVertices);
    weights.AddZeroed(mesh.NumVertices);
    UBOOL bAnyLit = 0;
    for (INT elementIndex = 0; elementIndex < mesh.Elements.Num(); elementIndex++) {
        const FStaticMeshElement& element = mesh.Elements(elementIndex);
        const UBOOL bTwoSided = IsTwoSided(component, elementIndex);
        for (DWORD i = 0; i < static_cast<DWORD>(element.NumTriangles); i++) {
            const FWorldTriangle triangle(component, mesh, element, i);
            const UBOOL bIsDark = triangle.FacesAway(light, directionalLight, determinant) && !bTwoSided;
            if (component->bUseSubDivisions && options.bHighQuality) {
                // points all over the triangle, each counts for the corners near it
                const FVector edge1 = triangle.Vertices[1] - triangle.Vertices[0], edge2 = triangle.Vertices[2] - triangle.Vertices[0];
                const FLOAT perUnit = 1.f / static_cast<FLOAT>(component->SubDivisionStepSize);
                const auto getCount = [&](const FVector& edge) {
                    const INT count = static_cast<INT>(perUnit * std::sqrt(Dot(edge, edge)));
                    return count < component->MinSubDivisions ? component->MinSubDivisions
                        : count < component->MaxSubDivisions  ? count
                                                              : component->MaxSubDivisions;
                };
                const INT count1 = getCount(edge1), count2 = getCount(edge2);
                FLOAT lit[3] = {}, total[3] = {};
                for (INT step1 = 0; step1 < count1; step1++)
                    for (INT step2 = 0; step2 < count2; step2++) {
                        const FLOAT share1 = (static_cast<FLOAT>(step1) + 0.5f) / static_cast<FLOAT>(count1);
                        const FLOAT share2 = (static_cast<FLOAT>(step2) + 0.5f) / static_cast<FLOAT>(count2);
                        const FLOAT shares[3] = {1.f - share1 - share2, share1, share2};
                        if (shares[0] < 0.f)
                            continue;
                        const FVector point = triangle.Vertices[0] + edge1 * share1 + edge2 * share2;
                        const FVector lightVector = GetLightVector(lightPosition, point);
                        if (!isInReach(lightVector))
                            continue;
                        const UBOOL bLit = !bIsDark && (!bCastsShadow || IsLit(component, light, point, lightVector, level));
                        for (INT k = 0; k < 3; k++) {
                            if (bLit)
                                lit[k] += shares[k];
                            total[k] += shares[k];
                        }
                        if (bLit)
                            bAnyLit = 1;
                    }
                for (INT k = 0; k < 3; k++) {
                    visibilities(triangle.Indices[k]) += lit[k];
                    weights(triangle.Indices[k]) += total[k];
                }
                continue;
            }
            for (INT k = 0; k < 3 && !bIsDark; k++) {
                const FVector lightVector = GetLightVector(lightPosition, triangle.Vertices[k]);
                if (!isInReach(lightVector))
                    continue;
                if (!bCastsShadow || IsLit(component, light, triangle.Vertices[k], lightVector, level)) {
                    bAnyLit = 1;
                    visibilities(triangle.Indices[k]) += 1.f;
                }
                weights(triangle.Indices[k]) += 1.f;
            }
        }
    }

    if (!bAnyLit) {
        component->IrrelevantLights.AddItem(light->LightGuid);
    } else if (bInLightMap) {
        if (!lightMap)
            lightMap = new FLightMapData1D(mesh.NumVertices);
        MarkBuiltIntoLightMap(light, lightMap->LightGuids);
        for (INT i = 0; i < mesh.NumVertices; i++) {
            if (!(weights(i) > 0.f))
                continue;
            const FStaticMeshVertex& vertex = mesh.VertexBuffer.Vertices(i);
            const auto* const tangents = reinterpret_cast<const FPackedNormal*>(mesh.VertexBuffer.Vertices.Tangents(i));
            const FVector lightVector = GetLightVector(localLight, vertex.Position);
            const FVector direction = SafeNormal(MakeVector(
                Dot(tangents[0].Unpack(), lightVector), Dot(tangents[1].Unpack(), lightVector), Dot(tangents[2].Unpack(), lightVector)));
            const FLinearColor intensity = light->GetDirectIntensity(TransformPoint(component->LocalToWorld, vertex.Position));
            const FLOAT visibility = visibilities(i) / weights(i);
            lightMap->Data(i).AddLight(
                FLinearColor{intensity.R * visibility, intensity.G * visibility, intensity.B * visibility, intensity.A * visibility}, direction);
            lightMap->Data(i).bIsMapped = 1;
        }
    } else {
        for (INT i = 0; i < mesh.NumVertices; i++)
            visibilities(i) = weights(i) > 0.f ? visibilities(i) / weights(i) : 0.f;
        levelInfo.ShadowVertexBuffers.AddItem(CreateShadowMap1D(component->GetOutermost(), light->LightGuid, visibilities));
    }
}

template <class TShadowMap, class TArrayType>
UBOOL HasShadowMap(const TArrayType& shadowMaps, const ULightComponent* light)
{
    for (INT i = 0; i < shadowMaps.Num(); i++)
        if (static_cast<const TShadowMap*>(shadowMaps(i))->LightGuid == light->LightGuid)
            return 1;
    return 0;
}
}

// 82599650
void UStaticMeshComponent::CacheLighting(const FLightingCacheOptions& options)
{
    const UBOOL bHasStaticShadowing = HasStaticShadowing();
    FComponentReattachContext reattach(this);
    // only what is missing, for a mesh with one level
    const UBOOL bKeepsMaps = options.bKeepCache && (!StaticMesh || StaticMesh->LODModels.Num() <= 1);
    if (!bKeepsMaps)
        InvalidateLightingCache();
    if (!StaticMesh || !bHasStaticShadowing)
        return;

    for (INT level = 0; level < StaticMesh->LODModels.Num(); level++) {
        // the mesh is traced as this level draws it
        TArray<FkDOPNode> nodes;
        TArray<FkDOPCollisionTriangle> triangles;
        if (level > 0) {
            nodes = StaticMesh->CollisionNodes;
            triangles = StaticMesh->CollisionTriangles;
            TArray<FkDOPBuildCollisionTriangle> levelTriangles;
            GetCollisionTriangles(StaticMesh->LODModels(level), levelTriangles);
            BuildkDOPTree(levelTriangles, StaticMesh->CollisionNodes, StaticMesh->CollisionTriangles);
        }
        if (level >= LODData.Num())
            LODData.AddZeroed();

        FStaticMeshComponentLODInfo& levelInfo = LODData(level);
        const FStaticMeshRenderData& mesh = StaticMesh->LODModels(level);
        FLightMapData2D* textureLightMap = nullptr;
        FLightMapData1D* vertexLightMap = nullptr;
        const FLOAT determinant = MatrixDeterminant(LocalToWorld) > 0.f ? 1.f : -1.f;
        TArray<ULightComponent*> lights;
        GetRelevantLights(this, 0, lights);
        for (INT i = 0; i < lights.Num(); i++) {
            ULightComponent* const light = lights(i);
            const UBOOL bCastsShadow = light->HasProjectedShadowing(this);
            const UBOOL bInLightMap = light->UsesDirectLightMap(bForceDirectLightMap);
            if ((!bInLightMap && !bCastsShadow) || !light->HasStaticShadowing())
                continue;
            if (bInLightMap && !light->bEnabled) {
                IrrelevantLights.AddItem(light->LightGuid);
                continue;
            }

            INT sizeX = 0, sizeY = 0;
            GetLightMapResolution(sizeX, sizeY);
            const UBOOL bUsesTexture = sizeX > 0 && sizeY > 0 && StaticMesh->LightMapCoordinateIndex >= 0
                && StaticMesh->LightMapCoordinateIndex < mesh.VertexBuffer.NumTexCoords;
            if (bKeepsMaps) {
                if (IrrelevantLights.FindItem(light->LightGuid) != -1)
                    continue;
                if (bInLightMap ? levelInfo.LightMap && levelInfo.LightMap->LightGuids.FindItem(light->LightmapGuid) != -1
                        : bUsesTexture ? HasShadowMap<UShadowMap2D>(levelInfo.ShadowMaps, light)
                                       : HasShadowMap<UShadowMap1D>(levelInfo.ShadowVertexBuffers, light))
                    continue;
            }
            if (bUsesTexture)
                CacheTextureLight(this, light, determinant, bInLightMap, textureLightMap, mesh, levelInfo, options, level);
            else
                CacheVertexLight(this, light, determinant, bCastsShadow, bInLightMap, vertexLightMap, mesh, options, levelInfo, level);
        }

        // the console cannot pack light maps in textures, what was gathered is dropped
        if (textureLightMap) {
            if (textureLightMap->LightGuids.Num())
                levelInfo.LightMap = nullptr;
            delete textureLightMap;
        } else if (vertexLightMap) {
            levelInfo.LightMap = CreateLightMap1D(this, *vertexLightMap);
            delete vertexLightMap;
        }
        if (level > 0) {
            StaticMesh->CollisionNodes = nodes;
            StaticMesh->CollisionTriangles = triangles;
        }
    }
}
