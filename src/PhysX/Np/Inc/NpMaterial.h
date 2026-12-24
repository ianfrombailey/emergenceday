// the api material: the scene lock around a record of the simulation scene.
#pragma once

#include "NpSceneLock.h"
#include "NxMaterial.h"

class NpScene;
struct MaterialRecord;

class NpMaterial final : public NxMaterial
{
public:
    NpMaterial(MaterialRecord* core, u16 index, NpScene* scene);
    virtual ~NpMaterial() = default;                                                    // 82971300

    MaterialRecord* GetCore() const { return Core; }

    u16 getMaterialIndex() override { return Index; }
    void loadFromDesc(const NxMaterialDesc& desc) override;
    void saveToDesc(NxMaterialDesc& desc) const override;
    NxScene& getScene() const override;
    void setDynamicFriction(NxReal friction) override;
    NxReal getDynamicFriction() const override;
    void setStaticFriction(NxReal friction) override;
    NxReal getStaticFriction() const override;
    void setRestitution(NxReal restitution) override;
    NxReal getRestitution() const override;
    void setDynamicFrictionV(NxReal friction) override;
    NxReal getDynamicFrictionV() const override;
    void setStaticFrictionV(NxReal friction) override;
    NxReal getStaticFrictionV() const override;
    void setDirOfAnisotropy(const NxVec3& direction) override;
    NxVec3 getDirOfAnisotropy() const override;
    void setFlags(u32 flags) override;
    u32 getFlags() const override;
    void setFrictionCombineMode(NxCombineMode mode) override;
    NxCombineMode getFrictionCombineMode() const override;
    void setRestitutionCombineMode(NxCombineMode mode) override;
    NxCombineMode getRestitutionCombineMode() const override;

private:
    template<class T>
    void Set(const char* function, int line, T NxMaterialDesc::* member, const T& value);

    NpSceneLock* Lock;                                  // 0c
    NpSceneLock* SecondLock;                            // 10
    MaterialRecord* Core;                               // 14
    u16 Index;                                          // 18
    NpScene* Scene;                                     // 1c
};
