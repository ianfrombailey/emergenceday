#include "PxcContact.h"
#include "PxcMath.h"

#include <algorithm>

// 82aa0b38
float PxcDistancePointSegmentSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& point, float* t)
{
    PxcVec3 delta = PxcSub(point, origin);
    float at = direction.z * delta.z + (direction.x * delta.x + direction.y * delta.y);
    if (at > 0.0f)
    {
        const float lengthSq = direction.x * direction.x + (direction.y * direction.y + direction.z * direction.z);
        at = at < lengthSq ? at / lengthSq : 1.0f;
        delta = PxcAddScaled(delta, direction, -at);
    }
    else
        at = 0.0f;
    if (t)
        *t = at;
    return delta.y * delta.y + (delta.x * delta.x + delta.z * delta.z);
}

// 82a9d7c0
bool PxcContactSphereSphere(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const float radiusA = a.Extents.x;
    const float radiusB = b.Extents.x;
    const float radii = radiusB + radiusA;
    PxcVec3 normal = PxcSub(poseA.p, poseB.p);
    const float distanceSq = normal.z * normal.z + (normal.x * normal.x + normal.y * normal.y);
    if (!(distanceSq < radii * radii))
        return false;
    const float distance = std::sqrt(distanceSq);
    if (distance > 1e-05f)
    {
        const float inverse = 1.0f / distance;
        normal = {normal.x * inverse, inverse * normal.y, inverse * normal.z};
    }
    else
        normal = {1.0f, 0.0f, 0.0f};
    // the middle of the overlap.
    contacts.Add(PxcAddScaled(poseA.p, normal, (radiusA + distance - radiusB) * -0.5f), normal, distance - radii, 0, 0);
    return true;
}

// 82a9d668
bool PxcContactSpherePlane(const PxcGeometry& a, const PxcGeometry&, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const float radius = a.Extents.x;
    const float separation = PxcRotate(PxcConjugate(poseB.q), PxcSub(poseA.p, poseB.p)).x - radius;
    if (separation > 0.0f)
        return false;
    const PxcVec3 normal = PxcAxisX(poseB.q);
    contacts.Add(PxcAddScaled(poseA.p, normal, -radius), normal, separation, 0, 0);
    return true;
}

// 82a9d430
bool PxcContactSphereCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const float radii = b.Extents.x + a.Extents.x;
    const PxcVec3 axis = PxcAxisX(poseB.q);
    const PxcVec3 end = PxcAddScaled(poseB.p, axis, b.Extents.y);
    const PxcVec3 start = PxcAddScaled(poseB.p, axis, -b.Extents.y);
    float t;
    const float distanceSq = PxcDistancePointSegmentSquared(start, PxcSub(end, start), poseA.p, &t);
    if (!(distanceSq < radii * radii))
        return false;
    PxcVec3 normal = PxcSub(poseA.p, PxcAddScaled(start, PxcSub(end, start), t));
    const float lengthSq = normal.x * normal.x + (normal.z * normal.z + normal.y * normal.y);
    if (lengthSq != 0.0f)
    {
        const float inverse = 1.0f / std::sqrt(lengthSq);
        normal = {normal.x * inverse, normal.y * inverse, normal.z * inverse};
    }
    else
        normal = {1.0f, 0.0f, 0.0f};
    contacts.Add(PxcAddScaled(poseA.p, normal, -a.Extents.x), normal, std::sqrt(distanceSq) - radii, 0, 0);
    return true;
}

// 82a9ab60
bool PxcContactPlaneCapsule(const PxcGeometry&, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcQuat toPlane = PxcConjugate(poseA.q);
    const PxcVec3 center = PxcRotate(toPlane, PxcSub(poseB.p, poseA.p));
    const PxcVec3 axis = PxcAxisX(PxcMultiply(toPlane, poseB.q));
    const PxcVec3 planeNormal = PxcAxisX(poseA.q);
    const PxcVec3 normal = {-planeNormal.x, -planeNormal.y, -planeNormal.z};
    const float radius = b.Extents.x;
    bool touching = false;
    for (const float side : {-1.0f, 1.0f})
    {
        const PxcVec3 end = PxcAddScaled(center, axis, b.Extents.y * side);
        if (!(end.x < radius))
            continue;
        // the contact is on the plane, below the end's center.
        const PxcVec3 onPlane = PxcRotate(poseA.q, {0.0f, end.y, end.z});
        contacts.Add({onPlane.x + poseA.p.x, onPlane.y + poseA.p.y, onPlane.z + poseA.p.z}, normal, end.x - radius, 0, 0);
        touching = true;
    }
    return touching;
}

