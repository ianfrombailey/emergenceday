// the pairs of the continuous collision, and the order of the two motions in a step.
#include "Body.h"
#include "CollisionDispatch.h"
#include "CompoundShapeSim.h"
#include "ContinuousCollider.h"
#include "ConvexShapeSim.h"
#include "MeshRay.h"
#include "MeshShapeSim.h"
#include "NxBoxUtil.h"
#include "NxDebugRenderable.h"
#include "OpcodeVolume.h"
#include "SceneQueryScope.h"
#include "ShapeQueries.h"
#include "TurnedBounds.h"
#include "SimCCDSkeleton.h"

namespace
{
// two bodies only collide continuously when one of the shapes asks for it.
constexpr u32 SHAPE_DYNAMIC_CCD = 0x2000;

// the time of an impact is a part of the first motion, or one more than a part of the second.
NxReal GetFirstPart(const ShapeSim& shape)
{
    const NxReal time = shape.OwnerBody->ImpactTime;
    return time < 1.0f ? time : 1.0f;
}

NxReal GetSecondPart(const ShapeSim& shape)
{
    const NxReal time = shape.OwnerBody->ImpactTime;
    return time > 1.0f && time < 2.0f ? time - 1.0f : 1.0f;
}

NxMat34 ToMatrix(const Pose& pose)
{
    NxMat34 matrix;
    matrix.M.FromQuat(pose.q);
    matrix.t = pose.p;
    return matrix;
}

// a shorter motion in a step is none.
constexpr NxReal MIN_MOTION = 0.0001f;
// an impact before this part of the step leaves no room to stop, the body leaves the other one instead.
constexpr NxReal EARLY_IMPACT = 0.01f;

// the bodies begin with the previous rotation, or already have the new one when they turned first.
Pose GetMovingPose(const Body& body, bool isSecond)
{
    return {isSecond ? body.MassPose.q : body.PreviousRotation, body.PreviousMassPosition};
}

void LeaveAtImpact(Body& body, const NxVec3& normal)
{
    if (!(body.State & BODY_AT_IMPACT))
        return;
    body.State |= BODY_NO_STEP_TURN;
    body.LeaveAlong(normal);
}

NxBox ToBox(const NxBounds3& bounds, const NxMat34& pose)
{
    const NxBox box = BoundsToBox(bounds);
    return {pose.Multiply(box.center), box.extents, pose.M};
}

struct SkeletonSize
{
    void Add(const ShapeSim& shape)
    {
        u32 faces, edges, vertices;
        shape.GetSkeletonSize(faces, edges, vertices);
        Faces += faces;
        Edges += edges;
        Vertices += vertices;
    }

    u32 Faces = 0, Edges = 0, Vertices = 0;
};

// the shape itself, or the ones in a compound.
struct ShapeParts
{
    explicit ShapeParts(ShapeSim& shape) : Owner(shape), IsCompound(shape.Type == NX_SHAPE_COMPOUND) {}
    u32 GetCount() const { return IsCompound ? Owner.GetChildCount() : 1; }
    ShapeSim& operator[](u32 index) const { return IsCompound ? *Owner.GetChild(index) : Owner; }

