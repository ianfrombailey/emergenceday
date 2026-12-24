// the triangles and edges of a height field.
#include "HeightFieldShapeSim.h"

#include <cmath>

void SimHeightField::GetTriangleVertices(u32 triangle, u32 (&vertices)[3]) const
{
    const u32 first = triangle >> 1, nextRow = first + Columns;
    const bool second = triangle & 1;
    if (GetSample(first).IsCutFromFirstCorner())
    {
        vertices[0] = second ? first + 1 : nextRow;
        vertices[1] = second ? nextRow + 1 : first;
        vertices[2] = second ? first : nextRow + 1;
    }
    else
    {
        vertices[0] = second ? nextRow + 1 : first;
        vertices[1] = second ? nextRow : first + 1;
        vertices[2] = second ? first + 1 : nextRow;
    }
}

void SimHeightField::GetTriangleEdges(u32 triangle, u32 (&edges)[3]) const
{
    const u32 cell = triangle >> 1;
    const u32 near[2] = {cell * 3, cell * 3 + 2};                               // along the column, along the row
    const u32 far[2] = {(cell + Columns) * 3, (cell + 1) * 3 + 2};
    const bool second = triangle & 1;
    edges[1] = cell * 3 + 1;
    if (GetSample(cell).IsCutFromFirstCorner())
    {
        edges[0] = second ? far[1] : near[1];
        edges[2] = second ? near[0] : far[0];
    }
    else
    {
        edges[0] = second ? far[0] : near[0];
        edges[2] = second ? far[1] : near[1];
    }
}

void SimHeightField::GetEdgeVertices(u32 edge, u32& start, u32& end) const
{
    const u32 vertex = edge / 3, nextRow = vertex + Columns;
    switch (edge % 3)
    {
    case 0: start = vertex; end = vertex + 1; break;
    case 1:
    {
        const bool cut = GetSample(vertex).IsCutFromFirstCorner();
        start = cut ? vertex : vertex + 1;
        end = cut ? nextRow + 1 : nextRow;
        break;
    }
    case 2: start = vertex; end = nextRow; break;
    }
}

u32 SimHeightField::GetEdgeTriangles(u32 edge, u32 (&triangles)[2]) const
{
    const u32 vertex = edge / 3, row = vertex / Columns, column = vertex % Columns;
    u32 count = 0;
    switch (edge % 3)
    {
    case 0:
        if (column >= Columns - 1)
            break;
        if (row > 0)
            triangles[count++] = (vertex - Columns) * 2 + !GetSample(vertex - Columns).IsCutFromFirstCorner();
        if (row < Rows - 1)
            triangles[count++] = vertex * 2 + GetSample(vertex).IsCutFromFirstCorner();
        break;
    case 1:
        if (!IsCell(vertex))
            break;
        triangles[count++] = vertex * 2;
        triangles[count++] = vertex * 2 + 1;
        break;
    case 2:
        if (row >= Rows - 1)
            break;
        if (column > 0)
            triangles[count++] = (vertex - 1) * 2 + 1;
        if (column < Columns - 1)
            triangles[count++] = vertex * 2;
        break;
    }
    return count;
}

u32 SimHeightField::GetVertexEdges(u32 vertex, u32 (&edges)[8]) const
{
    const u32 row = vertex / Columns, column = vertex % Columns;
    const auto isCut = [&](u32 cell) { return GetSample(cell).IsCutFromFirstCorner(); };
    u32 count = 0;
    if (row > 0)
        edges[count++] = (vertex - Columns) * 3 + 2;
    if (column < Columns - 1)
    {
        if (row > 0 && !isCut(vertex - Columns))
            edges[count++] = (vertex - Columns) * 3 + 1;
        edges[count++] = vertex * 3;
        if (row < Rows - 1 && isCut(vertex))
            edges[count++] = vertex * 3 + 1;
    }
    if (row < Rows - 1)
        edges[count++] = vertex * 3 + 2;
    if (column > 0)
    {
        if (row < Rows - 1 && !isCut(vertex - 1))
            edges[count++] = (vertex - 1) * 3 + 1;
        edges[count++] = (vertex - 1) * 3;
        if (row > 0 && isCut(vertex - Columns - 1))
            edges[count++] = (vertex - Columns - 1) * 3 + 1;
    }
    return count;
}

