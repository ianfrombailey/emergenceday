// the software low level behind the interfaces the core uses. on the console the objects of the low level have these
// interfaces themselves, here each one gets a small object that passes the calls on.
#include "PxdAtom.h"
#include "PxdObjects.h"
#include "PxdShape.h"
#include "PxsContext.h"

#include <memory>
#include <vector>

namespace
{
PxcVec3 ToLow(const NxVec3& v) { return {v.x, v.y, v.z}; }
NxVec3 ToCore(const PxcVec3& v) { return {v.x, v.y, v.z}; }

PxcTransform MakeTransform(const NxVec3& position, const NxQuat& q) { return {ToLow(position), {q.x, q.y, q.z, q.w}}; }

NxQuat ToCore(const PxcQuat& q)
{
    NxQuat result;
    result.x = q.x;
    result.y = q.y;
    result.z = q.z;
    result.w = q.w;
    return result;
}

PxcTransform ReadTransform(const NxReal* v) { return {{v[0], v[1], v[2]}, {v[3], v[4], v[5], v[6]}}; }
PxsSpatial ReadSpatial(const NxReal* v) { return {{v[0], v[1], v[2]}, {v[3], v[4], v[5]}}; }

class ShapeAdapter final : public PxdShape
{
public:
    void SetRadius(NxReal radius) override { Object->SetRadius(radius); }
    void SetHalfHeight(NxReal halfHeight) override { Object->SetHalfHeight(halfHeight); }
    void SetExtents(const NxVec3& extents) override { Object->SetHalfExtents(ToLow(extents)); }
    void SetSmoothSphere(bool smooth) override { Object->SetMeshFlag(smooth); }
    void SetInt6(u32 value) override { Object->SetRows(value); }
    void SetInt7(u32 value) override { Object->SetColumns(value); }
    void SetInt8(u32 value) override { Object->SetSampleStride(value); }
    void SetRowScale(NxReal value) override { Object->SetRowScale(value); }
    void SetColumnScale(NxReal value) override { Object->SetColumnScale(value); }
    void SetHeightScale(NxReal value) override { Object->SetHeightScale(value); }
    void SetFloat13(NxReal value) override { Object->SetThickness(value); }
    void SetHeightFieldFlags(u32 flags) override { Object->SetHeightFieldFlags(flags); }
    void SetHoleMaterial(u32 material) override { Object->SetHoleMaterial(material); }
    void SetFloat14(NxReal value) override { Object->SetConvexEdgeThreshold(value); }
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }

    PxsShape* Object = nullptr;
};

class InstanceAdapter final : public PxdShapeInstance
{
public:
    void SetPose(const PxdAtomPose& pose) override { Object->SetPose(MakeTransform(pose.position, pose.orientation)); }
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }

    PxsAtom* Object = nullptr;
};

class BodyAdapter final : public PxdAtom
{
public:
    const NxReal* GetPose() const override { return &Object->GetPose().p.x; }
    void SetPose(const NxReal* pose) override { Object->SetPose(ReadTransform(pose)); }
    const NxReal* GetVelocity() const override { return &Object->GetVelocity().Linear.x; }
    void SetVelocity(const NxReal* velocity) override { Object->SetVelocity(ReadSpatial(velocity)); }
    const NxReal* GetAcceleration() const override { return &Object->GetAcceleration().Linear.x; }
    void SetAcceleration(const NxReal* acceleration) override { Object->SetAcceleration(ReadSpatial(acceleration)); }
    void GetDamping(NxReal& linear, NxReal& angular) const override { Object->GetDamping(linear, angular); }
    void SetDamping(NxReal linear, NxReal angular) override { Object->SetDamping(linear, angular); }
    void GetMaxVelocity(NxReal& linear, NxReal& angular) const override { Object->GetMaxVelocity(linear, angular); }
    void SetMaxVelocity(NxReal linear, NxReal angular) override { Object->SetMaxVelocity(linear, angular); }

