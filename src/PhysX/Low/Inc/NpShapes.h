// the api shapes. every console class repeats the shared functions, NpShapeT is the one copy here.
#pragma once

#include "NpMeshes.h"
#include "NpShape.h"
#include "NxShapes.h"

#include <string>

// Info gives Name ("NpBoxShape"), NxName ("NxBoxShape"), Type (of the debugger), File and Line (of the shared functions).
template<class CoreT, class Info, class Interface = NxShape>
class NpShapeT : public Interface, public NpShape
{
public:
    NpShapeT() { GNxRemoteDebugger->createObject(Base(), Info::Type, Info::NxName, NX_DBG_EVENTMASK_OBJECTS); }

    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0x2e + Info::MemoryType); }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }

    // 82971280
    NxActor* getActor() const override { return GetActor(); }
    // 82997cf8 8299a920 8299c5d8 8299d7a0 8299e848 8299fd78 829a0fe0 829a21b0
    void setGroup(u16 group) override { Locked("setGroup", [&] { SetGroup(group); }); }
    // 829a22c0
    u16 getGroup() const override { return Core->GetGroup(); }
    // 829a22d8
    void getWorldBounds(NxBounds3& bounds) const override { Core->GetWorldBounds(bounds); }
    // 82997e10 8299aa38 8299c6f0 8299d8b8 8299e960 8299fe90 829a10f8 829a22f8
    void setFlag(NxShapeFlag flag, bool value) override
    {
        Locked("setFlag", [&] { SetFlag(flag, value, static_cast<NxShape*>(this)); });
    }
    // 8299ac48
    u32 getFlag(NxShapeFlag flag) const override { return Core->GetFlags() & flag; }
    // 82998028 8299ac90 8299c908 8299dad0 8299eb78 829a00a8 829a1310 829a2510
    void setLocalPose(const NxMat34& pose) override { Locked("setLocalPose", [&] { SetLocalPose(pose); }); }
    // 829980e8 8299ad50 8299c9c8 8299db90 8299ec38 829a0168 829a13d0 829a25d0
    void setLocalPosition(const NxVec3& position) override
    {
        Locked("setLocalPosition", [&] { SetLocalPosition(position); });
    }
    // 829981a8 8299ae10 8299ca88 8299dc50 8299ecf8 829a0228 829a1490 829a2690
    void setLocalOrientation(const NxMat33& orientation) override
    {
        Locked("setLocalOrientation", [&] { SetLocalOrientation(orientation); });
    }
    // 8299d0b0
    NxMat34 getLocalPose() const override { return GetLocalPose(); }
    // 829987d8
    NxVec3 getLocalPosition() const override { return GetLocalPosition(); }
    // 82998810
    NxMat33 getLocalOrientation() const override { return GetLocalOrientation(); }
    // 82998268 8299aed0 8299cb48 8299dd10 8299edb8 829a02e8 829a1550 829a2750
    void setGlobalPose(const NxMat34& pose) override { Locked("setGlobalPose", [&] { SetGlobalPose(pose); }); }
    // 82998328 8299af90 8299cc08 8299ddd0 8299ee78 829a03a8 829a1610 829a2810
    void setGlobalPosition(const NxVec3& position) override
    {
        Locked("setGlobalPosition", [&] { SetGlobalPosition(position); });
    }
    // 829983e8 8299b050 8299ccc8 8299de90 8299ef38 829a0468 829a16d0 829a28d0
    void setGlobalOrientation(const NxMat33& orientation) override
    {
        Locked("setGlobalOrientation", [&] { SetGlobalOrientation(orientation); });
    }
    // 829a1ab8
    NxMat34 getGlobalPose() const override { return GetGlobalPose(); }
    // 8299f320
    NxVec3 getGlobalPosition() const override { return GetGlobalPosition(); }
    // 829a0850
    NxMat33 getGlobalOrientation() const override { return GetGlobalOrientation(); }
    // 829984a8 8299b110 8299cd88 8299df50 8299eff8 829a0528 829a1790 829a2990
    void setMaterial(u16 material) override { Locked("setMaterial", [&] { Core->SetMaterial(material); }); }
    // 829a2a50
    u16 getMaterial() const override { return Core->GetMaterial(); }
    // 82998570 8299b1d8 8299ce50 8299e018 8299f0c0 829a05f0 829a1858 829a2a70
    void setSkinWidth(NxReal skinWidth) override { Locked("setSkinWidth", [&] { Core->SetSkinWidth(skinWidth); }); }
    // 829a2b50
    NxReal getSkinWidth() const override { return Core->GetSkinWidth(); }
    // 829a2190
    Shape* GetSimulationShape() const override { return Core; }
    NxShapeType getType() const override { return Core->GetType(); }
    // 82998658 8299b2c0 8299cf38 8299e100 8299f1a8 829a06d8 829a1940 829a2b70
    void setCCDSkeleton(NpCCDSkeleton* skeleton) override
    {
        Locked("setCCDSkeleton", [&] { SetCCDSkeleton(skeleton); });
    }
    // 829a2c28
    NpCCDSkeleton* getCCDSkeleton() const override { return GetCCDSkeleton(); }
    // 82998720 8299b380 8299cff8 8299e1c0 8299f268 829a0798 829a1a00 829a2cb0
    void setName(const char* name) override
    {
        Locked("setName", [&] { NpSetObjectName(static_cast<NxShape*>(this), name); });
    }
    // 82998710
    const char* getName() const override { return NpGetObjectName(static_cast<const NxShape*>(this)); }
    // 829a2d68
    bool raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override
    {
        return Core->Raycast(ray, maxDistance, hintFlags, hit, firstHit);
    }
    // 829a2d80
    bool checkOverlapSphere(const NxSphere& sphere) const override { return Core->CheckOverlapSphere(sphere); }
    // 829a2d98
    bool checkOverlapOBB(const NxBox& box) const override { return Core->CheckOverlapOBB(box); }
    // 829a2db0
    bool checkOverlapAABB(const NxBounds3& bounds) const override { return Core->CheckOverlapAABB(bounds); }
    // 829a2dc8
    bool checkOverlapCapsule(const NxCapsule& capsule) const override { return Core->CheckOverlapCapsule(capsule); }
    // 82998850 8299b440 8299d0f0 8299e280 8299f360 829a0890 829a1af8 829a2de8
    void setGroupsMask(const NxGroupsMask& mask) override
    {
        Locked("setGroupsMask", [&] { Core->SetGroupsMask(mask); });
    }
    // 829a1bb8
    NxGroupsMask getGroupsMask() const override { return Core->GetGroupsMask(); }

    // 82997ce0
    void SetCore(CoreT* core) { Core = core; }
    CoreT* GetCoreShape() const { return GetCore(); }

