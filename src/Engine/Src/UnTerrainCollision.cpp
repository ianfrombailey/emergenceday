// lines and boxes against terrain. lines may walk over its patches, boxes need the tree that was built when the level was saved.
#include "UnAnim.h"
#include "UnClass.h"
#include "UnLightMap.h"
#include "UnMatrix.h"
#include "UnComponentReattach.h"
#include "UnParticle.h"
#include "UnPrimitiveOctree.h"
#include "UnTerrainEdit.h"
#include "UnWorld.h"
#include "UnkDOPTree.h"
#include <cfloat>
#include <cmath>

constexpr DWORD TRACE_TerrainPatches = 0x4000;
constexpr DWORD TRACE_TerrainIgnoreHoles = 0x10000;

static ATerrain* GetTerrainOf(const UTerrainComponent* component) { return static_cast<ATerrain*>(component->Outer); }

void UTerrainComponent::AddReferencedObjects(TArray<UObject*>& objects)
{
    if (LightMap)
        LightMap->AddReferencedObjects(objects);
}

void UTerrainComponent::InvalidateLightingCache()
{
    Super::InvalidateLightingCache();
    FComponentReattachContext reattach(this);
    IrrelevantLights.Empty();
    ShadowMaps.Empty();
    LightMap = nullptr;
}

void UTerrainComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    FMatrix section = MatrixIdentity;
    MatrixRow(section, 3) = MakeVector(static_cast<FLOAT>(SectionBaseX), static_cast<FLOAT>(SectionBaseY), 0.f);
    LocalToWorld = section * parentToWorld;
    SetTransformedToWorld();
}

void UTerrainComponent::UpdateBounds()
{
    if (PatchBounds.Num() != SectionSizeX * SectionSizeY)
        BuildPatchBounds();
    FBox box{};
    const auto extend = [&](const FVector& low, const FVector& high) { // 82324778
        if (!box.IsValid) {
            box = {low, high, 1};
            return;
        }
        for (INT i = 0; i < 3; i++) {
            FLOAT &least = (&box.Min.X)[i], &most = (&box.Max.X)[i];
            least = (&low.X)[i] < least ? (&low.X)[i] : least;
            most = (&high.X)[i] > most ? (&high.X)[i] : most;
        }
    };
    for (INT y = 0; y < SectionSizeY; y++)
        for (INT x = 0; x < SectionSizeX; x++) {
            const FVector& bounds = PatchBounds(SectionSizeX * y + x); // lowest, highest, outside
            extend(MakeVector(x - bounds.Z, y - bounds.Z, bounds.X), MakeVector(x + 1 + bounds.Z, y + 1 + bounds.Z, bounds.Y));
        }
    Bounds = BoxBounds(TransformBox(box, LocalToWorld));
}

// 824bfcc8: the last row and column belong to the next patch and are taken once
void UTerrainComponent::GetCollisionData(TArray<FVector>& vertices, TArray<INT>& indices, const FVector& scale) const
{
    ATerrain* const terrain = GetTerrainOf(this);
    INT& level = terrain->CollisionTesselationLevel;
    level = level < 1 ? 1 : level < terrain->MaxTesselationLevel ? level : terrain->MaxTesselationLevel;
    for (INT y = 0; y <= SectionSizeY; y++)
        for (INT subY = 0; subY < (y < SectionSizeY ? level : 1); subY++)
            for (INT x = 0; x <= SectionSizeX; x++) {
                const FTerrainPatch patch = GetPatch(terrain, SectionBaseX + x, SectionBaseY + y);
                for (INT subX = 0; subX < (x < SectionSizeX ? level : 1); subX++) {
                    const FVector v = GetCollisionVertex(terrain, patch, SectionBaseX + x, SectionBaseY + y, subX, subY, level);
                    vertices.AddItem(MakeVector(v.X * scale.X, v.Y * scale.Y, v.Z * scale.Z));
                }
            }

    const INT rows = SectionSizeY * level, columns = SectionSizeX * level;
    for (INT row = 0; row < rows; row++)
        for (INT column = 0; column < columns; column++) {
            if (IsHole(terrain, SectionBaseX + column / level, SectionBaseY + row / level))
                continue;
            const INT corner = row * (columns + 1) + column, next = (row + 1) * (columns + 1) + column;
            for (const INT index : {corner, corner + 1, next + 1, corner, next + 1, next})
                indices.AddItem(index);
        }
}

