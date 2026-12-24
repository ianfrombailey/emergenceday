// what a contact manager keeps for its pair: the contacts of the last test, the points that stay between steps, and the rows made from them.
// the patch unit has friction per patch, the point unit has friction in every contact and lets a user change it.
#pragma once

#include "PxcContact.h"
#include "PxcContactCache.h"
#include "PxsSolverRow.h"

// context << 26 | type << 20 | index.
using PxdHandle = u32;

class PxsAtom;
class PxsBody;
class PxsContactManager;

// the bodies of the island a thread solves, the last one is the world.
class PxsSolverBodies
{
public:
    PxsSolverBodies() = default;                    // 82a75ec0
    ~PxsSolverBodies() { PxcAlignedFree(Bodies); }  // 82a75ed8
    PxsSolverBodies(const PxsSolverBodies&) = delete;
    PxsSolverBodies& operator=(const PxsSolverBodies&) = delete;

    void Begin(u32 capacity);
    PxsSolverBody& Add();
    PxsSolverBody* Begin() { return Bodies; }
    u32 GetSize() const { return Size; }

private:
    u32 Size = 0;                     // 4
    u32 Capacity = 0;                 // 8
    PxsSolverBody* Bodies = nullptr;  // c
};

struct PxsThreadContext
{
    PxsThreadContext();

    void BeginStep();
    // world poses of both atoms, from the cache when they are in it.
    void GetPairPoses(const PxsAtom& atomA, const PxsAtom& atomB, const PxcCachedPose*& poseA, const PxcCachedPose*& poseB);

    PxcSListEntry Entry;              // 0
    PxcContactCache Cache;            // 10
    PxcCachedPose ScratchPose;        // 450
    u8 InContactTest = 0;             // 4cc
    PxcCache Poses;                   // 4d0
    PxsSolverBodies Bodies;           // 4d8
    PxsSolverRows Rows;               // 4e8
    PxcBitMap TouchChanges;           // 4fc
    u32 TouchFoundCount = 0;          // 504
    u32 TouchLostCount = 0;           // 508
};

// what the user sees of one contact. a contact of the patch unit can only be read.
class PxsContactView
{
public:
    explicit PxsContactView(PxdHandle handle) : Handle(handle) {}
    virtual ~PxsContactView() = default;
    PxdHandle GetHandle() const { return Handle; }

    virtual void Break() {}
    virtual void GetBodies(PxsBody*& a, PxsBody*& b) const = 0;
    virtual PxcTransform GetPoseA() const = 0;
    virtual void SetPoseA(const PxcTransform&) {}
    virtual PxcTransform GetPoseB() const = 0;
    virtual void SetPoseB(const PxcTransform&) {}
    virtual PxcVec3 GetLinearError() const = 0;
    virtual void SetLinearError(const PxcVec3&) {}
    virtual PxcVec3 GetAngularError() const = 0;
    virtual void SetAngularError(const PxcVec3&) {}
    virtual PxcVec3 GetForce() const = 0;
    virtual float GetMinForce() const = 0;
    virtual void SetMinForce(float) {}
    virtual float GetMaxForce() const = 0;
    virtual void SetMaxForce(float) {}
    virtual float GetStaticFriction1() const = 0;
    virtual void SetStaticFriction1(float) {}
    virtual float GetStaticFriction2() const = 0;
    virtual void SetStaticFriction2(float) {}
    virtual float GetDynamicFriction1() const = 0;
    virtual void SetDynamicFriction1(float) {}
    virtual float GetDynamicFriction2() const = 0;
    virtual void SetDynamicFriction2(float) {}
    virtual float GetRestitution() const = 0;
    virtual void SetRestitution(float) {}
    virtual u8 GetAnisotropic() const { return 0; }
    virtual void SetAnisotropic(u8) {}
    virtual bool ReportsForce() const = 0;
    virtual u32 GetFeatureA() const = 0;
    virtual u32 GetFeatureB() const = 0;

private:
    PxdHandle Handle;  // 8
};

