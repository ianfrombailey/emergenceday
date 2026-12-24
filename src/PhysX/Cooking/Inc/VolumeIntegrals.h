// mass, center and inertia of a closed triangle mesh, after mirtich's polyhedral mass properties.
#pragma once

#include "NxMath.h"
#include "NxMeshDescs.h"

struct NxSimpleTriangleMesh
{
    u32 numVertices = 0;
    u32 numTriangles = 0;
    u32 pointStrideBytes = 0;
    u32 triangleStrideBytes = 0;
    const void* points = nullptr;
    const void* triangles = nullptr;
    u32 flags = 0;
};

struct NxIntegrals
{
    NxVec3 COM;
    f64 mass = 0.0;
    f64 inertiaTensor[3][3]; // around the origin
    f64 COMInertiaTensor[3][3];
};

bool NxComputeVolumeIntegrals(const NxSimpleTriangleMesh& mesh, NxReal density, NxIntegrals& integrals);