    void GetMass(NxReal* inverseInertia, NxReal& inverseMass) const override
    {
        PxcVec3 inertia;
        Object->GetMassProperties(inertia, inverseMass);
        inverseInertia[0] = inertia.x;
        inverseInertia[1] = inertia.y;
        inverseInertia[2] = inertia.z;
    }
    void SetMass(NxReal inverseMass, const NxReal* inverseInertia) override
    {
        Object->SetMassProperties({inverseInertia[0], inverseInertia[1], inverseInertia[2]}, inverseMass);
    }

    void SetSleeping(bool sleeping) override { Object->SetFrozen(sleeping); }
    void Enable() override { Object->Activate(); }
    void Disable() override { Object->Deactivate(); }
    void SetSolverIterations(u32 count) override { Object->SetSolverIterations(count); }
    void SetCCDMotion(bool enabled) override { Object->SetLimitRotation(enabled); }
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }

    PxsBody* Object = nullptr;
};

class EntityAdapter final : public PxdBroadPhaseEntity
{
public:
    void SetCenter(const NxVec3& center) override { Object->SetCenter(ToLow(center)); }
    void SetExtents(const NxVec3& extents) override { Object->SetExtents(ToLow(extents)); }
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }

    PxsVolume* Object = nullptr;
    void* Owner = nullptr;
};

class ContactAdapter final : public PxdContact
{
public:
    u32 GetPointCount() const override { return Object->GetContactCount(); }
    void GetPoints(PxdHandle* points) const override { Object->GetContacts(points); }
    // only the hardware has pages.
    u32 AddPage(PxdHandle) override { return 0; }
    u32 RemovePage(PxdHandle) override { return 0; }
    void WakeUp() override { Object->Activate(); }
    void PutToSleep() override { Object->Deactivate(); }
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }

    PxsContactManager* Object = nullptr;
    void* UserData = nullptr;
};

class RowAdapter final : public PxdConstraint
{
public:
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }
    int GetForceKind() const override { return Object->GetType(); }
    void SetAnchor0(const NxVec3& anchor) override { Object->SetPointA(ToLow(anchor)); }
    void SetAnchor1(const NxVec3& anchor) override { Object->SetPointB(ToLow(anchor)); }
    void SetAxis0(const NxVec3& axis) override { Object->SetAxisA(ToLow(axis)); }
    void SetAxis1(const NxVec3& axis) override { Object->SetAxisB(ToLow(axis)); }
    NxReal GetOffset() const override { return Object->GetError(); }
    void SetOffset(NxReal offset) override { Object->SetError(offset); }
    NxReal GetVelocity() const override { return Object->GetBounceVelocity(); }
    void SetVelocity(NxReal velocity) override { Object->SetBounceVelocity(velocity); }
    NxReal GetMinForce() const override { return Object->GetMinForce(); }
    void SetMinForce(NxReal force) override { Object->SetMinForce(force); }
    NxReal GetMaxForce() const override { return Object->GetMaxForce(); }
    void SetMaxForce(NxReal force) override { Object->SetMaxForce(force); }
    NxReal GetAppliedForce() const override { return Object->GetForce(); }
    NxReal GetSpring() const override { return Object->GetSpring(); }
    void SetSpring(NxReal spring) override { Object->SetSpring(spring); }
    NxReal GetDamping() const override { return Object->GetDamping(); }
    void SetDamping(NxReal damping) override { Object->SetDamping(damping); }

    PxsRowConstraint* Object = nullptr;
};

PxdContactPointPose ToCore(const PxcTransform& frame) { return {ToCore(frame.p), ToCore(frame.q)}; }
PxcTransform ToLow(const PxdContactPointPose& pose) { return MakeTransform(pose.position, pose.orientation); }

