// port (vita): see PortSimplify.h. quadric error metrics over the places (garland and heckbert 1998), half edge collapses only. the
// vertices that share a place are its wedges: a collapse moves each of them onto the wedge of the other place on its own side.
#include "PortSimplify.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <queue>
#include <unordered_map>

namespace port {
namespace {

constexpr uint32_t MaxDims = 3;

// the squared distance to a triangle's plane, as v A v + 2 b v + c
struct Quadric {
    float A[MaxDims * MaxDims];
    float B[MaxDims];
    float C;
};

struct Work {
    static constexpr uint32_t Dims = 3;
    std::vector<float> Points;      // Dims floats a place
    std::vector<Quadric> Quadrics;  // a place
    std::vector<uint32_t> Indices;  // the triangles by place, three each; a dead one has its first index at ~0
    std::vector<uint32_t> Wedges;   // the same corners by the mesh's vertices
    std::vector<uint32_t> Version;  // a place: bumped when its quadric or fan changes
    std::vector<uint8_t> Dead;
    std::vector<std::vector<uint32_t>> Fans; // a place: its triangles

    const float* Point(uint32_t v) const { return &Points[size_t(v) * Dims]; }
};

void AddTriangle(Work& w, uint32_t a, uint32_t b, uint32_t c)
{
    const uint32_t n = w.Dims;
    const float *p = w.Point(a), *q = w.Point(b), *r = w.Point(c);
    float e1[MaxDims], e2[MaxDims];
    float length = 0.f;
    for (uint32_t i = 0; i < n; i++) {
        e1[i] = q[i] - p[i];
        length += e1[i] * e1[i];
    }
    if (length < 1e-20f)
        return;
    length = 1.f / std::sqrt(length);
    for (uint32_t i = 0; i < n; i++)
        e1[i] *= length;
    float along = 0.f;
    for (uint32_t i = 0; i < n; i++) {
        e2[i] = r[i] - p[i];
        along += e2[i] * e1[i];
    }
    length = 0.f;
    for (uint32_t i = 0; i < n; i++) {
        e2[i] -= along * e1[i];
        length += e2[i] * e2[i];
    }
    if (length < 1e-20f)
        return;
    length = 1.f / std::sqrt(length);
    for (uint32_t i = 0; i < n; i++)
        e2[i] *= length;
    // (weighted by the triangle's area in space, so that large faces hold their place before small ones)
    const float ux = q[0] - p[0], uy = q[1] - p[1], uz = q[2] - p[2], vx = r[0] - p[0], vy = r[1] - p[1], vz = r[2] - p[2];
    const float cx = uy * vz - uz * vy, cy = uz * vx - ux * vz, cz = ux * vy - uy * vx;
    const float area = 0.5f * std::sqrt(cx * cx + cy * cy + cz * cz);
    if (area < 1e-12f)
        return;
    float pe1 = 0.f, pe2 = 0.f, pp = 0.f;
    for (uint32_t i = 0; i < n; i++) {
        pe1 += p[i] * e1[i];
        pe2 += p[i] * e2[i];
        pp += p[i] * p[i];
    }
    Quadric face;
    for (uint32_t i = 0; i < n; i++) {
        for (uint32_t j = 0; j < n; j++)
            face.A[i * n + j] = ((i == j ? 1.f : 0.f) - e1[i] * e1[j] - e2[i] * e2[j]) * area;
        face.B[i] = (pe1 * e1[i] + pe2 * e2[i] - p[i]) * area;
    }
    face.C = (pp - pe1 * pe1 - pe2 * pe2) * area;
    for (uint32_t v : {a, b, c}) {
        Quadric& sum = w.Quadrics[v];
        for (uint32_t i = 0; i < n * n; i++)
            sum.A[i] += face.A[i];
        for (uint32_t i = 0; i < n; i++)
            sum.B[i] += face.B[i];
        sum.C += face.C;
    }
}

// the weights a vertex's quadric was summed with (the areas of its faces): costs are means, not sums
float FanArea(const Work& w, uint32_t v)
{
    float area = 0.f;
    for (uint32_t t : w.Fans[v]) {
        const uint32_t* tri = &w.Indices[size_t(t) * 3];
        if (tri[0] == ~0u)
            continue;
        const float *p = w.Point(tri[0]), *q = w.Point(tri[1]), *r = w.Point(tri[2]);
        const float ux = q[0] - p[0], uy = q[1] - p[1], uz = q[2] - p[2], vx = r[0] - p[0], vy = r[1] - p[1], vz = r[2] - p[2];
        const float cx = uy * vz - uz * vy, cy = uz * vx - ux * vz, cz = ux * vy - uy * vx;
        area += 0.5f * std::sqrt(cx * cx + cy * cy + cz * cz);
    }
    return area;
}

// what moving u onto v costs: the root of the mean squared distance of v from the planes of both fans
float Cost(const Work& w, uint32_t u, uint32_t v)
{
    const uint32_t n = w.Dims;
    const Quadric &a = w.Quadrics[u], &b = w.Quadrics[v];
    const float* x = w.Point(v);
    double sum = double(a.C) + double(b.C);
    for (uint32_t i = 0; i < n; i++) {
        double row = 0.0;
        for (uint32_t j = 0; j < n; j++)
            row += (double(a.A[i * n + j]) + double(b.A[i * n + j])) * x[j];
        sum += x[i] * row + 2.0 * (double(a.B[i]) + double(b.B[i])) * x[i];
    }
    const float area = FanArea(w, u) + FanArea(w, v);
    if (area < 1e-12f)
        return 0.f;
    return std::sqrt(float(std::max(sum, 0.0)) / area);
}

// whether a face of u's fan would turn over (or shrink to a sliver's opposite) with u moved onto v
bool Flips(const Work& w, uint32_t u, uint32_t v, float least)
{
    const float* to = w.Point(v);
    for (uint32_t t : w.Fans[u]) {
        const uint32_t* tri = &w.Indices[size_t(t) * 3];
        if (tri[0] == ~0u || tri[0] == v || tri[1] == v || tri[2] == v)
            continue;
        const float* corner[3];
        const float* moved[3];
        for (int k = 0; k < 3; k++) {
            corner[k] = w.Point(tri[k]);
            moved[k] = tri[k] == u ? to : corner[k];
        }
        float before[3], after[3];
        for (int pass = 0; pass < 2; pass++) {
            const float** c = pass ? moved : corner;
            float* out = pass ? after : before;
            const float ux = c[1][0] - c[0][0], uy = c[1][1] - c[0][1], uz = c[1][2] - c[0][2];
            const float vx = c[2][0] - c[0][0], vy = c[2][1] - c[0][1], vz = c[2][2] - c[0][2];
            out[0] = uy * vz - uz * vy;
            out[1] = uz * vx - ux * vz;
            out[2] = ux * vy - uy * vx;
        }
        const float dot = before[0] * after[0] + before[1] * after[1] + before[2] * after[2];
        const float sizes = std::sqrt((before[0] * before[0] + before[1] * before[1] + before[2] * before[2]) *
                                      (after[0] * after[0] + after[1] * after[1] + after[2] * after[2]));
        if (dot < least * sizes)
            return true;
    }
    return false;
}

// the distance of a point from a triangle (ericson, real-time collision detection 5.1.5), and what each corner is worth at the
// nearest place
float PointToTriangle(const float* p, const float* a, const float* b, const float* c, float* weights = nullptr)
{
    const auto give = [weights](float x, float y, float z) {
        if (weights) {
            weights[0] = x;
            weights[1] = y;
            weights[2] = z;
        }
    };
    const auto sub = [](const float* x, const float* y, float* out) {
        out[0] = x[0] - y[0];
        out[1] = x[1] - y[1];
        out[2] = x[2] - y[2];
    };
    const auto dot = [](const float* x, const float* y) { return x[0] * y[0] + x[1] * y[1] + x[2] * y[2]; };
    float ab[3], ac[3], ap[3], bp[3], cp[3], q[3];
    sub(b, a, ab);
    sub(c, a, ac);
    sub(p, a, ap);
    const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    const auto away = [&](const float* from) {
        float d[3];
        sub(p, from, d);
        return std::sqrt(dot(d, d));
    };
    if (d1 <= 0.f && d2 <= 0.f) {
        give(1.f, 0.f, 0.f);
        return away(a);
    }
    sub(p, b, bp);
    const float d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0.f && d4 <= d3) {
        give(0.f, 1.f, 0.f);
        return away(b);
    }
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.f && d1 >= 0.f && d3 <= 0.f) {
        const float v = d1 / (d1 - d3);
        give(1.f - v, v, 0.f);
        for (int i = 0; i < 3; i++)
            q[i] = a[i] + v * ab[i];
        return away(q);
    }
    sub(p, c, cp);
    const float d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0.f && d5 <= d6) {
        give(0.f, 0.f, 1.f);
        return away(c);
    }
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.f && d2 >= 0.f && d6 <= 0.f) {
        const float w = d2 / (d2 - d6);
        give(1.f - w, 0.f, w);
        for (int i = 0; i < 3; i++)
            q[i] = a[i] + w * ac[i];
        return away(q);
    }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.f && (d4 - d3) >= 0.f && (d5 - d6) >= 0.f) {
        const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        give(0.f, 1.f - w, w);
        for (int i = 0; i < 3; i++)
            q[i] = b[i] + w * (c[i] - b[i]);
        return away(q);
    }
    const float denom = 1.f / (va + vb + vc);
    const float v = vb * denom, w = vc * denom;
    give(1.f - v - w, v, w);
    for (int i = 0; i < 3; i++)
        q[i] = a[i] + ab[i] * v + ac[i] * w;
    return away(q);
}

