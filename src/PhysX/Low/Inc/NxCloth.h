// cloth, as a user of the sdk sees it.
#pragma once

#include "NpActor.h"
#include "NxShapeDescs.h"

class NxCloth;
class NxScene;
class NxShape;
class ClothMeshBuilder;
class NxStream;
struct NxClothMeshDesc;
struct NxRay;

class NxClothMesh
{
public:
    virtual ~NxClothMesh() = default;
    virtual bool saveToDesc(NxClothMeshDesc& desc) const = 0;               // 04
    virtual bool load(NxStream& stream) = 0;                                // 08
    virtual u32 getReferenceCount() const = 0;                              // 0c
    virtual ClothMeshBuilder* GetCore() const = 0;                          // the member at 10
};

enum NxClothFlag : u32
{
    NX_CLF_PRESSURE = 0x1,
    NX_CLF_STATIC = 0x2,
    NX_CLF_DISABLE_COLLISION = 0x4,
    NX_CLF_SELFCOLLISION = 0x8,
    NX_CLF_VISUALIZATION = 0x10,
    NX_CLF_GRAVITY = 0x20,
    NX_CLF_BENDING = 0x40,
    NX_CLF_BENDING_ORTHO = 0x80,
    NX_CLF_DAMPING = 0x100,
    NX_CLF_COLLISION_TWOWAY = 0x200,
    NX_CLF_TEARABLE = 0x1000,
    NX_CLF_HARDWARE = 0x2000,
    NX_CLF_COMDAMPING = 0x4000,
};

// where the sdk writes the cloth after each step. all of it belongs to the user
struct NxMeshData
{
    void* verticesPosBegin = nullptr;           // 00
    void* verticesNormalBegin = nullptr;        // 04
    u32 verticesPosByteStride = 0;              // 08
    u32 verticesNormalByteStride = 0;           // 0c
    u32 maxVertices = 0;                        // 10
    u32* numVerticesPtr = nullptr;              // 14
    void* indicesBegin = nullptr;               // 18
    u32 indicesByteStride = 0;                  // 1c
    u32 maxIndices = 0;                         // 20
    u32* numIndicesPtr = nullptr;               // 24
    void* parentIndicesBegin = nullptr;         // 28
    u32 parentIndicesByteStride = 0;            // 2c
    u32 maxParentIndices = 0;                   // 30
    u32* numParentIndicesPtr = nullptr;         // 34
    u32* dirtyBufferFlagsPtr = nullptr;         // 38
    u32 flags = 0;                              // 3c
};

struct NxClothDesc
{
    NxClothMesh* clothMesh = nullptr;           // 00
    NxMat34 globalPose;                         // 04
    NxReal thickness = 0.01f;                   // 34
    NxReal density = 1.0f;                      // 38
    NxReal bendingStiffness = 1.0f;             // 3c
    NxReal stretchingStiffness = 1.0f;          // 40
    NxReal dampingCoefficient = 0.5f;           // 44
    NxReal friction = 0.5f;                     // 48
    NxReal pressure = 1.0f;                     // 4c
    NxReal tearFactor = 1.5f;                   // 50
    NxReal collisionResponseCoefficient = 0.2f; // 54
    NxReal attachmentResponseCoefficient = 0.2f;    // 58
    NxReal attachmentTearFactor = 1.5f;         // 5c
    u32 solverIterations = 5;                   // 60
    NxVec3 externalAcceleration = NxVec3(0.0f, 0.0f, 0.0f); // 64
    NxReal wakeUpCounter = 0.4f;                // 70
    NxReal sleepLinearVelocity = 0.0f;          // 74
    NxMeshData meshData;                        // 78
    u16 collisionGroup = 0;                     // b8
    NxGroupsMask groupsMask;                    // bc
    u32 flags = NX_CLF_GRAVITY;                 // cc
    void* userData = nullptr;                   // d0
    const char* name = nullptr;                 // d4

    bool isValid() const;
};

