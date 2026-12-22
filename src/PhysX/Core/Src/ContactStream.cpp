#include "ContactPair.h"

#include "Body.h"
#include "PxdContact.h"
#include "Scene.h"

#include <cstring>

namespace
{
constexpr u32 NX_SF_FEATURE_INDICES = 0x20;
constexpr u32 NX_SF_POINT_CONTACT_FORCE = 0x80;
constexpr u32 LARGE_FEATURE = 0x80000000;
constexpr NxReal SEPARATION_ROUNDING = 1.1920929e-06f;  // 82075cc8

template<class T>
void Write(CoreArray<u32>& words, const T& value)
{
    u32 data[sizeof(T) / sizeof(u32)];
    memcpy(data, &value, sizeof(value));
    words.Append(data, sizeof(T) / sizeof(u32));
}

u32 ToBits(NxReal value)
{
    u32 bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

Pose GetBodyPose(const Body* body) { return body ? body->MassPose : Pose{{}, {0.0f, 0.0f, 0.0f}}; }
}

// 82a316e8: starts the stream over with no shape pairs in it.
void ContactStream::Reset()
{
    Words.Truncate(0);
    PointCount = PatchCountIndex = PointCountIndex = Format = 0;
    LastShapes[0] = LastShapes[1] = nullptr;
    LastNormal[0] = LastNormal[1] = LastNormal[2] = 0;
    CountIndex = Words.Size();
    Words.PushBack(0);
}

// the console has this inline in every function that writes a point. the shape pair and the normal only go in when they differ from the
// last ones. host note: the two shape pointers take four words on a 64 bit host.
void ContactStream::AddPoint(ShapeSim* a, ShapeSim* b, const NxVec3& normal, const NxVec3& point, NxReal separation, NxReal force, u32 feature0,
                             u32 feature1)
{
    if (LastShapes[0] != a || LastShapes[1] != b)
    {
        LastShapes[0] = a;
        LastShapes[1] = b;
        Format = ((a->Flags | b->Flags) & NX_SF_POINT_CONTACT_FORCE) | (((a->Flags | b->Flags) & NX_SF_FEATURE_INDICES) ? STREAM_HAS_FEATURES : 0);
        Write(Words, a->ApiShape);
        Write(Words, b->ApiShape);
        PatchCountIndex = Words.Size();
        Words.PushBack(Format << 16);
        ++Words[CountIndex];
        LastNormal[0] = LastNormal[1] = LastNormal[2] = 0xffffffff;
    }
    const u32 normalBits[3] = {ToBits(normal.x), ToBits(normal.y), ToBits(normal.z)};
    if (memcmp(LastNormal, normalBits, sizeof(normalBits)) != 0)
    {
        memcpy(LastNormal, normalBits, sizeof(normalBits));
        Write(Words, normal);
        PointCountIndex = Words.Size();
        Words.PushBack(0);
        ++Words[PatchCountIndex];
    }
    // the sign of the separation, which is negative anyway, tells how the features are stored.
    const u32 large = feature0 > 0xffff || feature1 > 0xffff ? LARGE_FEATURE : 0;
    ++PointCount;
    Write(Words, point);
    Words.PushBack((ToBits(separation) & ~LARGE_FEATURE) | large);
    ++Words[PointCountIndex];
    if (Format & STREAM_HAS_FORCES)
        Write(Words, force);
    if (!(Format & STREAM_HAS_FEATURES))
        return;
    if (large)
    {
        Words.PushBack(feature0);
        Words.PushBack(feature1);
    }
    else
        Words.PushBack(feature1 << 16 | feature0);
}

// 829c1f98
void ContactPair::FinishStream()
{
    const NxReal inverseStep = OwnerScene->InverseTimeStep;
    SumNormalForce = SumFrictionForce = {0.0f, 0.0f, 0.0f};
    // a point that never got to the low level shows the force of the one before, as on the console.
    NxVec3 force;
    NxVec3 worldForce;
    const auto addForces = [&](const NxVec3& normal)
    {
        const NxVec3 normalForce = normal * force.x;
        SumNormalForce = SumNormalForce + normalForce * inverseStep;
        SumFrictionForce = SumFrictionForce + (worldForce - normalForce) * inverseStep;
    };

    for (const ContactPoint& contact : Points)
    {
        if (contact.Point)
        {
            force = PxdContactPointGetVec3(contact.Point, PXD_POINT_FORCE);
            worldForce = Rotate(contact.Orientation, force);
        }
        const NxVec3 normal = Rotate(contact.Orientation, {1.0f, 0.0f, 0.0f});
        if (Flags & PAIR_NEEDS_STREAM)
        {
            const NxReal pointForce = Flags & PAIR_POINT_FORCES ? force.x * inverseStep : 0.0f;
            const NxReal separation = contact.Error.x - contact.Shapes[0]->SkinWidth - contact.Shapes[1]->SkinWidth;
            Stream.AddPoint(contact.Shapes[0], contact.Shapes[1], normal, contact.Position, separation, pointForce, contact.Features[0],
                            contact.Features[1]);
        }
        if (Flags & PAIR_SUMS_FORCES)
            addForces(normal);
    }

    const Pose body = GetBodyPose(Shapes[0]->OwnerBody);
    CoreArray<PxdHandle> points;
    for (u32 i = 0; i < PartCount; ++i)
    {
        const ContactPart& part = Parts[i];
        if (!part.Contact || (part.Flags & PART_ASLEEP))
            continue;
        const u32 count = PxdContactGetPointCount(part.Contact);
        if (!count)
            continue;
        points.Truncate(0);
        for (u32 k = 0; k < count; ++k)
            points.PushBack(0);
        PxdContactGetPoints(part.Contact, points.begin());
        const ShapeSim& a = *part.Shapes[0];
        const ShapeSim& b = *part.Shapes[1];
        for (const PxdHandle point : points)
        {
            const PxdContactPointPose local = PxdContactPointGetPose(point, PXD_POINT_POSE_0);
            const NxQuat orientation = MultiplyQuat(body.q, local.orientation);
            if (Flags & (PAIR_SUMS_FORCES | PAIR_POINT_FORCES))
                force = PxdContactPointGetVec3(point, PXD_POINT_FORCE);
            const NxVec3 normal = Rotate(orientation, {1.0f, 0.0f, 0.0f});
            worldForce = Rotate(orientation, force);
            if (Flags & PAIR_NEEDS_STREAM)
            {
                const NxVec3 error = PxdContactPointGetVec3(point, PXD_POINT_ERROR);
                NxReal separation = error.x - a.SkinWidth - b.SkinWidth;
                if (separation > 0.0f && separation < SEPARATION_ROUNDING)
                    separation = 0.0f;
                u32 features[2] = {PxdContactPointGetInt(point, PXD_POINT_FEATURE_0), PxdContactPointGetInt(point, PXD_POINT_FEATURE_1)};
                // the mesh was sorted when it was cooked, the game wants its own triangle numbers.
                const u32 side = part.Flags & (PART_FIRST_HAS_MATERIALS | PART_SECOND_HAS_MATERIALS);
                if (b.Type == NX_SHAPE_MESH && side == PART_SECOND_HAS_MATERIALS && features[1] != u32(-1))
                    features[1] = b.GetApiTriangle(features[1]);
                else if (a.Type == NX_SHAPE_MESH && side == PART_FIRST_HAS_MATERIALS && features[0] != u32(-1))
                    features[0] = a.GetApiTriangle(features[0]);
                const NxReal pointForce = Flags & PAIR_POINT_FORCES ? force.x * inverseStep : 0.0f;
                Stream.AddPoint(part.Shapes[0], part.Shapes[1], normal, body.Transform(local.position), separation, pointForce, features[0],
                                features[1]);
            }
            if (Flags & PAIR_SUMS_FORCES)
                addForces(normal);
        }
    }
    Flags |= PAIR_STREAM_DONE;
}
