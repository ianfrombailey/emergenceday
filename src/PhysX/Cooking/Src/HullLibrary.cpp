#include "HullLibrary.h"

#include "NxFoundation.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <iterator>
#include <memory>
#include <vector>

namespace
{
constexpr NxReal DEGREE = 0.017453292f;
constexpr NxReal PAPER_WIDTH = 0.001f;
constexpr NxReal VOLUME_EPSILON = 1e-20f;
constexpr NxReal SIZE_EPSILON = 1e-6f;
constexpr NxReal MIN_ADJACENT_ANGLE = 3.0f;     // 82bb5178, in degrees
constexpr NxReal BEVEL_ANGLE = 120.0f;
constexpr int MAX_HULL_PLANES = 35;

// the order of the sum counts for the last bit.
NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + (a.z * b.z + a.y * b.y); }
NxReal Length(const NxVec3& v) { return std::sqrt(Dot(v, v)); }
bool IsZero(const NxVec3& v) { return v.x == 0.0f && v.y == 0.0f && v.z == 0.0f; }

NxVec3 Min(const NxVec3& a, const NxVec3& b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
NxVec3 Max(const NxVec3& a, const NxVec3& b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }

// 829352a0
NxVec3 Normalize(const NxVec3& v)
{
    const NxReal length = Length(v);
    return v * (1.0f / (length != 0.0f ? length : 0.1f));
}

// 829356c8
NxVec3 TriangleNormal(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2)
{
    const NxVec3 cross = (v1 - v0).Cross(v2 - v1);
    const NxReal length = Length(cross);
    return length == 0.0f ? NxVec3(1.0f, 0.0f, 0.0f) : cross * (1.0f / length);
}

NxReal SquaredArea(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2)
{
    const NxVec3 cross = (v0 - v1).Cross(v2 - v0);
    return Dot(cross, cross);
}

// 82917a80: some vector at a right angle.
NxVec3 Orthogonal(const NxVec3& v)
{
    const NxVec3 a = v.Cross({0.0f, 0.0f, 1.0f});
    const NxVec3 b = v.Cross({0.0f, 1.0f, 0.0f});
    return Normalize(Length(a) > Length(b) ? a : b);
}

// 82935348
void Invert(const NxReal (&a)[3][3], NxReal (&out)[3][3])
{
    const NxReal determinant = a[0][2] * a[1][0] * a[2][1] + (a[0][0] * a[1][1] * a[2][2] + a[0][1] * a[1][2] * a[2][0])
        - a[0][0] * a[1][2] * a[2][1] - a[2][2] * a[0][1] * a[1][0] - a[1][1] * a[2][0] * a[0][2];
    const NxReal scale = 1.0f / determinant;
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            const int i1 = (i + 1) % 3, i2 = (i + 2) % 3, j1 = (j + 1) % 3, j2 = (j + 2) % 3;
            out[j][i] = (a[i2][j2] * a[i1][j1] - a[i2][j1] * a[i1][j2]) * scale;
        }
    }
}

// 829355d0
NxVec3 IntersectPlanes(const NxPlane& p0, const NxPlane& p1, const NxPlane& p2)
{
    const NxReal rows[3][3] = {
        {p0.normal.x, p1.normal.x, p2.normal.x},
        {p0.normal.y, p1.normal.y, p2.normal.y},
        {p0.normal.z, p1.normal.z, p2.normal.z}};
    NxReal m[3][3];
    Invert(rows, m);
    return {m[0][0] * -p0.d + (m[2][0] * -p2.d + m[1][0] * -p1.d),
        m[0][1] * -p0.d + (m[2][1] * -p2.d + m[1][1] * -p1.d),
        m[0][2] * -p0.d + (m[2][2] * -p2.d + m[1][2] * -p1.d)};
}

// 82917d90
int FurthestPoint(const NxVec3* points, int count, const NxVec3& direction)
{
    int best = 0;
    for (int i = 1; i < count; ++i)
    {
        if (Dot(points[i], direction) > Dot(points[best], direction))
            best = i;
    }
    return best;
}

enum PointState : u8
{
    POINT_REJECTED = 0,
    POINT_ALLOWED = 1,
    POINT_SURE = 3,
};

// 82918140
int FurthestAllowedPoint(const NxVec3* points, int count, const NxVec3& direction, const std::vector<u8>& state)
{
    int best = -1;
    for (int i = 0; i < count; ++i)
    {
        if (state[i] != POINT_REJECTED && (best == -1 || Dot(points[i], direction) > Dot(points[best], direction)))
            best = i;
    }
    return best;
}

