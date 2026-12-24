#include "PxcContact.h"
#include "PxcHeightField.h"
#include "PxcMath.h"
#include "PxcPolyhedron.h"

#include <cfloat>

static const float ScaleEpsilon = 1.19e-07f;

static PxcVec3 Negate(const PxcVec3& v)
{
    return {-v.x, -v.y, -v.z};
}

namespace
{
// one edge of a solid on its way over the cells of a field. everything is in the space of the field.
struct EdgeCrossing
{
    const PxcHeightField& Field;
    const PxcMat34& Pose;
    PxcContactBuffer& Contacts;
    PxcVec3 Direction;
    u32 Count = 0;

    void Add(u32 edge, s32 row, s32 column, float u, float y, float v, float surface);
    void CrossRow(s32 row, s32 column, float v, float y);
    void CrossColumn(s32 row, s32 column, float u, float y);
    void CrossDiagonal(s32 row, s32 column, float u, float v, float y, bool first);
    void Walk(const PxcVec3& start, const PxcVec3& end);
};
}

// 82a8b8f0: the solid's edge passes over or under an edge of the field at u and v within the cell.
void EdgeCrossing::Add(u32 edge, s32 row, s32 column, float u, float y, float v, float surface)
{
    const bool above = Field.GetThickness() > 0.0f;
    const float depth = y - surface;
    if (above ? !(depth > 0.0f) : !(depth < 0.0f))
        return;
    if (!Field.IsCollisionEdge(edge))
        return;
    const s32 triangle = Field.GetEdgeTriangle(edge);
    PxcVec3 origin, direction;
    Field.GetEdgeLine(edge, origin, direction);
    PxcVec3 normal = PxcCross(Direction, direction);
    if (normal.y < 0.0f)
        normal = Negate(normal);
    Field.ClampToEdge(normal, edge);
    if (normal.y < 0.0f)
        return;
    const float lengthSq = normal.y * normal.y + (normal.z * normal.z + normal.x * normal.x);
    if (!(lengthSq > 0.0f))
        return;
    normal = PxcScale(normal, 1.0f / std::sqrt(lengthSq));
    float separation = normal.y * depth;
    if (above)
    {
        normal = Negate(normal);
        separation = -separation;
    }
    const PxcVec3 point = {(float(row) + u) * Field.GetRowScale(), surface, (float(column) + v) * Field.GetColumnScale()};
    Contacts.Add(Pose.Transform(point), Pose.Rotate(normal), separation, 0, u32(triangle));
    ++Count;
}

// 82a8bd68
void EdgeCrossing::CrossRow(s32 row, s32 column, float v, float y)
{
    if (row < 0 || column < 0 || row > s32(Field.GetRows()) - 1 || column > s32(Field.GetColumns()) - 2)
        return;
    const u32 sample = Field.GetColumns() * u32(row) + u32(column);
    const float from = Field.GetSampleHeight(sample);
    Add(sample * 3, row, column, 0.0f, y, v, ((Field.GetSampleHeight(sample + 1) - from) * v + from) * Field.GetHeightScale());
}

// 82a8be60
void EdgeCrossing::CrossColumn(s32 row, s32 column, float u, float y)
{
    if (row < 0 || column < 0 || row > s32(Field.GetRows()) - 2 || column > s32(Field.GetColumns()) - 1)
        return;
    const u32 sample = Field.GetColumns() * u32(row) + u32(column);
    const float from = Field.GetSampleHeight(sample);
    Add(sample * 3 + 2, row, column, u, y, 0.0f, ((Field.GetSampleHeight(sample + Field.GetColumns()) - from) * u + from) * Field.GetHeightScale());
}

// 82a8c070 for the first way to cut a cell, 82a8bf58 for the other one
void EdgeCrossing::CrossDiagonal(s32 row, s32 column, float u, float v, float y, bool first)
{
    if (row < 0 || column < 0 || row > s32(Field.GetRows()) - 2 || column > s32(Field.GetColumns()) - 2)
        return;
    const u32 sample = Field.GetColumns() * u32(row) + u32(column);
    if (Field.IsFirstDiagonal(sample) != first)
        return;
    const float from = Field.GetSampleHeight(first ? sample : sample + 1);
    const float to = Field.GetSampleHeight(first ? sample + Field.GetColumns() + 1 : sample + Field.GetColumns());
    Add(sample * 3 + 1, row, column, u, y, v, ((to - from) * u + from) * Field.GetHeightScale());
}