// 82a9a7e8
bool PxcContactPlaneBox(const PxcGeometry&, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcQuat toPlane = PxcConjugate(poseA.q);
    const float center = PxcRotate(toPlane, PxcSub(poseB.p, poseA.p)).x;
    const PxcQuat relative = PxcMultiply(toPlane, poseB.q);
    // the plane's normal seen from the box.
    const PxcVec3 row = {1.0f - (relative.z * relative.z + relative.y * relative.y) * 2.0f, (relative.y * relative.x - relative.w * relative.z) * 2.0f,
                         (relative.w * relative.y + relative.z * relative.x) * 2.0f};
    const PxcVec3 planeNormal = PxcAxisX(poseA.q);
    const PxcVec3 normal = {-planeNormal.x, -planeNormal.y, -planeNormal.z};
    const PxcQuat& q = poseB.q;
    u32 count = 0;
    for (s32 sx = -1; sx <= 1; sx += 2)
    {
        for (s32 sy = -1; sy <= 1; sy += 2)
        {
            for (s32 sz = -1; sz <= 1; sz += 2)
            {
                const float x = b.Extents.x * static_cast<float>(sx);
                const float y = static_cast<float>(sy) * b.Extents.y;
                const float z = static_cast<float>(sz) * b.Extents.z;
                const float separation = x * row.x + (z * row.z + y * row.y) + center;
                if (separation > 0.0f)
                    continue;
                const PxcVec3 point = {
                    poseB.p.x + ((1.0f - (q.z * q.z + q.y * q.y) * 2.0f) * x + (q.y * q.x - q.w * q.z) * 2.0f * y + (q.w * q.y + q.z * q.x) * 2.0f * z),
                    (q.w * q.z + q.y * q.x) * 2.0f * x + (1.0f - (q.z * q.z + q.x * q.x) * 2.0f) * y + (q.z * q.y - q.w * q.x) * 2.0f * z + poseB.p.y,
                    (q.z * q.x - q.w * q.y) * 2.0f * x + (q.z * q.y + q.w * q.x) * 2.0f * y + (1.0f - (q.y * q.y + q.x * q.x) * 2.0f) * z + poseB.p.z};
                contacts.Add(point, normal, separation, 0, 0);
                if (++count >= 6)
                    return true;
            }
        }
    }
    return count != 0;
}

// 82a9d0e0
bool PxcContactSphereBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const float radius = a.Extents.x;
    const PxcVec3& extents = b.Extents;
    const PxcMat34 box = PxcMat34::From(poseB);
    const PxcVec3 center = PxcSub(poseA.p, poseB.p);
    const PxcVec3 local = box.RotateInverse(center);
    const auto outside = [](float value, float extent) { return -extent > value || value > extent; };
    const auto clamp = [](float value, float extent) { return value < -extent ? -extent : value > extent ? extent : value; };
    const PxcVec3 inside = {clamp(local.x, extents.x), clamp(local.y, extents.y), clamp(local.z, extents.z)};
    if (outside(local.x, extents.x) || outside(local.y, extents.y) || outside(local.z, extents.z))
    {
        const PxcVec3 closest = box.Rotate(inside);
        const PxcVec3 delta = PxcSub(center, closest);
        const float distanceSq = PxcDot(delta, delta);
        if (distanceSq > radius * radius)
            return false;
        const float inverse = 1.0f / std::sqrt(distanceSq);
        contacts.Add(PxcAdd(closest, poseB.p), PxcScale(delta, inverse), distanceSq * inverse - radius, 0, 0);
        return true;
    }

    // the center is in the box, it leaves through the nearest face. when two are equally near the normal is 0, as on the console.
    const PxcVec3 depth = {extents.x - std::fabs(inside.x), extents.y - std::fabs(inside.y), extents.z - std::fabs(inside.z)};
    PxcVec3 face = {};
    if (depth.y > depth.x && depth.z > depth.x)
        face.x = inside.x > 0.0f ? 1.0f : -1.0f;
    if (depth.z > depth.y && depth.x > depth.y)
        face.y = inside.y > 0.0f ? 1.0f : -1.0f;
    if (depth.x > depth.z && depth.y > depth.z)
        face.z = inside.z > 0.0f ? 1.0f : -1.0f;
    const float nearest = std::fmin(depth.z, std::fmin(depth.x, depth.y));
    contacts.Add(poseA.p, box.Rotate(face), 0.0f - nearest - radius, 0, 0);
    return true;
}
