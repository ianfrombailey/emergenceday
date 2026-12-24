// what the cooking makes a mesh from.
#pragma once

#include "NxMath.h"

enum NxMeshFlags : u32
{
    NX_MF_FLIPNORMALS = 1,
    NX_MF_16_BIT_INDICES = 2,
    NX_MF_HARDWARE_MESH = 4,
};

enum NxConvexFlags : u32
{
    NX_CF_FLIPNORMALS = 1,
    NX_CF_16_BIT_INDICES = 2,
    NX_CF_COMPUTE_CONVEX = 4,
    NX_CF_INFLATE_CONVEX = 8,
    NX_CF_USE_UNCOMPRESSED_NORMALS = 0x20,
};

struct NxPMap;

struct NxTriangleMeshDesc
{
    u32 numVertices = 0;
    u32 numTriangles = 0;
    u32 pointStrideBytes = 0;
    u32 triangleStrideBytes = 0;
    const void* points = nullptr;
    const void* triangles = nullptr;
    u32 flags = 0;
    u32 materialIndexStride = 0;
    const void* materialIndices = nullptr;
    u32 heightFieldVerticalAxis = 0xff;
    NxReal heightFieldVerticalExtent = 0.0f;
    const NxPMap* pmap = nullptr;                       // 2c
    NxReal convexEdgeThreshold = 0.0f;
};

struct NxHeightFieldDesc
{
    static constexpr u32 FORMAT_S16_TM = 1;

    u32 nbRows = 0;                                     // 00
    u32 nbColumns = 0;                                  // 04
    u32 format = FORMAT_S16_TM;                         // 08
    u32 sampleStride = 0;                               // 0c
    const void* samples = nullptr;                      // 10
    NxReal verticalExtent = 0.0f;                       // 14
    NxReal convexEdgeThreshold = 0.0f;                  // 18
    u32 flags = 0;                                      // 1c

    bool isValid() const;
};

struct NxConvexMeshDesc
{
    u32 numVertices = 0;                                // 00
    u32 numTriangles = 0;                               // 04
    u32 pointStrideBytes = 0;                           // 08
    u32 triangleStrideBytes = 0;                        // 0c
    const void* points = nullptr;                       // 10
    const void* triangles = nullptr;                    // 14
    u32 flags = 0;                                      // 18
};
