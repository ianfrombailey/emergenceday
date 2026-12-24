// a convex trigger against a height field. everything is in the frame of the height field.
#include "ContactFunctions.h"
#include "ConvexShapeSim.h"
#include "HeightFieldShapeSim.h"

#include <cmath>
#include <vector>

namespace
{
// a point on a face counts as outside.
bool HoldsPoint(const ConvexHullData& hull, const NxVec3& point)
{
    for (u32 i = 0; i < hull.PolygonCount; ++i)
    {
        const PxcPolygon& face = hull.Polygons[i];
        if (face.Normal.x * point.x + face.Normal.y * point.y + face.Normal.z * point.z + face.Distance >= 0.0f)
            return false;
    }
    return true;
}
}

bool HeightFieldShapeSim::TouchesShapeHull(const ConvexHullData& hull, const NxMat34& pose) const
{
    std::vector<NxVec3> corners(hull.VertexCount);
    NxVec3 low{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, high{-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL};
    for (u32 i = 0; i < hull.VertexCount; ++i)
    {
        const NxVec3 corner = pose.Multiply(hull.Vertices[i]);
        corners[i] = corner;
        low = {std::min(low.x, corner.x), std::min(low.y, corner.y), std::min(low.z, corner.z)};
        high = {std::max(high.x, corner.x), std::max(high.y, corner.y), std::max(high.z, corner.z)};
    }
    const bool isSolidAbove = Field->VerticalExtent > 0.0f;
    if (isSolidAbove ? low.y > Field->VerticalExtent : high.y < Field->VerticalExtent)
        return false;

    // the row scale decides the order of the columns too, as on the console.
    const NxReal toRows = 1.0f / RowScale, toColumns = 1.0f / ColumnScale;
    if (!(toRows > 0.0f))
    {
        std::swap(low.x, high.x);
        std::swap(low.z, high.z);
    }
    const CellRange range = GetCellRange(low.x * toRows, high.x * toRows, low.z * toColumns, high.z * toColumns);

    // the sample that reaches farthest out of the solid part.
    NxReal outermost = isSolidAbove ? NX_MAX_REAL : -NX_MAX_REAL;
    for (u32 row = range.FirstRow; row <= range.LastRow; ++row)
    {
        for (u32 column = range.FirstColumn; column <= range.LastColumn; ++column)
        {
            const NxReal height = Field->GetSampleHeight(row * Field->Columns + column);
            outermost = isSolidAbove ? std::min(outermost, height) : std::max(outermost, height);
        }
    }
    outermost *= HeightScale;
    if (isSolidAbove ? high.y < outermost : low.y > outermost)
        return false;

    for (const NxVec3& corner : corners)
    {
        const bool canTouch = isSolidAbove ? corner.y > outermost : corner.y < outermost;
        if (canTouch && IsBehindSurface(corner) && GetTriangleAtShapePoint(corner.x, corner.z) != NO_TRIANGLE)
            return true;
    }

    for (u32 i = 0; i < hull.EdgeCount; ++i)
    {
        const NxVec3 &from = corners[hull.EdgeVertices[i][0]], &to = corners[hull.EdgeVertices[i][1]];
        const bool isClear = isSolidAbove ? from.y < outermost && to.y < outermost : from.y > outermost && to.y > outermost;
        if (!isClear && PassesBehindEdge(from, to))
            return true;
    }

    for (u32 row = range.FirstRow; row <= range.LastRow; ++row)
    {
        for (u32 column = range.FirstColumn; column <= range.LastColumn; ++column)
        {
            const u32 vertex = row * Field->Columns + column;
            if (IsCollisionVertex(vertex) && HoldsPoint(hull, pose.MultiplyByInverse(GetShapeVertex(vertex))))
                return true;
        }
    }
    return false;
}

// 82a07c60
bool ConvexOverlapsHeightField(ShapeSim& convex, ShapeSim& heightField, OverlapCache&, ContactContext&)
{
    NxMat34 toField, hullToField;
    const NxMat34& fieldPose = heightField.GetWorldPose();
    toField.M = fieldPose.M.Transposed();
    toField.t = toField.M.Multiply(fieldPose.t * -1.0f);
    const NxMat34& hullPose = convex.GetWorldPose();
    hullToField.M = toField.M * hullPose.M;
    hullToField.t = toField.Multiply(hullPose.t);
    return static_cast<HeightFieldShapeSim&>(heightField).TouchesShapeHull(*static_cast<ConvexShapeSim&>(convex).Mesh->Hull, hullToField);
}