protected:
    CoreT* GetCore() const { return static_cast<CoreT*>(Core); }
    NpShape* Base() { return this; }

    template<class Body>
    void Locked(const char* function, const Body& body, int line = Info::Line) const
    {
        const NpWriteScope scope(Lock);
        if (scope)
            body();
        else
            NxReportError(NXE_INVALID_OPERATION, Info::File, line, 0, NX_WRITE_LOCK_MESSAGE,
                          (std::string(Info::Name) + "::" + function).c_str());
    }

    template<class Desc>
    void LoadShared(const Desc& desc)
    {
        LoadBase(desc, this->userData);
        NpSetObjectName(static_cast<NxShape*>(this), desc.name);
    }

    template<class Desc>
    void SaveShared(Desc& desc) const { SaveBase(desc, this->userData); }
};

#define NP_SHAPE_INFO(shape, type, line, memory)                                                        \
    struct Np##shape##Info                                                                            \
    {                                                                                                 \
        static constexpr const char* Name = "Np" #shape;                                              \
        static constexpr const char* NxName = "Nx" #shape;                                            \
        static constexpr const char* File = NX_SOURCE_FILE("Physics\\src\\Np" #shape ".cpp");         \
        static constexpr NxRemoteDebuggerObjectType Type = type;                                      \
        static constexpr int Line = line;                                                             \
        static constexpr int MemoryType = memory;                                                     \
    }

NP_SHAPE_INFO(PlaneShape, NX_DBG_OBJECTTYPE_PLANE, 18, 0);
NP_SHAPE_INFO(SphereShape, NX_DBG_OBJECTTYPE_SPHERE, 15, 1);
NP_SHAPE_INFO(BoxShape, NX_DBG_OBJECTTYPE_BOX, 14, 2);
NP_SHAPE_INFO(CapsuleShape, NX_DBG_OBJECTTYPE_CAPSULE, 16, 3);
NP_SHAPE_INFO(WheelShape, NX_DBG_OBJECTTYPE_WHEEL, 22, 7);
NP_SHAPE_INFO(ConvexShape, NX_DBG_OBJECTTYPE_GENERIC, 33, 4);
NP_SHAPE_INFO(TriangleMeshShape, NX_DBG_OBJECTTYPE_GENERIC, 32, 5);
NP_SHAPE_INFO(HeightFieldShape, NX_DBG_OBJECTTYPE_MESH, 34, 6);

class NpPlaneShape final : public NpShapeT<PlaneShape, NpPlaneShapeInfo>
{
public:
    NpPlaneShape();
    bool LoadFromDesc(const NxPlaneShapeDesc& desc);
    void saveToDesc(NxPlaneShapeDesc& desc) const;
    void setPlane(const NxVec3& normal, NxReal d);
    NxPlane getPlane() const;
};

class NpSphereShape final : public NpShapeT<SphereShape, NpSphereShapeInfo>
{
public:
    NpSphereShape();
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxSphereShapeDesc& desc);
    void saveToDesc(NxSphereShapeDesc& desc) const;
    void setRadius(NxReal radius);
    NxReal getRadius() const { return GetCore()->GetRadius(); }                             // 829a1e78
    void getWorldSphere(NxSphere& sphere) const { GetCore()->GetWorldSphere(sphere); }      // 829a1e90
};