class PxsWorkUnit : public PxcContactBuffer
{
public:
    explicit PxsWorkUnit(PxsContactManager* manager);
    virtual ~PxsWorkUnit() = default;

    virtual void Initialize();
    virtual void ClearViews() = 0;
    // runs the contact test and brings the kept points up to date.
    virtual bool Update(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache) = 0;
    virtual void PrepareRows(PxsSolverRows& rows, float dt, const PxcCachedPose& poseA, const PxcCachedPose& poseB) = 0;
    virtual u32 GetContactCount() const = 0;
    virtual void GetContacts(PxdHandle* handles) = 0;
    virtual PxsContactView* GetContact(u32 index) = 0;
    virtual void Reset() = 0;

    PxsContactManager& GetManager() const { return *Manager; }
    PxsBody* GetBodyA() const;
    PxsBody* GetBodyB() const;

protected:
    bool RunTest(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache, const PxcCachedPose*& poseA, const PxcCachedPose*& poseB);

    PxsContactManager* Manager;  // 4
    PxsAtom* AtomA = nullptr;    // 8
    PxsAtom* AtomB = nullptr;    // c
    float BounceThreshold;       // 10
    bool Swapped = false;        // 3c or 50, the test ran with atom b first
};

// contacts with the same normal, 80 bytes.
struct PxsContactGroup
{
    PxcVec3 Normal;         // 0
    PxsContactGroup* Next;  // c, in the patch
    u32 Count;              // 10
    PxcVec3 Points[4];      // 14
    float Separations[4];   // 44
    u32 FeaturesA[4];       // 54
    u32 FeaturesB[4];       // 64
};

enum PxsPatchState : u8
{
    PXS_PATCH_KEPT = 0,
    PXS_PATCH_TOUCHED = 1,
    PXS_PATCH_LOST = 2,
};

// contacts with nearly the same normal and up to two anchors friction holds on to. 60 bytes.
struct PxsContactPatch final : PxsRowFeedback
{
    struct Anchor
    {
        PxcVec3 LocalA;
        PxcVec3 LocalB;
    };

    Anchor Anchors[2] = {};              // 4
    PxcVec3 LocalNormalA = {};           // 34
    PxcVec3 LocalNormalB = {};           // 40
    PxcVec3 Normal = {};                 // 4c
    PxsContactGroup* Contacts = nullptr; // 58
    u8 AnchorCount = 0;                  // 5c
    u8 State = 0;                        // 5d
    u8 Slipping = 0;                     // 5e

    void Update(const PxsSolverRow& row) override;
    void SetAnchors(const PxcVec3* const* points, u32 count, const PxcMat34& poseA, const PxcMat34& poseB);
};

struct PxsContactForce final : PxsRowFeedback
{
    float Force = 0.0f;  // 4
    u8 UseFirst = 1;     // 8

    void Update(const PxsSolverRow& row) override;
};

struct PxsGroupForces
{
    PxsContactForce Contacts[6];
};

class PxsPatchUnit final : public PxsWorkUnit
{
public:
    explicit PxsPatchUnit(PxsContactManager* manager) : PxsWorkUnit(manager) {}
    ~PxsPatchUnit() override;

    void Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 featureA, u32 featureB) override;
    void Initialize() override;
    void ClearViews() override;
    bool Update(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache) override;
    void PrepareRows(PxsSolverRows& rows, float dt, const PxcCachedPose& poseA, const PxcCachedPose& poseB) override;
    u32 GetContactCount() const override { return ContactCount; }  // 829b2108
    void GetContacts(PxdHandle* handles) override;
    PxsContactView* GetContact(u32 index) override;
    void Reset() override;

