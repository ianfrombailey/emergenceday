// public interface of a scene and of the sdk, functions in the order of the console vtables.
#pragma once

#include "NxBoxUtil.h"
#include "NxFoundation.h"
#include "NxJointDescs.h"
#include "NxMaterial.h"
#include "NxMeshes.h"
#include "NxParameters.h"

class NpCCDSkeleton;
class NxActor;
class NxCloth;
class NxClothMesh;
class NxDebugRenderable;
class NxFoundationSDK;
class NxJoint;
class NxPhysicsSDK;
class NxShape;
class NxSpringAndDamperEffector;
class NxStream;
class NxUserContactModify;
class NxUserContactReport;
class NxUserScheduler;
struct NxActorDesc;
struct NxClothDesc;
struct NxGroupsMask;
struct NxHeightFieldDesc;
struct NxRaycastHit;
struct NxSpringAndDamperEffectorDesc;
struct NxBox;

// keeps the shapes near a box for the next sweeps.
class NxSweepCache
{
public:
    virtual ~NxSweepCache() = default;
    virtual void setVolume(const NxBox& box) = 0;
};

// gets what a query finds, in blocks. false ends the query.
template<class T>
class NxUserEntityReport
{
public:
    virtual bool onEvent(u32 count, T* entities) = 0;

protected:
    ~NxUserEntityReport() = default;
};

enum NxShapesType : u32
{
    NX_STATIC_SHAPES = 1,
    NX_DYNAMIC_SHAPES = 2,
    NX_ALL_SHAPES = 3,
};

enum NxTimeStepMethod : u32
{
    NX_TIMESTEP_FIXED = 0,
    NX_TIMESTEP_VARIABLE = 1,
};

enum NxSimulationType : u32
{
    NX_SIMULATION_SW = 0,
    NX_SIMULATION_HW = 1,
};

enum NxSceneFlags : u32
{
    NX_SF_DISABLE_SSE = 0x1,
    NX_SF_DISABLE_COLLISIONS = 0x2,
    NX_SF_SIMULATE_SEPARATE_THREAD = 0x4,
    NX_SF_ENABLE_ACTIVETRANSFORMS = 0x10,
    NX_SF_DISABLE_SCENE_MUTEX = 0x40,
};

enum NxSimulationStatus : u32
{
    NX_RIGID_BODY_FINISHED = 1,
};

enum NxFilterOp : u32
{
    NX_FILTEROP_AND = 0,
    NX_FILTEROP_OR = 1,
    NX_FILTEROP_XOR = 2,
    NX_FILTEROP_NAND = 3,
    NX_FILTEROP_NOR = 4,
    NX_FILTEROP_NXOR = 5,
    NX_FILTEROP_SWAP_AND = 6,
};

enum NxSweepFlags : u32
{
    NX_SF_STATICS = 1,
    NX_SF_DYNAMICS = 2,
    NX_SF_ASYNC = 4,
    NX_SF_ALL_HITS = 8,
};

struct NxSweepQueryHit
{
    NxReal t = 0.0f;                        // 00
    NxShape* hitShape = nullptr;            // 04
    NxShape* sweepShape = nullptr;          // 08
    void* userData = nullptr;               // 0c
    u32 internalFaceID = 0;                 // 10
    u32 faceID = 0;                         // 14
    NxVec3 point;                           // 18
    NxVec3 normal;                          // 24
};

// what a scene is made with.
struct NxSceneLimits
{
    u32 maxNbActors = 0;
    u32 maxNbBodies = 0;
    u32 maxNbStaticShapes = 0;
    u32 maxNbDynamicShapes = 0;
    u32 maxNbJoints = 0;
};

// a number now and the largest that it was.
struct NxSceneStatistic
{
    s32 current = 0;
    s32 maximum = 0;
};

