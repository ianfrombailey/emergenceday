// the points of a height field that are closest to a point. everything is in the frame of the shape.
#include "HeightFieldShapeSim.h"

// 829ca020
bool HeightFieldShapeSim::ProjectOnTriangle(u32 triangle, const NxVec3& point, NxVec3& foot) const
{
    u32 vertices[3];
    Field->GetTriangleVertices(triangle, vertices);
    const NxVec3 corner = GetShapeVertex(vertices[0]), slope = Field->GetTriangleNormal(triangle);
    const NxVec3 normal{InverseRowScale * (slope.x * HeightScale), 1.0f, InverseColumnScale * (slope.z * HeightScale)};
    const NxVec3 local = point - corner;
    const NxVec3 onPlane = local - normal * (local.Dot(normal) / normal.Dot(normal));

    // the other two corners are one step away along the row and along the column.
    const bool second = triangle & 1, cut = Field->GetSample(triangle >> 1).IsCutFromFirstCorner();
    const NxReal row = onPlane.x * (second != cut ? -InverseRowScale : InverseRowScale);
    const NxReal column = onPlane.z * (second ? -InverseColumnScale : InverseColumnScale);
    if (!(column > 0.0f) || !(row > 0.0f) || row + column >= 1.0f)
        return false;
    foot = corner + onPlane;
    return true;
}

// 829c98f8
void HeightFieldShapeSim::GetEdge(u32 edge, NxVec3& start, NxVec3& along) const
{
    u32 startVertex, endVertex;
    Field->GetEdgeVertices(edge, startVertex, endVertex);
    start = GetShapeVertex(startVertex);
    const u32 kind = edge % 3;
    const bool againstColumn = kind == 1 && startVertex != edge / 3;
    along = {kind == 0 ? 0.0f : RowScale, GetShapeVertex(endVertex).y - start.y, kind == 2 ? 0.0f : againstColumn ? -ColumnScale : ColumnScale};
}

// 829c9c70
NxReal HeightFieldShapeSim::ProjectOnEdge(u32 edge, const NxVec3& point, NxVec3& closest) const
{
    NxVec3 start, along;
    GetEdge(edge, start, along);
    const NxReal place = (point - start).Dot(along) / along.Dot(along);
    closest = place < 0.0f ? start : place > 1.0f ? start + along : start + along * place;
    return place;
}

// 829c9450
u32 HeightFieldShapeSim::GetSolidTriangleAtEdge(u32 edge) const
{
    u32 triangles[2];
    const u32 count = Field->GetEdgeTriangles(edge, triangles);
    for (u32 i = 0; i < count; ++i)
        if (Field->GetTriangleMaterial(triangles[i]) != HoleMaterial)
            return triangles[i];
    return NO_TRIANGLE;
}

// 829c96c0: every second edge is enough, the triangle between two edges belongs to both.
u32 HeightFieldShapeSim::GetSolidTriangleAtVertex(u32 vertex) const
{
    u32 edges[8];
    const u32 count = Field->GetVertexEdges(vertex, edges);
    for (u32 i = 0; i < count; i += 2)
    {
        const u32 triangle = GetSolidTriangleAtEdge(edges[i]);
        if (triangle != NO_TRIANGLE)
            return triangle;
    }
    return NO_TRIANGLE;
}

// 829cfdd0
int HeightFieldShapeSim::GetClosestPoints(u32 row, u32 column, const NxVec3& point, SurfacePoint (&found)[MAX_SURFACE_POINTS], bool withEdges) const
{
    const u32 vertex = row * Field->Columns + column, nextRow = vertex + Field->Columns, edge = vertex * 3;
    const bool lastColumn = withEdges && column == Field->Columns - 2, lastRow = withEdges && row == Field->Rows - 2;
    int count = 0;
    const auto add = [&](const NxVec3& place, u32 triangle) {
        if (triangle != NO_TRIANGLE)
            found[count++] = {place, triangle};
    };
    const auto isInside = [&](u32 triangle, NxVec3& foot) {
        return Field->GetTriangleMaterial(triangle) != HoleMaterial && ProjectOnTriangle(triangle, point, foot);
    };

    NxVec3 place;
    const bool inFirst = isInside(vertex * 2, place);
    if (inFirst)
        add(place, vertex * 2);
    const bool inSecond = isInside(vertex * 2 + 1, place);
    if (inSecond)
        add(place, vertex * 2 + 1);

    bool wantsFirstCorner = withEdges && !inFirst;
    if (withEdges)
    {
        const NxReal along = ProjectOnEdge(edge, point, place);
        if (along <= 0.0f)
        {
            if (wantsFirstCorner)
                add(place, GetSolidTriangleAtVertex(vertex));
            wantsFirstCorner = false;
        }
        else if (along < 1.0f)
            add(place, GetSolidTriangleAtEdge(edge));
        else if (lastColumn && !inSecond)
            add(place, GetSolidTriangleAtVertex(vertex + 1));
    }
    if (withEdges && !inFirst)
    {
        const NxReal along = ProjectOnEdge(edge + 2, point, place);
        if (along <= 0.0f)
        {
            if (wantsFirstCorner)
                add(place, GetSolidTriangleAtVertex(vertex));
        }
        else if (along < 1.0f)
            add(place, GetSolidTriangleAtEdge(edge + 2));
        else if (lastRow)
            add(place, GetSolidTriangleAtVertex(nextRow));
    }

    // the far sides belong to the next cells, when there are any.
    const auto addInsideOfEdge = [&](u32 other) {
        const NxReal along = ProjectOnEdge(other, point, place);
        if (along > 0.0f && along < 1.0f)
            add(place, GetSolidTriangleAtEdge(other));
    };
    if (lastRow)
        addInsideOfEdge(nextRow * 3);
    if (lastColumn && !inSecond)
        addInsideOfEdge((vertex + 1) * 3 + 2);
    if (lastRow && lastColumn && !inSecond)
        add(GetShapeVertex(nextRow + 1), GetSolidTriangleAtVertex(nextRow + 1));
    if (withEdges && !inFirst && !inSecond)
        addInsideOfEdge(edge + 1);
    return count;
}