// the wedges of u and where each goes when u is moved onto v
struct Moves {
    std::vector<uint32_t> From, To;
    uint32_t* Find(uint32_t wedge)
    {
        for (size_t i = 0; i < From.size(); i++)
            if (From[i] == wedge)
                return &To[i];
        return nullptr;
    }
};
// false when a wedge has no triangle with v in it (its side of the seam does not reach v) and seams are not to be crossed
bool FindMoves(const Work& w, const SimplifyMesh& mesh, uint32_t u, uint32_t v, Moves& moves)
{
    moves.From.clear();
    moves.To.clear();
    for (uint32_t t : w.Fans[u]) {
        const uint32_t *tri = &w.Indices[size_t(t) * 3], *wedge = &w.Wedges[size_t(t) * 3];
        if (tri[0] == ~0u)
            continue;
        uint32_t own = ~0u, other = ~0u;
        for (int k = 0; k < 3; k++) {
            own = tri[k] == u ? wedge[k] : own;
            other = tri[k] == v ? wedge[k] : other;
        }
        if (uint32_t* const to = moves.Find(own)) {
            if (*to == ~0u)
                *to = other;
        } else {
            moves.From.push_back(own);
            moves.To.push_back(other);
        }
    }
    const auto attribute = [&mesh](uint32_t vertex) { return reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mesh.Attributes) + size_t(vertex) * mesh.AttributeStride); };
    for (size_t i = 0; i < moves.From.size(); i++) {
        if (moves.To[i] != ~0u)
            continue;
        if (!mesh.CrossSeams)
            return false;
        float least = 3.4e38f;
        for (uint32_t t : w.Fans[v]) {
            const uint32_t *tri = &w.Indices[size_t(t) * 3], *wedge = &w.Wedges[size_t(t) * 3];
            for (int k = 0; k < 3 && tri[0] != ~0u; k++) {
                if (tri[k] != v)
                    continue;
                float away = 0.f;
                for (uint32_t j = 0; mesh.Attributes && j < mesh.AttributeCount; j++) {
                    const float d = attribute(moves.From[i])[j] - attribute(wedge[k])[j];
                    away += d * d;
                }
                if (away < least) {
                    least = away;
                    moves.To[i] = wedge[k];
                }
            }
        }
        if (moves.To[i] == ~0u)
            return false;
    }
    return true;
}