    ShapeSim& Owner;
    bool IsCompound;
};

Pose GetPartPose(const Pose& pose, const Body& body, const ShapeSim& part) { return Multiply(pose, Multiply(Inverse(body.LocalMassPose), part.Local)); }

// 82a26de8: grows by the boxes of the shape, the pose is the one of the mass frame.
void AddShapeBounds(const Pose& pose, const Body& body, ShapeSim& shape, NxBounds3& bounds)
{
    const ShapeParts parts(shape);
    for (u32 i = 0; i < parts.GetCount(); ++i)
    {
        const Pose partPose = GetPartPose(pose, body, parts[i]);
        NxBounds3 local = GetEmptyBounds();
        parts[i].GetLocalBounds(local);
        NxMat33 rotation;
        rotation.FromQuat(partPose.q);
        const NxVec3 center = rotation.Multiply((local.max + local.min) * 0.5f) + partPose.p;
        const NxVec3 extents = RotatedExtents(rotation, (local.max - local.min) * 0.5f);
        const NxVec3 min = center - extents, max = center + extents;
        bounds.min = {std::min(bounds.min.x, min.x), std::min(bounds.min.y, min.y), std::min(bounds.min.z, min.z)};
        bounds.max = {std::max(bounds.max.x, max.x), std::max(bounds.max.y, max.y), std::max(bounds.max.z, max.z)};
    }
}

// 82a27328: around the shape, along the axes of the mass frame.
NxBox GetMassFrameBox(const Pose& pose, const Body& body, ShapeSim& shape)
{
    NxBounds3 bounds = GetEmptyBounds();
    AddShapeBounds({{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}}, body, shape, bounds);
    return ToBox(bounds, ToMatrix(pose));
}

// 82a21260: the triangles of a mesh or a convex shape that the box touches. they stay until the next question.
u32 FindTriangles(Scene& scene, const ShapeSim& shape, const NxBox& box, const u32*& triangles)
{
    const Opcode::HybridModel* model = shape.Type == NX_SHAPE_MESH ? static_cast<const MeshShapeSim&>(shape).Mesh->Model
                                                                   : static_cast<const ConvexShapeSim&>(shape).Mesh->Model;
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(shape.GetWorldPose());
    ContactContext& context = *scene.Contacts->AcquireContext();
    context.Touched.Reset();
    Opcode::BoxCache cache;
    cache.Touched = &context.Touched;
    Opcode::BoxCollider collider;
    collider.SetFlags(0);
    const bool found = collider.Collide(cache, ToOrientedBox(box), model, nullptr, &toWorld) && collider.HasContact();
    triangles = context.Touched.GetEntries();
    const u32 count = found ? context.Touched.GetNbEntries() : 0;
    scene.Contacts->ReleaseContext(&context);
    return count;
}
}

// 82996650
void CollideContinuously(ShapeSim* a, ShapeSim* b, Scene& scene)
{
    if (a->IsTrigger() || b->IsTrigger())
        return;
    ShapeSim& moving = a->OwnerBody ? *a : *b;
    ShapeSim& other = a->OwnerBody ? *b : *a;
    const auto isFast = [](const ShapeSim& shape) { return (shape.OwnerBody->State & (BODY_MOVES_FAST | BODY_TURNS_FAST)) != 0; };
    const bool bothMove = a->OwnerBody && b->OwnerBody;
    if (!isFast(moving) && !(bothMove && isFast(other)))
        return;

    const ShapeParts otherParts(other);
    if (!bothMove)
    {
        for (u32 i = 0; i < otherParts.GetCount(); ++i)
            if (otherParts[i].Type == NX_SHAPE_MESH || otherParts[i].Type == NX_SHAPE_CONVEX)
                scene.ContinuousCollision.CollideWithTriangles(moving, otherParts[i]);
        return;
    }
    const ShapeParts movingParts(moving);
    for (u32 i = 0; i < movingParts.GetCount(); ++i)
    {
        ShapeSim& first = movingParts[i];
        if (!first.Skeleton)
            continue;
        for (u32 k = 0; k < otherParts.GetCount(); ++k)
        {
            ShapeSim& second = otherParts[k];
            if (second.Skeleton && (first.HasFlags(SHAPE_DYNAMIC_CCD) || second.HasFlags(SHAPE_DYNAMIC_CCD))
                && scene.PassesFilter(first, second))
                scene.ContinuousCollision.CollideSkeletons(first, second);
        }
    }
}

