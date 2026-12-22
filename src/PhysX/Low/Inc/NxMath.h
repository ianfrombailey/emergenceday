// vector, quaternion and matrix types of the physx 2.5 sdk interface.
#pragma once

#include "Decomp.h"

#include <cmath>

using NxReal = f32;
using NxU8 = u8;
using NxU32 = u32;

constexpr NxReal NX_MAX_REAL = 3.402823466e+38f;
constexpr NxReal NX_HALF_MAX_REAL = 1.7014117331926443e+38f;

struct NxVec3
{
    NxReal x = 0.0f;
    NxReal y = 0.0f;
    NxReal z = 0.0f;

    NxVec3() = default;
    NxVec3(NxReal inX, NxReal inY, NxReal inZ) : x(inX), y(inY), z(inZ) {}

    NxVec3 operator+(const NxVec3& other) const { return {x + other.x, y + other.y, z + other.z}; }
    NxVec3 operator-(const NxVec3& other) const { return {x - other.x, y - other.y, z - other.z}; }
    NxVec3 operator-() const { return {-x, -y, -z}; }
    NxVec3 operator*(NxReal scale) const { return {x * scale, y * scale, z * scale}; }
    NxVec3& operator+=(const NxVec3& other) { return *this = *this + other; }
    NxVec3& operator*=(NxReal scale) { return *this = *this * scale; }

    NxReal Dot(const NxVec3& other) const { return x * other.x + y * other.y + z * other.z; }
    NxVec3 Cross(const NxVec3& other) const
    {
        return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
    }
    // a zero vector stays zero.
    void Normalize()
    {
        const NxReal length = std::sqrt(Dot(*this));
        if (length != 0.0f)
            *this *= 1.0f / length;
    }
};

// value held inside -limit to limit.
inline NxReal NxClampMagnitude(NxReal value, NxReal limit)
{
    if (value >= limit)
        return limit;
    return value >= -limit ? value : -limit;
}

inline NxVec3 NxClampMagnitude(const NxVec3& value, NxReal limit)
{
    return {NxClampMagnitude(value.x, limit), NxClampMagnitude(value.y, limit), NxClampMagnitude(value.z, limit)};
}

struct NxPlane
{
    NxVec3 normal;
    NxReal d = 0.0f;

    NxPlane() = default;
    NxPlane(const NxVec3& point, const NxVec3& inNormal) : normal(inNormal), d(-inNormal.Dot(point)) {}
};

struct NxBounds3
{
    NxVec3 min;
    NxVec3 max;
};

struct NxSphere
{
    NxVec3 center;
    NxReal radius = 0.0f;
};

struct NxCapsule
{
    NxVec3 p0;
    NxVec3 p1;
    NxReal radius = 0.0f;
};

struct NxQuat
{
    NxReal x = 0.0f;
    NxReal y = 0.0f;
    NxReal z = 0.0f;
    NxReal w = 1.0f;

    // a zero quaternion stays zero.
    void Normalize()
    {
        const NxReal length = std::sqrt(x * x + y * y + z * z + w * w);
        if (length == 0.0f)
            return;
        const NxReal scale = 1.0f / length;
        x *= scale;
        y *= scale;
        z *= scale;
        w *= scale;
    }
};

// row major.
struct NxMat33
{
    NxReal m[3][3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};

    NxVec3 GetColumn(int column) const { return {m[0][column], m[1][column], m[2][column]}; }
    void SetColumn(int column, const NxVec3& value)
    {
        m[0][column] = value.x;
        m[1][column] = value.y;
        m[2][column] = value.z;
    }
    NxVec3 Multiply(const NxVec3& v) const
    {
        return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z, m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
    }
    NxVec3 MultiplyByTranspose(const NxVec3& v) const
    {
        return {m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z, m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z,
                m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z};
    }
    // 82956438
    NxMat33 operator*(const NxMat33& other) const
    {
        NxMat33 result;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                result.m[row][column] =
                    m[row][0] * other.m[0][column] + m[row][1] * other.m[1][column] + m[row][2] * other.m[2][column];
        return result;
    }
    // 829563a0
    NxMat33 operator-(const NxMat33& other) const
    {
        NxMat33 result;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                result.m[row][column] = m[row][column] - other.m[row][column];
        return result;
    }
    // 82956538
    NxMat33 operator*(NxReal scale) const
    {
        NxMat33 result;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                result.m[row][column] = m[row][column] * scale;
        return result;
    }
    NxMat33 Transposed() const
    {
        NxMat33 result;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                result.m[row][column] = m[column][row];
        return result;
    }
    NxReal Determinant() const
    {
        return GetColumn(0).Dot(GetColumn(1).Cross(GetColumn(2)));
    }
    void FromQuat(const NxQuat& q);
    NxQuat ToQuat() const;
};

