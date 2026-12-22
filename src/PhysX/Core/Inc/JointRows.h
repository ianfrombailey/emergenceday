// helpers the joint types share for the constraint rows between their two bodies. the console has them inlined.
#pragma once

#include "Body.h"
#include "Joints.h"
#include "Scene.h"

inline NxVec3 ToWorld(const Body* body, const NxVec3& point) { return body ? body->MassPose.Transform(point) : point; }
inline NxVec3 ToLocal(const Body* body, const NxVec3& point) { return body ? body->MassPose.TransformInverse(point) : point; }
inline NxVec3 ToWorldAxis(const Body* body, const NxVec3& axis) { return body ? Rotate(body->MassPose.q, axis) : axis; }
inline NxVec3 ToLocalAxis(const Body* body, const NxVec3& axis) { return body ? RotateInverse(body->MassPose.q, axis) : axis; }

inline NxQuat GetBodyRotation(const Body* body)
{
    if (body)
        return body->MassPose.q;
    NxQuat identity;
    identity.x = identity.y = identity.z = 0.0f;
    identity.w = 1.0f;
    return identity;
}

// the rotation from the first body to the second.
inline NxQuat GetRelativeRotation(const Body* first, const Body* second)
{
    const NxQuat inverse = Conjugate(GetBodyRotation(first));
    return second ? MultiplyQuat(inverse, second->MassPose.q) : inverse;
}

// a description between two bodies with the same limit in both directions.
inline PxdConstraintDesc MakeRowDesc(PxdConstraintType type, const Body* first, const Body* second, NxReal maxForce)
{
    PxdConstraintDesc desc;
    desc.type = type;
    desc.body[0] = first ? first->LowLevelBody : 0;
    desc.body[1] = second ? second->LowLevelBody : 0;
    desc.minForce = -maxForce;
    desc.maxForce = maxForce;
    desc.forceLimited = maxForce < NX_MAX_REAL;
    return desc;
}

// the parts of a row that follow the bodies.
inline void SetRow(PxdHandle row, NxReal offset, const NxVec3& axis0, const NxVec3& axis1)
{
    PxdConstraintSetFloat(row, PXD_CONSTRAINT_LINEAR_OFFSET, offset);
    PxdConstraintSetVec3(row, PXD_CONSTRAINT_AXIS_0, axis0);
    PxdConstraintSetVec3(row, PXD_CONSTRAINT_AXIS_1, axis1);
}

inline PxdHandle CreateRow(const Scene* scene, PxdConstraintDesc& desc, NxReal offset, const NxVec3& axis0, const NxVec3& axis1)
{
    desc.offset = offset;
    desc.axis[0] = axis0;
    desc.axis[1] = axis1;
    return PxdConstraintCreate(scene->LowLevel, desc);
}

inline void ReleaseRow(PxdHandle& row)
{
    if (row)
        PxdConstraintRelease(row);
    row = 0;
}

// the turn that is left to reach the wanted relative rotation, as a small vector in the world.
inline NxVec3 GetRotationError(const Body* first, const Body* second, const NxQuat& wanted)
{
    const NxQuat error = MultiplyQuat(GetRelativeRotation(first, second), wanted);
    NxVec3 turn(error.x, error.y, error.z);
    if (!(error.w >= 0.0f))
        turn = turn * -1.0f;
    return ToWorldAxis(first, turn);
}

// the rotation that turns the world axes into these three.
inline NxQuat GetAxesRotation(const NxVec3& axis, const NxVec3& normal, const NxVec3& binormal)
{
    NxMat33 rows;
    const NxVec3* const vectors[3] = {&axis, &normal, &binormal};
    for (int i = 0; i < 3; ++i)
    {
        rows.m[i][0] = vectors[i]->x;
        rows.m[i][1] = vectors[i]->y;
        rows.m[i][2] = vectors[i]->z;
    }
    return Conjugate(rows.ToQuat());
}

// x is the joint axis, y the normal.
inline NxQuat GetAxesRotation(const NxVec3& axis, const NxVec3& normal)
{
    return GetAxesRotation(axis, normal, axis.Cross(normal));
}

inline const NxVec3 GWorldAxes[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
