// distances between segments, boxes and triangles, and where on them the closest points are.
#pragma once

#include "PxcOverlap.h"

// squared distance of two segments given as origin and direction, s and t in 0..1 tell where.
float PxcDistanceSegmentSegmentSquared(const PxcVec3& originA, const PxcVec3& directionA, const PxcVec3& originB, const PxcVec3& directionB, float* s, float* t);
// squared distance of a point to a box. closest is in the space of the box.
float PxcDistancePointBoxSquared(const PxcVec3& point, const PxcOrientedBox& box, PxcVec3* closest);
// squared distance of the line origin + t * direction to a box.
float PxcDistanceLineBoxSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcOrientedBox& box, float* t, PxcVec3* closest);
float PxcDistanceSegmentBoxSquared(const PxcVec3& start, const PxcVec3& end, const PxcOrientedBox& box, float* t, PxcVec3* closest);
// where a ray enters and leaves bounds. returns the side it enters through, 0..2 for min, 3..5 for max, -1 for a miss.
s32 PxcRayBounds(const PxcVec3& min, const PxcVec3& max, const PxcVec3& origin, const PxcVec3& direction, float& enter, float& leave);
// moves the edge along direction until it meets the segment. point is where they meet, on the edge as it is now.
bool PxcSweepEdgeSegment(const PxcVec3& edge0, const PxcVec3& edge1, const PxcVec3& direction, const PxcVec3& start, const PxcVec3& end, float& t, PxcVec3& point);

// the closest point is a + edge0 * u + edge1 * v.
float PxcDistancePointTriangleSquared(const PxcVec3& point, const PxcVec3& a, const PxcVec3& edge0, const PxcVec3& edge1, float* u, float* v);
// squared distance of the segment origin + direction * s to a triangle.
float PxcDistanceSegmentTriangleSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& a, const PxcVec3& edge0, const PxcVec3& edge1, float* s, float* u, float* v);
// where a ray meets a triangle. cull ignores the back side.
bool PxcRayTriangle(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, float& t, float& u, float& v, bool cull);
