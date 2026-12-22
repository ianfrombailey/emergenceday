// public interfaces of the shapes, functions in the order of the console vtables. overloads stand reversed there.
#pragma once

#include "Shape.h"

class NxActor;

class NxShape
{
public:
    virtual ~NxShape() = default;
    virtual Shape* GetSimulationShape() const = 0;      // the member at 08
    virtual NxActor* getActor() const = 0;
    virtual void setGroup(u16 group) = 0;
    virtual u16 getGroup() const = 0;
    virtual void getWorldBounds(NxBounds3& bounds) const = 0;
    virtual void setFlag(NxShapeFlag flag, bool value) = 0;
    virtual u32 getFlag(NxShapeFlag flag) const = 0;
    virtual void setLocalPose(const NxMat34& pose) = 0;
    virtual void setLocalPosition(const NxVec3& position) = 0;
    virtual void setLocalOrientation(const NxMat33& orientation) = 0;
    virtual NxMat34 getLocalPose() const = 0;
    virtual NxVec3 getLocalPosition() const = 0;
    virtual NxMat33 getLocalOrientation() const = 0;
    virtual void setGlobalPose(const NxMat34& pose) = 0;
    virtual void setGlobalPosition(const NxVec3& position) = 0;
    virtual void setGlobalOrientation(const NxMat33& orientation) = 0;
    virtual NxMat34 getGlobalPose() const = 0;
    virtual NxVec3 getGlobalPosition() const = 0;
    virtual NxMat33 getGlobalOrientation() const = 0;
    virtual void setMaterial(u16 material) = 0;
    virtual u16 getMaterial() const = 0;
    virtual void setSkinWidth(NxReal skinWidth) = 0;
    virtual NxReal getSkinWidth() const = 0;
    virtual NxShapeType getType() const = 0;
    virtual void setCCDSkeleton(NpCCDSkeleton* skeleton) = 0;
    virtual NpCCDSkeleton* getCCDSkeleton() const = 0;
    virtual void setName(const char* name) = 0;
    virtual const char* getName() const = 0;
    virtual bool raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const = 0;
    virtual bool checkOverlapSphere(const NxSphere& sphere) const = 0;
    virtual bool checkOverlapOBB(const NxBox& box) const = 0;
    virtual bool checkOverlapAABB(const NxBounds3& bounds) const = 0;
    virtual bool checkOverlapCapsule(const NxCapsule& capsule) const = 0;
    virtual void setGroupsMask(const NxGroupsMask& mask) = 0;
    virtual NxGroupsMask getGroupsMask() const = 0;

    void* userData = nullptr;   // 04
};
