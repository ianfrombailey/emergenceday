// where the skeletons in the two volumes of a continuous collision test meet first.
#include "Body.h"
#include "ContinuousCollider.h"
#include "Scene.h"
#include "SdkParameters.h"

#include <cmath>

namespace
{
// the time until a point above the face comes close to it.
NxReal GetArrival(NxReal height, NxReal speed)
{
    const NxReal distance = height - GNxSdkParameters[SDK_CCD_EPSILON];
    return distance < 0.0f ? 0.0f : distance / speed;
}
}

// 82a263d8
NxReal ContinuousCollider::Sweep(const NxVec3& direction, const NxVec3& motion, NxVec3& point, NxVec3& normal) const
{
    constexpr u32 SKIPPED_EDGE = 0x1000000, VERTEX_MASK = 0xffffff;
    NxReal time = 1.0f;

    // moving vertices against the faces that stand still.
    NxReal best = NX_MAX_REAL;
    const SkeletonFace* hitFace = nullptr;
    const MovingVertex* movingVertex = nullptr;
    for (const SkeletonFace* face = Placed.Faces; face != Placed.FacesEnd; ++face)
    {
        const NxReal speed = -motion.Dot(face->Normal);
        if (speed <= 0.0f)
            continue;
        for (const MovingVertex* vertex = Moving.Vertices; vertex != Moving.VerticesEnd; ++vertex)
        {
            const NxReal height = face->Normal.Dot(vertex->Position) + face->D;
            if (height < 0.0f || !PassesThroughFace(Placed, *face, vertex->Path))
                continue;
            const NxReal arrival = GetArrival(height, speed);
            if (arrival > best)
                continue;
            best = arrival;
            hitFace = face;
            movingVertex = vertex;
        }
    }
    if (best < time)
    {
        time = best;
        point = movingVertex->Position + motion * time;
        normal = hitFace->Normal;
    }

    // moving faces against the vertices that stand still, seen the other way round.
    best = NX_MAX_REAL;
    const PlacedVertex* placedVertex = nullptr;
    for (const SkeletonFace* face = Moving.Faces; face != Moving.FacesEnd; ++face)
    {
        const NxReal speed = motion.Dot(face->Normal);
        if (speed <= 0.0f)
            continue;
        for (const PlacedVertex* vertex = Placed.Vertices; vertex != Placed.VerticesEnd; ++vertex)
        {
            const NxReal height = face->Normal.Dot(vertex->Position) + face->D;
            if (height < 0.0f || !PassesThroughFace(Moving, *face, SkeletonLine::Along(vertex->Position, -motion)))
                continue;
            const NxReal arrival = GetArrival(height, speed);
            if (arrival > best)
                continue;
            best = arrival;
            hitFace = face;
            placedVertex = vertex;
        }
    }
    if (best < time)
    {
        time = best;
        point = placedVertex->Position;
        normal = hitFace->Normal;
    }

    // edges against edges. a line meets the other one when its side value gets to zero.
    best = NX_MAX_REAL;
    const PlacedEdge* placedHit = nullptr;
    const MovingEdge* movingHit = nullptr;
    const NxReal epsilon = GNxSdkParameters[SDK_CCD_EPSILON];
    for (const PlacedEdge* placed = Placed.Edges; placed != Placed.EdgesEnd; ++placed)
    {
        const NxVec3 &start = Placed.Vertices[placed->Vertices[0]].Position, &end = Placed.Vertices[placed->Vertices[1]].Position;
        const NxVec3 offset = placed->Normal * epsilon;
        const SkeletonLine outer = SkeletonLine::Between(start + offset, end + offset);
        const SkeletonLine fromStart = SkeletonLine::Along(start, direction), fromEnd = SkeletonLine::Along(end, direction);
        for (const MovingEdge* moving = Moving.Edges; moving != Moving.EdgesEnd; ++moving)
        {
            if (moving->Vertices[0] & SKIPPED_EDGE)
                continue;
            const SkeletonLine& line = moving->Line;
            const NxVec3 across = NxVec3(line.DirectionX, line.DirectionY, line.DirectionZ).Cross(motion);
            const auto getMeeting = [&](const SkeletonLine& other) {
                return -other.GetSide(line) / -across.Dot({other.DirectionX, other.DirectionY, other.DirectionZ});
            };
            const NxReal meeting = getMeeting(placed->Line);
            if (meeting < 0.0f)
                continue;
            const NxReal arrival = getMeeting(outer);
            if (meeting < arrival || arrival > best)
                continue;
            // both edges have to cross the way of the other one between their ends.
            if (fromStart.GetSide(line) * fromEnd.GetSide(line) > 0.0f)
                continue;
            const auto getPath = [&](int i) -> const SkeletonLine& { return Moving.Vertices[moving->Vertices[i] & VERTEX_MASK].Path; };
            if (placed->Line.GetSide(getPath(0)) * placed->Line.GetSide(getPath(1)) > 0.0f)
                continue;
            best = arrival < 0.0f ? 0.0f : arrival;
            placedHit = placed;
            movingHit = moving;
        }
    }
    if (best < time)
    {
        time = best;
        const SkeletonLine &a = movingHit->Line, &b = placedHit->Line;
        normal = NxVec3(a.DirectionX, a.DirectionY, a.DirectionZ).Cross({b.DirectionX, b.DirectionY, b.DirectionZ});
        const NxReal length = std::sqrt(normal.Dot(normal));
        if (length != 0.0f)
            normal *= 1.0f / length;
        if (direction.Dot(normal) > 0.0f)
            normal = -normal;
    }
    return time;
}
