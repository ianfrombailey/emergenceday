// api actor. only the parts the joints need so far.
#pragma once

#include "NxMath.h"

class NxScene;

class Body
{
public:
    virtual NxVec3 GetLinearVelocity() const = 0;       // 1c
    virtual NxVec3 GetAngularVelocity() const = 0;      // 20
    virtual NxReal GetWakeCounter() const = 0;          // 30
    virtual void WakeUp(NxReal wakeCounter) = 0;        // 34

protected:
    ~Body() = default;
};

class NxActor
{
public:
    virtual NxMat34 getGlobalPose() const = 0;          // 24
    virtual NxVec3 getGlobalPosition() const = 0;       // 28
    virtual NxScene* getScene() const = 0;
    virtual Body* GetBody() const = 0;
    // keeps a dynamic actor awake after something it touches has changed.
    virtual void WakeUp() = 0;

protected:
    ~NxActor() = default;
};