// a point the core made itself.
class PointAdapter final : public PxdContactPoint
{
public:
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }
    PxdContactPointPose GetPose0() const override { return ToCore(Object->GetFrameA()); }
    void SetPose0(const PxdContactPointPose& pose) override { Object->SetFrameA(ToLow(pose)); }
    PxdContactPointPose GetPose1() const override { return ToCore(Object->GetFrameB()); }
    void SetPose1(const PxdContactPointPose& pose) override { Object->SetFrameB(ToLow(pose)); }
    NxVec3 GetError() const override { return ToCore(Object->GetError()); }
    void SetError(const NxVec3& error) override { Object->SetError(ToLow(error)); }
    NxVec3 GetTarget() const override { return ToCore(Object->GetVelocity()); }
    void SetTarget(const NxVec3& target) override { Object->SetVelocity(ToLow(target)); }
    NxVec3 GetForce() const override { return ToCore(Object->GetForce()); }
    NxReal GetMinImpulse() const override { return Object->GetMinForce(); }
    void SetMinImpulse(NxReal impulse) override { Object->SetMinForce(impulse); }
    NxReal GetMaxImpulse() const override { return Object->GetMaxForce(); }
    void SetMaxImpulse(NxReal impulse) override { Object->SetMaxForce(impulse); }

    NxReal GetFriction(int index) const override
    {
        const NxReal frictions[] = {Object->GetStaticFriction(), Object->GetStaticFriction2(), Object->GetDynamicFriction(),
                                    Object->GetDynamicFriction2()};
        return frictions[index];
    }
    void SetFriction(int index, NxReal friction) override
    {
        switch (index)
        {
        case 0: Object->SetStaticFriction(friction); break;
        case 1: Object->SetStaticFriction2(friction); break;
        case 2: Object->SetDynamicFriction(friction); break;
        case 3: Object->SetDynamicFriction2(friction); break;
        }
    }

    NxReal GetRestitution() const override { return Object->GetRestitution(); }
    void SetRestitution(NxReal restitution) override { Object->SetRestitution(restitution); }
    bool IsAnisotropic() const override { return Object->IsAnisotropic(); }
    void SetAnisotropic(bool anisotropic) override { Object->SetAnisotropic(anisotropic); }
    bool ReportsForces() const override { return Object->ReportsForce(); }
    void SetReportsForces(bool reports) override { Object->SetReportForce(reports); }
    u32 GetFeature0() const override { return 0; }
    u32 GetFeature1() const override { return 0; }

    PxsPointConstraint* Object = nullptr;
};

// a point that a contact manager found. it lasts until the next step.
class ViewAdapter final : public PxdContactPoint
{
public:
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override {}
    PxdContactPointPose GetPose0() const override { return ToCore(Object->GetPoseA()); }
    void SetPose0(const PxdContactPointPose& pose) override { Object->SetPoseA(ToLow(pose)); }
    PxdContactPointPose GetPose1() const override { return ToCore(Object->GetPoseB()); }
    void SetPose1(const PxdContactPointPose& pose) override { Object->SetPoseB(ToLow(pose)); }
    NxVec3 GetError() const override { return ToCore(Object->GetLinearError()); }
    void SetError(const NxVec3& error) override { Object->SetLinearError(ToLow(error)); }
    NxVec3 GetTarget() const override { return ToCore(Object->GetAngularError()); }
    void SetTarget(const NxVec3& target) override { Object->SetAngularError(ToLow(target)); }
    NxVec3 GetForce() const override { return ToCore(Object->GetForce()); }
    NxReal GetMinImpulse() const override { return Object->GetMinForce(); }
    void SetMinImpulse(NxReal impulse) override { Object->SetMinForce(impulse); }
    NxReal GetMaxImpulse() const override { return Object->GetMaxForce(); }
    void SetMaxImpulse(NxReal impulse) override { Object->SetMaxForce(impulse); }

    NxReal GetFriction(int index) const override
    {
        const NxReal frictions[] = {Object->GetStaticFriction1(), Object->GetStaticFriction2(), Object->GetDynamicFriction1(),
                                    Object->GetDynamicFriction2()};
        return frictions[index];
    }
    void SetFriction(int index, NxReal friction) override
    {
        switch (index)
        {
        case 0: Object->SetStaticFriction1(friction); break;
        case 1: Object->SetStaticFriction2(friction); break;
        case 2: Object->SetDynamicFriction1(friction); break;
        case 3: Object->SetDynamicFriction2(friction); break;
        }
    }

