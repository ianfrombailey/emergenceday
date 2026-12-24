// the tree of bounding boxes over triangles, how it is built, and lines and boxes against it.
#include "UnkDOPTree.h"
#include "UnMatrix.h"
#include "UnParticle.h"
#include <cfloat>
#include <cmath>
#include <utility>

namespace {
struct FBounds {
    FVector Min, Max;
};
inline UBOOL IsLeaf(const FkDOPNode& node) { return node.Data[0]; }
inline INT LeftNode(const FkDOPNode& node) { return node.Data[1]; }
inline INT RightNode(const FkDOPNode& node) { return node.Data[2]; }
// for a leaf the same two are the triangles
inline INT FirstTriangle(const FkDOPNode& node) { return node.Data[2]; }
inline INT EndTriangle(const FkDOPNode& node) { return node.Data[2] + node.Data[1]; }

// a check in the space of the mesh
struct FkDOPCheck {
    const FkDOPSource& Source;                       // 0x00
    const TArray<FkDOPNode>& Nodes;                  // 0x08
    const TArray<FkDOPCollisionTriangle>& Triangles; // 0x0c
    FCheckResult* Result;                            // 0x10
    DWORD TraceFlags;                                // 0x1c
    FVector LocalStart, LocalEnd, LocalDir;          // 0x20, 0x2c, 0x38
    FVector LocalOneOverDir;                         // 0x44
    FVector LocalHitNormal{};                        // 0x50

    // 82593698, 824c6580
    FkDOPCheck(const FkDOPSource& source, const FVector& start, const FVector& end, DWORD traceFlags, FCheckResult* result)
        : Source(source), Nodes(source.Nodes), Triangles(source.Triangles), Result(result), TraceFlags(traceFlags),
          LocalStart(TransformPoint(source.WorldToLocal, start)), LocalEnd(TransformPoint(source.WorldToLocal, end)),
          LocalDir(LocalEnd - LocalStart)
    {
        const auto invert = [](FLOAT f) { return f != 0.f ? 1.f / f : 0.f; };
        LocalOneOverDir = MakeVector(invert(LocalDir.X), invert(LocalDir.Y), invert(LocalDir.Z));
        result->Time = FLT_MAX;
    }

    const FVector& Vertex(INT index) const { return Source.Vertex(index); }
    UBOOL StopsAt(UBOOL hit) const { return (TraceFlags & TRACE_SingleResult) && hit; }
    static FBounds GetBounds(const FkDOPNode& node)
    {
        return {MakeVector(node.Min[0], node.Min[1], node.Min[2]), MakeVector(node.Max[0], node.Max[1], node.Max[2])};
    }

    // the normal in the world. the inverse transposed matrix keeps it upright under a scale, a mirrored mesh turns it round.
    FVector GetHitNormal() const
    {
        const FVector normal = SafeNormal(TransformNormal(TransposeAdjoint(Source.LocalToWorld), LocalHitNormal));
        return Source.Determinant < 0.f ? normal * -1.f : normal;
    }

