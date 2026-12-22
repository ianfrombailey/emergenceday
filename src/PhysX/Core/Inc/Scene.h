// the parts of the simulation scene that the joints use. numbers are console offsets.
#pragma once

#include "InteractionScene.h"
#include "NpScene.h"
#include "PxdConstraint.h"

class Body;
class BodyShape;
class JointSim;
class NxActor;

struct JointBreakEvent : CoreObject
{
    JointBreakEvent* next = nullptr;                    // 00
    JointSim* joint = nullptr;                          // 04
    NxReal force = 0.0f;                                // 08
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

    CoreArray<BodyShape*> MovedShapes;                  // 08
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
    CoreArray<BodyShape*> MovedFlaggedShapes;           // f4
    u32 JointCount = 0;                                 // 160
    NxIdPool BodyIds;                                   // 2cc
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
