// splits the triangles of a mesh into convex parts, and each of those into flat parts.
#pragma once

#include "OpcodeTree.h"
#include "OpcodeTopology.h"

#include <utility>
#include <vector>

class MeshPartBuilder
{
public:
    MeshPartBuilder(const NxVec3* vertices, const Opcode::IndexedTriangle* triangles, u32 triangleCount)
        : Vertices(vertices), Triangles(triangles), NbTriangles(triangleCount)
    {
    }

    bool Build();                                                       // 829341a8

    u32 NbConvexParts = 0;
    u32 NbFlatParts = 0;                // the most that one convex part has
    std::vector<u32> ConvexParts;       // the convex part of each triangle
    std::vector<u32> FlatParts;         // the flat part of each triangle, counted within its convex part

private:
    // a triangle and its corner off the shared edge, or no corner for the first one.
    using Step = std::pair<u32, u32>;

    void MarkEdges();
    void FindFlatParts();
    void FindConvexParts();
    void NumberFlatParts();
    u32 Fill(std::vector<u32>& parts, u32 part, const std::vector<bool>& borders, bool convex, u32 seed);  // 82934038
    void Visit(std::vector<u32>& parts, u32 part, const std::vector<bool>& borders, Step step);   // 82933af8
    bool KeepsConvex(u32 triangle, u32 corner);                         // 82933780
    void JoinFlatParts(const std::vector<u32>& group);                  // 829332c0
    void CompactFlatParts(const std::vector<u32>& group);               // 829336b0

    const NxVec3* Vertices;
    const Opcode::IndexedTriangle* Triangles;
    u32 NbTriangles;
    Opcode::EdgeList Edges;
    std::vector<bool> FlatBorders;      // edges with a fold
    std::vector<bool> ConvexBorders;    // edges that fold inwards
    std::vector<Step> Steps;
    std::vector<u32> PartTriangles;
    std::vector<u32> PartCorners;
};
