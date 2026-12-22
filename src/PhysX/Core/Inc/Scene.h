// the parts of the simulation scene that the joints use. numbers are console offsets.
#pragma once

#include <atomic>

#include "BroadPhaseVolume.h"
#include "InteractionScene.h"
#include "Materials.h"
#include "NpScene.h"
#include "NpSceneLock.h"
#include "NxShapeDescs.h"
#include "PairFlags.h"
#include "PruningEngine.h"
#include "PxdConstraint.h"

class Body;
class BodyShape;
class ContactCore;
class ContactPair;
struct BodyCoreDesc;
struct ShapeCoreDesc;
class NxUserContactModify;
class ShapeSim;
class JointSim;
class NxActor;
class Effector;
class SpringAndDamperEffector;

constexpr u32 SCENE_SHAPES_CHANGED = 0x2;

class ClothManager
{
public:
    void OnShapeDeleted(ShapeSim* shape);               // 829b55d8
};

enum BroadPhaseFlag : u32
{
    BROAD_PHASE_BOXES_ONLY = 1,
};

struct JointBreakEvent : CoreObject
{
    JointBreakEvent* next = nullptr;                    // 00
    JointSim* joint = nullptr;                          // 04
    NxReal force = 0.0f;                                // 08
};

constexpr u32 MATERIAL_DELETED = 0x80000000;

struct MaterialRecord
{
    void* Unknown = nullptr;                            // 00
    NxMaterial Material;                                // 04
    u16 Index = 0;                                      // 34: the first one is the default and is never deleted
    u16 NextFree = 0;                                   // 36
};

// what the api tells about the flags of a pair, 8298d258 fills it.
struct ShapePairFlag
{
    ShapeSim* Shapes[2];                                // 00
    u32 Flags;                                          // 08: the top bit stands for a compound
};

// a number of the scene statistics with the largest value it had.
struct SceneStatistic
{
    void Increase()
    {
        const s32 now = ++Current;
        for (s32 seen = Maximum; now > seen && !Maximum.compare_exchange_weak(seen, now);) {}
    }

    std::atomic<s32> Current{0};
    std::atomic<s32> Maximum{0};
};

constexpr u32 SCENE_FILTERS_CHANGED = 0x8;

class Scene
{
public:
    void AddJoint(JointSim* joint);
    void RemoveJoint(JointSim* joint);
    void AddBrokenJoint(JointSim* joint);
    // brings the islands up to date with the joints that came in or lost a neighbor.
    void ConnectJoints();
    void RemoveBody(Body* body);
    bool RemoveChangedBody(Body* body);
    // the api actors that fell asleep or woke up in this step.
    void AddSleepingBody(Body* body);
    void AddWokenBody(Body* body);
    // 8298c890
    void QueueJointBreak(JointBreakEvent* event)
    {
        event->next = JointBreaks;
        JointBreaks = event;
    }
    // 829908b8: the pair is filtered again in the next step.
    void QueueRefilter(Interaction* interaction) { Refilter.PushBack(interaction); }

    // 829909c8: the low level gets the new pose and velocity of these later.
    void QueueChangedBody(Body* body) { ChangedBodies.PushBack(body); }

    // null when the type is unknown or the low level did not take the shape.
    ShapeSim* CreateShape(const ShapeCoreDesc& desc);
    // a shape that is not in a compound also comes into the broad phase.
    void AddActorShape(ShapeSim* shape, bool hasBody);
    void AddShape(ShapeSim* shape, bool hasBody);
    void RemoveShape(ShapeSim* shape);
    void RemoveCompoundChild(ShapeSim* shape);
    // the ids and reports that still know the shape forget it.
    void OnShapeDeleted(ShapeSim* shape);
    u32 GetShapeCount() const { return ShapeCount; }                    // 8298cb70
    // the pair tables and the pruners get room for this many shapes.
    void ReserveShapes(u32 count);

    void SetTiming(NxReal timeStep)                                     // 8298c810
    {
        TimeStep = timeStep;
        InverseTimeStep = 1.0f / timeStep;
    }
    void SetGravity(const NxVec3& gravity)                              // 8298c6e8
    {
        Gravity = gravity;
        GravityChanged = true;
    }
    NxVec3 GetGravity() const { return Gravity; }                       // 8298c710

    SpringAndDamperEffector* CreateEffector();                          // 8298ce10
    void RemoveEffector(Effector* effector);             // 8298c8a0
    Body* CreateBody(const BodyCoreDesc& desc, BodyShape* shape);       // 8298e3b8

    // what the game sets for two shapes. flags of 0 remove the entry.
    void SetShapePairFlags(ShapeSim* a, ShapeSim* b, u32 flags);        // 8298d1d8
    void ReplaceShapePairFlags(ShapeSim* a, ShapeSim* b, u32 flags);    // 8298d158
    u32 GetShapePairFlags(const ShapeSim* a, const ShapeSim* b) const;  // 8298c730
    void RemoveShapePairFlags(const ShapeSim* shape);                   // 8298c790
    u32 GetShapePairFlagCount() const { return ShapePairFlags.Count; }  // 8298c808
    u32 GetShapePairFlagArray(ShapePairFlag* pairs, u32 capacity) const;    // 8298d258
    void SetActorGroupPairFlags(u16 group0, u16 group1, u32 flags);      // 8298cf50