// 82a8c3e0: goes from one line of the grid to the next. there are four kinds of them, the rows, the columns and both diagonals.
void EdgeCrossing::Walk(const PxcVec3& start, const PxcVec3& end)
{
    // the distance between two diagonals.
    const float half = 0.707106769f;
    const float x = start.x * Field.GetInvRowScale(), z = start.z * Field.GetInvColumnScale();
    const float dx = end.x * Field.GetInvRowScale() - x, dz = end.z * Field.GetInvColumnScale() - z, dy = end.y - start.y;
    const float sum = (dz + dx) * half, difference = (dz - dx) * half;
    const float speeds[4] = {std::fabs(dx), std::fabs(dz), std::fabs(sum), std::fabs(difference)};
    s32 row = s32(std::floor(x)), column = s32(std::floor(z));
    const float u = x - float(row), v = z - float(column);
    // what is left to the next line of each kind.
    float left[4] = {u, v, (1.0f - u - v) * half, (u - v) * half};
    if (left[2] < 0.0f)
        left[2] += half;
    if (left[3] < 0.0f)
        left[3] += half;
    if (dx > 0.0f)
        left[0] = 1.0f - left[0];
    if (dz > 0.0f)
        left[1] = 1.0f - left[1];
    if (sum < 0.0f)
        left[2] = half - left[2];
    if (difference < 0.0f)
        left[3] = half - left[3];

    float inverse[4];
    for (u32 i = 0; i < 4; ++i)
        inverse[i] = speeds[i] > ScaleEpsilon ? 1.0f / speeds[i] : FLT_MAX;
    float travelled = 0.0f, y = start.y;
    do
    {
        float time[4];
        u32 next = 3;
        for (u32 i = 0; i < 4; ++i)
            time[i] = inverse[i] >= FLT_MAX ? FLT_MAX : left[i] * inverse[i];
        if (time[0] <= time[1] && time[0] <= time[2] && time[0] <= time[3])
            next = 0;
        else if (time[1] <= time[0] && time[1] <= time[2] && time[1] <= time[3])
            next = 1;
        else if (time[2] <= time[3])
            next = 2;
        const float step = time[next];
        travelled += step;
        if (travelled > 1.0f)
            return;
        for (u32 i = 0; i < 4; ++i)
            left[i] -= step * speeds[i];
        left[next] = next < 2 ? 1.0f : half;
        y += step * dy;
        const float atU = dx > 0.0f ? 1.0f - left[0] : left[0];
        const float atV = dz > 0.0f ? 1.0f - left[1] : left[1];
        switch (next)
        {
        case 0:
            CrossRow(dx > 0.0f ? row + 1 : row, column, atV, y);
            row += dx > 0.0f ? 1 : -1;
            break;
        case 1:
            CrossColumn(row, dz > 0.0f ? column + 1 : column, atU, y);
            column += dz > 0.0f ? 1 : -1;
            break;
        case 2:
            // a line through a corner of the cell belongs to its neighbours.
            if (std::fabs(atV + atU - 1.0f) < 0.5f)
                CrossDiagonal(row, column, atU, atV, y, false);
            break;
        case 3:
            if (std::fabs(atU - atV) < 0.5f)
                CrossDiagonal(row, column, atU, atV, y, true);
            break;
        }
    } while (travelled - 1.0f < ScaleEpsilon);
}

// how a point inside a solid gets out: along direction when one face is the nearest both that way and straight, else along that face's normal.
struct ExitSearch
{
    float Nearest = -FLT_MAX;
    float First = -FLT_MAX;
    s32 NearestFace = -1;
    s32 FirstFace = -2;
    PxcVec3 Normal = {};

    void Face(s32 face, const PxcVec3& faceNormal, float distance, float along)
    {
        if (!(along > 0.0f))
            return;
        if (distance > Nearest)
        {
            Nearest = distance;
            NearestFace = face;
            Normal = faceNormal;
        }
        if (distance / along > First)
        {
            First = distance / along;
            FirstFace = face;
        }
    }

