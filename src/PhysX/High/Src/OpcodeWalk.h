// the walk every volume collider shares.
#pragma once

#include "OpcodeVolume.h"

#include <initializer_list>

namespace Opcode
{
inline NodeBox UnpackNode(const AABBNoLeafNode& node, const NxVec3&, const NxVec3&)
{
    return {node.Center, node.Extents};
}

inline NodeBox UnpackNode(const AABBQuantizedNoLeafNode& node, const NxVec3& center, const NxVec3& extents)
{
    return {{static_cast<f32>(node.Center[0]) * center.x, static_cast<f32>(node.Center[1]) * center.y, static_cast<f32>(node.Center[2]) * center.z},
            {static_cast<f32>(node.Extents[0]) * extents.x, static_cast<f32>(node.Extents[1]) * extents.y, static_cast<f32>(node.Extents[2]) * extents.z}};
}

// 82a6d5a0, 82a6d688: everything below a node.
template<class Node>
void VolumeCollider::Dump(const Node* node)
{
    for (const NoLeafLink link : {node->Positive, node->Negative})
    {
        if (link.IsLeaf())
            Touched->Add(link.Triangle());
        else
            Dump(link.Child<Node>());
        if (ContactFound())
            return;
    }
}

template<class Volume, class Node>
void VolumeCollider::Walk(Volume& volume, const Node* node, u32 mask)
{
    ++VolumeTests;
    const NodeState state = volume.TestNode(UnpackNode(*node, CenterCoefficient, ExtentsCoefficient), mask);
    if (state == NodeState::Outside)
        return;
    if (state == NodeState::Inside)
    {
        Flags |= CONTACT;
        Dump(node);
        return;
    }
    for (const NoLeafLink link : {node->Positive, node->Negative})
    {
        if (link.IsLeaf())
            Touch(link.Triangle());
        else
            Walk(volume, link.Child<Node>(), mask);
        if (ContactFound())
            return;
    }
}

template<class Volume>
void VolumeCollider::WalkSource(Volume& volume, const AABBTreeNode& node, u32 mask)
{
    ++VolumeTests;
    const NodeBox box = {(node.Bounds.max + node.Bounds.min) * 0.5f, (node.Bounds.max - node.Bounds.min) * 0.5f};
    const NodeState state = volume.TestNode(box, mask);
    if (state == NodeState::Outside)
        return;
    if (node.IsLeaf() || state == NodeState::Inside)
    {
        Flags |= CONTACT;
        for (u32 i = 0; node.Primitives && i < node.NbPrimitives; ++i)
            Touched->Add(node.Primitives[i]);
        return;
    }
    WalkSource(volume, node.GetPositive(), mask);
    WalkSource(volume, node.GetNegative(), mask);
}

template<class Volume>
bool VolumeCollider::TestTriangle(Volume& volume, u32 triangle, bool inLeaf)
{
    ++PrimitiveTests;
    const u32* const v = Mesh->Triangles[triangle].Vertex;
    return volume.TouchesTriangle(Mesh->Vertices[v[0]], Mesh->Vertices[v[1]], Mesh->Vertices[v[2]], inLeaf);
}

template<class Volume>
bool VolumeCollider::TestFirst(Volume& volume, VolumeCache& cache, bool& handled)
{
    handled = true;
    if (CurrentModel && CurrentModel->HasSingleNode() && !(Flags & NO_PRIMITIVE_TESTS))
    {
        Touched->Reset();
        if (TestTriangle(volume, 0))
            Touch(0);
        return true;
    }
    if ((Flags & TEMPORAL_COHERENCE) && (Flags & FIRST_CONTACT))
    {
        // the triangle of the last query most likely touches again.
        if (Touched->GetNbEntries() == 0)
            return false;
        const u32 last = Touched->GetEntries()[0];
        Touched->Reset();
        if (TestTriangle(volume, last))
            Touch(last, CONTACT | TEMPORAL_CONTACT);
        return HasContact();
    }
    handled = false;
    return false;
}

// collects the leaves that touch the volume, then tests their triangles.
template<class Volume, class Init>
bool VolumeCollider::CollideModel(Volume& volume, VolumeCache& cache, const HybridModel* model, u32 (*mask)(const Volume&), Init init)
{
    const bool testTriangles = !(Flags & NO_PRIMITIVE_TESTS);
    const u32 firstContact = Flags & FIRST_CONTACT;
    Flags = (Flags | NO_PRIMITIVE_TESTS) & ~u32(FIRST_CONTACT);
    CurrentModel = model;
    if (!model)
        return false;
    Mesh = model->Mesh;
    if (!Mesh)
        return false;
    if (init())
        return true;

    if (model->HasSingleNode())
    {
        for (u32 i = 0; i < Mesh->NbTriangles; ++i)
        {
            if (!testTriangles || TestTriangle(volume, i))
                Touch(i);
        }
        return true;
    }

    TouchedLeaves.Reset();
    Touched = &TouchedLeaves;
    if (model->Flags & OPC_NO_LEAF)
    {
        if (model->Flags & OPC_QUANTIZED)
        {
            const auto& tree = static_cast<const AABBQuantizedNoLeafTree&>(*model->Tree);
            CenterCoefficient = tree.CenterCoefficient;
            ExtentsCoefficient = tree.ExtentsCoefficient;
            Walk(volume, tree.Nodes, mask(volume));
        }
        else
            Walk(volume, static_cast<const AABBNoLeafTree&>(*model->Tree).Nodes, mask(volume));
    }
    if (!HasContact())
        return true;

    Flags = (Flags & ~u32(CONTACT | TEMPORAL_CONTACT)) | firstContact;
    Touched = cache.Touched;
    Touched->Reset();
    for (u32 i = 0; i < TouchedLeaves.GetNbEntries(); ++i)
    {
        const LeafTriangles leaf = model->Leaves[TouchedLeaves.GetEntries()[i]];
        for (u32 k = 0; k < leaf.GetNbTriangles(); ++k)
        {
            const u32 triangle = model->Indices ? model->Indices[leaf.GetFirst() + k] : leaf.GetFirst() + k;
            if (!testTriangles || TestTriangle(volume, triangle, true))
                Touch(triangle);
        }
    }
    return true;
}
}
