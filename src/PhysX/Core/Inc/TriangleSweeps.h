// moving spheres and capsules against triangles.
#pragma once

#include "NxBoxUtil.h"

struct SweptTriangle
{
    NxVec3 Corners[3];

    NxVec3 GetCross() const { return (Corners[1] - Corners[0]).Cross(Corners[2] - Corners[0]); }
};

struct TriangleSweepHit
{
    NxReal t = 0.0f;                                    // the part of the motion
    NxVec3 Point;
    NxVec3 Normal;
    u32 Triangle = 0;
};

// the motion is direction * distance. only the front of a triangle is hit.
bool SweepSphereTriangles(const SweptTriangle* triangles, u32 count, const NxSphere& sphere, const NxVec3& direction, NxReal distance,
                          TriangleSweepHit& hit);
bool SweepCapsuleTriangles(const SweptTriangle* triangles, u32 count, const NxCapsule& capsule, const NxVec3& motion, TriangleSweepHit& hit);
// what the triangles cover on the way from -axis to axis, seven triangles for each that faces the direction. sources gets where each is from.
constexpr u32 EXTRUDED_TRIANGLES = 7;
u32 ExtrudeTriangles(const SweptTriangle* triangles, u32 count, const NxVec3& axis, const NxVec3& direction, SweptTriangle* extruded,
                     u32* sources);
// the box stands at the origin along the axes and its motion is in its own frame. corners are those of the box.
bool SweepBoxTriangle(const SweptTriangle& triangle, const NxVec3& extents, const NxVec3 (&corners)[8], const NxVec3& motion, TriangleSweepHit& hit);
