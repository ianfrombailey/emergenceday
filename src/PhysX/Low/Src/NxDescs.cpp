// whether the descriptors of the api hold values that the sdk can work with.
#include "NxCloth.h"
#include "NxMaterial.h"
#include "NxMeshDescs.h"
#include "NxScene.h"
#include "NpActor.h"
#include "NxActorDescs.h"
#include "NxShapeDescs.h"

#include <cmath>

namespace
{
constexpr u32 NX_JOINT_TYPE_COUNT = 10;
constexpr u32 NX_SHAPE_TYPE_COUNT = 10;
constexpr NxReal PI = 3.141593f;
constexpr NxReal HALF_PI = 1.570796f;

bool IsFinite(const NxVec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

bool IsFinite(const NxMat34& pose)
{
    for (const auto& row : pose.M.m)
        for (const NxReal value : row)
            if (!std::isfinite(value))
                return false;
    return IsFinite(pose.t);
}

bool IsStatic(const NxActor* actor) { return actor && !actor->isDynamic(); }
bool IsLimited(NxD6JointMotion motion) { return motion == NX_D6JOINT_MOTION_LIMITED; }
bool IsFree(NxD6JointMotion motion) { return motion == NX_D6JOINT_MOTION_FREE; }
bool IsLocked(NxD6JointMotion motion) { return motion == NX_D6JOINT_MOTION_LOCKED; }
}

bool NxShapeDesc::isValid() const
{
    return IsFinite(localPose) && group < 32 && !(shapeFlags & 0xffff0000) && u32(type) < NX_SHAPE_TYPE_COUNT && materialIndex != 0xffff
        && (skinWidth == -1.0f || skinWidth >= 0.0f);
}

// 8295b4f0
bool NxPlaneShapeDesc::isValid() const { return IsFinite(normal) && std::isfinite(d) && NxShapeDesc::isValid(); }

bool NxSphereShapeDesc::isValid() const { return std::isfinite(radius) && radius > 0.0f && NxShapeDesc::isValid(); }

bool NxBoxShapeDesc::isValid() const
{
    return IsFinite(dimensions) && dimensions.x >= 0.0f && dimensions.y >= 0.0f && dimensions.z >= 0.0f && NxShapeDesc::isValid();
}

bool NxCapsuleShapeDesc::isValid() const
{
    return std::isfinite(radius) && radius > 0.0f && std::isfinite(height) && height > 0.0f && NxShapeDesc::isValid();
}

bool NxTireFunctionDesc::isValid() const
{
    return extremumSlip > 0.0f && extremumSlip < asymptoteSlip && extremumValue > 0.0f && asymptoteValue > 0.0f && !(stiffnessFactor < 0.0f);
}

bool NxWheelShapeDesc::isValid() const
{
    if (!std::isfinite(radius) || radius <= 0.0f || !std::isfinite(suspensionTravel) || suspensionTravel < 0.0f)
        return false;
    if (!std::isfinite(inverseWheelMass) || inverseWheelMass <= 0.0f || !std::isfinite(motorTorque))
        return false;
    if (!std::isfinite(brakeTorque) || brakeTorque < 0.0f || !std::isfinite(steerAngle))
        return false;
    if (suspension.spring < 0.0f || suspension.damper < 0.0f || suspension.targetValue < 0.0f || suspension.targetValue > 1.0f)
        return false;
    return longitudalTireForceFunction.isValid() && lateralTireForceFunction.isValid() && NxShapeDesc::isValid();
}

// inline in 82459860.
bool NxBodyDesc::isValid() const
{
    return mass >= 0.0f && wakeUpCounter >= 0.0f && linearDamping >= 0.0f && angularDamping >= 0.0f && CCDMotionThreshold >= 0.0f
        && IsFinite(massLocalPose);
}

// inline in 82459860. a body needs its mass from exactly one place: a density with shapes, a mass with shapes, or a mass with an inertia.
bool NxActorDesc::isValid() const
{
    if (!(density >= 0.0f) || (body && !body->isValid()) || !IsFinite(globalPose))
        return false;

    bool onlyTriggers = true;
    for (u32 i = 0; i < shapes.Size(); ++i)
    {
        if (!shapes[i]->isValid())
            return false;
        if (!(shapes[i]->shapeFlags & NX_TRIGGER_ENABLE))
            onlyTriggers = false;
    }
    const bool hasInertia = body && (body->massSpaceInertia.x != 0.0f || body->massSpaceInertia.y != 0.0f || body->massSpaceInertia.z != 0.0f);
    if (onlyTriggers && body && !(body->flags & NX_BF_KINEMATIC) && !(body->mass >= 0.0f && hasInertia))
        return false;

    const bool hasDensity = density != 0.0f;
    const bool hasMass = body && body->mass != 0.0f;
    if (shapes.Size() != 0)
    {
        if (!body || (hasDensity && !hasMass && !hasInertia) || (!hasDensity && hasMass && !hasInertia))
            return true;
    }
    return !hasDensity && hasMass && hasInertia;
}

bool NxJointDesc::isBaseValid() const
{
    // one side has to be able to move, an empty side is the world.
    if ((!actor[0] && !actor[1]) || IsStatic(actor[0]) || IsStatic(actor[1]) || u32(type) >= NX_JOINT_TYPE_COUNT)
        return false;
    for (int i = 0; i < 2; ++i)
    {
        if (localAxis[i].Dot(localAxis[i]) < 0.9f || localNormal[i].Dot(localNormal[i]) < 0.9f)
            return false;
        if (std::fabs(localAxis[i].Dot(localNormal[i])) > 0.1f)
            return false;
    }
    return maxForce > 0.0f && maxTorque > 0.0f;
}

bool NxD6JointDesc::isValid() const
{
    // the slerp drive needs all three turns.
    if ((flags & NX_D6JOINT_SLERP_DRIVE) && (IsLocked(swing1Motion) || IsLocked(swing2Motion) || IsLocked(twistMotion)))
        return false;
    if (IsLimited(swing1Motion) && !(swing1Limit.value >= 0.0f && swing1Limit.value <= PI))
        return false;
    if (IsLimited(swing2Motion) && !(swing2Limit.value >= 0.0f && swing2Limit.value <= PI))
        return false;
    if (IsLimited(twistMotion)
        && !(twistLimit.low.value >= -PI && twistLimit.high.value <= PI && twistLimit.low.value <= twistLimit.high.value))
        return false;
    // a single swing limit is a cone that cannot open further than half a turn.
    if (IsLimited(swing1Motion) && IsFree(swing2Motion) && !(swing1Limit.value <= HALF_PI))
        return false;
    if (IsLimited(swing2Motion) && IsFree(swing1Motion) && !(swing2Limit.value <= HALF_PI))
        return false;
    if ((flags & NX_D6JOINT_GEAR_ENABLED) && IsLocked(twistMotion))
        return false;
    return isBaseValid();
}

bool NxDistanceJointDesc::isValid() const
{
    if (!(maxDistance >= 0.0f && minDistance >= 0.0f) || spring.spring < 0.0f || spring.damper < 0.0f)
        return false;
    // the order only counts when both limits are the whole of the joint.
    if (minDistance > maxDistance && flags == (NX_DJF_MAX_DISTANCE_ENABLED | NX_DJF_MIN_DISTANCE_ENABLED))
        return false;
    return isBaseValid();
}

bool NxPulleyJointDesc::isValid() const
{
    return distance >= 0.0f && stiffness >= 0.0f && stiffness <= 1.0f && ratio >= 0.0f && motor.maxForce >= 0.0f && isBaseValid();
}

// inline in 829710a8 and 82960c50.
bool NxMaterialDesc::isValid() const
{
    if (dynamicFriction < 0.0f || staticFriction < 0.0f || restitution < 0.0f || restitution > 1.0f)
        return false;
    if (flags & NX_MF_ANISOTROPIC)
    {
        const NxReal lengthSquared = dirOfAnisotropy.Dot(dirOfAnisotropy);
        if (lengthSquared < 0.98f || lengthSquared > 1.03f || dynamicFrictionV < 0.0f || staticFrictionV < 0.0f)
            return false;
    }
    return frictionCombineMode <= NX_CM_MAX && restitutionCombineMode <= NX_CM_MAX;
}

// inline in 82993f58.
bool NxHeightFieldDesc::isValid() const
{
    return nbColumns >= 2 && nbRows >= 2 && format == FORMAT_S16_TM && sampleStride >= 4 && convexEdgeThreshold >= 0.0f
        && (flags & ~1u) == 0;
}

// inline in 82953090.
bool NxSceneDesc::isValid() const
{
    if (maxTimestep <= 0.0f || maxIter == 0 || s32(timeStepMethod) > 2 || (boundsPlanes && !maxBounds))
        return false;
    if (customScheduler && (internalThreadCount != 0 || backgroundThreadCount != 0))
        return false;
    if ((internalThreadCount != 0 && threadMask == 0) || (backgroundThreadCount != 0 && backgroundThreadMask == 0))
        return false;
    return reserved < 2;
}

// inline in 82963d30
bool NxClothDesc::isValid() const
{
    const auto isBetween = [](NxReal value, NxReal low, NxReal high) { return value >= low && value <= high; };
    // each buffer needs its count, and a stride.
    const bool hasVertices = meshData.verticesPosBegin || meshData.verticesNormalBegin;
    return clothMesh && IsFinite(globalPose) && thickness >= 0.0f && density > 0.0f && isBetween(bendingStiffness, 0.0f, 1.0f) &&
           isBetween(stretchingStiffness, 0.0f, 1.0f) && pressure >= 0.0f && tearFactor > 1.0f && attachmentTearFactor > 1.0f &&
           isBetween(friction, 0.0f, 1.0f) && !meshData.numVerticesPtr == !hasVertices && !meshData.numIndicesPtr == !meshData.indicesBegin &&
           !meshData.numParentIndicesPtr == !meshData.parentIndicesBegin &&
           (!meshData.verticesPosBegin || meshData.verticesPosByteStride) &&
           (!meshData.verticesNormalBegin || meshData.verticesNormalByteStride) && (!meshData.indicesBegin || meshData.indicesByteStride) &&
           (!meshData.parentIndicesBegin || meshData.parentIndicesByteStride) && isBetween(dampingCoefficient, 0.0f, 1.0f) &&
           collisionResponseCoefficient >= 0.0f && wakeUpCounter >= 0.0f && attachmentResponseCoefficient >= 0.0f &&
           collisionGroup < 32;
}

// 82956108
void NxJointDesc::setGlobalAnchor(const NxVec3& anchor)
{
    for (int i = 0; i < 2; ++i)
    {
        localAnchor[i] = anchor;
        if (!actor[i])
            continue;
        const NxMat34 pose = actor[i]->getGlobalPose();
        localAnchor[i] = pose.M.MultiplyByTranspose(anchor - pose.t);
    }
}

// 829561f0
void NxJointDesc::setGlobalAxis(const NxVec3& axis)
{
    NxVec3 unitAxis = axis, normal, binormal;
    const NxReal length = std::sqrt(axis.Dot(axis));
    if (length != 0.0f)
        unitAxis = axis * (1.0f / length);
    NxNormalToTangents(unitAxis, binormal, normal);
    for (int i = 0; i < 2; ++i)
    {
        localAxis[i] = unitAxis;
        localNormal[i] = normal;
        if (!actor[i])
            continue;
        const NxMat33 rotation = actor[i]->getGlobalPose().M;
        localAxis[i] = rotation.MultiplyByTranspose(unitAxis);
        localNormal[i] = rotation.MultiplyByTranspose(normal);
    }
}
