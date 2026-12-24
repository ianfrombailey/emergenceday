#include "PxcDistance.h"
#include "PxcMath.h"

#include <cmath>

namespace
{
// the nearest pair found so far of a segment and a triangle.
struct NearestPair
{
    const PxcVec3& Origin;
    const PxcVec3& Direction;
    const PxcVec3& A;
    const PxcVec3& Edge0;
    const PxcVec3& Edge1;
    float DistanceSq = 0.0f;
    float S = 0.0f;
    float U = 0.0f;
    float V = 0.0f;
    bool Any = false;

    void Offer(float distanceSq, float s, float u, float v)
    {
        if (Any && !(distanceSq < DistanceSq))
            return;
        Any = true;
        DistanceSq = distanceSq;
        S = s;
        U = u;
        V = v;
    }
    void TryEdge0()
    {
        float s, u;
        const float distanceSq = PxcDistanceSegmentSegmentSquared(Origin, Direction, A, Edge0, &s, &u);
        Offer(distanceSq, s, u, 0.0f);
    }
    void TryEdge1()
    {
        float s, v;
        const float distanceSq = PxcDistanceSegmentSegmentSquared(Origin, Direction, A, Edge1, &s, &v);
        Offer(distanceSq, s, 0.0f, v);
    }
    void TryEdge2()
    {
        float s, v;
        const float distanceSq = PxcDistanceSegmentSegmentSquared(Origin, Direction, PxcAdd(A, Edge0), PxcSub(Edge1, Edge0), &s, &v);
        Offer(distanceSq, s, 1.0f - v, v);
    }
    void TryEnd(float s)
    {
        float u, v;
        const float distanceSq = PxcDistancePointTriangleSquared(s == 0.0f ? Origin : PxcAdd(Direction, Origin), A, Edge0, Edge1, &u, &v);
        Offer(distanceSq, s, u, v);
    }
};
}

// 82aa0bf0: solves for the lines first, then tries what is on the side of the solution.
float PxcDistanceSegmentTriangleSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& a, const PxcVec3& edge0, const PxcVec3& edge1, float* s, float* u, float* v)
{
    const PxcVec3 delta = PxcSub(a, origin);
    const float a00 = PxcDot(direction, direction);
    const float a01 = -PxcDot(edge0, direction);
    const float a02 = -PxcDot(edge1, direction);
    const float a11 = PxcDot(edge0, edge0);
    const float a12 = PxcDot(edge1, edge0);
    const float a22 = PxcDot(edge1, edge1);
    const float b0 = -PxcDot(direction, delta);
    const float b1 = PxcDot(edge0, delta);
    const float b2 = PxcDot(edge1, delta);
    const float cof00 = a22 * a11 - a12 * a12;
    const float cof01 = a12 * a02 - a22 * a01;
    const float cof02 = a12 * a01 - a11 * a02;
    const float det = cof00 * a00 + (cof02 * a02 + cof01 * a01);

    NearestPair best = {origin, direction, a, edge0, edge1};
    if (std::fabs(det) < 0.01f)
    {
        best.TryEdge0();
        best.TryEdge1();
        best.TryEdge2();
        best.TryEnd(0.0f);
        best.TryEnd(1.0f);
    }
    else
    {
        const float inverse = 1.0f / det;
        const float r0 = -(inverse * b0);
        const float r1 = -(inverse * b1);
        const float r2 = -(inverse * b2);
        const float cof12 = a02 * a01 - a12 * a00;
        const float lineS = r0 * cof00 + (r2 * cof02 + r1 * cof01);
        const float planeU = r0 * cof01 + ((a22 * a00 - a02 * a02) * r1 + r2 * cof12);
        const float planeV = r0 * cof02 + ((a11 * a00 - a01 * a01) * r2 + r1 * cof12);
        const bool beyond = planeU + planeV > 1.0f;
        const bool within = !(lineS < 0.0f) && !(lineS > 1.0f);
        if (planeU < 0.0f)
        {
            if (beyond)
            {
                best.TryEdge1();
                best.TryEdge2();
            }
            else
            {
                best.TryEdge1();
                if (planeV < 0.0f)
                    best.TryEdge0();
            }
        }
        else if (planeV < 0.0f)
        {
            best.TryEdge0();
            if (beyond)
                best.TryEdge2();
        }
        else if (beyond)
            best.TryEdge2();
        else if (within)
        {
            const float distanceSq = PxcDot(delta, delta) +
                                     ((b1 * 2.0f + (lineS * a01 + (planeV * a12 + planeU * a11))) * planeU +
                                      ((b0 * 2.0f + (lineS * a00 + (planeV * a02 + planeU * a01))) * lineS + (b2 * 2.0f + (lineS * a02 + (planeV * a22 + planeU * a12))) * planeV));
            best.Offer(distanceSq, lineS, planeU, planeV);
        }
        if (!within)
            best.TryEnd(lineS < 0.0f ? 0.0f : 1.0f);
    }
    if (s)
        *s = best.S;
    if (u)
        *u = best.U;
    if (v)
        *v = best.V;
    return std::fabs(best.DistanceSq);
}

// 82aa1dd0
bool PxcRayTriangle(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, float& t, float& u, float& v, bool cull)
{
    const PxcVec3 edge0 = PxcSub(b, a);
    const PxcVec3 edge1 = PxcSub(c, a);
    const PxcVec3 p = PxcCross(direction, edge1);
    const float det = PxcDot(edge0, p);
    const PxcVec3 delta = PxcSub(origin, a);
    if (cull)
    {
        if (det < 1e-6f)
            return false;
        u = PxcDot(delta, p);
        if (u < 0.0f || u > det)
            return false;
        const PxcVec3 q = PxcCross(delta, edge0);
        v = PxcDot(direction, q);
        if (v < 0.0f || v + u > det)
            return false;
        const float inverse = 1.0f / det;
        t = PxcDot(edge1, q) * inverse;
        u *= inverse;
        v *= inverse;
        return true;
    }
    if (det > -1e-6f && det < 1e-6f)
        return false;
    const float inverse = 1.0f / det;
    u = PxcDot(delta, p) * inverse;
    if (u < 0.0f || u > 1.0f)
        return false;
    const PxcVec3 q = PxcCross(delta, edge0);
    v = PxcDot(direction, q) * inverse;
    if (v < 0.0f || v + u > 1.0f)
        return false;
    t = PxcDot(edge1, q) * inverse;
    return true;
}
