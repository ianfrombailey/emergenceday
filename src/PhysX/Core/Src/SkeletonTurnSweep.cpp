// where the skeletons in the volumes meet when they turn.
#include "ContinuousCollider.h"
#include "MeshTriangle.h"
#include "NxDebugRenderable.h"
#include "NxBoxUtil.h"
#include "PxcOverlap.h"
#include "TurnedBounds.h"

#include <vector>

// 829943c8
void VisualizeSkeletonVolume(const PlacedSkeletonVolume& volume, NxDebugRenderable& renderable)
{
    for (const SkeletonFace* face = volume.Faces; face != volume.FacesEnd; ++face)
    {
        const auto getStart = [&](int i) -> const NxVec3& { return volume.Vertices[volume.GetStart(face->Edges[i])].Position; };
        renderable.AddTriangle(getStart(0), getStart(1), getStart(2), 0xffff00ff);
    }
}


namespace
{
// a hit makes the rest of the turn this much longer than the time of the hit.
constexpr NxReal TIME_MARGIN = 0.01f;

// z is along the axis, the center of the turn is the origin.
struct TurnFrame
{
    TurnFrame(const NxVec3& axis, const NxVec3& center, NxReal angle) : Angle(angle)
    {
        NxVec3 tangent, second;
        NxNormalToTangents(axis, tangent, second);
        ToWorld = {MatrixFromColumns(-second, -tangent, axis), center};
    }
    NxVec3 ToLocal(const NxVec3& point) const { return ToWorld.MultiplyByInverse(point); }
    // with the tangent of half the angle.
    static NxVec3 Turn(const NxVec3& local, NxReal t)
    {
        const NxReal scale = 1.0f / (t * t + 1.0f), cos = (1.0f - t * t) * scale, sin = scale * t * 2.0f;
        return {local.x * cos + local.y * sin, local.y * cos - local.x * sin, local.z};
    }
    NxReal GetTime(NxReal t) const { return std::atan(t) * 2.0f / Angle; }
    NxReal GetLastTangent() const { return std::tan(Angle * 0.5f); }

