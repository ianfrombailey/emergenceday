// makes a closed triangle hull around a cloud of points.
#pragma once

#include "NxMath.h"

enum HullFlag : u32
{
    HULL_TRIANGLES = 1,
    HULL_REVERSE_ORDER = 2,
    HULL_SKIN_WIDTH = 4,
};

struct HullDesc
{
    u32 Flags = HULL_TRIANGLES;         // 00
    u32 VertexCount = 0;                // 04
    const void* Vertices = nullptr;     // 08
    u32 VertexStride = 0;               // 0c
    NxReal NormalEpsilon = 0.001f;      // 10: how close two points may be, for a cloud scaled to size 1
    NxReal SkinWidth = 0.01f;           // 14
    u32 MaxVertices = 0x1000;           // 18
};

struct HullResult
{
    bool Polygons = true;               // 00: the indices are faces with a count in front, not triangles
    u32 VertexCount = 0;                // 04
    NxVec3* Vertices = nullptr;         // 08
    u32 FaceCount = 0;                  // 0c
    u32 IndexCount = 0;                 // 10
    u32* Indices = nullptr;             // 14
};

bool CreateConvexHull(const HullDesc& desc, HullResult& result);    // 828ff5d8
void ReleaseHullResult(HullResult& result);                         // 828fea30
