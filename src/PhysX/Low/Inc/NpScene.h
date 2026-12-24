// the api scene and the sdk as far as the shapes and meshes use them. the numbers are console offsets.
#pragma once

#include "NpSceneLock.h"
#include "NxArray.h"

// hands out small numbers, the lowest returned one first.
class NxIdPool
{
public:
    u32 Take();
    void Return(u32 id) { Free.PushBack(id); }

private:
    u32 Next = 0;
    NxArray<u32> Free;
};

class NxScene;

// the part of an api scene that its actors, shapes and joints use.
class NpScene
{
public:
    u32 TakeActorId() { return ActorIds.Take(); }           // 8295bf08
    void ReturnActorId(u32 id) { ActorIds.Return(id); }     // 82963d20

    NxScene* Api = nullptr;                 // the public interface of this scene
    NpSceneLock* Lock = nullptr;            // 0c
    NpSceneLock* SecondLock = nullptr;      // 10
    u32 FrameStamp = 0;                     // 150
    NxIdPool ActorIds;                      // 158
};

class NpPhysicsSDK
{
public:
    NxArray<NpScene*> Scenes;               // 1c
    NpSceneLock SimulationLock;             // 80: scenes that share it do not simulate at the same time
};

// 82bd291c
extern NpPhysicsSDK* GNpPhysicsSDK;
