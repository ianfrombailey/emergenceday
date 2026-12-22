// distances and crossings of simple shapes.
#include "UnGeomTests.h"

#include <cmath>

namespace {

FLOAT SizeSquared(const FVector& v) { return Dot(v, v); }

} // namespace

// 8238c550
void SegmentDistToSegment(FVector startA, FVector endA, FVector startB, FVector endB, FVector& outA, FVector& outB)
{
    const FVector a = endA - startA;
    const FVector b = endB - startB;
    const FVector c = startA - startB;
    // the order of the sums is that of the original
    const auto dot = [](const FVector& u, const FVector& v) { return u.X * v.X + (u.Z * v.Z + u.Y * v.Y); };
    const FLOAT aa = dot(a, a);
    const FLOAT bb = dot(b, b);
    const FLOAT ab = dot(b, a);
    const FLOAT ac = dot(c, a);
    const FLOAT bc = dot(c, b);
    const FLOAT d = bb * aa - ab * ab;

    FLOAT numA, numB;
    FLOAT denA = d, denB = d;
    if (d < 0.0001) {
        // parallel: start with the first point of a
        numA = 0.f;
        denA = 1.f;
        numB = bc;
        denB = bb;
    } else {
        numA = bc * ab - ac * bb;
        numB = bc * aa - ac * ab;
        if (numA < 0.f) {
            numA = 0.f;
            numB = bc;
            denB = bb;
        } else if (numA > denA) {
            numA = denA;
            numB = bc + ab;
            denB = bb;
        }
    }
    // the point on b is outside of the segment: clamp it and look again on a
    if (numB < 0.f || numB > denB) {
        const FLOAT n = numB < 0.f ? -ac : ab - ac;
        numB = numB < 0.f ? 0.f : denB;
        if (n < 0.f) {
            numA = 0.f;
        } else if (n > aa) {
            numA = denA;
        } else {
            numA = n;
            denA = aa;
        }
    }
    const FLOAT timeA = std::fabs(numA) < 0.0001 ? 0.f : numA / denA;
    const FLOAT timeB = std::fabs(numB) < 0.0001 ? 0.f : numB / denB;
    outA = a * timeA + startA;
    outB = b * timeB + startB;
}

// 8238c798
void SphereDistToLine(FVector origin, FLOAT radius, FVector lineOrigin, FVector lineDirection, FVector& outPoint)
{
    const FLOAT a = SizeSquared(lineDirection);
    const FLOAT b = Dot(lineOrigin - origin, lineDirection) * 2.f;
    const FLOAT c = -(Dot(origin, lineOrigin) * 2.f - (SizeSquared(lineOrigin) + SizeSquared(origin))) - radius * radius;
    const FLOAT d = b * b - c * a * 4.f;
    if (d > 0.0001) {
        // of the two crossings the one closer to the start of the line
        const FLOAT root = std::sqrt(d);
        FLOAT time = (root - b) / (a * 2.f);
        const FLOAT other = (-b - root) / (a * 2.f);
        if (std::fabs(other) <= std::fabs(time))
            time = other;
        outPoint = lineDirection * time + lineOrigin;
    } else {
        outPoint = SafeNormal(lineDirection * (b * a * -0.5f) + lineOrigin - origin) * radius + origin;
    }
}
