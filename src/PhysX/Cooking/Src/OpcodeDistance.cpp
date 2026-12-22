#include "OpcodeModel.h"

#include <cfloat>
#include <cmath>
#include <initializer_list>

namespace Opcode
{
// 829242d8
NxReal PointBoxSqrDist(const NxVec3& point, const NxVec3& center, const NxVec3& extents, NxVec3* closest)
{
    NxVec3 local = point - center;
    NxReal result = 0.0f;
    const auto clamp = [&](NxReal& value, NxReal extent) {
        NxReal delta;
        if (value < -extent)
        {
            delta = value + extent;
            value = -extent;
        }
        else if (value > extent)
        {
            delta = value - extent;
            value = extent;
        }
        else
            return;
        result = delta * delta + result;
    };
    clamp(local.x, extents.x);
    clamp(local.y, extents.y);
    clamp(local.z, extents.z);
    if (closest)
        *closest = local;
    return result;
}

void DistanceQuery::TestTriangle(u32 triangle)
{
    const u32* index = Mesh->Triangles[triangle].Vertex;
    const NxVec3* vertices = Mesh->Vertices;
    NxReal u, v;
    // the console calls an equal copy of this function, 82a47f40.
    const NxReal distance = IcePointTriangleSqrDist(Point, vertices[index[0]], vertices[index[1]], vertices[index[2]], &u, &v);
    if (distance < Distance)
    {
        Triangle = triangle;
        Distance = distance;
        U = u;
        V = v;
    }
}

// 829243f8
void DistanceQuery::Init(const NxVec3& point, const Matrix4x4* toModel, const DistanceCache* cache)
{
    Point = point;
    if (toModel)
    {
        // by the inverse: rows of the rotation, the translation is the last row.
        const auto& m = toModel->m;
        const NxVec3 p = point;
        const NxVec3 t = {m[3][0], m[3][1], m[3][2]};
        Point.x = p.y * m[0][1] + (p.z * m[0][2] + p.x * m[0][0]) - (t.x * m[0][0] + (t.z * m[0][2] + t.y * m[0][1]));
        Point.y = p.z * m[1][2] + (p.x * m[1][0] + p.y * m[1][1]) - (m[1][2] * t.z + (m[1][0] * t.x + m[1][1] * t.y));
        Point.z = p.z * m[2][2] + (p.x * m[2][0] + p.y * m[2][1]) - (m[2][2] * t.z + (m[2][0] * t.x + m[2][1] * t.y));
    }
    Distance = FLT_MAX;
    if (cache && cache->Triangle != 0xffffffff)
        TestTriangle(cache->Triangle);
}

// 82924698
void DistanceQuery::Visit(const AABBNoLeafNode* node)
{
    if (PointBoxSqrDist(Point, node->Center, node->Extents, nullptr) > Distance)
        return;
    for (const NoLeafLink& link : {node->Positive, node->Negative})
    {
        if (link.IsLeaf())
            TestTriangle(link.Triangle());
        else
            Visit(link.Child<AABBNoLeafNode>());
    }
}

// 82924a48
void DistanceQuery::Visit(const AABBQuantizedNoLeafNode* node)
{
    const NxVec3 center = {CenterCoefficient.x * node->Center[0], CenterCoefficient.y * node->Center[1],
        CenterCoefficient.z * node->Center[2]};
    const NxVec3 extents = {ExtentsCoefficient.x * node->Extents[0], ExtentsCoefficient.y * node->Extents[1],
        ExtentsCoefficient.z * node->Extents[2]};
    if (PointBoxSqrDist(Point, center, extents, nullptr) > Distance)
        return;
    for (const NoLeafLink& link : {node->Positive, node->Negative})
    {
        if (link.IsLeaf())
            TestTriangle(link.Triangle());
        else
            Visit(link.Child<AABBQuantizedNoLeafNode>());
    }
}

// 82924ed0
bool DistanceQuery::Collide(const AABBNoLeafTree& tree, const NxVec3& point, const Matrix4x4* toModel, const DistanceCache* cache)
{
    Init(point, toModel, cache);
    Visit(tree.Nodes);
    Distance = std::sqrt(Distance);
    return true;
}

// 82924f30
bool DistanceQuery::Collide(const AABBQuantizedNoLeafTree& tree, const NxVec3& point, const Matrix4x4* toModel, const DistanceCache* cache)
{
    Init(point, toModel, cache);
    CenterCoefficient = tree.CenterCoefficient;
    ExtentsCoefficient = tree.ExtentsCoefficient;
    Visit(tree.Nodes);
    Distance = std::sqrt(Distance);
    return true;
}

// 82924fc0: only trees without leaves.
bool DistanceQuery::Query(const NxVec3& point, const Model* model, const Matrix4x4* toModel, const DistanceCache* cache)
{
    if (!model)
        return false;
    Mesh = model->Mesh;
    if (!Mesh || !(model->Flags & OPC_NO_LEAF))
        return false;
    if (model->Flags & OPC_QUANTIZED)
        return Collide(*static_cast<const AABBQuantizedNoLeafTree*>(model->Tree), point, toModel, cache);
    return Collide(*static_cast<const AABBNoLeafTree*>(model->Tree), point, toModel, cache);
}
}
