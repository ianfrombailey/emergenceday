#include "PxcContact.h"
#include "PxcDistance.h"
#include "PxcHeightField.h"
#include "PxcMath.h"

// the normal for a round shape whose axis or center is at delta from a point of the surface. close to it the direction is no longer reliable.
static PxcVec3 GetContactNormal(const PxcHeightField& field, const PxcQuat& rotation, const PxcVec3& point, const PxcVec3& delta, float distance, float radius)
{
    if (field.GetFlags() & PXC_HF_SMOOTH_SPHERE_COLLISIONS)
        return PxcNormalizeOrZero(PxcRotate(rotation, field.GetSmoothNormalAt(point.x, point.z)));
    if (distance > radius * 0.1f)
        return PxcScale(PxcRotate(rotation, delta), 1.0f / distance);
    return PxcNormalizeOrZero(PxcRotate(rotation, field.GetNormalAt(point.x, point.z)));
}

static bool IsOutside(const PxcHeightField& field, const PxcVec3& delta)
{
    return field.GetThickness() > 0.0f ? delta.y < 0.0f : delta.y > 0.0f;
}

struct CellRange
{
    s32 FirstRow, LastRow, FirstColumn, LastColumn;
};

static CellRange GetCells(const PxcHeightField& field, const PxcVec3& center, float radius)
{
    const float row = field.GetInvRowScale() * center.x, column = field.GetInvColumnScale() * center.z;
    const float rowReach = std::fabs(field.GetInvRowScale()) * radius, columnReach = std::fabs(field.GetInvColumnScale()) * radius;
    return {field.GetFirstRow(row - rowReach), field.GetLastRow(row + rowReach), field.GetFirstColumn(column - columnReach), field.GetLastColumn(column + columnReach)};
}

// a center at or behind the surface is pushed out straight up. true when that is the case, also over a hole.
static bool CollideDeepSphere(const PxcHeightField& field, const PxcTransform& pose, const PxcVec3& local, const PxcVec3& world, float radius, PxcContactBuffer& contacts, bool& touching)
{
    if (!field.IsInside(local.x, local.z))
        return false;
    const bool above = field.GetThickness() > 0.0f;
    const float height = local.y - field.GetHeight(field.GetInvRowScale() * local.x, field.GetInvColumnScale() * local.z) * field.GetHeightScale();
    if (above ? height <= -(radius * 0.1f) : height >= radius * 0.1f)
        return false;
    const s32 triangle = field.GetTriangleAt(local.x, local.z);
    if (triangle == -1)
        return true;
    const PxcVec3 up = PxcAxisY(pose.q);
    if (above)
        contacts.Add(world, {-up.x, -up.y, -up.z}, -height - radius, 0, u32(triangle));
    else
        contacts.Add(world, up, height - radius, 0, u32(triangle));
    touching = true;
    return true;
}

// border also tests the edges and corners of the cells, not only their faces.
static bool CollideSphereCells(const PxcHeightField& field, const PxcTransform& pose, const CellRange& cells, const PxcVec3& local, const PxcVec3& world, float radius, bool border,
                               PxcContactBuffer& contacts)
{
    bool touching = false;
    for (s32 row = cells.FirstRow; row < cells.LastRow; ++row)
    {
        for (s32 column = cells.FirstColumn; column < cells.LastColumn; ++column)
        {
            PxcVec3 points[12];
            s32 triangles[12];
            const u32 count = field.GetClosestInCell(u32(row), u32(column), local, points, triangles, border);
            for (u32 i = 0; i < count; ++i)
            {
                const PxcVec3 delta = PxcSub(local, points[i]);
                if (!IsOutside(field, delta))
                    continue;
                const float distanceSq = delta.y * delta.y + (delta.x * delta.x + delta.z * delta.z);
                if (distanceSq > radius * radius)
                    continue;
                const float distance = std::sqrt(distanceSq);
                const PxcVec3 normal = GetContactNormal(field, pose.q, points[i], delta, distance, radius);
                contacts.Add(PxcAddScaled(world, normal, -radius), normal, distance - radius, 0, u32(triangles[i]));
                touching = true;
            }
        }
    }
    return touching;
}

