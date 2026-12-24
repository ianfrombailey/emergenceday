// opcode: finds the triangles of a mesh model that touch a volume.
#pragma once

#include "OpcodeModel.h"

namespace Opcode
{
struct Sphere
{
    NxVec3 Center;
    NxReal Radius = 0.0f;
};

struct Segment
{
    NxVec3 P0;
    NxVec3 P1;
};

// what a collider keeps between two queries. Touched receives the triangle numbers.
struct VolumeCache
{
    IceContainer* Touched = nullptr;
    const BaseModel* Model = nullptr;
};

struct SphereCache : VolumeCache
{
    NxVec3 Center;
    NxReal FatRadiusSq = 0.0f;
    NxReal FatCoefficient = 1.1f;
};

struct Capsule : Segment
{
    NxReal Radius = 0.0f;
};

struct CapsuleCache : VolumeCache
{
    Segment Previous;
    NxReal FatRadiusSq = 0.0f;
    NxReal FatCoefficient = 1.1f;
};

// the rows of Axes are the directions of the box.
struct OrientedBox
{
    NxVec3 Center;
    NxVec3 Extents;
    NxVec3 Axes[3];

    NxVec3 ToLocal(const NxVec3& point) const
    {
        const NxVec3 d = point - Center;
        return {d.Dot(Axes[0]), d.Dot(Axes[1]), d.Dot(Axes[2])};
    }
    bool Contains(const OrientedBox& other) const;
};

struct BoxCache : VolumeCache
{
    OrientedBox Previous;
    NxReal FatCoefficient = 1.1f;
};

struct NodeBox
{
    NxVec3 Center;
    NxVec3 Extents;
};

struct BoundsCache : VolumeCache
{
    NodeBox Previous;
    NxReal FatCoefficient = 1.1f;
};

enum class NodeState
{
    Outside,
    Partial,
    Inside,
};

class VolumeCollider
{
public:
    enum Flag : u32
    {
        FIRST_CONTACT = 1,
        TEMPORAL_COHERENCE = 2,
        CONTACT = 4,
        TEMPORAL_HIT = 8,
        NO_PRIMITIVE_TESTS = 0x10,
        TEST_BOUNDS = 0x20, // the sphere's triangles are tested against its bounds, not in a model with a single node
    };

    VolumeCollider() = default;                                // 82a6d538
    VolumeCollider(const VolumeCollider&) = delete;
    VolumeCollider& operator=(const VolumeCollider&) = delete;
    virtual ~VolumeCollider() = default;                       // 82a6d588

    // a query leaves NO_PRIMITIVE_TESTS set, so the flags are given before each one.
    void SetFlags(u32 flags) { Flags = flags; }
    bool HasContact() const { return Flags & CONTACT; }
    const IceContainer* GetTouched() const { return Touched; }

protected:
    bool ContactFound() const { return (Flags & (FIRST_CONTACT | CONTACT)) == (FIRST_CONTACT | CONTACT); }
    void Touch(u32 primitive, u32 flags = CONTACT)
    {
        Flags |= flags;
        Touched->Add(primitive);
    }

    template<class Node>
    void Dump(const Node* node);
    // volume.TestNode(box, mask) tells how a box lies to the volume. mask is what is left to test in the children.
    template<class Volume, class Node>
    void Walk(Volume& volume, const Node* node, u32 mask);
    template<class Volume>
    void WalkSource(Volume& volume, const AABBTreeNode& node, u32 mask);
    template<class Volume>
    bool TestTriangle(Volume& volume, u32 triangle, bool inLeaf = false);
    // the answer for a model without a tree and for the triangle of the last query. true ends the query.
    template<class Volume>
    bool TestFirst(Volume& volume, VolumeCache& cache, bool& handled);
    template<class Volume, class Init>
    bool CollideModel(Volume& volume, VolumeCache& cache, const HybridModel* model, u32 (*mask)(const Volume&), Init init);

    u32 Flags = 0;                         // 4
    const BaseModel* CurrentModel = nullptr;  // 8
    const MeshInterface* Mesh = nullptr;   // c
    IceContainer* Touched = nullptr;       // 10
    NxVec3 CenterCoefficient;              // 14
    NxVec3 ExtentsCoefficient;             // 20
    u32 VolumeTests = 0;                   // 2c
    u32 PrimitiveTests = 0;                // 30
    IceContainer TouchedLeaves;            // 48 in the sphere and the planes
};

class SphereCollider final : public VolumeCollider
{
public:
    bool Collide(SphereCache& cache, const Sphere& sphere, const HybridModel* model, const Matrix4x4* sphereToWorld = nullptr, const Matrix4x4* modelToWorld = nullptr);
    bool Collide(SphereCache& cache, const Sphere& sphere, const AABBTreeNode* tree);

private:
    friend class VolumeCollider;
    bool Init(SphereCache& cache, const Sphere& sphere, const Matrix4x4* sphereToWorld, const Matrix4x4* modelToWorld);
    NodeState TestNode(const NodeBox& box, u32& mask) const;
    bool TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const;