// 82918bd8: the furthest point that stays furthest when the direction is tilted a little, so no point in a flat face or edge.
int FurthestStablePoint(const NxVec3* points, int count, const NxVec3& direction, std::vector<u8>& state)
{
    for (;;)
    {
        const int best = FurthestAllowedPoint(points, count, direction, state);
        if (state[best] == POINT_SURE)
            return best;
        const NxVec3 u = Orthogonal(direction);
        const NxVec3 v = u.Cross(direction);
        const auto tilted = [&](NxReal angle) {
            const NxReal sine = std::sin(angle * DEGREE);
            const NxReal cosine = std::cos(angle * DEGREE);
            return FurthestAllowedPoint(points, count, direction + (u * sine + v * cosine) * 0.025f, state);
        };
        int last = -1;
        for (NxReal angle = 0.0f; angle <= 360.0f; angle += 45.0f)
        {
            const int found = tilted(angle);
            if (last == best && found == best)
            {
                state[best] = POINT_SURE;
                return best;
            }
            if (last != -1 && last != found)
            {
                int fineLast = last;
                for (NxReal fine = angle - 40.0f; fine <= angle; fine += 5.0f)
                {
                    const int fineFound = tilted(fine);
                    if (fineLast == best && fineFound == best)
                    {
                        state[best] = POINT_SURE;
                        return best;
                    }
                    fineLast = fineFound;
                }
            }
            last = found;
        }
        state[best] = POINT_REJECTED;
    }
}

// 82917bf8
bool HasVolume(const NxVec3* points, int p0, int p1, int p2, int p3)
{
    const NxVec3 cross = (points[p1] - points[p0]).Cross(points[p2] - points[p0]);
    if (Length(cross) < VOLUME_EPSILON)
        return false;
    const NxReal height = Dot(Normalize(cross), points[p3] - points[p0]);
    return height > VOLUME_EPSILON || height < -VOLUME_EPSILON;
}

struct HullTriangle
{
    int V[3];                           // 00
    int N[3];                           // 0c: the triangle over the edge across from each corner
    int Id;                             // 18
    int Furthest = -1;                  // 1c: the point furthest above
    NxReal Rise = 0.0f;                 // 20

    bool Has(int vertex) const { return V[0] == vertex || V[1] == vertex || V[2] == vertex; }

    // 82917b38
    int& Neighbour(int a, int b)
    {
        for (int i = 0; i < 3; ++i)
        {
            const int i1 = (i + 1) % 3, i2 = (i + 2) % 3;
            if ((V[i] == a && V[i1] == b) || (V[i] == b && V[i1] == a))
                return N[i2];
        }
        static int none = -1;
        return none;
    }
};

// grows a tetrahedron point by point until nothing is left outside.
class TriangleHull
{
public:
    TriangleHull(const NxVec3* points, int count) : Points(points), Count(count) {}

    bool Build(int vertexLimit);                                // 8291ad98
    bool MakeBevelledPlanes(std::vector<NxPlane>& planes);      // 8291b930
    std::vector<u32> GetIndices() const;

private:
    bool FindSimplex(int (&p)[4]);                              // 8291a990
    HullTriangle* Add(int v0, int v1, int v2);
    void Drop(int id) { Triangles[id].reset(); }
    void Extrude(int id, int vertex);                           // 8291a688
    void RemoveBackToBack(int s, int t);                        // 8291a5f0
    HullTriangle* FindHighest(NxReal epsilon);                  // 82918788
    void FindFurthest(HullTriangle& triangle);
    NxVec3 Normal(const HullTriangle& t) const { return TriangleNormal(Points[t.V[0]], Points[t.V[1]], Points[t.V[2]]); }
    bool Above(const HullTriangle& t, const NxVec3& point, NxReal epsilon) const
    {
        return Dot(Normal(t), point - Points[t.V[0]]) > epsilon;
    }

    const NxVec3* Points;
    int Count;
    std::vector<u8> State;
    std::vector<std::unique_ptr<HullTriangle>> Triangles;       // 82bd2794
};

// 8291a578
HullTriangle* TriangleHull::Add(int v0, int v1, int v2)
{
    const int id = static_cast<int>(Triangles.size());
    Triangles.push_back(std::unique_ptr<HullTriangle>(new HullTriangle{{v0, v1, v2}, {-1, -1, -1}, id}));
    return Triangles.back().get();
}

// 8291a5f0, with 82918670: joins the neighbours of two triangles that lie on each other.
void TriangleHull::RemoveBackToBack(int sId, int tId)
{
    HullTriangle& s = *Triangles[sId];
    HullTriangle& t = *Triangles[tId];
    for (int i = 0; i < 3; ++i)
    {
        const int a = s.V[(i + 1) % 3], b = s.V[(i + 2) % 3];
        Triangles[s.Neighbour(a, b)]->Neighbour(b, a) = t.Neighbour(b, a);
        Triangles[t.Neighbour(b, a)]->Neighbour(a, b) = s.Neighbour(a, b);
    }
    Drop(sId);
    Drop(tId);
}

