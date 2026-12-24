#include "ShapeQueries.h"

#include <algorithm>
#include <algorithm>
#include <cmath>

// 82912188
bool NxRaySphereIntersect(const NxVec3& origin, const NxVec3& direction, const NxSphere& sphere, NxReal maxDistance, NxReal& distance,
                          NxVec3& point)
{
    const NxVec3 offset = sphere.center - origin;
    const NxReal radiusSquared = sphere.radius * sphere.radius;
    const NxReal offsetSquared = offset.Dot(offset);
    if (offsetSquared <= radiusSquared)
    {
        point = origin;
        distance = 0.0f;
        return true;
    }
    const NxReal along = direction.Dot(offset);
    if (along <= 0.0f || along - maxDistance > sphere.radius)
        return false;
    const NxReal discriminant = radiusSquared - (offsetSquared - along * along);
    if (discriminant < 0.0f)
        return false;
    distance = along - std::sqrt(discriminant);
    if (distance > maxDistance)
        return false;
    point = origin + direction * distance;
    return true;
}

// 829120c8
bool NxRayPlaneIntersect(const NxRay& ray, const NxPlane& plane, NxReal& distance, NxVec3& point)
{
    const NxReal slope = plane.normal.Dot(ray.dir);
    if (slope > -1e-7 && slope < 1e-7)
        return false;
    distance = -((plane.normal.Dot(ray.orig) + plane.d) / slope);
    point = ray.orig + ray.dir * distance;
    return true;
}

// 82913f10
u32 NxRayCapsuleIntersect(const NxVec3& origin, const NxVec3& direction, const NxCapsule& capsule, NxReal distances[2])
{
    // a frame with the axis of the capsule as w.
    const NxVec3 axis = capsule.p1 - capsule.p0;
    const NxReal length = std::sqrt(axis.Dot(axis));
    NxVec3 w = axis;
    if (length != 0.0f)
        w *= 1.0f / length;
    NxVec3 u;
    if (std::fabs(w.x) >= std::fabs(w.y))
    {
        const NxReal scale = 1.0f / std::sqrt(w.z * w.z + w.x * w.x);
        u = {-(w.z * scale), 0.0f, scale * w.x};
    }
    else
    {
        const NxReal scale = 1.0f / std::sqrt(w.z * w.z + w.y * w.y);
        u = {0.0f, w.z * scale, -(scale * w.y)};
    }
    NxVec3 v = w.Cross(u);
    v.Normalize();

    NxVec3 d{u.Dot(direction), v.Dot(direction), w.Dot(direction)};
    const NxReal directionLength = std::sqrt(d.Dot(d));
    const NxReal toDistance = 1.0f / directionLength;
    if (directionLength != 0.0f)
        d *= toDistance;
    const NxVec3 offset = origin - capsule.p0;
    const NxVec3 p{u.Dot(offset), v.Dot(offset), w.Dot(offset)};
    const NxReal radiusSquared = capsule.radius * capsule.radius;

    // along the axis only the two caps count.
    if (std::fabs(d.z) >= 0.999999881f || directionLength < 1.19e-07f)
    {
        const NxReal side = axis.Dot(direction);
        const NxReal inside = radiusSquared - p.x * p.x - p.y * p.y;
        if (inside < 0.0f)
            return 0;
        const NxReal half = std::sqrt(inside);
        if (side < 0.0f)
        {
            distances[0] = (p.z + half) * toDistance;
            distances[1] = -((length - p.z + half) * toDistance);
            return 2;
        }
        if (side > 0.0f)
        {
            distances[1] = (length - p.z + half) * toDistance;
            distances[0] = -((p.z + half) * toDistance);
            return 2;
        }
        return 0;
    }

    // the endless cylinder.
    const NxReal a = d.x * d.x + d.y * d.y;
    const NxReal b = d.y * p.y + d.x * p.x;
    const NxReal c = p.x * p.x + p.y * p.y - radiusSquared;
    const NxReal discriminant = b * b - a * c;
    if (discriminant < 0.0f)
        return 0;
    u32 count = 0;
    const auto addOnCylinder = [&](NxReal t) {
        const NxReal height = t * d.z + p.z;
        if (height >= 0.0f && height <= length)
            distances[count++] = t * toDistance;
    };
    if (discriminant > 0.0f)
    {
        const NxReal root = std::sqrt(discriminant);
        const NxReal inverse = 1.0f / a;
        addOnCylinder((-b - root) * inverse);
        addOnCylinder((root - b) * inverse);
        if (count == 2)
            return 2;
    }
    else
    {
        addOnCylinder(-(b / a));
        if (count == 1)
            return 1;
    }

    // the cap at the start, then the one at the end.
    const auto addOnCap = [&](NxReal middle, NxReal capDiscriminant, bool atStart) {
        const auto add = [&](NxReal t) {
            const NxReal height = t * d.z + p.z;
            if (atStart ? height <= 0.0f : height >= length)
                distances[count++] = t * toDistance;
        };
        if (capDiscriminant > 0.0f)
        {
            const NxReal root = std::sqrt(capDiscriminant);
            add(-middle - root);
            if (count < 2)
                add(root - middle);
        }
        else if (capDiscriminant == 0.0f)
        {
            add(-middle);
        }
    };
    const NxReal startMiddle = p.z * d.z + b;
    const NxReal startConstant = p.z * p.z + c;
    addOnCap(startMiddle, startMiddle * startMiddle - startConstant, true);
    if (count == 2)
        return 2;
    const NxReal endMiddle = startMiddle - length * d.z;
    addOnCap(endMiddle, endMiddle * endMiddle - ((length - p.z * 2.0f) * length + startConstant), false);
    return count;
}