    UBOOL LineHitsBounds(const FBounds& box, FLOAT& hitTime) const;
};

// 824c7750: the time is 0 when the line starts inside
UBOOL FkDOPCheck::LineHitsBounds(const FBounds& box, FLOAT& hitTime) const
{
    const FLOAT low[3] = {box.Min.X, box.Min.Y, box.Min.Z}, high[3] = {box.Max.X, box.Max.Y, box.Max.Z};
    const FLOAT start[3] = {LocalStart.X, LocalStart.Y, LocalStart.Z}, dir[3] = {LocalDir.X, LocalDir.Y, LocalDir.Z};
    const FLOAT oneOverDir[3] = {LocalOneOverDir.X, LocalOneOverDir.Y, LocalOneOverDir.Z};
    FLOAT times[3] = {};
    UBOOL inside = 1;
    hitTime = 0.f;
    for (INT i = 0; i < 3; i++) {
        FLOAT side;
        if (start[i] < low[i]) {
            if (!(dir[i] > 0.f))
                return 0;
            side = low[i];
        } else if (start[i] > high[i]) {
            if (!(dir[i] < 0.f))
                return 0;
            side = high[i];
        } else {
            continue;
        }
        inside = 0;
        times[i] = (side - start[i]) * oneOverDir[i];
    }
    if (inside)
        return 1;
    hitTime = times[0];
    for (INT i = 1; i < 3; i++)
        hitTime = hitTime - times[i] >= 0.f ? hitTime : times[i];
    if (!(hitTime >= 0.f && hitTime <= 1.f))
        return 0;
    for (INT i = 0; i < 3; i++) {
        const FLOAT hit = start[i] + dir[i] * hitTime;
        if (!(hit > low[i] - 0.1f && hit < high[i] + 0.1f))
            return 0;
    }
    return 1;
}

// 824c6e70 for lines, 824c70d8 for boxes: goes down the tree, the nearer box first. the check gives the time at which it reaches a box and tests single triangles.
template <class Check>
UBOOL CheckNode(Check& check, const FkDOPNode& node)
{
    UBOOL hit = 0;
    if (IsLeaf(node)) {
        for (INT i = FirstTriangle(node); i < EndTriangle(node); i++) {
            if (check.StopsAt(hit))
                return hit;
            hit |= check.CheckTriangle(check.Triangles(i));
        }
        return hit;
    }
    INT nearNode = -1, farNode = -1;
    FLOAT nearTime = 0.f, farTime = 0.f, time;
    if (check.HitsNode(check.Nodes(LeftNode(node)), time)) {
        nearNode = LeftNode(node);
        nearTime = time;
    }
    if (check.HitsNode(check.Nodes(RightNode(node)), time)) {
        (nearNode == -1 ? nearNode : farNode) = RightNode(node);
        (nearNode == RightNode(node) ? nearTime : farTime) = time;
    }
    if (farNode != -1 && farTime < nearTime) {
        std::swap(nearNode, farNode);
        std::swap(nearTime, farTime);
    }
    if (nearNode != -1 && nearTime < check.Result->Time)
        hit = CheckNode(check, check.Nodes(nearNode));
    if (farNode != -1 && (farTime < check.Result->Time || !hit) && !check.StopsAt(hit))
        hit |= CheckNode(check, check.Nodes(farNode));
    return hit;
}

struct FkDOPLineCheck : FkDOPCheck {
    using FkDOPCheck::FkDOPCheck;

    UBOOL HitsNode(const FkDOPNode& node, FLOAT& time) const { return LineHitsBounds(GetBounds(node), time); }
    UBOOL CheckTriangle(const FkDOPCollisionTriangle& triangle);
};

// 825945d0, 824c7dd8: both sides of a triangle count
UBOOL FkDOPLineCheck::CheckTriangle(const FkDOPCollisionTriangle& triangle)
{
    const FVector corners[3] = {Vertex(triangle.V1), Vertex(triangle.V2), Vertex(triangle.V3)};
    const FVector normal = SafeNormal(Cross(corners[1] - corners[2], corners[0] - corners[2]));
    const FLOAT plane = Dot(corners[0], normal);
    const FLOAT startDistance = Dot(LocalStart, normal) - plane, endDistance = Dot(LocalEnd, normal) - plane;
    if ((startDistance > -0.001f && endDistance > -0.001f) || (startDistance < 0.001f && endDistance < 0.001f))
        return 0;
    const FLOAT time = -(startDistance / (endDistance - startDistance));
    if (!(time < Result->Time))
        return 0;
    const FVector point = LocalStart + LocalDir * time;
    for (INT i = 0; i < 3; i++) {
        const FVector side = Cross(normal, corners[(i + 1) % 3] - corners[i]);
        if (!(Dot(side, point) - Dot(side, corners[i]) < 0.001f))
            return 0;
    }
    LocalHitNormal = normal;
    Result->Time = time;
    Result->Material = Source.GetMaterial(triangle);
    return 1;
}

// a box that is aligned in the world and moves
struct FkDOPBoxCheck : FkDOPCheck {
    const FVector& Extent;  // 0x5c
    FVector LocalExtent;    // 0x60, of the box around the turned box
    FVector LocalAxes[3];   // 0x6c

