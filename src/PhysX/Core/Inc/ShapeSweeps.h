// moving boxes and capsules against single shapes.
#pragma once

#include "NxBoxUtil.h"
#include "NxScene.h"

class ShapeSim;

// what is swept: one of the two is set.
struct SweptVolume
{
    const NxBox* Box = nullptr;                         // console type 0
    const NxCapsule* Capsule = nullptr;                 // console type 1
};

// false without a hit. the hit gets the part of the motion as t, the point, the normal and the triangle.
bool SweepAgainstShape(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit);