private:
    class View;

    PxsContactPatch* FindPatch(const PxsContactGroup& group, const PxcMat34& poseA, const PxcMat34& poseB);
    bool StillHolds(PxsContactPatch& patch, const PxcMat34& poseA, const PxcMat34& poseB) const;
    void PrepareContact(PxsSolverRows& rows, float invDt, PxsContactPatch& patch, u32 group, u32 contact, const PxcMat34& poseA, const PxcMat34& poseB);
    void PrepareFriction(PxsSolverRows& rows, float invDt, PxsContactPatch& patch, const PxcMat34& poseA, const PxcMat34& poseB);

    PxcArray<PxsContactPatch> Patches;    // 14
    PxcArray<PxsContactGroup> Groups;     // 20
    u32 ContactCount = 0;                 // 2c
    PxcArray<PxsGroupForces> Forces;      // 30
    PxcArray<View*> Views;                // 40, by value on the console
};

// a contact as the shape test reports it, 24 bytes.
struct PxsRawContact
{
    PxcVec3 Point;     // 0
    PxcVec3 Normal;    // c
    float Separation;  // 18
    u32 FeatureA;      // 1c
    u32 FeatureB;      // 20
};

// a contact that stays while the bodies move little, 64 bytes.
struct PxsContactPoint
{
    PxcVec3 Point;         // 0
    PxcVec3 LocalA;        // c
    PxcVec3 LocalB;        // 18
    PxcVec3 LocalNormalA;  // 24
    PxcVec3 LocalNormalB;  // 30
    PxcVec3 Error;         // 3c, the separation and how far the points slid apart
    PxcQuat Frame;         // 48, its x axis is the normal
    u32 FeatureA;          // 58
    u32 FeatureB;          // 5c
    u8 Active;             // 60
    u8 Replaced;           // 61, a joint took its place
};

struct PxsJointForce final : PxsRowFeedback
{
    PxcVec3 Force = {};  // 4

    void Update(const PxsSolverRow& row) override;
};

// a contact the user changed, 80 bytes.
struct PxsContactJoint
{
    PxcTransform FrameA;            // 0
    PxcTransform FrameB;            // 1c
    PxcVec3 LinearError = {};       // 38
    PxcVec3 AngularError = {};      // 44
    float StaticFriction[2] = {};  // 50
    float DynamicFriction[2] = {};   // 58
    float Restitution = 0.0f;       // 60
    float MaxForce = 0.0f;          // 64
    float MinForce = 0.0f;          // 68
    u8 Anisotropic = 0;             // 6c
    u8 Broken = 0;                  // 6d
    PxsJointForce Force;            // 70
};

class PxsPointUnit final : public PxsWorkUnit
{
public:
    explicit PxsPointUnit(PxsContactManager* manager) : PxsWorkUnit(manager) {}
    ~PxsPointUnit() override;

    void Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 featureA, u32 featureB) override;
    void Initialize() override;
    void ClearViews() override;
    bool Update(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache) override;
    void PrepareRows(PxsSolverRows& rows, float dt, const PxcCachedPose& poseA, const PxcCachedPose& poseB) override;
    u32 GetContactCount() const override { return Points.GetSize(); }  // 82971280
    void GetContacts(PxdHandle* handles) override;
    PxsContactView* GetContact(u32 index) override;
    void Reset() override;

private:
    class View;

    void DropInactive();
    void Refresh(const PxcMat34& poseA, const PxcMat34& poseB);
    u32 AddJoint(PxsContactPoint& point);

    PxcArray<PxsContactPoint> Points;  // 14
    PxcArray<PxsRawContact> Raw;       // 20
    PxcArray<PxsJointForce> Forces;    // 2c
    PxcArray<PxsContactJoint> Joints;  // 38
    PxcArray<View*> Views;             // 44, by value on the console
};

// 82a8adc8: moves the kept points to where the new contacts are, or starts again when they do not match. offset is added to the separations.
void PxsMergeContacts(const PxcMat34& poseA, const PxcMat34& poseB, PxcArray<PxsContactPoint>& points, const PxcArray<PxsRawContact>& contacts, float distance,
                      float offset);
