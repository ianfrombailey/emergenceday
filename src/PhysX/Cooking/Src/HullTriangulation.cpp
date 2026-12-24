// the hull of a cloud of points, from a delaunay mesh of tetrahedra that keeps only those at the corners put around the cloud.
#include "CookedHull.h"
#include "HullTriangles.h"
#include "VertexWelder.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>

namespace
{
constexpr s32 NONE = -1;
constexpr size_t MAX_FACES = 0x1c3;

struct Point
{
    f64 x[3];
};

struct Tetrahedron
{
    s32 Vertices[4];    // the first one is negative when it was taken out
    f64 Center[3];
    f64 Square;         // of the radius
};

using Face = std::array<s32, 3>;

// moves each point by a little, so that no five of them are on one sphere.
void Jitter(std::vector<Point>& points, u32 count, f64 scale)
{
    u32 seed = 0x16f;
    const auto next = [&seed] {
        seed = seed * 0x7ff8a3ed + 0x2aa01d31;
        return std::fma(-static_cast<f64>(seed & 0xffff), 1.0 / 32767.0, 0.5);
    };
    for (u32 i = 0; i < count; ++i)
        for (f64& value : points[i].x)
            value = std::fma(next(), scale, value);
}

// puts four corners behind the points, far around them.
void AddOuterCorners(std::vector<Point>& points, const f64 (&extent)[3], const f64 (&low)[3])
{
    for (s32 corner = 0; corner < 4; ++corner)
    {
        Point p;
        for (s32 k = 0; k < 3; ++k)
            p.x[k] = std::fma(corner == k ? 80.0 : -10.0, extent[k], low[k]);
        points.push_back(p);
    }
}

void SetSphere(Tetrahedron& tetra, const Face& face, const Point& p, const std::vector<Point>& points)
{
    f64 a[3][3], b[3];
    for (s32 j = 0; j < 3; ++j)
    {
        b[j] = 0.0;
        for (s32 k = 0; k < 3; ++k)
        {
            const f64 at = points[face[j]].x[k];
            a[j][k] = at - p.x[k];
            b[j] = std::fma((at + p.x[k]) * a[j][k], 0.5, b[j]);
        }
    }
    const auto minus = [](f64 x, f64 y, f64 z, f64 w) { return std::fma(x, y, -(z * w)); };
    const f64 m0 = minus(a[2][2], a[1][0], a[2][0], a[1][2]);
    const f64 m1 = minus(a[2][1], a[1][0], a[2][0], a[1][1]);
    const f64 m2 = minus(a[2][2], a[1][1], a[2][1], a[1][2]);
    const f64 m3 = minus(a[2][2], b[1], b[2], a[1][2]);
    const f64 m4 = minus(b[2], a[1][0], a[2][0], b[1]);
    const f64 p0 = a[2][1] * b[1];
    const f64 p1 = b[2] * a[1][1];
    const f64 inverse = 1.0 / std::fma(m1, a[0][2], minus(m2, a[0][0], m0, a[0][1]));
    tetra.Center[0] = std::fma(p0 - p1, a[0][2], minus(m2, b[0], m3, a[0][1])) * inverse;
    tetra.Center[1] = std::fma(m4, a[0][2], minus(m3, a[0][0], m0, b[0])) * inverse;
    tetra.Center[2] = std::fma(m1, b[0], minus(p1 - p0, a[0][0], m4, a[0][1])) * inverse;
    tetra.Square = 0.0;
    for (s32 k = 0; k < 3; ++k)
    {
        const f64 d = p.x[k] - tetra.Center[k];
        tetra.Square = std::fma(d, d, tetra.Square);
    }
}

bool IsInSphere(const Tetrahedron& tetra, const Point& p)
{
    f64 left = tetra.Square;
    for (s32 k = 0; k < 3; ++k)
    {
        const f64 d = p.x[k] - tetra.Center[k];
        left = std::fma(-d, d, left);
        if (left < 0.0)
            return false;
    }
    return true;
}

// a face that comes a second time lies between two tetrahedra, and both go.
bool ToggleFace(std::vector<Face>& faces, const Face& face)
{
    if (faces.size() > 3)
    {
        const auto same = std::find(faces.begin(), faces.end(), face);
        if (same != faces.end())
        {
            *same = faces.back();
            faces.pop_back();
            return true;
        }
    }
    if (faces.size() == MAX_FACES)
        return false;
    faces.push_back(face);
    return true;
}

bool MakeTetrahedra(std::vector<Point>& points, u32 count, std::vector<HullTriangle>& triangles)
{
    f64 low[3], extent[3];
    for (s32 k = 0; k < 3; ++k)
    {
        const auto order = [k](const Point& a, const Point& b) { return a.x[k] < b.x[k]; };
        const auto range = std::minmax_element(points.begin(), points.end(), order);
        low[k] = range.first->x[k];
        extent[k] = range.second->x[k] - low[k];
    }
    Jitter(points, count, std::max({extent[0], extent[1], extent[2]}) * 1e-5);
    AddOuterCorners(points, extent, low);

    const s32 first = static_cast<s32>(count);
    std::vector<Tetrahedron> tetrahedra(1, {{first, first + 1, first + 2, first + 3}, {0.0, 0.0, 0.0}, FLT_MAX});
    std::vector<s32> unused;
    std::vector<Face> faces;
    for (s32 i = 0; i < first; ++i)
    {
        faces.clear();
        for (size_t t = 0; t < tetrahedra.size(); ++t)
        {
            Tetrahedron& tetra = tetrahedra[t];
            if (tetra.Vertices[0] < 0 || !IsInSphere(tetra, points[i]))
                continue;
            unused.push_back(static_cast<s32>(t));
            const s32* const v = tetra.Vertices;
            for (const Face& face : {Face{v[1], v[2], v[3]}, Face{v[0], v[2], v[3]}, Face{v[0], v[1], v[3]}, Face{v[0], v[1], v[2]}})
                if (!ToggleFace(faces, face))
                    return false;
            tetra.Vertices[0] = NONE;
        }
        for (const Face& face : faces)
        {
            if (face[0] < first)
                continue;
            if (unused.empty())
            {
                unused.push_back(static_cast<s32>(tetrahedra.size()));
                tetrahedra.emplace_back();
            }
            Tetrahedron& tetra = tetrahedra[unused.back()];
            unused.pop_back();
            SetSphere(tetra, face, points[i], points);
            std::copy(face.begin(), face.end(), tetra.Vertices);
            tetra.Vertices[3] = i;
        }
    }
    for (const Tetrahedron& tetra : tetrahedra)
        if (tetra.Vertices[0] >= 0 && tetra.Vertices[1] < first)
            triangles.push_back({{static_cast<u32>(tetra.Vertices[1]), static_cast<u32>(tetra.Vertices[2]),
                                  static_cast<u32>(tetra.Vertices[3])}});
    return true;
}
}