// 82a2cc78
void ContinuousCollider::CollideWithTriangles(ShapeSim& moving, ShapeSim& other)
{
    // each step begins with the other motion.
    const bool turnsFirst = moving.OwnerScene->StepStamp & 1;
    const NxReal part = GetFirstPart(moving);
    const NxReal time = turnsFirst ? TurnIntoTriangles(moving, other, false, part) : MoveIntoTriangles(moving, other, false, part);
    if (part < 1.0f || time != NX_MAX_REAL)
        return;
    if (turnsFirst)
        MoveIntoTriangles(moving, other, true, GetSecondPart(moving));
    else
        TurnIntoTriangles(moving, other, true, GetSecondPart(moving));
}

// 82a2d7a8
void ContinuousCollider::CollideSkeletons(ShapeSim& a, ShapeSim& b)
{
    if (!a.Skeleton || !b.Skeleton)
        return;
    const bool movesFirst = a.OwnerScene->StepStamp & 1;
    const NxReal part = std::max(GetFirstPart(a), GetFirstPart(b));
    const NxReal time = movesFirst ? MoveSkeletons(a, b, false, part) : TurnSkeletons(a, b, false, part);
    if (part < 1.0f || time != NX_MAX_REAL)
        return;
    const NxReal secondPart = std::max(GetSecondPart(a), GetSecondPart(b));
    if (movesFirst)
        TurnSkeletons(a, b, true, secondPart);
    else
        MoveSkeletons(a, b, true, secondPart);
}

// 82a20d38
void ContinuousCollider::SetMoving(const Pose& pose, const Body& body, ShapeSim& shape, const NxVec3& direction, const ShapeSim& other)
{
    const ShapeParts parts(shape);
    SkeletonSize size;
    for (u32 i = 0; i < parts.GetCount(); ++i)
        size.Add(parts[i]);
    Moving.Reserve(size.Faces, size.Edges, size.Vertices);
    for (u32 i = 0; i < parts.GetCount(); ++i)
    {
        if (!other.OwnerScene->PassesFilter(parts[i], other))
            continue;
        const Pose partPose = GetPartPose(pose, body, parts[i]);
        parts[i].AddSkeletonTo(Moving, partPose, RotateInverse(partPose.q, direction), direction);
    }
}

// 82a2aaf8: in the mass frame of the faster body, which stands still there.
NxReal ContinuousCollider::MoveSkeletons(ShapeSim& a, ShapeSim& b, bool isSecond, NxReal part)
{
    const NxReal timeStep = a.OwnerScene->TimeStep;
    const auto getMotion = [&](const ShapeSim& shape) { return shape.OwnerBody->StepLinearVelocity * timeStep * part; };
    const NxVec3 motionA = getMotion(a), motionB = getMotion(b);
    const NxReal lengthA = Length(motionA), lengthB = Length(motionB);
    if (lengthA < MIN_MOTION && lengthB < MIN_MOTION)
        return NX_MAX_REAL;
    const bool isAFaster = lengthA > lengthB;
    ShapeSim &placed = isAFaster ? a : b, &moving = isAFaster ? b : a;
    Body &placedBody = *placed.OwnerBody, &movingBody = *moving.OwnerBody;

    // the console takes the previous rotation here in the second motion too.
    const NxVec3 motion = RotateInverse(placedBody.PreviousRotation, isAFaster ? motionB - motionA : motionA - motionB);
    const NxReal length = Length(motion);
    if (length <= MIN_MOTION || !((placedBody.State | movingBody.State) & BODY_MOVES_FAST))
        return NX_MAX_REAL;
    const NxVec3 direction = motion * (1.0f / length);

    const Pose placedPose = GetMovingPose(placedBody, isSecond);
    SetMoving(Multiply(Inverse(placedPose), GetMovingPose(movingBody, isSecond)), movingBody, moving, direction, placed);
    SkeletonSize size;
    size.Add(placed);
    Placed.Reserve(size.Faces, size.Edges, size.Vertices);
    placed.AddSkeletonTo(Placed, Multiply(Inverse(placedBody.LocalMassPose), placed.Local));

    NxVec3 point, normal;
    const NxReal time = Sweep(direction, motion, point, normal);
    if (time >= 1.0f)
        return NX_MAX_REAL;
    normal = Rotate(placedPose.q, normal);
    const NxReal impact = time * part;
    const bool placedStops = placedBody.AdvancePosition(impact);
    const bool movingStops = movingBody.AdvancePosition(impact);
    if ((placedStops || movingStops) && !isSecond && impact < EARLY_IMPACT)
    {
        LeaveAtImpact(placedBody, -normal);
        LeaveAtImpact(movingBody, normal);
    }
    return impact;
}

