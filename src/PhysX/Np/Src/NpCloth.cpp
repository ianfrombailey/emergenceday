#include "NpCloth.h"

#include "NpAllScenes.h"
#include "NpCallbackGuard.h"
#include "NxScene.h"
#include "ShapeSim.h"

#include <cmath>

#define CLOTH_FILE NX_SOURCE_FILE("Physics\\src\\cloth\\NpCloth.cpp")

namespace
{
const ShapeSim* GetShapeSim(const NxShape* shape)
{
    Shape* const simulated = shape->GetSimulationShape();
    return simulated ? simulated->GetSim() : nullptr;
}
}

template<class Body>
void NpCloth::Locked(const char* function, int line, const Body& body) const
{
    const NpWriteScope scope(Lock);
    if (scope)
        body();
    else
        NxReportError(NXE_INVALID_OPERATION, CLOTH_FILE, line, nullptr, NX_WRITE_LOCK_MESSAGE, function);
}

// 8296e890: the name belongs to the core cloth, so this removes nothing, as on the console.
NpCloth::~NpCloth() { NpSetObjectName(this, nullptr); }

// 829708b8
bool NpCloth::saveToDesc(NxClothDesc& desc) const
{
    return NpWithAllScenes(CLOTH_FILE, 0x1f, "NpCloth::saveToDesc", false, [&] {
        desc.userData = userData;
        desc.name = NpGetObjectName(Core);
        return Core->SaveToDesc(desc);
    });
}

// 8296e980
void NpCloth::setBendingStiffness(NxReal stiffness)
{
    Locked("NpCloth::setBendingStiffness", 0x32, [&] { Core->SetBendingStiffness(stiffness); });
}

// 8296ea80
void NpCloth::setStretchingStiffness(NxReal stiffness)
{
    Locked("NpCloth::setStretchingStiffness", 0x40, [&] { Core->SetStretchingStiffness(stiffness); });
}

// 8296ec98
void NpCloth::setDampingCoefficient(NxReal dampingCoefficient)
{
    Locked("NpCloth::setDampingCoefficient", 0x64, [&] { Core->SetDampingCoefficient(dampingCoefficient); });
}

// 8296f378
void NpCloth::setFriction(NxReal friction)
{
    Locked("NpCloth::setFriction", 0xc7, [&] { Core->SetFriction(friction); });
}

// 8296f078
void NpCloth::setPressure(NxReal pressure)
{
    Locked("NpCloth::setPressure", 0x9d, [&] { Core->SetPressure(pressure); });
}

// 8296f178
void NpCloth::setTearFactor(NxReal factor)
{
    Locked("NpCloth::setTearFactor", 0xab, [&] { Core->SetTearFactor(factor); });
}

// 8296f278
void NpCloth::setAttachmentTearFactor(NxReal factor)
{
    Locked("NpCloth::setAttachmentTearFactor", 0xb9, [&] { Core->SetAttachmentTearFactor(factor); });
}

// 8296eb80
void NpCloth::setThickness(NxReal thickness)
{
    Locked("NpCloth::setThickness", 0x4e, [&] { Core->SetThickness(thickness); });
}

// 8296ed98
void NpCloth::setSolverIterations(u32 iterations)
{
    Locked("NpCloth::setSolverIterations", 0x73, [&] { Core->SetSolverIterations(iterations); });
}

// 8296fd90
void NpCloth::attachToShape(const NxShape* shape, u32 attachmentFlags)
{
    Locked("NpCloth::attachToShape", 0x174, [&] { Core->AttachToShape(GetShapeSim(shape), attachmentFlags); });
}

// 8296fe60
void NpCloth::attachToCollidingShapes(u32 attachmentFlags)
{
    Locked("NpCloth::attachToCollidingShapes", 0x17b, [&] { Core->AttachToCollidingShapes(attachmentFlags); });
}

// 8296ff28
void NpCloth::detachFromShape(const NxShape* shape)
{
    Locked("NpCloth::detachFromShape", 0x181, [&] { Core->DetachFromShape(GetShapeSim(shape)); });
}

// 8296fff0
void NpCloth::attachVertexToShape(u32 vertexId, const NxShape* shape, const NxVec3& localPos, u32 attachmentFlags)
{
    Locked("NpCloth::attachVertexToShape", 0x188, [&] { Core->AttachVertexToShape(vertexId, GetShapeSim(shape), localPos, attachmentFlags); });
}

// 829700d0
void NpCloth::attachVertexToGlobalPosition(u32 vertexId, const NxVec3& pos)
{
    Locked("NpCloth::attachVertexToGlobalPosition", 0x18f, [&] { Core->AttachVertexToGlobalPosition(vertexId, pos); });
}

