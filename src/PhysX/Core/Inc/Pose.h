// quaternion poses as the simulation core stores them, with the exact operand order of the console code.
#pragma once

#include "NxMath.h"

inline NxVec3 Rotate(const NxQuat& q, const NxVec3& v)
{
    const NxReal scale = q.w * q.w - 0.5f;
    const NxReal dot = v.x * q.x + v.y * q.y + v.z * q.z;
    return {(v.x * scale + (q.y * v.z - q.z * v.y) * q.w + q.x * dot) * 2.0f,
            (v.y * scale + (q.z * v.x - q.x * v.z) * q.w + q.y * dot) * 2.0f,
            (v.z * scale + (q.x * v.y - q.y * v.x) * q.w + q.z * dot) * 2.0f};
}

inline NxVec3 RotateInverse(const NxQuat& q, const NxVec3& v)
{
    const NxReal scale = q.w * q.w - 0.5f;
    const NxReal dot = v.x * q.x + v.y * q.y + v.z * q.z;
    return {(v.x * scale - (q.y * v.z - q.z * v.y) * q.w + q.x * dot) * 2.0f,
            (v.y * scale - (q.z * v.x - q.x * v.z) * q.w + q.y * dot) * 2.0f,
            (v.z * scale - (q.x * v.y - q.y * v.x) * q.w + q.z * dot) * 2.0f};
}

inline NxQuat MultiplyQuat(const NxQuat& a, const NxQuat& b)
{
    NxQuat r;
    r.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    r.y = a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z;
    r.z = a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x;
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
}

inline NxQuat Conjugate(const NxQuat& q)
{
    NxQuat r;
    r.x = -q.x;
    r.y = -q.y;
    r.z = -q.z;
    r.w = q.w;
    return r;
}

inline NxReal Length(const NxVec3& v) { return std::sqrt(v.Dot(v)); }

struct Pose
{
    NxQuat q;
    NxVec3 p;

    NxVec3 Transform(const NxVec3& v) const { return Rotate(q, v) + p; }
    NxVec3 TransformInverse(const NxVec3& v) const { return RotateInverse(q, v - p); }
};

inline Pose Multiply(const Pose& a, const Pose& b) { return {MultiplyQuat(a.q, b.q), a.Transform(b.p)}; }
inline Pose Inverse(const Pose& a) { return {Conjugate(a.q), RotateInverse(a.q, a.p * -1.0f)}; }
