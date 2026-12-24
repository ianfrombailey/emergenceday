// a point of a cloth that moves past the shapes, all in the space of the shape. numbers are console offsets.
#pragma once

#include "PxcContact.h"
#include "PxcMath.h"

struct PxcMovingPoint
{
    PxcVec3 Start = {};           // 0, pushed out of the shapes it is in
    PxcVec3 End = {};             // c
    float Radius = 0.0f;          // 18
    u8 Fixed = 0;                 // 1c
    PxcVec3 Position = {};        // 20
    PxcVec3 Normal = {};          // 2c
    // 0..1 is when the point meets a shape, below 0 it only is close to one. from 1 up it began inside of that many.
    float Time = -3.40282347e+38f;  // 38
    const void* Shape = nullptr;  // 3c

    void PushOut(const PxcVec3& position, const PxcVec3& normal, const void* shape);
    // both keep the better one of the old and the new contact and tell whether it is the new one.
    bool TryHit(float time, const PxcVec3& normal, const void* shape);
    bool TryNear(float distance, const PxcVec3& position, const PxcVec3& normal, const void* shape);
    PxcVec3 At(float time) const;
};

// the triangles of a mesh or a height field that touch bounds. the list belongs to the source.
class PxcTriangleSource
{
public:
    virtual bool FindTriangles(const PxcVec3& min, const PxcVec3& max, const u32*& triangles, u32& count) const = 0;
    virtual void GetTriangle(u32 triangle, PxcVec3 (&corners)[3]) const = 0;

protected:
    ~PxcTriangleSource() = default;
};

// each is true when the point has a new contact with the shape.
bool PxcMovePointPlane(PxcMovingPoint& point, const PxcVec3& normal, float d, const void* shape);
bool PxcMovePointSphere(PxcMovingPoint& point, float radius, const void* shape);
bool PxcMovePointBox(PxcMovingPoint& point, const PxcVec3& extents, const void* shape);
// the axis of the capsule is y.
bool PxcMovePointCapsule(PxcMovingPoint& point, float radius, float height, const void* shape);
bool PxcMovePointConvex(PxcMovingPoint& point, const PxcConvexMesh& mesh, const void* shape);
bool PxcMovePointMesh(PxcMovingPoint& point, const PxcVec3* vertices, const u32* indices, const PxcTriangleSource& source, const void* shape);
bool PxcMovePointHeightField(PxcMovingPoint& point, const PxcTriangleSource& source, const void* shape);

// the smallest root of a * t * t + b * t + c in low..high.
bool PxcFirstRoot(float a, float b, float c, float low, float high, float& root);
PxcVec3 PxcClosestOnTriangle(const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, const PxcVec3& point);
// whether the point is above or below the triangle.
bool PxcIsOverTriangle(const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, const PxcVec3& point);
// where a line meets a triangle from either side. time may be negative or above 1.
bool PxcLineTriangle(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, PxcVec3& position, float& time);
// when a sphere that moves from start to end touches the edge a, b between its ends, and where on the edge.
bool PxcSweepSphereEdge(const PxcVec3& start, const PxcVec3& end, float radius, const PxcVec3& a, const PxcVec3& b, float& time, PxcVec3& closest);

// the place on the surface for a point with a radius that is inside of a shape. false when it is outside.
bool PxcPushOutOfPlane(const PxcVec3& point, float radius, const PxcVec3& normal, float d, PxcVec3& position, PxcVec3& away);
bool PxcPushOutOfSphere(const PxcVec3& point, float radius, float sphereRadius, PxcVec3& position, PxcVec3& away);
bool PxcPushOutOfBox(const PxcVec3& point, float radius, const PxcVec3& extents, PxcVec3& position, PxcVec3& away);
bool PxcPushOutOfCapsule(const PxcVec3& point, float radius, float capsuleRadius, float height, PxcVec3& position, PxcVec3& away);
bool PxcPushOutOfConvex(const PxcVec3& point, float radius, const PxcConvexMesh& mesh, PxcVec3& position, PxcVec3& away);
// a weighted push from all triangles nearby.
bool PxcPushOutOfMesh(const PxcVec3& point, float radius, const PxcVec3* vertices, const u32* indices, const PxcTriangleSource& source, PxcVec3& position, PxcVec3& away);

enum PxcPointShapeType : s32
{
    PXC_POINT_PLANE = 0,
    PXC_POINT_SPHERE = 1,
    PXC_POINT_BOX = 2,
    PXC_POINT_CAPSULE = 3,
    PXC_POINT_CONVEX = 5,
    PXC_POINT_MESH = 6,
    PXC_POINT_HEIGHTFIELD = 7,
};

// what a cloth has to know of a shape of the simulation. only the members of its type are used.
struct PxcPointShape
{
    s32 Type = PXC_POINT_PLANE;
    PxcMat34 World = PxcMat34::Identity();     // now, a plane has its equation in the world and ignores both
    PxcMat34 Previous = PxcMat34::Identity();  // before the step
    PxcVec3 Min = {};                          // local bounds
    PxcVec3 Max = {};
    PxcVec3 WorldMin = {};                     // bounds in the world now
    PxcVec3 WorldMax = {};
    PxcVec3 Normal = {};                       // plane
    float Distance = 0.0f;
    float Radius = 0.0f;                       // sphere and capsule
    float Height = 0.0f;
    PxcVec3 Extents = {};                      // box
    const PxcConvexMesh* Convex = nullptr;
    const PxcVec3* Vertices = nullptr;         // mesh
    const u32* Indices = nullptr;
    const PxcTriangleSource* Triangles = nullptr;  // mesh and height field
    const void* Shape = nullptr;               // the contact gets this
};

// the point in world space. true when it has a new contact.
bool PxcMovePoint(PxcMovingPoint& point, const PxcPointShape& shape);
bool PxcPushPointOut(const PxcVec3& point, float radius, const PxcPointShape& shape, PxcVec3& position, PxcVec3& away);