    NxReal GetRestitution() const override { return Object->GetRestitution(); }
    void SetRestitution(NxReal restitution) override { Object->SetRestitution(restitution); }
    bool IsAnisotropic() const override { return Object->GetAnisotropic(); }
    void SetAnisotropic(bool anisotropic) override { Object->SetAnisotropic(anisotropic); }
    bool ReportsForces() const override { return Object->ReportsForce(); }
    void SetReportsForces(bool) override {}
    u32 GetFeature0() const override { return Object->GetFeatureA(); }
    u32 GetFeature1() const override { return Object->GetFeatureB(); }

    PxsContactView* Object = nullptr;
};

PxcTransform ToLow(const PxdJointDrivePose& pose) { return MakeTransform(pose.position, pose.orientation); }

class JointAdapter final : public PxdJointAxes
{
public:
    PxdHandle GetHandle() const override { return Object->GetHandle(); }
    void Release() override { Object->Release(); }
    void SetFrame0(const PxdJointDrivePose& frame) override { Object->SetFrameA(ToLow(frame)); }
    void SetFrame1(const PxdJointDrivePose& frame) override { Object->SetFrameB(ToLow(frame)); }
    u32 GetMotion() const override { return Object->GetMotions(); }
    u32 GetDrives() const override { return Object->GetDrives(); }
    void SetGearRatio(NxReal ratio) override { Object->SetGearRatio(ratio); }
    void SetDrivePose(const PxdJointDrivePose& pose) override { Object->SetDrivePose(ToLow(pose)); }

    void GetDriveVelocity(NxVec3& linear, NxVec3& angular) const override
    {
        PxcVec3 a, b;
        Object->GetDriveVelocity(a, b);
        linear = ToCore(a);
        angular = ToCore(b);
    }
    void SetDriveVelocity(const NxVec3& linear, const NxVec3& angular) override
    {
        Object->SetDriveVelocity(ToLow(linear), ToLow(angular));
    }

    void SetMaxForce(NxReal force) override { Object->SetMaxLinearForce(force); }
    void SetMaxTorque(NxReal torque) override { Object->SetMaxAngularForce(torque); }

    void GetForceTorque(NxVec3& force, NxVec3& torque) const override
    {
        PxcVec3 a, b;
        Object->GetForce(a, b);
        force = ToCore(a);
        torque = ToCore(b);
    }

    bool ReportsForces() const override { return Object->ReportsForce(); }
    bool IsBroken() const override { return Object->IsBroken(); }

    PxsJoint* Object = nullptr;
};

class TaskAdapter final : public PxdTask
{
public:
    void Release() override { Object->Reset(); }
    // the software steps are done when they return.
    int Wait() override { return static_cast<int>(Object->Status); }

    PxsTaskHandle* Object = nullptr;
};

// one adapter for each index of a pool. they stay, so the pointer of an object is the same after a lookup.
template<class Adapter>
class AdapterTable
{
public:
    template<class Object>
    Adapter* Get(Object* object, u32 index)
    {
        if (!object)
            return nullptr;
        if (index >= Adapters.size())
            Adapters.resize(index + 1);
        if (!Adapters[index])
            Adapters[index] = std::make_unique<Adapter>();
        Adapters[index]->Object = object;
        return Adapters[index].get();
    }
    template<class Object>
    Adapter* Get(Object* object) { return object ? Get(object, object->GetIndex()) : nullptr; }

    Adapter& At(PxdHandle handle) { return *Adapters[handle & 0xfffff]; }

private:
    std::vector<std::unique_ptr<Adapter>> Adapters;
};

template<class T>
void CopyLimits(const PxdJointLimits& limits, T (&out)[5])
{
    out[PXS_JOINT_LIMIT_LINEAR] = limits.linear;
    out[PXS_JOINT_LIMIT_SWING1] = limits.swing1;
    out[PXS_JOINT_LIMIT_SWING2] = limits.swing2;
    out[PXS_JOINT_LIMIT_TWIST_HIGH] = limits.twistHigh;
    out[PXS_JOINT_LIMIT_TWIST_LOW] = limits.twistLow;
}

