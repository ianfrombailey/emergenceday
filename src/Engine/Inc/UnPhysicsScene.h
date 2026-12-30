// the world's bodies in the physics sdk. it works in its own scale: 50 units are one meter.
#pragma once

#include "UnMatrix.h"
#include "UnNavigation.h"

#include "NpActor.h"
#include "NxJoints.h"
#include "NxScene.h"
#include "NxStream.h"

#include <atomic>
#include <mutex>

constexpr FLOAT U2PScale = 0.02f;
constexpr FLOAT P2UScale = 50.f;
constexpr FLOAT PhysSkinWidth = 0.025f; // meters
constexpr INT CurrentCachedPhysDataVersion = 0x02050007; // 82bbea40

inline NxVec3 U2NVector(const FVector& v) { return { v.X, v.Y, v.Z }; }
inline FVector N2UVector(const NxVec3& v) { return MakeVector(v.x, v.y, v.z); }
inline NxQuat U2NQuat(const FQuat& v)
{
    NxQuat q;
    q.x = v.X;
    q.y = v.Y;
    q.z = v.Z;
    q.w = v.W;
    return q;
}
inline NxVec3 U2NPosition(const FVector& v) { return U2NVector(v * U2PScale); }
inline FVector N2UPosition(const NxVec3& v) { return N2UVector(v) * P2UScale; }
// the engine keeps the axes of a matrix in rows, the sdk in columns
NxMat34 U2NTransform(const FMatrix& m);
bool IsSamePose(const NxMat34& a, const NxMat34& b); // 82579d50
FMatrix N2UTransform(const NxMat34& pose);

enum ESceneIndex { PHYS_SCENE_Software, PHYS_SCENE_Hardware, PHYS_SCENE_Count };

// the groups shapes are in
enum ERBCollisionGroup {
    RBGROUP_Default = 0,
    RBGROUP_Vehicle = 1,
    RBGROUP_IgnoreVehicles = 2,
    RBGROUP_Water = 3,
    RBGROUP_HoverWheel = 4,
    RBGROUP_Nothing = 5,
    RBGROUP_Pawn = 6,
    RBGROUP_IgnorePawns = 7,
    RBGROUP_OnlyPawns = 8,
};

// the groups actors are in
constexpr u16 ACTORGROUP_NotifyCollision = 2;

struct FPhysScenes {
    NxScene* Scenes[PHYS_SCENE_Count] = {};
};

// a contact between two bodies that scripts want to know of
struct FCollisionNotifyInfo {
    UBOOL bCallEvent0 = 0;                    // 0x00
    UBOOL bCallEvent1 = 0;                    // 0x04
    FRigidBodyCollisionInfo Info0;            // 0x08
    FRigidBodyCollisionInfo Info1;            // 0x14
    TArray<FRigidBodyContactInfo> Contacts;   // 0x20
};

class FRBPhysScene {
public:
    // 82483168: the number the scenes have for a material, made at the first use
    u16 FindPhysMaterialIndex(UPhysicalMaterial* material);
    // port: for a material that is about to be freed
    void ForgetPhysMaterial(const UPhysicalMaterial* material);
    // 82579560 with the index of this scene
    NxScene* GetNxScene(INT scene) const;

    TMap<FName, DWORD> MaterialMap;                   // 0x00
    TArray<DWORD> UnusedMaterials;                    // 0x14
    TArray<FCollisionNotifyInfo> PendingCollisions;   // 0x20
    INT NumSubSteps = 0;                              // 0x2c
    INT SceneIndex = -1;                              // 0x30
    TArray<void*> Unused34;                           // 0x34
};

// null for any other type of joint
inline NxD6Joint* GetD6Joint(NxJoint* joint) { return joint && joint->getType() == NX_JOINT_D6 ? static_cast<NxD6Joint*>(joint) : nullptr; }

// 82579560: null when the scenes are gone
FPhysScenes* FindPhysScenes(INT sceneIndex);
NxScene* FindNxScene(INT sceneIndex, INT scene);
// 825795d8
UBOOL HasHardwareScene();
// 82579638
UBOOL IsHardwareScene(const NxScene& scene);
// 8257a268: whether every page of the triangle meshes of an actor is in the memory of the hardware, brings in what is missing
UBOOL MapMeshPages(NxActor* actor);

