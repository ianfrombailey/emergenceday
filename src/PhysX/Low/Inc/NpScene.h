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

class NxScene
{
protected:
    ~NxScene() = default;
};

class NpScene : public NxScene
{
public:
    u32 TakeActorId() { return ActorIds.Take(); }           // 8295bf08
    void ReturnActorId(u32 id) { ActorIds.Return(id); }     // 82963d20

    NpSceneLock* Lock = nullptr;            // 0c
    NpSceneLock* SecondLock = nullptr;      // 10
    u32 FrameStamp = 0;                     // 150
    NxIdPool ActorIds;                      // 158
};

class NpPhysicsSDK
{
public:
    NxArray<NpScene*> Scenes;               // 1c
};

// 82bd291c
extern NpPhysicsSDK* GNpPhysicsSDK;