struct NxSceneStats
{
    NxSceneStatistic contacts;                                  // 00
    NxSceneStatistic pairs;                                     // 08
    NxSceneStatistic awakeActors;                               // 10
    NxSceneStatistic solverStatistics[2];                       // 18
    NxSceneStatistic actors;                                    // 28
    NxSceneStatistic dynamicActors;                             // 30
    NxSceneStatistic staticShapes;                              // 38
    NxSceneStatistic dynamicShapes;                             // 40
    NxSceneStatistic joints;                                    // 48
};

// the flags of two actors or shapes that the game set.
struct NxPairFlag
{
    // the bit in flags that tells that the objects are actors.
    static constexpr u32 IS_ACTOR_PAIR = 0x80000000;

    void* objects[2];                                           // 00
    u32 flags;                                                  // 08
};

// where an active actor is after the step, for the api.
struct NxActiveTransform
{
    NxActor* actor;                                             // 00
    void* userData;                                             // 04
    NxMat34 actor2World;                                        // 08
};

class NxUserRaycastReport
{
public:
    virtual bool onHit(const NxRaycastHit& hit) = 0;

protected:
    ~NxUserRaycastReport() = default;
};

class NxUserTriggerReport
{
public:
    virtual void onTrigger(NxShape& triggerShape, NxShape& otherShape, u32 status) = 0;

protected:
    ~NxUserTriggerReport() = default;
};

class NxUserNotify
{
public:
    // true deletes the joint.
    virtual bool onJointBreak(NxReal breakingForce, NxJoint& joint) = 0;
    virtual void onWake(NxActor** actors, u32 count) = 0;
    virtual void onSleep(NxActor** actors, u32 count) = 0;

protected:
    ~NxUserNotify() = default;
};

class NxUserTask
{
public:
    virtual void execute() = 0;                                 // 04

protected:
    ~NxUserTask() = default;
};

// runs the tasks of a scene on the threads of the game.
class NxUserScheduler
{
public:
    virtual void addTask(NxUserTask* task) = 0;                 // 00
    virtual void addBackgroundTask(NxUserTask* task) = 0;       // 04
    virtual void waitTasksComplete() = 0;                       // 08

protected:
    ~NxUserScheduler() = default;
};

struct NxSceneDesc
{
    NxVec3 gravity;                                             // 00
    NxUserNotify* userNotify = nullptr;                         // 0c
    NxUserContactModify* userContactModify = nullptr;           // 10
    NxUserTriggerReport* userTriggerReport = nullptr;           // 14
    NxUserContactReport* userContactReport = nullptr;           // 18
    NxReal maxTimestep = 1.0f / 60.0f;                          // 1c
    u32 maxIter = 8;                                            // 20
    NxTimeStepMethod timeStepMethod = NX_TIMESTEP_FIXED;        // 24
    NxBounds3* maxBounds = nullptr;                             // 28
    NxSceneLimits* limits = nullptr;                            // 2c
    NxSimulationType simType = NX_SIMULATION_SW;                // 30
    u32 groundPlane = 0;                                        // 34
    u32 boundsPlanes = 0;                                       // 38
    u32 flags = NX_SF_SIMULATE_SEPARATE_THREAD | NX_SF_DISABLE_SCENE_MUTEX;     // 3c
    u32 internalThreadCount = 0;                                // 40
    u32 backgroundThreadCount = 0;                              // 44
    NxUserScheduler* customScheduler = nullptr;                 // 48
    u32 threadMask = 0x55555554;                                // 4c
    u32 backgroundThreadMask = 0x55555554;                      // 50
    u32 simThreadStackSize = 0;                                 // 54
    u32 simThreadPriority = 1;                                  // 58: the console ignores the priorities
    u32 workerThreadStackSize = 0;                              // 5c
    u32 workerThreadPriority = 1;                               // 60
    u32 reserved = 0;                                           // 64: only 0 and 1 are valid, nothing reads it
    void* userData = nullptr;                                   // 68

    bool isValid() const;
};