    void Finish(const PxcVec3& direction, PxcVec3& normal, float& depth) const
    {
        const bool same = NearestFace == FirstFace;
        normal = same ? Normal : direction;
        depth = same ? -Nearest : -First;
    }
};

// 82a92400
static bool ExitBox(const PxcVec3& point, const PxcVec3& direction, const PxcVec3& extents, PxcVec3& normal, float& depth)
{
    ExitSearch search;
    for (s32 face = 0; face < 6; ++face)
    {
        const s32 axis = face % 3;
        const float sign = face <= 2 ? 1.0f : -1.0f;
        const float distance = ((&point.x)[axis] - (&extents.x)[axis] * sign) * sign;
        if (distance >= 0.0f)
            return false;
        PxcVec3 faceNormal = {};
        (&faceNormal.x)[axis] = sign;
        search.Face(face, faceNormal, distance, (&direction.x)[axis] * sign);
    }
    search.Finish(direction, normal, depth);
    return true;
}

// 82a8b2f0
static float DistanceToPlane(const PxcVec3& point, const PxcPolygon& polygon)
{
    const float lengthSq = PxcDot(polygon.Normal, polygon.Normal);
    if (std::fabs(lengthSq) <= ScaleEpsilon)
        return FLT_MAX;
    const float distance = PxcDot(point, polygon.Normal) + polygon.Distance;
    return std::fabs(lengthSq - 1.0f) > ScaleEpsilon ? distance / std::sqrt(lengthSq) : distance;
}

// 82a8bbf0: the original takes the distance without its sign, so every point counts as outside and vertices of the field never touch a hull.
static bool ExitHull(const PxcVec3& point, const PxcVec3& direction, const PxcConvexMesh& mesh, PxcVec3& normal, float& depth)
{
    ExitSearch search;
    for (u32 face = 0; face < mesh.PolygonCount; ++face)
    {
        const PxcPolygon& polygon = mesh.Polygons[face];
        const float distance = std::fabs(DistanceToPlane(point, polygon));
        if (distance >= 0.0f)
            return false;
        search.Face(s32(face), polygon.Normal, distance, PxcDot(direction, polygon.Normal));
    }
    search.Finish(direction, normal, depth);
    return true;
}