void TriangleHull::Extrude(int id, int vertex)
{
    const HullTriangle old = *Triangles[id];
    const int first = static_cast<int>(Triangles.size());
    for (int i = 0; i < 3; ++i)
    {
        const int a = old.V[(i + 1) % 3], b = old.V[(i + 2) % 3];
        HullTriangle* added = Add(vertex, a, b);
        added->N[0] = old.N[i];
        added->N[1] = first + (i + 1) % 3;
        added->N[2] = first + (i + 2) % 3;
        Triangles[old.N[i]]->Neighbour(a, b) = first + i;
    }
    for (int i = 0; i < 3; ++i)
    {
        const int neighbour = Triangles[first + i]->N[0];
        if (Triangles[neighbour]->Has(vertex))
            RemoveBackToBack(first + i, neighbour);
    }
    Drop(id);
}

HullTriangle* TriangleHull::FindHighest(NxReal epsilon)
{
    HullTriangle* best = nullptr;
    for (const auto& triangle : Triangles)
    {
        if (!best || (triangle && best->Rise < triangle->Rise))
            best = triangle.get();
    }
    return best && best->Rise > epsilon ? best : nullptr;
}

bool TriangleHull::FindSimplex(int (&p)[4])
{
    const auto furthest = [this](const NxVec3& direction) { return FurthestStablePoint(Points, Count, direction, State); };
    const NxVec3 start(0.01f, 0.02f, 1.0f);
    p[0] = furthest(start);
    p[1] = furthest(-start);
    const NxVec3 axis = Points[p[0]] - Points[p[1]];
    if (p[0] == p[1] || IsZero(axis))
        return false;

    const NxVec3 a = NxVec3(1.0f, 0.02f, 0.0f).Cross(axis);
    const NxVec3 b = NxVec3(-0.02f, 1.0f, 0.0f).Cross(axis);
    const NxVec3 side = Normalize(Length(a) > Length(b) ? a : b);
    p[2] = furthest(side);
    if (p[2] == p[0] || p[2] == p[1])
        p[2] = furthest(-side);
    if (p[2] == p[0] || p[2] == p[1])
        return false;

    const NxVec3 up = Normalize((Points[p[2]] - Points[p[0]]).Cross(axis));
    const auto isNew = [&p] { return p[3] != p[0] && p[3] != p[1] && p[3] != p[2]; };
    p[3] = furthest(up);
    if (!isNew() || !HasVolume(Points, p[0], p[1], p[2], p[3]))
        p[3] = furthest(-up);
    if (!isNew())
        return false;
    if (Dot(Points[p[3]] - Points[p[0]], (Points[p[1]] - Points[p[0]]).Cross(Points[p[2]] - Points[p[0]])) < 0.0f)
        std::swap(p[2], p[3]);
    return true;
}

void TriangleHull::FindFurthest(HullTriangle& triangle)
{
    const NxVec3 normal = Normal(triangle);
    triangle.Furthest = FurthestStablePoint(Points, Count, normal, State);
    triangle.Rise = Dot(normal, Points[triangle.Furthest] - Points[triangle.V[0]]);
}

bool TriangleHull::Build(int vertexLimit)
{
    if (Count < 4)
        return false;
    if (vertexLimit == 0)
        vertexLimit = 1000000000;
    State.assign(Count, POINT_ALLOWED);
    std::vector<bool> used(Count);
    NxVec3 min = Points[0], max = Points[0];
    for (int i = 0; i < Count; ++i)
    {
        min = Min(min, Points[i]);
        max = Max(max, Points[i]);
    }
    const NxReal epsilon = Length(max - min) * PAPER_WIDTH;

    int p[4];
    if (!FindSimplex(p))
        return false;
    const NxVec3 center = (Points[p[0]] + Points[p[1]] + Points[p[2]] + Points[p[3]]) * (1.0f / 4.0f);
    static constexpr int CORNERS[4][3] = {{2, 3, 1}, {3, 2, 0}, {0, 1, 3}, {1, 0, 2}};
    for (const auto& corner : CORNERS)
    {
        HullTriangle* triangle = Add(p[corner[0]], p[corner[1]], p[corner[2]]);
        std::copy(std::begin(corner), std::end(corner), triangle->N);
    }
    for (int i = 0; i < 4; ++i)
    {
        used[p[i]] = true;
        FindFurthest(*Triangles[i]);
    }

    for (vertexLimit -= 4; vertexLimit > 0; --vertexLimit)
    {
        HullTriangle* highest = FindHighest(epsilon);
        if (!highest)
            break;
        const int vertex = highest->Furthest;
        used[vertex] = true;
        for (size_t i = Triangles.size(); i--;)
        {
            if (Triangles[i] && Above(*Triangles[i], Points[vertex], epsilon * 0.01f))
                Extrude(static_cast<int>(i), vertex);
        }

        // a new triangle that is flipped or a sliver takes the one behind it along.
        for (size_t i = Triangles.size(); i--;)
        {
            if (!Triangles[i])
                continue;
            const HullTriangle& t = *Triangles[i];
            if (!t.Has(vertex))
                break;
            if (Above(t, center, epsilon * 0.01f)
                || Length((Points[t.V[1]] - Points[t.V[0]]).Cross(Points[t.V[2]] - Points[t.V[1]])) < epsilon * epsilon * 0.1f)
            {
                Extrude(t.N[0], vertex);
                i = Triangles.size();
            }
        }

        for (size_t i = Triangles.size(); i--;)
        {
            if (!Triangles[i])
                continue;
            HullTriangle& t = *Triangles[i];
            if (t.Furthest >= 0)
                break;
            const NxVec3 normal = Normal(t);
            t.Furthest = FurthestStablePoint(Points, Count, normal, State);
            if (used[t.Furthest])
                t.Furthest = -1;
            else
                t.Rise = Dot(normal, Points[t.Furthest] - Points[t.V[0]]);
        }
    }
    return true;
}

