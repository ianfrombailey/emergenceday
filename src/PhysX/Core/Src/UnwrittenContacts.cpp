// the low level contacts and the continuous collision, not written yet.
#include "CollisionDispatch.h"
#include "ContactCore.h"
#include "PxdContact.h"
#include "Scene.h"
#include "LowLevelShape.h"

PxdHandle PxdContactCreate(PxdHandle, const PxdContactDesc&) { NOT_DECOMPILED(0x829efa20); return 0; }
void PxdContactRelease(PxdHandle) { NOT_DECOMPILED(0x829efaf8); }
void PxdContactWakeUp(PxdHandle) { NOT_DECOMPILED(0x829efb98); }
void CollideContinuously(ShapeSim*, ShapeSim*, Scene&) { NOT_DECOMPILED(0x82996650); }
void CreateClothInteraction(PxActor*, PxActor*) { NOT_DECOMPILED(0x829dc160); }
ShapeSim* GetAttachedShape(const PxActor*) { NOT_DECOMPILED(0x829b9e08); return nullptr; }
void Scene::AddShape(ShapeSim*, bool) { NOT_DECOMPILED(0x8298cb80); }
void Scene::RemoveShape(ShapeSim*) { NOT_DECOMPILED(0x8298d700); }
void Scene::RemoveCompoundChild(ShapeSim*) { NOT_DECOMPILED(0x8298cc68); }
void Scene::OnShapeDeleted(ShapeSim*) { NOT_DECOMPILED(0x8298f430); }
void LowLevelShape::Release() { NOT_DECOMPILED(0x82a40f18); }
void ClothManager::OnShapeDeleted(ShapeSim*) { NOT_DECOMPILED(0x829b55d8); }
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
void AddWheelContact(ShapeSim&, Body* const[2], const NxVec3&, const NxVec3&, ShapeSim&, u16) { NOT_DECOMPILED(0x829df158); }
