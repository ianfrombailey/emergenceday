// FaceFX's face graph: the nodes animation curves drive.
#pragma once

#include "FxNamedObject.h"

namespace OC3Ent {
namespace Face {

// a node of the graph (0x50 bytes; the inputs, outputs and user properties from 0x24 on are not written yet)
class FxFaceGraphNode : public FxNamedObject {
public:
    // 829b2098
    void SetTrackValue(float value) { TrackValue = value; }

    void* UserData;     // 0x08
    float Value;        // 0x0c
    float TrackValue;   // 0x10
    float Min;          // 0x14
    float Max;          // 0x18
    float UserValue;    // 0x1c
    u32 UserOperation;  // 0x20: 0 adds, 1 multiplies, 2 replaces
};

// the nodes of a face (0x20 bytes; the nodes by type from 0x10 on are not written yet)
class FxFaceGraph : public FxObject {
public:
    // 828ed4a8 and 828ed5f8: a node by name, and where the list holds it
    FxFaceGraphNode* FindNode(const FxName& name, FxFaceGraphNode*** place = nullptr) const;

    FxArray<FxFaceGraphNode*> Nodes; // 0x04
};

} // namespace Face
} // namespace OC3Ent
