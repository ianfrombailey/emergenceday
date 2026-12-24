#include "PxcMath.h"

static PxcVec3 Normalized(const PxcVec3& v)
{
    return PxcScale(v, 1.0f / std::sqrt(v.z * v.z + (v.x * v.x + v.y * v.y)));
}

// 82a7a868
void PxcTangents(const PxcVec3& normal, PxcVec3& first, PxcVec3& second)
{
    if (std::fabs(normal.z) > 0.707106769f)
    {
        const float lengthSq = normal.y * normal.y + normal.z * normal.z;
        const float inverse = 1.0f / std::sqrt(lengthSq);
        first = {0.0f, -(inverse * normal.z), normal.y * inverse};
        second = {inverse * lengthSq, -(normal.x * first.z), normal.x * first.y};
    }
    else
    {
        const float lengthSq = normal.y * normal.y + normal.x * normal.x;
        const float inverse = 1.0f / std::sqrt(lengthSq);
        first = {-(normal.y * inverse), normal.x * inverse, 0.0f};
        second = {-(normal.z * first.y), first.x * normal.z, inverse * lengthSq};
    }
    first = Normalized(first);
    second = Normalized(second);
}

// 82a8a8f8
PxcQuat PxcQuatFromNormal(const PxcVec3& normal)
{
    if (normal.x > 0.9999)
        return {0.0f, 0.0f, 0.0f, 1.0f};
    if (normal.x < -0.9999)
        return {0.0f, 1.0f, 0.0f, 0.0f};
    const float length = std::sqrt(normal.y * normal.y + normal.z * normal.z);
    const float inverse = 1.0f / length;
    const PxcVec3 axis = {inverse * 0.0f, -normal.z * inverse, normal.y * inverse};
    float sine = length;
    if (sine > 1.0f)
        sine = 1.0f;
    else if (sine < -1.0f)
        sine = -1.0f;
    float angle = std::asin(sine);
    if (normal.x < 0.0f)
        angle = 3.141592741f - angle;
    const float half = angle * 0.5f;
    const float s = std::sin(half);
    return {s * axis.x, s * axis.y, s * axis.z, std::cos(half)};
}

// 82a6d8a0
float PxcMat44::Cofactor(u32 row, u32 column) const
{
    const float *a = m[(row + 1) & 3], *b = m[(row + 2) & 3], *c = m[(row + 3) & 3];
    const u32 x = (column + 1) & 3, y = (column + 2) & 3, z = (column + 3) & 3;
    const float determinant = (a[x] * b[y] * c[z] + a[y] * b[z] * c[x] + a[z] * b[x] * c[y]) - (a[z] * b[y] * c[x] + a[y] * b[x] * c[z] + a[x] * b[z] * c[y]);
    return (row + column) & 1 ? -determinant : determinant;
}

// 82a6d9a8
void PxcMat44::Invert()
{
    const float determinant = m[0][0] * Cofactor(0, 0) + m[0][1] * Cofactor(0, 1) + m[0][2] * Cofactor(0, 2) + m[0][3] * Cofactor(0, 3);
    if (std::fabs(determinant) < 1e-7f)
        return;
    const float inverse = 1.0f / determinant;
    PxcMat44 result;
    for (u32 row = 0; row < 4; ++row)
    {
        for (u32 column = 0; column < 4; ++column)
            result.m[column][row] = Cofactor(row, column) * inverse;
    }
    *this = result;
}