    // 825938b0, 824c6290
    FkDOPBoxCheck(const FkDOPSource& source, const FVector& start, const FVector& end, const FVector& extent, DWORD traceFlags,
                  FCheckResult* result)
        : FkDOPCheck(source, start, end, traceFlags, result), Extent(extent)
    {
        FBox box{};
        box.Min = extent * -1.f;
        box.Max = extent;
        box.IsValid = 1;
        const FBox local = TransformBox(box, source.WorldToLocal);
        LocalExtent = (local.Max - local.Min) * 0.5f;
        for (INT i = 0; i < 3; i++)
            LocalAxes[i] = TransformNormal(source.WorldToLocal, MakeVector(i == 0, i == 1, i == 2));
    }
    FBounds GetExpandedBounds(const FkDOPNode& node) const
    {
        const FBounds box = GetBounds(node);
        return {box.Min - LocalExtent, box.Max + LocalExtent};
    }

    UBOOL HitsNode(const FkDOPNode& node, FLOAT& time) const { return LineHitsBounds(GetExpandedBounds(node), time); }
    UBOOL CheckTriangle(const FkDOPCollisionTriangle& triangle)
    {
        FLOAT time = 1.f;
        FVector normal{};
        if (!SweepBoxTriangle(Vertex(triangle.V1), Vertex(triangle.V2), Vertex(triangle.V3), LocalStart, LocalEnd, Extent, LocalAxes, time, normal))
            return 0;
        if (Result->Time <= time)
            return 0;
        Result->Time = time;
        Result->Material = Source.GetMaterial(triangle);
        LocalHitNormal = normal;
        return 1;
    }
};

// a box that stands still. keeps the shortest way out of the mesh.
struct FkDOPPointCheck : FkDOPBoxCheck {
    FLOAT BestDistance = 100000.f; // 0x90

    FkDOPPointCheck(const FkDOPSource& source, const FVector& location, const FVector& extent, FCheckResult* result)
        : FkDOPBoxCheck(source, location, location, extent, 0, result) {}

    // 82594570
    UBOOL IsInNode(const FkDOPNode& node) const
    {
        const FBounds box = GetExpandedBounds(node);
        const FVector& p = LocalStart;
        return box.Min.X <= p.X && p.X <= box.Max.X && box.Min.Y <= p.Y && p.Y <= box.Max.Y && box.Min.Z <= p.Z && p.Z <= box.Max.Z;
    }
    UBOOL CheckNode(const FkDOPNode& node);
};
// 82594248, 824c7488
UBOOL FkDOPPointCheck::CheckNode(const FkDOPNode& node)
{
    UBOOL hit = 0;
    if (!IsLeaf(node)) {
        const FkDOPNode &left = Nodes(LeftNode(node)), &right = Nodes(RightNode(node));
        if (IsInNode(left))
            hit |= CheckNode(left);
        if (IsInNode(right))
            hit |= CheckNode(right);
        return hit;
    }
    for (INT i = FirstTriangle(node); i < EndTriangle(node); i++) {
        const FkDOPCollisionTriangle& triangle = Triangles(i);
        FVector normal{};
        FLOAT distance = 0.f;
        if (!PushBoxOutOfTriangle(BestDistance, Vertex(triangle.V1), Vertex(triangle.V2), Vertex(triangle.V3), LocalStart, Extent, LocalAxes,
                                  normal, distance) || BestDistance <= distance)
            continue;
        Result->Material = Source.GetMaterial(triangle);
        BestDistance = distance;
        LocalHitNormal = normal;
        hit = 1;
    }
    return hit;
}

inline FVector AxisOf(INT plane) { return MakeVector(plane == 0, plane == 1, plane == 2); }
constexpr INT MaxTrianglesInLeaf = 5;

// 824c68d8: puts the triangles below a node on two sides of the plane through their middle, along the axis they are spread out most
void SplitTriangles(TArray<FkDOPNode>& nodes, INT index, INT start, INT count, TArray<FkDOPBuildCollisionTriangle>& triangles)
{
    FkDOPNode node;
    for (INT i = 0; i < 3; i++) {
        node.Min[i] = FLT_MAX;
        node.Max[i] = -FLT_MAX;
    }
    for (INT t = start; t < start + count; t++)
        for (const FVector& corner : triangles(t).Corners) // 824566c0
            for (INT i = 0; i < 3; i++) {
                const FLOAT along = (&corner.X)[i];
                if (along < node.Min[i])
                    node.Min[i] = along;
                if (along > node.Max[i])
                    node.Max[i] = along;
            }
    if (count <= MaxTrianglesInLeaf) {
        node.Data[0] = 1;
        node.Data[1] = count;
        node.Data[2] = start;
        nodes(index) = node;
        return;
    }

    INT bestPlane = -1;
    FLOAT bestMean = 0.f, bestVariance = 0.f;
    for (INT plane = 0; plane < 3; plane++) {
        const FVector axis = AxisOf(plane);
        FLOAT mean = 0.f, variance = 0.f;
        for (INT t = start; t < start + count; t++)
            mean += Dot(triangles(t).Centroid, axis);
        mean *= 1.f / count;
        for (INT t = start; t < start + count; t++) {
            const FLOAT off = Dot(triangles(t).Centroid, axis) - mean;
            variance += off * off;
        }
        variance *= 1.f / count;
        if (variance >= bestVariance) {
            bestPlane = plane;
            bestVariance = variance;
            bestMean = mean;
        }
    }

    const FVector axis = AxisOf(bestPlane);
    const auto isLow = [&](INT t) { return Dot(triangles(t).Centroid, axis) < bestMean; };
    INT left = start - 1, right = start + count;
    while (left < right) {
        do
            left++;
        while (left < right && isLow(left));
        do
            right--;
        while (right > left && right > 0 && !isLow(right));
        if (left < right)
            std::swap(triangles(left), triangles(right));
    }
    if (left == start + count || right == start)
        left = start + count / 2;

    const INT child = nodes.AddZeroed(2);
    node.Data[0] = 0;
    node.Data[1] = child;
    node.Data[2] = child + 1;
    nodes(index) = node;
    SplitTriangles(nodes, child, start, left - start, triangles);
    SplitTriangles(nodes, child + 1, left, start + count - left, triangles);
}
}

