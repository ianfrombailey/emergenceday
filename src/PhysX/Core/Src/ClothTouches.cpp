// vertices of all cloths that come close to the triangles of one.
#include "Cloth.h"
#include "ClothManager.h"

#include <algorithm>

static PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }
static NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + (a.y * b.y + a.z * b.z); }

static NxVec3 GetUnitNormal(const NxVec3& a, const NxVec3& b, const NxVec3& c)
{
    const NxVec3 n = (b - a).Cross(c - a);
    const NxReal size = std::sqrt(Dot(n, n));
    return size == 0.0f ? n : n * (1.0f / size);
}

static NxVec3 At(const ClothSegment& path, NxReal time) { return path.From * (1.0f - time) + path.To * time; }

// 82a69cd8. when a point first comes within a distance of a triangle, both move. the turn of the normal is taken as linear.
static bool SweepPointTriangle(const ClothSegment& point, const ClothSegment (&corners)[3], NxReal distance, NxReal& time)
{
    const auto& [a, b, c] = corners;
    const NxVec3 normal = GetUnitNormal(a.From, b.From, c.From);
    const NxVec3 turn = GetUnitNormal(a.To, b.To, c.To) - normal;
    const NxVec3 offset = point.From - a.From;
    const NxVec3 motion = point.To - a.To - offset;
    const NxReal square = Dot(motion, turn), linear = Dot(motion, normal) + Dot(offset, turn), height = Dot(offset, normal);
    NxReal above = 0.0f, below = 0.0f;
    const bool isAbove = PxcFirstRoot(square, linear, height - distance, 0.0f, 1.0f, above);
    const bool isBelow = PxcFirstRoot(square, linear, height + distance, 0.0f, 1.0f, below);
    if (!isAbove && !isBelow)
        return false;
    const NxReal first = isAbove && isBelow ? std::min(above, below) : isAbove ? above : below;

    const NxVec3 p = At(point, first), u = At(a, first) - p, v = At(b, first) - p, w = At(c, first) - p;
    const NxVec3 n = (v - u).Cross(w - u);
    if (Dot(u.Cross(v), n) < 0.0f || Dot(v.Cross(w), n) < 0.0f || Dot(w.Cross(u), n) < 0.0f)
        return false;
    time = first;
    return true;
}

// 82a36bd8
static NxBounds3 GetBounds(const ClothSegment (&corners)[3])
{
    NxBounds3 bounds;
    corners[0].GetBounds(bounds);
    for (int i = 1; i < 3; ++i)
    {
        NxBounds3 other;
        corners[i].GetBounds(other);
        bounds = {{std::min(bounds.min.x, other.min.x), std::min(bounds.min.y, other.min.y), std::min(bounds.min.z, other.min.z)},
                  {std::max(bounds.max.x, other.max.x), std::max(bounds.max.y, other.max.y), std::max(bounds.max.z, other.max.z)}};
    }
    return bounds;
}

static bool Overlap(const NxBounds3& a, const NxBounds3& b)
{
    return !(a.min.x > b.max.x) && !(b.min.x > a.max.x) && !(a.min.y > b.max.y) && !(b.min.y > a.max.y)
        && !(a.min.z > b.max.z) && b.min.z <= a.max.z;
}

// 82a3ded0
void Cloth::FindTouches(const ClothHash& hash)
{
    // more than this near one triangle are left out.
    constexpr s32 maxFound = 100;
    const NxReal thickness = Radius * 2.0f;
    const NxReal length = 1.0f / hash.InverseCellSize;
    const NxVec3 extra(Radius, Radius, Radius);
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        const u32* triangle = &Triangles[i * 3];
        ClothSegment corners[3];
        for (int j = 0; j < 3; ++j)
        {
            corners[j] = GetPath(triangle[j]);
            corners[j].Shorten(length);
        }
        NxBounds3 bounds = GetBounds(corners);
        bounds = {bounds.min - extra, bounds.max + extra};
        hash.Find(bounds, Found, maxFound);
        std::sort(Found.begin(), Found.end());
        Found.erase(std::unique(Found.begin(), Found.end()), Found.end());
        for (const ClothHashItem& item : Found)
        {
            const bool own = item.Cloth == Handle;
            if (own && (item.Index == triangle[0] || item.Index == triangle[1] || item.Index == triangle[2]))
                continue;
            const ClothSegment path = own ? GetPath(item.Index) : Manager->GetPath(item.Cloth, item.Index);
            NxBounds3 pathBounds;
            path.GetBounds(pathBounds);
            if (!Overlap(bounds, {pathBounds.min - extra, pathBounds.max + extra}))
                continue;
            const NxVec3 a = corners[0].From, b = corners[1].From, c = corners[2].From;
            NxReal time;
            if (!SweepPointTriangle(path, corners, thickness, time))
            {
                const PxcVec3 closest = PxcClosestOnTriangle(ToPxc(a), ToPxc(b), ToPxc(c), ToPxc(path.From));
                const NxVec3 delta = NxVec3(closest.x, closest.y, closest.z) - path.From;
                if (!(Dot(delta, delta) < thickness * thickness))
                    continue;
            }
            const NxReal side = Dot(path.From - a, (b - a).Cross(c - a)) < 0.0f ? -1.0f : 1.0f;
            Touches.push_back({item.Cloth, item.Index, {triangle[0], triangle[1], triangle[2]}, side});
        }
    }
}