    NxMat34 ToWorld;
    NxReal Angle;
};

// both solutions of a * t * t + b * t + c in order, false without two of them.
bool Solve(NxReal a, NxReal b, NxReal c, NxReal& low, NxReal& high)
{
    if (a == 0.0f)
        return false;
    const NxReal discriminant = b * b - c * a * 4.0f;
    if (!(discriminant > 0.0f))
        return false;
    const NxReal root = std::sqrt(discriminant);
    const NxReal first = b >= 0.0f ? (root - b) / (a * 2.0f) : -(c * 2.0f / (root + b));
    const NxReal second = c / (first * a);
    low = std::min(first, second);
    high = std::max(first, second);
    return true;
}

// where a height of rest + cosine * cos + sine * sin gets to zero, as the tangent of half the angle. negative without such a place.
NxReal FindZero(NxReal rest, NxReal cosine, NxReal sine, NxReal last)
{
    const NxReal a = rest - cosine, b = sine * 2.0f, c = cosine + rest;
    NxReal t, high;
    if (Solve(a, b, c, t, high))
    {
        if (t < 0.0f)
            t = high;
    }
    else if (a != 0.0f)
    {
        if (b * b - c * a * 4.0f != 0.0f)
            return -1.0f;
        t = b / a * -0.5f;
    }
    else if (b != 0.0f)
        t = -(c / b);
    else
        return -1.0f;
    return t <= last ? t : -1.0f;
}

// the height is zero already: the other place, or the one where the height is largest.
NxReal FindNextZero(NxReal rest, NxReal cosine, NxReal sine, NxReal last)
{
    NxReal low, t;
    if (Solve(rest - cosine, sine * 2.0f, cosine + rest, low, t))
    {
        if (low < 0.0f)
            return -1.0f;
    }
    else if (Solve(-sine, cosine * -2.0f, sine, low, t))
    {
        if (low > 0.0f)
            t = low;
    }
    else
        return -1.0f;
    return t <= last ? t : -1.0f;
}

// 82a22bc0: when the vertex turns onto the face, as a part of the turn. NX_MAX_REAL when it does not.
NxReal TurnVertex(const TurnFrame& frame, const PlacedSkeletonVolume& volume, const SkeletonFace& face, const NxVec3& vertex, NxVec3& point)
{
    const NxVec3 p = frame.ToLocal(vertex), n = frame.ToWorld.M.MultiplyByTranspose(face.Normal);
    const NxReal rest = face.D + frame.ToWorld.t.Dot(face.Normal) + n.z * p.z;
    const NxReal cosine = n.x * p.x + n.y * p.y, sine = p.y * n.x - n.y * p.x;
    const NxReal height = cosine + rest, last = frame.GetLastTangent();
    if (height < 0.0f)
        return NX_MAX_REAL;
    const NxReal t = height > 0.0f ? FindZero(rest, cosine, sine, last) : sine > 0.0f ? FindNextZero(rest, cosine, sine, last) : 0.0f;
    if (!(t >= 0.0f))
        return NX_MAX_REAL;
    const NxVec3 turned = TurnFrame::Turn(p, t);
    point = frame.ToWorld.Multiply(turned);
    const NxVec3 way = frame.ToWorld.M.Multiply({turned.y, -turned.x, 0.0f});
    return PassesThroughFace(volume, face, SkeletonLine::Along(point - way, way)) ? frame.GetTime(t) : NX_MAX_REAL;
}

// 82a23148: the same for the edge from c to d that turns onto the edge from a to b.
NxReal TurnEdge(const TurnFrame& frame, const NxVec3& worldA, const NxVec3& worldB, const NxVec3& worldC, const NxVec3& worldD, NxVec3& normal, NxVec3& point)
{
    const NxVec3 a = frame.ToLocal(worldA), b = frame.ToLocal(worldB), c = frame.ToLocal(worldC), d = frame.ToLocal(worldD);
    const SkeletonLine still = SkeletonLine::Between(a, b), turning = SkeletonLine::Between(c, d);
    const NxVec3 v = b - a, u = d - c;
    const NxReal sine = v.y * turning.MomentX + v.x * turning.MomentY - u.x * still.MomentY - u.y * still.MomentX;
    const NxReal cosine = v.y * turning.MomentY + u.y * still.MomentY - v.x * turning.MomentX - u.x * still.MomentX;
    const NxReal rest = -u.z * still.MomentZ - v.z * turning.MomentZ;
    const NxReal side = still.GetSide(turning), last = frame.GetLastTangent();
    const NxReal t = side * side > 0.0f ? FindZero(rest, cosine, sine, last) : sine * side > 0.0f ? 0.0f : FindNextZero(rest, cosine, sine, last);
    if (!(t >= 0.0f))
        return NX_MAX_REAL;

    // both edges have to cross the way of the other one between their ends.
    const NxVec3 start = TurnFrame::Turn(c, t), end = TurnFrame::Turn(d, t);
    const NxVec3 across = (start - end).Cross(a - b);
    if (SkeletonLine::Along(end, across).GetSide(still) * SkeletonLine::Along(start, across).GetSide(still) > 0.0f)
        return NX_MAX_REAL;
    const SkeletonLine turned = SkeletonLine::Between(start, end);
    if (SkeletonLine::Along(a, across).GetSide(turned) * SkeletonLine::Along(b, across).GetSide(turned) > 0.0f)
        return NX_MAX_REAL;
    const auto pxc = [](const NxVec3& p) { return PxcVec3{p.x, p.y, p.z}; };
    const PxcVec3 meeting = PxcIntersectLines(pxc(start), pxc(start - end), pxc(a), pxc(a - b));
    point = frame.ToWorld.Multiply({meeting.x, meeting.y, meeting.z});
    normal = frame.ToWorld.M.Multiply(UnitOrZero(across));
    // against the way of the edge.
    if (sine - (t * sine + cosine * 2.0f) * t < 0.0f)
        normal = -normal;
    return frame.GetTime(t);
}

template<class Item>
std::ptrdiff_t CountUsed(const Item* begin, const Item* end)
{
    return std::count_if(begin, end, [](const Item& item) { return item.IsUsed != 0; });
}
bool IsInside(const NxBounds3& bounds, const NxVec3& p)
{
    const NxVec3 &min = bounds.min, &max = bounds.max;
    return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y && p.z >= min.z && p.z <= max.z;
}
}