class NxCloth
{
public:
    virtual ~NxCloth() = default;
    virtual bool saveToDesc(NxClothDesc& desc) const = 0;                   // 04
    virtual NxClothMesh* getClothMesh() const = 0;                          // 08
    virtual void setBendingStiffness(NxReal stiffness) = 0;                 // 0c
    virtual NxReal getBendingStiffness() const = 0;                         // 10
    virtual void setStretchingStiffness(NxReal stiffness) = 0;              // 14
    virtual NxReal getStretchingStiffness() const = 0;                      // 18
    virtual void setDampingCoefficient(NxReal dampingCoefficient) = 0;      // 1c
    virtual NxReal getDampingCoefficient() const = 0;                       // 20
    virtual void setFriction(NxReal friction) = 0;                          // 24
    virtual NxReal getFriction() const = 0;                                 // 28
    virtual void setPressure(NxReal pressure) = 0;                          // 2c
    virtual NxReal getPressure() const = 0;                                 // 30
    virtual void setTearFactor(NxReal factor) = 0;                          // 34
    virtual NxReal getTearFactor() const = 0;                               // 38
    virtual void setAttachmentTearFactor(NxReal factor) = 0;                // 3c
    virtual NxReal getAttachmentTearFactor() const = 0;                     // 40
    virtual void setThickness(NxReal thickness) = 0;                        // 44
    virtual NxReal getThickness() const = 0;                                // 48
    virtual NxReal getDensity() const = 0;                                  // 4c
    virtual u32 getSolverIterations() const = 0;                            // 50
    virtual void setSolverIterations(u32 iterations) = 0;                   // 54
    virtual void getWorldBounds(NxBounds3& bounds) const = 0;               // 58
    virtual void attachToShape(const NxShape* shape, u32 attachmentFlags) = 0; // 5c
    virtual void attachToCollidingShapes(u32 attachmentFlags) = 0;          // 60
    virtual void detachFromShape(const NxShape* shape) = 0;                 // 64
    virtual void attachVertexToShape(u32 vertexId, const NxShape* shape, const NxVec3& localPos, u32 attachmentFlags) = 0; // 68
    virtual void attachVertexToGlobalPosition(u32 vertexId, const NxVec3& pos) = 0; // 6c
    virtual void freeVertex(u32 vertexId) = 0;                              // 70
    virtual bool tearVertex(u32 vertexId, const NxVec3& normal) = 0;        // 74
    virtual bool raycast(const NxRay& worldRay, NxVec3& hit, u32& vertexId) const = 0; // 78
    virtual void setGroup(u16 collisionGroup) = 0;                          // 7c
    virtual u16 getGroup() const = 0;                                       // 80
    virtual void setGroupsMask(const NxGroupsMask& groupsMask) = 0;         // 84
    virtual NxGroupsMask getGroupsMask() const = 0;                         // 88
    virtual void setMeshData(const NxMeshData& meshData) = 0;               // 8c
    virtual NxMeshData getMeshData() const = 0;                             // 90
    virtual void setPositions(void* buffer, u32 byteStride) = 0;            // 94
    virtual void getPositions(void* buffer, u32 byteStride) const = 0;      // 98
    virtual void setVelocities(void* buffer, u32 byteStride) = 0;           // 9c
    virtual void getVelocities(void* buffer, u32 byteStride) const = 0;     // a0
    virtual u32 getNumberOfParticles() const = 0;                           // a4
    virtual u32 getStateByteSize() const = 0;                               // a8
    virtual void saveStateToStream(NxStream& stream) const = 0;             // ac
    virtual void loadStateFromStream(NxStream& stream) = 0;                 // b0
    virtual void setCollisionResponseCoefficient(NxReal coefficient) = 0;   // b4
    virtual NxReal getCollisionResponseCoefficient() const = 0;             // b8
    virtual void setAttachmentResponseCoefficient(NxReal coefficient) = 0;  // bc
    virtual NxReal getAttachmentResponseCoefficient() const = 0;            // c0
    virtual void setExternalAcceleration(NxVec3 acceleration) = 0;          // c4
    virtual NxVec3 getExternalAcceleration() const = 0;                     // c8
    virtual bool isSleeping() const = 0;                                    // cc
    virtual NxReal getSleepLinearVelocity() const = 0;                      // d0
    virtual void setSleepLinearVelocity(NxReal threshold) = 0;              // d4
    virtual void wakeUp(NxReal wakeCounterValue) = 0;                       // d8
    virtual void putToSleep() = 0;                                          // dc
    virtual void setFlags(u32 flags) = 0;                                   // e0
    virtual u32 getFlags() const = 0;                                       // e4
    virtual void setName(const char* name) = 0;                             // e8
    virtual void addForceAtVertex(const NxVec3& force, u32 vertexId, NxForceMode mode) = 0; // ec
    virtual void addForceAtPos(const NxVec3& position, const NxVec3& force, NxReal radius, NxForceMode mode) = 0; // f0
    virtual bool overlapAABBTriangles(const NxBounds3& bounds, u32& nb, const u32*& indices) const = 0; // f4
    virtual NxScene& getScene() const = 0;                                  // f8
    virtual const char* getName() const = 0;                                // fc

    void* userData = nullptr;   // 04
};