// what one named piece of the code has cost.
struct NxProfileZone
{
    const char* name;                                   // 00
    NxU32 callCount;                                    // 04
    NxU32 hierTime;                                     // 08: in cycles, with the zones inside of it
    NxU32 selfTime;                                     // 0c
    NxU32 recursionLevel;                               // 10
    NxReal percent;                                     // 14
};

struct NxProfileData
{
    NxU32 nbZones;
    NxProfileZone* profileZones;
};

class NxScene
{
public:
    virtual bool saveToDesc(NxSceneDesc& desc) const = 0;                                                   // 04
    virtual bool isHardware() const = 0;                                                                    // 08
    virtual u32 getSimType() const = 0;                                                                     // 0c
    virtual void setGravity(const NxVec3& gravity) = 0;                                                     // 10
    virtual void getGravity(NxVec3& gravity) const = 0;                                                     // 14
    virtual NxActor* createActor(const NxActorDesc& desc) = 0;                                              // 18
    virtual void releaseActor(NxActor& actor) = 0;                                                          // 1c
    virtual NxJoint* createJoint(const NxJointDesc& desc) = 0;                                              // 20
    virtual void releaseJoint(NxJoint& joint) = 0;                                                          // 24
    virtual NxSpringAndDamperEffector* createSpringAndDamperEffector(const NxSpringAndDamperEffectorDesc& desc) = 0; // 28
    virtual void releaseEffector(NxSpringAndDamperEffector& effector) = 0;                                  // 2c
    virtual NxMaterial* createMaterial(const NxMaterialDesc& desc) = 0;                                     // 30
    virtual void releaseMaterial(NxMaterial& material) = 0;                                                 // 34
    virtual void setActorPairFlags(NxActor& actorA, NxActor& actorB, u32 flags) = 0;                        // 38
    virtual u32 getActorPairFlags(NxActor& actorA, NxActor& actorB) const = 0;                              // 3c
    virtual void setShapePairFlags(NxShape& shapeA, NxShape& shapeB, u32 flags) = 0;                        // 40
    virtual u32 getShapePairFlags(NxShape& shapeA, NxShape& shapeB) const = 0;                              // 44
    virtual u32 getNbPairs() const = 0;                                                                     // 48
    virtual u32 getPairFlagArray(NxPairFlag* pairs, u32 count) const = 0;                                   // 4c
    virtual void setGroupCollisionFlag(u16 group1, u16 group2, bool enable) = 0;                            // 50
    virtual bool getGroupCollisionFlag(u16 group1, u16 group2) const = 0;                                   // 54
    virtual void setActorGroupPairFlags(u16 group1, u16 group2, u32 flags) = 0;                             // 58
    virtual u32 getActorGroupPairFlags(u16 group1, u16 group2) const = 0;                                   // 5c
    virtual void setFilterOps(NxFilterOp op0, NxFilterOp op1, NxFilterOp op2) = 0;                          // 60
    virtual void setFilterBool(bool flag) = 0;                                                              // 64
    virtual void setFilterConstant0(const NxGroupsMask& mask) = 0;                                          // 68
    virtual void setFilterConstant1(const NxGroupsMask& mask) = 0;                                          // 6c
    virtual u32 getNbActors() const = 0;                                                                    // 70
    virtual NxActor** getActors() = 0;                                                                      // 74
    // of the last step, when the scene has the flag for them.
    virtual const NxActiveTransform* getActiveTransforms(u32& count) const = 0;                             // 78
    virtual u32 getNbStaticShapes() const = 0;                                                              // 7c
    virtual u32 getNbDynamicShapes() const = 0;                                                             // 80
    virtual u32 getTotalNbShapes() const = 0;                                                               // 84
    virtual u32 getNbJoints() const = 0;                                                                    // 88
    virtual void resetJointIterator() = 0;                                                                  // 8c
    virtual NxJoint* getNextJoint() = 0;                                                                    // 90
    virtual u32 getNbEffectors() const = 0;                                                                 // 94
    virtual void resetEffectorIterator() = 0;                                                               // 98
    virtual NxSpringAndDamperEffector* getNextEffector() = 0;                                               // 9c
    virtual u32 getBoundForIslandSize(NxActor& actor) = 0;                                                  // a0
    virtual u32 getIslandArrayFromActor(NxActor& actor, NxActor** buffer, u32 bufferSize, u32& userIterator) = 0;   // a4
    virtual u32 getNbMaterials() const = 0;                                                                 // a8
    virtual u32 getMaterialArray(NxMaterial** buffer, u32 bufferSize, u32& userIterator) = 0;               // ac
    virtual u16 getHighestMaterialIndex() const = 0;                                                        // b0
    virtual NxMaterial* getMaterialFromIndex(u16 index) = 0;                                                // b4
    virtual void flushStream() = 0;                                                                         // b8
    virtual void setTiming(NxReal maxTimestep = 1.0f / 60.0f, u32 maxIter = 8, NxTimeStepMethod method = NX_TIMESTEP_FIXED) = 0;    // bc
    virtual void getTiming(NxReal& maxTimestep, u32& maxIter, NxTimeStepMethod& method, u32* numSubSteps = nullptr) const = 0;      // c0
    virtual const NxDebugRenderable* getDebugRenderable() = 0;                                              // c4
    virtual NxPhysicsSDK& getPhysicsSDK() = 0;                                                              // c8
    virtual void getStats(NxSceneStats& stats) const = 0;                                                   // cc
    virtual void getLimits(NxSceneLimits& limits) const = 0;                                                // d0
    virtual void setUserNotify(NxUserNotify* callback) = 0;                                                 // d4
    virtual void setUserContactModify(NxUserContactModify* callback) = 0;                                   // d8
    virtual NxUserNotify* getUserNotify() const = 0;                                                        // dc
    virtual NxUserContactModify* getUserContactModify() const = 0;                                          // e0
    virtual void setUserTriggerReport(NxUserTriggerReport* callback) = 0;                                   // e4
    virtual NxUserTriggerReport* getUserTriggerReport() const = 0;                                          // e8
    virtual void setUserContactReport(NxUserContactReport* callback) = 0;                                   // ec
    virtual NxUserContactReport* getUserContactReport() const = 0;                                          // f0

