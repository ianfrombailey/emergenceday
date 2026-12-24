// finds equal points, and makes lists of the different ones.
#pragma once

#include "NxMath.h"

#include <vector>

struct WeldedPoints
{
    std::vector<NxVec3> Points;     // sorted by z, then y, then x
    std::vector<u32> Remap;         // the new number of each old point
};

// compares the bits, so it also works for triples of numbers.
WeldedPoints WeldPoints(const NxVec3* points, u32 count);
