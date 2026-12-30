#include "PxsContext.h"

constexpr float SameNormal = 0.999f;

static PxsSolverBody* SolverBodyOf(PxsBody* body)
{
    return body ? body->GetSolverBody() : nullptr;
}

static PxcTransform ToBody(const PxsBody* body, const PxsContactPoint& point)
{
    const PxcTransform world = {point.Point, point.Frame};
    return body ? PxcToLocal(body->GetPose(), world) : world;
}

// 82a792a8
void PxsJointForce::Update(const PxsSolverRow& row)
{
    Force.x += row.Impulse;
    Force.y += PxcDot(PxcAxisY(row.AngularB), row.AngularA);
    Force.z += PxcDot(PxcAxisZ(row.AngularB), row.AngularA);
}

// one contact, or the joint that took its place once the user changed something. 8207d690
class PxsPointUnit::View final : public PxsContactView
{
public:
    View(PxsPointUnit& unit, PxdHandle handle, u32 point) : PxsContactView(handle), Unit(unit), Point(point) {}

    // 82a84268
    void Break() override
    {
        if (Joint >= 0)
            Unit.Joints[static_cast<u32>(Joint)].Broken = 1;
        else
            GetPoint().Replaced = 1;
    }
    // 82a833a8
    void GetBodies(PxsBody*& a, PxsBody*& b) const override
    {
        PxsAtom* atomA;
        PxsAtom* atomB;
        Unit.GetManager().GetAtoms(atomA, atomB);
        a = atomA->GetBody();
        b = atomB->GetBody();
    }
    PxcTransform GetPoseA() const override { return Joint >= 0 ? GetJoint().FrameA : ToBody(Unit.GetBodyA(), GetPoint()); }  // 82a842a0
    void SetPoseA(const PxcTransform& pose) override { MakeJoint().FrameA = pose; }                                           // 82a85f50
    PxcTransform GetPoseB() const override { return Joint >= 0 ? GetJoint().FrameB : ToBody(Unit.GetBodyB(), GetPoint()); }  // 82a84430
    void SetPoseB(const PxcTransform& pose) override { MakeJoint().FrameB = pose; }                                           // 82a85ff0
    PxcVec3 GetLinearError() const override { return Joint >= 0 ? GetJoint().LinearError : GetPoint().Error; }                // 82a845c8
    void SetLinearError(const PxcVec3& error) override { MakeJoint().LinearError = error; }                                   // 82a86090
    PxcVec3 GetAngularError() const override { return Joint >= 0 ? GetJoint().AngularError : PxcVec3(); }                     // 82a845f8
    void SetAngularError(const PxcVec3& error) override { MakeJoint().AngularError = error; }                                 // 82a86110
    // 82a84640
    PxcVec3 GetForce() const override
    {
        if (Joint >= 0)
            return GetJoint().Force.Force;
        return Unit.GetManager().ReportsForce() ? Unit.Forces[Point].Force : PxcVec3();
    }
    float GetMinForce() const override { return Joint >= 0 ? GetJoint().MinForce : 0.0f; }              // 82a846c8
    void SetMinForce(float force) override { MakeJoint().MinForce = force; }                            // 82a86190
    float GetMaxForce() const override { return Joint >= 0 ? GetJoint().MaxForce : 3.40282347e+38f; }   // 82a846f8
    void SetMaxForce(float force) override { MakeJoint().MaxForce = force; }                            // 82a861f8
    float GetStaticFriction1() const override { return Joint >= 0 ? GetJoint().StaticFriction[0] : Unit.GetManager().GetStaticFriction(); }  // 82a84728
    void SetStaticFriction1(float friction) override { MakeJoint().StaticFriction[0] = friction; }                                            // 82a86260
    float GetStaticFriction2() const override { return Joint >= 0 ? GetJoint().StaticFriction[1] : Unit.GetManager().GetStaticFriction(); }  // 82a84760
    void SetStaticFriction2(float friction) override { MakeJoint().StaticFriction[1] = friction; }                                            // 82a862c8
    float GetDynamicFriction1() const override { return Joint >= 0 ? GetJoint().DynamicFriction[0] : Unit.GetManager().GetDynamicFriction(); }     // 82a84798
    void SetDynamicFriction1(float friction) override { MakeJoint().DynamicFriction[0] = friction; }                                              // 82a86330
    float GetDynamicFriction2() const override { return Joint >= 0 ? GetJoint().DynamicFriction[1] : Unit.GetManager().GetDynamicFriction(); }     // 82a847d0
    void SetDynamicFriction2(float friction) override { MakeJoint().DynamicFriction[1] = friction; }                                              // 82a86398
    float GetRestitution() const override { return Joint >= 0 ? GetJoint().Restitution : Unit.GetManager().GetRestitution(); }                  // 82a84808
    void SetRestitution(float restitution) override { MakeJoint().Restitution = restitution; }                                                  // 82a86400
    u8 GetAnisotropic() const override { return Joint >= 0 ? GetJoint().Anisotropic : 0; }  // 82a84840
    void SetAnisotropic(u8 anisotropic) override { MakeJoint().Anisotropic = anisotropic; }  // 82a86468
    bool ReportsForce() const override { return Unit.GetManager().ReportsForce(); }         // 82a83430
    u32 GetFeatureA() const override { return GetPoint().FeatureA; }                        // 82a83448
    u32 GetFeatureB() const override { return GetPoint().FeatureB; }                        // 82a83458

private:
    PxsContactPoint& GetPoint() const { return Unit.Points[Point]; }
    const PxsContactJoint& GetJoint() const { return Unit.Joints[static_cast<u32>(Joint)]; }
    PxsContactJoint& MakeJoint()
    {
        if (Joint < 0)
            Joint = static_cast<s32>(Unit.AddJoint(GetPoint()));
        return Unit.Joints[static_cast<u32>(Joint)];
    }