// 824c0400
void UTerrainComponent::BuildCollisionTree()
{
    CollisionVertices.Empty();
    TArray<INT> indices;
    GetCollisionData(CollisionVertices, indices, MakeVector(1.f, 1.f, 1.f));
    TArray<FkDOPBuildCollisionTriangle> triangles;
    triangles.Empty(indices.Num() / 3);
    for (INT i = 0; i < indices.Num(); i += 3) {
        FkDOPBuildCollisionTriangle triangle;
        triangle.V1 = indices(i);
        triangle.V2 = indices(i + 1);
        triangle.V3 = indices(i + 2);
        triangle.MaterialIndex = 0;
        for (INT c = 0; c < 3; c++)
            triangle.Corners[c] = CollisionVertices(indices(i + c));
        triangle.Centroid = (triangle.Corners[0] + triangle.Corners[1] + triangle.Corners[2]) * (1.f / 3.f);
        triangles.AddItem(triangle);
    }
    BuildkDOPTree(triangles, BoxCheckTree.Nodes, BoxCheckTree.Triangles);
}

void UTerrainComponent::PreSave()
{
    constexpr DWORD packageWithoutPhysics = 0x8;
    for (const UObject* object = this; object; object = object->Outer)
        if (object->ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject))
            return;
    if (!Owner)
        return;
    BuildCollisionTree();
    UObject* outermost = this;
    while (outermost->Outer)
        outermost = outermost->Outer;
    if (!(static_cast<UPackage*>(outermost)->PackageFlags & packageWithoutPhysics))
        NOT_DECOMPILED(0x82419188); // cooks the triangle mesh of the physics
}

static FkDOPSource GetSource(const UTerrainComponent* component)
{
    const ATerrain* const terrain = GetTerrainOf(component);
    const FMatrix localToWorld = terrain->LocalToWorld();
    return {component->BoxCheckTree.Nodes, component->BoxCheckTree.Triangles, &component->CollisionVertices(0), sizeof(FVector),
            localToWorld, terrain->WorldToLocal(), MatrixDeterminant(localToWorld)};
}

// 0 when the box touches the terrain
UBOOL UTerrainComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD)
{
    if (!BoxCheckTree.Nodes.Num() || !PointCheckTree(GetSource(this), result, location, extent))
        return 1;
    result.Component = this;
    result.Actor = Owner;
    return 0;
}

// 824c0b58: cuts off what is outside of the box. false when nothing is left.
static UBOOL ClipLineWithBox(const FBox& box, const FVector& start, const FVector& end, FVector& clippedStart, FVector& clippedEnd)
{
    clippedStart = start;
    clippedEnd = end;
    const auto cut = [](const FVector& a, const FVector& b, INT axis, FLOAT side) {
        const FLOAT t = (side - (&a.X)[axis]) / ((&b.X)[axis] - (&a.X)[axis]);
        return (b - a) * t + a;
    };
    for (INT axis = 0; axis < 3; axis++)
        for (const FLOAT sign : {-1.f, 1.f}) {
            const FLOAT side = (sign < 0.f ? &box.Min.X : &box.Max.X)[axis];
            const auto isOut = [&](const FVector& v) { return ((&v.X)[axis] - side) * sign > 0.f; };
            const UBOOL startOut = isOut(clippedStart), endOut = isOut(clippedEnd);
            if (startOut && endOut) {
                clippedStart = clippedEnd = start;
                return 0;
            }
            if (endOut)
                clippedEnd = cut(clippedStart, clippedEnd, axis, side);
            else if (startOut)
                clippedStart = cut(clippedEnd, clippedStart, axis, side);
        }
    return 1;
}

// only from above. the time must be less than the one that is there.
static UBOOL LineHitsTriangle(FCheckResult& result, const FVector& v0, const FVector& v1, const FVector& v2, const FVector& start, const FVector& direction)
{
    const FVector side1 = v1 - v0, side2 = v2 - v0;
    const FVector p = Cross(direction, side1);
    const FLOAT determinant = Dot(p, side2);
    if (determinant < 1e-5f)
        return 0;
    const FVector offset = start - v0;
    const FLOAT u = Dot(offset, p);
    if (u < 0.f || determinant < u)
        return 0;
    const FVector q = Cross(offset, side2);
    const FLOAT v = Dot(q, direction);
    if (v < 0.f || determinant < u + v)
        return 0;
    const FLOAT time = Dot(q, side1) / determinant;
    if (time < 0.f || result.Time < time)
        return 0;
    result.Normal = SafeNormal(Cross(v2 - v1, side1));
    result.Time = Dot(v0 - start, result.Normal) / Dot(direction, result.Normal);
    return 1;
}

