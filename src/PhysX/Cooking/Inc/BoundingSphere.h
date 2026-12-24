// a small sphere around points.
#pragma once

#include "NxMath.h"

// 82911e60: the better one of a fast guess and an exact search. false without points.
bool ComputeBoundingSphere(const NxVec3* points, u32 count, NxSphere& sphere);
// 82911300: only the fast guess.
bool ComputeFastBoundingSphere(const NxVec3* points, u32 count, NxSphere& sphere);