// 82a28938
void ContinuousCollider::SweepTurn(NxReal& time, NxVec3& point, NxVec3& normal)
{
    const auto isEarlier = [&](NxReal found) { return found >= 0.0f && found < 1.0f && found < time; };
    // the volume with more used vertices gives them first. seen from the triangles the turn runs the other way.
    const auto countVertices = [](const PlacedSkeletonVolume& volume) { return CountUsed(volume.Vertices, volume.VerticesEnd); };
    const bool trianglesFirst = countVertices(Placed) <= countVertices(PlacedTriangles);
    const PlacedSkeletonVolume& first = trianglesFirst ? PlacedTriangles : Placed;
    const PlacedSkeletonVolume& second = trianglesFirst ? Placed : PlacedTriangles;
    const NxVec3 firstAxis = trianglesFirst ? -Axis : Axis;
    // the normals look out of the triangles.
    const auto setHit = [&](NxReal found, const NxVec3& foundPoint, const NxVec3& foundNormal, bool isTurningFace) {
        time = found;
        point = foundPoint;
        normal = isTurningFace ? -foundNormal : foundNormal;
    };
    const auto getStart = [](const PlacedSkeletonVolume& volume, const SkeletonFace& face, int i) -> const NxVec3& {
        return volume.Vertices[volume.GetStart(face.Edges[i])].Position;
    };
    NxReal angle = Angle;
    NxVec3 found, foundNormal;

    if (countVertices(first))
    {
        const TurnFrame frame(firstAxis, Center, Angle);
        NxMat33 turn = GetTurn(-firstAxis, angle);
        for (const SkeletonFace* face = second.Faces; face != second.FacesEnd; ++face)
        {
            NxBounds3 bounds = GetEmptyBounds();
            for (int i = 0; i < 3; ++i)
                AddTurnedPoint(getStart(second, *face, i), -firstAxis, Center, turn, bounds);
            for (const PlacedVertex* vertex = first.Vertices; vertex != first.VerticesEnd; ++vertex)
            {
                if (!vertex->IsUsed || vertex->Position.Dot(face->Normal) + face->D < 0.0f || !IsInside(bounds, vertex->Position))
                    continue;
                const NxReal hit = TurnVertex(frame, second, *face, vertex->Position, found);
                if (!isEarlier(hit))
                    continue;
                setHit(hit, found, face->Normal, trianglesFirst);
                angle = (hit + TIME_MARGIN) * Angle;
                turn = GetTurn(-firstAxis, angle);
            }
        }
    }
    if (first.GetFaceCount())
    {
        const TurnFrame frame(-firstAxis, Center, Angle);
        const NxMat33 turn = GetTurn(-firstAxis, angle);
        for (const PlacedVertex* vertex = second.Vertices; vertex != second.VerticesEnd; ++vertex)
        {
            NxBounds3 bounds = GetEmptyBounds();
            AddTurnedPoint(vertex->Position, -firstAxis, Center, turn, bounds);
            for (const SkeletonFace* face = first.Faces; face != first.FacesEnd; ++face)
            {
                if (vertex->Position.Dot(face->Normal) + face->D < 0.0f
                    || !NxTriBoxIntersect(getStart(first, *face, 0), getStart(first, *face, 1), getStart(first, *face, 2), (bounds.min + bounds.max) * 0.5f,
                                     (bounds.max - bounds.min) * 0.5f))
                    continue;
                const NxReal hit = TurnVertex(frame, first, *face, vertex->Position, found);
                if (!isEarlier(hit))
                    continue;
                setHit(hit, found, face->Normal, !trianglesFirst);
                angle = (hit + TIME_MARGIN) * Angle;
            }
        }
    }
    if (!CountUsed(PlacedTriangles.Edges, PlacedTriangles.EdgesEnd) || !CountUsed(Placed.Edges, Placed.EdgesEnd))
        return;
    const TurnFrame frame(Axis, Center, Angle);
    const NxMat33 turn = GetTurn(-Axis, angle);
    for (const PlacedEdge* edge = PlacedTriangles.Edges; edge != PlacedTriangles.EdgesEnd; ++edge)
    {
        const NxVec3 &a = PlacedTriangles.Vertices[edge->Vertices[0]].Position, &b = PlacedTriangles.Vertices[edge->Vertices[1]].Position;
        NxBounds3 bounds = GetEmptyBounds();
        AddTurnedPoint(a, -Axis, Center, turn, bounds);
        AddTurnedPoint(b, -Axis, Center, turn, bounds);
        for (const PlacedEdge* turning = Placed.Edges; turning != Placed.EdgesEnd; ++turning)
        {
            const NxVec3 &c = Placed.Vertices[turning->Vertices[0]].Position, &d = Placed.Vertices[turning->Vertices[1]].Position;
            if (!NxSegmentBoundsOverlap(c, d, bounds.min, bounds.max))
                continue;
            const NxReal hit = TurnEdge(frame, a, b, c, d, foundNormal, found);
            if (isEarlier(hit))
                setHit(hit, found, foundNormal, false);
        }
    }
}

