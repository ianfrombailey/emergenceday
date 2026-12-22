// the contacts that the software finds, and what the materials and the game change on the points of the low level.
#include "ContactPair.h"

#include "Body.h"
#include "PxdContact.h"
#include "Scene.h"

#include <cmath>

// 829df158: a wheel does not make a contact point, it rolls on it.
void AddWheelContact(ShapeSim& wheel, Body* const bodies[2], const NxVec3& point, const NxVec3& normal, ShapeSim& other, u16 material);

namespace
{
constexpr NxReal MATCH_DISTANCE_SHARE = 0.2f;
constexpr NxReal MATCH_NORMAL_DOT = 0.999f;             // 82075c68

Pose GetBodyPose(const Body* body) { return body ? body->MassPose : Pose{{}, {0.0f, 0.0f, 0.0f}}; }
bool HasNoResponse(const ShapeSim& shape) { return shape.HasFlags(0x1000) || (shape.ActorFlags & 0x2); }
NxReal LengthSquared(const NxVec3& v) { return v.Dot(v); }

// a rotation whose x is the normal and whose y and z are the tangents.
NxQuat MakeOrientation(const NxVec3& n, const NxVec3& t0, const NxVec3& t1)
{
    NxQuat q;
    const NxReal rest = t1.z + t0.y;
    const NxReal trace = rest + n.x;
    if (trace >= 0.0f)
    {
        const NxReal root = std::sqrt(trace + 1.0f);
        const NxReal scale = 0.5f / root;
        q.w = root * 0.5f;
        q.x = (t1.y - t0.z) * scale;
        q.y = (n.z - t1.x) * scale;
        q.z = (t0.x - n.y) * scale;
        return Conjugate(q);
    }
    int largest = t0.y > n.x ? 1 : 0;
    if (t1.z > (largest ? t0.y : n.x))
        largest = 2;
    if (largest == 0)
    {
        const NxReal root = std::sqrt(n.x - rest + 1.0f);
        const NxReal scale = 0.5f / root;
        q.x = root * 0.5f;
        q.y = (n.y + t0.x) * scale;
        q.z = (n.z + t1.x) * scale;
        q.w = (t1.y - t0.z) * scale;
    }
    else if (largest == 1)
    {
        const NxReal root = std::sqrt(t0.y - (t1.z + n.x) + 1.0f);
        const NxReal scale = 0.5f / root;
        q.y = root * 0.5f;
        q.z = (t1.y + t0.z) * scale;
        q.x = (n.y + t0.x) * scale;
        q.w = (n.z - t1.x) * scale;
    }
    else
    {
        const NxReal root = std::sqrt(t1.z - (t0.y + n.x) + 1.0f);
        const NxReal scale = 0.5f / root;
        q.z = root * 0.5f;
        q.x = (n.z + t1.x) * scale;
        q.y = (t1.y + t0.z) * scale;
        q.w = (t0.x - n.y) * scale;
    }
    return Conjugate(q);
}

void SetFrictions(PxdHandle point, const CombinedFriction& friction)
{
    PxdContactPointSetFloat(point, PXD_POINT_FRICTION, friction.Static[0]);
    PxdContactPointSetFloat(point, PXD_POINT_FRICTION + 1, friction.Static[1]);
    PxdContactPointSetFloat(point, PXD_POINT_FRICTION + 2, friction.Dynamic[0]);
    PxdContactPointSetFloat(point, PXD_POINT_FRICTION + 3, friction.Dynamic[1]);
}

// without strong friction the point is not pulled back to where it touched first.
void ForgetSlip(PxdHandle point)
{
    const NxVec3 error = PxdContactPointGetVec3(point, PXD_POINT_ERROR);
    PxdContactPointSetVec3(point, PXD_POINT_ERROR, {error.x, 0.0f, 0.0f});
}
}