    PxsPointUnit& Unit;  // 4
    s32 Joint = -1;      // c
    u32 Point;           // 10
};

// 82a83568
PxsPointUnit::~PxsPointUnit()
{
    ClearViews();
}

// 82a83600
void PxsPointUnit::Initialize()
{
    PxsWorkUnit::Initialize();
    Reset();
}

// 82a83660
void PxsPointUnit::Reset()
{
    Raw.Clear();
    Points.Clear();
    ClearViews();
}

// 82a83650
void PxsPointUnit::ClearViews()
{
    for (u32 i = 0; i < Views.GetSize(); ++i)
    {
        Views[i]->~View();
        PXC_FREE(Views[i]);
    }
    Views.Clear();
}

// 82a83b20
void PxsPointUnit::Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 featureA, u32 featureB)
{
    if (Swapped)
        Raw.PushBack({point, {-normal.x, -normal.y, -normal.z}, separation, featureB, featureA});
    else
        Raw.PushBack({point, normal, separation, featureA, featureB});
}

// 82a84bc0: points nothing matched in the last step go.
void PxsPointUnit::DropInactive()
{
    for (u32 i = 0; i < Points.GetSize();)
    {
        if (Points[i].Active)
            Points[i++].Active = 0;
        else
            Points.RemoveSwap(i);
    }
}

// 82a84b30
void PxsPointUnit::Refresh(const PxcMat34& poseA, const PxcMat34& poseB)
{
    PxsMergeContacts(poseA, poseB, Points, Raw, Manager->GetMatchDistance(), Manager->GetRestOffset());
    if (Manager->ReportsForce())
    {
        Forces.Resize(Points.GetSize());
        Manager->SetFlag(PXS_CM_HAS_FORCES);
    }
}

// 82a84d88
bool PxsPointUnit::Update(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache)
{
    thread.InContactTest = 1;
    Raw.Clear();
    Joints.Clear();
    ClearViews();
    DropInactive();
    const PxcCachedPose* poseA;
    const PxcCachedPose* poseB;
    const bool touching = RunTest(method, thread, pairCache, poseA, poseB);
    Refresh(poseA->Body, poseB->Body);
    thread.InContactTest = 0;
    return touching;
}

