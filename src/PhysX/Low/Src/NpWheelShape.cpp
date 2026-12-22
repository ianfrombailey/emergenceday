#include "NpShapes.h"

namespace
{
// asymptote slip and value, extremum slip and value, stiffness.
constexpr const char* LongitudalNames[5] = {"Longitudal asymptote slip", "Longitudal asymptote value",
                                            "Longitudal extremum slip", "Longitudal extremum value",
                                            "Longitudal stiffness"};
constexpr const char* LateralNames[5] = {"Lateral asymptote slip", "Lateral asymptote value", "Lateral extremum slip",
                                         "Lateral extremum value", "Lateral stiffness"};
}

void NpWheelShape::WriteTire(const char* const (&names)[5], const NxTireFunctionDesc& function, bool create)
{
    Write(names[0], function.asymptoteSlip, create);
    Write(names[1], function.asymptoteValue, create);
    Write(names[2], function.extremumSlip, create);
    Write(names[3], function.extremumValue, create);
    Write(names[4], function.stiffnessFactor, create);
}

// 82999d38
NpWheelShape::NpWheelShape()
{
    NxTireFunctionDesc none;
    none.extremumSlip = none.extremumValue = none.asymptoteSlip = none.asymptoteValue = none.stiffnessFactor = 0.0f;

    Write("Radius", 0.0f, true);
    Write("Suspension damper", 0.0f, true);
    Write("Suspension spring", 0.0f, true);
    Write("Suspension damper", 0.0f, true);
    Write("Suspension target", 0.0f, true);
    Write("Suspension travel", 0.0f, true);
    Write("Contact", false, true);
    Write("Contact point", NxVec3(), true);
    Write("Contact normal", NxVec3(), true);
    Write("Steering angle", 0.0f, true);
    WriteTire(LongitudalNames, none, true);
    WriteTire(LateralNames, none, true);
    Write("Inverse mass", 0.0f, true);
}

// 82998ee8: a cylinder whose half length is half the radius.
bool NpWheelShape::AddInertia(NxInertiaTensor& inertia) const
{
    const NxReal radius = GetCore()->GetRadius();
    const NxMat34 pose = getLocalPose();
    inertia.AddCylinder(1.0f, 1, radius, radius * 0.5f, &pose);
    return true;
}

// 829989a8: spring and damper reach the debugger under each other's name, as on the console.
bool NpWheelShape::LoadFromDesc(const NxWheelShapeDesc& desc)
{
    LoadShared(desc);
    Write("Radius", desc.radius);
    Write("Suspension spring", desc.suspension.damper);
    Write("Suspension damper", desc.suspension.spring);
    Write("Suspension travel", desc.suspensionTravel);
    Write("Steering angle", desc.steerAngle);
    WriteTire(LongitudalNames, desc.longitudalTireForceFunction);
    WriteTire(LateralNames, desc.lateralTireForceFunction);
    Write("Inverse mass", desc.inverseWheelMass);
    return true;
}

// 8299a450
void NpWheelShape::saveToDesc(NxWheelShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        const WheelShape& core = *GetCore();
        desc.radius = core.GetRadius();
        desc.suspensionTravel = core.GetSuspensionTravel();
        desc.inverseWheelMass = core.GetInverseWheelMass();
        desc.wheelFlags = core.GetWheelFlags();
        desc.motorTorque = core.GetMotorTorque();
        desc.brakeTorque = core.GetBrakeTorque();
        desc.steerAngle = core.GetSteerAngle();
        desc.suspension = core.GetSuspension();
        desc.longitudalTireForceFunction = core.GetLongitudalTireForceFunction();
        desc.lateralTireForceFunction = core.GetLateralTireForceFunction();
        SaveShared(desc);
    }, 62);
}

// 82998f88
void NpWheelShape::setRadius(NxReal radius)
{
    Locked("setRadius", [&] {
        GetCore()->SetRadius(radius);
        Write("Radius", radius);
    }, 121);
}

// 82999098
void NpWheelShape::setSuspensionTravel(NxReal travel)
{
    Locked("setSuspensionTravel", [&] {
        GetCore()->SetSuspensionTravel(travel);
        Write("Suspension travel", travel);
    }, 128);
}

// 829991d8: the names are swapped here too.
void NpWheelShape::setSuspension(NxSpringDesc spring)
{
    Locked("setSuspension", [&] {
        GetCore()->SetSuspension(spring);
        Write("Suspension spring", spring.damper);
        Write("Suspension damper", spring.spring);
    }, 149);
}

// 8299a688
void NpWheelShape::setLongitudalTireForceFunction(NxTireFunctionDesc function)
{
    Locked("setLongitudalTireForceFunction", [&] {
        GetCore()->SetLongitudalTireForceFunction(function);
        WriteTire(LongitudalNames, function);
    }, 157);
}

// 82999338
void NpWheelShape::setLateralTireForceFunction(NxTireFunctionDesc function)
{
    Locked("setLateralTireForceFunction", [&] {
        GetCore()->SetLateralTireForceFunction(function);
        WriteTire(LateralNames, function);
    }, 168);
}

// 829995d0
void NpWheelShape::setInverseWheelMass(NxReal inverseMass)
{
    Locked("setInverseWheelMass", [&] {
        GetCore()->SetInverseWheelMass(inverseMass);
        Write("Inverse mass", inverseMass);
    }, 179);
}

// 829996e0
void NpWheelShape::setWheelFlags(u32 flags)
{
    Locked("setWheelFlags", [&] { GetCore()->SetWheelFlags(flags); }, 186);
}

// 829998a8
void NpWheelShape::setMotorTorque(NxReal torque)
{
    Locked("setMotorTorque", [&] { GetCore()->SetMotorTorque(torque); }, 225);
}

// 82999990
void NpWheelShape::setBrakeTorque(NxReal torque)
{
    Locked("setBrakeTorque", [&] { GetCore()->SetBrakeTorque(torque); }, 231);
}

// 82999a78
void NpWheelShape::setSteerAngle(NxReal angle)
{
    Locked("setSteerAngle", [&] {
        GetCore()->SetSteerAngle(angle);
        Write("Steering angle", angle);
    }, 237);
}

// 82999bd0
void NpWheelShape::setAxleSpeed(NxReal speed)
{
    Locked("setAxleSpeed", [&] { GetCore()->SetAxleSpeed(speed); }, 267);
}

// 82999cc8: the shape the wheel stands on, null in the air.
NxShape* NpWheelShape::getContact(NxWheelContactData& contact) const
{
    const Shape* shape = GetCore()->GetContact(contact);
    return shape ? shape->GetNxShape() : nullptr;
}

template class NpShapeT<WheelShape, NpWheelShapeInfo>;
