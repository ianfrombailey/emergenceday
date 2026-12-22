// functions of the low level and the scene that the core calls and that are not written yet.
#include "PxdConstraint.h"

NxReal GNxSdkParameters[128];

PxdHandle PxdConstraintCreate(PxdHandle, const PxdConstraintDesc&) { NOT_DECOMPILED(0x829abe00); }
void PxdConstraintRelease(PxdHandle) { NOT_DECOMPILED(0x829abe70); }
PxdHandle PxdJointAxesCreate(PxdHandle, const PxdJointDesc&) { NOT_DECOMPILED(0x829ac9e8); }
void PxdJointAxesRelease(PxdHandle) { NOT_DECOMPILED(0x829aca58); }
int PxdConstraintGetForceKind(PxdHandle) { NOT_DECOMPILED(0x829abec0); }
void PxdConstraintSetFloat(PxdHandle, int, NxReal) { NOT_DECOMPILED(0x829abf10); }
NxReal PxdConstraintGetFloat(PxdHandle, int) { NOT_DECOMPILED(0x829abff8); }
void PxdConstraintSetVec3(PxdHandle, int, const NxVec3&) { NOT_DECOMPILED(0x829ac118); }
int PxdConstraintGetInt(PxdHandle, int) { NOT_DECOMPILED(0x829acb48); }
void PxdConstraintGetForceTorque(PxdHandle, int, PxdForceTorque&) { NOT_DECOMPILED(0x829accb0); }
void PxdJointAxesSetFloat(PxdHandle, int, NxReal) { NOT_DECOMPILED(0x829acaa8); }
void PxdJointAxesSetVelocity(PxdHandle, int, const PxdJointDriveVelocity&) { NOT_DECOMPILED(0x829acc58); }
void PxdJointAxesSetPose(PxdHandle, int, const PxdJointDrivePose&) { NOT_DECOMPILED(0x829acd20); }