// walks over the patches below the line and stops at the first that it hits
static void CheckPatches(const UTerrainComponent* component, FCheckResult& result, const FVector& start, const FVector& end,
                         const FVector& clippedStart, const FVector& clippedEnd, DWORD traceFlags)
{
    ATerrain* const terrain = GetTerrainOf(component);
    const FMatrix worldToLocal = terrain->WorldToLocal();
    const FVector localStart = TransformPoint(worldToLocal, start), direction = TransformPoint(worldToLocal, end) - localStart;
    const auto invert = [](FLOAT f) { return f * f > 1e-10f ? 1.f / f : 0.f; };
    const FVector oneOverDirection = MakeVector(invert(direction.X), invert(direction.Y), invert(direction.Z));

    const FVector a = TransformPoint(worldToLocal, clippedStart), b = TransformPoint(worldToLocal, clippedEnd);
    const auto toPatch = [](FLOAT place, INT base, INT size) {
        const INT patch = static_cast<INT>(place), last = base + size - 1;
        return patch < base ? base : patch < last ? patch : last;
    };
    const INT minX = toPatch(a.X < b.X ? a.X : b.X, component->SectionBaseX, component->SectionSizeX);
    const INT maxX = toPatch(a.X < b.X ? b.X : a.X, component->SectionBaseX, component->SectionSizeX);
    const INT minY = toPatch(a.Y < b.Y ? a.Y : b.Y, component->SectionBaseY, component->SectionSizeY);
    const INT maxY = toPatch(a.Y < b.Y ? b.Y : a.Y, component->SectionBaseY, component->SectionSizeY);
    if (!result.Actor)
        result.Time = 1.f;

    const INT level = terrain->MaxTesselationLevel;
    for (INT y = minY; y <= maxY; y++)
        for (INT x = minX; x <= maxX; x++) {
            if (!(traceFlags & TRACE_TerrainIgnoreHoles) && IsHole(terrain, x, y))
                continue;
            const FVector& bounds = component->PatchBounds((y - component->SectionBaseY) * component->SectionSizeX - component->SectionBaseX + x);
            const FVector center = MakeVector(x + 0.5f, y + 0.5f, (bounds.X + bounds.Y) * 0.5f);
            const FVector extent = MakeVector(bounds.Z + 0.5f, bounds.Z + 0.5f, bounds.Y - center.Z);
            if (!LineBoxIntersect(center, extent, localStart, direction, oneOverDirection))
                continue;

            const FTerrainPatch patch = GetPatch(terrain, x, y);
            FVector rows[2][MaxTessellation + 1];
            for (INT subX = 0; subX <= level; subX++)
                rows[0][subX] = GetCollisionVertex(terrain, patch, x, y, subX, 0, level);
            for (INT subY = 1; subY <= level; subY++) {
                FVector* const high = rows[subY & 1];
                const FVector* const low = rows[~subY & 1];
                for (INT subX = 0; subX <= level; subX++)
                    high[subX] = GetCollisionVertex(terrain, patch, x, y, subX, subY, level);
                for (INT i = 0; i < level; i++) {
                    UBOOL hit = LineHitsTriangle(result, low[i], high[i], high[i + 1], localStart, direction);
                    hit |= LineHitsTriangle(result, high[i + 1], low[i + 1], low[i], localStart, direction);
                    if (!hit)
                        continue;
                    result.Component = const_cast<UTerrainComponent*>(component);
                    result.Actor = component->Owner;
                    result.Material = nullptr;
                    NormalizeInPlace(result.Normal);
                    result.Normal = SafeNormal(TransformNormal(TransposeAdjoint(terrain->LocalToWorld()), result.Normal));
                    return;
                }
            }
        }
}

// 0 for a hit
UBOOL UTerrainComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    const UBOOL isLine = extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f;
    result.Time = 1.f;
    if (isLine && ((traceFlags & TRACE_TerrainPatches) || !BoxCheckTree.Nodes.Num())) {
        const FBox box{Bounds.Origin - Bounds.BoxExtent, Bounds.Origin + Bounds.BoxExtent, 1};
        FVector clippedStart, clippedEnd;
        if (!ClipLineWithBox(box, start, end, clippedStart, clippedEnd))
            return 1;
        CheckPatches(this, result, start, end, clippedStart, clippedEnd, traceFlags);
    } else if (BoxCheckTree.Nodes.Num() && LineCheckTree(GetSource(this), result, end, start, extent, traceFlags)) {
        result.Component = this;
    }
    if (result.Component != this)
        return 1;
    result.Actor = Owner;
    PullBack(result, start, end);
    return 0;
}

UBOOL ATerrain::ActorLineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    UBOOL hit = 0;
    for (INT i = 0; i < Components.Num(); i++)
        if (UPrimitiveComponent* primitive = Cast<UPrimitiveComponent>(Components(i)))
            hit |= !primitive->LineCheck(result, end, start, extent, traceFlags);
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i))
            hit |= !TerrainComponents(i)->LineCheck(result, end, start, extent, traceFlags);
    return !hit;
}
