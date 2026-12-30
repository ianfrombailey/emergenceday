#include "PxcContact.h"
#include "PxcDistance.h"

#include <cfloat>
#include <utility>

static PxcSegment CapsuleSegment(const PxcGeometry& capsule, const PxcTransform& pose)
{
    const PxcVec3 half = PxcScale(PxcAxisX(pose.q), capsule.Extents.y);
    return {PxcAdd(pose.p, half), PxcSub(pose.p, half)};
}

// 82a99a28
bool PxcContactCapsuleCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    // both in a space with the center of a as origin.
    const PxcTransform atA = {{}, poseA.q};
    const PxcTransform atB = {PxcSub(poseB.p, poseA.p), poseB.q};
    const PxcSegment segments[2] = {CapsuleSegment(a, atA), CapsuleSegment(b, atB)};
    PxcVec3 directions[2] = {PxcSub(segments[0].End, segments[0].Start), PxcSub(segments[1].End, segments[1].Start)};
    float s;
    float t;
    const float distanceSq = PxcDistanceSegmentSegmentSquared(segments[0].Start, directions[0], segments[1].Start, directions[1], &s, &t);
    const float radii = b.Extents.x + a.Extents.x;
    if (!(distanceSq < radii * radii))
        return false;

    const float lengths[2] = {std::sqrt(PxcDot(directions[0], directions[0])), std::sqrt(PxcDot(directions[1], directions[1]))};
    for (s32 i = 0; i < 2; ++i)
    {
        if (lengths[i] != 0.0f)
            directions[i] = PxcScale(directions[i], 1.0f / lengths[i]);
    }
    if (std::fabs(PxcDot(directions[0], directions[1])) > 0.999800026f)
    {
        // nearly parallel: each end that is beside the other capsule gives a contact.
        u32 count = 0;
        for (s32 i = 0; i < 2; ++i)
        {
            const s32 other = 1 - i;
            const PxcSegment& segment = segments[i];
            const float slack = lengths[i] * 0.001f;
            for (s32 end = 0; end < 2; ++end)
            {
                PxcVec3 points[2];
                points[i] = end ? segments[other].End : segments[other].Start;
                const float along = PxcDot(directions[i], PxcSub(points[i], segment.Start));
                if (along < -slack || along > lengths[i] + slack)
                    continue;
                points[other] = PxcAddScaled(segment.Start, directions[i], along);
                // points[1] is on a here, points[0] on b.
                PxcVec3 normal = PxcSub(points[1], points[0]);
                const float lengthSq = PxcDot(normal, normal);
                const float separation = std::sqrt(lengthSq) - radii;
                if (lengthSq == 0.0f || separation >= 0.0f)
                    continue;
                normal = PxcScale(normal, 1.0f / std::sqrt(lengthSq));
                const float radius = other ? b.Extents.x : a.Extents.x;
                contacts.Add(PxcAdd(PxcAddScaled(points[1], normal, -radius), poseA.p), normal, separation, 0, 0);
                ++count;
            }
        }
        if (count)
            return true;
    }

    const PxcVec3 onA = PxcAddScaled(segments[0].Start, PxcSub(segments[0].End, segments[0].Start), s);
    PxcVec3 normal = PxcSub(onA, PxcAddScaled(segments[1].Start, PxcSub(segments[1].End, segments[1].Start), t));
    const float lengthSq = PxcDot(normal, normal);
    normal = lengthSq != 0.0f ? PxcScale(normal, 1.0f / std::sqrt(lengthSq)) : PxcVec3{1.0f, 0.0f, 0.0f};
    contacts.Add(PxcAddScaled(PxcAdd(poseA.p, onA), normal, -a.Extents.x), normal, std::sqrt(distanceSq) - radii, 0, 0);
    return true;
}