// 829c4c60
void ContactPair::AddContact(ShapeSim* a, ShapeSim* b, const NxVec3& point, const NxVec3& normal, u16 material0, u16 material1, NxReal separation,
                             u32 feature0, u32 feature1)
{
    Flags |= PAIR_HAD_CONTACTS | PAIR_TOUCHES;
    const bool swapped = a->OwnerBody == Shapes[1]->OwnerBody;
    if (a->Type != NX_SHAPE_WHEEL && b->Type != NX_SHAPE_WHEEL)
    {
        if (swapped)
            Found.PushBack({{b, a}, point, normal * -1.0f, separation, {feature1, feature0}, {material1, material0}});
        else
            Found.PushBack({{a, b}, point, normal, separation, {feature0, feature1}, {material0, material1}});
        return;
    }
    // the stream of a wheel has the materials where the features belong, as on the console.
    if (swapped)
        Stream.AddPoint(b, a, normal * -1.0f, point, separation, 0.0f, material1, material0);
    else
        Stream.AddPoint(a, b, normal, point, separation, 0.0f, material0, material1);
    // 829bf358
    Body* const bodies[2] = {a->OwnerBody, b->OwnerBody};
    if (a->Type == NX_SHAPE_WHEEL)
        AddWheelContact(*a, bodies, point, normal, *b, material1);
    else
        AddWheelContact(*b, bodies, point, normal, *a, material1);
}

// 829c3588
void ContactPair::BeginContacts()
{
    for (u32 i = 0; i < Points.Size();)
    {
        ContactPoint& contact = Points[i];
        if (!contact.Used && contact.Point)
        {
            PxdContactPointRelease(contact.Point);
            contact.Point = 0;
            Points.ReplaceWithLast(i);
            continue;
        }
        contact.Used = false;
        ++i;
    }
}

// 829c3680
void ContactPair::ReleasePoints()
{
    for (const ContactPoint& contact : Points)
        if (contact.Point)
            PxdContactPointRelease(contact.Point);
    Points.Truncate(0);
}

// 829c63c0
void ContactPair::MatchPoints()
{
    const Pose body0 = GetBodyPose(Shapes[0]->OwnerBody);
    const Pose body1 = GetBodyPose(Shapes[1]->OwnerBody);
    bool allMatched = Points.Size() == Found.Size();
    for (u32 i = 0; allMatched && i < Found.Size(); ++i)
    {
        const FoundContact& found = Found[i];
        const NxVec3 local0 = body0.TransformInverse(found.Point);
        const NxVec3 local1 = body1.TransformInverse(found.Point);
        const NxVec3 normal0 = RotateInverse(body0.q, found.Normal);
        const NxVec3 normal1 = RotateInverse(body1.q, found.Normal);
        ContactPoint* match = nullptr;
        for (ContactPoint& contact : Points)
        {
            if (contact.Used)
                continue;
            const NxReal distance = (contact.Shapes[0]->SkinWidth + contact.Shapes[1]->SkinWidth) * MATCH_DISTANCE_SHARE;
            const NxReal limit = distance * distance;
            if (LengthSquared(contact.LocalPositions[0] - local0) < limit && LengthSquared(contact.LocalPositions[1] - local1) < limit &&
                normal0.Dot(contact.LocalNormals[0]) > MATCH_NORMAL_DOT && normal1.Dot(contact.LocalNormals[1]) > MATCH_NORMAL_DOT)
            {
                match = &contact;
                break;
            }
        }
        if (!match)
        {
            allMatched = false;
            break;
        }
        match->Used = true;
        match->Position = found.Point;
        match->Error.x = found.Separation + match->Shapes[0]->SkinWidth + match->Shapes[1]->SkinWidth;
        match->Error.y = match->Error.z = 0.0f;
        if (!match->NoStrongFriction)
        {
            // how far the bodies have slipped along the surface since the point was made.
            const NxVec3 slip = body0.Transform(match->LocalPositions[0]) - body1.Transform(match->LocalPositions[1]);
            const NxVec3 local = RotateInverse(match->Orientation, slip);
            match->Error.y = local.y;
            match->Error.z = local.z;
        }
    }
    if (allMatched)
        return;
    ReleasePoints();
    RemakePoints();
}