// 829701a0
void NpCloth::freeVertex(u32 vertexId)
{
    Locked("NpCloth::freeVertex", 0x196, [&] { Core->FreeVertex(vertexId); });
}

// 829704f8
void NpCloth::setGroup(u16 collisionGroup)
{
    Locked("NpCloth::setGroup", 0x1ba, [&] { Core->SetGroup(collisionGroup); });
}

// 829705d8
void NpCloth::setGroupsMask(const NxGroupsMask& groupsMask)
{
    Locked("NpCloth::setGroupsMask", 0x1c6, [&] { Core->SetGroupsMask(groupsMask); });
}

// 8296f5c8
void NpCloth::setPositions(void* buffer, u32 byteStride)
{
    Locked("NpCloth::setPositions", 0xf4, [&] { Core->SetPositions(buffer, byteStride); });
}

// 8296f6b0
void NpCloth::setVelocities(void* buffer, u32 byteStride)
{
    Locked("NpCloth::setVelocities", 0x103, [&] { Core->SetVelocities(buffer, byteStride); });
}

// 8296f7c8
void NpCloth::saveStateToStream(NxStream& stream) const
{
    Locked("NpCloth::saveStateToStream", 0x120, [&] { Core->SaveState(stream); });
}

// 8296ee78
void NpCloth::setCollisionResponseCoefficient(NxReal coefficient)
{
    Locked("NpCloth::setCollisionResponseCoefficient", 0x81, [&] { Core->SetCollisionResponseCoefficient(coefficient); });
}

// 8296ef78
void NpCloth::setAttachmentResponseCoefficient(NxReal coefficient)
{
    Locked("NpCloth::setAttachmentResponseCoefficient", 0x8f, [&] { Core->SetAttachmentResponseCoefficient(coefficient); });
}

// 8296f478
void NpCloth::setExternalAcceleration(NxVec3 acceleration)
{
    Locked("NpCloth::setExternalAcceleration", 0xd5, [&] { Core->SetExternalAcceleration(acceleration); });
}

// 8296f9e8
void NpCloth::wakeUp(NxReal wakeCounterValue)
{
    Locked("NpCloth::wakeUp", 0x142, [&] { Core->WakeUp(wakeCounterValue); });
}

// 8296fad0
void NpCloth::putToSleep()
{
    Locked("NpCloth::putToSleep", 0x148, [&] { Core->PutToSleep(); });
}

// 8296fba8
void NpCloth::setFlags(u32 flags)
{
    Locked("NpCloth::setFlags", 0x150, [&] { Core->SetFlags(flags); });
}

// 829707c8
void NpCloth::addForceAtVertex(const NxVec3& force, u32 vertexId, NxForceMode mode)
{
    Locked("NpCloth::addForceAtVertex", 0x1db, [&] { Core->AddForceAtVertex(force, vertexId, mode); });
}

// 829706e0
void NpCloth::addForceAtPos(const NxVec3& position, const NxVec3& force, NxReal radius, NxForceMode mode)
{
    Locked("NpCloth::addForceAtPos", 0x1d3, [&] { Core->AddForceAtPos(position, force, radius, mode); });
}

// 8296f8d8
void NpCloth::setSleepLinearVelocity(NxReal threshold)
{
    Locked("NpCloth::setSleepLinearVelocity", 0x13a, [&] {
        if (threshold < 0.0f)
            threshold = std::sqrt(OwnerScene->getPhysicsSDK().getParameter(NX_DEFAULT_SLEEP_LIN_VEL_SQUARED));
        Core->SetSleepLinearVelocity(threshold);
    });
}

// 82970268
bool NpCloth::tearVertex(u32 vertexId, const NxVec3& normal)
{
    bool torn = false;
    Locked("NpCloth::tearVertex", 0x19c, [&] { torn = Core->TearVertex(vertexId, normal); });
    return torn;
}

// 829703b0
void NpCloth::setMeshData(const NxMeshData& meshData)
{
    Locked("NpCloth::setMeshData", 0x1b1, [&] {
        const NpCallbackGuard guard(CLOTH_FILE, 0x1b2);
        if (guard.Entered)
            Core->SetMeshData(meshData);
    });
}

// 8296fcd0
void NpCloth::setName(const char* name)
{
    Locked("NpCloth::setName", 0x16c, [&] { NpSetObjectName(Core, name); });
}

NxScene& NpCloth::getScene() const { return *OwnerScene; }                  // 8296fc80
const char* NpCloth::getName() const { return NpGetObjectName(Core); }      // 8296fcc0
