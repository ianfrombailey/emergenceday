#include "PxsContext.h"

constexpr float SameNormal = 0.999f;

static PxsSolverBody* SolverBodyOf(PxsBody* body)
{
    return body ? body->GetSolverBody() : nullptr;
}

static u32 BodyNumber(const PxsBody* body)
{
    return body ? body->GetIndex() : ~0u;
}

// 82a785a8
void PxsContactForce::Update(const PxsSolverRow& row)
{
    Force += UseFirst ? row.Impulse : row.Impulse2;
}

// 82a80390: a friction row that let go moves the anchors in the next step.
void PxsContactPatch::Update(const PxsSolverRow& row)
{
    if (row.Type == PXS_ROW_FRICTION && (row.Enabled & 4))
        Slipping = 1;
}

// 82a80198
void PxsContactPatch::SetAnchors(const PxcVec3* const* points, u32 count, const PxcMat34& poseA, const PxcMat34& poseB)
{
    AnchorCount = static_cast<u8>(count);
    for (u32 i = 0; i < count; ++i)
        Anchors[i] = {poseA.TransformInverse(*points[i]), poseB.TransformInverse(*points[i])};
    Slipping = 0;
}

// one contact of a group. 8207d5e0
class PxsPatchUnit::View final : public PxsContactView
{
public:
    View(PxsPatchUnit& unit, PxdHandle handle, u32 group, u32 contact) : PxsContactView(handle), Unit(unit), Group(group), Contact(contact) {}

    // 82a802e0
    void GetBodies(PxsBody*& a, PxsBody*& b) const override
    {
        a = Unit.GetBodyA();
        b = Unit.GetBodyB();
    }
    PxcTransform GetPoseA() const override { return GetPose(Unit.GetBodyA()); }  // 82a80530
    PxcTransform GetPoseB() const override { return GetPose(Unit.GetBodyB()); }  // 82a807f0
    PxcVec3 GetLinearError() const override { return {GetGroup().Separations[Contact] + Unit.GetManager().GetRestOffset(), 0.0f, 0.0f}; }  // 82a80ab0
    PxcVec3 GetAngularError() const override { return {}; }  // 82a80330
    // 82a80f50
    PxcVec3 GetForce() const override
    {
        constexpr u32 needed = PXS_CM_HAS_FORCES | PXS_CM_REPORT_FORCE;
        if ((Unit.GetManager().GetFlags() & needed) != needed)
            return {};
        return {Unit.Forces[Group].Contacts[Contact].Force, 0.0f, 0.0f};
    }
    float GetMinForce() const override { return 0.0f; }
    float GetMaxForce() const override { return 3.40282347e+38f; }  // 82a80350
    float GetStaticFriction1() const override { return Unit.GetManager().GetStaticFriction(); }  // 82a80360
    float GetStaticFriction2() const override { return Unit.GetManager().GetStaticFriction(); }
    float GetDynamicFriction1() const override { return Unit.GetManager().GetDynamicFriction(); }  // 82a80370
    float GetDynamicFriction2() const override { return Unit.GetManager().GetDynamicFriction(); }
    float GetRestitution() const override { return Unit.GetManager().GetRestitution(); }  // 82a80380
    bool ReportsForce() const override { return Unit.GetManager().ReportsForce(); }       // 82a83430
    u32 GetFeatureA() const override { return GetGroup().FeaturesA[Contact]; }            // 82a80b10
    u32 GetFeatureB() const override { return GetGroup().FeaturesB[Contact]; }            // 82a80b38

private:
    const PxsContactGroup& GetGroup() const { return Unit.Groups[Group]; }
    PxcTransform GetPose(const PxsBody* body) const
    {
        const PxcTransform world = {GetGroup().Points[Contact], PxcQuatFromNormal(GetGroup().Normal)};
        return body ? PxcToLocal(body->GetPose(), world) : world;
    }

    PxsPatchUnit& Unit;  // 4
    u32 Group;           // c, group << 3 | contact on the console
    u32 Contact;
};

// 82a80428
PxsPatchUnit::~PxsPatchUnit()
{
    ClearViews();
}

// 82a804b8
void PxsPatchUnit::Initialize()
{
    PxsWorkUnit::Initialize();
    Reset();
}