// 82a85aa8
u32 PxsPointUnit::AddJoint(PxsContactPoint& point)
{
    PxsContactJoint joint;
    joint.FrameA = ToBody(GetBodyA(), point);
    joint.FrameB = ToBody(GetBodyB(), point);
    joint.LinearError = point.Error;
    joint.StaticFriction[0] = Manager->GetStaticFriction();
    joint.StaticFriction[1] = Manager->GetStaticFriction();
    joint.DynamicFriction[0] = Manager->GetDynamicFriction();
    joint.DynamicFriction[1] = Manager->GetDynamicFriction();
    joint.Restitution = Manager->GetRestitution();
    joint.MaxForce = 3.40282347e+38f;
    Joints.PushBack(joint);
    point.Replaced = 1;
    return Joints.GetSize() - 1;
}

// 82a83bb0
void PxsPointUnit::PrepareRows(PxsSolverRows& rows, float dt, const PxcCachedPose& poseA, const PxcCachedPose& poseB)
{
    PxsSolverBody* bodyA = SolverBodyOf(GetBodyA());
    PxsSolverBody* bodyB = SolverBodyOf(GetBodyB());
    const bool reportForce = Manager->ReportsForce();
    const float invDt = 1.0f / dt;
    const auto bounce = [&](PxsSolverRow& row, float restitution) {
        const float velocity = row.GetRelativeVelocity();
        if (velocity < BounceThreshold && restitution > 0.0f)
        {
            row.ResponseB.x = 0.0f;
            row.BounceVelocity = -(restitution * velocity);
        }
    };

    for (u32 i = 0; i < Points.GetSize(); ++i)
    {
        const PxsContactPoint& point = Points[i];
        if (!point.Active || point.Replaced)
            continue;
        PxsSolverRow& row = rows.Add(PXS_ROW_JOINT, bodyA, bodyB);
        row.LinearA = PxcSub(point.Point, poseA.Body.p);
        row.LinearB = PxcSub(point.Point, poseB.Body.p);
        row.Bias = Manager->GetStaticFriction();
        row.Friction = Manager->GetDynamicFriction();
        row.AngularB = point.Frame;
        row.ResponseB = PxcScale(point.Error, invDt);
        row.ResponseB.x = PxsHoldError(point.Error.x, 3.0f, "a contact", GetBodyA() ? GetBodyA()->GetIndex() : ~0u, GetBodyB() ? GetBodyB()->GetIndex() : ~0u) * invDt;
        row.Feedback = reportForce ? &Forces[i] : nullptr;
        bounce(row, Manager->GetRestitution());
    }

    for (u32 i = 0; i < Joints.GetSize(); ++i)
    {
        PxsContactJoint& joint = Joints[i];
        if (joint.Broken)
            continue;
        PxsSolverRow& row = rows.Add(joint.Anisotropic ? PXS_ROW_JOINT_ANISOTROPIC : PXS_ROW_JOINT, bodyA, bodyB);
        row.LinearA = poseA.Body.Rotate(joint.FrameA.p);
        row.LinearB = poseB.Body.Rotate(joint.FrameB.p);
        row.AngularB = GetBodyA() ? PxcMultiply(GetBodyA()->GetPose().q, joint.FrameA.q) : joint.FrameA.q;
        row.ResponseB = PxcScale(joint.LinearError, invDt);
        row.Bias = joint.StaticFriction[0];
        row.Friction = joint.DynamicFriction[0];
        if (joint.Anisotropic)
        {
            row.Response = joint.StaticFriction[1];
            row.Friction2 = joint.DynamicFriction[1];
            row.Impulse2 = joint.StaticFriction[0] / joint.StaticFriction[1];
        }
        row.MaxForce = joint.MaxForce;
        row.MinForce = joint.MinForce;
        row.Feedback = reportForce ? &joint.Force : nullptr;
        bounce(row, joint.Restitution);
    }
}

