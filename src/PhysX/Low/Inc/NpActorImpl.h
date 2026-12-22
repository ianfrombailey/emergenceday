// the api actor: checks, the scene lock and the debugger around an Actor.
#pragma once

#include "Actor.h"

class NpActorImpl : public NxActor
{
public:
    explicit NpActorImpl(SceneCore* scene);
    virtual ~NpActorImpl();
    NpActorImpl(const NpActorImpl&) = delete;
    NpActorImpl& operator=(const NpActorImpl&) = delete;

    // the values of a desc go to the debugger as well.
    bool LoadFromDesc(const NxActorDesc& desc);
    void saveToDesc(NxActorDesc& desc);
    bool saveBodyToDesc(NxBodyDesc& desc) const;
    NxShape* createShape(const NxShapeDesc& desc);
    void releaseShape(NxShape& shape);
    NxShape* const* getShapes() const;
    void updateMassFromShapes(NxReal density, NxReal totalMass);
    void setMassSpaceInertiaTensor(const NxVec3& inertia);

    NxMat34 getGlobalPose() const override { return Core.GetGlobalPose(); }     // 8297a8d0
    NxScene* getScene() const override { return Core.Scene->GetNpScene(); }     // 8297a8b8
    BodyCore* GetBody() const override { return Core.SimulatedBody; }
    const NxMat34& GetStaticPose() const override { return Core.StaticPose; }
    void WakeUp() override { Core.WakeUp(); }

    NxReal getMass() const;
    void setMass(NxReal mass);
    void setLinearDamping(NxReal damping);
    NxReal getLinearDamping() const;
    void setLinearVelocity(const NxVec3& velocity);
    void setAngularVelocity(const NxVec3& velocity);
    void setAngularDamping(NxReal damping);
    NxReal getAngularDamping() const;
    NxVec3 getMassSpaceInertiaTensor() const;
    void setMaxAngularVelocity(NxReal velocity);
    NxReal getMaxAngularVelocity() const;
    void setCCDMotionThreshold(NxReal threshold);
    NxReal getCCDMotionThreshold() const;
    void setSolverIterationCount(u32 count);
    u32 getSolverIterationCount() const;
    void addForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode);
    void addForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode);
    void addLocalForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode);
    void addLocalForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode);
    void addForce(const NxVec3& force, NxForceMode mode);
    void addTorque(const NxVec3& torque, NxForceMode mode);
    void addLocalForce(const NxVec3& force, NxForceMode mode);
    void addLocalTorque(const NxVec3& torque, NxForceMode mode);
    NxReal computeKineticEnergy() const;
    bool isSleeping() const;
    NxReal getSleepLinearVelocity() const;
    NxReal getSleepAngularVelocity() const;
    void raiseActorFlag(u32 flag);
    void clearActorFlag(u32 flag);
    bool readActorFlag(u32 flag) const;
    void raiseBodyFlag(u32 flag);
    void clearBodyFlag(u32 flag);
    bool readBodyFlag(u32 flag) const;
    void setName(const char* name);
    void wakeUp(NxReal wakeCounter);
    void putToSleep();
    void moveGlobalPosition(const NxVec3& position);
    void moveGlobalOrientationQuat(const NxQuat& orientation);
    void setGroup(u16 group);
    bool isDynamic() const;
    NxVec3 getGlobalPosition() const override;
    NxVec3 getCMassLocalPosition() const;
    NxVec3 getLinearVelocity() const;

    void setLinearMomentum(const NxVec3& momentum);
    void setAngularMomentum(const NxVec3& momentum);
    NxVec3 getAngularVelocity() const;
    NxVec3 getLinearMomentum() const;
    NxVec3 getAngularMomentum() const;
    // velocity of a point of the body, given in world space and relative to the centre of mass frame.
    NxVec3 getPointVelocity(const NxVec3& point) const;
    NxVec3 getLocalPointVelocity(const NxVec3& point) const;
    // a negative velocity takes the sdk's default.
    void setSleepLinearVelocity(NxReal velocity);
    void setSleepAngularVelocity(NxReal velocity);

    void setGlobalPose(const NxMat34& pose);
    void setGlobalPosition(const NxVec3& position);
    void setGlobalOrientation(const NxMat33& orientation);
    void setGlobalOrientationQuat(const NxQuat& orientation);
    void moveGlobalPose(const NxMat34& pose);
    void moveGlobalOrientation(const NxMat33& orientation);
    NxMat33 getGlobalOrientation() const;
    NxQuat getGlobalOrientationQuat() const;

    // these move the actor, the centre of mass stays where it is in the body.
    void setCMassGlobalPose(const NxMat34& pose);
    void setCMassGlobalPosition(const NxVec3& position);
    void setCMassGlobalOrientation(const NxMat33& orientation);
    // these move the centre of mass inside the body.
    void setCMassOffsetLocalPose(const NxMat34& pose);
    void setCMassOffsetLocalPosition(const NxVec3& position);
    void setCMassOffsetLocalOrientation(const NxMat33& orientation);
    void setCMassOffsetGlobalPose(const NxMat34& pose);
    void setCMassOffsetGlobalPosition(const NxVec3& position);
    void setCMassOffsetGlobalOrientation(const NxMat33& orientation);
    NxMat34 getCMassLocalPose() const;
    NxMat33 getCMassLocalOrientation() const;
    NxMat34 getCMassGlobalPose() const;
    NxVec3 getCMassGlobalPosition() const;
    NxMat33 getCMassGlobalOrientation() const;
    NxMat33 getGlobalInertiaTensor() const;
    NxMat33 getGlobalInertiaTensorInverse() const;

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
