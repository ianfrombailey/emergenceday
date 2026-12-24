#include "PxcPolygonContact.h"

#include <cmath>

// 82a9dd90
PxcMat34 PxcRotationBetween(const PxcVec3& from, const PxcVec3& to)
{
    const float e = to.y * from.y + (from.x * to.x + from.z * to.z);
    if (!(std::fabs(e) <= 0.9999f))
    {
        // nearly parallel: two reflections, through the axis that is furthest from the direction.
        const float x = std::fabs(from.x), y = std::fabs(from.y), z = std::fabs(from.z);
        PxcVec3 axis = {0.0f, 0.0f, 1.0f};
        if (x < y)
        {
            if (x < z)
                axis = {1.0f, 0.0f, 0.0f};
        }
        else if (y < z)
            axis = {0.0f, 1.0f, 0.0f};
        const PxcVec3 u = PxcSub(axis, from), v = PxcSub(axis, to);
        const float uScale = 2.0f / (u.x * u.x + (u.z * u.z + u.y * u.y));
        const float vScale = 2.0f / (v.x * v.x + (v.z * v.z + v.y * v.y));
        const float both = (v.x * u.x + (v.z * u.z + v.y * u.y)) * vScale * uScale;
        const auto column = [&](float uj, float vj) {
            const auto entry = [&](float ui, float vi) { return vi * both * uj - (vi * vScale * vj + ui * uScale * uj); };
            return PxcVec3{entry(u.x, v.x), entry(u.y, v.y), entry(u.z, v.z)};
        };
        PxcMat34 result = {column(u.x, v.x), column(u.y, v.y), column(u.z, v.z), {0.0f, 0.0f, 0.0f}};
        result.X.x += 1.0f;
        result.Y.y += 1.0f;
        result.Z.z += 1.0f;
        return result;
    }
    const PxcVec3 v = PxcCross(from, to);
    const float h = 1.0f / (e + 1.0f);
    const float hx = v.x * h, hz = v.z * h;
    const float xy = v.y * hx, xz = v.z * hx, yz = v.y * hz;
    return {{v.x * hx + e, xy + v.z, xz - v.y}, {xy - v.z, v.y * v.y * h + e, yz + v.x}, {xz + v.y, yz - v.x, v.z * hz + e}, {0.0f, 0.0f, 0.0f}};
}

// 82a9dcc8, 82a57bf0
bool PxcPointInPolygon(const PxcVec3* points, u32 count, float x, float y)
{
    const PxcVec3* previous = points + count - 1;
    bool previousAbove = previous->y >= y;
    u32 crossings = 0;
    for (u32 i = 0; i < count; ++i)
    {
        const PxcVec3* const current = points + i;
        const bool above = current->y >= y;
        if (above != previousAbove && ((previous->x - current->x) * (current->y - y) > (previous->y - current->y) * (current->x - x)) == above)
        {
            if (crossings == 1)
                return false;
            ++crossings;
        }
        previous = current;
        previousAbove = above;
    }
    return crossings & 1;
}

static PxcMat34 Transposed(const PxcMat34& m)
{
    return {{m.X.x, m.Y.x, m.Z.x}, {m.X.y, m.Y.y, m.Z.y}, {m.X.z, m.Y.z, m.Z.z}, {0.0f, 0.0f, 0.0f}};
}

// 82a9dae0
static PxcMat34 Combine(const PxcMat34& parent, const PxcMat34& child)
{
    return {parent.Rotate(child.X), parent.Rotate(child.Y), parent.Rotate(child.Z), parent.Rotate(child.p)};
}

// turns the plane of a face into the xy plane. Height is where the plane lies along z.
struct FacePlane
{
    PxcMat34 Rotation;
    float Height;

    explicit FacePlane(const PxcFace& face) : Rotation(PxcRotationBetween({0.0f, 0.0f, 1.0f}, *face.Normal)), Height(PxcDot(Rotation.Z, face.Vertices[face.Indices[0]])) {}

    void Flatten(const PxcFace& face, PxcVec3* points) const
    {
        for (u32 i = 0; i < face.VertexCount; ++i)
        {
            const PxcVec3& vertex = face.Vertices[face.Indices[i]];
            points[i].x = PxcDot(Rotation.X, vertex);
            points[i].y = PxcDot(Rotation.Y, vertex);
        }
    }
};

// 82a57cb8: where an edge starting at start crosses the side plane of the edge p0-p1, and how deep that is under it.
static bool CrossEdge(const PxcVec3& p0, const PxcVec3& p1, const PxcVec3& direction, const PxcVec3& normal, u32 first, u32 second, float scale, const PxcVec3& side,
                      float sideDistance, const PxcVec3& start, const PxcVec3& end, PxcVec3& point, float& depth)
{
    const float startHeight = PxcDot(side, start) + sideDistance;
    if (startHeight * (PxcDot(side, end) + sideDistance) > 0.0f)
        return false;
    PxcVec3 along = PxcSub(end, start);
    const float lengthSq = PxcDot(along, along);
    along = lengthSq > 0.0f ? PxcScale(along, 1.0f / std::sqrt(lengthSq)) : PxcVec3{0.0f, 0.0f, 0.0f};
    const float slope = PxcDot(along, side);
    if (slope == 0.0f)
        return false;
    point = PxcAddScaled(start, along, -(startHeight / slope));
    const float* const at = &point.x;
    const float* const from = &p0.x;
    const float* const d = &direction.x;
    depth = ((at[first] - from[first]) * d[second] - (at[second] - from[second]) * d[first]) * scale;
    if (depth < 0.0f)
        return false;
    point = PxcAddScaled(point, normal, -depth);
    return PxcDot(PxcSub(p1, point), PxcSub(p0, point)) < 0.0f;
}