// 8291b780
std::vector<u32> TriangleHull::GetIndices() const
{
    std::vector<u32> indices;
    for (const auto& triangle : Triangles)
    {
        if (triangle)
            indices.insert(indices.end(), std::begin(triangle->V), std::end(triangle->V));
    }
    return indices;
}

bool TriangleHull::MakeBevelledPlanes(std::vector<NxPlane>& planes)
{
    const NxReal minCosine = std::cos(MIN_ADJACENT_ANGLE * DEGREE);
    const NxReal bevelCosine = std::cos(BEVEL_ANGLE * DEGREE);
    const auto makePlane = [this](const HullTriangle& t) { return NxPlane(Points[t.V[0]], Normal(t)); };
    const auto fixDistance = [](NxPlane& plane, const NxVec3& point) { plane.d = -Dot(plane.normal, point); };

    std::vector<NxPlane> bevels;
    for (const auto& t : Triangles)
    {
        if (!t)
            continue;
        const NxVec3 normal = Normal(*t);
        for (int j = 0; j < 3; ++j)
        {
            if (t->N[j] < t->Id)
                continue;
            const NxVec3 other = Normal(*Triangles[t->N[j]]);
            if (Dot(other, normal) >= bevelCosine)
                continue;
            const NxVec3 edge = Points[t->V[(j + 2) % 3]] - Points[t->V[(j + 1) % 3]];
            NxPlane bevel;
            bevel.normal = IsZero(edge) ? other + normal : other.Cross(edge) + edge.Cross(normal);
            if (IsZero(bevel.normal))
                return false;
            bevel.normal = Normalize(bevel.normal);
            fixDistance(bevel, Points[FurthestPoint(Points, Count, bevel.normal)]);
            bevels.push_back(bevel);
        }
    }

    // of two triangles in almost the same plane the bigger one stays.
    const auto area = [this](const HullTriangle& t) { return SquaredArea(Points[t.V[0]], Points[t.V[1]], Points[t.V[2]]); };
    for (size_t i = 0; i < Triangles.size(); ++i)
    {
        for (size_t j = i + 1; j < Triangles.size(); ++j)
        {
            if (!Triangles[i] || !Triangles[j] || Dot(Normal(*Triangles[i]), Normal(*Triangles[j])) <= minCosine)
                continue;
            Triangles[area(*Triangles[i]) < area(*Triangles[j]) ? i : j].reset();
        }
    }

    for (const auto& t : Triangles)
    {
        if (!t)
            continue;
        NxPlane plane = makePlane(*t);
        fixDistance(plane, Points[t->V[0]]);
        planes.push_back(plane);
    }
    for (const NxPlane& bevel : bevels)
    {
        const bool known = std::any_of(planes.begin(), planes.end(),
            [&](const NxPlane& plane) { return Dot(bevel.normal, plane.normal) > minCosine; });
        if (!known)
            planes.push_back(bevel);
    }
    return true;
}

// a convex solid as half edges, cut plane by plane.
struct HullSolid
{
    struct HalfEdge
    {
        s16 Twin = -1;
        u8 V = 0;
        u8 P = 0;
    };

    static std::unique_ptr<HullSolid> MakeBox(const NxVec3& min, const NxVec3& max);    // 829195a8
    // null when the cut goes wrong.
    std::unique_ptr<HullSolid> Cut(const NxPlane& slice, NxReal epsilon) const;         // 829199d8
    bool IsIntact(NxReal epsilon) const;                                                // 829181e8
    int FindCuttingPlane(const std::vector<NxPlane>& planes, NxReal minCut, NxReal epsilon) const;  // 82918438

