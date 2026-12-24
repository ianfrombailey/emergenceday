// the api actor: checks, the scene lock and the debugger around an Actor.
#pragma once

#include "Actor.h"
#include "NpSceneLock.h"

class NpActorImpl : public NxActor
{
public:
    explicit NpActorImpl(SceneCore* scene);
    ~NpActorImpl() override;
    NpActorImpl(const NpActorImpl&) = delete;
    NpActorImpl& operator=(const NpActorImpl&) = delete;

    // the values of a desc go to the debugger as well.
    bool LoadFromDesc(const NxActorDesc& desc);
    void saveToDesc(NxActorDesc& desc) override;
    bool saveBodyToDesc(NxBodyDesc& desc) const override;
    NxShape* createShape(const NxShapeDesc& desc) override;
    void releaseShape(NxShape& shape) override;
    NxShape* const* getShapes() const override;
    void updateMassFromShapes(NxReal density, NxReal totalMass) override;
    void setMassSpaceInertiaTensor(const NxVec3& inertia) override;

    NxMat34 getGlobalPose() const override { return Core.GetGlobalPose(); }     // 8297a8d0
    NxScene* getScene() const override { return Core.Scene->GetNpScene()->Api; }    // 8297a8b8
    BodyCore* GetBody() const override { return Core.SimulatedBody; }
    const NxMat34& GetStaticPose() const override { return Core.StaticPose; }
    void WakeUp() override { Core.WakeUp(); }

    NxReal getMass() const override;
    void setMass(NxReal mass) override;
    void setLinearDamping(NxReal damping) override;
    NxReal getLinearDamping() const override;
    void setLinearVelocity(const NxVec3& velocity) override;
    void setAngularVelocity(const NxVec3& velocity) override;
    void setAngularDamping(NxReal damping) override;
    NxReal getAngularDamping() const override;
    NxVec3 getMassSpaceInertiaTensor() const override;
    void setMaxAngularVelocity(NxReal velocity) override;
    NxReal getMaxAngularVelocity() const override;
    void setCCDMotionThreshold(NxReal threshold) override;
    NxReal getCCDMotionThreshold() const override;
    void setSolverIterationCount(u32 count) override;
    u32 getSolverIterationCount() const override;
    void addForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode) override;
    void addForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode) override;
    void addLocalForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode) override;
    void addLocalForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode) override;
    void addForce(const NxVec3& force, NxForceMode mode) override;
    void addTorque(const NxVec3& torque, NxForceMode mode) override;
    void addLocalForce(const NxVec3& force, NxForceMode mode) override;
    void addLocalTorque(const NxVec3& torque, NxForceMode mode) override;
    NxReal computeKineticEnergy() const override;
    bool isSleeping() const override;
    bool isGroupSleeping() const override { return isSleeping(); }
    NxReal getSleepLinearVelocity() const override;
    NxReal getSleepAngularVelocity() const override;
    void raiseActorFlag(u32 flag) override;
    void clearActorFlag(u32 flag) override;
    bool readActorFlag(u32 flag) const override;
    void raiseBodyFlag(u32 flag) override;
    void clearBodyFlag(u32 flag) override;
    bool readBodyFlag(u32 flag) const override;
    void setName(const char* name) override;
    void wakeUp(NxReal wakeCounter) override;
    void putToSleep() override;
    void moveGlobalPosition(const NxVec3& position) override;
    void moveGlobalOrientationQuat(const NxQuat& orientation) override;
    void setGroup(u16 group) override;
    u16 getGroup() const override { return Core.Group; }   // 8297a8b0
    u32 getNbShapes() const override { return Core.GetShapeCount(); }            // 82978200
    const char* getName() const override { return NpGetObjectName(&Core); }     // 82978210
    bool isDynamic() const override;
    NxVec3 getGlobalPosition() const override;
    NxVec3 getCMassLocalPosition() const override;
    NxVec3 getLinearVelocity() const override;

    void setLinearMomentum(const NxVec3& momentum) override;
    void setAngularMomentum(const NxVec3& momentum) override;
    NxVec3 getAngularVelocity() const override;
    NxVec3 getLinearMomentum() const override;
    NxVec3 getAngularMomentum() const override;
    // velocity of a point of the body, given in world space and relative to the centre of mass frame.
    NxVec3 getPointVelocity(const NxVec3& point) const override;
    NxVec3 getLocalPointVelocity(const NxVec3& point) const override;
    // a negative velocity takes the sdk's default.
    void setSleepLinearVelocity(NxReal velocity) override;
    void setSleepAngularVelocity(NxReal velocity) override;

    void setGlobalPose(const NxMat34& pose) override;
    void setGlobalPosition(const NxVec3& position) override;
    void setGlobalOrientation(const NxMat33& orientation) override;
    void setGlobalOrientationQuat(const NxQuat& orientation) override;
    void moveGlobalPose(const NxMat34& pose) override;
    void moveGlobalOrientation(const NxMat33& orientation) override;
    NxMat33 getGlobalOrientation() const override;
    NxQuat getGlobalOrientationQuat() const override;

    // these move the actor, the centre of mass stays where it is in the body.
    void setCMassGlobalPose(const NxMat34& pose) override;
    void setCMassGlobalPosition(const NxVec3& position) override;
    void setCMassGlobalOrientation(const NxMat33& orientation) override;
    // these move the centre of mass inside the body.
    void setCMassOffsetLocalPose(const NxMat34& pose) override;
    void setCMassOffsetLocalPosition(const NxVec3& position) override;
    void setCMassOffsetLocalOrientation(const NxMat33& orientation) override;
    void setCMassOffsetGlobalPose(const NxMat34& pose) override;
    void setCMassOffsetGlobalPosition(const NxVec3& position) override;
    void setCMassOffsetGlobalOrientation(const NxMat33& orientation) override;
    NxMat34 getCMassLocalPose() const override;
    NxMat33 getCMassLocalOrientation() const override;
    NxMat34 getCMassGlobalPose() const override;
    NxVec3 getCMassGlobalPosition() const override;
    NxMat33 getCMassGlobalOrientation() const override;
    NxMat33 getGlobalInertiaTensor() const override;
    NxMat33 getGlobalInertiaTensorInverse() const override;

    NpSceneLock* Lock = nullptr;    // 0c
    Actor Core;                     // 14

private:
    template<class Body>
    void Locked(const char* function, int line, const Body& body);
    template<class... Args>
    void Report(int line, const char* format, Args... args) const;
    bool HasBody(int line, const char* function) const;
    bool HasMassFrame(int line, const char* function) const;
    void WriteFrame();
    void WriteMassFrame();
    void WriteMass();
    bool CanBeMoved(int line, const char* function) const;
    bool IsKinematic(int line, const char* function) const;
    template<class T>
    void Write(const char* name, const T& value, u32 mask = NX_DBG_EVENTMASK_OBJECT_DETAILS)
    {
        GNxRemoteDebugger->writeParameter(value, static_cast<NxActor*>(this), false, name, mask);
    }
};
