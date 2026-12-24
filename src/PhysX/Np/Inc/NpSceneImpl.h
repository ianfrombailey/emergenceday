// the api scene: checks, locks, time steps and the debugger around a simulation scene.
#pragma once

#include "Actor.h"
#include "ContactCore.h"
#include "NpDefaultScheduler.h"
#include "NpScene.h"
#include "NxDebugRenderable.h"
#include "NxScene.h"

#include <atomic>
#include <deque>
#include <memory>

class JointSim;
class Actor;
class NpActorImpl;
class SweepCache;
class Scene;
struct JointBreakEvent;

class NpSceneImpl final : public NxScene, public NpScene, private ContactPointCallback
{
public:
    NpSceneImpl();                                                  // 82961250
    virtual ~NpSceneImpl();                                         // 829619e8
    NpSceneImpl(const NpSceneImpl&) = delete;
    NpSceneImpl& operator=(const NpSceneImpl&) = delete;

    void AttachCore(Scene* core);                                   // 82958920
    void LoadFromDesc(const NxSceneDesc& desc);                     // 82964920
    // the own one when the game gives none.
    NxUserScheduler* SelectScheduler(NxUserScheduler* custom) { return custom ? custom : &Scheduler; }
    // the steps of one simulate call.
    void RunSimulation();                                           // 8295a748

    bool saveToDesc(NxSceneDesc& desc) const override;
    bool isHardware() const override;
    u32 getSimType() const override;
    void setGravity(const NxVec3& gravity) override;
    void getGravity(NxVec3& gravity) const override;
    NxActor* createActor(const NxActorDesc& desc) override;
    void releaseActor(NxActor& actor) override;
    NxJoint* createJoint(const NxJointDesc& desc) override;
    void releaseJoint(NxJoint& joint) override;
    NxSpringAndDamperEffector* createSpringAndDamperEffector(const NxSpringAndDamperEffectorDesc& desc) override;
    void releaseEffector(NxSpringAndDamperEffector& effector) override;
    NxMaterial* createMaterial(const NxMaterialDesc& desc) override;
    void releaseMaterial(NxMaterial& material) override;
    void setActorPairFlags(NxActor& actorA, NxActor& actorB, u32 flags) override;
    u32 getActorPairFlags(NxActor& actorA, NxActor& actorB) const override;
    void setShapePairFlags(NxShape& shapeA, NxShape& shapeB, u32 flags) override;
    u32 getShapePairFlags(NxShape& shapeA, NxShape& shapeB) const override;
    u32 getNbPairs() const override;
    u32 getPairFlagArray(NxPairFlag* pairs, u32 count) const override;
    void setGroupCollisionFlag(u16 group1, u16 group2, bool enable) override;
    bool getGroupCollisionFlag(u16 group1, u16 group2) const override;
    void setActorGroupPairFlags(u16 group1, u16 group2, u32 flags) override;
    u32 getActorGroupPairFlags(u16 group1, u16 group2) const override;
    void setFilterOps(NxFilterOp op0, NxFilterOp op1, NxFilterOp op2) override;
    void setFilterBool(bool flag) override;
    void setFilterConstant0(const NxGroupsMask& mask) override;
    void setFilterConstant1(const NxGroupsMask& mask) override;
    u32 getNbActors() const override { return Actors.Size(); }      // 8295bb68
    NxActor** getActors() override { return Actors.begin(); }
    const NxActiveTransform* getActiveTransforms(u32& count) const override;
    u32 getNbStaticShapes() const override;
    u32 getNbDynamicShapes() const override;
    u32 getTotalNbShapes() const override;
    u32 getNbJoints() const override;
    void resetJointIterator() override;
    NxJoint* getNextJoint() override;
    u32 getNbEffectors() const override;
    void resetEffectorIterator() override;
    NxSpringAndDamperEffector* getNextEffector() override;
    u32 getBoundForIslandSize(NxActor& actor) override;
    u32 getIslandArrayFromActor(NxActor& actor, NxActor** buffer, u32 bufferSize, u32& userIterator) override;
    u32 getNbMaterials() const override { return MaterialCount; }   // 8295a9d0
    u32 getMaterialArray(NxMaterial** buffer, u32 bufferSize, u32& userIterator) override;
    u16 getHighestMaterialIndex() const override;
    NxMaterial* getMaterialFromIndex(u16 index) override;
    void flushStream() override {}                                  // 82959838
    void setTiming(NxReal maxTimestep, u32 maxIter, NxTimeStepMethod method) override;
    void getTiming(NxReal& maxTimestep, u32& maxIter, NxTimeStepMethod& method, u32* numSubSteps) const override;
    const NxDebugRenderable* getDebugRenderable() override;
    NxPhysicsSDK& getPhysicsSDK() override;
    void getStats(NxSceneStats& stats) const override;
    void getLimits(NxSceneLimits& limits) const override;
    void setUserNotify(NxUserNotify* callback) override;
    void setUserContactModify(NxUserContactModify* callback) override;
    NxUserNotify* getUserNotify() const override { return Desc.userNotify; }
    NxUserContactModify* getUserContactModify() const override { return Desc.userContactModify; }
    void setUserTriggerReport(NxUserTriggerReport* callback) override;
    NxUserTriggerReport* getUserTriggerReport() const override { return Desc.userTriggerReport; }  // 82959d58
    void setUserContactReport(NxUserContactReport* callback) override;
    NxUserContactReport* getUserContactReport() const override { return Desc.userContactReport; }