// 829c5818
void ContactPair::RemakePoints()
{
    const Pose body0 = GetBodyPose(Shapes[0]->OwnerBody);
    const Pose body1 = GetBodyPose(Shapes[1]->OwnerBody);
    for (const FoundContact& found : Found)
    {
        const NxMaterial& material0 = *OwnerScene->GetMaterial(found.Materials[0]);
        const NxMaterial& material1 = *OwnerScene->GetMaterial(found.Materials[1]);
        ContactPoint contact;
        NxVec3 tangent0;
        NxVec3 tangent1;
        CombineFriction(found.Shapes, material0, material1, found.Normal, contact.Friction, tangent0, tangent1);
        if (contact.Friction.Flags & NX_MF_DISABLE_FRICTION)
            contact.Friction.Static[0] = contact.Friction.Static[1] = contact.Friction.Dynamic[0] = contact.Friction.Dynamic[1] = 0.0f;
        for (int i = 0; i < 2; ++i)
        {
            const Pose& body = i ? body1 : body0;
            contact.Shapes[i] = found.Shapes[i];
            contact.LocalPositions[i] = body.TransformInverse(found.Point);
            contact.LocalNormals[i] = RotateInverse(body.q, found.Normal);
            contact.Features[i] = found.Features[i];
        }
        contact.Position = found.Point;
        contact.Error = {found.Separation + found.Shapes[1]->SkinWidth + found.Shapes[0]->SkinWidth, 0.0f, 0.0f};
        contact.Orientation = MakeOrientation(found.Normal, tangent0, tangent1);
        contact.Restitution = CombineRestitution(material0, material1);
        contact.Point = 0;
        contact.Used = true;
        contact.Anisotropic = contact.Friction.Flags & NX_MF_ANISOTROPIC;
        contact.NoStrongFriction = contact.Friction.Flags & NX_MF_DISABLE_STRONG_FRICTION;
        Points.PushBack(contact);
    }
}

// 829c0920
void ContactPair::UpdatePoints()
{
    NxUserContactModify* modify = Flags & PAIR_MODIFIED_BY_GAME ? OwnerScene->ContactModify : nullptr;
    const Body* bodies[2] = {Shapes[0]->OwnerBody, Shapes[1]->OwnerBody};
    const Pose poses[2] = {GetBodyPose(bodies[0]), GetBodyPose(bodies[1])};
    const bool reportsForces = Flags & (PAIR_SUMS_FORCES | PAIR_POINT_FORCES);
    for (ContactPoint& contact : Points)
    {
        if (!contact.Used || HasNoResponse(*contact.Shapes[0]) || HasNoResponse(*contact.Shapes[1]))
            continue;
        PxdContactPointDesc desc;
        for (int i = 0; i < 2; ++i)
            desc.poses[i] = {contact.LocalPositions[i], MultiplyQuat(Conjugate(poses[i].q), contact.Orientation)};
        if (contact.Point)
        {
            PxdContactPointSetPose(contact.Point, PXD_POINT_POSE_0, desc.poses[0]);
            PxdContactPointSetPose(contact.Point, PXD_POINT_POSE_1, desc.poses[1]);
            PxdContactPointSetVec3(contact.Point, PXD_POINT_ERROR, contact.Error);
            PxdContactPointSetInt(contact.Point, PXD_POINT_REPORTS_FORCES, reportsForces);
        }
        else
        {
            for (int i = 0; i < 2; ++i)
                desc.atoms[i] = bodies[i] ? bodies[i]->LowLevelBody : 0;
            desc.error = contact.Error;
            desc.frictions[0] = contact.Friction.Static[0];
            desc.frictions[1] = contact.Friction.Static[1];
            desc.frictions[2] = contact.Friction.Dynamic[0];
            desc.frictions[3] = contact.Friction.Dynamic[1];
            desc.restitution = contact.Restitution;
            desc.anisotropic = contact.Anisotropic;
            desc.reportsForces = reportsForces;
            contact.Point = PxdContactPointCreate(OwnerScene->LowLevel, desc);
        }
        if (modify)
            ModifyContactPoint(contact.Point, *modify, contact.Shapes[0]->ApiShape, contact.Shapes[1]->ApiShape);
    }
}