// 82a80518
void PxsPatchUnit::Reset()
{
    Patches.Clear();
    Groups.Clear();
    ContactCount = 0;
    ClearViews();
}

// 82a80508
void PxsPatchUnit::ClearViews()
{
    for (u32 i = 0; i < Views.GetSize(); ++i)
    {
        Views[i]->~View();
        PXC_FREE(Views[i]);
    }
    Views.Clear();
}

// 82a81020
void PxsPatchUnit::Add(const PxcVec3& point, const PxcVec3& contactNormal, float separation, u32 featureA, u32 featureB)
{
    ++ContactCount;
    PxcVec3 normal = contactNormal;
    if (Swapped)
    {
        normal = {-normal.x, -normal.y, -normal.z};
        const u32 other = featureA;
        featureA = featureB;
        featureB = other;
    }
    PxsContactGroup* group = Groups.GetSize() ? &Groups[Groups.GetSize() - 1] : nullptr;
    if (!group || !(PxcDot(group->Normal, normal) > SameNormal) || group->Count >= 4)
    {
        Groups.PushBack({});
        group = &Groups[Groups.GetSize() - 1];
        group->Normal = normal;
    }
    const u32 i = group->Count++;
    group->Points[i] = point;
    group->Separations[i] = separation;
    group->FeaturesA[i] = featureA;
    group->FeaturesB[i] = featureB;
}

// 82a811a0: the patch the group belongs to, a new one without anchors when there is none.
PxsContactPatch* PxsPatchUnit::FindPatch(const PxsContactGroup& group, const PxcMat34& poseA, const PxcMat34& poseB)
{
    const PxcVec3 localA = poseA.RotateInverse(group.Normal);
    for (u32 i = 0; i < Patches.GetSize(); ++i)
    {
        if (!(PxcDot(Patches[i].LocalNormalA, localA) < SameNormal))
            return &Patches[i];
    }
    PxsContactPatch patch;
    patch.LocalNormalA = localA;
    patch.LocalNormalB = poseB.RotateInverse(group.Normal);
    patch.Normal = group.Normal;
    Patches.PushBack(patch);
    return &Patches[Patches.GetSize() - 1];
}

// false when the bodies turned or moved apart too far for the anchors.
bool PxsPatchUnit::StillHolds(PxsContactPatch& patch, const PxcMat34& poseA, const PxcMat34& poseB) const
{
    if (patch.State == PXS_PATCH_LOST)
        return false;
    const PxcVec3 normalA = poseA.Rotate(patch.LocalNormalA);
    const PxcVec3 normalB = poseB.Rotate(patch.LocalNormalB);
    if (!(PxcDot(normalB, normalA) > SameNormal))
        return false;
    patch.Normal = normalA;
    const float limit = Manager->GetRestOffset();
    const auto near = [&](const PxsContactPatch::Anchor& anchor) {
        return std::fabs(PxcDot(PxcSub(poseA.Transform(anchor.LocalA), poseB.Transform(anchor.LocalB)), normalA)) < limit;
    };
    return near(patch.Anchors[0]) && (patch.AnchorCount != 2 || near(patch.Anchors[1]));
}

