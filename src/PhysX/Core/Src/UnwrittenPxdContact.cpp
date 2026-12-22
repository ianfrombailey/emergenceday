// the contacts and contact points of the low level, not written yet.
#include "PxdContact.h"

PxdHandle PxdContactCreate(PxdHandle, const PxdContactDesc&) { NOT_DECOMPILED(0x829efa20); return 0; }
void PxdContactRelease(PxdHandle) { NOT_DECOMPILED(0x829efaf8); }
void PxdContactWakeUp(PxdHandle) { NOT_DECOMPILED(0x829efb98); }
void PxdContactPutToSleep(PxdHandle) { NOT_DECOMPILED(0x829efca8); }
u32 PxdContactGetPointCount(PxdHandle) { NOT_DECOMPILED(0x829efb48); return 0; }
void PxdContactGetPoints(PxdHandle, PxdHandle*) { NOT_DECOMPILED(0x829efcf8); }
PxdHandle PxdContactPointCreate(PxdHandle, const PxdContactPointDesc&) { NOT_DECOMPILED(0x829ac228); return 0; }
void PxdContactPointRelease(PxdHandle) { NOT_DECOMPILED(0x829ac298); }
void PxdContactPointSetFloat(PxdHandle, int, NxReal) { NOT_DECOMPILED(0x829ac2e8); }
NxReal PxdContactPointGetFloat(PxdHandle, int) { NOT_DECOMPILED(0x829ac3e0); return 0.0f; }
void PxdContactPointSetVec3(PxdHandle, int, const NxVec3&) { NOT_DECOMPILED(0x829ac500); }
NxVec3 PxdContactPointGetVec3(PxdHandle, int) { NOT_DECOMPILED(0x829ac588); return {}; }
void PxdContactPointSetInt(PxdHandle, int, u32) { NOT_DECOMPILED(0x829ac668); }
u32 PxdContactPointGetInt(PxdHandle, int) { NOT_DECOMPILED(0x829ac6d8); return 0; }
void PxdContactPointSetPose(PxdHandle, int, const PxdContactPointPose&) { NOT_DECOMPILED(0x829ac7d0); }
PxdContactPointPose PxdContactPointGetPose(PxdHandle, int) { NOT_DECOMPILED(0x829ac858); return {}; }