    bool raycastAnyBounds(const NxRay& ray, NxShapesType type, u32 groups, NxReal maxDist, const NxGroupsMask* mask) const override;
    bool raycastAnyShape(const NxRay& ray, NxShapesType type, u32 groups, NxReal maxDist, const NxGroupsMask* mask,
                         NxShape** cache) const override;
    u32 raycastAllBounds(const NxRay& ray, NxUserRaycastReport& report, NxShapesType type, u32 groups, NxReal maxDist, u32 hintFlags,
                         const NxGroupsMask* mask) const override;
    u32 raycastAllShapes(const NxRay& ray, NxUserRaycastReport& report, NxShapesType type, u32 groups, NxReal maxDist, u32 hintFlags,
                         const NxGroupsMask* mask) const override;
    NxShape* raycastClosestBounds(const NxRay& ray, NxShapesType type, NxRaycastHit& hit, u32 groups, NxReal maxDist, u32 hintFlags,
                                  const NxGroupsMask* mask) const override;
    NxShape* raycastClosestShape(const NxRay& ray, NxShapesType type, NxRaycastHit& hit, u32 groups, NxReal maxDist, u32 hintFlags,
                                 const NxGroupsMask* mask, NxShape** cache) const override;
    u32 overlapSphereShapes(const NxSphere& sphere, NxShapesType type, u32 count, NxShape** shapes, NxUserEntityReport<NxShape*>* callback,
                            u32 groups, const NxGroupsMask* mask, bool accurate) override;
    u32 overlapAABBShapes(const NxBounds3& bounds, NxShapesType type, u32 count, NxShape** shapes, NxUserEntityReport<NxShape*>* callback,
                          u32 groups, const NxGroupsMask* mask, bool accurate) override;
    u32 overlapOBBShapes(const NxBox& box, NxShapesType type, u32 count, NxShape** shapes, NxUserEntityReport<NxShape*>* callback,
                         u32 groups, const NxGroupsMask* mask, bool accurate) override;
    u32 overlapCapsuleShapes(const NxCapsule& capsule, NxShapesType type, u32 count, NxShape** shapes, NxUserEntityReport<NxShape*>* callback,
                             u32 groups, const NxGroupsMask* mask, bool accurate) override;
    NxSweepCache* createSweepCache() override;
    void releaseSweepCache(NxSweepCache* cache) override;
    u32 linearOBBSweep(const NxBox& box, const NxVec3& motion, u32 flags, void* userData, u32 count, NxSweepQueryHit* hits,
                       NxUserEntityReport<NxSweepQueryHit>* callback, u32 groups, const NxGroupsMask* mask) override;
    u32 linearCapsuleSweep(const NxCapsule& capsule, const NxVec3& motion, u32 flags, void* userData, u32 count, NxSweepQueryHit* hits,
                           NxUserEntityReport<NxSweepQueryHit>* callback, u32 groups, const NxGroupsMask* mask) override;
    u32 cullShapes(u32 planeCount, const NxPlane* planes, NxShapesType type, u32 count, NxShape** shapes,
                   NxUserEntityReport<NxShape*>* callback, u32 groups, const NxGroupsMask* mask) override;
    bool checkOverlapSphere(const NxSphere& sphere, NxShapesType type, u32 groups, const NxGroupsMask* mask) override;
    bool checkOverlapAABB(const NxBounds3& bounds, NxShapesType type, u32 groups, const NxGroupsMask* mask) override;
    bool checkOverlapOBB(const NxBox& box, NxShapesType type, u32 groups, const NxGroupsMask* mask) override;
    bool checkOverlapCapsule(const NxCapsule& capsule, NxShapesType type, u32 groups, const NxGroupsMask* mask) override;

    NxCloth* createCloth(const NxClothDesc& desc) override;
    void releaseCloth(NxCloth& cloth) override;
    u32 getNbCloths() const override { return Cloths.Size(); }      // 8295bf10
    NxCloth** getCloths() override { return Cloths.begin(); }

