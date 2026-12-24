#include "PxdContact.h"

#include "PxdObjects.h"

namespace
{
constexpr u32 HANDLE_TYPE_MASK = 0x3f00000;
constexpr u32 SHAPE_INSTANCE_HANDLE = 0x400000;

PxdContact* GetContact(PxdHandle contact) { return PxdGetContextOf(contact)->GetContact(contact); }
PxdContactPoint* GetPoint(PxdHandle point) { return PxdGetContextOf(point)->GetContactPoint(point); }
}

// 829efa20
PxdHandle PxdContactCreate(PxdHandle context, const PxdContactDesc& desc)
{
    if (desc.type != 1)
        return 0;
    PxdContextObject* object = PxdGetContext(context);
    for (PxdHandle shape : desc.shapes)
        if ((shape & HANDLE_TYPE_MASK) != SHAPE_INSTANCE_HANDLE)
            return 0;
    if (!object->GetShapeInstance(desc.shapes[0]) || !object->GetShapeInstance(desc.shapes[1]))
        return 0;
    const PxdContact* contact = object->CreateContact(desc);
    return contact ? contact->GetHandle() : 0;
}

// 829efaf8
void PxdContactRelease(PxdHandle contact) { GetContact(contact)->Release(); }

// 829efb48
u32 PxdContactGetPointCount(PxdHandle contact) { return GetContact(contact)->GetPointCount(); }

// 829efb98
void PxdContactWakeUp(PxdHandle contact) { GetContact(contact)->WakeUp(); }

// 829efbe8
u32 PxdContactAddPage(PxdHandle contact, PxdHandle page) { return GetContact(contact)->AddPage(page); }

// 829efc48
u32 PxdContactRemovePage(PxdHandle contact, PxdHandle page) { return GetContact(contact)->RemovePage(page); }

// 829efca8
void PxdContactPutToSleep(PxdHandle contact) { GetContact(contact)->PutToSleep(); }

// 829efcf8
void PxdContactGetPoints(PxdHandle contact, PxdHandle* points) { GetContact(contact)->GetPoints(points); }

// 829ac228
PxdHandle PxdContactPointCreate(PxdHandle context, const PxdContactPointDesc& desc)
{
    const PxdContactPoint* point = PxdGetContext(context)->CreateContactPoint(desc);
    return point ? point->GetHandle() : 0;
}

// 829ac298
void PxdContactPointRelease(PxdHandle point) { GetPoint(point)->Release(); }

// 829ac2e8
void PxdContactPointSetFloat(PxdHandle point, int parameter, NxReal value)
{
    PxdContactPoint* object = GetPoint(point);
    switch (parameter)
    {
    case PXD_POINT_MIN_IMPULSE: object->SetMinImpulse(value); break;
    case PXD_POINT_MAX_IMPULSE: object->SetMaxImpulse(value); break;
    case PXD_POINT_FRICTION:
    case PXD_POINT_FRICTION + 1:
    case PXD_POINT_FRICTION + 2:
    case PXD_POINT_FRICTION + 3: object->SetFriction(parameter - PXD_POINT_FRICTION, value); break;
    case PXD_POINT_RESTITUTION: object->SetRestitution(value); break;
    }
}

// 829ac3e0
NxReal PxdContactPointGetFloat(PxdHandle point, int parameter)
{
    const PxdContactPoint* object = GetPoint(point);
    switch (parameter)
    {
    case PXD_POINT_MIN_IMPULSE: return object->GetMinImpulse();
    case PXD_POINT_MAX_IMPULSE: return object->GetMaxImpulse();
    case PXD_POINT_FRICTION:
    case PXD_POINT_FRICTION + 1:
    case PXD_POINT_FRICTION + 2:
    case PXD_POINT_FRICTION + 3: return object->GetFriction(parameter - PXD_POINT_FRICTION);
    case PXD_POINT_RESTITUTION: return object->GetRestitution();
    }
    return 0.0f;
}

// 829ac500
void PxdContactPointSetVec3(PxdHandle point, int parameter, const NxVec3& value)
{
    PxdContactPoint* object = GetPoint(point);
    if (parameter == PXD_POINT_ERROR)
        object->SetError(value);
    else if (parameter == PXD_POINT_TARGET)
        object->SetTarget(value);
}

// 829ac588
NxVec3 PxdContactPointGetVec3(PxdHandle point, int parameter)
{
    const PxdContactPoint* object = GetPoint(point);
    switch (parameter)
    {
    case PXD_POINT_ERROR: return object->GetError();
    case PXD_POINT_TARGET: return object->GetTarget();
    case PXD_POINT_FORCE: return object->GetForce();
    }
    return {0.0f, 0.0f, 0.0f};
}

// 829ac668
void PxdContactPointSetInt(PxdHandle point, int parameter, u32 value)
{
    PxdContactPoint* object = GetPoint(point);
    if (parameter == PXD_POINT_ANISOTROPIC)
        object->SetAnisotropic(value != 0);
    else if (parameter == PXD_POINT_REPORTS_FORCES)
        object->SetReportsForces(value != 0);
}

// 829ac6d8
u32 PxdContactPointGetInt(PxdHandle point, int parameter)
{
    const PxdContactPoint* object = GetPoint(point);
    switch (parameter)
    {
    case PXD_POINT_ANISOTROPIC: return object->IsAnisotropic();
    case PXD_POINT_REPORTS_FORCES: return object->ReportsForces();
    case PXD_POINT_FEATURE_0: return object->GetFeature0();
    case PXD_POINT_FEATURE_1: return object->GetFeature1();
    }
    return 0;
}

// 829ac7d0
void PxdContactPointSetPose(PxdHandle point, int parameter, const PxdContactPointPose& pose)
{
    PxdContactPoint* object = GetPoint(point);
    if (parameter == PXD_POINT_POSE_0)
        object->SetPose0(pose);
    else if (parameter == PXD_POINT_POSE_1)
        object->SetPose1(pose);
}

// 829ac858
PxdContactPointPose PxdContactPointGetPose(PxdHandle point, int parameter)
{
    const PxdContactPoint* object = GetPoint(point);
    if (parameter == PXD_POINT_POSE_0)
        return object->GetPose0();
    if (parameter == PXD_POINT_POSE_1)
        return object->GetPose1();
    PxdContactPointPose pose;
    pose.position = {0.0f, 0.0f, 0.0f};
    pose.orientation = {0.0f, 0.0f, 0.0f, 1.0f};
    return pose;
}
