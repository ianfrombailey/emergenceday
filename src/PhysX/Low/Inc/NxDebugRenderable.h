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

struct NxDebugTriangle
{
    NxVec3 p0;
    NxVec3 p1;
    NxVec3 p2;
    NxU32 color;
};

struct NxDebugRenderableData
{
    NxU32 pointCount = 0;
    NxU32 lineCount = 0;
    NxU32 triangleCount = 0;
    const NxDebugPoint* points = nullptr;
    const NxDebugLine* lines = nullptr;
    const NxDebugTriangle* triangles = nullptr;
};

class NxDebugRenderable
{
public:
    void Append(const NxDebugRenderableData& data);
    void AddPoint(const NxVec3& p, NxU32 color) { Points.PushBack({p, color}); }     // 82973b08
    void AddTriangle(const NxVec3& p0, const NxVec3& p1, const NxVec3& p2, NxU32 color);
    // the edges, with the axes from the centre when asked for.
    void AddBox(const NxBox& box, NxU32 color, bool axes);
    void AddBounds(const NxBounds3& bounds, NxU32 color, bool axes);
    void AddLine(const NxVec3& p0, const NxVec3& p1, NxU32 color);
    // in the xy plane of the frame, or only half of it.
    void AddCircle(u32 segments, const NxMat34& frame, NxU32 color, NxReal radius, bool half);
    void AddArrow(const NxVec3& position, const NxVec3& direction, NxReal length, NxReal scale, NxU32 color);

    // an arrow along each column of the rotation. colors holds three values, null draws in black.
    void AddBasis(const NxVec3& position, const NxMat33& rotation, const NxVec3& lengths, NxReal scale, const NxU32* colors);

    // 82973ab8
    void Clear()
    {
        Points.Truncate(0);
        Lines.Truncate(0);
        Triangles.Truncate(0);
    }

    NxArray<NxDebugPoint> Points;
    NxArray<NxDebugLine> Lines;
    NxArray<NxDebugTriangle> Triangles;
};
