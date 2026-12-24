// the wheel: a ray down from the axle, with the state of the contact under it. numbers are console offsets.
#pragma once

#include "PxdConstraint.h"
#include "SimpleShapes.h"

struct NxWheelContactData
{
    NxVec3 contactPoint;                                // 00
    NxVec3 contactNormal;                               // 0c
    NxVec3 longitudalDirection;                         // 18
    NxVec3 lateralDirection;                            // 24
    NxReal contactForce = 0.0f;                         // 30
    NxReal longitudalSlip = 0.0f;                       // 34
    NxReal lateralSlip = 0.0f;                          // 38
    NxReal longitudalImpulse = 0.0f;                    // 3c
    NxReal lateralImpulse = 0.0f;                       // 40
    u16 otherShapeMaterialIndex = 0;                    // 44
};

enum NxWheelShapeFlags : u32
{
    NX_WF_WHEEL_AXIS_CONTACT_NORMAL = 1,
    NX_WF_INPUT_LAT_SLIPVELOCITY = 2,
    NX_WF_INPUT_LNG_SLIPVELOCITY = 4,
    NX_WF_AXLE_SPEED_OVERRIDE = 0x10,
};

struct WheelContact
{
    NxVec3 Point;                                       // 00
    NxVec3 Normal;                                      // 0c
    NxVec3 LateralDirection;                            // 18
    NxVec3 LongitudalDirection;                         // 24
    NxReal Force = 0.0f;                                // 30
    ShapeSim* Other = nullptr;                          // 34
    u16 Material = 0;                                   // 38
    NxReal LongitudalSlip = 0.0f;                       // 3c
    NxReal LateralSlip = 0.0f;                          // 40
    NxReal LateralImpulse = 0.0f;                       // 44
    NxReal LongitudalImpulse = 0.0f;                    // 48
    NxReal AxleSpeed = 0.0f;                            // 4c
};

// 82076f00
class WheelShapeSim final : public SingleShapeSim<WheelShapeSim, WheelShape>
{
public:
    WheelShapeSim(const WheelCoreDesc& desc, Scene* scene, u32 id);
    ~WheelShapeSim();

    void SetRadius(NxReal radius) override { Settings.radius = radius; }                        // 829deea0
    NxReal GetRadius() const override { return Settings.radius; }                               // 829deea8
    void SetSuspensionTravel(NxReal travel) override { Settings.suspensionTravel = travel; }    // 829deeb0
    NxReal GetSuspensionTravel() const override { return Settings.suspensionTravel; }           // 829deeb8
    void SetInverseWheelMass(NxReal inverseMass) override { Settings.inverseWheelMass = inverseMass; }  // 829deec0
    NxReal GetInverseWheelMass() const override { return Settings.inverseWheelMass; }           // 829deec8
    void SetWheelFlags(u32 flags) override { Settings.wheelFlags = flags; }                     // 829deed0
    u32 GetWheelFlags() const override { return Settings.wheelFlags; }                          // 829deed8
    void SetMotorTorque(NxReal torque) override { Settings.motorTorque = torque; }              // 829deee0
    NxReal GetMotorTorque() const override { return Settings.motorTorque; }                     // 829deee8
    void SetBrakeTorque(NxReal torque) override { Settings.brakeTorque = torque; }              // 829deef0
    NxReal GetBrakeTorque() const override { return Settings.brakeTorque; }                     // 829deef8
    void SetSteerAngle(NxReal angle) override { Settings.steerAngle = angle; }                  // 829def00
    NxReal GetSteerAngle() const override { return Settings.steerAngle; }                       // 829def08
    void SetSuspension(NxSpringDesc spring) override { Settings.suspension = spring; }          // 829def10
    NxSpringDesc GetSuspension() const override { return Settings.suspension; }                 // 829def38
    void SetLongitudalTireForceFunction(NxTireFunctionDesc function) override { Settings.longitudalTireForceFunction = function; }  // 829def80
    NxTireFunctionDesc GetLongitudalTireForceFunction() const override { return Settings.longitudalTireForceFunction; }             // 829defb8
    void SetLateralTireForceFunction(NxTireFunctionDesc function) override { Settings.lateralTireForceFunction = function; }        // 829deff8
    NxTireFunctionDesc GetLateralTireForceFunction() const override { return Settings.lateralTireForceFunction; }                   // 829df030
    void SetAxleSpeed(NxReal speed) override;
    NxReal GetAxleSpeed() const override { return Current.AxleSpeed; }                          // 829def78
    Shape* GetContact(NxWheelContactData& contact) const override;

    void GetWorldSphere(NxSphere& sphere) const override;
    NxSphere GetLocalSphere() const override { return {{}, GetReach() * 0.5f}; }                // 829dea90
    void GetLocalBounds(NxBounds3& bounds) override { bounds = {{0.0f, -GetReach(), 0.0f}, {}}; }   // 829dea58
    void ComputeWorldBounds(NxBounds3& bounds) override;
    // a ray never hits a wheel.
    bool Raycast(const NxRay&, NxReal, u32, NxRaycastHit&, bool) const override { return false; }
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;
    void Visualize(NxDebugRenderable& renderable) override;
    bool FollowsBodyAtOnce() const override { return true; }
    // the low level knows nothing of a wheel.
    bool IsInLowLevel() const override { return true; }
    void ForgetContactShape(const ShapeSim* shape) override;

    // keeps the contact that is nearest to the axle in this step.
    void AddContact(Body* const bodies[2], const NxVec3& point, const NxVec3& normal, ShapeSim& other, u16 material);
    // turns the wheel and reads the force of the contact in the last step. the contact is gone then.
    void Advance(NxReal dt, NxReal inverseDt);
    // the rows of the suspension and of the tire for the contact of this step.
    void UpdateConstraints();

    void PublishContact() { Current = Next; }
    WheelContact Current;                               // 14c: what the game sees
    WheelContact Next;                                  // 19c: the one of this step
    NxWheelShapeDesc Settings;                          // 1ec
    NxReal RollAngle = 0.0f;                            // 2ac
    NxReal ContactSpeed = 0.0f;                         // 2b0
    NxReal ContactDistance = NX_MAX_REAL;               // 2b4: from the axle, the maximum without a contact
    Body* ContactBodies[2] = {};                        // 2b8: the normal points away from the second
    u32 SceneIndex = 0;                                 // 2c0
    PxdHandle Constraints[4] = {};                      // 2c8: spring, stop, longitudinal, lateral

private:
    NxReal GetReach() const { return Settings.radius + Settings.suspensionTravel; }
    NxSegment GetWorldSegment() const;
    void ReleaseConstraints();
    // the motor turns the wheel, the brake can stop it and not turn it back.
    NxReal ApplyTorques(NxReal speed, NxReal dt) const;
    PxdConstraintDesc MakeContactRow(const NxVec3& axis) const;
    void UpdateSuspension();
    void UpdateTire(const NxVec3& velocity, NxReal slope);
    void UpdateFriction();
};