// how far u's place lies from the faces its fan becomes with u moved onto v (FLT_MAX when none is left), and how far its wedges'
// attributes are from what those faces have there
float LeftBehind(const Work& w, const SimplifyMesh& mesh, uint32_t u, uint32_t v, Moves& moves, float* attributes)
{
    const float *from = w.Point(u), *to = w.Point(v);
    float least = 3.4e38f;
    *attributes = 0.f;
    const auto attribute = [&mesh](uint32_t vertex) { return reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mesh.Attributes) + size_t(vertex) * mesh.AttributeStride); };
    for (size_t i = 0; i < moves.From.size(); i++) {
        float nearest = 3.4e38f, off = 0.f;
        for (uint32_t t : w.Fans[u]) {
            const uint32_t *tri = &w.Indices[size_t(t) * 3], *wedge = &w.Wedges[size_t(t) * 3];
            if (tri[0] == ~0u || tri[0] == v || tri[1] == v || tri[2] == v)
                continue;
            const float* corner[3];
            uint32_t vertex[3];
            bool mine = false;
            for (int k = 0; k < 3; k++) {
                const bool moved = tri[k] == u;
                mine = mine || (moved && wedge[k] == moves.From[i]);
                corner[k] = moved ? to : w.Point(tri[k]);
                vertex[k] = moved ? moves.To[i] : wedge[k];
            }
            if (!mine)
                continue;
            float weights[3];
            const float away = PointToTriangle(from, corner[0], corner[1], corner[2], weights);
            if (away >= nearest)
                continue;
            nearest = away;
            float sum = 0.f;
            for (uint32_t j = 0; mesh.Attributes && j < mesh.AttributeCount; j++) {
                const float d = attribute(vertex[0])[j] * weights[0] + attribute(vertex[1])[j] * weights[1] + attribute(vertex[2])[j] * weights[2] - attribute(moves.From[i])[j];
                sum += d * d;
            }
            off = std::sqrt(sum);
        }
        least = std::min(least, nearest);
        if (nearest < 1e37f)
            *attributes = std::max(*attributes, off);
    }
    return least;
}

