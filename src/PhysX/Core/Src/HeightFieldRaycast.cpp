// a ray against the height field: it walks over the grid and looks at the surface under each line of a triangle that it crosses.
#include "HeightFieldShapeSim.h"
#include "MeshRay.h"
#include "PxcDistance.h"
#include "RaycastHit.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr NxReal SMALL = 1.19e-07f;
constexpr NxReal DIAGONAL_STEP = 0.707106769f;      // between two parallel diagonals

// the lines of one direction: how far the next one is, and what the whole ray moves across them.
struct GridLines
{
    NxReal Distance;
    NxReal Travel;
    NxReal InverseTravel;
    NxReal Spacing;

    GridLines(NxReal distance, NxReal travel, NxReal spacing)
        : Distance(distance), Travel(std::fabs(travel)), InverseTravel(Travel <= SMALL ? NX_MAX_REAL : 1.0f / Travel), Spacing(spacing)
    {
    }

    NxReal GetTime() const { return Distance * InverseTravel; }
    void Advance(NxReal time) { Distance -= time * Travel; }
    void SkipPassed()
    {
        if (!(Distance > 0.0f))
            Distance = Spacing;
    }
};

// offset is the signed distance to the diagonal along the sum or the difference of the two directions.
GridLines MakeDiagonals(NxReal offset, NxReal travel)
{
    const NxReal length = travel * DIAGONAL_STEP;
    NxReal distance = std::fabs(travel) <= SMALL ? NX_MAX_REAL : offset * std::fabs(length) / travel;
    if (!(distance >= 0.0f))
        distance += DIAGONAL_STEP;
    return {distance, length, DIAGONAL_STEP};
}
}

// 829ca888
bool HeightFieldShapeSim::CrossSurface(RayWalk& walk, const NxVec3& point, NxReal surface) const
{
    const NxReal above = point.y - surface;
    if (walk.Above <= 0.0f ? !(above <= 0.0f) : !(above > 0.0f))
    {
        const NxVec3 hit = (walk.Point - point) * (above / (above - walk.Above)) + point;
        const u32 triangle = GetTriangleAtShapePoint(hit.x, hit.z);
        if (triangle != NO_TRIANGLE)
        {
            walk.Hit = hit;
            walk.Triangle = triangle;
            return true;
        }
    }
    walk.Above = above;
    walk.Point = point;
    return false;
}

bool HeightFieldShapeSim::WalkOverGrid(RayWalk& walk, const NxVec3& end) const
{
    const NxVec3 start = walk.Point;
    const NxReal startRow = InverseRowScale * start.x, startColumn = InverseColumnScale * start.z;
    const NxReal alongRows = InverseRowScale * end.x - startRow, alongColumns = InverseColumnScale * end.z - startColumn;
    const NxReal rise = end.y - start.y;
    int row = int(std::floor(startRow)), column = int(std::floor(startColumn));
    const NxReal inRow = startRow - NxReal(row), inColumn = startColumn - NxReal(column);
    const bool up = alongRows > 0.0f, right = alongColumns > 0.0f;
    const int lastRow = int(Field->Rows) - 1, lastColumn = int(Field->Columns) - 1;

    GridLines rows(up ? 1.0f - inRow : inRow, alongRows, 1.0f), columns(right ? 1.0f - inColumn : inColumn, alongColumns, 1.0f);
    // the second kind runs from the first corner of a cell to the far one.
    GridLines diagonals = MakeDiagonals(1.0f - inRow - inColumn, alongColumns + alongRows);
    GridLines cutDiagonals = MakeDiagonals(inRow - inColumn, alongColumns - alongRows);

    NxReal time = 0.0f, height = start.y;
    // the surface between two samples, at the part of the way from the first to the second.
    auto cross = [&](u32 from, u32 to, NxReal part, NxReal atRow, NxReal atColumn) {
        const NxReal first = Field->GetSampleHeight(from);
        const NxReal surface = ((Field->GetSampleHeight(to) - first) * part + first) * HeightScale;
        return CrossSurface(walk, {(NxReal(row) + atRow) * RowScale, height, (NxReal(column) + atColumn) * ColumnScale}, surface);
    };
    do
    {
        const NxReal toRow = rows.GetTime(), toColumn = columns.GetTime(), toDiagonal = diagonals.GetTime(), toCut = cutDiagonals.GetTime();
        const NxReal step = std::min({toRow, toColumn, toDiagonal, toCut});
        time += step;
        if (time > 1.0f)
            return false;
        height += step * rise;
        rows.Advance(step);
        columns.Advance(step);
        diagonals.Advance(step);
        cutDiagonals.Advance(step);
        GridLines& crossed = toRow == step ? rows : toColumn == step ? columns : toDiagonal == step ? diagonals : cutDiagonals;
        crossed.Distance = 0.0f;

        const NxReal atRow = up ? 1.0f - rows.Distance : rows.Distance, atColumn = right ? 1.0f - columns.Distance : columns.Distance;
        if (&crossed == &rows && up)
            ++row;
        if (&crossed == &columns && right)
            ++column;
        const u32 cell = row * Field->Columns + column, nextRow = cell + Field->Columns;
        const bool inside = row >= 0 && column >= 0;
        bool hit = false;
        if (&crossed == &rows)
        {
            hit = inside && row <= lastRow && column < lastColumn && cross(cell, cell + 1, atColumn, 0.0f, atColumn);
            row -= !up;
        }
        else if (&crossed == &columns)
        {
            hit = inside && row < lastRow && column <= lastColumn && cross(cell, nextRow, atRow, atRow, 0.0f);
            column -= !right;
        }
        else if (inside && row < lastRow && column < lastColumn)
        {
            const bool cut = Field->GetSample(cell).IsCutFromFirstCorner();
            if (cut == (&crossed == &cutDiagonals))
                hit = cut ? cross(cell, nextRow + 1, atRow, atRow, atColumn) : cross(cell + 1, nextRow, atRow, atRow, atColumn);
        }
        if (hit)
            return true;
        rows.SkipPassed();
        columns.SkipPassed();
        diagonals.SkipPassed();
        cutDiagonals.SkipPassed();
    } while (time - 1.0f < SMALL);
    return false;
}