void InitGameRBPhys();                                                       // 82482458
FRBPhysScene* CreateRBPhysScene(const FVector& gravity);                     // 82482718
void DestroyRBPhysScene(FRBPhysScene* scene);                                // 82482c58
void StartWorldRBPhysFrame(UWorld* world, FLOAT deltaSeconds);               // 82481800
void StartRBPhysScene(FRBPhysScene* scene, FLOAT deltaSeconds, FLOAT maxTimeStep); // 82482dc0
void WaitRBPhysScene(FRBPhysScene* scene);                                   // 82482f10
// port: the step is begun at a tick's end and runs while the frame is handed to the renderer; its results are taken at the next
// tick's start, or earlier by the first call that reads or writes a body. EDAY_PHYSICS_IN_TICK=1: begun and waited for inside the tick
UBOOL StepsRBPhysAcrossFrames();
void StartWorldRBPhysFrameAcross(UWorld* world, FLOAT deltaSeconds);
// takes the results of a step that runs across the frames, if there is one. where: counted for the log (0 the tick's start)
void SettleRBPhys(INT where = 1);
void DrawRBPhysDebugLines(FRBPhysScene* scene, ULineBatchComponent* lineBatcher); // 8247ff80
void DispatchRBCollisions(FRBPhysScene* scene);                              // 82483040
UBOOL ExecRBCommands(const TCHAR* cmd, FOutputDevice& ar);                   // 82483438

void MakeConvexCookedData(FKCachedConvexData& cookedData, const FKAggregateGeom& geom, const FVector& scale); // 82572f98
void MakeStaticMeshCookedData(TArray<BYTE>& cookedData, UStaticMesh* mesh, const FVector& scale);             // 82574078
void CookTriangleMesh(struct NxTriangleMeshDesc& desc, TArray<BYTE>& cookedData);
NxActorDesc* InstanceNovodexGeom(const FKAggregateGeom& geom, const FVector& scale3D, const FKCachedConvexData* cookedData); // 82573258

// the state of a body as it is sent to other machines
struct FRigidBodyState;
void ReadBodyState(const NxActor* actor, FRigidBodyState& state);
NxVec3 GetNetLinearVelocity(const FRigidBodyState& state);
NxVec3 GetNetAngularVelocity(const FRigidBodyState& state);

URB_BodyInstance* NewBodyInstance(); // 8241aea0
void AddRadialImpulseToActor(NxActor* actor, const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange); // 82414120
void AddRadialForceToActor(NxActor* actor, const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff); // 82414280
void AddImpulseToInstance(const FVector& impulse, const FVector& position, UBOOL bVelChange, NxActor* body); // 82415400
void AddForceToInstance(const FVector& force, const FVector& position, NxActor* body); // 82415be8

extern NxPhysicsSDK* GNovodexSDK; // 82bfaa44
extern INT GNumPhysXConvexMeshes; // 82bfaa48
extern INT GNumPhysXTriMeshes;    // 82bfaa4c

// what goes at the start of the next frame, when no simulation can be using it
extern TArray<NxActor*> GPendingKillActors;              // 82c0da70
extern TArray<NxConvexMesh*> GPendingKillConvexMeshes;   // 82c0da7c
extern TArray<NxTriangleMesh*> GPendingKillTriMeshes;    // 82c0da88
extern TArray<NpCCDSkeleton*> GPendingKillCCDSkeletons;  // 82c0da94
extern TArray<NxClothMesh*> GPendingKillClothMeshes;     // 82c0daa0

// 820fb618: cooked data in an array. writes go to its end, reads go through it once.
class FNxMemoryBuffer final : public NxStream {
public:
    explicit FNxMemoryBuffer(TArray<BYTE>* data) : Data(data) {}

    NxU8 readByte() const override;       // 82579dd8
    u16 readWord() const override;        // 82579e10
    NxU32 readDword() const override;     // 82579e48
    f32 readFloat() const override;       // 82579e80
    f64 readDouble() const override;      // 82579eb8
    void readBuffer(void* buffer, NxU32 size) const override;          // 82579ef0
    NxStream& storeByte(NxU8 value) override;     // 82579f50
    NxStream& storeWord(u16 value) override;      // 82579f98
    NxStream& storeDword(NxU32 value) override;   // 82579fe0
    NxStream& storeFloat(f32 value) override;     // 8257a028
    NxStream& storeDouble(f64 value) override;    // 8257a070
    NxStream& storeBuffer(const void* buffer, NxU32 size) override;    // 8257a0b8

private:
    template <class T> T Read() const;

    TArray<BYTE>* Data;       // 0x04
    mutable INT ReadPos = 0;  // 0x08
};