// an open border: how many of u's edges are met by one triangle only, and whether the one to v is
void FindBorder(const Work& w, uint32_t u, uint32_t v, uint32_t* edges, bool* along)
{
    // (a fan is small: each neighbour is counted by going through it again)
    *edges = 0;
    *along = false;
    for (uint32_t t : w.Fans[u]) {
        const uint32_t* tri = &w.Indices[size_t(t) * 3];
        if (tri[0] == ~0u)
            continue;
        for (int k = 0; k < 3; k++) {
            const uint32_t other = tri[k];
            if (other == u)
                continue;
            uint32_t met = 0;
            for (uint32_t s : w.Fans[u]) {
                const uint32_t* two = &w.Indices[size_t(s) * 3];
                met += two[0] != ~0u && (two[0] == other || two[1] == other || two[2] == other);
            }
            if (met == 1) {
                ++*edges;
                *along = *along || other == v;
            }
        }
    }
}

// whether the third place of a face that goes with u moved onto v is left without any face, and lies farther from v than most
bool LosesPlace(const Work& w, uint32_t u, uint32_t v, float most)
{
    const auto isGoing = [&](const uint32_t* tri) {
        return (tri[0] == u || tri[1] == u || tri[2] == u) && (tri[0] == v || tri[1] == v || tri[2] == v);
    };
    for (uint32_t t : w.Fans[u]) {
        const uint32_t* tri = &w.Indices[size_t(t) * 3];
        if (tri[0] == ~0u || !isGoing(tri))
            continue;
        const uint32_t third = tri[0] != u && tri[0] != v ? tri[0] : tri[1] != u && tri[1] != v ? tri[1] : tri[2];
        bool stays = false;
        for (uint32_t s : w.Fans[third]) {
            const uint32_t* other = &w.Indices[size_t(s) * 3];
            stays = stays || (other[0] != ~0u && !isGoing(other));
        }
        const float *a = w.Point(third), *b = w.Point(v);
        if (!stays && (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]) > most * most)
            return true;
    }
    return false;
}

struct Candidate {
    float Cost;
    uint32_t From, To, FromVersion, ToVersion;
    bool operator<(const Candidate& other) const { return Cost > other.Cost; }
};

}

