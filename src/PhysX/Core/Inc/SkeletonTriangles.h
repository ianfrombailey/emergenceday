// the triangles that a skeleton is tested against, of a mesh or a convex shape.
#pragma once

#include "MeshTriangle.h"

namespace Opcode { class EdgeList; }

struct SkeletonTriangles
{
    // in the world with a pose.
    explicit SkeletonTriangles(const ShapeSim& shape, const NxMat34* pose = nullptr);

    MeshTriangle GetTriangle(u32 triangle) const
    {
        const u32* corners = Triangles + triangle * 3;
        const auto getCorner = [&](int i) { return ToWorld ? ToWorld->Multiply(Vertices[corners[i]]) : Vertices[corners[i]]; };
        return {{getCorner(0), getCorner(1), getCorner(2)}};
    }
    // halfway between the faces of the edge.
    NxVec3 GetEdgeNormal(u32 edge, const NxVec3& start, const NxVec3& end) const;

    const Opcode::EdgeList* Edges;
    const u32* Triangles;
    const NxVec3* Vertices;
    const NxMat34* ToWorld;
};