bool CookedHull::Triangulate(const NxVec3* cloud, u32 cloudCount)
{
    const std::vector<NxVec3> welded = WeldPoints(cloud, cloudCount).Points;
    const u32 count = static_cast<u32>(welded.size());
    if (!count)
        return false;
    std::vector<Point> points;
    for (const NxVec3& p : welded)
        points.push_back({{p.x, p.y, p.z}});
    Triangles.clear();
    if (!MakeTetrahedra(points, count, Triangles))
        return false;
    CheckEqualTriangles(Triangles, true);
    CheckOrientation(welded, Triangles, true);

    std::vector<u32> remap(count, 0);
    for (const HullTriangle& triangle : Triangles)
        for (u32 vertex : triangle.V)
            remap[vertex] = 1;
    Vertices.clear();
    for (u32 i = 0; i < count; ++i)
        if (remap[i])
        {
            remap[i] = static_cast<u32>(Vertices.size());
            Vertices.push_back(welded[i]);
        }
    for (HullTriangle& triangle : Triangles)
        for (u32& vertex : triangle.V)
            vertex = remap[vertex];
    if (!RemoveSlivers(Triangles, Vertices, true) || !FindPolygons())
        return false;
    Center = HullCenter(Triangles, Vertices);
    return CheckConvexity();
}