std::vector<uint32_t> Simplify(const SimplifyMesh& mesh, float maxError, float* reached)
{
    if (reached)
        *reached = 0.f;
    std::vector<uint32_t> out(mesh.Indices, mesh.Indices + mesh.IndexCount);
    if (!mesh.VertexCount || mesh.IndexCount < 12)
        return out;
    Work w;
    struct Place {
        float X, Y, Z;
        bool operator==(const Place& other) const { return X == other.X && Y == other.Y && Z == other.Z; }
    };
    struct PlaceHash {
        size_t operator()(const Place& place) const
        {
            uint32_t words[3];
            std::memcpy(words, &place, 12);
            return (size_t(words[0]) * 73856093u) ^ (size_t(words[1]) * 19349663u) ^ (size_t(words[2]) * 83492791u);
        }
    };
    std::unordered_map<Place, uint32_t, PlaceHash> known;
    known.reserve(mesh.VertexCount);
    std::vector<uint32_t> placeOf(mesh.VertexCount);
    for (uint32_t v = 0; v < mesh.VertexCount; v++) {
        Place place;
        std::memcpy(&place, reinterpret_cast<const uint8_t*>(mesh.Positions) + size_t(v) * mesh.PositionStride, 12);
        const auto [at, fresh] = known.insert({place, uint32_t(known.size())});
        placeOf[v] = at->second;
        if (fresh)
            w.Points.insert(w.Points.end(), {place.X, place.Y, place.Z});
    }
    const uint32_t places = uint32_t(known.size());
    w.Wedges = out;
    w.Indices = out;
    w.Quadrics.assign(places, Quadric{});
    w.Version.assign(places, 0);
    w.Dead.assign(places, 0);
    w.Fans.resize(places);
    const uint32_t triangles = mesh.IndexCount / 3;
    for (uint32_t t = 0; t < triangles; t++) {
        uint32_t* tri = &w.Indices[size_t(t) * 3];
        if (tri[0] >= mesh.VertexCount || tri[1] >= mesh.VertexCount || tri[2] >= mesh.VertexCount) {
            tri[0] = ~0u;
            continue;
        }
        for (int k = 0; k < 3; k++)
            tri[k] = placeOf[tri[k]];
        if (tri[0] == tri[1] || tri[1] == tri[2] || tri[0] == tri[2]) {
            tri[0] = ~0u;
            continue;
        }
        AddTriangle(w, tri[0], tri[1], tri[2]);
        for (int k = 0; k < 3; k++)
            w.Fans[tri[k]].push_back(t);
    }
    std::priority_queue<Candidate> queue;
    const auto offer = [&](uint32_t u) {
        if (w.Dead[u])
            return;
        for (uint32_t t : w.Fans[u]) {
            const uint32_t* tri = &w.Indices[size_t(t) * 3];
            if (tri[0] == ~0u)
                continue;
            for (int k = 0; k < 3; k++) {
                const uint32_t v = tri[k];
                if (v == u)
                    continue;
                const float cost = Cost(w, u, v);
                if (cost <= maxError)
                    queue.push({cost, u, v, w.Version[u], w.Version[v]});
            }
        }
    };
    for (uint32_t v = 0; v < places; v++)
        offer(v);
    float worst = 0.f;
    std::vector<float> carriedError(places, 0.f), carriedOff(places, 0.f);
    Moves moves;
    // (a face may turn by 60 degrees, in the level of a few pixels by 80)
    const float leastTurn = mesh.CrossSeams ? 0.17f : 0.5f;
    while (!queue.empty()) {
        const Candidate c = queue.top();
        queue.pop();
        if (w.Dead[c.From] || w.Dead[c.To] || w.Version[c.From] != c.FromVersion || w.Version[c.To] != c.ToVersion)
            continue;
        // (a border keeps its line: a corner of it stays, the rest moves along it only)
        uint32_t borders;
        bool along;
        FindBorder(w, c.From, c.To, &borders, &along);
        if ((borders && (borders != 2 || !along)) || Flips(w, c.From, c.To, leastTurn) || LosesPlace(w, c.From, c.To, maxError) || !FindMoves(w, mesh, c.From, c.To, moves))
            continue;
        // the bound that is kept: what was merged into u before lies no farther from the new faces than its own bound plus
        // u's distance from them
        float off;
        const float left = LeftBehind(w, mesh, c.From, c.To, moves, &off);
        // (with no face left around it all that stays is the place it went to)
        const float *here = w.Point(c.From), *there = w.Point(c.To);
        const float apart = std::sqrt((here[0] - there[0]) * (here[0] - there[0]) + (here[1] - there[1]) * (here[1] - there[1]) + (here[2] - there[2]) * (here[2] - there[2]));
        const float carried = (left > 1e37f ? apart : left) + carriedError[c.From];
        const float carriedAttributes = off + carriedOff[c.From];
        if (carried > maxError || (carriedAttributes > maxError && !mesh.CrossSeams))
            continue;
        // u's faces go to v; those that held both are gone
        std::vector<uint32_t> touched;
        for (uint32_t t : w.Fans[c.From]) {
            uint32_t* tri = &w.Indices[size_t(t) * 3];
            if (tri[0] == ~0u)
                continue;
            if (tri[0] == c.To || tri[1] == c.To || tri[2] == c.To) {
                for (int k = 0; k < 3; k++)
                    if (tri[k] != c.From && tri[k] != c.To)
                        touched.push_back(tri[k]);
                tri[0] = ~0u;
                continue;
            }
            for (int k = 0; k < 3; k++) {
                if (tri[k] == c.From) {
                    tri[k] = c.To;
                    uint32_t& wedge = w.Wedges[size_t(t) * 3 + size_t(k)];
                    wedge = *moves.Find(wedge);
                } else {
                    touched.push_back(tri[k]);
                }
            }
            w.Fans[c.To].push_back(t);
        }
        Quadric& sum = w.Quadrics[c.To];
        const Quadric& gone = w.Quadrics[c.From];
        for (uint32_t i = 0; i < w.Dims * w.Dims; i++)
            sum.A[i] += gone.A[i];
        for (uint32_t i = 0; i < w.Dims; i++)
            sum.B[i] += gone.B[i];
        sum.C += gone.C;
        w.Dead[c.From] = 1;
        w.Fans[c.From].clear();
        carriedError[c.To] = std::max(carriedError[c.To], carried);
        carriedOff[c.To] = std::max(carriedOff[c.To], carriedAttributes);
        worst = std::max(worst, carried);
        touched.push_back(c.To);
        std::sort(touched.begin(), touched.end());
        touched.erase(std::unique(touched.begin(), touched.end()), touched.end());
        for (uint32_t v : touched)
            w.Version[v]++;
        for (uint32_t v : touched)
            offer(v);
    }
    out.clear();
    for (uint32_t t = 0; t < triangles; t++) {
        const uint32_t* tri = &w.Indices[size_t(t) * 3];
        if (tri[0] != ~0u && tri[0] != tri[1] && tri[1] != tri[2] && tri[0] != tri[2])
            out.insert(out.end(), &w.Wedges[size_t(t) * 3], &w.Wedges[size_t(t) * 3] + 3);
    }
    if (reached)
        *reached = worst;
    return out;
}

