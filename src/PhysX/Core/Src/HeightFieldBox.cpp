// a box against a height field. everything is in the frame of the shape.
#include "HeightFieldShapeSim.h"

#include <cmath>

// 829c84b0
bool HeightFieldShapeSim::IsCollisionEdge(u32 edge) const
{
    u32 triangles[2];
    const u32 count = Field->GetEdgeTriangles(edge, triangles);
    if (count < 2 && Field->Flags & SimHeightField::NO_BOUNDARY_EDGES)
        return false;
    u32 solid = 0;
    for (u32 i = 0; i < count; ++i)
        solid += Field->GetTriangleMaterial(triangles[i]) != HoleMaterial;
    return solid == 2 ? Field->IsConvexEdge(edge) : solid == 1;
}

// 829c8b20: a corner of the solid part always counts, a saddle never.
bool HeightFieldShapeSim::IsCollisionVertex(u32 vertex) const
{
    const u32 row = vertex / Field->Columns, column = vertex % Field->Columns;
    const bool insideRows = row > 0 && row < Field->Rows - 1, insideColumns = column > 0 && column < Field->Columns - 1;
    if (Field->Flags & SimHeightField::NO_BOUNDARY_EDGES)
    {
        // the console divides by the rows here, so on a field that is not square the wrong vertices are left out.
        const u32 wrongRow = vertex / Field->Rows, wrongColumn = vertex % Field->Rows;
        if (wrongRow < 1 || wrongColumn < 1 || wrongRow > Field->Rows - 2 || wrongColumn > Field->Columns - 2)
            return false;
    }

    u32 edges[8];
    const u32 count = Field->GetVertexEdges(vertex, edges);
    bool anySolid = false;
    for (u32 i = 0; i < count; ++i)
    {
        if (IsBoundaryEdge(edges[i]))
            return true;
        anySolid |= GetSolidTriangleAtEdge(edges[i]) != NO_TRIANGLE;
    }
    if (!anySolid)
        return false;
    if (!insideRows && !insideColumns)
        return true;

    const auto bendAlong = [&](u32 step) {
        return Field->GetSampleHeight(vertex) * 2.0f - Field->GetSampleHeight(vertex - step) - Field->GetSampleHeight(vertex + step);
    };
    const NxReal alongRow = insideRows ? bendAlong(Field->Columns) : 0.0f, alongColumn = insideColumns ? bendAlong(1) : 0.0f;
    if ((alongRow > 0.0f && alongColumn < 0.0f) || (alongRow < 0.0f && alongColumn > 0.0f))
        return false;
    const NxReal bend = alongColumn + alongRow;
    return Field->VerticalExtent > 0.0f ? bend < -Field->ConvexEdgeThreshold : bend > Field->ConvexEdgeThreshold;
}