    // the next edge of the same face, from the start of the face behind its last.
    int Next(int edge, int start) const
    {
        const int next = edge + 1;
        return next < static_cast<int>(Edges.size()) && Edges[next].P == Edges[start].P ? next : start;
    }

    std::vector<NxVec3> Vertices;       // 00
    std::vector<HalfEdge> Edges;        // 0c
    std::vector<NxPlane> Facets;        // 18
};

// 829195a8, with 82918f18
std::unique_ptr<HullSolid> HullSolid::MakeBox(const NxVec3& min, const NxVec3& max)
{
    auto box = std::make_unique<HullSolid>();
    for (int i = 0; i < 8; ++i)
        box->Vertices.emplace_back(i & 4 ? max.x : min.x, i & 2 ? max.y : min.y, i & 1 ? max.z : min.z);
    const auto plane = [](NxReal x, NxReal y, NxReal z, NxReal d) {
        NxPlane result;
        result.normal = {x, y, z};
        result.d = d;
        return result;
    };
    box->Facets = {plane(-1.0f, 0.0f, 0.0f, min.x), plane(1.0f, 0.0f, 0.0f, -max.x), plane(0.0f, -1.0f, 0.0f, min.y),
        plane(0.0f, 1.0f, 0.0f, -max.y), plane(0.0f, 0.0f, -1.0f, min.z), plane(0.0f, 0.0f, 1.0f, -max.z)};
    box->Edges = {
        {11, 0, 0}, {23, 1, 0}, {15, 3, 0}, {16, 2, 0},
        {13, 6, 1}, {21, 7, 1}, {9, 5, 1}, {18, 4, 1},
        {19, 0, 2}, {6, 4, 2}, {20, 5, 2}, {0, 1, 2},
        {22, 3, 3}, {4, 7, 3}, {17, 6, 3}, {2, 2, 3},
        {3, 0, 4}, {14, 2, 4}, {7, 6, 4}, {8, 4, 4},
        {10, 1, 5}, {5, 5, 5}, {12, 7, 5}, {1, 3, 5}};
    return box;
}

std::unique_ptr<HullSolid> HullSolid::Cut(const NxPlane& slice, NxReal epsilon) const
{
    enum Side : u8 { ON = 0, UNDER = 1, OVER = 2 };
    struct Border
    {
        int Edge, V0, V1;
    };

    auto under = std::make_unique<HullSolid>();
    std::vector<Side> sides(Vertices.size());
    std::vector<int> vertexMap(Vertices.size(), -1);
    for (size_t i = 0; i < Vertices.size(); ++i)
    {
        const NxReal distance = Dot(Vertices[i], slice.normal) + slice.d;
        sides[i] = distance > epsilon ? OVER : distance < -epsilon ? UNDER : ON;
        if (sides[i] == OVER)
            continue;
        vertexMap[i] = static_cast<int>(under->Vertices.size());
        under->Vertices.push_back(Vertices[i]);
    }

    std::vector<int> edgeMap(Edges.size(), -1);
    std::vector<Border> borders;
    std::vector<HalfEdge>& out = under->Edges;
    int start = 0;
    for (size_t face = 0; face < Facets.size(); ++face)
    {
        const u8 outFace = static_cast<u8>(under->Facets.size());
        const auto addEdge = [&](int vertex) {
            out.push_back({-1, static_cast<u8>(vertex), outFace});
            return static_cast<int>(out.size()) - 1;
        };
        // adds the part of an edge that is left and joins it to its twin when that one is done.
        const auto keepEdge = [&](int edge, int vertex) {
            const int added = addEdge(vertex);
            edgeMap[edge] = added;
            if (Edges[edge].Twin < edge)
            {
                const int twin = edgeMap[Edges[edge].Twin];
                out[added].Twin = static_cast<s16>(twin);
                out[twin].Twin = static_cast<s16>(added);
            }
        };
        const auto cutEdge = [&](const HalfEdge& edge) {
            under->Vertices.push_back(IntersectPlanes(Facets[edge.P], Facets[Edges[edge.Twin].P], slice));
            return static_cast<int>(under->Vertices.size()) - 1;
        };

        int faceSides = 0, leaves = -1, enters = -1, border = -1;
        int e0 = start;
        do
        {
            const int e1 = Next(e0, start);
            const HalfEdge& edge0 = Edges[e0];
            const Side side0 = sides[edge0.V], side1 = sides[Edges[e1].V];
            faceSides |= side0;
            if (side0 == OVER && side1 == OVER)
            {
            }
            else if ((side0 | side1) == UNDER)
            {
                keepEdge(e0, vertexMap[edge0.V]);
            }
            else if (side0 == ON && side1 == ON)
            {
                if (sides[Edges[Next(e1, start)].V] == UNDER)
                {
                    leaves = vertexMap[edge0.V];
                    enters = vertexMap[Edges[e1].V];
                    border = addEdge(leaves);
                    edgeMap[e0] = border;
                }
            }
            else if (side0 == UNDER)
            {
                keepEdge(e0, vertexMap[edge0.V]);
                leaves = edge0.Twin < e0 ? out[edgeMap[edge0.Twin]].V : cutEdge(edge0);
                border = addEdge(leaves);
            }
            else if (side0 == ON)
            {
                leaves = vertexMap[edge0.V];
                // the corner only stays when a part of the face is under the plane.
                for (int k = start; !(faceSides & UNDER) && k < static_cast<int>(Edges.size()) && Edges[k].P == edge0.P; ++k)
                    faceSides |= sides[Edges[k].V];
                if (faceSides & UNDER)
                    border = addEdge(leaves);
            }
            else if (side1 == UNDER)
            {
                if (enters != -1)
                    return nullptr;
                enters = e0 < edge0.Twin ? cutEdge(edge0) : out[edgeMap[edge0.Twin] + 1].V;
                keepEdge(e0, enters);
            }
            else
            {
                enters = vertexMap[Edges[e1].V];
            }
            e0 = e1;
        } while (e0 != start);

        const u8 current = Edges[start].P;
        while (start < static_cast<int>(Edges.size()) && Edges[start].P == current)
            ++start;
        if (faceSides & UNDER)
            under->Facets.push_back(Facets[face]);
        if (leaves >= 0 && faceSides & UNDER)
            borders.push_back({border, enters, leaves});
    }

    // the borders of the cut make up the new face, each starts where the last one ends.
    for (size_t i = 0; i + 1 < borders.size(); ++i)
    {
        const auto next = std::find_if(borders.begin() + i + 1, borders.end(),
            [&](const Border& border) { return borders[i].V1 == border.V0; });
        if (next == borders.end())
            return nullptr;
        std::swap(borders[i + 1], *next);
    }
    if (!borders.empty())
        under->Facets.push_back(slice);
    for (const Border& border : borders)
    {
        out[border.Edge].Twin = static_cast<s16>(out.size());
        out.push_back({static_cast<s16>(border.Edge), static_cast<u8>(border.V0), static_cast<u8>(under->Facets.size() - 1)});
    }
    return under;
}