    virtual bool raycastAnyBounds(const NxRay& ray, NxShapesType type, u32 groups = 0xffffffff, NxReal maxDist = NX_MAX_REAL,
                                  const NxGroupsMask* mask = nullptr) const = 0;                            // f4
    virtual bool raycastAnyShape(const NxRay& ray, NxShapesType type, u32 groups = 0xffffffff, NxReal maxDist = NX_MAX_REAL,
                                 const NxGroupsMask* mask = nullptr, NxShape** cache = nullptr) const = 0;  // f8
    virtual u32 raycastAllBounds(const NxRay& ray, NxUserRaycastReport& report, NxShapesType type, u32 groups = 0xffffffff,
                                 NxReal maxDist = NX_MAX_REAL, u32 hintFlags = 0xffffffff, const NxGroupsMask* mask = nullptr) const = 0;    // fc
    virtual u32 raycastAllShapes(const NxRay& ray, NxUserRaycastReport& report, NxShapesType type, u32 groups = 0xffffffff,
                                 NxReal maxDist = NX_MAX_REAL, u32 hintFlags = 0xffffffff, const NxGroupsMask* mask = nullptr) const = 0;    // 100
    virtual NxShape* raycastClosestBounds(const NxRay& ray, NxShapesType type, NxRaycastHit& hit, u32 groups = 0xffffffff,
                                          NxReal maxDist = NX_MAX_REAL, u32 hintFlags = 0xffffffff,
                                          const NxGroupsMask* mask = nullptr) const = 0;                    // 104
    virtual NxShape* raycastClosestShape(const NxRay& ray, NxShapesType type, NxRaycastHit& hit, u32 groups = 0xffffffff,
                                         NxReal maxDist = NX_MAX_REAL, u32 hintFlags = 0xffffffff, const NxGroupsMask* mask = nullptr,
                                         NxShape** cache = nullptr) const = 0;                              // 108
    virtual u32 overlapSphereShapes(const NxSphere& sphere, NxShapesType type, u32 count, NxShape** shapes,
                                    NxUserEntityReport<NxShape*>* callback, u32 groups = 0xffffffff, const NxGroupsMask* mask = nullptr,
                                    bool accurate = false) = 0;                                             // 10c
    virtual u32 overlapAABBShapes(const NxBounds3& bounds, NxShapesType type, u32 count, NxShape** shapes,
                                  NxUserEntityReport<NxShape*>* callback, u32 groups = 0xffffffff, const NxGroupsMask* mask = nullptr,
                                  bool accurate = false) = 0;                                               // 110
    virtual u32 overlapOBBShapes(const NxBox& box, NxShapesType type, u32 count, NxShape** shapes, NxUserEntityReport<NxShape*>* callback,
                                 u32 groups = 0xffffffff, const NxGroupsMask* mask = nullptr, bool accurate = false) = 0;    // 114
    virtual u32 overlapCapsuleShapes(const NxCapsule& capsule, NxShapesType type, u32 count, NxShape** shapes,
                                     NxUserEntityReport<NxShape*>* callback, u32 groups = 0xffffffff, const NxGroupsMask* mask = nullptr,
                                     bool accurate = false) = 0;                                            // 118
    virtual NxSweepCache* createSweepCache() = 0;                                                           // 11c
    virtual void releaseSweepCache(NxSweepCache* cache) = 0;                                                // 120
    virtual u32 linearOBBSweep(const NxBox& box, const NxVec3& motion, u32 flags, void* userData, u32 count, NxSweepQueryHit* hits,
                               NxUserEntityReport<NxSweepQueryHit>* callback, u32 groups = 0xffffffff,
                               const NxGroupsMask* mask = nullptr) = 0;                                     // 124
    virtual u32 linearCapsuleSweep(const NxCapsule& capsule, const NxVec3& motion, u32 flags, void* userData, u32 count,
                                   NxSweepQueryHit* hits, NxUserEntityReport<NxSweepQueryHit>* callback, u32 groups = 0xffffffff,
                                   const NxGroupsMask* mask = nullptr) = 0;                                 // 128
    virtual u32 cullShapes(u32 planeCount, const NxPlane* planes, NxShapesType type, u32 count, NxShape** shapes,
                           NxUserEntityReport<NxShape*>* callback, u32 groups = 0xffffffff,
                           const NxGroupsMask* mask = nullptr) = 0;                                         // 12c
    virtual bool checkOverlapSphere(const NxSphere& sphere, NxShapesType type = NX_ALL_SHAPES, u32 groups = 0xffffffff,
                                    const NxGroupsMask* mask = nullptr) = 0;                                // 130
    virtual bool checkOverlapAABB(const NxBounds3& bounds, NxShapesType type = NX_ALL_SHAPES, u32 groups = 0xffffffff,
                                  const NxGroupsMask* mask = nullptr) = 0;                                  // 134
    virtual bool checkOverlapOBB(const NxBox& box, NxShapesType type = NX_ALL_SHAPES, u32 groups = 0xffffffff,
                                 const NxGroupsMask* mask = nullptr) = 0;                                   // 138
    virtual bool checkOverlapCapsule(const NxCapsule& capsule, NxShapesType type = NX_ALL_SHAPES, u32 groups = 0xffffffff,
                                     const NxGroupsMask* mask = nullptr) = 0;                               // 13c
    virtual NxCloth* createCloth(const NxClothDesc& desc) = 0;                                              // 140
    virtual void releaseCloth(NxCloth& cloth) = 0;                                                          // 144
    virtual u32 getNbCloths() const = 0;                                                                    // 148
    virtual NxCloth** getCloths() = 0;                                                                      // 14c
    virtual bool isWritable() = 0;                                                                          // 150
    virtual void simulate(NxReal elapsedTime) = 0;                                                          // 154
    virtual bool checkResults(u32 status, bool block = false) = 0;                                          // 158
    virtual bool fetchResults(u32 status, bool block = false, u32* errorState = nullptr) = 0;               // 15c
    virtual void flushCaches() = 0;                                                                         // 160
    virtual const void* readProfileData(bool clear) = 0;                                                    // 164
    virtual u32 pollForWork(u32 waitType) = 0;                                                              // 168
    virtual void resetPollForWork() = 0;                                                                    // 16c
    virtual u32 pollForBackgroundWork(u32 waitType) = 0;                                                    // 170
    virtual void shutdownWorkerThreads() = 0;                                                               // 174
    // keep the shapes in place for queries from an other thread.
    virtual void lockQueries() = 0;                                                                         // 178
    virtual void unlockQueries() = 0;                                                                       // 17c