// 82a84c58
void PxsPointUnit::GetContacts(PxdHandle* handles)
{
    if (Views.GetSize())
    {
        for (u32 i = 0; i < Views.GetSize(); ++i)
            handles[i] = Views[i]->GetHandle();
        return;
    }
    for (u32 i = 0; i < Points.GetSize(); ++i)
    {
        const PxdHandle handle = Manager->GetContext()->GetDynamics().AddContact(Manager, i);
        Views.PushBack(new (PXC_ALLOC(sizeof(View))) View(*this, handle, i));
        handles[i] = handle;
    }
}

// 82a84250
PxsContactView* PxsPointUnit::GetContact(u32 index)
{
    return Views[index];
}

// 82a8aa78: every contact becomes a new point.
static void ReplacePoints(const PxcMat34& poseA, const PxcMat34& poseB, PxcArray<PxsContactPoint>& points, const PxcArray<PxsRawContact>& contacts, float offset)
{
    points.Clear();
    for (u32 i = 0; i < contacts.GetSize(); ++i)
    {
        const PxsRawContact& contact = contacts[i];
        PxsContactPoint point;
        point.Point = contact.Point;
        point.LocalA = poseA.TransformInverse(contact.Point);
        point.LocalB = poseB.TransformInverse(contact.Point);
        point.LocalNormalA = poseA.RotateInverse(contact.Normal);
        point.LocalNormalB = poseB.RotateInverse(contact.Normal);
        point.Error = {contact.Separation + offset, 0.0f, 0.0f};
        point.Frame = PxcQuatFromNormal(contact.Normal);
        point.FeatureA = contact.FeatureA;
        point.FeatureB = contact.FeatureB;
        point.Active = 1;
        point.Replaced = 0;
        points.PushBack(point);
    }
}

// 82a8adc8
void PxsMergeContacts(const PxcMat34& poseA, const PxcMat34& poseB, PxcArray<PxsContactPoint>& points, const PxcArray<PxsRawContact>& contacts, float distance,
                      float offset)
{
    if (points.GetSize() != contacts.GetSize())
    {
        ReplacePoints(poseA, poseB, points, contacts, offset);
        return;
    }
    const float limit = distance * distance;
    const auto isNear = [&](const PxcVec3& a, const PxcVec3& b) {
        const PxcVec3 delta = PxcSub(a, b);
        return PxcDot(delta, delta) < limit;
    };
    for (u32 i = 0; i < contacts.GetSize(); ++i)
    {
        const PxsRawContact& contact = contacts[i];
        const PxcVec3 localA = poseA.TransformInverse(contact.Point);
        const PxcVec3 localB = poseB.TransformInverse(contact.Point);
        const PxcVec3 normalA = poseA.RotateInverse(contact.Normal);
        const PxcVec3 normalB = poseB.RotateInverse(contact.Normal);
        PxsContactPoint* match = nullptr;
        for (u32 k = 0; k < points.GetSize() && !match; ++k)
        {
            PxsContactPoint& point = points[k];
            if (!point.Active && isNear(point.LocalA, localA) && isNear(point.LocalB, localB) && PxcDot(point.LocalNormalA, normalA) > SameNormal &&
                PxcDot(point.LocalNormalB, normalB) > SameNormal)
                match = &point;
        }
        if (!match)
        {
            ReplacePoints(poseA, poseB, points, contacts, offset);
            return;
        }
        // the anchors in the bodies stay, so the error shows how far the pair slid since they were made.
        match->Active = 1;
        match->Replaced = 0;
        match->Point = contact.Point;
        match->Error.x = contact.Separation + offset;
        const PxcVec3 slid = PxcSub(poseA.Transform(match->LocalA), poseB.Transform(match->LocalB));
        match->Frame = PxcQuatFromNormal(contact.Normal);
        match->Error.y = PxcDot(PxcAxisY(match->Frame), slid);
        match->Error.z = PxcDot(PxcAxisZ(match->Frame), slid);
        match->FeatureA = contact.FeatureA;
        match->FeatureB = contact.FeatureB;
    }
}
