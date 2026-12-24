// the api object of a cloth.
#pragma once

#include "ClothCore.h"
#include "NpSceneLock.h"

class NpCloth final : public NxCloth
{
public:
    NpCloth(ClothCore* core, NxScene* scene) : Core(core), OwnerScene(scene) {}
    ~NpCloth();

    ClothCore* GetCore() const { return Core; }

    bool saveToDesc(NxClothDesc& desc) const override;
    NxClothMesh* getClothMesh() const override { return Core->GetClothMesh(); }    // 8296f5a8
    void setBendingStiffness(NxReal stiffness) override;
    NxReal getBendingStiffness() const override { return Core->GetBendingStiffness(); }    // 8296ea60
    void setStretchingStiffness(NxReal stiffness) override;
    NxReal getStretchingStiffness() const override { return Core->GetStretchingStiffness(); }    // 8296eb60
    void setDampingCoefficient(NxReal dampingCoefficient) override;
    NxReal getDampingCoefficient() const override { return Core->GetDampingCoefficient(); }    // 8296ed78
    void setFriction(NxReal friction) override;
    NxReal getFriction() const override { return Core->GetFriction(); }    // 8296f458
    void setPressure(NxReal pressure) override;
    NxReal getPressure() const override { return Core->GetPressure(); }    // 8296f158
    void setTearFactor(NxReal factor) override;
    NxReal getTearFactor() const override { return Core->GetTearFactor(); }    // 8296f258
    void setAttachmentTearFactor(NxReal factor) override;
    NxReal getAttachmentTearFactor() const override { return Core->GetAttachmentTearFactor(); }    // 8296f358
    void setThickness(NxReal thickness) override;
    NxReal getThickness() const override { return Core->GetThickness(); }    // 8296ec60
    NxReal getDensity() const override { return Core->GetDensity(); }    // 8296ec78
    u32 getSolverIterations() const override { return Core->GetSolverIterations(); }    // 8296ee58
    void setSolverIterations(u32 iterations) override;
    void getWorldBounds(NxBounds3& bounds) const override { Core->GetWorldBounds(bounds); }    // 8296f590
    void attachToShape(const NxShape* shape, u32 attachmentFlags) override;
    void attachToCollidingShapes(u32 attachmentFlags) override;
    void detachFromShape(const NxShape* shape) override;
    void attachVertexToShape(u32 vertexId, const NxShape* shape, const NxVec3& localPos, u32 attachmentFlags) override;
    void attachVertexToGlobalPosition(u32 vertexId, const NxVec3& pos) override;
    void freeVertex(u32 vertexId) override;
    bool tearVertex(u32 vertexId, const NxVec3& normal) override;
    bool raycast(const NxRay& worldRay, NxVec3& hit, u32& vertexId) const override { return Core->Raycast(worldRay, hit, vertexId); }    // 82970340
    void setGroup(u16 collisionGroup) override;
    u16 getGroup() const override { return Core->GetGroup(); }    // 829705b8
    void setGroupsMask(const NxGroupsMask& groupsMask) override;
    NxGroupsMask getGroupsMask() const override { return Core->GetGroupsMask(); }    // 82970698
    void setMeshData(const NxMeshData& meshData) override;
    NxMeshData getMeshData() const override { return Core->GetMeshData(); }    // 82970358
    void setPositions(void* buffer, u32 byteStride) override;
    void getPositions(void* buffer, u32 byteStride) const override { Core->GetPositions(buffer, byteStride); }    // 8296f690
    void setVelocities(void* buffer, u32 byteStride) override;
    void getVelocities(void* buffer, u32 byteStride) const override { Core->GetVelocities(buffer, byteStride); }    // 8296f778
    u32 getNumberOfParticles() const override { return Core->GetParticleCount(); }    // 8296f790
    u32 getStateByteSize() const override { return Core->GetStateSize(); }    // 8296f7a8
    void saveStateToStream(NxStream& stream) const override;
    void loadStateFromStream(NxStream& stream) override { Core->LoadState(stream); }    // 8296f888
    void setCollisionResponseCoefficient(NxReal coefficient) override;
    NxReal getCollisionResponseCoefficient() const override { return Core->GetCollisionResponseCoefficient(); }    // 8296ef58
    void setAttachmentResponseCoefficient(NxReal coefficient) override;
    NxReal getAttachmentResponseCoefficient() const override { return Core->GetAttachmentResponseCoefficient(); }    // 8296f058
    void setExternalAcceleration(NxVec3 acceleration) override;
    NxVec3 getExternalAcceleration() const override { return Core->GetExternalAcceleration(); }    // 8296f550
    bool isSleeping() const override { return Core->IsSleeping(); }    // 8296f8a0
    NxReal getSleepLinearVelocity() const override { return Core->GetSleepLinearVelocity(); }    // 8296f8b8
    void setSleepLinearVelocity(NxReal threshold) override;
    void wakeUp(NxReal wakeCounterValue) override;
    void putToSleep() override;
    void setFlags(u32 flags) override;
    u32 getFlags() const override { return Core->GetFlags(); }    // 8296fc68
    void setName(const char* name) override;
    void addForceAtVertex(const NxVec3& force, u32 vertexId, NxForceMode mode) override;
    void addForceAtPos(const NxVec3& position, const NxVec3& force, NxReal radius, NxForceMode mode) override;
    bool overlapAABBTriangles(const NxBounds3& bounds, u32& nb, const u32*& indices) const override { return Core->OverlapTriangles(bounds, nb, indices); }    // 82970898
    NxScene& getScene() const override;
    const char* getName() const override;

    NpSceneLock* Lock = nullptr;                        // 0c
    NpSceneLock* SecondLock = nullptr;                  // 10

private:
    template<class Body>
    void Locked(const char* function, int line, const Body& body) const;

    ClothCore* Core;                                    // 14
    NxScene* OwnerScene;                                // 18
};
