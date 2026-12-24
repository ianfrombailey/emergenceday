// public interface of a surface material, functions in the order of the console vtable.
#pragma once

#include "NxMath.h"

class NxScene;

enum NxMaterialFlag : u32
{
    NX_MF_ANISOTROPIC = 0x1,
    NX_MF_DISABLE_FRICTION = 0x10,
    NX_MF_DISABLE_STRONG_FRICTION = 0x20,
};

enum NxCombineMode : s32
{
    NX_CM_AVERAGE = 0,
    NX_CM_MIN = 1,
    NX_CM_MULTIPLY = 2,
    NX_CM_MAX = 3,
};

struct NxMaterialDesc
{
    NxReal dynamicFriction = 0.0f;                      // 00
    NxReal staticFriction = 0.0f;                       // 04
    NxReal restitution = 0.0f;                          // 08
    NxReal dynamicFrictionV = 0.0f;                     // 0c
    NxReal staticFrictionV = 0.0f;                      // 10
    NxVec3 dirOfAnisotropy{1.0f, 0.0f, 0.0f};           // 14
    u32 flags = 0;                                      // 20
    NxCombineMode frictionCombineMode = NX_CM_AVERAGE;      // 24
    NxCombineMode restitutionCombineMode = NX_CM_AVERAGE;   // 28

    bool isValid() const;
};

class NxMaterial
{
public:
    virtual u16 getMaterialIndex() = 0;                                 // 04
    virtual void loadFromDesc(const NxMaterialDesc& desc) = 0;          // 08
    virtual void saveToDesc(NxMaterialDesc& desc) const = 0;            // 0c
    virtual NxScene& getScene() const = 0;                              // 10
    virtual void setDynamicFriction(NxReal friction) = 0;               // 14
    virtual NxReal getDynamicFriction() const = 0;                      // 18
    virtual void setStaticFriction(NxReal friction) = 0;                // 1c
    virtual NxReal getStaticFriction() const = 0;                       // 20
    virtual void setRestitution(NxReal restitution) = 0;                // 24
    virtual NxReal getRestitution() const = 0;                          // 28
    virtual void setDynamicFrictionV(NxReal friction) = 0;              // 2c
    virtual NxReal getDynamicFrictionV() const = 0;                     // 30
    virtual void setStaticFrictionV(NxReal friction) = 0;               // 34
    virtual NxReal getStaticFrictionV() const = 0;                      // 38
    virtual void setDirOfAnisotropy(const NxVec3& direction) = 0;       // 3c
    virtual NxVec3 getDirOfAnisotropy() const = 0;                      // 40
    virtual void setFlags(u32 flags) = 0;                               // 44
    virtual u32 getFlags() const = 0;                                   // 48
    virtual void setFrictionCombineMode(NxCombineMode mode) = 0;        // 4c
    virtual NxCombineMode getFrictionCombineMode() const = 0;           // 50
    virtual void setRestitutionCombineMode(NxCombineMode mode) = 0;     // 54
    virtual NxCombineMode getRestitutionCombineMode() const = 0;        // 58

    void* userData = nullptr;                                           // 04

protected:
    ~NxMaterial() = default;
};
