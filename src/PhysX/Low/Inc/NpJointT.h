// the api functions every joint class repeats: take the lock, forward to NpJoint or to the simulation joint.
// the addresses are those of one copy per class, functions with a single address are shared by all.
#pragma once

#include "NpJoint.h"

#include <string>

// Info gives Name ("NpDistanceJoint"), NxName ("NxDistanceJoint"), File, Line (of the shared functions), DescName (the
// prefix of the loadFromDesc errors) and LoadLine.
template<class Interface, class Desc, class Info>
class NpJointT : public Interface, public NpJoint
{
public:
    // 829803c0 829820f8 829833d0 82984468 82985230 82986018 829870f0 829885f0 82989c58 8298bc40
    NpJointT(void* inUserData, NxScene* scene) : NpJoint(scene)
    {
        GNxRemoteDebugger->createObject(static_cast<NpJoint*>(this), NX_DBG_OBJECTTYPE_JOINT, Info::NxName,
                                        NX_DBG_EVENTMASK_JOINTS);
        this->userData = inUserData;
    }

    // 8297f6a8 829816d0 82982ca0 82983ec8 82984ab8 82985880 82986668 82988018 82988c40 8298b5d8, deleting
    // 829804d0 82982208 829834e0 82984578 82985340 82986128 82987200 82988700 82989d68 8298bd50
    ~NpJointT() override
    {
        if (Core)
            Core->Release();
    }

    // 82982d80
    void getActors(NxActor** actor1, NxActor** actor2) override
    {
        *actor1 = Actor[0];
        *actor2 = Actor[1];
    }

    // 8297f790 829817b8 82982da0 82983fb0 82984ba0 82985968 82986750 82988100 82988d28 8298b6c0
    void setGlobalAnchor(const NxVec3& anchor) override
    {
        const NpWriteScope scope(Lock);
        if (scope)
            SetGlobalAnchor(anchor);
        else
            ReportLocked("setGlobalAnchor");
    }

    // 8297f850 82981878 82982e60 82984070 82984c60 82985a28 82986810 829881c0 82988de8 8298b780
    void setGlobalAxis(const NxVec3& axis) override
    {
        const NpWriteScope scope(Lock);
        if (scope)
            SetGlobalAxis(axis);
        else
            ReportLocked("setGlobalAxis");
    }

    // 829832d8
    NxVec3 getGlobalAnchor() const override { return GetGlobalAnchor(); }
    // 829891d0
    NxVec3 getGlobalAxis() const override { return GetGlobalAxis(); }
    // 82982f48
    NxJointState getState() override { return Core->GetState(); }
    // 82981930
    void setBreakable(NxReal maxForce, NxReal maxTorque) override { SetBreakable(maxForce, maxTorque); }
    // 82982f30
    void getBreakable(NxReal& maxForce, NxReal& maxTorque) override { Core->GetBreakable(maxForce, maxTorque); }

    // 82980540 82982278 82983550 829845e8 829853b0 82986198 82987270 82988770 82989dd8 8298bdc0
    void setLimitPoint(const NxVec3& point, bool pointIsOnActor2) override
    {
        const NpWriteScope scope(Lock);
        if (scope)
            SetLimitPoint(point, pointIsOnActor2);
        else
            ReportLocked("setLimitPoint");
    }

    // 8297f908
    bool getLimitPoint(NxVec3& worldLimitPoint) override { return Core->GetLimitPoint(worldLimitPoint); }
    // 82988278
    bool addLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane) override
    {
        return AddLimitPlane(normal, pointInPlane);
    }

    // 8297fb38 82981b80 82983190 82984310 82984f00 82985cc8 82986ab0 82988498 82989088 8298ba20
    void purgeLimitPlanes() override
    {
        const NpWriteScope scope(Lock);
        if (scope)
            PurgeLimitPlanes();
        else
            ReportLocked("purgeLimitPlanes");
    }

    // 8297f958 82981940 82982f68 82984130 82984d20 82985ae8 829868d0 829882b8 82988ea8 8298b840
    void resetLimitPlaneIterator() override
    {
        const NpWriteScope scope(Lock);
        if (scope)
            Core->ResetLimitPlaneIterator();
        else
            ReportLocked("resetLimitPlaneIterator");
    }

    // 82983038
    bool hasMoreLimitPlanes() override { return Core->HasMoreLimitPlanes(); }
    // 82981a10
    bool getNextLimitPlane(NxVec3& planeNormal, NxReal& planeD) override
    {
        return Core->GetNextLimitPlane(planeNormal, planeD);
    }
    // 82982f18
    NxJointType getType() const override { return Core->GetType(); }

    // 8297fa30 82981a78 82983088 82984208 82984df8 82985bc0 829869a8 82988390 82988f80 8298b918
    void setName(const char* name) override
    {
        const NpWriteScope scope(Lock);
        if (scope)
            SetName(name);
        else
            ReportLocked("setName");
    }

    // 82981a58
    const char* getName() const override { return NpGetObjectName(static_cast<const NpJoint*>(this)); }
    // 82985e10
    NxScene* getScene() const override { return GetScene(); }
    // 82985e18
    void saveToDesc(Desc& desc) override { SaveBase(desc, this->userData); }

    // 82985048
    virtual void SetCore(Joint* core)
    {
        Core = core;
        this->appData = core;
    }

