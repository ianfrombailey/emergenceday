// distances and crossings of simple shapes.
#pragma once

#include "UnMath.h"

// the points of two segments that are closest to each other
void SegmentDistToSegment(FVector startA, FVector endA, FVector startB, FVector endB, FVector& outA, FVector& outB); // 8238c550
// where a line enters a sphere, or the point of the sphere that is closest to the line
void SphereDistToLine(FVector origin, FLOAT radius, FVector lineOrigin, FVector lineDirection, FVector& outPoint); // 8238c798
