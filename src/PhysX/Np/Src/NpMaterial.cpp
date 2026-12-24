#include "NpMaterial.h"

#include "Scene.h"

#define MATERIAL_FILE NX_SOURCE_FILE("Physics\\src\\NpMaterial.cpp")

// 82970f08
NpMaterial::NpMaterial(MaterialRecord* core, u16 index, NpScene* scene)
    : Lock(scene->Lock), SecondLock(scene->SecondLock), Core(core), Index(index), Scene(scene)
{
    core->ApiMaterial = this;
}

NxScene& NpMaterial::getScene() const { return *Scene->Api; }

// 829710a8
void NpMaterial::loadFromDesc(const NxMaterialDesc& desc)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        NxReportError(NXE_INVALID_OPERATION, MATERIAL_FILE, 0x29, nullptr, NX_WRITE_LOCK_MESSAGE, "NpMaterial::loadFromDesc");
    else if (desc.isValid())
        Core->Material = desc;
    else
        NxReportError(NXE_INVALID_PARAMETER, MATERIAL_FILE, 0x2a, nullptr, "NpMaterial::loadFromDesc: The material is not valid!");
}

void NpMaterial::saveToDesc(NxMaterialDesc& desc) const { desc = Core->Material; }

// the console reads the material back after each change and drops the copy.
template<class T>
void NpMaterial::Set(const char* function, int line, T NxMaterialDesc::* member, const T& value)
{
    const NpWriteScope scope(Lock);
    if (scope)
        Core->Material.*member = value;
    else
        NxReportError(NXE_INVALID_OPERATION, MATERIAL_FILE, line, nullptr, NX_WRITE_LOCK_MESSAGE, function);
}

// 829713e8
void NpMaterial::setDynamicFriction(NxReal friction)
{
    Set("NpMaterial::setDynamicFriction", 0x48, &NxMaterialDesc::dynamicFriction, friction);
}
// 829705b8
NxReal NpMaterial::getDynamicFriction() const { return Core->Material.dynamicFriction; }

// 829714c0
void NpMaterial::setStaticFriction(NxReal friction)
{
    Set("NpMaterial::setStaticFriction", 0x57, &NxMaterialDesc::staticFriction, friction);
}
NxReal NpMaterial::getStaticFriction() const { return Core->Material.staticFriction; }

// 82971598
void NpMaterial::setRestitution(NxReal restitution)
{
    Set("NpMaterial::setRestitution", 0x66, &NxMaterialDesc::restitution, restitution);
}
NxReal NpMaterial::getRestitution() const { return Core->Material.restitution; }

// 82971670
void NpMaterial::setDynamicFrictionV(NxReal friction)
{
    Set("NpMaterial::setDynamicFrictionV", 0x75, &NxMaterialDesc::dynamicFrictionV, friction);
}
// 8296ea60
NxReal NpMaterial::getDynamicFrictionV() const { return Core->Material.dynamicFrictionV; }

// 82971748
void NpMaterial::setStaticFrictionV(NxReal friction)
{
    Set("NpMaterial::setStaticFrictionV", 0x84, &NxMaterialDesc::staticFrictionV, friction);
}
NxReal NpMaterial::getStaticFrictionV() const { return Core->Material.staticFrictionV; }

// 82971820
void NpMaterial::setDirOfAnisotropy(const NxVec3& direction)
{
    Set("NpMaterial::setDirOfAnisotropy", 0x93, &NxMaterialDesc::dirOfAnisotropy, direction);
}
NxVec3 NpMaterial::getDirOfAnisotropy() const { return Core->Material.dirOfAnisotropy; }

// 829718f0
void NpMaterial::setFlags(u32 flags) { Set("NpMaterial::setFlags", 0xa2, &NxMaterialDesc::flags, flags); }
u32 NpMaterial::getFlags() const { return Core->Material.flags; }

// 829719c0
void NpMaterial::setFrictionCombineMode(NxCombineMode mode)
{
    Set("NpMaterial::setFrictionCombineMode", 0xb1, &NxMaterialDesc::frictionCombineMode, mode);
}
NxCombineMode NpMaterial::getFrictionCombineMode() const { return Core->Material.frictionCombineMode; }

// 82971a90
void NpMaterial::setRestitutionCombineMode(NxCombineMode mode)
{
    Set("NpMaterial::setRestitutionCombineMode", 0xc0, &NxMaterialDesc::restitutionCombineMode, mode);
}
NxCombineMode NpMaterial::getRestitutionCombineMode() const { return Core->Material.restitutionCombineMode; }
