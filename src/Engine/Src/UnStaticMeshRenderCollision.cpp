// checks of lines, moving boxes and boxes against the triangles of a static mesh, through its tree of bounding boxes.
#include "UnkDOPTree.h"
#include "UnMatrix.h"
#include "UnParticle.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"
#include <cfloat>
#include <cmath>
#include <utility>

// the caller wants the triangles even when the mesh has simple shapes
constexpr DWORD TRACE_Triangles = 0x100 | 0x20000;

// 825922a8, a triangle: 824575d0
void GetCollisionTriangles(const FStaticMeshRenderData& mesh, TArray<FkDOPBuildCollisionTriangle>& triangles)
{
    const TArray<WORD>& indices = mesh.IndexBuffer.Indices;
    for (INT i = 0; i < indices.Num(); i += 3) {
        FkDOPBuildCollisionTriangle triangle;
        triangle.V1 = indices(i);
        triangle.V2 = indices(i + 1);
        triangle.V3 = indices(i + 2);
        triangle.MaterialIndex = 0;
        const INT corners[3] = {triangle.V1, triangle.V2, triangle.V3};
        for (INT c = 0; c < 3; c++)
            triangle.Corners[c] = mesh.VertexBuffer.Vertices(corners[c]).Position;
        triangle.Centroid = (triangle.Corners[0] + triangle.Corners[1] + triangle.Corners[2]) * (1.f / 3.f);
        triangles.AddItem(triangle);
    }
}

static FkDOPSource GetSource(const UStaticMeshComponent* component, INT level)
{
    const UStaticMesh* const mesh = component->StaticMesh;
    const auto& vertices = mesh->LODModels(level).VertexBuffer.Vertices;
    return {mesh->CollisionNodes, mesh->CollisionTriangles, &vertices(0).Position, static_cast<INT>(sizeof(vertices(0))),
            component->LocalToWorld, component->WorldToLocal, component->LocalToWorldDeterminant, component};
}

// 82592390
UBOOL UStaticMeshComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    return LineCheckLevel(result, end, start, extent, traceFlags, 0);
}
// 82592a80: 0 for a hit
UBOOL UStaticMeshComponent::LineCheckLevel(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent,
                                           DWORD traceFlags, INT level)
{
    if (!StaticMesh)
        return 1;
    const UBOOL isLine = extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f;
    const UBOOL simple = isLine ? StaticMesh->UseSimpleLineCollision : StaticMesh->UseSimpleBoxCollision;
    result.Time = 1.f;

    if (Owner && simple && !(traceFlags & TRACE_Triangles)) {
        if (!StaticMesh->BodySetup)
            return 1;
        FMatrix transform;
        FVector scale;
        GetTransformAndScale(this, transform, scale);
        if (AggregateLineCheck(StaticMesh->BodySetup->AggGeom, result, transform, scale, end, start, extent, traceFlags & TRACE_SingleResult))
            return 1;
        PullBack(result, start, end);
        result.Component = this;
        result.Actor = Owner;
        result.PhysMaterial = StaticMesh->BodySetup->PhysMaterial;
        return 0;
    }

    if (!StaticMesh->CollisionNodes.Num())
        return 1;
    if (!LineCheckTree(GetSource(this, level), result, end, start, extent, traceFlags))
        return 1;
    result.Component = this;
    result.Actor = Owner;
    PullBack(result, start, end);
    return 0;
}

// 82593148: 0 when the box touches the mesh. the location is where the box is free again.
UBOOL UStaticMeshComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD)
{
    if (!StaticMesh)
        return 1;
    if (!StaticMesh->UseSimpleBoxCollision) {
        if (!StaticMesh->CollisionNodes.Num())
            return 1;
        if (!PointCheckTree(GetSource(this, 0), result, location, extent))
            return 1;
        NormalizeInPlace(result.Normal);
        result.Component = this;
        result.Actor = Owner;
        return 0;
    }
    if (!StaticMesh->BodySetup)
        return 1;
    FMatrix transform;
    FVector scale;
    GetTransformAndScale(this, transform, scale);
    FCheckResult shapeResult;
    if (AggregatePointCheck(StaticMesh->BodySetup->AggGeom, shapeResult, transform, scale, location, extent))
        return 1;
    result.Normal = shapeResult.Normal;
    result.Location = shapeResult.Location;
    result.Component = this;
    result.Actor = Owner;
    result.PhysMaterial = StaticMesh->BodySetup->PhysMaterial;
    return 0;
}
