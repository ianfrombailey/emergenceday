// a height field shape in the simulation. numbers are console offsets.
#pragma once

#include "Actor.h"
#include "SimHeightField.h"
#include "SimpleShapes.h"

struct ConvexHullData;

// 820762c0
class HeightFieldShapeSim final : public SingleShapeSim<HeightFieldShapeSim, HeightFieldShape>
{
public:
    static constexpr u32 NO_TRIANGLE = 0xffffffff;

    HeightFieldShapeSim(const HeightFieldCoreDesc& desc, Scene* scene, u32 id);

    void SetHeightField(SimHeightField* field);
    NxHeightField* GetHeightField() const override { return Field->GetNxHeightField(); }    // 829c81b8
    u32 GetMeshFlags() const override { return MeshFlags; }
    void SetMeshFlags(u32 flags) override;
    NxReal GetHeightScale() const override { return HeightScale; }              // 829ca330
    void SetHeightScale(NxReal scale) override;
    NxReal GetRowScale() const override { return RowScale; }                    // 829ca338
    void SetRowScale(NxReal scale) override;
    NxReal GetColumnScale() const override { return ColumnScale; }              // 829ca340
    void SetColumnScale(NxReal scale) override;
    u16 GetMaterialIndexHighBits() const override { return MaterialHighBits; }  // 829ca348
    void SetMaterialIndexHighBits(u16 bits) override;
    u16 GetHoleMaterial() const override { return HoleMaterial; }               // 829ca350
    void SetHoleMaterial(u16 material) override;

    bool IsShapePointOnHeightField(NxReal x, NxReal z) const override;
    NxReal GetHeightAtShapePoint(NxReal x, NxReal z) const override;
    u16 GetMaterialAtShapePoint(NxReal x, NxReal z) const override;
    // not of unit length.
    NxVec3 GetNormalAtShapePoint(NxReal x, NxReal z) const override;
    NxVec3 GetSmoothNormalAtShapePoint(NxReal x, NxReal z) const override;
    // two triangles in a cell, none outside and in a hole.
    // the volume is in the frame of the shape. the solid part counts too.
    bool TouchesShapeSphere(const NxSphere& sphere) const;      // 82a16f60
    bool TouchesShapeBox(const NxBox& box) const;               // 82a10f30
    bool TouchesShapeCapsule(const NxCapsule& capsule) const;   // 82a0b030
    bool TouchesShapeHull(const ConvexHullData& hull, const NxMat34& pose) const;
    u32 GetTriangleAtShapePoint(NxReal x, NxReal z) const;
    bool GetTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation, bool worldRotation) const override;
    bool OverlapAABBTriangles(const NxBounds3& bounds, u32 flags, NxU32& count, const NxU32*& triangles) const override;

    void GetLocalBounds(NxBounds3& bounds) override;
    NxSphere GetLocalSphere() const override;
    void ComputeWorldBounds(NxBounds3& bounds) override;
    void GetWorldSphere(NxSphere& sphere) const override;
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;
    void Visualize(NxDebugRenderable& renderable) override;

    SimHeightField* Field = nullptr;                    // 14c
    NxReal HeightScale;                                 // 150
    NxReal RowScale;                                    // 154
    NxReal ColumnScale;                                 // 158
    u16 MaterialHighBits;                               // 15c
    u16 HoleMaterial;                                   // 15e
    u32 MeshFlags;                                      // 160
    NxReal InverseRowScale;                             // 164
    NxReal InverseColumnScale;                          // 168
    NxReal InverseHeightScale;                          // 16c

    // where a point is closest to the surface, with one solid triangle there.
    struct SurfacePoint
    {
        NxVec3 Point;
        u32 Triangle;
    };
    static constexpr int MAX_SURFACE_POINTS = 8;
    // the edges and corners that two cells share belong to one of them. without withEdges only the inside of the triangles counts.
    int GetClosestPoints(u32 row, u32 column, const NxVec3& point, SurfacePoint (&found)[MAX_SURFACE_POINTS], bool withEdges) const;
    // the foot of the point on the triangle, false when it is outside.
    bool ProjectOnTriangle(u32 triangle, const NxVec3& point, NxVec3& foot) const;
    void GetEdge(u32 edge, NxVec3& start, NxVec3& along) const;
    // on the border of the solid part or convex. the field can turn its own border off.
    bool IsCollisionEdge(u32 edge) const;
    bool IsCollisionVertex(u32 vertex) const;
    // the segment passes behind a collision edge.
    bool PassesBehindEdge(const NxVec3& from, const NxVec3& to) const;
    // on the solid side, also in a hole.
    bool IsBehindSurface(const NxVec3& point) const;
    // gives the place along the edge, 0 to 1 when the foot is on it. closest is always on it.
    NxReal ProjectOnEdge(u32 edge, const NxVec3& point, NxVec3& closest) const;
    // the first solid triangle at an edge or a corner, or NO_TRIANGLE.
    u32 GetSolidTriangleAtEdge(u32 edge) const;
    u32 GetSolidTriangleAtVertex(u32 vertex) const;

private:
    // the cell under a point and where the point is in it.
    struct Cell
    {
        u32 Index;
        NxReal Row, Column;     // 0 to 1

        bool IsInSecondTriangle(bool cutFromFirstCorner) const { return cutFromFirstCorner ? Column > Row : Row + Column > 1.0f; }
    };
    // the last point of a ray and its height above the surface there, then the hit.
    struct RayWalk
    {
        NxReal Above;
        NxVec3 Point;
        NxVec3 Hit;
        u32 Triangle;
    };
    // true when the ray passed through a solid triangle since the last point.
    bool CrossSurface(RayWalk& walk, const NxVec3& point, NxReal surface) const;
    bool WalkOverGrid(RayWalk& walk, const NxVec3& end) const;
    // a point outside is moved onto the field, holes count as surface.
    NxReal GetSurfaceHeight(NxReal x, NxReal z) const;
    // in samples, moved onto the field.
    Cell GetCell(NxReal row, NxReal column) const;
    // the cells that a part of the field touches, the last ones are not in it.
    struct CellRange
    {
        u32 FirstRow, LastRow, FirstColumn, LastColumn;
    };
    CellRange GetCellRange(NxReal minRow, NxReal maxRow, NxReal minColumn, NxReal maxColumn) const;
    CellRange GetCellRange(const NxVec3& center, NxReal radius) const;
    NxVec3 GetShapeVertex(u32 vertex) const;
    NxVec3 GetShapeNormal(u32 triangle) const;
    NxVec3 GetVertexNormal(u32 vertex) const;
    NxVec3 InterpolateNormal(NxReal x, NxReal z) const;
    // one side is solid, the other is a hole or outside.
    bool IsBoundaryEdge(u32 edge) const;
};