// 829bf3e8: turns the point so that its tangents lie along the directions of the friction.
void ContactPair::RealignPoint(PxdHandle point, const ShapeSim* const shapes[2], const NxMaterial* const materials[2])
{
    const NxQuat body0 = GetBodyPose(Shapes[0]->OwnerBody).q;
    const NxQuat body1 = GetBodyPose(Shapes[1]->OwnerBody).q;
    PxdContactPointPose pose0 = PxdContactPointGetPose(point, PXD_POINT_POSE_0);
    PxdContactPointPose pose1 = PxdContactPointGetPose(point, PXD_POINT_POSE_1);
    const NxQuat before = MultiplyQuat(body0, pose0.orientation);
    const NxVec3 worldError = Rotate(before, PxdContactPointGetVec3(point, PXD_POINT_ERROR));
    const NxVec3 normal = Rotate(before, {1.0f, 0.0f, 0.0f});

    CombinedFriction friction;
    NxVec3 tangent0;
    NxVec3 tangent1;
    CombineAnisotropicFriction(const_cast<ShapeSim* const*>(shapes), *materials[0], *materials[1], normal, friction, tangent0, tangent1);
    const NxQuat after = MakeOrientation(normal, tangent0, tangent1);
    pose0.orientation = MultiplyQuat(Conjugate(body0), after);
    pose1.orientation = MultiplyQuat(Conjugate(body1), after);
    NxVec3 error = RotateInverse(after, worldError);
    if (friction.Flags & NX_MF_DISABLE_STRONG_FRICTION)
        error.y = error.z = 0.0f;
    if (friction.Flags & NX_MF_DISABLE_FRICTION)
        friction.Static[0] = friction.Static[1] = friction.Dynamic[0] = friction.Dynamic[1] = 0.0f;
    PxdContactPointSetPose(point, PXD_POINT_POSE_0, pose0);
    PxdContactPointSetPose(point, PXD_POINT_POSE_1, pose1);
    SetFrictions(point, friction);
    PxdContactPointSetVec3(point, PXD_POINT_ERROR, error);
    PxdContactPointSetInt(point, PXD_POINT_ANISOTROPIC, 1);
}

// the shape with triangle materials gives the material of the triangle that was hit.
void ContactPair::AdjustTriangleMaterials(const ContactPart& part, const PxdHandle* points, u32 count)
{
    const u32 side = (part.Flags & (PART_FIRST_HAS_MATERIALS | PART_SECOND_HAS_MATERIALS)) == PART_SECOND_HAS_MATERIALS ? 1 : 0;
    for (u32 i = 0; i < count; ++i)
    {
        const u32 triangle = PxdContactPointGetInt(points[i], side ? PXD_POINT_FEATURE_1 : PXD_POINT_FEATURE_0);
        const NxMaterial* materials[2];
        materials[side] = OwnerScene->GetMaterial(part.Shapes[side]->GetTriangleMaterial(triangle));
        materials[1 - side] = OwnerScene->GetMaterial(part.Shapes[1 - side]->Material);
        if ((materials[0]->flags | materials[1]->flags) & NX_MF_ANISOTROPIC)
        {
            RealignPoint(points[i], part.Shapes, materials);
            continue;
        }
        CombinedFriction friction;
        CombineFriction(*materials[0], *materials[1], friction);
        if (friction.Flags & NX_MF_DISABLE_FRICTION)
            friction.Static[0] = friction.Static[1] = friction.Dynamic[0] = friction.Dynamic[1] = 0.0f;
        if (friction.Flags & NX_MF_DISABLE_STRONG_FRICTION)
            ForgetSlip(points[i]);
        SetFrictions(points[i], friction);
    }
}

// 829c0388
void ContactPair::AdjustLowLevelPoints()
{
    CoreArray<PxdHandle> points;
    for (u32 i = 0; i < PartCount; ++i)
    {
        const ContactPart& part = Parts[i];
        if (!part.Contact || !(Flags & PAIR_ADJUSTS_POINTS) || (part.Flags & PART_ASLEEP))
            continue;
        const u32 count = PxdContactGetPointCount(part.Contact);
        if (!count)
            continue;
        points.Truncate(0);
        for (u32 k = 0; k < count; ++k)
            points.PushBack(0);
        PxdContactGetPoints(part.Contact, points.begin());

        if (part.Flags & (PART_FIRST_HAS_MATERIALS | PART_SECOND_HAS_MATERIALS))
            AdjustTriangleMaterials(part, points.begin(), count);
        else if (part.Flags & PART_ANISOTROPIC)
        {
            const NxMaterial* materials[2] = {OwnerScene->GetMaterial(part.Shapes[0]->Material), OwnerScene->GetMaterial(part.Shapes[1]->Material)};
            for (const PxdHandle point : points)
                RealignPoint(point, part.Shapes, materials);
        }
        else if (part.Flags & PART_NO_STRONG_FRICTION)
            for (const PxdHandle point : points)
                ForgetSlip(point);

        if ((Flags & PAIR_MODIFIED_BY_GAME) && OwnerScene->ContactModify)
            for (const PxdHandle point : points)
                ModifyContactPoint(point, *OwnerScene->ContactModify, part.Shapes[0]->ApiShape, part.Shapes[1]->ApiShape);
    }
}