struct NxMat34
{
    NxMat33 M;
    NxVec3 t;

    NxVec3 Multiply(const NxVec3& v) const { return M.Multiply(v) + t; }
    NxVec3 MultiplyByInverse(const NxVec3& v) const { return M.MultiplyByTranspose(v - t); }
    // 8296aa68
    NxMat34 operator*(const NxMat34& other) const { return {M * other.M, Multiply(other.t)}; }
    // the other pose seen from this one.
    NxMat34 InverseTimes(const NxMat34& other) const { return {M.Transposed() * other.M, MultiplyByInverse(other.t)}; }
};

// extents are half sides.
struct NxBox
{
    NxVec3 center;
    NxVec3 extents;
    NxMat33 rot;
};

inline void NxMat33::FromQuat(const NxQuat& q)
{
    m[0][0] = 1.0f - 2.0f * q.y * q.y - 2.0f * q.z * q.z;
    m[0][1] = 2.0f * q.x * q.y - 2.0f * q.z * q.w;
    m[0][2] = 2.0f * q.x * q.z + 2.0f * q.y * q.w;
    m[1][0] = 2.0f * q.x * q.y + 2.0f * q.z * q.w;
    m[1][1] = 1.0f - 2.0f * q.x * q.x - 2.0f * q.z * q.z;
    m[1][2] = 2.0f * q.y * q.z - 2.0f * q.x * q.w;
    m[2][0] = 2.0f * q.x * q.z - 2.0f * q.y * q.w;
    m[2][1] = 2.0f * q.y * q.z + 2.0f * q.x * q.w;
    m[2][2] = 1.0f - 2.0f * q.x * q.x - 2.0f * q.y * q.y;
}

inline NxQuat NxMat33::ToQuat() const
{
    NxQuat q;
    const NxReal trace = m[0][0] + m[1][1] + m[2][2];
    if (!(trace < 0.0f))
    {
        NxReal s = std::sqrt(trace + 1.0f);
        q.w = 0.5f * s;
        s = 0.5f / s;
        q.x = (m[2][1] - m[1][2]) * s;
        q.y = (m[0][2] - m[2][0]) * s;
        q.z = (m[1][0] - m[0][1]) * s;
        return q;
    }
    int largest = 0;
    if (m[1][1] > m[0][0])
        largest = 1;
    if (m[2][2] > m[largest][largest])
        largest = 2;
    if (largest == 0)
    {
        NxReal s = std::sqrt(m[0][0] - (m[1][1] + m[2][2]) + 1.0f);
        q.x = 0.5f * s;
        s = 0.5f / s;
        q.y = (m[0][1] + m[1][0]) * s;
        q.z = (m[2][0] + m[0][2]) * s;
        q.w = (m[2][1] - m[1][2]) * s;
    }
    else if (largest == 1)
    {
        NxReal s = std::sqrt(m[1][1] - (m[2][2] + m[0][0]) + 1.0f);
        q.y = 0.5f * s;
        s = 0.5f / s;
        q.z = (m[1][2] + m[2][1]) * s;
        q.x = (m[0][1] + m[1][0]) * s;
        q.w = (m[0][2] - m[2][0]) * s;
    }
    else
    {
        NxReal s = std::sqrt(m[2][2] - (m[0][0] + m[1][1]) + 1.0f);
        q.z = 0.5f * s;
        s = 0.5f / s;
        q.x = (m[2][0] + m[0][2]) * s;
        q.y = (m[1][2] + m[2][1]) * s;
        q.w = (m[1][0] - m[0][1]) * s;
    }
    return q;
}

// two unit vectors that are perpendicular to a unit normal and to each other.
void NxNormalToTangents(const NxVec3& normal, NxVec3& tangent1, NxVec3& tangent2);

struct NxTriangle
{
    NxVec3 verts[3];
};
