// inline vector, quaternion and matrix code the compiler repeated in most functions of the low level library.
#pragma once

#include "PxcFoundation.h"

#include <cmath>

inline PxcVec3 PxcAdd(const PxcVec3& a, const PxcVec3& b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline PxcVec3 PxcSub(const PxcVec3& a, const PxcVec3& b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline PxcVec3 PxcScale(const PxcVec3& a, float s)
{
    return {a.x * s, a.y * s, a.z * s};
}

inline PxcVec3 PxcAddScaled(const PxcVec3& a, const PxcVec3& b, float s)
{
    return {a.x + b.x * s, a.y + b.y * s, a.z + b.z * s};
}

inline float PxcDot(const PxcVec3& a, const PxcVec3& b)
{
    return a.x * b.x + (a.y * b.y + a.z * b.z);
}

inline PxcVec3 PxcCross(const PxcVec3& a, const PxcVec3& b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline PxcVec3 PxcNormalizeOrZero(const PxcVec3& v)
{
    const float lengthSq = v.x * v.x + (v.z * v.z + v.y * v.y);
    return lengthSq > 0.0f ? PxcScale(v, 1.0f / std::sqrt(lengthSq)) : PxcVec3{};
}

inline PxcVec3 PxcAxisX(const PxcQuat& q)
{
    return {1.0f - (q.y * q.y + q.z * q.z) * 2.0f, (q.x * q.y + q.w * q.z) * 2.0f, (q.x * q.z - q.w * q.y) * 2.0f};
}

inline PxcVec3 PxcAxisY(const PxcQuat& q)
{
    return {(q.x * q.y - q.w * q.z) * 2.0f, 1.0f - (q.x * q.x + q.z * q.z) * 2.0f, (q.y * q.z + q.w * q.x) * 2.0f};
}

inline PxcVec3 PxcAxisZ(const PxcQuat& q)
{
    return {(q.x * q.z + q.w * q.y) * 2.0f, (q.y * q.z - q.w * q.x) * 2.0f, 1.0f - (q.x * q.x + q.y * q.y) * 2.0f};
}

// v * (2ww - 1) + cross(q, v) * 2w + q * dot(q, v) * 2.
inline PxcVec3 PxcRotate(const PxcQuat& q, const PxcVec3& v)
{
    const float s = q.w * q.w * 2.0f - 1.0f;
    const float dot = q.x * v.x + (q.y * v.y + q.z * v.z);
    return {v.x * s + (q.y * v.z - q.z * v.y) * q.w * 2.0f + q.x * dot * 2.0f, v.y * s + (q.z * v.x - q.x * v.z) * q.w * 2.0f + q.y * dot * 2.0f,
            v.z * s + (q.x * v.y - q.y * v.x) * q.w * 2.0f + q.z * dot * 2.0f};
}

inline PxcQuat PxcConjugate(const PxcQuat& q)
{
    return {-q.x, -q.y, -q.z, q.w};
}

inline PxcQuat PxcMultiply(const PxcQuat& a, const PxcQuat& b)
{
    return {b.z * a.y - a.z * b.y + a.w * b.x + b.w * a.x, a.z * b.x - b.z * a.x + a.w * b.y + b.w * a.y,
            b.y * a.x - b.x * a.y + a.w * b.z + a.z * b.w, a.w * b.w - (b.y * a.y + (a.z * b.z + b.x * a.x))};
}

// child is in the space of parent.
inline PxcTransform PxcCompose(const PxcTransform& parent, const PxcTransform& child)
{
    return {PxcAdd(PxcRotate(parent.q, child.p), parent.p), PxcMultiply(parent.q, child.q)};
}

inline PxcTransform PxcToLocal(const PxcTransform& parent, const PxcTransform& world)
{
    const PxcQuat inverse = PxcConjugate(parent.q);
    return {PxcRotate(inverse, PxcSub(world.p, parent.p)), PxcMultiply(inverse, world.q)};
}

// the axes of a pose followed by its position.
struct PxcMat34
{
    PxcVec3 X;  // 0
    PxcVec3 Y;  // c
    PxcVec3 Z;  // 18
    PxcVec3 p;  // 24

    static PxcMat34 Identity() { return {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, 0}}; }
    static PxcMat34 From(const PxcTransform& pose) { return {PxcAxisX(pose.q), PxcAxisY(pose.q), PxcAxisZ(pose.q), pose.p}; }
    PxcVec3 Rotate(const PxcVec3& v) const { return PxcAdd(PxcAddScaled(PxcScale(X, v.x), Y, v.y), PxcScale(Z, v.z)); }
    PxcVec3 RotateInverse(const PxcVec3& v) const { return {PxcDot(X, v), PxcDot(Y, v), PxcDot(Z, v)}; }
    PxcVec3 Transform(const PxcVec3& v) const { return PxcAdd(Rotate(v), p); }
    PxcVec3 TransformInverse(const PxcVec3& v) const { return RotateInverse(PxcSub(v, p)); }
};

struct PxcMat44
{
    float m[4][4];

    // the determinant without the row and the column, with the sign of the place.
    float Cofactor(u32 row, u32 column) const;
    // stays as it is when it has no inverse.
    void Invert();
};

// two directions that are at right angles to normal and to each other.
void PxcTangents(const PxcVec3& normal, PxcVec3& first, PxcVec3& second);
// the shortest rotation that takes the x axis to normal.
PxcQuat PxcQuatFromNormal(const PxcVec3& normal);