// 8207dbe4: signs of the corners, 8207dc40: the corners of each edge.
static const float CornerSigns[8][3] = {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {-1, 1, 1}, {1, -1, -1}, {1, -1, 1}, {1, 1, -1}, {1, 1, 1}};
static const u8 BoxEdges[12][2] = {{0, 1}, {1, 3}, {3, 2}, {2, 0}, {4, 5}, {5, 7}, {7, 6}, {6, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

// 82a98c60
static void BoxCorners(const PxcOrientedBox& box, PxcVec3 (&corners)[8])
{
    for (s32 i = 0; i < 8; ++i)
        corners[i] = box.Pose.Transform({CornerSigns[i][0] * box.Extents.x, CornerSigns[i][1] * box.Extents.y, CornerSigns[i][2] * box.Extents.z});
}

// an edge of the box, a little longer on both ends.
static PxcSegment LongEdge(const PxcVec3 (&corners)[8], const u8 (&edge)[2])
{
    const PxcVec3& start = corners[edge[0]];
    const PxcVec3& end = corners[edge[1]];
    const PxcVec3 delta = PxcSub(end, start);
    const PxcVec3 extra = PxcScale(delta, 0.01f / std::sqrt(PxcDot(delta, delta)));
    return {PxcSub(start, extra), PxcAdd(end, extra)};
}

// 82a99530: edges of the box that meet the capsule's segment within the radius when moved along the normal.
static u32 AddEdgeContacts(PxcContactBuffer& contacts, const PxcSegment& segment, const PxcOrientedBox& box, const PxcVec3& normal, float radius)
{
    PxcVec3 corners[8];
    BoxCorners(box, corners);
    u32 count = 0;
    for (const auto& edge : BoxEdges)
    {
        const PxcSegment line = LongEdge(corners, edge);
        float t;
        PxcVec3 point;
        if (!PxcSweepEdgeSegment(line.Start, line.End, normal, segment.Start, segment.End, t, point) || t >= radius)
            continue;
        contacts.Add(point, normal, t - radius, 0, 0);
        ++count;
    }
    return count;
}

// 82a99398: the same with the segment inside the box, the edges move against the normal.
static u32 AddDeepEdgeContacts(PxcContactBuffer& contacts, const PxcSegment& segment, const PxcOrientedBox& box, const PxcVec3& normal, float radius)
{
    PxcVec3 corners[8];
    BoxCorners(box, corners);
    const PxcVec3 against = {-normal.x, -normal.y, -normal.z};
    // port: a segment that lies almost in the plane of the sweep gives a distance that is only rounding. the two cannot overlap by
    // more than this along the normal
    const float reach = box.Extents.x * std::fabs(PxcDot(normal, box.Pose.X)) + box.Extents.y * std::fabs(PxcDot(normal, box.Pose.Y)) +
                        box.Extents.z * std::fabs(PxcDot(normal, box.Pose.Z));
    const float most = PxcDot(PxcSub(box.Pose.p, segment.Start), normal) + reach * 1.02f + 0.01f +
                       std::fmax(0.0f, PxcDot(PxcSub(segment.Start, segment.End), normal));
    u32 count = 0;
    for (const auto& edge : BoxEdges)
    {
        const PxcSegment line = LongEdge(corners, edge);
        float t;
        PxcVec3 point;
        if (!PxcSweepEdgeSegment(line.Start, line.End, against, segment.Start, segment.End, t, point) || t > most)
            continue;
        contacts.Add(point, normal, -(t + radius), 0, 0);
        ++count;
    }
    return count;
}

// 82a98d48: the capsule's ends moved against the normal onto the box.
static u32 AddEndContacts(PxcContactBuffer& contacts, const PxcSegment& segment, const PxcOrientedBox& box, const PxcVec3& normal, float radius)
{
    const PxcVec3& max = box.Extents;
    const PxcVec3 min = {-max.x, -max.y, -max.z};
    const PxcVec3 along = box.Pose.RotateInverse(normal);
    const PxcVec3 against = {-along.x, -along.y, -along.z};
    u32 count = 0;
    for (const PxcVec3& end : {segment.Start, segment.End})
    {
        float enter;
        float leave;
        if (PxcRayBounds(min, max, box.Pose.TransformInverse(end), against, enter, leave) == -1 || enter >= radius)
            continue;
        contacts.Add(PxcAddScaled(end, normal, -enter), normal, enter - radius, 0, 0);
        ++count;
    }
    return count;
}

// 82a98f60
static bool OverlapOnAxis(const PxcVec3& axis, const PxcSegment& segment, const PxcOrientedBox& box, float& depth, float radius)
{
    float low = PxcDot(segment.Start, axis);
    float high = PxcDot(segment.End, axis);
    if (low > high)
        std::swap(low, high);
    low -= radius;
    high += radius;
    const float center = PxcDot(box.Pose.p, axis);
    const float reach = box.Extents.x * std::fabs(PxcDot(axis, box.Pose.X)) + (box.Extents.z * std::fabs(PxcDot(axis, box.Pose.Z)) + box.Extents.y * std::fabs(PxcDot(axis, box.Pose.Y)));
    if (high < center - reach || center + reach < low)
        return false;
    const float below = center + reach - low;
    const float above = high - (center - reach);
    depth = above - below >= 0.0f ? below : above;
    return true;
}

// 82a990c8: the axis of least overlap, pointing from the box to the segment.
static bool FindSeparatingAxis(const PxcSegment& segment, const PxcOrientedBox& box, float* depth, PxcVec3* axis, float radius)
{
    float least = FLT_MAX;
    PxcVec3 best = {};
    const PxcVec3* const boxAxes = &box.Pose.X;
    for (s32 i = 0; i < 3; ++i)
    {
        float overlap;
        if (!OverlapOnAxis(boxAxes[i], segment, box, overlap, radius))
            return false;
        if (overlap < least)
        {
            least = overlap;
            best = boxAxes[i];
        }
    }
    PxcVec3 direction = PxcSub(segment.End, segment.Start);
    const float directionSq = PxcDot(direction, direction);
    direction = directionSq > 0.0f ? PxcScale(direction, 1.0f / std::sqrt(directionSq)) : PxcVec3{};
    for (s32 i = 0; i < 3; ++i)
    {
        PxcVec3 cross = PxcCross(direction, boxAxes[i]);
        if (std::fabs(cross.x) <= 1e-6 && std::fabs(cross.y) <= 1e-6 && std::fabs(cross.z) <= 1e-6)
            continue;
        const float lengthSq = PxcDot(cross, cross);
        cross = lengthSq > 0.0f ? PxcScale(cross, 1.0f / std::sqrt(lengthSq)) : PxcVec3{};
        float overlap;
        if (!OverlapOnAxis(cross, segment, box, overlap, radius))
            return false;
        if (overlap < least)
        {
            least = overlap;
            best = cross;
        }
    }
    if (PxcDot(PxcSub(PxcScale(PxcAdd(segment.Start, segment.End), 0.5f), box.Pose.p), best) < 0.0f)
        best = {-best.x, -best.y, -best.z};
    if (depth)
        *depth = least;
    if (axis)
        *axis = best;
    return true;
}

// 82a996a8
bool PxcContactCapsuleBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const PxcSegment segment = CapsuleSegment(a, poseA);
    const PxcOrientedBox box = {PxcMat34::From(poseB), b.Extents};
    const float radius = a.Extents.x;
    float t;
    PxcVec3 onBox;
    const float distanceSq = PxcDistanceSegmentBoxSquared(segment.Start, segment.End, box, &t, &onBox);
    if (!(distanceSq < radius * radius))
        return false;
    PxcVec3 normal;
    u32 count;
    if (distanceSq != 0.0f)
    {
        normal = PxcSub(PxcAddScaled(segment.Start, PxcSub(segment.End, segment.Start), t), box.Pose.Transform(onBox));
        const float length = std::sqrt(PxcDot(normal, normal));
        if (length == 0.0f)
            return false;
        normal = PxcScale(normal, 1.0f / length);
        count = AddEdgeContacts(contacts, segment, box, normal, radius);
    }
    else
    {
        if (!FindSeparatingAxis(segment, box, nullptr, &normal, radius))
            return false;
        count = AddDeepEdgeContacts(contacts, segment, box, normal, radius);
    }
    return count + AddEndContacts(contacts, segment, box, normal, radius) != 0;
}
