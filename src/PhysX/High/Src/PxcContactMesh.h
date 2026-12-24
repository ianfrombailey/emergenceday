// what the contact tests against convex shapes and meshes share.
#pragma once

#include "PxcContact.h"
#include "PxcContactCache.h"
#include "PxcMath.h"
#include "TriangleMesh.h"

#include <cmath>

struct PxcTriangle
{
    PxcVec3 A, B, C;
};

inline PxcVec3 ToPxc(const NxVec3& v)
{
    return {v.x, v.y, v.z};
}

inline PxcVec3 ToWorld(const PxcTransform& pose, const PxcVec3& point)
{
    return PxcAdd(pose.p, PxcRotate(pose.q, point));
}

inline PxcVec3 ToLocal(const PxcTransform& pose, const PxcVec3& point)
{
    return PxcRotate(PxcConjugate(pose.q), PxcSub(point, pose.p));
}

inline PxcTriangle GetTriangle(const Opcode::IndexedTriangle* triangles, const NxVec3* vertices, u32 index)
{
    const u32* const v = triangles[index].Vertex;
    return {ToPxc(vertices[v[0]]), ToPxc(vertices[v[1]]), ToPxc(vertices[v[2]])};
}

inline PxcVec3 NormalizeOrZero(const PxcVec3& v)
{
    const float lengthSq = PxcDot(v, v);
    return lengthSq > 0.0f ? PxcScale(v, 1.0f / std::sqrt(lengthSq)) : PxcVec3{0.0f, 0.0f, 0.0f};
}

struct TrianglePlane
{
    PxcVec3 Normal;
    float Distance;

    // 82a8dcb0
    TrianglePlane(const PxcVec3& a, const PxcVec3& b, const PxcVec3& c) : Normal(NormalizeOrZero(PxcCross(PxcSub(b, a), PxcSub(c, a)))), Distance(-PxcDot(Normal, a)) {}
    float At(const PxcVec3& point) const { return PxcDot(Normal, point) + Distance; }
};

// 82a8b2f0: the distance to a plane whose normal may have any length. far away for a plane without a normal.
inline float DistanceToPlane(const PxcVec3& normal, float distance, const PxcVec3& point)
{
    const float lengthSq = PxcDot(normal, normal);
    if (std::fabs(lengthSq) <= 1.1920929e-07f)
        return 3.4028235e+38f;
    const float height = PxcDot(point, normal) + distance;
    return std::fabs(lengthSq - 1.0f) > 1.1920929e-07f ? height / std::sqrt(lengthSq) : height;
}

// 82a8dbc8
inline Opcode::Matrix4x4 ToMatrix(const PxcTransform& pose)
{
    const PxcMat34 m = PxcMat34::From(pose);
    Opcode::Matrix4x4 world;
    const PxcVec3 rows[4] = {m.X, m.Y, m.Z, pose.p};
    for (u32 i = 0; i < 4; ++i)
    {
        world.m[i][0] = rows[i].x;
        world.m[i][1] = rows[i].y;
        world.m[i][2] = rows[i].z;
        world.m[i][3] = i == 3 ? 1.0f : 0.0f;
    }
    return world;
}
