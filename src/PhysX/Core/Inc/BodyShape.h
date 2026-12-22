// what a body asks of its root shape. numbers are console slots.
#pragma once

#include "NxMath.h"

class Shape;

class BodyShape
{
public:
    virtual Shape* GetShape() = 0;
    virtual void GetWorldSphere(NxSphere& sphere) const = 0;    // 20
    virtual void OnBodyMoved() = 0;                             // 1cc
    // true for shapes that follow every move at once and do not wait in the scene's lists.
    virtual bool FollowsBodyAtOnce() const = 0;                 // 1d4
    virtual void OnMassFrameChanged() = 0;                      // 200

protected:
    ~BodyShape() = default;
};