    NxVec3 Center;             // 34
    NxReal RadiusSq = 0.0f;    // 40
    NxReal Radius = 0.0f;      // 44
};

// finds what is inside of up to 32 planes. a point is outside of one when Normal * point + Distance is positive.
class PlanesCollider final : public VolumeCollider
{
public:
    ~PlanesCollider() override { delete[] Planes; }
    bool Collide(VolumeCache& cache, const Plane* planes, u32 count, const HybridModel* model, const Matrix4x4* modelToWorld = nullptr);

private:
    friend class VolumeCollider;
    bool Init(VolumeCache& cache, const Plane* planes, u32 count, const Matrix4x4* modelToWorld);
    NodeState TestNode(const NodeBox& box, u32& mask) const;
    bool TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const;

    u32 NbPlanes = 0;         // 34
    Plane* Planes = nullptr;  // 38
};

// finds what a capsule touches.
class CapsuleCollider final : public VolumeCollider
{
public:
    bool Collide(CapsuleCache& cache, const Capsule& capsule, const HybridModel* model, const Matrix4x4* capsuleToWorld = nullptr, const Matrix4x4* modelToWorld = nullptr);
    bool Collide(CapsuleCache& cache, const Capsule& capsule, const AABBTreeNode* tree);

private:
    friend class VolumeCollider;
    bool Init(CapsuleCache& cache, const Capsule& capsule, const Matrix4x4* capsuleToWorld, const Matrix4x4* modelToWorld);
    NodeState TestNode(const NodeBox& box, u32& mask) const;
    bool TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const;

    Segment Line;              // 34
    NxVec3 HalfLength;         // 4c
    NxVec3 HalfLengthAbs;      // 58
    NxVec3 Center;             // 64
    NxReal Radius = 0.0f;      // 70
    NxReal RadiusSq = 0.0f;    // 74
    OrientedBox Bounds;        // 78
};

// finds what an oriented box touches.
class BoxCollider final : public VolumeCollider
{
public:
    bool Collide(BoxCache& cache, const OrientedBox& box, const HybridModel* model, const Matrix4x4* boxToWorld = nullptr, const Matrix4x4* modelToWorld = nullptr);
    bool Collide(BoxCache& cache, const OrientedBox& box, const AABBTreeNode* tree);

private:
    friend class VolumeCollider;
    bool Init(BoxCache& cache, const OrientedBox& box, const Matrix4x4* boxToWorld, const Matrix4x4* modelToWorld);
    void PrepareWalk();
    NodeState TestNode(const NodeBox& box, u32& mask) const;
    bool TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const;

    NxVec3 AxesAbs[3];         // 34, a little larger than the axes
    OrientedBox Box;           // 7c axes, ac center, b8 extents, in the space of the model
    NxVec3 Reach;              // 110, the box along the axes of the model
    NxVec3 CrossReach[3];      // 120, the box along the crosses of the axes, by model axis
    bool FullTest = true;      // 174, tests the crosses in every node and not only in the first
};

// finds what an axis aligned box touches.
class BoundsCollider final : public VolumeCollider
{
public:
    bool Collide(BoundsCache& cache, const NodeBox& box, const HybridModel* model);
    bool Collide(BoundsCache& cache, const NodeBox& box, const AABBTreeNode* tree);

private:
    friend class VolumeCollider;
    bool Init(BoundsCache& cache, const NodeBox& box);
    void VisitTree(const AABBTreeNode* node);
    NodeState TestNode(const NodeBox& box, u32& mask) const;
    bool TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const;

    NodeBox Box;               // 34
    NxVec3 Min;                // 4c
    NxVec3 Max;                // 58
};

f32 DistancePointTriangleSquared(const NxVec3& point, const NxVec3& a, const NxVec3& b, const NxVec3& c);
f32 DistanceSegmentTriangleSquared(const Segment& segment, const NxVec3& a, const NxVec3& b, const NxVec3& c);
bool TriangleTouchesBox(const NxVec3& center, const NxVec3& extents, const NxVec3& a, const NxVec3& b, const NxVec3& c);
NxVec3 TransformPoint(const NxVec3& point, const Matrix4x4& matrix);
NxVec3 RotateInverse(const NxVec3& vector, const Matrix4x4& matrix);
NxVec3 TransformPointInverse(const NxVec3& point, const Matrix4x4& matrix);
}
