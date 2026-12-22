// the plain aabb tree, built top down by splitting an array of primitive numbers in place.
#pragma once

#include "IceCore.h"

#include <cstdint>

namespace Opcode
{
class MeshInterface;

struct IndexedTriangle
{
    u32 Vertex[3];
};

enum SplitRules
{
    SPLIT_LARGEST_AXIS = 1,
    SPLIT_SPLATTER_POINTS = 2, // the axis with the largest variance
    SPLIT_BEST_AXIS = 4,
    SPLIT_BALANCED = 8,
    SPLIT_FIFTY = 0x10,
    SPLIT_GEOM_CENTER = 0x20,
};

struct BuildSettings
{
    u32 Limit = 1; // the most primitives in a leaf
    u32 Rules = SPLIT_SPLATTER_POINTS | SPLIT_GEOM_CENTER;
    NxReal HeightExtent = 0.0f; // stretches all boxes along HeightAxis to this plane, for height fields
    s32 HeightAxis = -1;
    NxReal Inflate = 0.0f;
};

struct AABBTreeNode
{
    NxBounds3 Bounds;
    AABBTreeNode* Children = nullptr; // two in a row
    u32* Primitives = nullptr;
    u32 NbPrimitives = 0;

    bool IsLeaf() const { return !Children; }
    const AABBTreeNode& GetPositive() const { return Children[0]; }
    const AABBTreeNode& GetNegative() const { return Children[1]; }
};

class AABBTreeBuilder
{
public:
    virtual ~AABBTreeBuilder() = default;
    virtual bool ComputeGlobalBox(const u32* primitives, u32 count, NxBounds3& box) const = 0;
    virtual NxReal GetSplittingValue(const u32* primitives, u32 count, const NxBounds3& box, u32 axis) const;
    virtual NxReal GetSplittingValue(u32 primitive, u32 axis) const = 0;
    virtual bool ValidateSubdivision(u32 count) const { return count > Settings.Limit; } // 8290f498

    BuildSettings Settings;
    u32 NbPrimitives = 0;
    AABBTreeNode* NodeBase = nullptr;
    NxBounds3 RootBounds;
    bool First = true;
    u32 Count = 0;
    u32 NbInvalidSplits = 0;
};

class AABBTreeOfAABBsBuilder final : public AABBTreeBuilder
{
public:
    bool ComputeGlobalBox(const u32* primitives, u32 count, NxBounds3& box) const override;
    using AABBTreeBuilder::GetSplittingValue;
    NxReal GetSplittingValue(u32 primitive, u32 axis) const override;

    const NxBounds3* Boxes = nullptr;
};

class AABBTreeOfTrianglesBuilder final : public AABBTreeBuilder
{
public:
    bool ComputeGlobalBox(const u32* primitives, u32 count, NxBounds3& box) const override;
    NxReal GetSplittingValue(const u32* primitives, u32 count, const NxBounds3& box, u32 axis) const override;
    NxReal GetSplittingValue(u32 primitive, u32 axis) const override;

    const MeshInterface* Mesh = nullptr;
};

struct Plane
{
    NxVec3 Normal;
    NxReal Distance;
};

class AABBTree : public AABBTreeNode
{
public:
    using WalkCallback = bool (*)(const AABBTreeNode& node, u32 depth, void* userData);
    // clipped is false when the leaf's box is inside all planes.
    using CullCallback = void (*)(u32 count, const u32* primitives, bool clipped, void* userData);

    AABBTree() = default;
    AABBTree(const AABBTree&) = delete;
    AABBTree& operator=(const AABBTree&) = delete;
    ~AABBTree();

    bool Build(AABBTreeBuilder& builder);
    // returns the depth of the tree.
    u32 Walk(WalkCallback callback, void* userData) const;
    bool Refit(const AABBTreeBuilder& builder);
    const u32* GetIndices() const { return Indices; }
    u32 GetNbNodes() const { return TotalNbNodes; }

private:
    void Release();

    u32* Indices = nullptr;
    AABBTreeNode* Pool = nullptr;
    u32 TotalNbNodes = 0;
};

// culls a tree against planes, bit n of mask stands for plane n.
void CullTree(const AABBTreeNode& node, const Plane* planes, u32 mask, AABBTree::CullCallback callback, void* userData);

NxVec3 GetBoundsCenter(const NxBounds3& bounds);
NxVec3 GetBoundsExtents(const NxBounds3& bounds);
void AddBounds(NxBounds3& bounds, const NxBounds3& other); // 829377d8
}

template<class T>
T* IceNewArray(u32 count, u32 type)
{
    return static_cast<T*>(GetIceAllocator()->malloc(sizeof(T) * count, type));
}

template<class T>
void IceDeleteArray(T*& memory)
{
    if (memory)
        GetIceAllocator()->free(const_cast<void*>(static_cast<const void*>(memory)));
    memory = nullptr;
}
