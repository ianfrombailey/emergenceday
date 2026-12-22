// overlap tests and small geometry the collision code shares.
#pragma once

#include "PxcMath.h"

struct PxcSegment
{
    PxcVec3 Start;  // 0
    PxcVec3 End;    // c
};

struct PxcOrientedBox
{
    PxcMat34 Pose;    // 0
    PxcVec3 Extents;  // 30
};

bool PxcSphereTouchesBounds(const PxcVec3& center, float radius, const PxcVec3& min, const PxcVec3& max);
bool PxcSegmentTouchesBounds(const PxcSegment& segment, const PxcVec3& min, const PxcVec3& max);
// the point of the line a + s * directionA where it meets the line b + t * directionB, both in one plane.
PxcVec3 PxcIntersectLines(const PxcVec3& a, const PxcVec3& directionA, const PxcVec3& b, const PxcVec3& directionB);
// half the size of the axis aligned bounds of a box.
PxcVec3 PxcBoxHalfSize(const PxcOrientedBox& box);