bool SimHeightField::IsConvexEdge(u32 edge) const
{
    const u32 vertex = edge / 3, nextRow = vertex + Columns;
    if (!IsCell(vertex))
        return false;
    const bool cut = GetSample(vertex).IsCutFromFirstCorner();
    NxReal bend;                                                                // positive when the edge is a ridge
    if (edge % 3 == 1)
    {
        const NxReal ends = GetSampleHeight(nextRow + 1) + GetSampleHeight(vertex);
        const NxReal others = GetSampleHeight(vertex + 1) + GetSampleHeight(nextRow);
        bend = cut ? ends - others : others - ends;
    }
    else
    {
        const bool alongRow = edge % 3 == 2;
        const u32 across = alongRow ? 1 : Columns, along = alongRow ? Columns : 1;
        if (alongRow ? vertex % Columns == 0 : vertex < Columns)
            return false;
        const u32 before = GetSample(vertex - across).IsCutFromFirstCorner() ? vertex : vertex + along;
        const u32 after = cut ? vertex + along : vertex;
        bend = (GetSampleHeight(before) - GetSampleHeight(before - across)) - (GetSampleHeight(after + across) - GetSampleHeight(after));
    }
    return VerticalExtent > 0.0f ? bend < -ConvexEdgeThreshold : bend > ConvexEdgeThreshold;
}

NxVec3 SimHeightField::GetTriangleNormal(u32 triangle) const
{
    const u32 first = triangle >> 1, nextRow = first + Columns;
    const bool second = triangle & 1, cut = GetSample(first).IsCutFromFirstCorner();
    const u32 alongRow = second ? first + 1 : first, alongColumn = second != cut ? nextRow : first;
    return {-(GetSampleHeight(alongRow + Columns) - GetSampleHeight(alongRow)), 1.0f,
            -(GetSampleHeight(alongColumn + 1) - GetSampleHeight(alongColumn))};
}

NxVec3 HeightFieldShapeSim::GetShapeVertex(u32 vertex) const
{
    return {NxReal(vertex / Field->Columns) * RowScale, HeightScale * Field->GetSampleHeight(vertex), NxReal(vertex % Field->Columns) * ColumnScale};
}

NxVec3 HeightFieldShapeSim::GetShapeNormal(u32 triangle) const
{
    const NxVec3 normal = Field->GetTriangleNormal(triangle);
    return {InverseRowScale * normal.x, InverseHeightScale, InverseColumnScale * normal.z};
}

// 829c8248
bool HeightFieldShapeSim::IsBoundaryEdge(u32 edge) const
{
    u32 triangles[2];
    const u32 count = Field->GetEdgeTriangles(edge, triangles);
    bool solid[2] = {};
    for (u32 i = 0; i < count; ++i)
        solid[i] = Field->GetTriangleMaterial(triangles[i]) != HoleMaterial;
    return solid[0] != solid[1];
}

// 829cceb0: the flags are only made together with the normals of the edges.
bool HeightFieldShapeSim::GetTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation, bool worldRotation) const
{
    if (flags)
        *flags = 0;
    if (!Field->IsCell(index >> 1))
    {
        NxReportError(NXE_INVALID_PARAMETER, NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\HeightFieldShape.cpp"), 0x13c, nullptr,
                      "HeightFieldShape::getTriangle: Invalid triangle index!");
        return false;
    }

    u32 vertices[3];
    Field->GetTriangleVertices(index, vertices);
    for (int i = 0; i < 3; ++i)
    {
        NxVec3 corner = GetShapeVertex(vertices[i]);
        if (worldRotation)
            corner = GetWorldPose().M.Multiply(corner);
        if (worldTranslation)
            corner = corner + GetWorldPose().t;
        world.verts[i] = corner;
    }

    if (edge)
    {
        const auto normalOf = [&](u32 triangle) {
            NxVec3 normal = GetShapeNormal(triangle);
            if (worldRotation)
                normal = GetWorldPose().M.Multiply(normal);
            const NxReal length = Length(normal);
            return length == 0.0f ? normal : normal * (1.0f / length);
        };
        const NxVec3 normal = normalOf(index);
        u32 edges[3];
        Field->GetTriangleEdges(index, edges);
        for (int i = 0; i < 3; ++i)
        {
            if (flags && Field->IsConvexEdge(edges[i]))
                *flags |= 1 << i;
            edge->verts[i] = normal;
            if (IsBoundaryEdge(edges[i]))
            {
                if (flags)
                    *flags |= 0x10 << i;
                continue;
            }
            u32 triangles[2];
            if (Field->GetEdgeTriangles(edges[i], triangles) == 2)
                edge->verts[i] = (normal + normalOf(triangles[triangles[0] == index])) * 0.5f;
        }
    }
    return Field->GetTriangleMaterial(index) != HoleMaterial;
}

