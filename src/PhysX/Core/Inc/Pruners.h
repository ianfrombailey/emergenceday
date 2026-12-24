// the four ways to keep the shapes for the scene queries. numbers are console offsets.
#pragma once

#include "PruningEngine.h"
#include "ShapeOctree.h"

// 82a34d58: tests every shape.
class ListPruner final : public Pruner
{
public:
    bool AddObject(ShapePrunable& prunable) override;
    bool RemoveObject(ShapePrunable& prunable) override;
    bool UpdateObject(ShapePrunable& prunable) override;
    bool Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags) override;
    bool Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups) override;
    bool Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance) override;
    bool OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule) override;
    bool OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box) override;
    bool OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds) override;
    bool OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere) override;
};

// 82a32af8: an octree of the shapes, for ones that move in a known space.
class OctreePruner final : public Pruner
{
public:
    ~OctreePruner() override { DeleteOctree(); }        // 82a342f8
    bool AddObject(ShapePrunable& prunable) override;
    bool RemoveObject(ShapePrunable& prunable) override;
    bool UpdateObject(ShapePrunable& prunable) override;
    void OnObjectsUpdated() override;
    bool Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags) override;
    bool Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups) override;
    bool Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance) override;
    bool OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule) override;
    bool OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box) override;
    bool OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds) override;
    bool OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere) override;

private:
    bool HasOctree();
    void BuildOctree();
    void DeleteOctree();

    ShapeOctree* Octree = nullptr;                      // 3c: made by the first query
};

// 82a31d50: a tree of the boxes, made again after each change. for shapes that do not move.
class TreePruner : public Pruner
{
public:
    ~TreePruner() override { DeleteTree(); }            // 82a32970
    bool AddObject(ShapePrunable& prunable) override;
    bool RemoveObject(ShapePrunable& prunable) override;
    bool UpdateObject(ShapePrunable& prunable) override;
    void OnObjectsUpdated() override;
    bool Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags) override;
    bool Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups) override;
    bool Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance) override;
    bool OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule) override;
    bool OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box) override;
    bool OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds) override;
    bool OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere) override;

protected:
    void InitBuilder(Opcode::AABBTreeOfAABBsBuilder& builder) const;
    bool HasTree();
    void BuildTree();
    void DeleteTree();
    // the touched places of the pool as objects.
    void Report(const PruningTemps& temps, const PruningQuery& query) const;

    Opcode::AABBTree* Tree = nullptr;                   // 3c: made by the first query
};

// 82a317a8: keeps the nodes of the tree and fits their boxes again before each query. for shapes that move.
class RefitTreePruner final : public TreePruner
{
public:
    bool UpdateObject(ShapePrunable& prunable) override;
    void OnObjectsUpdated() override;
    bool Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags) override;
    bool Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups) override;
    bool Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance) override;
    bool OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule) override;
    bool OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box) override;
    bool OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds) override;
    bool OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere) override;

private:
    void Refit();
};

// the tests of a query against a box.
struct RayTest
{
    RayTest(const NxRay& ray, NxReal maxDistance);
    bool operator()(const NxBounds3& bounds) const;

    NxRay Ray;
    Opcode::Segment Line;
    bool Endless;
};

struct CapsuleTest
{
    bool operator()(const NxBounds3& bounds) const;
    const Opcode::Capsule& Capsule;
};

struct BoxTest
{
    explicit BoxTest(const Opcode::OrientedBox& box);
    bool operator()(const NxBounds3& bounds) const;

    NxBox Box;
};

struct BoundsTest
{
    bool operator()(const NxBounds3& bounds) const;
    const NxBounds3& Bounds;
};

struct SphereTest
{
    bool operator()(const NxBounds3& bounds) const;
    const NxSphere& Sphere;
};
