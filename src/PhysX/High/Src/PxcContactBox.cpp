#include "PxcContact.h"
#include "PxcOverlap.h"

#include <cfloat>
#include <utility>

namespace
{
constexpr u32 MaxFacePoints = 72;

struct FacePoints
{
    PxcVec3 Points[MaxFacePoints];
    float Depths[MaxFacePoints];
    u32 Count = 0;

    void Add(const PxcVec3& point)
    {
        Depths[Count] = point.x;
        Points[Count++] = point;
    }
};

// a corner of the other box seen from the face, x is how deep it is.
struct FaceCorner
{
    PxcVec3 p;      // 0
    bool Behind;    // c
    bool Inside;    // d, also within the sides of the face
};

// 8207db68: corners of the edges, 8207db08: corners of the sides. bit 0 of a corner is x, bit 1 is y, bit 2 is z.
const u8 Edges[12][2] = {{0, 1}, {1, 3}, {3, 2}, {2, 0}, {4, 5}, {5, 7}, {7, 6}, {6, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
const u8 Sides[6][4] = {{0, 1, 3, 2}, {1, 5, 7, 3}, {5, 4, 6, 7}, {4, 0, 2, 6}, {2, 3, 7, 6}, {0, 4, 5, 1}};

PxcVec3 Lerp(const PxcVec3& a, const PxcVec3& b, float t)
{
    return {(b.x - a.x) * t + a.x, (b.y - a.y) * t + a.y, (b.z - a.z) * t + a.z};
}
}

// adds where an edge crosses the two lines of the face with coordinate Along at plus or minus extent.
template <float PxcVec3::*Along, float PxcVec3::*Across>
static void ClipEdge(const FaceCorner*& a, const FaceCorner*& b, float extent, float acrossExtent, FacePoints& out)
{
    if (a->p.*Along > b->p.*Along)
        std::swap(a, b);
    const float from = a->p.*Along;
    const float to = b->p.*Along;
    for (const float line : {extent, -extent})
    {
        if (!(from < line) || !(to >= line))
            continue;
        PxcVec3 point = Lerp(a->p, b->p, (line - from) / (to - from));
        point.*Along = line;
        if (std::fabs(point.*Across) <= acrossExtent && point.x >= 0.0f)
            out.Add(point);
    }
}

// 82a93868: the overlap of a box with the space behind a face of the other one. face has the normal as x, pointing inwards.
static void CollideFaceBox(FacePoints& out, const PxcVec3& extents, const PxcMat34& face, const PxcMat34& box, float faceY, float faceZ)
{
    const PxcVec3 center = face.TransformInverse(box.p);
    const PxcVec3 x = PxcScale(face.RotateInverse(box.X), extents.x);
    const PxcVec3 y = PxcScale(face.RotateInverse(box.Y), extents.y);
    const PxcVec3 z = PxcScale(face.RotateInverse(box.Z), extents.z);
    FaceCorner corners[8];
    for (u32 i = 0; i < 8; ++i)
    {
        const PxcVec3 alongX = i & 1 ? PxcAdd(center, x) : PxcSub(center, x);
        const PxcVec3 rest = i & 2 ? (i & 4 ? PxcAdd(y, z) : PxcSub(y, z)) : (i & 4 ? PxcSub(z, y) : PxcSub(PxcVec3{}, PxcAdd(y, z)));
        FaceCorner& corner = corners[i];
        corner.p = PxcAdd(alongX, rest);
        corner.Behind = corner.p.x >= 0.0f;
        corner.Inside = corner.Behind && !(std::fabs(corner.p.y) > faceY) && !(std::fabs(corner.p.z) > faceZ);
        if (corner.Inside)
            out.Add(corner.p);
    }

    for (const auto& edge : Edges)
    {
        const FaceCorner* a = &corners[edge[0]];
        const FaceCorner* b = &corners[edge[1]];
        if (!a->Behind && !b->Behind)
            continue;
        if (!a->Inside || !b->Inside)
        {
            ClipEdge<&PxcVec3::y, &PxcVec3::z>(a, b, faceY, faceZ, out);
            ClipEdge<&PxcVec3::z, &PxcVec3::y>(a, b, faceZ, faceY, out);
        }
        // the edge comes out through the face itself.
        if ((!a->Behind && !b->Inside) || (!b->Behind && !a->Inside))
        {
            PxcVec3 point = Lerp(a->p, b->p, -a->p.x / (b->p.x - a->p.x));
            point.x = 0.0f;
            if (!(std::fabs(point.y) > faceY) && !(std::fabs(point.z) > faceZ))
                out.Add(point);
        }
    }

    // corners of the face that are below a side of the box.
    u32 found = 0;
    for (const auto& side : Sides)
    {
        if (found == 15)
            break;
        const FaceCorner* const quad[4] = {&corners[side[0]], &corners[side[1]], &corners[side[2]], &corners[side[3]]};
        if (!quad[0]->Behind || !quad[1]->Behind || !quad[2]->Behind || !quad[3]->Behind)
            continue;
        if (quad[0]->Inside && quad[1]->Inside && quad[2]->Inside && quad[3]->Inside)
            continue;
        const PxcVec3& origin = quad[0]->p;
        const PxcVec3 u = PxcSub(quad[1]->p, origin);
        const PxcVec3 v = PxcSub(quad[3]->p, origin);
        for (u32 i = 0; i < 4; ++i)
        {
            if (found & (1u << i))
                continue;
            const float py = i & 1 ? faceY : -faceY;
            const float pz = i & 2 ? faceZ : -faceZ;
            bool inside = true;
            const PxcVec3* last = &quad[3]->p;
            for (const FaceCorner* corner : quad)
            {
                const PxcVec3& p = corner->p;
                if ((pz - last->z) * (p.y - last->y) - (p.z - last->z) * (py - last->y) >= 0.0f)
                {
                    inside = false;
                    break;
                }
                last = &p;
            }
            if (!inside)
                continue;
            const float dy = py - origin.y;
            const float dz = pz - origin.z;
            const float depth = (dz * v.z + dy * v.y) / PxcDot(v, v) * v.x + ((u.z * dz + u.y * dy) / PxcDot(u, u) * u.x + origin.x);
            if (depth < 0.0f)
                continue;
            out.Add({depth, py, pz});
            found |= 1u << i;
        }
    }

    for (u32 i = 0; i < out.Count; ++i)
        out.Points[i] = face.Transform(out.Points[i]);
}

// 82a948e8: separating axes of the faces only. lastAxis is the face of the last step plus one, it is preferred.
static void CollideBoxBox(FacePoints& out, PxcVec3& normal, const PxcVec3& extentsA, const PxcVec3& extentsB, u8& lastAxis, const PxcMat34& a, const PxcMat34& b)
{
    const PxcVec3 delta = PxcSub(b.p, a.p);
    const PxcVec3* const axes[2] = {&a.X, &b.X};
    const float* const extents[2] = {&extentsA.x, &extentsB.x};
    float reach[3][3];
    for (s32 i = 0; i < 3; ++i)
    {
        for (s32 k = 0; k < 3; ++k)
            reach[i][k] = 1e-06f + std::fabs(PxcDot(axes[0][i], axes[1][k]));
    }
    float distances[6];
    float depths[6];
    for (s32 i = 0; i < 6; ++i)
    {
        const s32 k = i % 3;
        distances[i] = PxcDot(axes[i / 3][k], delta);
        const PxcVec3 row = i < 3 ? PxcVec3{reach[k][0], reach[k][1], reach[k][2]} : PxcVec3{reach[0][k], reach[1][k], reach[2][k]};
        depths[i] = extents[i / 3][k] + PxcDot(i < 3 ? extentsB : extentsA, row) - std::fabs(distances[i]);
        if (0.0f > depths[i])
            return;
    }
    if (lastAxis != 0 && lastAxis <= 16)
        depths[lastAxis - 1] *= 0.999000013f;
    float least = FLT_MAX;
    s32 best = 0;
    for (s32 i = 0; i < 6; ++i)
    {
        if (depths[i] >= 0.0f && depths[i] < least)
        {
            least = depths[i];
            best = i;
        }
    }
    lastAxis = static_cast<u8>(best + 1);

    // the face's box is a for the first three. the normal goes from b to a.
    const bool faceOfA = best < 3;
    const PxcMat34& owner = faceOfA ? a : b;
    const s32 x = best % 3;
    const s32 y = (x + 1) % 3;
    const s32 z = (x + 2) % 3;
    const PxcVec3* const ownerAxes = &owner.X;
    const float* const ownerExtents = extents[best / 3];
    const float side = distances[best] < 0.0f ? 1.0f : -1.0f;
    normal = PxcScale(ownerAxes[x], side);
    const float inwards = faceOfA ? side : -side;
    PxcMat34 face;
    face.X = PxcScale(ownerAxes[x], inwards);
    face.Y = PxcScale(ownerAxes[y], inwards);
    face.Z = ownerAxes[z];
    face.p = PxcAddScaled(owner.p, face.X, -ownerExtents[x]);
    CollideFaceBox(out, faceOfA ? extentsB : extentsA, face, faceOfA ? b : a, ownerExtents[y], ownerExtents[z]);
}

// 82a955b8
bool PxcContactBoxBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params)
{
    FacePoints points;
    PxcVec3 normal;
    CollideBoxBox(points, normal, a.Extents, b.Extents, params.PairCache->LastAxis, PxcMat34::From(poseA), PxcMat34::From(poseB));
    if (points.Count == 0)
    {
        params.PairCache->LastAxis = 0;
        return false;
    }
    for (u32 i = 0; i < points.Count && i < 16; ++i)
        contacts.Add(points.Points[i], normal, -points.Depths[i], 0, 0);
    return true;
}
