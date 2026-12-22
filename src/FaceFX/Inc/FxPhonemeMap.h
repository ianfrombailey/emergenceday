// FaceFX's phoneme map: which nodes a phoneme moves and how far.
#pragma once

#include "FxNamedObject.h"

namespace OC3Ent {
namespace Face {

// 0x0c bytes
struct FxPhonemeMapping {
    u32 Phoneme = 0;     // 0x00
    FxName Target;       // 0x04
    float Amount = 0.f;  // 0x08
};
// 828f8c68: the phoneme, target and amount
FxArchive& operator<<(FxArchive& archive, FxPhonemeMapping& mapping);

// 0x1c bytes
class FxPhonemeMap : public FxObject {
    // 828f9250, 828f9290, 828f91d0 (version 0 under FxObject, size 0x1c), 828f9198. 82bd26b0
    FX_DECLARE_CLASS(FxPhonemeMap)
public:
    // 828f90f0
    FxPhonemeMap() {}
    // 828f90a0 (deleting 828f9148)
    ~FxPhonemeMap() override {}
    // 0x0c 828f92d0: the mappings, then the targets
    void Serialize(FxArchive& archive) override;

    FxArray<FxPhonemeMapping> Mappings;  // 0x04
    FxArray<FxName> Targets;             // 0x10
};

} // namespace Face
} // namespace OC3Ent