class ContextAdapter final : public PxdContextObject, private PxdOverlapSource
{
public:
    explicit ContextAdapter(u32 index) : Context(index) {}

    PxdShape* CreateShape(const PxdShapeDesc& desc) override
    {
        PxsShapeDesc low;
        low.Type = static_cast<s32>(desc.type);
        low.Extents = desc.type == PXD_SHAPE_BOX ? ToLow(desc.extents) : PxcVec3{desc.radius, desc.halfHeight, 0.0f};
        if (desc.type == PXD_SHAPE_CONVEX)
            low.Mesh = desc.convexMesh;
        else
            low.Mesh = desc.triangleMesh;
        low.MeshFlag = desc.smoothSphereCollisions;
        low.Field = {desc.rows, desc.columns, desc.sampleStride, desc.samples, desc.rowScale, desc.columnScale, desc.heightScale,
                     desc.verticalExtent, desc.heightFieldFlags, desc.holeMaterial, desc.convexEdgeThreshold};
        return Shapes.Get(Context.CreateShape(low));
    }

    PxdShapeInstance* CreateShapeInstance(const PxdShapeDesc& desc) override
    {
        PxsAtomDesc low;
        low.Body = desc.atom;
        low.Shape = desc.shape;
        low.Pose = MakeTransform(desc.pose.position, desc.pose.orientation);
        return Instances.Get(Context.CreateAtom(low));
    }

    PxdAtom* CreateAtom(const PxdAtomDesc& desc) override
    {
        PxsBodyDesc low;
        low.Pose = MakeTransform(desc.position, desc.orientation);
        low.Velocity = {ToLow(desc.linearVelocity), ToLow(desc.angularVelocity)};
        low.Acceleration = {ToLow(desc.linearAcceleration), ToLow(desc.angularAcceleration)};
        low.InvInertia = ToLow(desc.inverseInertia);
        low.InvMass = desc.inverseMass;
        low.MaxLinearVelocity = desc.maxLinearVelocity;
        low.MaxAngularVelocity = desc.maxAngularVelocity;
        low.LinearDamping = desc.linearDamping;
        low.AngularDamping = desc.angularDamping;
        low.SolverIterations = desc.solverIterations;
        return Bodies.Get(Context.CreateBody(low));
    }

    PxdBroadPhaseEntity* CreateEntity(const PxdBroadPhaseEntityDesc& desc) override
    {
        PxsVolumeDesc low;
        low.Type = static_cast<s32>(desc.type);
        low.Group = desc.group;
        low.Atom = desc.shape;
        low.Center = ToLow(desc.center);
        low.Extents = ToLow(desc.extents);
        EntityAdapter* entity = Entities.Get(Context.GetBroadPhase().CreateVolume(low));
        if (entity)
            entity->Owner = desc.owner;
        return entity;
    }

    PxdContact* CreateContact(const PxdContactDesc& desc) override
    {
        PxsContactManagerDesc low;
        low.AtomA = desc.shapes[0];
        low.AtomB = desc.shapes[1];
        low.StaticFriction = desc.staticFriction;
        low.DynamicFriction = desc.dynamicFriction;
        low.Restitution = desc.restitution;
        low.ReportTouch = static_cast<s32>(desc.needsStream);
        low.ReportForce = static_cast<s32>(desc.reportsForces);
        low.ModifyContacts = static_cast<s32>(desc.adjustsPoints);
        low.RestOffset = desc.skinWidth;
        low.MatchDistance = desc.separation;
        low.NoResponse = static_cast<s32>(desc.noResponse);
        ContactAdapter* contact = Contacts.Get(Context.CreateContactManager(low));
        if (contact)
            contact->UserData = desc.userData;
        return contact;
    }

