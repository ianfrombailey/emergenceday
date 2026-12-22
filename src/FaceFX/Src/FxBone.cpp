#include "FxBone.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxBone, 0, FxNamedObject)

FxArchive& operator<<(FxArchive& archive, FxVec3& vector) { return archive << vector.X << vector.Y << vector.Z; }

FxArchive& operator<<(FxArchive& archive, FxQuat& rotation)
{
    return archive << rotation.W << rotation.X << rotation.Y << rotation.Z;
}

void FxBone::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << Pos << Rot << Scale;
}

} // namespace Face
} // namespace OC3Ent