// 829bfef0
void ModifyContactPoint(PxdHandle point, NxUserContactModify& callback, const NxShape* shape0, const NxShape* shape1)
{
    const u32 feature0 = PxdContactPointGetInt(point, PXD_POINT_FEATURE_0);
    const u32 feature1 = PxdContactPointGetInt(point, PXD_POINT_FEATURE_1);
    const PxdContactPointPose pose0 = PxdContactPointGetPose(point, PXD_POINT_POSE_0);
    const PxdContactPointPose pose1 = PxdContactPointGetPose(point, PXD_POINT_POSE_1);
    NxContactCallbackData data;
    data.localpos0 = pose0.position;
    data.localorientation0 = pose0.orientation;
    data.localpos1 = pose1.position;
    data.localorientation1 = pose1.orientation;
    data.maxImpulse = PxdContactPointGetFloat(point, PXD_POINT_MAX_IMPULSE);
    data.minImpulse = PxdContactPointGetFloat(point, PXD_POINT_MIN_IMPULSE);
    data.error = PxdContactPointGetVec3(point, PXD_POINT_ERROR);
    data.target = PxdContactPointGetVec3(point, PXD_POINT_TARGET);
    data.staticFriction0 = PxdContactPointGetFloat(point, PXD_POINT_FRICTION);
    data.staticFriction1 = PxdContactPointGetFloat(point, PXD_POINT_FRICTION + 1);
    data.dynamicFriction0 = PxdContactPointGetFloat(point, PXD_POINT_FRICTION + 2);
    data.dynamicFriction1 = PxdContactPointGetFloat(point, PXD_POINT_FRICTION + 3);
    data.restitution = PxdContactPointGetFloat(point, PXD_POINT_RESTITUTION);

    u32 changes = NX_CCC_NONE;
    if (!callback.onContactConstraint(changes, shape0, shape1, feature0, feature1, data))
    {
        // a contact without impulse does nothing.
        data.minImpulse = data.maxImpulse = 0.0f;
        changes |= NX_CCC_MINIMPULSE | NX_CCC_MAXIMPULSE;
    }
    if (changes & NX_CCC_MINIMPULSE)
        PxdContactPointSetFloat(point, PXD_POINT_MIN_IMPULSE, data.minImpulse);
    if (changes & NX_CCC_MAXIMPULSE)
        PxdContactPointSetFloat(point, PXD_POINT_MAX_IMPULSE, data.maxImpulse);
    if (changes & NX_CCC_ERROR)
        PxdContactPointSetVec3(point, PXD_POINT_ERROR, data.error);
    if (changes & NX_CCC_TARGET)
        PxdContactPointSetVec3(point, PXD_POINT_TARGET, data.target);
    if (changes & (NX_CCC_LOCALPOSITION0 | NX_CCC_LOCALORIENTATION0))
        PxdContactPointSetPose(point, PXD_POINT_POSE_0, {data.localpos0, data.localorientation0});
    if (changes & (NX_CCC_LOCALPOSITION1 | NX_CCC_LOCALORIENTATION1))
        PxdContactPointSetPose(point, PXD_POINT_POSE_1, {data.localpos1, data.localorientation1});
    if (changes & NX_CCC_STATICFRICTION0)
        PxdContactPointSetFloat(point, PXD_POINT_FRICTION, data.staticFriction0);
    if (changes & NX_CCC_STATICFRICTION1)
        PxdContactPointSetFloat(point, PXD_POINT_FRICTION + 1, data.staticFriction1);
    if (changes & NX_CCC_DYNAMICFRICTION0)
        PxdContactPointSetFloat(point, PXD_POINT_FRICTION + 2, data.dynamicFriction0);
    if (changes & NX_CCC_DYNAMICFRICTION1)
        PxdContactPointSetFloat(point, PXD_POINT_FRICTION + 3, data.dynamicFriction1);
    if (changes & NX_CCC_RESTITUTION)
        PxdContactPointSetFloat(point, PXD_POINT_RESTITUTION, data.restitution);
}