// 829d3f48
bool HeightFieldShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool) const
{
    hit.flags = 0;
    const NxMat34& pose = GetWorldPose();
    const NxVec3 origin = pose.MultiplyByInverse(ray.orig), direction = pose.M.MultiplyByTranspose(ray.dir);

    // all heights that a sample can have.
    const NxReal rows = NxReal(Field->Rows - 1) * RowScale, columns = NxReal(Field->Columns - 1) * ColumnScale;
    PxcVec3 min{RowScale > 0.0f ? 0.0f : rows, HeightScale * -32768.0f, ColumnScale > 0.0f ? 0.0f : columns};
    PxcVec3 max{RowScale > 0.0f ? rows : 0.0f, HeightScale * 32767.0f, ColumnScale > 0.0f ? columns : 0.0f};
    if (Field->VerticalExtent > 0.0f)
        max.y = std::max(max.y, Field->VerticalExtent);
    else
        min.y = std::min(min.y, Field->VerticalExtent);
    float enter, leave;
    if (PxcRayBounds(min, max, {origin.x, origin.y, origin.z}, {direction.x, direction.y, direction.z}, enter, leave) == -1)
        return false;
    enter = std::max(enter, 0.0f);
    leave = std::min(leave, maxDistance);
    if (enter >= leave)
        return false;

    RayWalk walk;
    walk.Point = direction * enter + origin;
    walk.Above = walk.Point.y - GetSurfaceHeight(walk.Point.x, walk.Point.z);
    const NxVec3 end = direction * leave + origin;
    if (!WalkOverGrid(walk, end) && !CrossSurface(walk, end, GetSurfaceHeight(end.x, end.z)))
        return false;

    if (hintFlags & NX_RAYCAST_DISTANCE)
    {
        hit.distance = (walk.Hit - origin).Dot(direction);
        hit.flags |= NX_RAYCAST_DISTANCE;
    }
    hit.worldImpact = pose.Multiply(walk.Hit);
    hit.flags |= NX_RAYCAST_IMPACT;
    if (hintFlags & (NX_RAYCAST_FACE_NORMAL | NX_RAYCAST_NORMAL))
    {
        const bool flat = hintFlags & NX_RAYCAST_FACE_NORMAL;
        hit.worldNormal = pose.M.Multiply(flat ? GetNormalAtShapePoint(walk.Hit.x, walk.Hit.z) : InterpolateNormal(walk.Hit.x, walk.Hit.z));
        NormalizeUnlessZero(hit.worldNormal);
        hit.flags |= flat ? NX_RAYCAST_FACE_NORMAL : NX_RAYCAST_NORMAL;
    }
    // the face has no flag in the result, on the console too.
    if (hintFlags & NX_RAYCAST_FACE_INDEX)
        hit.faceID = hit.internalFaceID = walk.Triangle;
    if (hintFlags & NX_RAYCAST_MATERIAL)
    {
        hit.materialIndex = MaterialHighBits | Field->GetTriangleMaterial(walk.Triangle);
        hit.flags |= NX_RAYCAST_MATERIAL;
    }
    if (hintFlags & NX_RAYCAST_SHAPE)
    {
        hit.shape = ApiShape;
        hit.flags |= NX_RAYCAST_SHAPE;
    }
    return true;
}
