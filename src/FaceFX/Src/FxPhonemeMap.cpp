#include "FxPhonemeMap.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxPhonemeMap, 0, FxObject)

FxArchive& operator<<(FxArchive& archive, FxPhonemeMapping& mapping)
{
    return archive << mapping.Phoneme << mapping.Target << mapping.Amount;
}

void FxPhonemeMap::Serialize(FxArchive& archive)
{
    FxObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << Mappings << Targets;
}

} // namespace Face
} // namespace OC3Ent
