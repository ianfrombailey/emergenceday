#include "PxcContact.h"

#include <cmath>

static PxcVec3 AxisX(const PxcQuat& q)
{
    return {1.0f - (q.y * q.y + q.z * q.z) * 2.0f, (q.x * q.y + q.w * q.z) * 2.0f, (q.x * q.z - q.w * q.y) * 2.0f};
}

// v * (2ww - 1) + cross(q, v) * 2w + q * dot(q, v) * 2.
static PxcVec3 Rotate(const PxcQuat& q, const PxcVec3& v)
{
    const float s = q.w * q.w * 2.0f - 1.0f;
    const float dot = q.x * v.x + (q.y * v.y + q.z * v.z);
    return {v.x * s + (q.y * v.z - q.z * v.y) * q.w * 2.0f + q.x * dot * 2.0f, v.y * s + (q.z * v.x - q.x * v.z) * q.w * 2.0f + q.y * dot * 2.0f,
            v.z * s + (q.x * v.y - q.y * v.x) * q.w * 2.0f + q.z * dot * 2.0f};
}

static PxcQuat Conjugate(const PxcQuat& q)
{
    return {-q.x, -q.y, -q.z, q.w};
}

static PxcQuat Multiply(const PxcQuat& a, const PxcQuat& b)
{
    return {b.z * a.y - a.z * b.y + a.w * b.x + b.w * a.x, a.z * b.x - b.z * a.x + a.w * b.y + b.w * a.y,
            b.y * a.x - b.x * a.y + a.w * b.z + a.z * b.w, a.w * b.w - (b.y * a.y + (a.z * b.z + b.x * a.x))};
}

static PxcVec3 Sub(const PxcVec3& a, const PxcVec3& b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

static PxcVec3 AddScaled(const PxcVec3& a, const PxcVec3& b, float s)
{
    return {a.x + b.x * s, a.y + b.y * s, a.z + b.z * s};
}

// 82aa0b38
float PxcDistancePointSegmentSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& point, float* t)
{
    PxcVec3 delta = Sub(point, origin);
    float at = direction.z * delta.z + (direction.x * delta.x + direction.y * delta.y);
    if (at > 0.0f)
    {
        const float lengthSq = direction.x * direction.x + (direction.y * direction.y + direction.z * direction.z);
        at = at < lengthSq ? at / lengthSq : 1.0f;
        delta = AddScaled(delta, direction, -at);
    }
    else
        at = 0.0f;
    if (t)
        *t = at;
    return delta.y * delta.y + (delta.x * delta.x + delta.z * delta.z);
}

// 82a9d7c0
bool PxcContactSphereSphere(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts)
{
    const float radiusA = a.Extents.x;
    const float radiusB = b.Extents.x;
    const float radii = radiusB + radiusA;
    PxcVec3 normal = Sub(poseA.p, poseB.p);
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
    contacts.Add(AddScaled(poseA.p, normal, (radiusA + distance - radiusB) * -0.5f), normal, distance - radii, 0, 0);
    return true;
}

// 82a9d668
bool PxcContactSpherePlane(const PxcGeometry& a, const PxcGeometry&, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts)
{
    const float radius = a.Extents.x;
    const float separation = Rotate(Conjugate(poseB.q), Sub(poseA.p, poseB.p)).x - radius;
    if (separation > 0.0f)
        return false;
    const PxcVec3 normal = AxisX(poseB.q);
    contacts.Add(AddScaled(poseA.p, normal, -radius), normal, separation, 0, 0);
    return true;
}

// 82a9d430
bool PxcContactSphereCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts)
{
    const float radii = b.Extents.x + a.Extents.x;
    const PxcVec3 axis = AxisX(poseB.q);
    const PxcVec3 end = AddScaled(poseB.p, axis, b.Extents.y);
    const PxcVec3 start = AddScaled(poseB.p, axis, -b.Extents.y);
    float t;
    const float distanceSq = PxcDistancePointSegmentSquared(start, Sub(end, start), poseA.p, &t);
    if (!(distanceSq < radii * radii))
        return false;
    PxcVec3 normal = Sub(poseA.p, AddScaled(start, Sub(end, start), t));
    const float lengthSq = normal.x * normal.x + (normal.z * normal.z + normal.y * normal.y);
    if (lengthSq != 0.0f)
    {
        const float inverse = 1.0f / std::sqrt(lengthSq);
        normal = {normal.x * inverse, normal.y * inverse, normal.z * inverse};
    }
    else
        normal = {1.0f, 0.0f, 0.0f};
    contacts.Add(AddScaled(poseA.p, normal, -a.Extents.x), normal, std::sqrt(distanceSq) - radii, 0, 0);
    return true;
}

// 82a9ab60
bool PxcContactPlaneCapsule(const PxcGeometry&, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts)
{
    const PxcQuat toPlane = Conjugate(poseA.q);
    const PxcVec3 center = Rotate(toPlane, Sub(poseB.p, poseA.p));
    const PxcVec3 axis = AxisX(Multiply(toPlane, poseB.q));
    const PxcVec3 planeNormal = AxisX(poseA.q);
    const PxcVec3 normal = {-planeNormal.x, -planeNormal.y, -planeNormal.z};
    const float radius = b.Extents.x;
    bool touching = false;
    for (const float side : {-1.0f, 1.0f})
    {
        const PxcVec3 end = AddScaled(center, axis, b.Extents.y * side);
        if (!(end.x < radius))
            continue;
        // the contact is on the plane, below the end's center.
        const PxcVec3 onPlane = Rotate(poseA.q, {0.0f, end.y, end.z});
        contacts.Add({onPlane.x + poseA.p.x, onPlane.y + poseA.p.y, onPlane.z + poseA.p.z}, normal, end.x - radius, 0, 0);
        touching = true;
    }
    return touching;
}

// 82a9a7e8
bool PxcContactPlaneBox(const PxcGeometry&, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts)
{
    const PxcQuat toPlane = Conjugate(poseA.q);
    const float center = Rotate(toPlane, Sub(poseB.p, poseA.p)).x;
    const PxcQuat relative = Multiply(toPlane, poseB.q);
    // the plane's normal seen from the box.
    const PxcVec3 row = {1.0f - (relative.z * relative.z + relative.y * relative.y) * 2.0f, (relative.y * relative.x - relative.w * relative.z) * 2.0f,
                         (relative.w * relative.y + relative.z * relative.x) * 2.0f};
    const PxcVec3 planeNormal = AxisX(poseA.q);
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
