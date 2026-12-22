#include "SpringAndDamperEffector.h"

#include "Body.h"
#include "Scene.h"

// 82a40b58
Effector::~Effector()
{
    for (Body* body : Bodies)
    {
        if (body)
            body->RemoveObserver(this);
    }
}

// 82a40a90
void Effector::SetBodies(Body* body0, Body* body1)
{
    for (Body* body : Bodies)
    {
        if (body)
            body->RemoveObserver(this);
    }
    Bodies[0] = body0;
    Bodies[1] = body1;
    for (Body* body : Bodies)
    {
        if (body)
            body->AddObserver(this);
    }
}

// 82a40b18: a body that is not the first one is taken for the second, as on the console.
void Effector::OnObservedEvent(int event, Observable* object)
{
    if (event != OBSERVED_OBJECT_DELETED)
        return;
    if (Bodies[0] == static_cast<Body*>(object))
        Bodies[0] = nullptr;
    else
        Bodies[1] = nullptr;
}

// 829b8dc0
void SpringAndDamperEffector::SaveToDesc(SpringAndDamperState& state) const
{
    GetBodies(state.body[0], state.position[0], state.body[1], state.position[1]);
    state.parameters = P;
}

// 829b8e60
void SpringAndDamperEffector::SetBodies(Body* body0, const NxVec3& position0, Body* body1, const NxVec3& position1)
{
    Effector::SetBodies(body0, body1);
    LocalPosition[0] = body0 ? body0->MassPose.TransformInverse(position0) : position0;
    LocalPosition[1] = body1 ? body1->MassPose.TransformInverse(position1) : position1;
}

// 829b9050: the position of a missing body is left alone.
void SpringAndDamperEffector::GetBodies(Body*& body0, NxVec3& position0, Body*& body1, NxVec3& position1) const
{
    body0 = Bodies[0];
    body1 = Bodies[1];
    if (Bodies[0])
        position0 = Bodies[0]->MassPose.Transform(LocalPosition[0]);
    if (Bodies[1])
        position1 = Bodies[1]->MassPose.Transform(LocalPosition[1]);
}

// 829b9218
void SpringAndDamperEffector::SetLinearSpring(NxReal distCompressSaturate, NxReal distRelaxed, NxReal distStretchSaturate,
                                              NxReal maxCompressForce, NxReal maxStretchForce)
{
    P.distCompressSaturate = distCompressSaturate;
    P.distRelaxed = distRelaxed;
    P.distStretchSaturate = distStretchSaturate;
    P.maxCompressForce = maxCompressForce;
    P.maxStretchForce = maxStretchForce;
}

// 829b92e8
void SpringAndDamperEffector::GetLinearSpring(NxReal& distCompressSaturate, NxReal& distRelaxed,
                                              NxReal& distStretchSaturate, NxReal& maxCompressForce,
                                              NxReal& maxStretchForce) const
{
    distCompressSaturate = P.distCompressSaturate;
    distRelaxed = P.distRelaxed;
    distStretchSaturate = P.distStretchSaturate;
    maxCompressForce = P.maxCompressForce;
    maxStretchForce = P.maxStretchForce;
}

// 829b9230
void SpringAndDamperEffector::SetLinearDamper(NxReal velCompressSaturate, NxReal velStretchSaturate,
                                              NxReal maxCompressForce, NxReal maxStretchForce)
{
    P.velCompressSaturate = velCompressSaturate;
    P.velStretchSaturate = velStretchSaturate;
    P.dampMaxCompressForce = maxCompressForce;
    P.dampMaxStretchForce = maxStretchForce;
}

// 829b9318
void SpringAndDamperEffector::GetLinearDamper(NxReal& velCompressSaturate, NxReal& velStretchSaturate,
                                              NxReal& maxCompressForce, NxReal& maxStretchForce) const
{
    velCompressSaturate = P.velCompressSaturate;
    velStretchSaturate = P.velStretchSaturate;
    maxCompressForce = P.dampMaxCompressForce;
    maxStretchForce = P.dampMaxStretchForce;
}

// 829b9248: positive pushes the bodies apart.
NxReal SpringAndDamperEffector::GetSpringForce(NxReal distance) const
{
    if (distance > P.distRelaxed)
    {
        const NxReal force = P.maxStretchForce;
        if (!(force > 0.0f))
            return 0.0f;
        if (!(distance < P.distStretchSaturate))
            return -force;
        return -(force / (P.distStretchSaturate - P.distRelaxed)) * (distance - P.distRelaxed);
    }
    const NxReal force = P.maxCompressForce;
    if (!(force > 0.0f))
        return 0.0f;
    if (!(distance > P.distCompressSaturate))
        return force;
    const NxReal range = P.distCompressSaturate - P.distRelaxed;
    return force * distance / range - P.distRelaxed * force / range;
}

// the second half of 829b93e0.
NxReal SpringAndDamperEffector::GetDamperForce(NxReal velocity) const
{
    if (velocity > 0.0f)
    {
        const NxReal force = P.dampMaxStretchForce;
        if (!(force > 0.0f))
            return 0.0f;
        return velocity < P.velStretchSaturate ? -(force / P.velStretchSaturate) * velocity : -force;
    }
    const NxReal force = P.dampMaxCompressForce;
    if (!(force > 0.0f))
        return 0.0f;
    return velocity > P.velCompressSaturate ? (force / P.velCompressSaturate) * velocity : force;
}

// 829b93e0
void SpringAndDamperEffector::Apply(Body* body0, Body* body1)
{
    const NxVec3 position0 = body0 ? body0->MassPose.Transform(LocalPosition[0]) : LocalPosition[0];
    const NxVec3 position1 = body1 ? body1->MassPose.Transform(LocalPosition[1]) : LocalPosition[1];
    const NxVec3 velocity0 = body0 ? body0->GetVelocityAt(position0) : NxVec3();
    const NxVec3 velocity1 = body1 ? body1->GetVelocityAt(position1) : NxVec3();
    NxVec3 direction = position1 - position0;
    const NxReal distance = Length(direction);
    direction.Normalize();
    // the console multiplies the closing speed by the distance once more. kept.
    const NxReal velocity = (velocity1 - velocity0).Dot(direction) * distance;
    const NxVec3 force = direction * (GetSpringForce(distance) + GetDamperForce(velocity));
    const NxReal timeStep = GetScene()->TimeStep;
    if (body0 && body0->Active && body0->CanMove())
        body0->AddForceAtPosition(force * -timeStep, position0, static_cast<NxForceMode>(BODY_IMPULSE));
    if (body1 && body1->Active && body1->CanMove())
        body1->AddForceAtPosition(force * timeStep, position1, static_cast<NxForceMode>(BODY_IMPULSE));
}