// 82a815e0
bool PxsPatchUnit::Update(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache)
{
    thread.InContactTest = 1;
    ClearViews();
    ContactCount = 0;
    Groups.Clear();
    const PxcCachedPose* cachedA;
    const PxcCachedPose* cachedB;
    const bool touching = RunTest(method, thread, pairCache, cachedA, cachedB);
    const PxcMat34& poseA = cachedA->Body;
    const PxcMat34& poseB = cachedB->Body;

    for (u32 i = 0; i < Patches.GetSize();)
    {
        if (StillHolds(Patches[i], poseA, poseB))
            Patches[i++].Contacts = nullptr;
        else
            Patches.RemoveSwap(i);
    }

    // new anchors go where the contacts of a patch are the farthest apart.
    const PxcVec3* anchors[2] = {};
    u32 anchorCount = 0;
    float distanceSq = 0.0f;
    PxsContactPatch* patch = nullptr;
    const PxsContactGroup* last = nullptr;
    bool isNew = false;
    bool grow = false;
    bool slipping = false;
    const auto finish = [&] {
        if (isNew || (grow && anchorCount == 2) || slipping)
            patch->SetAnchors(anchors, anchorCount, poseA, poseB);
    };
    for (u32 g = 0; g < Groups.GetSize(); ++g)
    {
        PxsContactGroup& group = Groups[g];
        if (!last || PxcDot(last->Normal, group.Normal) < SameNormal)
        {
            finish();
            patch = FindPatch(group, poseA, poseB);
            patch->State = PXS_PATCH_TOUCHED;
            isNew = patch->AnchorCount == 0;
            grow = isNew || (patch->AnchorCount < 2 && group.Count >= 2);
            slipping = patch->Slipping != 0;
            patch->Slipping = 0;
            anchorCount = 0;
        }
        group.Next = patch->Contacts;
        patch->Contacts = &group;
        last = &group;
        if (!grow && !slipping)
            continue;
        for (u32 i = 0; i < group.Count; ++i)
        {
            const PxcVec3& point = group.Points[i];
            const auto distanceTo = [&](const PxcVec3& other) {
                const PxcVec3 delta = PxcSub(point, other);
                return delta.z * delta.z + (delta.y * delta.y + delta.x * delta.x);
            };
            if (anchorCount == 0)
            {
                anchors[0] = &point;
                anchorCount = 1;
            }
            else if (anchorCount == 1)
            {
                distanceSq = distanceTo(*anchors[0]);
                anchors[1] = &point;
                anchorCount = 2;
            }
            else if (distanceTo(*anchors[0]) > distanceSq)
            {
                distanceSq = distanceTo(*anchors[0]);
                anchors[1] = &point;
            }
            else if (distanceTo(*anchors[1]) > distanceSq)
            {
                distanceSq = distanceTo(*anchors[1]);
                anchors[0] = &point;
            }
        }
    }
    finish();
    thread.InContactTest = 0;
    return touching;
}

void PxsPatchUnit::PrepareContact(PxsSolverRows& rows, float invDt, PxsContactPatch& patch, u32 g, u32 i, const PxcMat34& poseA, const PxcMat34& poseB)
{
    const PxsContactGroup& group = Groups[g];
    const PxcVec3& normal = group.Normal;
    PxsSolverRow& row = rows.Add(PXS_ROW_CONTACT, SolverBodyOf(GetBodyA()), SolverBodyOf(GetBodyB()));
    row.Patch = &patch;
    row.LinearA = normal;
    row.LinearB = normal;
    row.Bias = PxsHoldError(Manager->GetRestOffset() + group.Separations[i], 3.0f, "a contact", BodyNumber(GetBodyA()), BodyNumber(GetBodyB())) * invDt;
    row.AngularA = PxcCross(PxcSub(group.Points[i], poseA.p), normal);
    const PxcVec3 angularB = PxcCross(PxcSub(group.Points[i], poseB.p), normal);
    row.AngularB = {angularB.x, angularB.y, angularB.z, 0.0f};

    const auto turn = [](const PxsSolverBody& body, const PxcVec3& v) -> PxcVec3 {
        const auto& m = body.InvInertia;
        return {m[0][0] * v.x + (m[1][0] * v.y + m[2][0] * v.z), m[0][1] * v.x + (m[1][1] * v.y + m[2][1] * v.z),
                m[0][2] * v.x + (m[1][2] * v.y + m[2][2] * v.z)};
    };
    row.ResponseA = turn(*row.BodyA, row.AngularA);
    row.ResponseB = turn(*row.BodyB, angularB);
    const float lengthSq = PxcDot(normal, normal);
    const float mass = PxcDot(row.ResponseB, angularB) + row.BodyB->InvMass * lengthSq + (PxcDot(row.ResponseA, row.AngularA) + row.BodyA->InvMass * lengthSq);
    row.Response = mass == 0.0f ? 0.0f : 1.0f / mass;
    row.Friction = row.Response * 0.8f;
    row.Remaining = static_cast<u8>(group.Count - 1 - i);
    if (Manager->ReportsForce())
    {
        PxsContactForce& force = Forces[g].Contacts[i];
        force.Force = 0.0f;
        force.UseFirst = 0;
        row.Feedback = &force;
    }
    if (Manager->GetRestitution() > 0.0f)
    {
        const float velocity = row.GetRelativeVelocity();
        if (velocity < BounceThreshold)
        {
            row.Bias = 0.0f;
            row.BounceVelocity = -(Manager->GetRestitution() * velocity);
        }
    }
}