bool HullSolid::IsIntact(NxReal epsilon) const
{
    for (const HalfEdge& edge : Edges)
    {
        if (edge.Twin == 255 || edge.Twin == -1)
            return false;
    }
    int start = 0;
    for (int i = 0; i < static_cast<int>(Edges.size()); ++i)
    {
        const NxPlane& plane = Facets[Edges[i].P];
        const NxReal distance = Dot(Vertices[Edges[i].V], plane.normal) + plane.d;
        if (distance > epsilon || distance < -epsilon)
            return false;
        if (Edges[start].P != Edges[i].P)
            start = i;
        const int i1 = Next(i, start), i2 = Next(i1, start);
        // two edges back and forth are left when a cut only touches an edge.
        if (i == i2)
            continue;
        const NxVec3 normal = TriangleNormal(Vertices[Edges[i].V], Vertices[Edges[i1].V], Vertices[Edges[i2].V]);
        if (Dot(normal, plane.normal) <= 0.0f)
            return false;
    }
    return true;
}

int HullSolid::FindCuttingPlane(const std::vector<NxPlane>& planes, NxReal minCut, NxReal epsilon) const
{
    const NxReal minCosine = std::cos(MIN_ADJACENT_ANGLE * DEGREE);
    int best = -1;
    NxReal bestCut = 0.0f;
    for (size_t i = 0; i < planes.size(); ++i)
    {
        const NxPlane& plane = planes[i];
        NxReal max = 0.0f, min = 0.0f;
        for (const NxVec3& vertex : Vertices)
        {
            const NxReal distance = Dot(vertex, plane.normal) + plane.d;
            max = std::max(max, distance);
            min = std::min(min, distance);
        }
        NxReal range = max - min;
        if (range < epsilon)
            range = 1.0f;
        NxReal cut = max / range;
        if (cut <= bestCut)
            continue;
        for (size_t face = 0; face < Facets.size(); ++face)
        {
            const NxPlane& facet = Facets[face];
            const bool same = plane.normal.x == facet.normal.x && plane.normal.y == facet.normal.y
                && plane.normal.z == facet.normal.z && plane.d == facet.d;
            if (same)
                cut = 0.0f;
            else if (Dot(plane.normal, facet.normal) > minCosine)
            {
                for (const HalfEdge& edge : Edges)
                {
                    if (edge.P == face && Dot(Vertices[edge.V], plane.normal) + plane.d < 0.0f)
                    {
                        cut = 0.0f;
                        break;
                    }
                }
            }
        }
        if (cut > bestCut)
        {
            best = static_cast<int>(i);
            bestCut = cut;
        }
    }
    return bestCut > minCut ? best : -1;
}

