#include "FxNamedObject.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxNamedObject, 0, FxObject)

u16 FxSerializeVersion(FxArchive& archive, const FxClass* desc)
{
    u16 version = desc->GetCurrentVersion();
    archive << version;
    return version;
}

void FxNamedObject::Serialize(FxArchive& archive)
{
    FxObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << Name;
}

} // namespace Face
} // namespace OC3Ent
