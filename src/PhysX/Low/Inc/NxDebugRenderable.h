// lines, points and triangles the sdk collects for debug drawing.
#pragma once

#include "NxArray.h"

struct NxDebugPoint
{
    NxVec3 p;
    NxU32 color;
};

struct NxDebugLine
{
    NxVec3 p0;
    NxVec3 p1;
    NxU32 color;
};

class NxDebugRenderable
{
public:
    void AddLine(const NxVec3& p0, const NxVec3& p1, NxU32 color);
    void AddArrow(const NxVec3& position, const NxVec3& direction, NxReal length, NxReal scale, NxU32 color);

    NxArray<NxDebugPoint> Points;
    NxArray<NxDebugLine> Lines;
};