// 82a1beb0
bool NxSphereSphereOverlap(const NxSphere& a, const NxSphere& b)
{
    const NxVec3 offset = b.center - a.center;
    const NxReal radius = a.radius + b.radius;
    return offset.Dot(offset) < radius * radius;
}

// 82a1b6b0
bool NxSphereBoxOverlap(const NxSphere& sphere, const NxBox& box)
{
    const NxVec3 offset = sphere.center - box.center;
    NxVec3 nearest = box.rot.MultiplyByTranspose(offset);
    bool outside = false;
    const auto clamp = [&](NxReal& value, NxReal extent) {
        if (value < -extent)
            value = -extent;
        else if (value > extent)
            value = extent;
        else
            return;
        outside = true;
    };
    clamp(nearest.x, box.extents.x);
    clamp(nearest.y, box.extents.y);
    clamp(nearest.z, box.extents.z);
    if (!outside)
        return true;
    const NxVec3 rest = offset - box.rot.Multiply(nearest);
    return !(rest.Dot(rest) > sphere.radius * sphere.radius);
}

// 82a1b188
bool NxSphereCapsuleOverlap(const NxSphere& sphere, const NxCapsule& capsule)
{
    const NxReal radius = sphere.radius + capsule.radius;
    return NxComputeSquareDistance(SegmentOf(capsule), sphere.center, nullptr) < radius * radius;
}

// 82a1d3c8
bool NxPlaneBoxOverlap(const NxPlane& plane, const NxBox& box)
{
    NxVec3 corners[8];
    NxComputeBoxPoints(box, corners);
    for (const NxVec3& corner : corners)
        if (plane.normal.Dot(corner) + plane.d <= 0.0f)
            return true;
    return false;
}

// 82a1d088
bool NxPlaneCapsuleOverlap(const NxPlane& plane, const NxCapsule& capsule)
{
    return plane.normal.Dot(capsule.p0) + plane.d < capsule.radius || plane.normal.Dot(capsule.p1) + plane.d < capsule.radius;
}

// 829137a0
bool NxBoxBoxOverlap(const NxVec3& extentsA, const NxVec3& centerA, const NxMat33& rotationA, const NxVec3& extentsB,
                     const NxVec3& centerB, const NxMat33& rotationB, bool fullTest)
{
    const NxVec3 offset = rotationA.MultiplyByTranspose(centerB - centerA);
    const NxReal t[3] = {offset.x, offset.y, offset.z};
    const NxReal a[3] = {extentsA.x, extentsA.y, extentsA.z};
    const NxReal b[3] = {extentsB.x, extentsB.y, extentsB.z};
    NxReal r[3][3], absR[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
        {
            r[i][j] = rotationA.GetColumn(i).Dot(rotationB.GetColumn(j));
            absR[i][j] = std::fabs(r[i][j]) + 1e-6f;
        }
    for (int i = 0; i < 3; ++i)
        if (std::fabs(t[i]) > a[i] + b[0] * absR[i][0] + b[1] * absR[i][1] + b[2] * absR[i][2])
            return false;
    for (int j = 0; j < 3; ++j)
        if (std::fabs(t[0] * r[0][j] + t[1] * r[1][j] + t[2] * r[2][j]) > b[j] + a[0] * absR[0][j] + a[1] * absR[1][j] + a[2] * absR[2][j])
            return false;
    if (!fullTest)
        return true;
    // the axes between an edge of each box.
    for (int i = 0; i < 3; ++i)
    {
        const int i1 = (i + 1) % 3, i2 = (i + 2) % 3;
        for (int j = 0; j < 3; ++j)
        {
            const int j1 = (j + 1) % 3, j2 = (j + 2) % 3;
            if (std::fabs(t[i2] * r[i1][j] - t[i1] * r[i2][j]) >
                a[i1] * absR[i2][j] + a[i2] * absR[i1][j] + b[j1] * absR[i][j2] + b[j2] * absR[i][j1])
                return false;
        }
    }
    return true;
}

// the second axis comes from the axis of the box that points the least along the direction.
NxBox NxSweptBox(const NxBox& box, const NxVec3& direction, NxReal distance)
{
    const auto axisOf = [&](int i) { return NxVec3{box.rot.m[0][i], box.rot.m[1][i], box.rot.m[2][i]}; };
    NxReal along[3];
    for (int i = 0; i < 3; ++i)
        along[i] = std::fabs(axisOf(i).Dot(direction));
    int first = 1;
    int second = 2;
    if (along[1] > along[0])
        first = 0;
    if (along[2] > std::max(along[0], along[1]))
    {
        first = 0;
        second = 1;
    }
    const int smallest = along[second] < along[first] ? second : first;

    NxVec3 side = axisOf(smallest) - direction * direction.Dot(axisOf(smallest));
    side.Normalize();
    const NxVec3 axes[3] = {direction, side, direction.Cross(side)};
    NxBox swept;
    NxReal extents[3];
    for (int i = 0; i < 3; ++i)
    {
        extents[i] = direction.Dot(axes[i]) * distance * 0.5f + box.extents.x * std::fabs(axes[i].Dot(axisOf(0)))
                   + box.extents.y * std::fabs(axes[i].Dot(axisOf(1))) + box.extents.z * std::fabs(axes[i].Dot(axisOf(2)));
        swept.rot.m[0][i] = axes[i].x;
        swept.rot.m[1][i] = axes[i].y;
        swept.rot.m[2][i] = axes[i].z;
    }
    swept.extents = {extents[0], extents[1], extents[2]};
    swept.center = box.center + direction * (distance * 0.5f);
    return swept;
}
