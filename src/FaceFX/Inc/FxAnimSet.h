// FaceFX's animations, their groups and the sets of groups that can be mounted into an actor.
#pragma once

#include "FxAnimCurve.h"

namespace OC3Ent {
namespace Face {

// how much of a bone an animation takes over (0x08 bytes)
struct FxAnimBoneWeight {
    FxName BoneName;    // 0x00
    float Weight = 0.f; // 0x04
};

// 828f1100: a version word (0), the name and the weight
FxArchive& operator<<(FxArchive& archive, FxAnimBoneWeight& weight);

// an animation (0x58 bytes)
class FxAnim : public FxNamedObject, public FxDataContainer {
    // 828f2388, 828f23c8, 828f2118 (version 6 under FxNamedObject, size 0x58), 828f20e0. 82bd2650
    FX_DECLARE_CLASS(FxAnim)
public:
    // 828f1ed0
    FxAnim() {}
    // 828f1c90
    FxAnim(const FxAnim& other) = default;
    // 828f1d58 (deleting 828f1f90)
    ~FxAnim() override {}
    // 0x0c 828f2408
    void Serialize(FxArchive& archive) override;

    // 828f1250: every curve evaluated at a time, false past the end
    bool Tick(float time) const;
    // 828f12b8: the curves linked to a face graph's nodes; the loop of 828f1438: unlinked again
    void Link(const FxFaceGraph& faceGraph);
    void Unlink();
    // 828f1308: the start and end time over all curves (0 and 1 without keys)
    void FindBounds();
    // 828f1160
    bool IsLinked() const { return Linked; }
    // 828f1168 and 828f1170
    void SetSoundCueIndex(s32 index) { SoundCueIndex = index; }
    void SetSoundCuePointer(void* pointer) { SoundCuePointer = pointer; }

    FxArray<FxAnimCurve> Curves;             // 0x0c
    float StartTime = 0.f;                   // 0x18
    float EndTime = 1.f;                     // 0x1c
    float BlendInTime = 0.16f;               // 0x20
    float BlendOutTime = 0.22f;              // 0x24
    FxArray<FxAnimBoneWeight> BoneWeights;   // 0x28
    bool Linked = false;                     // 0x34
    FxString SoundCuePath{0u};               // 0x38
    FxString SoundNodeWave{0u};              // 0x44
    s32 SoundCueIndex = -1;                  // 0x50
    void* SoundCuePointer = nullptr;         // 0x54
};

inline FxArchive& operator<<(FxArchive& archive, FxAnim& anim) { return FxSerializeObject(archive, anim); }

// animations under a name (0x14 bytes)
class FxAnimGroup : public FxNamedObject {
    // 828f1e50, 828f1e90, 828f1dd0 (version 0 under FxNamedObject, size 0x14), 828f1c58. 82bd2654
    FX_DECLARE_CLASS(FxAnimGroup)
public:
    // 828f1a00
    FxAnimGroup() {}
    // 828f2198
    FxAnimGroup(const FxAnimGroup& other) = default;
    // 828f21f0
    FxAnimGroup& operator=(const FxAnimGroup& other)
    {
        if (this != &other) {
            FxNamedObject::operator=(other);
            Anims = other.Anims;
        }
        return *this;
    }
    // 828f19b8 (deleting 828f1a50)
    ~FxAnimGroup() override {}
    // 0x0c 828f27d0
    void Serialize(FxArchive& archive) override;

    // 828f13f0 and 828f1438: every animation linked or unlinked
    void Link(const FxFaceGraph& faceGraph);
    void Unlink();

    FxArray<FxAnim> Anims; // 0x08
};

inline FxArchive& operator<<(FxArchive& archive, FxAnimGroup& group) { return FxSerializeObject(archive, group); }

// a group made for an actor, kept outside it (0x20 bytes)
class FxAnimSet : public FxNamedObject {
    // 828f2d48, 828f2d88, 828f2c68 (version 0 under FxNamedObject, size 0x20), 828f2c30. 82bd265c
    FX_DECLARE_CLASS(FxAnimSet)
public:
    // 828f2b88
    FxAnimSet() {}
    // 828f2bd8 (deleting 828f2ce8)
    ~FxAnimSet() override {}
    // 0x0c 828f2dc8
    void Serialize(FxArchive& archive) override;

    // 828f2c28
    const FxAnimGroup& GetAnimGroup() const { return Group; }
    // 828f2d38
    const FxAnim& GetAnim(u32 index) const { return Group.Anims[index]; }

    FxName OwningActorName; // 0x08
    FxAnimGroup Group;      // 0x0c
};

} // namespace Face
} // namespace OC3Ent