// the hit is taken back along the line by a tenth of its length or of a unit, whichever is more, but no more than four units
void PullBack(FCheckResult& result, const FVector& start, const FVector& end)
{
    const FVector way = end - start;
    const FLOAT oneOverLength = 1.f / std::sqrt(Dot(way, way));
    const FLOAT least = 0.1f * oneOverLength, most = 4.f * oneOverLength;
    const FLOAT back = least > 0.1f ? least : most > 0.1f ? 0.1f : most;
    const FLOAT time = result.Time - back;
    result.Time = time < 0.f ? 0.f : time < 1.f ? time : 1.f;
    result.Location = start + way * result.Time;
}

// 824c5a00
void BuildkDOPTree(TArray<FkDOPBuildCollisionTriangle>& triangles, TArray<FkDOPNode>& nodes, TArray<FkDOPCollisionTriangle>& sorted)
{
    nodes.Empty(triangles.Num() * 2);
    nodes.AddZeroed(1);
    SplitTriangles(nodes, 0, 0, triangles.Num(), triangles);
    nodes.Shrink();
    sorted.Empty(triangles.Num());
    for (INT i = 0; i < triangles.Num(); i++)
        sorted.AddItem(triangles(i));
}

UBOOL LineCheckTree(const FkDOPSource& source, FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent,
                    DWORD traceFlags)
{
    // the root is tested like any other box
    const auto run = [&](auto& check) {
        FLOAT time;
        const FkDOPNode& root = check.Nodes(0);
        if (!check.HitsNode(root, time) || !CheckNode(check, root))
            return UBOOL(0);
        result.Normal = check.GetHitNormal();
        return UBOOL(1);
    };
    if (extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f) {
        FkDOPLineCheck check(source, start, end, traceFlags, &result);
        return run(check);
    }
    FkDOPBoxCheck check(source, start, end, extent, traceFlags, &result);
    return run(check);
}

UBOOL PointCheckTree(const FkDOPSource& source, FCheckResult& result, const FVector& location, const FVector& extent)
{
    FkDOPPointCheck check(source, location, extent, &result);
    const FkDOPNode& root = check.Nodes(0);
    if (!check.IsInNode(root) || !check.CheckNode(root))
        return 0;
    result.Normal = check.GetHitNormal();
    result.Location = TransformPoint(source.LocalToWorld, check.LocalStart + check.LocalHitNormal * check.BestDistance);
    return 1;
}
