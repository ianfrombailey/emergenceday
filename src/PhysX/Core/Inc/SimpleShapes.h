// the shapes without a mesh. numbers are console offsets.
#pragma once

#include "ConvexHull.h"
#include "ShapeQueries.h"
#include "ShapeSim.h"

struct NxRaycastHit;

// the release and the memory, the same in every type.
template<class Derived, class Interface>
class SingleShapeSim : public ShapeOf<Interface>
{
public:
    using ShapeOf<Interface>::ShapeOf;

    void DeleteThis() override
    {
        this->Dispose();
        delete static_cast<Derived*>(this);
    }

    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0); }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }
};

class SphereShapeSim final : public SingleShapeSim<SphereShapeSim, SphereShape>
{
public:
    SphereShapeSim(const SphereCoreDesc& desc, Scene* scene, u32 id);

    void SetRadius(NxReal radius) override;
    NxReal GetRadius() const override { return Radius; }
    void GetWorldSphere(NxSphere& sphere) const override { sphere = GetSphere(); }
    void GetLocalBounds(NxBounds3& bounds) override;
    void ComputeWorldBounds(NxBounds3& bounds) override;
    NxSphere GetLocalSphere() const override { return {{}, Radius}; }
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;
    void Visualize(NxDebugRenderable& renderable) override;

    NxSphere GetSphere() const { return {GetWorldPose().t, Radius}; }

    NxReal Radius;                                      // 14c
};

// the corners and faces of a box in its own frame.
class BoxHull final : public ConvexHull
{
public:
    void Set(const NxVec3& extents);

    const NxVec3& GetCenter() const override;
    u32 GetCornerCount() const override { return 8; }                               // 828f8788
    const NxVec3* GetCorners() const override { return Corners; }                   // 829ea170
    u32 GetPolygonCount() const override { return 6; }                              // 82aa0168
    HullPolygon GetPolygon(u32 index) const override { return Polygons[index]; }     // 829ea178
    u32 GetEdgeCount() const override { return 12; }                                // 82aa0190
    u32 SelectPolygon(const NxVec3& direction, const NxMat33* toWorld) const override;
    u32 SelectPolygonOrEdge(const NxVec3& direction, const NxMat33* toWorld, u32* isEdge) const override;
    void Project(VisitedSet& visited, NxReal& minimum, NxReal& maximum, const NxVec3& direction, const NxMat34& toWorld) const override;
    void GetSphere(NxSphere& sphere) const override;

    NxVec3 Extents;                                     // 150
    NxVec3 Corners[8];                                  // 15c
    HullPolygon Polygons[6];                            // 1bc
};

class BoxShapeSim final : public SingleShapeSim<BoxShapeSim, BoxShape>
{
public:
    BoxShapeSim(const BoxCoreDesc& desc, Scene* scene, u32 id);

    void SetDimensions(const NxVec3& dimensions) override;
    NxVec3 GetDimensions() const override { return Hull.Extents; }                  // 829ea0d8
    void GetWorldSphere(NxSphere& sphere) const override;
    void GetLocalBounds(NxBounds3& bounds) override;
    void ComputeWorldBounds(NxBounds3& bounds) override;
    NxSphere GetLocalSphere() const override;
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;
    void Visualize(NxDebugRenderable& renderable) override;

    NxBox GetBox() const;
    // the signs pick the corner.
    NxVec3 GetWorldCorner(s32 x, s32 y, s32 z) const;

    BoxHull Hull;                                       // 14c
};

class CapsuleShapeSim final : public SingleShapeSim<CapsuleShapeSim, CapsuleShape>
{
public:
    CapsuleShapeSim(const CapsuleCoreDesc& desc, Scene* scene, u32 id);

    void SetRadius(NxReal radius) override;
    void SetHeight(NxReal height) override;
    NxReal GetRadius() const override { return Radius; }
    NxReal GetHeight() const override { return HalfHeight * 2.0f; }                 // 829e7da8
    u32 GetCapsuleFlags() const override { return CapsuleFlags; }                   // 829e7dc0
    void SetCapsuleFlags(u32 flags) { CapsuleFlags = flags; }                       // 829e7da0
    void GetWorldCapsule(NxCapsule& capsule) const override { capsule = GetCapsule(); }
    void GetWorldSphere(NxSphere& sphere) const override;
    void GetLocalBounds(NxBounds3& bounds) override;
    void ComputeWorldBounds(NxBounds3& bounds) override;
    NxSphere GetLocalSphere() const override { return {{}, HalfHeight + Radius}; }  // 829e7e68
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;
    void Visualize(NxDebugRenderable& renderable) override;

    // p0 is the end below, the y axis is the axis.
    NxCapsule GetCapsule() const;

    NxReal Radius;                                      // 14c
    NxReal HalfHeight;                                  // 150
    u32 CapsuleFlags;                                   // 154
};

class PlaneShapeSim final : public SingleShapeSim<PlaneShapeSim, PlaneShape>
{
public:
    enum Axis : u32 { AXIS_X, AXIS_Y, AXIS_Z, AXIS_NONE };

    PlaneShapeSim(const PlaneCoreDesc& desc, Scene* scene, u32 id);

    NxPlane GetPlane() const override { return Plane; }                             // 829eea28
    void SetPlane(const NxPlane& plane) override;
    void GetWorldSphere(NxSphere& sphere) const override { sphere = {{}, NX_MAX_REAL}; }    // 829eeb60
    void GetLocalBounds(NxBounds3& bounds) override { bounds = GetBounds(); }       // 829eeb88
    void ComputeWorldBounds(NxBounds3& bounds) override;
    NxSphere GetLocalSphere() const override { return {{}, NX_MAX_REAL}; }
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;
    void Visualize(NxDebugRenderable& renderable) override;

    NxPlane Plane;                                      // 14c
    NxVec3 Tangents[2];                                 // 15c
    Axis MainAxis = AXIS_NONE;                          // 174: the axis of the world that the normal runs along

private:
    PxdAtomPose GetFixedPose() const override;
    void SetEquation(const NxPlane& plane);
};

// 82a1d470
bool PlaneTouchesBox(const PlaneShapeSim& plane, const BoxShapeSim& box);