protected:
    static void ReportLocked(const char* function, int line = Info::Line)
    {
        NxReportError(NXE_INVALID_OPERATION, Info::File, line, 0, NX_WRITE_LOCK_MESSAGE,
                      (std::string(Info::Name) + "::" + function).c_str());
    }

    bool CheckBroken(const char* message, int line) const
    {
        if (Core->GetState() != NX_JS_BROKEN)
            return true;
        NxReportError(NXE_INVALID_PARAMETER, Info::File, line, 0, message);
        return false;
    }

    // the checks every loadFromDesc starts with. loads when they pass.
    template<class Load>
    void LoadChecked(const Desc& desc, Load load)
    {
        const NpWriteScope scope(Lock);
        if (!scope)
        {
            ReportLocked("loadFromDesc", Info::LoadLine);
            return;
        }
        const std::string prefix = std::string(Info::DescName) + "::loadFromDesc: ";
        if (!CheckBroken((prefix + "Joint is broken. Broken joints can't be manipulated!").c_str(), Info::BrokenLine))
            return;
        if (!desc.isValid())
        {
            NxReportError(NXE_INVALID_PARAMETER, Info::File, Info::BrokenLine + 1, 0,
                          (prefix + "desc.isValid() fails!").c_str());
            return;
        }
        this->userData = desc.userData;
        load();
    }

    // sets a value of the simulation joint and wakes the actors.
    template<class Set>
    void SetAndWake(const char* function, int line, Set set)
    {
        const NpWriteScope scope(Lock);
        if (!scope)
        {
            ReportLocked(function, line);
            return;
        }
        set();
        WakeActors();
    }

    void SetProjectionModeLocked(NxJointProjectionMode mode, int line)
    {
        const NpWriteScope scope(Lock);
        if (scope)
            Core->SetProjectionMode(mode);
        else
            ReportLocked("setProjectionMode", line);
    }

    void WriteMotor(const NxMotorDesc& motor, bool create = false)
    {
        NpWriteJoint(this, "Motor freespin", motor.freeSpin == 1, create);
        NpWriteJoint(this, "Motor max force", motor.maxForce, create);
        NpWriteJoint(this, "Motor target velocity", motor.velTarget, create);
    }

    void WriteSpring(const NxSpringDesc& spring, bool create = false)
    {
        NpWriteJoint(this, "Spring value", spring.spring, create);
        NpWriteJoint(this, "Spring damper", spring.damper, create);
        NpWriteJoint(this, "Spring target", spring.targetValue, create);
    }

    // mirrors one bit of the joint's flags.
    void WriteFlag(const char* name, u32 flag, bool create = false)
    {
        NpWriteJoint(this, name, (Core->GetFlags() & flag) != 0, create);
    }
};

#define NP_JOINT_INFO(type, line, descName, loadLine, brokenLine)                             \
    struct Np##type##Info                                                                     \
    {                                                                                         \
        static constexpr const char* Name = "Np" #type;                                       \
        static constexpr const char* NxName = "Nx" #type;                                     \
        static constexpr const char* File = NX_SOURCE_FILE("Physics\\src\\Np" #type ".cpp");  \
        static constexpr const char* DescName = descName;                                     \
        static constexpr int Line = line;                                                     \
        static constexpr int LoadLine = loadLine;                                             \
        static constexpr int BrokenLine = brokenLine;                                         \
    }
