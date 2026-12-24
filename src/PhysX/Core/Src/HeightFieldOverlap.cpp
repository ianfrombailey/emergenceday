// which triangles of a height field touch a volume.
#include "ContactCore.h"
#include "HeightFieldShapeSim.h"
#include "Scene.h"
#include "ShapeQueries.h"

#include <cmath>

HeightFieldShapeSim::CellRange HeightFieldShapeSim::GetCellRange(NxReal minRow, NxReal maxRow, NxReal minColumn, NxReal maxColumn) const
{
    const auto clamp = [](NxReal value, u32 last) {
        if (!(value > 0.0f))
            return 0u;
        return value >= NxReal(last) ? last : u32(value);
    };
    return {clamp(std::floor(minRow), Field->Rows - 2), clamp(std::ceil(maxRow), Field->Rows - 1),
            clamp(std::floor(minColumn), Field->Columns - 2), clamp(std::ceil(maxColumn), Field->Columns - 1)};
}

HeightFieldShapeSim::CellRange HeightFieldShapeSim::GetCellRange(const NxVec3& center, NxReal radius) const
{
    const NxReal row = InverseRowScale * center.x, column = InverseColumnScale * center.z;
    const NxReal rows = radius * std::fabs(InverseRowScale), columns = radius * std::fabs(InverseColumnScale);
    return GetCellRange(row - rows, row + rows, column - columns, column + columns);
}

bool HeightFieldShapeSim::IsBehindSurface(const NxVec3& point) const
{
    if (!IsShapePointOnHeightField(point.x, point.z))
        return false;
    const NxReal above = point.y - GetHeightAtShapePoint(point.x, point.z);
    return Field->VerticalExtent > 0.0f ? above > 0.0f : above < 0.0f;
}

// 829cb798: the solid part under the surface does not count. without the list the answer comes at the first triangle.
bool HeightFieldShapeSim::OverlapAABBTriangles(const NxBounds3& world, u32 flags, NxU32& count, const NxU32*& triangles) const
{
    constexpr u32 WORLD_BOUNDS = 1, FIRST_ONLY = 2;

    NxBounds3 bounds = world;
    if (flags & WORLD_BOUNDS)
    {
        const NxMat34& pose = GetWorldPose();
        const NxVec3 center = pose.MultiplyByInverse((world.max + world.min) * 0.5f);
        const NxVec3 extents = RotatedExtents(pose.M.Transposed(), (world.max - world.min) * 0.5f);
        bounds = {center - extents, center + extents};
    }
    count = 0;
    if (Field->VerticalExtent > 0.0f ? bounds.min.y > Field->VerticalExtent : bounds.max.y < Field->VerticalExtent)
        return false;

    NxReal minRow = InverseRowScale * bounds.min.x, maxRow = InverseRowScale * bounds.max.x;
    NxReal minColumn = InverseColumnScale * bounds.min.z, maxColumn = InverseColumnScale * bounds.max.z;
    if (RowScale < 0.0f)
        std::swap(minRow, maxRow);
    if (ColumnScale < 0.0f)
        std::swap(minColumn, maxColumn);
    if (minRow > NxReal(Field->Rows - 1) || minColumn > NxReal(Field->Columns - 1) || maxRow < 0.0f || maxColumn < 0.0f)
        return false;

    ContactCore& contacts = *OwnerScene->Contacts;
    ContactContext* context = contacts.AcquireContext();
    context->Touched.Reset();
    const NxReal minHeight = InverseHeightScale * bounds.min.y, maxHeight = InverseHeightScale * bounds.max.y;
    const CellRange range = GetCellRange(minRow, maxRow, minColumn, maxColumn);
    bool found = false;
    for (u32 row = range.FirstRow; row < range.LastRow; ++row)
    {
        for (u32 column = range.FirstColumn; column < range.LastColumn; ++column)
        {
            const u32 cell = row * Field->Columns + column, nextRow = cell + Field->Columns;
            const auto heights = std::minmax({Field->GetSampleHeight(cell), Field->GetSampleHeight(cell + 1),
                                              Field->GetSampleHeight(nextRow), Field->GetSampleHeight(nextRow + 1)});
            if (maxHeight < heights.first || minHeight > heights.second)
                continue;
            for (u32 triangle = cell * 2; triangle <= cell * 2 + 1; ++triangle)
            {
                if (Field->GetTriangleMaterial(triangle) == HoleMaterial)
                    continue;
                if (flags & FIRST_ONLY)
                {
                    contacts.ReleaseContext(context);
                    return true;
                }
                context->Touched.Add(triangle);
                found = true;
            }
        }
    }
    count = context->Touched.GetNbEntries();
    triangles = context->Touched.GetEntries();
    contacts.ReleaseContext(context);
    return found;
}