class NpBoxShape final : public NpShapeT<BoxShape, NpBoxShapeInfo>
{
public:
    NpBoxShape();
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxBoxShapeDesc& desc);
    void saveToDesc(NxBoxShapeDesc& desc) const;
    void setDimensions(const NxVec3& dimensions);
    NxVec3 getDimensions() const { return GetCore()->GetDimensions(); }                     // 829a0bf0
    void getWorldOBB(NxBox& box) const;
};

class NpCapsuleShape final : public NpShapeT<CapsuleShape, NpCapsuleShapeInfo>
{
public:
    NpCapsuleShape();
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxCapsuleShapeDesc& desc);
    void saveToDesc(NxCapsuleShapeDesc& desc) const;
    void setDimensions(NxReal radius, NxReal height);
    void setRadius(NxReal radius);
    void setHeight(NxReal height);
    NxReal getRadius() const { return GetCore()->GetRadius(); }
    NxReal getHeight() const { return GetCore()->GetHeight(); }                             // 8299f9a0
    void getWorldCapsule(NxCapsule& capsule) const { GetCore()->GetWorldCapsule(capsule); } // 8299f9b8
};

class NpWheelShape final : public NpShapeT<WheelShape, NpWheelShapeInfo, NxWheelShape>
{
public:
    NpWheelShape();
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxWheelShapeDesc& desc);
    void saveToDesc(NxWheelShapeDesc& desc) const override;
    void setRadius(NxReal radius) override;
    void setSuspensionTravel(NxReal travel) override;
    NxReal getRadius() const override { return GetCore()->GetRadius(); }                             // 829991a0
    NxReal getSuspensionTravel() const override { return GetCore()->GetSuspensionTravel(); }         // 829991b8
    void setSuspension(NxSpringDesc spring) override;
    void setLongitudalTireForceFunction(NxTireFunctionDesc function) override;
    void setLateralTireForceFunction(NxTireFunctionDesc function) override;
    void setInverseWheelMass(NxReal inverseMass) override;
    void setWheelFlags(u32 flags) override;
    NxSpringDesc getSuspension() const override { return GetCore()->GetSuspension(); }               // 829997a0
    // 829997e0
    NxTireFunctionDesc getLongitudalTireForceFunction() const override { return GetCore()->GetLongitudalTireForceFunction(); }
    // 82999828
    NxTireFunctionDesc getLateralTireForceFunction() const override { return GetCore()->GetLateralTireForceFunction(); }
    NxReal getInverseWheelMass() const override { return GetCore()->GetInverseWheelMass(); }         // 82999870
    u32 getWheelFlags() const override { return GetCore()->GetWheelFlags(); }                        // 82999888
    void setMotorTorque(NxReal torque) override;
    void setBrakeTorque(NxReal torque) override;
    void setSteerAngle(NxReal angle) override;
    NxReal getMotorTorque() const override { return GetCore()->GetMotorTorque(); }                   // 82999b80
    NxReal getBrakeTorque() const override { return GetCore()->GetBrakeTorque(); }                   // 82999b98
    NxReal getSteerAngle() const override { return GetCore()->GetSteerAngle(); }                     // 82999bb0
    void setAxleSpeed(NxReal speed) override;
    NxReal getAxleSpeed() const override { return GetCore()->GetAxleSpeed(); }                       // 82999cb0
    NxShape* getContact(NxWheelContactData& contact) const override;

private:
    void WriteTire(const char* const (&names)[5], const NxTireFunctionDesc& function, bool create = false);
};