    void* userData = nullptr;

protected:
    ~NxScene() = default;
};

struct NxSimpleTriangleMesh;

constexpr u32 NX_PHYSICS_SDK_VERSION = 0x02050000;

// the memory of the hardware.
struct NxPhysicsSDKDesc
{
    u32 hwPageSize = 0x10000;               // 00
    u32 hwPageMax = 0x100;                  // 04
    u32 hwConvexMax = 0x800;                // 08
};

class NxPhysicsSDK
{
public:
    virtual void release() = 0;                                             // 04
    virtual bool setParameter(NxParameter parameter, NxReal value) = 0;     // 08
    virtual NxReal getParameter(NxParameter parameter) const = 0;           // 0c
    virtual NxScene* createScene(const NxSceneDesc& desc) = 0;              // 10
    virtual void releaseScene(NxScene& scene) = 0;                          // 14
    virtual u32 getNbScenes() const = 0;                                    // 18
    virtual NxScene* getScene(u32 index) = 0;                               // 1c
    virtual NxTriangleMesh* createTriangleMesh(const NxStream& stream) = 0; // 20
    virtual void releaseTriangleMesh(NxTriangleMesh& mesh) = 0;             // 24
    virtual NxHeightField* createHeightField(const NxHeightFieldDesc& desc) = 0;    // 28
    virtual void releaseHeightField(NxHeightField& heightField) = 0;        // 2c
    virtual NpCCDSkeleton* createCCDSkeleton(const void* data, u32 size) = 0;   // 30
    virtual NpCCDSkeleton* createCCDSkeleton(const NxSimpleTriangleMesh& mesh) = 0; // 34
    virtual void releaseCCDSkeleton(NpCCDSkeleton& skeleton) = 0;           // 38
    virtual NxConvexMesh* createConvexMesh(const NxStream& stream) = 0;     // 3c
    virtual void releaseConvexMesh(NxConvexMesh& mesh) = 0;                 // 40
    virtual NxClothMesh* createClothMesh(NxStream& stream) = 0;             // 44
    virtual void releaseClothMesh(NxClothMesh& mesh) = 0;                   // 48
    virtual u32 getNbClothMeshes() const = 0;                               // 4c
    virtual NxClothMesh** getClothMeshes() = 0;                             // 50
    virtual u32 getInternalVersion(u32& apiRevision, u32& descRevision, u32& branchId) const = 0;   // 54
    virtual NxFoundationSDK& getFoundationSDK() const = 0;                  // 60
    // the console's quick loader reaches into the sdk's array for this.
    virtual void forgetConvexMesh(NxConvexMesh& mesh) = 0;

protected:
    ~NxPhysicsSDK() = default;
};

// 8293c5d0: null for an other version.
NxPhysicsSDK* NxCreatePhysicsSDK(u32 version, NxUserAllocator* allocator, NxUserOutputStream* output, const NxPhysicsSDKDesc& desc);