float SimplifyError(const SimplifyMesh& mesh, const std::vector<uint32_t>& triangles)
{
    const auto point = [&mesh](uint32_t v) { return reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mesh.Positions) + size_t(v) * mesh.PositionStride); };
    // each face's box, to pass over the far ones
    struct Box {
        float Min[3], Max[3];
    };
    std::vector<Box> boxes(triangles.size() / 3);
    for (size_t t = 0; t < boxes.size(); t++) {
        const float* corner[3] = {point(triangles[t * 3]), point(triangles[t * 3 + 1]), point(triangles[t * 3 + 2])};
        for (int a = 0; a < 3; a++) {
            boxes[t].Min[a] = std::min(corner[0][a], std::min(corner[1][a], corner[2][a]));
            boxes[t].Max[a] = std::max(corner[0][a], std::max(corner[1][a], corner[2][a]));
        }
    }
    std::vector<uint8_t> used(mesh.VertexCount, 0), kept(mesh.VertexCount, 0);
    for (uint32_t i = 0; i < mesh.IndexCount; i++)
        if (mesh.Indices[i] < mesh.VertexCount)
            used[mesh.Indices[i]] = 1;
    for (uint32_t index : triangles)
        kept[index] = 1;
    float worst = 0.f;
    for (uint32_t v = 0; v < mesh.VertexCount; v++) {
        if (!used[v] || kept[v])
            continue;
        const float* p = point(v);
        float least = 3.4e38f;
        for (size_t t = 0; t < boxes.size(); t++) {
            float outside = 0.f;
            for (int a = 0; a < 3; a++) {
                const float d = p[a] < boxes[t].Min[a] ? boxes[t].Min[a] - p[a] : p[a] > boxes[t].Max[a] ? p[a] - boxes[t].Max[a] : 0.f;
                outside += d * d;
            }
            if (outside >= least * least)
                continue;
            least = std::min(least, PointToTriangle(p, point(triangles[t * 3]), point(triangles[t * 3 + 1]), point(triangles[t * 3 + 2])));
        }
        if (least < 1e37f)
            worst = std::max(worst, least);
    }
    return worst;
}

std::vector<uint32_t> SimplifyWithin(const SimplifyMesh& mesh, float bound, float* measured)
{
    float ask = bound;
    std::vector<uint32_t> out;
    float error = 0.f;
    for (int round = 0; round < 6; round++) {
        out = Simplify(mesh, ask);
        error = SimplifyError(mesh, out);
        if (error <= bound)
            break;
        ask *= 0.8f * bound / error;
    }
    if (error > bound) {
        out.assign(mesh.Indices, mesh.Indices + mesh.IndexCount);
        error = 0.f;
    }
    if (measured)
        *measured = error;
    return out;
}

}