// 82a16f60
bool HeightFieldShapeSim::TouchesShapeSphere(const NxSphere& sphere) const
{
    const NxVec3& center = sphere.center;
    const NxReal extent = Field->VerticalExtent;
    if (extent > 0.0f ? center.y - sphere.radius > extent : center.y + sphere.radius < extent)
        return false;
    if (IsBehindSurface(center))
        return GetTriangleAtShapePoint(center.x, center.z) != NO_TRIANGLE;

    const CellRange range = GetCellRange(center, sphere.radius);
    for (u32 cellRow = range.FirstRow; cellRow < range.LastRow; ++cellRow)
    {
        for (u32 cellColumn = range.FirstColumn; cellColumn < range.LastColumn; ++cellColumn)
        {
            SurfacePoint found[MAX_SURFACE_POINTS];
            const int count = GetClosestPoints(cellRow, cellColumn, center, found, true);
            for (int i = 0; i < count; ++i)
            {
                const NxVec3 away = center - found[i].Point;
                if (away.Dot(away) <= sphere.radius * sphere.radius)
                    return true;
            }
        }
    }
    return false;
}

// 82a0b030: the ends against the triangles, then the axis against every edge between the ends.
bool HeightFieldShapeSim::TouchesShapeCapsule(const NxCapsule& capsule) const
{
    const NxVec3 ends[2] = {capsule.p0, capsule.p1};
    const NxReal extent = Field->VerticalExtent, radius = capsule.radius, radiusSq = radius * radius;
    if (extent > 0.0f ? ends[0].y - radius > extent && ends[1].y - radius > extent : ends[0].y + radius < extent && ends[1].y + radius < extent)
        return false;

    CellRange all{NO_TRIANGLE, 0, NO_TRIANGLE, 0};
    for (const NxVec3& end : ends)
    {
        const CellRange range = GetCellRange(end, radius);
        all = {std::min(all.FirstRow, range.FirstRow), std::max(all.LastRow, range.LastRow),
               std::min(all.FirstColumn, range.FirstColumn), std::max(all.LastColumn, range.LastColumn)};
        if (IsBehindSurface(end))
        {
            if (GetTriangleAtShapePoint(end.x, end.z) != NO_TRIANGLE)
                return true;
            continue;
        }
        for (u32 row = range.FirstRow; row < range.LastRow; ++row)
        {
            for (u32 column = range.FirstColumn; column < range.LastColumn; ++column)
            {
                SurfacePoint found[MAX_SURFACE_POINTS];
                const int count = GetClosestPoints(row, column, end, found, false);
                for (int i = 0; i < count; ++i)
                {
                    const NxVec3 away = end - found[i].Point;
                    const bool inFront = extent > 0.0f ? away.y < 0.0f : away.y > 0.0f;
                    if (inFront && away.Dot(away) <= radiusSq)
                        return true;
                }
            }
        }
    }

    const NxSegment axis{capsule.p0, capsule.p1};
    for (u32 row = all.FirstRow; row <= all.LastRow; ++row)
    {
        for (u32 column = all.FirstColumn; column <= all.LastColumn; ++column)
        {
            // only the edges that stay in the range.
            const u32 first = (row * Field->Columns + column) * 3;
            const u32 begin = column == all.LastColumn ? 2 : 0, end = row == all.LastRow ? 1 : 3;
            for (u32 kind = begin; kind < end; ++kind)
            {
                if (GetSolidTriangleAtEdge(first + kind) == NO_TRIANGLE)
                    continue;
                NxVec3 start, along;
                GetEdge(first + kind, start, along);
                NxReal s, t;
                if (NxSegmentSegmentDistanceSquared(axis, {start, start + along}, &s, &t) < radiusSq)
                    return true;
            }
        }
    }
    return false;
}

// 829cc0a0
bool HeightFieldShapeSim::CheckOverlapSphere(const NxSphere& sphere) const
{
    return TouchesShapeSphere({GetWorldPose().MultiplyByInverse(sphere.center), sphere.radius});
}

// 829cc3c0
bool HeightFieldShapeSim::CheckOverlapOBB(const NxBox& box) const
{
    const NxMat34& pose = GetWorldPose();
    return TouchesShapeBox({pose.MultiplyByInverse(box.center), box.extents, pose.M.Transposed() * box.rot});
}

// 829cc780
bool HeightFieldShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const
{
    const NxMat34& pose = GetWorldPose();
    return TouchesShapeBox({pose.MultiplyByInverse((bounds.max + bounds.min) * 0.5f), (bounds.max - bounds.min) * 0.5f, pose.M.Transposed()});
}

// 829ccb48
bool HeightFieldShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const
{
    const NxMat34& pose = GetWorldPose();
    NxCapsule local;
    local.p0 = pose.MultiplyByInverse(capsule.p0);
    local.p1 = pose.MultiplyByInverse(capsule.p1);
    local.radius = capsule.radius;
    return TouchesShapeCapsule(local);
}