// 82a279c8
NxReal ContinuousCollider::MoveIntoTriangles(ShapeSim& moving, ShapeSim& other, bool isSecond, NxReal part)
{
    Scene& scene = *moving.OwnerScene;
    Body& body = *moving.OwnerBody;
    const NxVec3 motion = body.StepLinearVelocity * scene.TimeStep * part;
    const NxReal length = Length(motion);
    if (length <= MIN_MOTION || !(body.State & BODY_MOVES_FAST))
        return NX_MAX_REAL;
    const NxVec3 direction = motion * (1.0f / length);

    // a box around the way of the shape, z is along the motion.
    const Pose pose = GetMovingPose(body, isSecond);
    NxVec3 across, side;
    NxNormalToTangents(direction, across, side);
    const NxMat34 frame = {MatrixFromColumns(side, -across, direction), body.PreviousMassPosition};
    NxBounds3 bounds = GetEmptyBounds();
    AddShapeBounds(Multiply(Inverse({frame.M.ToQuat(), frame.t}), pose), body, moving, bounds);
    bounds.max.z += length;
    const u32* triangles;
    const u32 count = FindTriangles(scene, other, ToBox(bounds, frame), triangles);
    if (!count)
        return NX_MAX_REAL;

    const NxMat34& otherPose = other.GetWorldPose();
    SetMoving(Multiply(Inverse({otherPose.M.ToQuat(), otherPose.t}), pose), body, moving, otherPose.M.MultiplyByTranspose(direction), other);
    NxVec3 point, normal;
    const NxReal time = SweepTriangles(other, triangles, count, direction, motion, point, normal);
    if (time >= 1.0f)
        return NX_MAX_REAL;
    const NxReal impact = time * part;
    if (body.AdvancePosition(impact) && !isSecond && impact < EARLY_IMPACT)
        LeaveAtImpact(body, normal);
    return impact;
}

// 82a208e0
void ContinuousCollider::SetPlaced(const Pose& pose, const Body& body, ShapeSim& shape)
{
    const ShapeParts parts(shape);
    SkeletonSize size;
    for (u32 i = 0; i < parts.GetCount(); ++i)
        size.Add(parts[i]);
    Placed.Reserve(size.Faces, size.Edges, size.Vertices);
    for (u32 i = 0; i < parts.GetCount(); ++i)
        parts[i].AddSkeletonTo(Placed, GetPartPose(pose, body, parts[i]));
}

// 82a1fea0
static void AddTurnedBounds(const NxBox& box, const NxVec3& axis, const NxVec3& center, const NxMat33& turn, NxBounds3& bounds)
{
    NxVec3 corners[8];
    NxComputeBoxPoints(box, corners);
    for (const NxVec3& corner : corners)
        AddTurnedPoint(corner, axis, center, turn, bounds);
}