// 829cf658: the mean of the unit normals in samples, scaled afterwards. it is not a number when all triangles are holes.
NxVec3 HeightFieldShapeSim::GetVertexNormal(u32 vertex) const
{
    u32 edges[8];
    const u32 edgeCount = Field->GetVertexEdges(vertex, edges);
    NxVec3 sum{0.0f, 0.0f, 0.0f};
    u32 solid = 0;
    for (u32 i = 0; i < edgeCount; ++i)
    {
        u32 triangles[2];
        const u32 count = Field->GetEdgeTriangles(edges[i], triangles);
        for (u32 j = 0; j < count; ++j)
        {
            if (Field->GetTriangleMaterial(triangles[j]) == HoleMaterial)
                continue;
            const NxVec3 normal = Field->GetTriangleNormal(triangles[j]);
            sum = sum + normal * (1.0f / Length(normal));
            ++solid;
        }
    }
    const NxVec3 mean = sum * (1.0f / NxReal(solid));
    return {InverseRowScale * mean.x, InverseHeightScale * mean.y, InverseColumnScale * mean.z};
}

// 829d09c8
NxVec3 HeightFieldShapeSim::InterpolateNormal(NxReal x, NxReal z) const
{
    const Cell cell = GetCell(x / RowScale, z / ColumnScale);
    const u32 nextRow = cell.Index + Field->Columns;
    if (Field->GetSample(cell.Index).IsCutFromFirstCorner())
    {
        const NxVec3 first = GetVertexNormal(cell.Index), last = GetVertexNormal(nextRow + 1);
        if (cell.Column > cell.Row)
        {
            const NxVec3 corner = GetVertexNormal(cell.Index + 1);
            return (corner - first) * cell.Column + first + (last - corner) * cell.Row;
        }
        const NxVec3 corner = GetVertexNormal(nextRow);
        return (corner - first) * cell.Row + first + (last - corner) * cell.Column;
    }
    const NxVec3 inColumn = GetVertexNormal(cell.Index + 1), inRow = GetVertexNormal(nextRow);
    if (cell.Row + cell.Column < 1.0f)
    {
        const NxVec3 first = GetVertexNormal(cell.Index);
        return (inColumn - first) * cell.Column + first + (inRow - first) * cell.Row;
    }
    const NxVec3 last = GetVertexNormal(nextRow + 1);
    return (inRow - last) * (1.0f - cell.Column) + last + (inColumn - last) * (1.0f - cell.Row);
}

// 829d0da0
NxVec3 HeightFieldShapeSim::GetSmoothNormalAtShapePoint(NxReal x, NxReal z) const
{
    return IsShapePointOnHeightField(x, z) ? InterpolateNormal(x, z) : NxVec3{0.0f, 0.0f, 0.0f};
}

// 82993b68
NxReal SimHeightField::GetHeight(NxReal row, NxReal column) const
{
    if (!(row >= 0.0f && column >= 0.0f && row <= NxReal(Rows - 1) && column <= NxReal(Columns - 1)))
        return 0.0f;
    // the last row and column have no cell of their own.
    const auto split = [](NxReal value, u32 last, NxReal& part) {
        const u32 whole = u32(value);
        part = whole > last ? 1.0f : value - NxReal(whole);
        return whole > last ? last : whole;
    };
    NxReal u, v;
    const u32 index = split(row, Rows - 2, u) * Columns + split(column, Columns - 2, v);
    const NxReal h00 = GetSampleHeight(index), h01 = GetSampleHeight(index + 1);
    const NxReal h10 = GetSampleHeight(index + Columns), h11 = GetSampleHeight(index + Columns + 1);
    if (GetSample(index).IsCutFromFirstCorner())
        return u < v ? (h11 - h01) * u + (h01 - h00) * v + h00 : (h11 - h10) * v + (h10 - h00) * u + h00;
    if (u + v < 1.0f)
        return (h10 - h00) * u + (h01 - h00) * v + h00;
    return (h01 - h11) * (1.0f - u) + (h10 - h11) * (1.0f - v) + h11;
}