    PxdConstraint* CreateConstraint(const PxdConstraintDesc& desc) override
    {
        PxsRowConstraintDesc low;
        low.Type = static_cast<s32>(desc.type);
        low.BodyA = desc.body[0];
        low.BodyB = desc.body[1];
        low.PointA = ToLow(desc.anchor[0]);
        low.PointB = ToLow(desc.anchor[1]);
        low.AxisA = ToLow(desc.axis[0]);
        low.AxisB = ToLow(desc.axis[1]);
        low.Error = desc.offset;
        low.BounceVelocity = desc.velocity;
        low.MinForce = desc.minForce;
        low.MaxForce = desc.maxForce;
        low.Spring = desc.spring;
        low.Damping = desc.damping;
        low.ReportForce = static_cast<s32>(desc.forceLimited);
        low.ReportRelaxed = static_cast<s32>(desc.contact);
        return Rows.Get(Context.CreateConstraint(low));
    }

    PxdContactPoint* CreateContactPoint(const PxdContactPointDesc& desc) override
    {
        PxsPointConstraintDesc low;
        low.BodyA = desc.atoms[0];
        low.BodyB = desc.atoms[1];
        low.FrameA = ToLow(desc.poses[0]);
        low.FrameB = ToLow(desc.poses[1]);
        low.Error = ToLow(desc.error);
        low.Velocity = ToLow(desc.target);
        low.MinForce = desc.minImpulse;
        low.MaxForce = desc.maxImpulse;
        low.StaticFriction = desc.frictions[0];
        low.StaticFriction2 = desc.frictions[1];
        low.DynamicFriction = desc.frictions[2];
        low.DynamicFriction2 = desc.frictions[3];
        low.Restitution = desc.restitution;
        low.Anisotropic = static_cast<s32>(desc.anisotropic);
        low.ReportForce = static_cast<s32>(desc.reportsForces);
        return Points.Get(Context.CreateConstraint(low));
    }

    PxdJointAxes* CreateJointAxes(const PxdJointDesc& desc) override
    {
        PxsJointDesc low;
        low.BodyA = desc.body[0];
        low.BodyB = desc.body[1];
        low.FrameA = MakeTransform(desc.anchor0, desc.frame0);
        low.FrameB = MakeTransform(desc.anchor1, desc.frame1);
        low.Motions = desc.motion;
        low.Drives = desc.drives;
        CopyLimits(desc.value, low.LimitValue);
        CopyLimits(desc.spring, low.LimitSpring);
        CopyLimits(desc.damping, low.LimitDamping);
        CopyLimits(desc.restitution, low.LimitRestitution);
        for (int i = 0; i < 6; ++i)
        {
            low.DriveSpring[i] = desc.driveSpring[i];
            low.DriveDamping[i] = desc.driveDamping[i];
            low.DriveMaxForce[i] = desc.driveForceLimit[i];
        }
        low.GearRatio = desc.gearRatio;
        low.DrivePose = MakeTransform(desc.drivePosition, desc.driveOrientation);
        low.DriveLinearVelocity = ToLow(desc.driveLinearVelocity);
        low.DriveAngularVelocity = ToLow(desc.driveAngularVelocity);
        low.MaxLinearForce = desc.maxForce;
        low.MaxAngularForce = desc.maxTorque;
        low.ReportForce = static_cast<s32>(desc.forceLimited);
        return Joints.Get(Context.CreateConstraint(low));
    }

    PxdShape* GetShape(PxdHandle handle) override { return Shapes.Get(Context.FindShape(handle)); }
    PxdShapeInstance* GetShapeInstance(PxdHandle handle) override { return Instances.Get(Context.FindAtom(handle)); }
    PxdAtom* GetAtom(PxdHandle handle) override { return Bodies.Get(Context.FindBody(handle)); }
    PxdBroadPhaseEntity* GetEntity(PxdHandle handle) override
    {
        return Entities.Get(Context.GetBroadPhase().FindVolume(handle));
    }
    PxdContact* GetContact(PxdHandle handle) override { return Contacts.Get(Context.FindContactManager(handle)); }
    PxdConstraint* GetConstraint(PxdHandle handle) override { return Rows.Get(Context.FindRowConstraint(handle)); }

    // 82a6f298: a point of a contact manager has its own kind of handle.
    PxdContactPoint* GetContactPoint(PxdHandle handle) override
    {
        PxsDynamicsContext& dynamics = Context.GetDynamics();
        if ((handle >> 20 & 0x3f) == PXD_HANDLE_CONTACT)
            return Views.Get(dynamics.FindContact(handle), handle & 0xfffff);
        return Points.Get(dynamics.FindPointConstraint(handle));
    }

