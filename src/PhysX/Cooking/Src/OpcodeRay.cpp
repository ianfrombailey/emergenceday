#include "OpcodeRay.h"

#include <cfloat>
#include <cmath>
#include <cstring>

namespace Opcode
{
namespace
{
NxVec3 Cross(const NxVec3& a, const NxVec3& b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

NxVec3 Rotate(const Matrix4x4& matrix, const NxVec3& v)
{
    const auto& m = matrix.m;
    return {m[0][0] * v.x + (m[0][1] * v.y + m[0][2] * v.z), m[1][0] * v.x + (m[1][1] * v.y + m[1][2] * v.z),
            m[2][0] * v.x + (m[2][1] * v.y + m[2][2] * v.z)};
}
}

CollisionFace CollisionFaces::GetFace(u32 index) const
{
    CollisionFace face;
    std::memcpy(&face, Storage.GetEntries() + index * 4, sizeof(face));
    return face;
}

void CollisionFaces::Add(const CollisionFace& face)
{
    u32 words[4];
    std::memcpy(words, &face, sizeof(words));
    for (const u32 word : words)
        Storage.Add(word);
}

// 82a63760
const char* AABBTreeCollider::ValidateSettings() const
{
    if ((Flags & TEMPORAL_COHERENCE) && !(Flags & FIRST_CONTACT))
        return "Temporal coherence only works with First contact mode!";
    return nullptr;
}

// 82921bb8
const char* RayCollider::ValidateSettings() const
{
    if (MaxDist < 0.0f)
        return "Higher distance bound must be positive!";
    if ((Flags & TEMPORAL_COHERENCE) && !(Flags & FIRST_CONTACT))
        return "Temporal coherence only works with First contact mode!";
    if (ClosestHit && (Flags & FIRST_CONTACT))
        return "Closest hit doesn't work with First contact mode!";
    if ((Flags & TEMPORAL_COHERENCE) && ClosestHit)
        return "Temporal coherence can't guarantee to report closest hit!";
    if (Flags & NO_PRIMITIVE_TESTS)
        return "SkipPrimitiveTests not possible for RayCollider ! (not implemented)";
    return nullptr;
}

// the public ray and triangle test of moller and trumbore. signed zeros fail like negative numbers.
bool RayCollider::HitTriangle(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2)
{
    constexpr NxReal EPSILON = 0.000001f;
    ++NbTriangleTests;
    const NxVec3 edge1 = v1 - v0;
    const NxVec3 edge2 = v2 - v0;
    const NxVec3 p = Cross(Direction, edge2);
    const NxReal det = Dot(edge1, p);
    if (Culling)
    {
        if (det < EPSILON)
            return false;
        const NxVec3 t = Origin - v0;
        Hit.U = Dot(t, p);
        if (Hit.U < -GeomEpsilon || Hit.U > GeomEpsilon + det)
            return false;
        const NxVec3 q = Cross(t, edge1);
        Hit.V = Dot(Direction, q);
        if (Hit.V < -GeomEpsilon || Hit.U + Hit.V > GeomEpsilon + det)
            return false;
        Hit.Distance = Dot(edge2, q);
        if (std::signbit(Hit.Distance))
            return false;
        const NxReal scale = 1.0f / det;
        Hit.Distance *= scale;
        Hit.U *= scale;
        Hit.V *= scale;
    }
    else
    {
        if (det > -EPSILON && det < EPSILON)
            return false;
        const NxReal scale = 1.0f / det;
        const NxVec3 t = Origin - v0;
        Hit.U = Dot(t, p) * scale;
        if (std::signbit(Hit.U) || !(Hit.U <= 1.0f))
            return false;
        const NxVec3 q = Cross(t, edge1);
        Hit.V = Dot(Direction, q) * scale;
        if (std::signbit(Hit.V) || Hit.U + Hit.V > 1.0f)
            return false;
        Hit.Distance = Dot(edge2, q) * scale;
        if (std::signbit(Hit.Distance))
            return false;
    }
    return Hit.Distance < MaxDist;
}

void RayCollider::TestTriangle(u32 triangle)
{
    const u32* index = Mesh->Triangles[triangle].Vertex;
    const NxVec3* v = Mesh->Vertices;
    if (!HitTriangle(v[index[0]], v[index[1]], v[index[2]]))
        return;
    Hit.Triangle = triangle;
    Flags |= CONTACT;
    ++NbHits;
    if (!Faces)
        return;
    if (ClosestHit && Faces->GetNbFaces())
    {
        if (!(Hit.Distance < Faces->GetFace(0).Distance))
            return;
        Faces->Reset();
    }
    Faces->Add(Hit);
}

// 82922a98
bool RayCollider::InitQuery(const Ray& ray, const Matrix4x4* toModel, const u32* cache)
{
    NbNodeTests = 0;
    NbTriangleTests = 0;
    NbHits = 0;
    ResetContact();
    if (Faces)
        Faces->Reset();
    Origin = ray.Origin;
    Direction = ray.Direction;
    if (toModel)
    {
        const auto& m = toModel->m;
        Direction = Rotate(*toModel, ray.Direction);
        Origin = Rotate(*toModel, ray.Origin) - Rotate(*toModel, {m[3][0], m[3][1], m[3][2]});
    }
    if (CurrentModel && CurrentModel->HasSingleNode() && !(Flags & NO_PRIMITIVE_TESTS))
    {
        TestTriangle(0);
        return true;
    }
    if ((Flags & TEMPORAL_COHERENCE) && (Flags & FIRST_CONTACT) && cache && *cache != 0xffffffff)
    {
        TestTriangle(*cache);
        if (Flags & CONTACT)
            return true;
    }
    NxVec3 reach = Direction;
    if (MaxDist != FLT_MAX)
    {
        HalfSegment = {Direction.x * 0.5f * MaxDist, Direction.y * 0.5f * MaxDist, Direction.z * 0.5f * MaxDist};
        SegmentCenter = Origin + HalfSegment;
        reach = HalfSegment;
    }
    AbsDirection = {std::fabs(reach.x), std::fabs(reach.y), std::fabs(reach.z)};
    return false;
}

bool RayCollider::OverlapsBox(const NxVec3& center, const NxVec3& extents)
{
    ++NbNodeTests;
    const bool segment = MaxDist != FLT_MAX;
    const NxVec3 delta = (segment ? SegmentCenter : Origin) - center;
    const NxVec3& direction = segment ? HalfSegment : Direction;
    const NxVec3& reach = AbsDirection;
    if (segment)
    {
        if (std::fabs(delta.x) > extents.x + reach.x || std::fabs(delta.y) > extents.y + reach.y ||
            std::fabs(delta.z) > extents.z + reach.z)
            return false;
    }
    else if ((std::fabs(delta.x) > extents.x && delta.x * direction.x >= 0.0f) ||
             (std::fabs(delta.y) > extents.y && delta.y * direction.y >= 0.0f) ||
             (std::fabs(delta.z) > extents.z && delta.z * direction.z >= 0.0f))
        return false;
    const NxVec3 cross = Cross(direction, delta);
    return !(std::fabs(cross.x) > extents.y * reach.z + extents.z * reach.y) &&
           !(std::fabs(cross.y) > extents.x * reach.z + extents.z * reach.x) &&
           !(std::fabs(cross.z) > extents.x * reach.y + extents.y * reach.x);
}

// 82921c60 for segments, 82921e60 for rays. only the ray sets the contact flag.
void RayCollider::VisitTree(const AABBTreeNode* node, IceContainer& touched)
{
    for (;;)
    {
        if (!OverlapsBox(GetBoundsCenter(node->Bounds), GetBoundsExtents(node->Bounds)))
            return;
        if (node->IsLeaf())
            break;
        VisitTree(&node->GetPositive(), touched);
        node = &node->GetNegative();
    }
    if (MaxDist == FLT_MAX)
        Flags |= CONTACT;
    for (u32 i = 0; node->Primitives && i < node->NbPrimitives; ++i)
        touched.Add(node->Primitives[i]);
}

// 829234f8
bool RayCollider::Collide(const Ray& ray, const AABBTree* tree, IceContainer& touched)
{
    if (!tree)
        return false;
    if (!InitQuery(ray, nullptr, nullptr))
        VisitTree(tree, touched);
    return true;
}

// 829221b0 for segments, 82922360 for rays
void HybridRayCollider::Visit(const AABBNoLeafNode* node)
{
    while (OverlapsBox(node->Center, node->Extents))
    {
        if (node->Positive.IsLeaf())
            TouchedLeaves.Add(node->Positive.Triangle());
        else
            Visit(node->Positive.Child<AABBNoLeafNode>());
        if (node->Negative.IsLeaf())
        {
            TouchedLeaves.Add(node->Negative.Triangle());
            return;
        }
        node = node->Negative.Child<AABBNoLeafNode>();
    }
}

// 82922540 for segments, 829227a8 for rays
void HybridRayCollider::Visit(const AABBQuantizedNoLeafNode* node, const AABBQuantizedNoLeafTree& tree)
{
    const NxVec3& c = tree.CenterCoefficient;
    const NxVec3& e = tree.ExtentsCoefficient;
    while (OverlapsBox({node->Center[0] * c.x, node->Center[1] * c.y, node->Center[2] * c.z},
                       {node->Extents[0] * e.x, node->Extents[1] * e.y, node->Extents[2] * e.z}))
    {
        if (node->Positive.IsLeaf())
            TouchedLeaves.Add(node->Positive.Triangle());
        else
            Visit(node->Positive.Child<AABBQuantizedNoLeafNode>(), tree);
        if (node->Negative.IsLeaf())
        {
            TouchedLeaves.Add(node->Negative.Triangle());
            return;
        }
        node = node->Negative.Child<AABBQuantizedNoLeafNode>();
    }
}

// 829235d0. finds the touched leaves first, then tests their triangles.
bool HybridRayCollider::Collide(const Ray& ray, const HybridModel& model, const Matrix4x4* toModel, const u32* cache)
{
    Flags |= NO_PRIMITIVE_TESTS;
    CurrentModel = &model;
    Mesh = model.Mesh;
    if (!Mesh)
        return false;
    if (InitQuery(ray, toModel, cache))
        return true;
    if (model.HasSingleNode())
    {
        for (u32 i = 0; i < Mesh->NbTriangles && !ContactFound(); ++i)
            TestTriangle(i);
        return true;
    }

    TouchedLeaves.Reset();
    if (model.Flags & OPC_NO_LEAF)
    {
        if (model.Flags & OPC_QUANTIZED)
        {
            const auto& tree = *static_cast<const AABBQuantizedNoLeafTree*>(model.Tree);
            Visit(tree.Nodes, tree);
        }
        else
            Visit(static_cast<const AABBNoLeafTree*>(model.Tree)->Nodes);
    }
    ResetContact();
    for (u32 i = 0; i < TouchedLeaves.GetNbEntries(); ++i)
    {
        const LeafTriangles leaf = model.Leaves[TouchedLeaves.GetEntries()[i]];
        for (u32 k = 0; k < leaf.GetNbTriangles(); ++k)
        {
            const u32 number = leaf.GetFirst() + k;
            TestTriangle(model.Indices ? model.Indices[number] : number);
            if (ContactFound())
                return true;
        }
    }
    return true;
}
}