    // the group ffff meets every other group.
    bool GetGroupCollisionFlag(u16 group0, u16 group1) const;           // 8298cec8
    u32 GetGroupMask(u16 group) const { return group == 0xffff ? u32(-1) : GroupMasks[group]; }     // 8298cf28
    void SetFilterOps(u32 op0, u32 op1, u32 op2);                       // 8298cfd8
    void SetFilterBool(bool value);                                     // 8298cff8
    void SetFilterConstant0(const NxGroupsMask& constant);              // 8298d010
    void SetFilterConstant1(const NxGroupsMask& constant);              // 8298d048

    MaterialRecord* GetMaterialRecord(u16 index) const;                 // 8298dc38
    u16 GetHighestMaterialIndex() const { return static_cast<u16>(Materials.Size() - 1); }  // 8298dc80
    void ReleaseMaterial(MaterialRecord* material);                     // 8298cdb0

    // the bodies that are held together by contacts and joints with this one.
    u32 GetIslandSize(Body* body);                                      // 8298d0a0
    // the lists of the last step are empty again.
    void ForgetActivityChanges()                                        // 82991b68
    {
        SleepingActors.Truncate(0);
        WokenActors.Truncate(0);
    }

    // true when the filters of the scene let the two shapes meet.
    bool PassesFilter(const ShapeSim& a, const ShapeSim& b);
    // also looks at the joints and actor flags: false when the pair makes no contacts.
    bool CanCollide(const ShapeSim& a, const ShapeSim& b);
    // 8298f300: the pair is about to be deleted.
    void ForgetPair(ContactPair* pair);
    // 14c: the contact flags set for the groups of two actors. 8298cf90
    u32 GetActorGroupPairFlags(u16 group0, u16 group1) const
    {
        const PairFlagsEntry* entry = ActorGroupPairFlags.Find(group0, group1);
        return entry ? entry->Flags : 0;
    }

    // an unknown material counts as the first one.
    const NxMaterial* GetMaterial(u16 index) const
    {
        const MaterialRecord* record = Materials[index < Materials.Size() ? index : 0];
        return record ? &record->Material : nullptr;
    }

    u32 ReservedShapes = 0;                             // 04
    CoreArray<BodyShape*> MovedShapes;                  // 08
    PairFlags ShapePairFlags;                           // 2c
    ContactCore* Contacts = nullptr;                    // 144
    CoreArray<MaterialRecord*> Materials;               // 1b0
    // the console asks the api scene, slot e0.
    NxUserContactModify* ContactModify = nullptr;
    u32 GroupMasks[32] = {};                            // 1c8: the groups that each group meets
    PairFlags ActorGroupPairFlags;                      // 248
    NxGroupsMask FilterConstants[2] = {};               // 260
    u32 FilterOps[3] = {};                              // 280
    bool FilterBool = false;                            // 28c
    s32 PairCount = 0;                                  // 308
    s32 MaxPairCount = 0;                               // 30c
    u32 SceneFlags = 0;                                 // 304
    CoreArray<Body*> SeparatedBodies;                   // 564: two bodies for each deleted pair that touched
    NxVec3 Gravity;                                     // 48
    bool GravityChanged = false;                        // 54
    CoreArray<ShapeSim*> Wheels;                        // 98: the wheel type is not written yet
    Effector* Effectors = nullptr;       // 94
    BroadPhase Broad;                                   // ec
    PruningEngine Pruning;                              // 114
    u8 DynamicPruningType = 0;                          // 140
    NpSceneLock ShapeLock;                              // 150
    u32 EffectorCount = 0;                              // 15c
    u32 ShapeCount = 0;                                 // 164: the children of compounds count, the compounds do not
    u32 StaticShapeCount = 0;                           // 168
    u32 DynamicShapeCount = 0;                          // 16c
    u16 FirstFreeMaterial = 0;                          // 1c4
    NxIdPool ShapeIds;                                  // 2e4
    SceneStatistic StaticShapeStatistic;                // 330
    SceneStatistic DynamicShapeStatistic;               // 338
    CoreArray<JointSim*> JointsToConnect;               // 78
    JointSim* Joints = nullptr;                         // 8c
    JointSim* BrokenJoints = nullptr;                   // 90
    JointBreakEvent* JointBreaks = nullptr;             // e8
    NxReal TimeStep = 0.0f;                             // 58
    NxReal InverseTimeStep = 0.0f;                      // 5c
    u32 StepCount = 0;                                  // 60: steps in one simulate call
    NxReal InverseStepCount = 0.0f;                     // 64
    u32 StepsLeft = 0;                                  // 70
    u32 StepStamp = 0;                                  // 6c
    ClothManager* Cloths = nullptr;                     // e4
    CoreArray<BodyShape*> MovedFlaggedShapes;           // f4
    u32 JointCount = 0;                                 // 160
    NxIdPool BodyIds;                                   // 2cc
    u32 StaticGroup = 0;                                // 2fc: broad phase group of shapes that cannot move
    u32 VolumeGroup = 0;                                // 300: broad phase group of the volumes
    CoreArray<NxActor*> SleepingActors;                 // 404
    CoreArray<NxActor*> WokenActors;                    // 418
    InteractionScene Framework;                         // 440
    PxdHandle LowLevel = 0;                             // 528
    PxdHandle LowLevelScene = 0;                        // 52c
    u32 BroadPhaseFlags = 0;                            // 534
    CoreArray<Body*> ChangedBodies;                     // 53c
    PxActor* StaticActor = nullptr;                     // 538
    CoreArray<Interaction*> Refilter;                   // 550
};