// walks over the grid and stops at every row, column and diagonal that the segment crosses.
bool HeightFieldShapeSim::PassesBehindEdge(const NxVec3& from, const NxVec3& to) const
{
    constexpr NxReal EPSILON = 1.19e-07f, HALF_SQRT_2 = 0.707106769f;
    const auto invert = [](NxReal speed) { return std::fabs(speed) <= EPSILON ? NX_MAX_REAL : 1.0f / std::fabs(speed); };

    const NxReal startRow = InverseRowScale * from.x, startColumn = InverseColumnScale * from.z;
    const NxReal rowSpeed = InverseRowScale * to.x - startRow, columnSpeed = InverseColumnScale * to.z - startColumn;
    const NxReal climb = to.y - from.y;
    int row = int(std::floor(startRow)), column = int(std::floor(startColumn));
    NxReal inRow = startRow - NxReal(row), inColumn = startColumn - NxReal(column);

    // the distances to the next line of each kind, always positive.
    const NxReal sum = columnSpeed + rowSpeed, difference = columnSpeed - rowSpeed;
    const NxReal sumSpeed = std::fabs(sum * HALF_SQRT_2), differenceSpeed = std::fabs(difference * HALF_SQRT_2);
    NxReal toUncut = std::fabs(sum) <= EPSILON ? NX_MAX_REAL : (1.0f - inRow - inColumn) * sumSpeed / sum;
    NxReal toCut = std::fabs(difference) <= EPSILON ? NX_MAX_REAL : (inRow - inColumn) * differenceSpeed / difference;
    if (toUncut < 0.0f)
        toUncut += HALF_SQRT_2;
    if (toCut < 0.0f)
        toCut += HALF_SQRT_2;
    NxReal toRow = rowSpeed > 0.0f ? 1.0f - inRow : inRow, toColumn = columnSpeed > 0.0f ? 1.0f - inColumn : inColumn;
    const NxReal rowTime = invert(rowSpeed), columnTime = invert(columnSpeed), uncutTime = invert(sum * HALF_SQRT_2),
                 cutTime = invert(difference * HALF_SQRT_2);

    NxReal time = 0.0f, height = from.y;
    const int rows = int(Field->Rows), columns = int(Field->Columns);
    // the line goes from one vertex to another, place is where the segment crosses it.
    const auto isBehind = [&](u32 edge, u32 start, u32 end, NxReal place) {
        const NxReal first = Field->GetSampleHeight(start);
        const NxReal above = height - ((Field->GetSampleHeight(end) - first) * place + first) * HeightScale;
        return (Field->VerticalExtent > 0.0f ? above > 0.0f : above < 0.0f) && GetSolidTriangleAtEdge(edge) != NO_TRIANGLE && IsCollisionEdge(edge);
    };
    const auto placeInRow = [&] { return rowSpeed > 0.0f ? 1.0f - toRow : toRow; };
    const auto placeInColumn = [&] { return columnSpeed > 0.0f ? 1.0f - toColumn : toColumn; };
    do
    {
        const NxReal atRow = toRow * rowTime, atColumn = toColumn * columnTime, atUncut = toUncut * uncutTime, atCut = toCut * cutTime;
        const bool isRow = !(atRow > atColumn) && !(atRow > atUncut) && !(atRow > atCut);
        const bool isColumn = !isRow && !(atColumn > atRow) && !(atColumn > atUncut) && !(atColumn > atCut);
        const bool isUncut = !isRow && !isColumn && !(atUncut > atCut);
        const NxReal step = isRow ? atRow : isColumn ? atColumn : isUncut ? atUncut : atCut;
        time += step;
        if (time > 1.0f)
            return false;
        toRow = isRow ? 0.0f : toRow - std::fabs(rowSpeed) * step;
        toColumn = isColumn ? 0.0f : toColumn - std::fabs(columnSpeed) * step;
        toUncut = isUncut ? 0.0f : toUncut - sumSpeed * step;
        toCut = !isRow && !isColumn && !isUncut ? 0.0f : toCut - differenceSpeed * step;
        height += step * climb;

        if (isRow && rowSpeed > 0.0f)
            ++row;
        if (isColumn && columnSpeed > 0.0f)
            ++column;
        const u32 vertex = u32(row * columns + column), nextRow = vertex + u32(columns);
        if (row >= 0 && column >= 0 && row <= rows - (isRow ? 1 : 2) && column <= columns - (isColumn ? 1 : 2))
        {
            const bool cut = Field->GetSample(vertex).IsCutFromFirstCorner();
            bool hit = false;
            if (isRow)
                hit = isBehind(vertex * 3, vertex, vertex + 1, placeInColumn());
            else if (isColumn)
                hit = isBehind(vertex * 3 + 2, vertex, nextRow, placeInRow());
            else if (isUncut)
                hit = !cut && isBehind(vertex * 3 + 1, vertex + 1, nextRow, placeInRow());
            else
                hit = cut && isBehind(vertex * 3 + 1, vertex, nextRow + 1, placeInRow());
            if (hit)
                return true;
        }
        if (isRow && !(rowSpeed > 0.0f))
            --row;
        if (isColumn && !(columnSpeed > 0.0f))
            --column;

        if (!(toRow > 0.0f))
            toRow = 1.0f;
        if (!(toColumn > 0.0f))
            toColumn = 1.0f;
        if (!(toUncut > 0.0f))
            toUncut = HALF_SQRT_2;
        if (!(toCut > 0.0f))
            toCut = HALF_SQRT_2;
    } while (time - 1.0f < EPSILON);
    return false;
}

// 82a10f30: the corners of the box, then its edges, then the vertices of the field in the box.
bool HeightFieldShapeSim::TouchesShapeBox(const NxBox& box) const
{
    NxVec3 corners[8];
    NxVec3 low{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, high{-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL};
    for (int i = 0; i < 8; ++i)
    {
        corners[i] = box.center + box.rot.Multiply({i & 4 ? box.extents.x : -box.extents.x, i & 2 ? box.extents.y : -box.extents.y,
                                                    i & 1 ? box.extents.z : -box.extents.z});
        low = {std::min(low.x, corners[i].x), std::min(low.y, corners[i].y), std::min(low.z, corners[i].z)};
        high = {std::max(high.x, corners[i].x), std::max(high.y, corners[i].y), std::max(high.z, corners[i].z)};
    }
    if (Field->VerticalExtent > 0.0f ? low.y > Field->VerticalExtent : high.y < Field->VerticalExtent)
        return false;
    for (const NxVec3& corner : corners)
        if (IsBehindSurface(corner) && GetTriangleAtShapePoint(corner.x, corner.z) != NO_TRIANGLE)
            return true;

    static const u8 BOX_EDGES[12][2] = {{0, 1}, {1, 3}, {3, 2}, {2, 0}, {4, 5}, {5, 7}, {7, 6}, {6, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (const auto& edge : BOX_EDGES)
        if (PassesBehindEdge(corners[edge[0]], corners[edge[1]]))
            return true;

    // the range is wrong for a negative scale on the console too.
    const NxReal toRows = 1.0f / RowScale, toColumns = 1.0f / ColumnScale;
    const CellRange range = GetCellRange(toRows * low.x, toRows * high.x, toColumns * low.z, toColumns * high.z);
    for (u32 row = range.FirstRow; row <= range.LastRow; ++row)
    {
        for (u32 column = range.FirstColumn; column <= range.LastColumn; ++column)
        {
            const u32 vertex = row * Field->Columns + column;
            if (!IsCollisionVertex(vertex))
                continue;
            const NxVec3 local = box.rot.MultiplyByTranspose(GetShapeVertex(vertex) - box.center);
            if (std::fabs(local.x) < box.extents.x && std::fabs(local.y) < box.extents.y && std::fabs(local.z) < box.extents.z)
                return true;
        }
    }
    return false;
}