// the solid's corners against the faces, its edges against the edges, and the field's vertices against the solid.
template <class Exit>
static bool CollideSolid(const PxcHeightField& field, const PxcVec3* corners, u32 cornerCount, const u8 (*edges)[2], u32 edgeCount, const PxcTransform& poseA, const PxcTransform& poseB,
                         PxcContactBuffer& contacts, bool columnsRise, Exit exit)
{
    const PxcMat34 solidPose = PxcMat34::From(poseA), fieldPose = PxcMat34::From(poseB);
    const bool above = field.GetThickness() > 0.0f;
    PxcVec3 local[256];
    PxcVec3 min = {FLT_MAX, FLT_MAX, FLT_MAX}, max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    for (u32 i = 0; i < cornerCount; ++i)
    {
        local[i] = fieldPose.TransformInverse(solidPose.Transform(corners[i]));
        for (u32 axis = 0; axis < 3; ++axis)
        {
            const float value = (&local[i].x)[axis];
            float& low = (&min.x)[axis];
            float& high = (&max.x)[axis];
            low = value < low ? value : low;
            high = value > high ? value : high;
        }
    }
    if (above ? min.y > field.GetThickness() : max.y < field.GetThickness())
        return false;

    const float invRow = 1.0f / field.GetRowScale(), invColumn = 1.0f / field.GetColumnScale();
    const bool rowsRise = invRow > 0.0f;
    const s32 firstRow = field.GetFirstRow((rowsRise ? min.x : max.x) * invRow), lastRow = field.GetLastRow((rowsRise ? max.x : min.x) * invRow);
    const s32 firstColumn = field.GetFirstColumn((columnsRise ? min.z : max.z) * invColumn), lastColumn = field.GetLastColumn((columnsRise ? max.z : min.z) * invColumn);

    // the extreme height under the solid.
    float limit = above ? FLT_MAX : -FLT_MAX;
    for (s32 row = firstRow; row <= lastRow; ++row)
    {
        for (s32 column = firstColumn; column <= lastColumn; ++column)
        {
            const float height = field.GetSampleHeight(field.GetColumns() * u32(row) + u32(column));
            if (above ? height < limit : height > limit)
                limit = height;
        }
    }
    limit *= field.GetHeightScale();
    if (above ? max.y < limit : min.y > limit)
        return false;

    u32 count = 0;
    for (u32 i = 0; i < cornerCount; ++i)
    {
        const PxcVec3& corner = local[i];
        if (!(above ? corner.y > limit : corner.y < limit) || !field.IsInside(corner.x, corner.z))
            continue;
        const float depth = corner.y - field.GetHeight(field.GetInvRowScale() * corner.x, field.GetInvColumnScale() * corner.z) * field.GetHeightScale();
        if (!(above ? depth > 0.0f : depth < 0.0f))
            continue;
        const s32 triangle = field.GetTriangleAt(corner.x, corner.z);
        if (triangle == -1)
            continue;
        const PxcVec3 normal = PxcNormalizeOrZero(field.GetNormalAt(corner.x, corner.z));
        contacts.Add(solidPose.Transform(corners[i]), fieldPose.Rotate(normal), normal.y * depth, 0, u32(triangle));
        ++count;
    }

    for (u32 i = 0; i < edgeCount; ++i)
    {
        const PxcVec3& start = local[edges[i][0]];
        const PxcVec3& end = local[edges[i][1]];
        if (above ? start.y < limit && end.y < limit : start.y > limit && end.y > limit)
            continue;
        EdgeCrossing crossing = {field, fieldPose, contacts, PxcSub(end, start)};
        crossing.Walk(start, end);
        count += crossing.Count;
    }

    for (s32 row = firstRow; row <= lastRow; ++row)
    {
        for (s32 column = firstColumn; column <= lastColumn; ++column)
        {
            const u32 vertex = field.GetColumns() * u32(row) + u32(column);
            if (!field.IsCollisionVertex(vertex))
                continue;
            const PxcVec3 surface = field.GetVertexNormal(vertex);
            const PxcVec3 outward = PxcNormalizeOrZero(above ? Negate(surface) : surface);
            const PxcVec3 point = fieldPose.Transform(field.GetVertex(vertex));
            PxcVec3 normal;
            float depth;
            if (!exit(solidPose.TransformInverse(point), Negate(solidPose.RotateInverse(fieldPose.Rotate(outward))), normal, depth))
                continue;
            normal = fieldPose.RotateInverse(solidPose.Rotate(Negate(normal)));
            field.ClampToVertex(normal, vertex);
            if (PxcDot(normal, outward) < ScaleEpsilon)
                continue;
            contacts.Add(point, fieldPose.Rotate(PxcNormalizeOrZero(normal)), -depth, 0, u32(field.GetVertexTriangle(vertex)));
            ++count;
        }
    }
    return count != 0;
}

// 8207dae8
static const u8 BoxEdges[12][2] = {{0, 1}, {1, 3}, {3, 2}, {2, 0}, {4, 5}, {5, 7}, {7, 6}, {6, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

// 82a92548
bool PxcContactBoxHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcVec3& extents = a.Extents;
    PxcVec3 corners[8];
    for (u32 i = 0; i < 8; ++i)
        corners[i] = {i & 4 ? extents.x : -extents.x, i & 2 ? extents.y : -extents.y, i & 1 ? extents.z : -extents.z};
    return CollideSolid(*b.HeightField, corners, 8, BoxEdges, 12, poseA, poseB, contacts, b.HeightField->GetColumnScale() >= 0.0f,
                        [&](const PxcVec3& point, const PxcVec3& direction, PxcVec3& normal, float& depth) { return ExitBox(point, direction, extents, normal, depth); });
}

// 82a8c838: looks at the sign of the row scale for the columns too, as the original does. a field with only one of them negative is never hit.
bool PxcContactConvexHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcConvexMesh& mesh = *static_cast<const PxcConvexMesh*>(a.Mesh);
    return CollideSolid(*b.HeightField, reinterpret_cast<const PxcVec3*>(mesh.Vertices), mesh.VertexCount, mesh.EdgeVertices, mesh.EdgeCount, poseA, poseB, contacts,
                        b.HeightField->GetRowScale() > 0.0f,
                        [&](const PxcVec3& point, const PxcVec3& direction, PxcVec3& normal, float& depth) { return ExitHull(point, direction, mesh, normal, depth); });
}
