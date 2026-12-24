// true when a triangle of the model touches the volume. the model is in the frame of the pose.
#pragma once

#include "NxMath.h"

namespace Opcode { class HybridModel; }

bool ModelTouchesSphere(const NxSphere& sphere, const Opcode::HybridModel* model, const NxMat34& pose);         // 82a17ae8
bool ModelTouchesBox(const NxBox& box, const Opcode::HybridModel* model, const NxMat34& pose);                  // 82a125e0
bool ModelTouchesCapsule(const NxCapsule& capsule, const Opcode::HybridModel* model, const NxMat34& pose);      // 82a0be10
