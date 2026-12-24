// contact generation for the simple shape pairs. the lower shape type is always the first one.
#pragma once

#include "PxcFoundation.h"

class PxcHeightField;
class PxcContactCache;

namespace Opcode
{
class HybridModel;
struct IndexedTriangle;
}
struct NxVec3;
struct PxcPolygon;

// where the search for the furthest vertex of a hull starts, by direction. both maps have six sides of Size * Size.
struct PxcHullCubeMap
{
    u32 Size = 0;                  // 0
    const u8* Furthest = nullptr;  // 8, a vertex along the direction
    const u8* Nearest = nullptr;   // c, one against it
};

// the vertices each vertex shares an edge with.
struct PxcHullNeighbours
{
    struct Range
    {
        u16 Count;   // 0
        u16 Offset;  // 2
    };

    const Range* Ranges = nullptr;  // 8
    const u8* Vertices = nullptr;   // c
};

// what the contact code reads of a convex shape. a mesh is an InternalTriangleMesh.
struct PxcConvexMesh
{
    const Opcode::HybridModel* Model = nullptr;             // 4
    const Opcode::IndexedTriangle* Triangles = nullptr;     // 8: 4, in the hull
    const NxVec3* Vertices = nullptr;                       // 8: c
    u32 VertexCount = 0;                                    // 8: 8
    PxcVec3 Min = {};                                       // 10
    PxcVec3 Max = {};                                       // 1c
    PxcVec3 Center = {};                                    // 8: 14
    u32 PolygonCount = 0;                                   // 8: 20
    const PxcPolygon* Polygons = nullptr;                   // 8: 24
    u32 EdgeCount = 0;                                      // 8: 30
    const u8 (*EdgeVertices)[2] = nullptr;                  // 8: 34
    const PxcVec3* EdgeNormals = nullptr;                   // 8: 38
    const u8 (*EdgePolygons)[2] = nullptr;                  // 8: 40, through the edges at 8: 3c
    const PxcHullCubeMap* CubeMap = nullptr;                // c, only there for many vertices
    const PxcHullNeighbours* Neighbours = nullptr;          // 8, second word
};

// size of a shape as the contact code gets it: radius, half height along x, or the half extents of a box.
struct PxcGeometry
{
    PxcVec3 Extents;                            // 8, one storage with the two pointers below on the console
    const void* Mesh = nullptr;                 // 8, mesh and convex
    const PxcHeightField* HeightField = nullptr;  // 8
    u8 MeshFlag = 0;                            // 4
};

// what the last test of a pair found, kept in its contact manager.
struct PxcPairCache
{
    PxcTransform RelativePose = {};  // 0, the first solid in the space of the second one
    PxcVec3 Axis = {};               // 1c, the direction that kept two solids apart
    s16 Feature = -1;                // 28, the face of the first solid
    s16 FaceB = -1;                  // 2a
    bool ReferenceIsA = false;       // 2c, whose face gives the normal
    u8 LastAxis = 0;                 // 30, box against box: the face of the last contact plus one. other solids: whether they touched

    // 82a75c40
    void Reset()
    {
        Feature = -1;
        LastAxis = 0;
        Axis = {};
    }
};

struct PxcContactParams
{
    PxcContactCache* Cache = nullptr;    // 0, scratch memory of the thread
    PxcPairCache* PairCache = nullptr;   // 4
};

class PxcContactBuffer
{
public:
    virtual void Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 featureA, u32 featureB) = 0;

protected:
    ~PxcContactBuffer() = default;
};

bool PxcContactSphereSphere(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSpherePlane(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactPlaneCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactPlaneBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactBoxBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactPlaneConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactPlaneMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactBoxConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactConvexConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactBoxMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactConvexMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactBoxHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactConvexHeightField(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});

// squared distance of a point to origin + t * direction with t in 0..1.
float PxcDistancePointSegmentSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& point, float* t);

using PxcContactMethod = bool (*)(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                                  const PxcContactParams& params);
// the test for two shape types, low is the smaller one. null when the pair can not touch.
PxcContactMethod PxcGetContactMethod(s32 low, s32 high);