    PxdJointAxes* GetJointAxes(PxdHandle handle) override { return Joints.Get(Context.FindJoint(handle)); }
    PxdHandle GetHandle() override { return Context.GetHandle(); }
    void Destroy() override { delete this; }
    PxdOverlapSource* GetOverlapSource() override { return this; }
    void SetBounceThreshold(NxReal threshold) override { Context.SetBounceThreshold(threshold); }
    void SetSubTaskCallback(PxdTaskCallback callback, void* user) override { Context.SetTaskCallback(callback, user); }

    PxdTask* GetTask(PxdHandle handle) override { return Tasks.Get(Context.FindTask(handle), handle & 0xfffff); }

    PxdHandle UpdateBroadPhase() override { return Context.UpdateBroadPhase(); }
    PxdHandle UpdateContacts(NxReal timeStep) override { return Context.UpdateContacts(timeStep); }
    PxdHandle UpdateDynamics(NxReal timeStep) override { return Context.UpdateDynamics(timeStep); }

    void GetTouchCounts(int& began, int& ended) override
    {
        u32 found, lost;
        Context.GetTouchCounts(&found, &lost);
        began = static_cast<int>(found);
        ended = static_cast<int>(lost);
    }

    void GetTouches(PxdTouch* began, PxdTouch* ended) override
    {
        u32 foundCount, lostCount;
        Context.GetTouchCounts(&foundCount, &lostCount);
        std::vector<PxsTouchChange> found(foundCount), lost(lostCount);
        Context.GetTouchChanges(found.data(), lost.data());
        CopyTouches(found, began);
        CopyTouches(lost, ended);
    }

private:
    u32 GetNewOverlapCount() override { return Context.GetBroadPhase().GetFoundCount(); }
    u32 GetLostOverlapCount() override { return Context.GetBroadPhase().GetLostCount(); }

    void* GetNewOverlaps(PxdOverlap* overlaps) override
    {
        std::vector<PxsVolumePair> pairs(GetNewOverlapCount());
        Context.GetBroadPhase().GetFound(pairs.data());
        return CopyOverlaps(pairs, overlaps);
    }
    void* GetLostOverlaps(PxdOverlap* overlaps) override
    {
        std::vector<PxsVolumePair> pairs(GetLostOverlapCount());
        Context.GetBroadPhase().GetLost(pairs.data());
        return CopyOverlaps(pairs, overlaps);
    }

    // the low level has 32 bits for the user, the pointers are kept in the adapters.
    void CopyTouches(const std::vector<PxsTouchChange>& changes, PxdTouch* touches)
    {
        for (const PxsTouchChange& change : changes)
            *touches++ = {change.Manager, Contacts.At(change.Manager).UserData};
    }
    void* CopyOverlaps(const std::vector<PxsVolumePair>& pairs, PxdOverlap* overlaps)
    {
        for (u32 i = 0; i < pairs.size(); ++i)
        {
            const PxsVolumePair& pair = pairs[i];
            overlaps[i] = {{pair.VolumeA, pair.VolumeB}, {Entities.At(pair.VolumeA).Owner, Entities.At(pair.VolumeB).Owner}};
        }
        return overlaps;
    }

    PxsContext Context;
    AdapterTable<ShapeAdapter> Shapes;
    AdapterTable<InstanceAdapter> Instances;
    AdapterTable<BodyAdapter> Bodies;
    AdapterTable<EntityAdapter> Entities;
    AdapterTable<ContactAdapter> Contacts;
    AdapterTable<RowAdapter> Rows;
    AdapterTable<PointAdapter> Points;
    AdapterTable<ViewAdapter> Views;
    AdapterTable<JointAdapter> Joints;
    AdapterTable<TaskAdapter> Tasks;
};
}

// 82a65dc8
PxdContextObject* MakePxdContext(u32 index)
{
    return new ContextAdapter(index);
}
