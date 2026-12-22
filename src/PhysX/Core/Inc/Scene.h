// the parts of the simulation scene that the joints use. numbers are console offsets.
#pragma once

#include "InteractionScene.h"
#include "Materials.h"
#include "NpScene.h"
#include "NxShapeDescs.h"
#include "PairFlags.h"
#include "PxdConstraint.h"

class Body;
class BodyShape;
class ContactCore;
class ContactPair;
class NxUserContactModify;
class ShapeSim;
class JointSim;
class NxActor;
struct ShapePrunable;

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

struct MaterialRecord
{
    void* Unknown = nullptr;                            // 00
    NxMaterial Material;                                // 04
};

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

    void AddShape(ShapeSim* shape, bool hasBody);       // 8298cb80
    void RemoveShape(ShapeSim* shape);                  // 8298d700
    void RemoveCompoundChild(ShapeSim* shape);          // 8298cc68
    // the ids and reports that still know the shape forget it.
    void OnShapeDeleted(ShapeSim* shape);               // 8298f430

    // the scene queries find a shape only while it is in the pruning engine at 114.
    void AddPrunable(ShapePrunable& prunable);
    void RemovePrunable(ShapePrunable& prunable);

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