// 82a2b318: the vertices and edges are taken with their first face, the ones without a face come after.
void ContinuousCollider::SweepSkeletonTurn(NxReal& time, NxVec3& point, NxVec3& normal)
{
    const PlacedSkeletonVolume& still = PlacedTriangles;
    const TurnFrame frame(Axis, Center, Angle), reversedFrame(-Axis, Center, Angle);
    std::vector<bool> testedVertices(still.GetVertexCount()), testedEdges(still.GetEdgeCount());
    NxVec3 found, foundNormal;
    const auto isEarlier = [&](NxReal hit) { return hit >= 0.0f && hit < 1.0f && hit < time; };
    const auto setHit = [&](NxReal hit, const NxVec3& hitNormal) {
        time = hit;
        point = found;
        normal = hitNormal;
    };
    const auto isInFront = [](const SkeletonFace& face, const NxVec3& vertex) { return vertex.Dot(face.Normal) + face.D >= 0.0f; };
    const auto getStart = [](const PlacedSkeletonVolume& volume, const SkeletonFace& face, int i) -> const NxVec3& {
        return volume.Vertices[volume.GetStart(face.Edges[i])].Position;
    };
    const auto sweepVertex = [&](const NxVec3& vertex, const NxBounds3& bounds) {
        const NxVec3 center = (bounds.min + bounds.max) * 0.5f, extents = (bounds.max - bounds.min) * 0.5f;
        for (const SkeletonFace* face = Placed.Faces; face != Placed.FacesEnd; ++face)
        {
            if (!isInFront(*face, vertex)
                || !NxTriBoxIntersect(getStart(Placed, *face, 0), getStart(Placed, *face, 1), getStart(Placed, *face, 2), center, extents))
                continue;
            const NxReal hit = TurnVertex(reversedFrame, Placed, *face, vertex, found);
            if (isEarlier(hit))
                setHit(hit, face->Normal);
        }
    };
    const auto sweepEdge = [&](const NxVec3& a, const NxVec3& b, const NxBounds3& bounds) {
        for (const PlacedEdge* turning = Placed.Edges; turning != Placed.EdgesEnd; ++turning)
        {
            const NxVec3 &c = Placed.Vertices[turning->Vertices[0]].Position, &d = Placed.Vertices[turning->Vertices[1]].Position;
            if (!NxSegmentBoundsOverlap(c, d, bounds.min, bounds.max))
                continue;
            const NxReal hit = TurnEdge(frame, a, b, c, d, foundNormal, found);
            if (hit >= 0.0f && hit < time)
                setHit(hit, foundNormal);
        }
    };

    for (const SkeletonFace* face = still.Faces; face != still.FacesEnd; ++face)
    {
        NxVec3 corners[3];
        NxBounds3 cornerBounds[3], faceBounds = GetEmptyBounds();
        for (int i = 0; i < 3; ++i)
        {
            corners[i] = getStart(still, *face, i);
            cornerBounds[i] = GetCircleBounds(corners[i], Axis, Center);
            AddBounds(cornerBounds[i], faceBounds);
        }
        for (const PlacedVertex* vertex = Placed.Vertices; vertex != Placed.VerticesEnd; ++vertex)
        {
            if (!vertex->IsUsed || !isInFront(*face, vertex->Position) || !IsInside(faceBounds, vertex->Position))
                continue;
            const NxReal hit = TurnVertex(frame, still, *face, vertex->Position, found);
            if (isEarlier(hit))
                setHit(hit, face->Normal);
        }
        // the console gives this box test values that were never set.
        for (int i = 0; i < 3; ++i)
            if (!testedVertices[still.GetStart(face->Edges[i])])
                sweepVertex(corners[i], cornerBounds[i]);
        for (const u32 edge : face->Edges)
            testedVertices[still.GetStart(edge)] = true;
        for (int i = 0; i < 3; ++i)
        {
            if (testedEdges[face->Edges[i] & ~SkeletonFace::REVERSED])
                continue;
            const int next = (i + 1) % 3;
            NxBounds3 bounds = cornerBounds[i];
            AddBounds(cornerBounds[next], bounds);
            sweepEdge(corners[i], corners[next], bounds);
        }
        for (const u32 edge : face->Edges)
            testedEdges[edge & ~SkeletonFace::REVERSED] = true;
    }
    for (u32 i = 0; i < still.GetEdgeCount(); ++i)
    {
        if (testedEdges[i])
            continue;
        const NxVec3 &a = still.Vertices[still.Edges[i].Vertices[0]].Position, &b = still.Vertices[still.Edges[i].Vertices[1]].Position;
        NxBounds3 bounds = GetCircleBounds(a, Axis, Center);
        AddBounds(GetCircleBounds(b, Axis, Center), bounds);
        sweepEdge(a, b, bounds);
    }
    for (u32 i = 0; i < still.GetVertexCount(); ++i)
        if (!testedVertices[i])
            sweepVertex(still.Vertices[i].Position, GetCircleBounds(still.Vertices[i].Position, Axis, Center));
}