// two rows for each anchor, along the patch.
void PxsPatchUnit::PrepareFriction(PxsSolverRows& rows, float invDt, PxsContactPatch& patch, const PxcMat34& poseA, const PxcMat34& poseB)
{
    PxcVec3 tangents[2];
    PxcTangents(patch.Normal, tangents[0], tangents[1]);
    u32 remaining = patch.AnchorCount * 2u;
    for (u32 i = 0; i < patch.AnchorCount; ++i)
    {
        const PxcVec3 armB = poseB.Rotate(patch.Anchors[i].LocalB);
        const PxcVec3 pointB = PxcAdd(armB, poseB.p);
        const PxcVec3 delta = PxcSub(pointB, poseA.Transform(patch.Anchors[i].LocalA));
        // the point on b moved back along the patch to where a holds it.
        const PxcVec3 slid = PxcAddScaled(PxcAddScaled(pointB, tangents[0], -PxcDot(tangents[0], delta)), tangents[1], -PxcDot(tangents[1], delta));
        const PxcVec3 armA = PxcSub(slid, poseA.p);
        const PxcVec3 error = PxcSub(slid, pointB);
        for (const PxcVec3& tangent : tangents)
        {
            PxsSolverRow& row = rows.Add(PXS_ROW_FRICTION, SolverBodyOf(GetBodyA()), SolverBodyOf(GetBodyB()));
            row.Patch = &patch;
            row.Feedback = &patch;
            row.LinearA = tangent;
            row.LinearB = tangent;
            row.Bias = PxcDot(error, tangent) * invDt;
            row.Friction = Manager->GetStaticFriction();
            row.AngularA = armA;
            row.AngularB = {armB.x, armB.y, armB.z, Manager->GetDynamicFriction()};
            row.Remaining = static_cast<u8>(--remaining);
        }
    }
}

// 82a82978
void PxsPatchUnit::PrepareRows(PxsSolverRows& rows, float dt, const PxcCachedPose& poseA, const PxcCachedPose& poseB)
{
    if (Manager->ReportsForce())
    {
        Forces.Resize(Groups.GetSize());
        Manager->SetFlag(PXS_CM_HAS_FORCES);
    }
    const float invDt = 1.0f / dt;
    for (u32 p = 0; p < Patches.GetSize(); ++p)
    {
        PxsContactPatch& patch = Patches[p];
        if (patch.State != PXS_PATCH_TOUCHED)
        {
            patch.State = PXS_PATCH_LOST;
            continue;
        }
        patch.State = PXS_PATCH_KEPT;
        for (const PxsContactGroup* group = patch.Contacts; group; group = group->Next)
        {
            for (u32 i = 0; i < group->Count; ++i)
                PrepareContact(rows, invDt, patch, static_cast<u32>(group - Groups.Begin()), i, poseA.Body, poseB.Body);
        }
        if (Manager->GetStaticFriction() > 0.0f || Manager->GetDynamicFriction() > 0.0f)
            PrepareFriction(rows, invDt, patch, poseA.Body, poseB.Body);
    }
}

// 82a81370
void PxsPatchUnit::GetContacts(PxdHandle* handles)
{
    if (Views.GetSize())
    {
        for (u32 i = 0; i < Views.GetSize(); ++i)
            handles[i] = Views[i]->GetHandle();
        return;
    }
    u32 index = 0;
    for (u32 g = 0; g < Groups.GetSize(); ++g)
    {
        for (u32 i = 0; i < Groups[g].Count; ++i, ++index)
        {
            const PxdHandle handle = Manager->GetContext()->GetDynamics().AddContact(Manager, index);
            Views.PushBack(new (PXC_ALLOC(sizeof(View))) View(*this, handle, g, i));
            handles[index] = handle;
        }
    }
}

// 82a80f40
PxsContactView* PxsPatchUnit::GetContact(u32 index)
{
    return Views[index];
}
