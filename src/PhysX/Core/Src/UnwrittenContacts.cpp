// the low level contacts and the continuous collision, not written yet.
#include "CollisionDispatch.h"
#include "ContactCore.h"
#include "Scene.h"
#include "LowLevelShape.h"

void CollideContinuously(ShapeSim*, ShapeSim*, Scene&) { NOT_DECOMPILED(0x82996650); }
void CreateClothInteraction(PxActor*, PxActor*) { NOT_DECOMPILED(0x829dc160); }
ShapeSim* GetAttachedShape(const PxActor*) { NOT_DECOMPILED(0x829b9e08); return nullptr; }
void LowLevelShape::Release() { NOT_DECOMPILED(0x82a40f18); }
void ClothManager::OnShapeDeleted(ShapeSim*) { NOT_DECOMPILED(0x829b55d8); }
void AddWheelContact(ShapeSim&, Body* const[2], const NxVec3&, const NxVec3&, ShapeSim&, u16) { NOT_DECOMPILED(0x829df158); }
