// ray and segment queries against a tree or a hybrid model.
#pragma once

#include "OpcodeModel.h"

namespace Opcode
{
struct Ray
{
    NxVec3 Origin;
    NxVec3 Direction;
};

struct CollisionFace
{
    u32 Triangle = 0;
    NxReal Distance = 0.0f;
    NxReal U = 0.0f;
    NxReal V = 0.0f;
};

// the hits of a query. the console keeps them as words in a container.
class CollisionFaces
{
public:
    explicit CollisionFaces(IceContainer& storage) : Storage(storage) {}
    u32 GetNbFaces() const { return Storage.GetNbEntries() / 4; }
    CollisionFace GetFace(u32 index) const;
    void Reset() { Storage.Reset(); }
    void Add(const CollisionFace& face);

private:
    IceContainer& Storage;
};

// 82921b30
class RayCollider
{
public:
    virtual ~RayCollider() = default; // 82921ba8
    // null, or what is wrong with the settings.
    virtual const char* ValidateSettings() const;

    // the primitives of all leaves the ray touches, in the order of the tree.
    bool Collide(const Ray& ray, const AABBTree* tree, IceContainer& touched);

    bool GetContactStatus() const { return Flags & CONTACT; }

    enum Flag
    {
        FIRST_CONTACT = 1,
        TEMPORAL_COHERENCE = 2,
        CONTACT = 4,
        TEMPORAL_CONTACT = 8,
        NO_PRIMITIVE_TESTS = 0x10,
    };

    u32 Flags = 0;
    CollisionFaces* Faces = nullptr; // receives the hits
    NxReal MaxDist = 3.4028234663852886e+38f; // FLT_MAX casts a ray, less a segment
    NxReal GeomEpsilon = 0.0f; // widens front faces when culling
    bool ClosestHit = false;
    bool Culling = true;
    u32 NbNodeTests = 0;
    u32 NbTriangleTests = 0;
    u32 NbHits = 0;

protected:
    // true when the query is over before the tree is walked. the numbers of the cache are triangles.
    bool InitQuery(const Ray& ray, const Matrix4x4* toModel, const u32* cache);
    void TestTriangle(u32 triangle);
    bool HitTriangle(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2);
    // the separating axes of a box and the ray or segment.
    bool OverlapsBox(const NxVec3& center, const NxVec3& extents);
    bool IsDone() const { return (Flags & (FIRST_CONTACT | CONTACT)) == (FIRST_CONTACT | CONTACT); }

    const BaseModel* CurrentModel = nullptr;
    const MeshInterface* Mesh = nullptr;
    NxVec3 Origin;
    NxVec3 Direction;
    NxVec3 AbsDirection; // of the half segment
    NxVec3 HalfSegment;
    NxVec3 SegmentCenter;
    CollisionFace Hit;

private:
    void VisitTree(const AABBTreeNode* node, IceContainer& touched);
};

// 829220a0
class HybridRayCollider final : public RayCollider
{
public:
    bool Collide(const Ray& ray, const HybridModel& model, const Matrix4x4* toModel = nullptr, const u32* cache = nullptr);

private:
    void Visit(const AABBNoLeafNode* node);
    void Visit(const AABBQuantizedNoLeafNode* node, const AABBQuantizedNoLeafTree& tree);

    IceContainer TouchedLeaves;
};
}
