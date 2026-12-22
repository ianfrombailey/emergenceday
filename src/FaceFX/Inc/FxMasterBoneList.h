// FaceFX's reference bones of an actor, each linked to the bone poses that move it.
#pragma once

#include "FxFaceGraph.h"

namespace OC3Ent {
namespace Face {

// how a bone pose node moves a reference bone (0x34 bytes)
struct FxBoneLink {
    u32 NodeIndex;  // 0x00: among the graph's bone pose nodes
    FxBone Offset;  // 0x04: the pose's bone, its position and scale from the reference bone's
};

// a reference bone (0x58 bytes)
struct FxMasterBoneListEntry {
    // 828eaf70
    explicit FxMasterBoneListEntry(const FxBone& bone)
        : RefBone(bone), InvRefBoneRot{1.f, 0.f, 0.f, 0.f}, ClientIndex(0x7fffffff), Weight(1.f), CurrentWeight(1.f)
    {
    }

    // 828eb0c0: a link to each bone pose node's bone of the same name; the reference rotation inverted
    void Link(const FxFaceGraph& graph);

    FxBone RefBone;              // 0x00
    FxQuat InvRefBoneRot;        // 0x30
    u32 ClientIndex;             // 0x40: the game's bone, 0x7fffffff for none
    float Weight;                // 0x44
    float CurrentWeight;         // 0x48: the playing animation's weight
    FxArray<FxBoneLink> Links;   // 0x4c
};

// 0x1c bytes, vtable 82055620
class FxMasterBoneList {
public:
    // 828eb8c0
    FxMasterBoneList() {}
    // 828eb808 (deleting 828eb8f0, global delete)
    virtual ~FxMasterBoneList() {}

    // 828eb4d8: every entry linked, a value made for each bone pose node
    void Link(const FxFaceGraph& graph);
    // 828eaa40
    void SetClientIndex(u32 bone, u32 clientIndex) { Entries[bone].ClientIndex = clientIndex; }

    FxArray<FxMasterBoneListEntry> Entries; // 0x04
    FxArray<float> NodeValues;              // 0x10: for the game, not known to start with
};

// 828eb940: a version word (1), then each reference bone with its client index and weight (from version 1)
FxArchive& operator<<(FxArchive& archive, FxMasterBoneList& list);

} // namespace Face
} // namespace OC3Ent