// 82a9af50: the solid side is below the surface, or above it when the field has a thickness.
bool PxcContactSphereHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcHeightField& field = *b.HeightField;
    const float radius = a.Extents.x;
    const float thickness = field.GetThickness();
    const PxcVec3 center = PxcRotate(PxcConjugate(poseB.q), PxcSub(poseA.p, poseB.p));
    if (thickness > 0.0f ? center.y - radius > thickness : center.y + radius < thickness)
        return false;
    bool touching = false;
    if (CollideDeepSphere(field, poseB, center, poseA.p, radius, contacts, touching))
        return touching;
    return CollideSphereCells(field, poseB, GetCells(field, center, radius), center, poseA.p, radius, true, contacts);
}

// 82a95680: the two ends as spheres against the faces, then the axis against the edges and vertices below it.
bool PxcContactCapsuleHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcHeightField& field = *b.HeightField;
    const float radius = a.Extents.x;
    const float thickness = field.GetThickness();
    const PxcTransform relative = PxcToLocal(poseB, poseA);
    const PxcVec3 axis = PxcAxisX(relative.q), worldAxis = PxcAxisX(poseA.q);
    const PxcVec3 ends[2] = {PxcAddScaled(relative.p, axis, -a.Extents.y), PxcAddScaled(relative.p, axis, a.Extents.y)};
    const PxcVec3 worldEnds[2] = {PxcAddScaled(poseA.p, worldAxis, -a.Extents.y), PxcAddScaled(poseA.p, worldAxis, a.Extents.y)};
    if (thickness > 0.0f ? ends[0].y - radius > thickness && ends[1].y - radius > thickness : ends[0].y + radius < thickness && ends[1].y + radius < thickness)
        return false;

    bool touching = false;
    CellRange all = {0x7fffffff, 0, 0x7fffffff, 0};
    for (u32 i = 0; i < 2; ++i)
    {
        const CellRange cells = GetCells(field, ends[i], radius);
        all = {cells.FirstRow < all.FirstRow ? cells.FirstRow : all.FirstRow, cells.LastRow > all.LastRow ? cells.LastRow : all.LastRow,
               cells.FirstColumn < all.FirstColumn ? cells.FirstColumn : all.FirstColumn, cells.LastColumn > all.LastColumn ? cells.LastColumn : all.LastColumn};
        if (!CollideDeepSphere(field, poseB, ends[i], worldEnds[i], radius, contacts, touching))
            touching |= CollideSphereCells(field, poseB, cells, ends[i], worldEnds[i], radius, false, contacts);
    }

    const PxcVec3 direction = PxcSub(ends[1], ends[0]), worldDirection = PxcSub(worldEnds[1], worldEnds[0]);
    const auto collide = [&](const PxcVec3& point, float at, float distanceSq, auto getTriangle) {
        const PxcVec3 delta = PxcSub(PxcAddScaled(ends[0], direction, at), point);
        if (!IsOutside(field, delta))
            return;
        const float distance = std::sqrt(distanceSq);
        const PxcVec3 normal = GetContactNormal(field, poseB.q, point, delta, distance, radius);
        const PxcVec3 onAxis = PxcAddScaled(worldEnds[0], worldDirection, at);
        contacts.Add(PxcAddScaled(onAxis, normal, -radius), normal, distance - radius, 0, u32(getTriangle()));
        touching = true;
    };
    for (s32 row = all.FirstRow; row <= all.LastRow; ++row)
    {
        for (s32 column = all.FirstColumn; column <= all.LastColumn; ++column)
        {
            const u32 vertex = field.GetColumns() * u32(row) + u32(column);
            const u32 end = row == all.LastRow ? 1 : 3;
            for (u32 side = column == all.LastColumn ? 2 : 0; side < end; ++side)
            {
                const s32 triangle = field.GetEdgeTriangle(vertex * 3 + side);
                if (triangle == -1)
                    continue;
                PxcVec3 origin, edge;
                field.GetEdgeLine(vertex * 3 + side, origin, edge);
                float at, t;
                const float distanceSq = PxcDistanceSegmentSegmentSquared(ends[0], direction, origin, edge, &at, &t);
                if (!(distanceSq < radius * radius) || t < 0.0f || t > 1.0f || (side != 0 && (t == 0.0f || t == 1.0f)))
                    continue;
                collide(PxcAddScaled(origin, edge, t), at, distanceSq, [&] { return triangle; });
            }
            if (!field.IsCollisionVertex(vertex))
                continue;
            float at;
            const PxcVec3 point = field.GetVertex(vertex);
            const float distanceSq = PxcDistancePointSegmentSquared(ends[0], direction, point, &at);
            if (distanceSq < radius * radius)
                collide(point, at, distanceSq, [&] { return field.GetVertexTriangle(vertex); });
        }
    }
    return touching;
}
