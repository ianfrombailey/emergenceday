// FaceFX's bones: a name with a position, a rotation and a scale.
#pragma once

#include "FxNamedObject.h"

namespace OC3Ent {
namespace Face {

struct FxVec3 {
    float X, Y, Z;
};
// a rotation, w first
struct FxQuat {
    float W, X, Y, Z;
};
// 828fb000 and 828fafb8: the components in order
FxArchive& operator<<(FxArchive& archive, FxVec3& vector);
FxArchive& operator<<(FxArchive& archive, FxQuat& rotation);

// 0x30 bytes
class FxBone : public FxNamedObject {
    // 828ea830, 828ea870, 828f8598 (version 0 under FxNamedObject, size 0x30), 828f8560. 82bd26ac
    FX_DECLARE_CLASS(FxBone)
public:
    // 828f8498: at the origin, unrotated, scale 0
    FxBone() : Pos{0.f, 0.f, 0.f}, Rot{1.f, 0.f, 0.f, 0.f}, Scale{0.f, 0.f, 0.f} {}
    // 828ea780
    FxBone(const FxBone& other) = default;
    // 828f8510 (deleting 828ea8b0)
    ~FxBone() override {}
    FxBone& operator=(const FxBone& other) = default;
    // 0x0c 828f8618
    void Serialize(FxArchive& archive) override;

    // 828f8520 and 828f8540
    void SetPos(const FxVec3& pos) { Pos = pos; }
    void SetScale(const FxVec3& scale) { Scale = scale; }

    FxVec3 Pos;    // 0x08
    FxQuat Rot;    // 0x14
    FxVec3 Scale;  // 0x24
};

inline FxArchive& operator<<(FxArchive& archive, FxBone& bone) { return FxSerializeObject(archive, bone); }

} // namespace Face
} // namespace OC3Ent