    bool isWritable() override;
    void simulate(NxReal elapsedTime) override;
    bool checkResults(u32 status, bool block) override;
    bool fetchResults(u32 status, bool block, u32* errorState) override;
    void flushCaches() override { TimeLeft = 0.0f; }                // 8295ac40
    const void* readProfileData(bool clear) override;
    u32 pollForWork(u32 waitType) override;
    void resetPollForWork() override;
    u32 pollForBackgroundWork(u32 waitType) override;
    void shutdownWorkerThreads() override;
    void lockQueries() override;
    void unlockQueries() override;
    // 8295a168: the corners of the mesh triangles in the box.
    void CollectMeshTriangles(const NxBounds3& bounds, CoreArray<NxVec3>& corners);

private:
    // the simulation scene as the api actors see it.
    class CoreBridge final : public SceneCore
    {
    public:
        explicit CoreBridge(NpSceneImpl& scene) : Owner(scene) {}
        NpScene* GetNpScene() const override { return &Owner; }
        Shape* CreateShape(const ShapeCoreDesc& desc) override;
        BodyCore* CreateBody(const BodyCoreDesc& desc) override;
        void UseMaterial(u16 material) override;

    private:
        NpSceneImpl& Owner;
    };

    // the object counts, which the debugger shows.
    class Counter
    {
    public:
        void Increase(NpSceneImpl& scene, const char* name, const char* maximumName);
        void Decrease(NpSceneImpl& scene, const char* name);

        NxSceneStatistic Value;
    };

    template<class Body>
    void Locked(const char* function, int line, const Body& body);
    void Increase(Counter& counter, const char* name, const char* maximumName);
    void CreateDebuggerObjects();
    void CreatePlane(const NxVec3& normal, NxReal d);
    void CreateWorkerThreads(u32 count, u32 backgroundCount);       // 829644c0
    void StartSimulationThread();                                   // 8295b2a0
    void StopSimulationThread();                                    // 8295b358
    void StopWorkerThreads();                                       // 82961100
    void HandleJointBreak(const JointBreakEvent& event);            // 8295a560
    void ReportActivityChanges();                                   // 82960850
    void WriteFrameToDebugger();
    void WriteWheelContact(NxShape& shape);
    void UpdatePickedActor();
    void PickActor(NxActor* actor, const NxVec3& point);
    void WriteContacts();
    void OnContactPoints(const ContactPointReport* points, u32 count) override;     // 829622e0
    void OnTriggers(const TriggerReport* triggers, u32 count) override;             // 8295a690
    void WriteShapeBounds(NxActor& actor);
    void Visualize();                                               // 8295bb80
    void WriteMaterialCount(bool create = false);
    virtual void WriteProfile(const NxProfileData& data);           // 82962930

    Counter ActorCounter;                               // 18
    Counter DynamicActorCounter;                        // 20
    Counter JointCounter;                               // 28
    NxArray<NxActor*> Actors;                           // 38
    JointSim* NextJoint = nullptr;                      // 4c
    class Effector* NextEffector = nullptr;             // 50
    NxDebugRenderable Drawing;                          // 54
    NxArray<NxCloth*> Cloths;                           // a8
    std::unique_ptr<Scene> Core;                        // bc
    CoreBridge Bridge{*this};
    NpEvent SimulationDone;                             // c0
    NpEvent SimulationStart;                            // c4
    std::unique_ptr<NpThread> SimulationThread;         // c8
    NpDefaultScheduler Scheduler;                       // cc
    NxArray<NpThread*> WorkerThreads;                   // 120
    NxArray<NpThread*> BackgroundThreads;               // 134
    bool Simulating = false;                            // 148
    s32 MaterialCount = 1;                              // 14c
    u32 SubStepCount = 0;                               // 154
    NxReal TimeLeft = 0.0f;                             // 170: what was too short for a step
    NxReal ElapsedTime = 0.0f;                          // 174
    NxSceneDesc Desc;                                   // 17c
    NxSceneLimits Limits;                               // 1e8
    bool HasLimits = false;                             // 1fc
    NxActor* PickedActor = nullptr;                     // 200
    NxActor* PickAnchor = nullptr;                      // 204
    NxJoint* PickJoint = nullptr;                       // 208
    // the debugger knows a contact by the address of its entry, so the entries stay in place.
    struct ContactEntry
    {
        NpShape* Shapes[2] = {};
    };
    std::deque<ContactEntry> ContactEntries;            // 20c: blocks of 1024
    NxArray<const char*> ProfileZones;                  // 210: the ones the debugger has
    u32 ContactCount = 0;                               // 220
    std::unique_ptr<NpSceneLock> OwnLock, OwnSecondLock;
};

// sweeps every shape of the actor, which is in this scene. the count, the hits and the report are those of a scene's sweep. 8296dff0
u32 SweepActor(Scene& scene, const Actor& actor, const NxVec3& motion, u32 flags, void* userData, u32 count, NxSweepQueryHit* hits,
               NxUserEntityReport<NxSweepQueryHit>* callback, SweepCache* cache);
