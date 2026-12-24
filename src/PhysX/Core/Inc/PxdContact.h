// the contacts of the low level between two of its shapes, and single contact points.
#pragma once

#include "PxdConstraint.h"


// 829ef9d0 sets it up. the members in between are numbered as on the console.
struct PxdContactDesc
{
    int type = 0;                                       // 00: 1 is the only one
    void* userData = nullptr;                           // 04
    PxdHandle shapes[2] = {};                           // 08
    NxReal staticFriction = 0.0f;                       // 10
    NxReal dynamicFriction = 0.0f;                      // 14
    NxReal restitution = 0.0f;                          // 18
    u32 maxContacts = 0;                                // 1c
    u32 needsStream = 0;                                // 20
    u32 reportsForces = 0;                              // 24
    u32 adjustsPoints = 0;                              // 28: the points are changed after they are made
    NxReal skinWidth = 0.2f;                            // 2c
    NxReal separation = 0.1f;                           // 30
    u32 noResponse = 0;                                 // 34
};

// both take the instance of a mesh page.
u32 PxdContactAddPage(PxdHandle contact, PxdHandle page);
u32 PxdContactRemovePage(PxdHandle contact, PxdHandle page);
PxdHandle PxdContactCreate(PxdHandle context, const PxdContactDesc& desc);      // 829efa20
void PxdContactRelease(PxdHandle contact);              // 829efaf8
void PxdContactWakeUp(PxdHandle contact);               // 829efb98
void PxdContactPutToSleep(PxdHandle contact);           // 829efca8
u32 PxdContactGetPointCount(PxdHandle contact);         // 829efb48
void PxdContactGetPoints(PxdHandle contact, PxdHandle* points);                 // 829efcf8

struct PxdContactPointPose
{
    NxVec3 position;                                    // 00
    NxQuat orientation;                                 // 0c: x is along the normal
};

// 829ac1d8
struct PxdContactPointDesc
{
    PxdHandle atoms[2] = {};                            // 00
    PxdContactPointPose poses[2];                       // 08, 24: in the frames of the bodies
    NxVec3 error;                                       // 40: the separation, then the way to the anchor along the surface
    NxVec3 target;                                      // 4c
    NxReal minImpulse = 0.0f;                           // 58
    NxReal maxImpulse = NX_MAX_REAL;                    // 5c
    NxReal frictions[4] = {};                           // 60: static, dynamic
    NxReal restitution = 0.0f;                          // 70
    u32 anisotropic = 0;                                // 74
    u32 reportsForces = 0;                              // 78
};

enum PxdContactPointParameter
{
    PXD_POINT_POSE_0 = 0,
    PXD_POINT_POSE_1 = 1,
    PXD_POINT_ERROR = 2,
    PXD_POINT_TARGET = 3,
    PXD_POINT_FORCE = 4,
    PXD_POINT_MIN_IMPULSE = 5,
    PXD_POINT_MAX_IMPULSE = 6,
    PXD_POINT_FRICTION = 7,                             // and the next three
    PXD_POINT_RESTITUTION = 11,
    PXD_POINT_ANISOTROPIC = 12,
    PXD_POINT_REPORTS_FORCES = 13,
    PXD_POINT_FEATURE_0 = 14,
    PXD_POINT_FEATURE_1 = 15,
};

PxdHandle PxdContactPointCreate(PxdHandle context, const PxdContactPointDesc& desc);    // 829ac228
void PxdContactPointRelease(PxdHandle point);                                           // 829ac298
void PxdContactPointSetFloat(PxdHandle point, int parameter, NxReal value);             // 829ac2e8
NxReal PxdContactPointGetFloat(PxdHandle point, int parameter);                         // 829ac3e0
void PxdContactPointSetVec3(PxdHandle point, int parameter, const NxVec3& value);       // 829ac500
NxVec3 PxdContactPointGetVec3(PxdHandle point, int parameter);                          // 829ac588
void PxdContactPointSetInt(PxdHandle point, int parameter, u32 value);                  // 829ac668
u32 PxdContactPointGetInt(PxdHandle point, int parameter);                              // 829ac6d8
void PxdContactPointSetPose(PxdHandle point, int parameter, const PxdContactPointPose& pose);   // 829ac7d0
PxdContactPointPose PxdContactPointGetPose(PxdHandle point, int parameter);             // 829ac858