// 8291c1b8: cuts a box around the points with the planes, all moved out by inflate.
std::unique_ptr<HullSolid> MakeSolid(std::vector<NxPlane>& planes, const NxVec3* points, int count, NxReal inflate)
{
    if (count < 4)
        return nullptr;
    NxVec3 min = points[0], max = points[0];
    for (int i = 0; i < count; ++i)
    {
        min = Min(min, points[i]);
        max = Max(max, points[i]);
    }
    const NxReal diameter = Length(max - min);
    const NxReal margin = inflate * 2.5f;
    min = min - NxVec3(margin, margin, margin);
    max += NxVec3(margin, margin, margin);
    for (NxPlane& plane : planes)
        plane.d -= inflate;

    const NxReal epsilon = Length(max - min) * PAPER_WIDTH;     // 82bb5174
    const NxReal minCosine = std::cos(MIN_ADJACENT_ANGLE * DEGREE);
    for (int side = 0; side < 6; ++side)
    {
        NxReal axis[3] = {};
        axis[side / 2] = side % 2 ? 1.0f : -1.0f;
        const NxVec3 normal(axis[0], axis[1], axis[2]);
        if (std::any_of(planes.begin(), planes.end(), [&](const NxPlane& p) { return Dot(normal, p.normal) > minCosine; }))
            (side % 2 ? max : min) += normal * (diameter * 0.5f);
    }

    std::unique_ptr<HullSolid> solid = HullSolid::MakeBox(min, max);
    for (int i = std::min<int>(MAX_HULL_PLANES, static_cast<int>(planes.size())); i > 0; --i)
    {
        const int plane = solid->FindCuttingPlane(planes, 0.01f, epsilon);
        if (plane < 0)
            break;
        std::unique_ptr<HullSolid> cut = solid->Cut(planes[plane], epsilon);
        if (!cut || !cut->IsIntact(epsilon))
            break;
        solid = std::move(cut);
    }
    return solid;
}

// 8291c728: the hull itself, or an inflated one with few faces. vertices is replaced in that case.
bool ComputeHull(std::vector<NxVec3>& vertices, int vertexLimit, NxReal inflate, std::vector<u32>& indices)
{
    TriangleHull hull(vertices.data(), static_cast<int>(vertices.size()));
    if (!hull.Build(vertexLimit))
        return false;
    if (inflate == 0.0f)
    {
        indices = hull.GetIndices();
        return true;
    }

    std::vector<NxPlane> planes;
    if (!hull.MakeBevelledPlanes(planes))
        return false;
    const std::unique_ptr<HullSolid> solid = MakeSolid(planes, vertices.data(), static_cast<int>(vertices.size()), inflate);
    if (!solid)
        return false;
    const auto& edges = solid->Edges;
    for (size_t start = 0, i = 1; i < edges.size(); ++i)
    {
        if (edges[i].P != edges[start].P)
            start = i;
        else if (i >= start + 2)
            indices.insert(indices.end(), {edges[start].V, edges[i - 1].V, edges[i].V});
    }
    vertices = solid->Vertices;
    return true;
}

// the size of a box a side is widened to when the points are flat.
NxVec3 WidenFlatSides(NxReal x, NxReal y, NxReal z)
{
    NxReal smallest = FLT_MAX;
    for (const NxReal size : {x, y, z})
    {
        if (size > SIZE_EPSILON && size < smallest)
            smallest = size;
    }
    if (smallest == FLT_MAX)
        return {0.01f, 0.01f, 0.01f};
    const auto widen = [smallest](NxReal size) { return size < SIZE_EPSILON ? smallest * 0.05f : size; };
    return {widen(x), widen(y), widen(z)};
}

