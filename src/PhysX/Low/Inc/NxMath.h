// vector, quaternion and matrix types of the physx 2.5 sdk interface.
#pragma once

#include "Decomp.h"

#include <cmath>

using NxReal = f32;
using NxU8 = u8;
using NxU32 = u32;

constexpr NxReal NX_MAX_REAL = 3.402823466e+38f;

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

struct NxPlane
{
    NxVec3 normal;
    NxReal d = 0.0f;

    NxPlane() = default;
    NxPlane(const NxVec3& point, const NxVec3& inNormal) : normal(inNormal), d(-inNormal.Dot(point)) {}
};

struct NxQuat
{
    NxReal x = 0.0f;
    NxReal y = 0.0f;
    NxReal z = 0.0f;
    NxReal w = 1.0f;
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
    void FromQuat(const NxQuat& q);
    NxQuat ToQuat() const;
};

struct NxMat34
{
    NxMat33 M;
    NxVec3 t;

    NxVec3 Multiply(const NxVec3& v) const { return M.Multiply(v) + t; }
    NxVec3 MultiplyByInverse(const NxVec3& v) const { return M.MultiplyByTranspose(v - t); }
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