class NpConvexShape final : public NpShapeT<ConvexShape, NpConvexShapeInfo>
{
public:
    NpConvexShape() = default;                                                              // 8299e610
    ~NpConvexShape() override;
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxConvexShapeDesc& desc);
    void saveToDesc(NxConvexShapeDesc& desc) const;
    NxConvexMesh& getConvexMesh() const { return *GetCore()->GetNxMesh(); }                 // 8299e5e8
};

class NpTriangleMeshShape final : public NpShapeT<TriangleMeshShape, NpTriangleMeshShapeInfo, NxTriangleMeshShape>
{
public:
    NpTriangleMeshShape() = default;                                                        // 8299d568
    ~NpTriangleMeshShape() override;
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxTriangleMeshShapeDesc& desc);
    void saveToDesc(NxTriangleMeshShapeDesc& desc) const;
    NxTriangleMesh& getTriangleMesh() const override { return *GetCore()->GetNxMesh(); }             // 8299d2a8
    // 8299d448
    bool getTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation,
                     bool worldRotation) const
    {
        return GetCore()->GetTriangle(world, edge, flags, index, worldTranslation, worldRotation);
    }
    // 8299c568
    bool overlapAABBTriangles(const NxBounds3& bounds, u32 flags, NxU32& count, const NxU32*& triangles) const
    {
        const NxBounds3 copy = bounds;
        return GetCore()->OverlapAABBTriangles(copy, flags, count, triangles);
    }
    bool mapPageInstance(u32 page) override { return GetCore()->MapPageInstance(page); }             // 8299d460
    void unmapPageInstance(u32 page) override;
    bool isPageInstanceMapped(u32 page) const override { return GetCore()->IsPageInstanceMapped(page); }     // 8299d540
};

class NpHeightFieldShape final : public NpShapeT<HeightFieldShape, NpHeightFieldShapeInfo>
{
public:
    NpHeightFieldShape() = default;                                                         // 8299bdf8
    ~NpHeightFieldShape() override;
    bool AddInertia(NxInertiaTensor& inertia) const override;
    bool LoadFromDesc(const NxHeightFieldShapeDesc& desc);
    void saveToDesc(NxHeightFieldShapeDesc& desc) const;
    NxHeightField& getHeightField() const { return *GetCore()->GetHeightField(); }          // 8299b5f8
    NxReal getHeightScale() const { return GetCore()->GetHeightScale(); }                   // 8299b610
    NxReal getRowScale() const { return GetCore()->GetRowScale(); }                         // 8299b628
    NxReal getColumnScale() const { return GetCore()->GetColumnScale(); }                   // 8299b640
    void setHeightScale(NxReal scale);
    void setRowScale(NxReal scale);
    void setColumnScale(NxReal scale);
    bool getTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation,
                     bool worldRotation) const
    {
        return GetCore()->GetTriangle(world, edge, flags, index, worldTranslation, worldRotation);
    }
    bool overlapAABBTriangles(const NxBounds3& bounds, u32 flags, NxU32& count, const NxU32*& triangles) const
    {
        const NxBounds3 copy = bounds;
        return GetCore()->OverlapAABBTriangles(copy, flags, count, triangles);
    }
    // 8299bd20
    bool isShapePointOnHeightField(NxReal x, NxReal z) const { return GetCore()->IsShapePointOnHeightField(x, z); }
    // 8299bd38
    NxReal getHeightAtShapePoint(NxReal x, NxReal z) const { return GetCore()->GetHeightAtShapePoint(x, z); }
    // 8299bd50
    u16 getMaterialAtShapePoint(NxReal x, NxReal z) const { return GetCore()->GetMaterialAtShapePoint(x, z); }
    // 8299bd68
    NxVec3 getNormalAtShapePoint(NxReal x, NxReal z) const { return GetCore()->GetNormalAtShapePoint(x, z); }
    // 8299bda8
    NxVec3 getSmoothNormalAtShapePoint(NxReal x, NxReal z) const { return GetCore()->GetSmoothNormalAtShapePoint(x, z); }
    u16 getMaterialIndexHighBits() const { return GetCore()->GetMaterialIndexHighBits(); }  // 8299b658
    u16 getHoleMaterial() const { return GetCore()->GetHoleMaterial(); }                    // 8299b670
    u32 getMeshFlags() const { return GetCore()->GetMeshFlags(); }                          // 8299b688
    void setMaterialIndexHighBits(u16 bits);
    void setHoleMaterial(u16 material);
    void setMeshFlags(u32 flags);
};