std::vector<NxVec3> MakeBoxPoints(const NxVec3& center, const NxVec3& half)
{
    std::vector<NxVec3> points;
    static constexpr int SIGNS[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    const NxVec3 low = center - half, high = center + half;
    for (const NxReal z : {low.z, high.z})
    {
        for (const auto& sign : SIGNS)
            points.emplace_back(sign[0] < 0 ? low.x : high.x, sign[1] < 0 ? low.y : high.y, z);
    }
    return points;
}

// 828feaa0: scales the points to size 1 and drops doubles. a flat cloud becomes a thin box.
bool CleanupVertices(const HullDesc& desc, std::vector<NxVec3>& out, NxVec3& scale)
{
    if (desc.VertexCount == 0)
        return false;
    out.clear();
    scale = {1.0f, 1.0f, 1.0f};
    const auto getPoint = [&desc](u32 i) {
        return *reinterpret_cast<const NxVec3*>(static_cast<const u8*>(desc.Vertices) + size_t(i) * desc.VertexStride);
    };
    const NxVec3 lowest(FLT_MAX, FLT_MAX, FLT_MAX);
    NxVec3 min = lowest, max = -lowest;
    for (u32 i = 0; i < desc.VertexCount; ++i)
    {
        min = Min(min, getPoint(i));
        max = Max(max, getPoint(i));
    }
    const NxVec3 size = max - min;
    NxVec3 center(size.x * 0.5f + min.x, size.y * 0.5f + min.y, size.z * 0.5f + min.z);
    if (size.x < SIZE_EPSILON || size.y < SIZE_EPSILON || size.z < SIZE_EPSILON || desc.VertexCount < 3)
    {
        out = MakeBoxPoints(center, WidenFlatSides(size.x, size.y, size.z));
        return true;
    }

    scale = size;
    const NxVec3 inverse(1.0f / size.x, 1.0f / size.y, 1.0f / size.z);
    center = {inverse.x * center.x, inverse.y * center.y, inverse.z * center.z};
    for (u32 i = 0; i < desc.VertexCount; ++i)
    {
        NxVec3 point = getPoint(i);
        point = {point.x * inverse.x, point.y * inverse.y, point.z * inverse.z};
        const auto same = std::find_if(out.begin(), out.end(), [&](const NxVec3& other) {
            return std::fabs(other.x - point.x) < desc.NormalEpsilon && std::fabs(other.y - point.y) < desc.NormalEpsilon
                && std::fabs(other.z - point.z) < desc.NormalEpsilon;
        });
        // of two close points the one further out stays.
        if (same == out.end())
            out.push_back(point);
        else if (Dot(point - center, point - center) > Dot(*same - center, *same - center))
            *same = point;
    }

    min = lowest;
    max = -lowest;
    for (const NxVec3& point : out)
    {
        min = Min(min, point);
        max = Max(max, point);
    }
    const NxVec3 left = max - min;
    if (left.x < SIZE_EPSILON || left.y < SIZE_EPSILON || left.z < SIZE_EPSILON || out.size() < 3)
    {
        center = {left.x * 0.5f + min.x, left.y * 0.5f + min.y, left.z * 0.5f + min.z};
        out = MakeBoxPoints(center, WidenFlatSides(left.x, left.y, left.z));
    }
    return true;
}

// 828ff208: leaves out the points no triangle uses and renumbers the indices.
std::vector<NxVec3> DropUnusedVertices(const std::vector<NxVec3>& vertices, std::vector<u32>& indices)
{
    std::vector<NxVec3> used;
    std::vector<u32> map(vertices.size());
    for (u32& index : indices)
    {
        if (map[index] == 0)
        {
            used.push_back(vertices[index]);
            map[index] = static_cast<u32>(used.size());
        }
        index = map[index] - 1;
    }
    return used;
}

template<class T>
T* CopyToUser(const std::vector<T>& values)
{
    T* memory = static_cast<T*>(GNxAllocator->malloc(values.size() * sizeof(T), 0xf2));
    std::memcpy(static_cast<void*>(memory), values.data(), values.size() * sizeof(T));
    return memory;
}
}

// 828ff5d8
bool CreateConvexHull(const HullDesc& desc, HullResult& result)
{
    std::vector<NxVec3> vertices;
    NxVec3 scale;
    if (!CleanupVertices(desc, vertices, scale))
        return false;
    for (NxVec3& vertex : vertices)
        vertex = {vertex.x * scale.x, scale.y * vertex.y, scale.z * vertex.z};

    std::vector<u32> indices;
    const NxReal skinWidth = desc.Flags & HULL_SKIN_WIDTH ? desc.SkinWidth : 0.0f;
    if (!ComputeHull(vertices, static_cast<int>(desc.MaxVertices), skinWidth, indices))
        return false;
    vertices = DropUnusedVertices(vertices, indices);

    result.Polygons = !(desc.Flags & HULL_TRIANGLES);
    result.VertexCount = static_cast<u32>(vertices.size());
    result.FaceCount = static_cast<u32>(indices.size() / 3);
    std::vector<u32> faces;
    for (size_t i = 0; i < indices.size(); i += 3)
    {
        if (result.Polygons)
            faces.push_back(3);
        faces.insert(faces.end(), {indices[i], indices[i + 1], indices[i + 2]});
        if (desc.Flags & HULL_REVERSE_ORDER)
            std::swap(faces.back(), faces[faces.size() - 3]);
    }
    result.IndexCount = static_cast<u32>(faces.size());
    result.Vertices = CopyToUser(vertices);
    result.Indices = CopyToUser(faces);
    return true;
}

// 828fea30
void ReleaseHullResult(HullResult& result)
{
    if (result.Vertices)
        GNxAllocator->free(result.Vertices);
    if (result.Indices)
        GNxAllocator->free(result.Indices);
    result.Vertices = nullptr;
    result.Indices = nullptr;
}