// gives every contact to add, as the world point and the separation. addContact returns true to stop at once.
template<class AddContact>
static bool CollidePolygons(const PxcFace& a, const PxcFace& b, const PxcVec3& normal, const PxcMat34& aToB, const PxcMat34& bToA, const AddContact& addContact)
{
    const PxcVec3 against = {-normal.x, -normal.y, -normal.z};
    PxcVec3 points[256];
    bool touching = false;

    // corners of a, moved along the normal onto the plane of b.
    u32 inside = 0;
    {
        const FacePlane plane(b);
        const PxcMat34 toPlane = Combine(Transposed(plane.Rotation), aToB);
        const PxcVec3 direction = b.World->RotateInverse(against);
        const float slope = PxcDot(direction, *b.Normal);
        if (!(slope > -1e-7 && slope < 1e-7))
        {
            const float scale = 1.0f / slope;
            bool flat = false;
            for (u32 i = 0; i < a.VertexCount; ++i)
            {
                const PxcVec3& vertex = a.Vertices[a.Indices[i]];
                if (toPlane.X.z * vertex.x + toPlane.Y.z * vertex.y + toPlane.Z.z * vertex.z + toPlane.p.z >= plane.Height)
                    continue;
                const PxcVec3 inB = aToB.Transform(vertex);
                const float separation = (PxcDot(*b.Normal, inB) + b.Distance) * scale;
                if (separation >= 0.0f)
                    continue;
                const PxcVec3 onPlane = PxcAddScaled(inB, direction, -separation);
                if (!flat)
                {
                    plane.Flatten(b, points);
                    flat = true;
                }
                if (!PxcPointInPolygon(points, b.VertexCount, PxcDot(plane.Rotation.X, onPlane), PxcDot(plane.Rotation.Y, onPlane)))
                    continue;
                ++inside;
                touching = true;
                if (addContact(a.World->Transform(vertex), separation))
                    return true;
            }
        }
        if (inside == a.VertexCount)
            return touching;
    }

    // corners of b over a.
    inside = 0;
    {
        const FacePlane plane(a);
        const PxcMat34 toPlane = Combine(Transposed(plane.Rotation), bToA);
        bool flat = false;
        for (u32 i = 0; i < b.VertexCount; ++i)
        {
            const PxcVec3& vertex = b.Vertices[b.Indices[i]];
            const PxcVec3 onPlane = toPlane.Transform(vertex);
            if (onPlane.z >= plane.Height)
                continue;
            if (!flat)
            {
                plane.Flatten(a, points);
                flat = true;
            }
            if (!PxcPointInPolygon(points, a.VertexCount, onPlane.x, onPlane.y))
                continue;
            ++inside;
            touching = true;
            if (addContact(b.World->Transform(vertex), onPlane.z - plane.Height))
                return true;
        }
        if (inside == b.VertexCount)
            return touching;
    }

    // edges of a against the side planes of b.
    for (u32 i = 0; i < b.VertexCount; ++i)
        points[i] = bToA.Transform(b.Vertices[b.Indices[i]]);
    const float* const n = &a.Normal->x;
    for (u32 i = 0; i < b.VertexCount; ++i)
    {
        const PxcVec3& p0 = points[i];
        const PxcVec3& p1 = points[i + 1 < b.VertexCount ? i + 1 : 0];
        const PxcVec3 direction = PxcSub(p1, p0);
        PxcVec3 side = PxcCross(direction, *a.Normal);
        const float lengthSq = PxcDot(side, side);
        side = lengthSq > 0.0f ? PxcScale(side, 1.0f / std::sqrt(lengthSq)) : PxcVec3{0.0f, 0.0f, 0.0f};
        const float sideDistance = -PxcDot(side, p0);

        const float x = std::fabs(side.x), y = std::fabs(side.y), z = std::fabs(side.z);
        u32 first = 2, second = 1;
        if (y > x && y > z)
            second = 0;
        else if (z > x)
        {
            first = 1;
            second = 0;
        }
        const float* const d = &direction.x;
        const float scale = 1.0f / (n[first] * d[second] - n[second] * d[first]);
        for (u32 j = 0; j < a.VertexCount; ++j)
        {
            PxcVec3 point;
            float depth;
            const PxcVec3& start = a.Vertices[a.Indices[j]];
            const PxcVec3& end = a.Vertices[a.Indices[j + 1 < a.VertexCount ? j + 1 : 0]];
            if (!CrossEdge(p0, p1, direction, *a.Normal, first, second, scale, side, sideDistance, start, end, point, depth))
                continue;
            touching = true;
            if (addContact(a.World->Transform(point), -depth))
                return true;
        }
    }
    return touching;
}

// 82a9e018
bool PxcContactPolygonPolygon(const PxcFace& a, const PxcFace& b, const PxcVec3& normal, const PxcMat34& aToB, const PxcMat34& bToA, u32 featureA, u32 featureB,
                              bool flip, PxcContactBuffer& contacts)
{
    const PxcVec3 contactNormal = flip ? PxcVec3{-normal.x, -normal.y, -normal.z} : normal;
    return CollidePolygons(a, b, normal, aToB, bToA, [&](const PxcVec3& point, float separation) {
        contacts.Add(point, contactNormal, separation, featureA, featureB);
        return false;
    });
}

// 82a57f60
bool PxcPolygonsTouch(const PxcFace& a, const PxcFace& b, const PxcVec3& normal, const PxcMat34& aToB, const PxcMat34& bToA)
{
    return CollidePolygons(a, b, normal, aToB, bToA, [](const PxcVec3&, float) { return true; });
}
