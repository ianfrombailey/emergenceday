#include "OpcodeModel.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <new>
#include <utility>

namespace Opcode
{
namespace
{
NxReal Axis(const NxVec3& v, u32 axis) { return (&v.x)[axis]; }
NxReal& Axis(NxVec3& v, u32 axis) { return (&v.x)[axis]; }

u32 LargestAxis(const NxVec3& v)
{
    u32 axis = v.y > v.x ? 1 : 0;
    if (v.z > Axis(v, axis))
        axis = 2;
    return axis;
}

AABBTreeNode* NewNodes(u32 count)
{
    AABBTreeNode* nodes = IceNewArray<AABBTreeNode>(count, 0x1a);
    for (u32 i = 0; nodes && i < count; ++i)
        new (nodes + i) AABBTreeNode;
    return nodes;
}

// 8292b608: moves the primitives above the split value to the front, returns how many.
u32 Split(AABBTreeNode& node, u32 axis, const AABBTreeBuilder& builder)
{
    const NxReal value = builder.GetSplittingValue(node.Primitives, node.NbPrimitives, node.Bounds, axis);
    u32 positive = 0;
    for (u32 i = 0; i < node.NbPrimitives; ++i)
    {
        if (builder.GetSplittingValue(node.Primitives[i], axis) > value)
        {
            std::swap(node.Primitives[i], node.Primitives[positive]);
            ++positive;
        }
    }
    return positive;
}

// 8292bbc8
void Subdivide(AABBTreeNode& node, AABBTreeBuilder& builder)
{
    if (node.NbPrimitives == 1 || !builder.ValidateSubdivision(node.NbPrimitives))
        return;

    const u32 rules = builder.Settings.Rules;
    const u32 count = node.NbPrimitives;
    const auto usable = [count](u32 split) { return split && split != count; };
    bool valid = true;
    u32 split = 0;
    if (rules & SPLIT_LARGEST_AXIS)
    {
        split = Split(node, LargestAxis(GetBoundsExtents(node.Bounds)), builder);
        valid = usable(split);
    }
    else if (rules & SPLIT_SPLATTER_POINTS)
    {
        NxVec3 mean = {0.0f, 0.0f, 0.0f};
        for (u32 i = 0; i < count; ++i)
            for (u32 axis = 0; axis < 3; ++axis)
                Axis(mean, axis) += builder.GetSplittingValue(node.Primitives[i], axis);
        const NxReal scale = 1.0f / static_cast<NxReal>(count);
        mean = {mean.x * scale, mean.y * scale, mean.z * scale};
        NxVec3 variance = {0.0f, 0.0f, 0.0f};
        for (u32 i = 0; i < count; ++i)
        {
            for (u32 axis = 0; axis < 3; ++axis)
            {
                const NxReal delta = builder.GetSplittingValue(node.Primitives[i], axis) - Axis(mean, axis);
                Axis(variance, axis) += delta * delta;
            }
        }
        const NxReal scale2 = 1.0f / static_cast<NxReal>(count - 1);
        split = Split(node, LargestAxis({variance.x * scale2, variance.y * scale2, variance.z * scale2}), builder);
        valid = usable(split);
    }
    else if (rules & SPLIT_BALANCED)
    {
        NxReal results[3];
        for (u32 axis = 0; axis < 3; ++axis)
        {
            const NxReal part = static_cast<NxReal>(Split(node, axis, builder)) / static_cast<NxReal>(count) - 0.5f;
            results[axis] = part * part;
        }
        u32 axis = results[1] < results[0] ? 1 : 0;
        if (results[2] < results[axis])
            axis = 2;
        split = Split(node, axis, builder);
        valid = usable(split);
    }
    else if (rules & SPLIT_BEST_AXIS)
    {
        const NxVec3 extents = GetBoundsExtents(node.Bounds);
        u32 axes[3] = {0, 1, 2};
        for (u32 pass = 0; pass < 3; ++pass)
        {
            if (Axis(extents, axes[0]) < Axis(extents, axes[1]))
                std::swap(axes[0], axes[1]);
            if (Axis(extents, axes[1]) < Axis(extents, axes[2]))
                std::swap(axes[1], axes[2]);
        }
        valid = false;
        for (u32 i = 0; i < 3 && !valid; ++i)
        {
            split = Split(node, axes[i], builder);
            valid = usable(split);
        }
    }
    else if (rules & SPLIT_FIFTY)
        split = count >> 1;
    else
        return;

    if (!valid)
    {
        if (count <= builder.Settings.Limit)
            return;
        ++builder.NbInvalidSplits;
        split = count >> 1;
    }

    // without a complete tree the console makes each pair of nodes on its own.
    node.Children = builder.NodeBase ? builder.NodeBase + (builder.Count - 1) : NewNodes(2);
    if (!node.Children)
        return;
    builder.Count += 2;
    node.Children[0].Primitives = node.Primitives;
    node.Children[0].NbPrimitives = split;
    node.Children[1].Primitives = node.Primitives + split;
    node.Children[1].NbPrimitives = count - split;
}

// 8292c2d8
void BuildHierarchy(AABBTreeNode* node, AABBTreeBuilder& builder)
{
    while (node)
    {
        NxBounds3& box = node->Bounds;
        builder.ComputeGlobalBox(node->Primitives, node->NbPrimitives, box);
        const BuildSettings& settings = builder.Settings;
        if (settings.HeightAxis != -1)
        {
            if (builder.First)
            {
                builder.RootBounds = box;
                builder.First = false;
            }
            const u32 axis = static_cast<u32>(settings.HeightAxis);
            if (settings.HeightExtent < Axis(builder.RootBounds.min, axis))
                Axis(box.min, axis) = settings.HeightExtent;
            else if (settings.HeightExtent > Axis(builder.RootBounds.max, axis))
                Axis(box.max, axis) = settings.HeightExtent;
        }
        if (settings.Inflate != 0.0f)
        {
            for (u32 axis = 0; axis < 3; ++axis)
            {
                Axis(box.min, axis) -= settings.Inflate;
                Axis(box.max, axis) += settings.Inflate;
            }
        }
        Subdivide(*node, builder);
        if (node->IsLeaf())
            return;
        BuildHierarchy(&node->Children[0], builder);
        node = &node->Children[1];
    }
}

// 8292bb38
void DeleteChildren(AABBTreeNode& node)
{
    if (!node.Children)
        return;
    DeleteChildren(node.Children[0]);
    DeleteChildren(node.Children[1]);
    IceDeleteArray(node.Children);
}

// 8292b760
void WalkNode(const AABBTreeNode& node, u32& maxDepth, u32& depth, AABBTree::WalkCallback callback, void* userData)
{
    ++depth;
    maxDepth = std::max(maxDepth, depth);
    if (callback && !callback(node, depth, userData))
        return;
    if (node.IsLeaf())
        return;
    WalkNode(node.GetPositive(), maxDepth, depth, callback, userData);
    --depth;
    WalkNode(node.GetNegative(), maxDepth, depth, callback, userData);
    --depth;
}
}

NxVec3 GetBoundsCenter(const NxBounds3& b)
{
    return {(b.max.x + b.min.x) * 0.5f, (b.max.y + b.min.y) * 0.5f, (b.max.z + b.min.z) * 0.5f};
}

NxVec3 GetBoundsExtents(const NxBounds3& b)
{
    return {(b.max.x - b.min.x) * 0.5f, (b.max.y - b.min.y) * 0.5f, (b.max.z - b.min.z) * 0.5f};
}

void AddBounds(NxBounds3& bounds, const NxBounds3& other)
{
    for (u32 axis = 0; axis < 3; ++axis)
    {
        Axis(bounds.min, axis) = std::min(Axis(bounds.min, axis), Axis(other.min, axis));
        Axis(bounds.max, axis) = std::max(Axis(bounds.max, axis), Axis(other.max, axis));
    }
}

// 8290f470
NxReal AABBTreeBuilder::GetSplittingValue(const u32*, u32, const NxBounds3& box, u32 axis) const
{
    return (Axis(box.max, axis) + Axis(box.min, axis)) * 0.5f;
}

// 8292afb0
bool AABBTreeOfAABBsBuilder::ComputeGlobalBox(const u32* primitives, u32 count, NxBounds3& box) const
{
    if (!primitives || !count)
        return false;
    box = Boxes[primitives[0]];
    for (u32 i = 1; i < count; ++i)
        AddBounds(box, Boxes[primitives[i]]);
    return true;
}

// 8292b078
NxReal AABBTreeOfAABBsBuilder::GetSplittingValue(u32 primitive, u32 axis) const
{
    return (Axis(Boxes[primitive].max, axis) + Axis(Boxes[primitive].min, axis)) * 0.5f;
}

// 8292b0b0
bool AABBTreeOfTrianglesBuilder::ComputeGlobalBox(const u32* primitives, u32 count, NxBounds3& box) const
{
    if (!primitives || !count)
        return false;
    box = {{FLT_MAX, FLT_MAX, FLT_MAX}, {-FLT_MAX, -FLT_MAX, -FLT_MAX}};
    for (u32 i = 0; i < count; ++i)
        Mesh->AddToBounds(box, primitives[i]);
    return true;
}

// 8292b288
NxReal AABBTreeOfTrianglesBuilder::GetSplittingValue(u32 primitive, u32 axis) const
{
    const u32* index = Mesh->Triangles[primitive].Vertex;
    const NxVec3* v = Mesh->Vertices;
    return (Axis(v[index[2]], axis) + Axis(v[index[1]], axis) + Axis(v[index[0]], axis)) * 0.333333343f;
}

// 8292b308
NxReal AABBTreeOfTrianglesBuilder::GetSplittingValue(const u32* primitives, u32 count, const NxBounds3& box, u32 axis) const
{
    if (!(Settings.Rules & SPLIT_GEOM_CENTER))
        return AABBTreeBuilder::GetSplittingValue(primitives, count, box, axis);
    NxReal sum = 0.0f;
    for (u32 i = 0; i < count; ++i)
        for (const u32 vertex : Mesh->Triangles[primitives[i]].Vertex)
            sum += Axis(Mesh->Vertices[vertex], axis);
    return sum / static_cast<NxReal>(count * 3);
}

// 8292c4d0
AABBTree::~AABBTree()
{
    Release();
    DeleteChildren(*this);
}

// 8292b6d8. the nodes of a pool are not deleted one by one.
void AABBTree::Release()
{
    if (Pool)
    {
        IceDeleteArray(Pool);
        Children = nullptr;
    }
    IceDeleteArray(Indices);
}

// 8292c548. a complete tree has all its nodes in one array.
bool AABBTree::Build(AABBTreeBuilder& builder)
{
    if (!builder.NbPrimitives)
        return false;
    Release();
    builder.Count = 1;
    builder.NbInvalidSplits = 0;
    Indices = IceNewArray<u32>(builder.NbPrimitives, 0x3d);
    if (!Indices)
        return false;
    for (u32 i = 0; i < builder.NbPrimitives; ++i)
        Indices[i] = i;
    Primitives = Indices;
    NbPrimitives = builder.NbPrimitives;
    if (builder.Settings.Limit == 1)
    {
        Pool = NewNodes(builder.NbPrimitives * 2 - 1);
        if (!Pool)
            return false;
        builder.NodeBase = Pool;
    }
    builder.First = true;
    BuildHierarchy(this, builder);
    TotalNbNodes = builder.Count;
    return true;
}

// 8292c6f8
u32 AABBTree::Walk(WalkCallback callback, void* userData) const
{
    u32 maxDepth = 0;
    u32 depth = 0;
    WalkNode(*this, maxDepth, depth, callback, userData);
    return maxDepth;
}

// 8292b850. children come after their parent, so the array is walked from its end. as on the console the root,
// which is not in the array, keeps its old box.
bool AABBTree::Refit(const AABBTreeBuilder& builder)
{
    for (u32 i = TotalNbNodes; i-- > 0;)
    {
        AABBTreeNode& node = Pool[i];
        if (node.IsLeaf())
        {
            builder.ComputeGlobalBox(node.Primitives, node.NbPrimitives, node.Bounds);
            continue;
        }
        node.Bounds = node.Children[0].Bounds;
        AddBounds(node.Bounds, node.Children[1].Bounds);
    }
    return true;
}

// 8292b9a0
void CullTree(const AABBTreeNode& root, const Plane* planes, u32 mask, AABBTree::CullCallback callback, void* userData)
{
    const AABBTreeNode* node = &root;
    for (;;)
    {
        const NxVec3 center = GetBoundsCenter(node->Bounds);
        const NxVec3 extents = node->Bounds.max - center;
        u32 clipped = 0;
        const Plane* plane = planes;
        for (u32 bit = 1; bit <= mask; bit <<= 1, ++plane)
        {
            if (!(mask & bit))
                continue;
            const NxVec3& n = plane->Normal;
            const NxReal distance = n.x * center.x + n.y * center.y + n.z * center.z + plane->Distance;
            const NxReal reach = std::fabs(n.x) * extents.x + std::fabs(n.y) * extents.y + std::fabs(n.z) * extents.z;
            if (reach < distance)
                return;
            if (-reach < distance)
                clipped |= bit;
        }
        if (!clipped || node->IsLeaf())
        {
            callback(node->NbPrimitives, node->Primitives, clipped != 0, userData);
            return;
        }
        CullTree(node->Children[0], planes, clipped, callback, userData);
        node = &node->Children[1];
        mask = clipped;
    }
}
}