// 82a2cde0: in the mass frame of the slower body, which stands still there.
NxReal ContinuousCollider::TurnSkeletons(ShapeSim& a, ShapeSim& b, bool isSecond, NxReal part)
{
    const NxReal timeStep = a.OwnerScene->TimeStep;
    const auto getRotation = [&](const ShapeSim& shape) { return shape.OwnerBody->StepAngularVelocity * timeStep * part; };
    const NxVec3 rotationA = getRotation(a), rotationB = getRotation(b);
    const NxReal angleA = Length(rotationA), angleB = Length(rotationB);
    if (angleA < MIN_MOTION && angleB < MIN_MOTION)
        return NX_MAX_REAL;
    const bool isAFaster = angleA > angleB;
    ShapeSim &placed = isAFaster ? b : a, &turning = isAFaster ? a : b;
    Body &placedBody = *placed.OwnerBody, &turningBody = *turning.OwnerBody;
    const NxVec3 slow = isAFaster ? rotationB : rotationA, fast = isAFaster ? rotationA : rotationB;

    // the slower turn only takes a little off the faster one.
    const NxReal lengths = Length(slow) * Length(fast);
    const NxReal cosine = lengths != 0.0f ? slow.Dot(fast) / lengths : 0.0f;
    Rotation = RotateInverse(placedBody.PreviousRotation, fast - slow * cosine * 0.1f);
    Angle = Length(Rotation);
    Axis = Angle != 0.0f ? Rotation * (1.0f / Angle) : Rotation;
    if (Angle <= MIN_MOTION || !((placedBody.State | turningBody.State) & BODY_TURNS_FAST))
        return NX_MAX_REAL;

    const auto getPose = [&](const Body& body) { return Pose{body.PreviousRotation, isSecond ? body.MassPose.p : body.PreviousMassPosition}; };
    const Pose placedPose = getPose(placedBody);
    Center = RotateInverse(placedPose.q, turningBody.PreviousMassPosition - placedPose.p);
    SetPlaced(Multiply(Inverse(placedPose), getPose(turningBody)), turningBody, turning);
    SkeletonSize size;
    size.Add(placed);
    PlacedTriangles.Reserve(size.Faces, size.Edges, size.Vertices);
    placed.AddSkeletonTo(PlacedTriangles, Multiply(Inverse(placedBody.LocalMassPose), placed.Local));

    NxReal time = NX_MAX_REAL;
    NxVec3 point, normal;
    SweepSkeletonTurn(time, point, normal);
    if (time < 0.0f || time >= 1.0f)
        return NX_MAX_REAL;
    normal = Rotate(placedPose.q, normal);
    const NxReal impact = time * part;
    const bool placedStops = placedBody.AdvanceRotation(impact);
    const bool turningStops = turningBody.AdvanceRotation(impact);
    if ((placedStops || turningStops) && !isSecond && impact < EARLY_IMPACT)
    {
        LeaveAtImpact(placedBody, -normal);
        LeaveAtImpact(turningBody, normal);
    }
    return impact;
}

// 82a2c790: the second motion turns around the previous position too, though the shape has moved on by then.
NxReal ContinuousCollider::TurnIntoTriangles(ShapeSim& moving, ShapeSim& other, bool isSecond, NxReal part)
{
    Scene& scene = *moving.OwnerScene;
    Body& body = *moving.OwnerBody;
    Center = body.PreviousMassPosition;
    Rotation = body.StepAngularVelocity * scene.TimeStep * part;
    Angle = Length(Rotation);
    Axis = Angle != 0.0f ? Rotation * (1.0f / Angle) : Rotation;
    if (Angle <= MIN_MOTION || !(body.State & BODY_TURNS_FAST))
        return NX_MAX_REAL;

    const Pose pose = {body.PreviousRotation, isSecond ? body.MassPose.p : body.PreviousMassPosition};
    NxBounds3 bounds = GetEmptyBounds();
    AddTurnedBounds(GetMassFrameBox(pose, body, moving), Axis, Center, GetTurn(Axis, Angle), bounds);
    const u32* triangles;
    const u32 count = FindTriangles(scene, other, BoundsToBox(bounds), triangles);
    if (!count)
        return NX_MAX_REAL;

    NxReal time = NX_MAX_REAL;
    NxVec3 point, normal;
    SetPlacedTriangles(other, bounds, triangles, count);
    SetPlaced(pose, body, moving);
    SweepTurn(time, point, normal);
    if (time < 0.0f || time >= 1.0f)
        return NX_MAX_REAL;
    const NxReal impact = time * part;
    if (body.AdvanceRotation(impact) && !isSecond && impact < EARLY_IMPACT)
        LeaveAtImpact(body, normal);
    return impact;
}
