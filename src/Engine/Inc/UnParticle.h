// the runtime side of the particle system: particles, their payloads and the instances of emitters.
#pragma once

#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnMath.h"
#include <cmath>

// the head of every particle. payloads of modules and of the emitter's type follow it, ParticleStride apart.
struct FBaseParticle {
    FVector OldLocation;
    FLOAT RelativeTime; // 0 at birth, over 1 is dead
    FVector Location;
    FLOAT OneOverMaxLifetime;
    FVector BaseVelocity;
    FLOAT Rotation; // radians
    FVector Velocity;
    FLOAT BaseRotationRate;
    FVector BaseSize;
    FLOAT RotationRate;
    FVector Size;
    DWORD Flags;
    FLinearColor Color;
    FLinearColor BaseColor;
};
constexpr DWORD PARTICLE_Frozen = 1;
constexpr DWORD PARTICLE_IgnoreCollisions = 2;
constexpr DWORD PARTICLE_FreezeTranslation = 4;
constexpr DWORD PARTICLE_FreezeRotation = 8;

// follows the particles of mesh emitters, in turns times 360
struct FMeshRotationPayloadData {
    FVector Rotation;
    FVector RotationRate;
    FVector RotationRateBase;
};

struct FParticleEmitterInstanceType {
    const TCHAR* Name;
    const FParticleEmitterInstanceType* Super;
};

// FParticleEmitterInstance in the original, script has an empty struct of that name
struct FEmitterInstance {
    static const FParticleEmitterInstanceType StaticType;

    FEmitterInstance() : bKillOnDeactivate(0), bKillOnCompleted(0) {} // 82461c40
    virtual ~FEmitterInstance(); // 0x0, 82461d08
    virtual const FParticleEmitterInstanceType* GetType() const { return &StaticType; } // 0x4, 8246cc80

    bool IsA(const FParticleEmitterInstanceType& type) const
    {
        for (const FParticleEmitterInstanceType* t = GetType(); t; t = t->Super)
            if (t == &type)
                return true;
        return false;
    }
    FBaseParticle* GetParticle(INT index) const
    {
        return reinterpret_cast<FBaseParticle*>(ParticleData + ParticleIndices[index] * ParticleStride);
    }
    // 824641e0: null when index is not that of a live particle
    FBaseParticle* GetLiveParticle(INT index) const { return index >= 0 && index < ActiveParticles ? GetParticle(index) : nullptr; }
    BYTE* GetModuleInstanceData(UParticleModule* module);
    // the particle that is being spawned, it is counted once its modules are through
    FBaseParticle* GetNewParticle() const { return GetParticle(ActiveParticles); }

    // an instance that is done goes away on its own when these are set
    void SetKillOnDeactivate(UBOOL kill) { bKillOnDeactivate = kill; } // 0x8, 82461d90
    void SetKillOnCompleted(UBOOL kill) { bKillOnCompleted = kill; }   // 0xc, 82461da0
    virtual void InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL clearResources = 1); // 0x10, 82461db0
    virtual void Init();                                              // 0x14, 82461dc0
    virtual void Resize(INT newMaxActiveParticles, UBOOL setPeak = 1); // 0x18, 824623d0
    virtual void Tick(FLOAT deltaTime, UBOOL bSuppressSpawning);      // 0x1c, 824624d8
    // between two levels of detail, multiplier is the share of level
    virtual void TickLOD(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT deltaTime, UBOOL bSuppressSpawning); // 0x20, 824629a0
    void Rewind();                                                    // 0x24, 82462f00
    FBox GetBoundingBox() const { return ParticleBoundingBox; }       // 0x28, 82462f28
    // moves the particles, the box holds them all
    virtual void UpdateBoundingBox(FLOAT deltaTime);                  // 0x2c, 82462f50
    virtual DWORD RequiredBytes();                                       // 0x30, 82463338
    DWORD CalculateParticleStride(DWORD stride) const { return stride; } // 0x38, 8247ef50
    void ResetBurstList();                                            // 0x3c, 82463480
    // the rate that the bursts whose time has come add in deltaTime, their particles are counted in burst
    FLOAT GetCurrentBurstRateOffset(FLOAT& deltaTime, INT& burst); // 0x40, 82463528
    FLOAT GetCurrentBurstRateOffset(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT& deltaTime, INT& burst); // 0x44, 82463648
    // spawns rate particles a second or burst if that is more, returns what is left of a particle for the next frame
    virtual FLOAT Spawn(FLOAT oldLeftover, FLOAT rate, FLOAT deltaTime, INT burst = 0, FLOAT burstTime = 0.f); // 0x48, 82463868
    virtual FLOAT SpawnLOD(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT oldLeftover, FLOAT rate,
                           FLOAT deltaTime, INT burst = 0, FLOAT burstTime = 0.f); // 0x4c, 82463b78
    virtual void PreSpawn(FBaseParticle& particle);                // 0x50, 82463ef0
    virtual UBOOL HasCompleted();                                  // 0x54, 82463f78
    // interpolation is the place between the old and the new location of the instance
    virtual void PostSpawn(FBaseParticle& particle, FLOAT interpolation, FLOAT spawnTime); // 0x58, 82464018
    virtual void KillParticles();                                  // 0x5c, 824683e0, those that are dead
    virtual void RemovedFromScene() {}                             // 0x60, 82482408
    void KillAllParticles();                                       // 82464178
    virtual void GetAllocatedSize(INT& used, INT& allocated);      // 0x6c, 8246cde0
    // what the renderer draws, null when there is nothing
    virtual struct FDynamicEmitterDataBase* GetDynamicData(UBOOL bSelected) { return nullptr; } // 0x68, 82790788
    void SetupEmitterDuration();                                   // 82464220
    // the payload of the first level's module in every particle
    INT GetModuleDataOffset(UParticleModule* module)
    {
        const DWORD* offset = ModuleOffsets.Find(module);
        return offset ? *offset : 0;
    }

    UParticleEmitter* SpriteTemplate = nullptr;
    UParticleSystemComponent* Component = nullptr;
    INT CurrentLODLevelIndex = 0;
    UParticleLODLevel* CurrentLODLevel = nullptr;
    INT TypeDataOffset = 0;
    INT SubUVDataOffset = 0; // of the payload of the sub image modules
    FVector Location{};
    BITFIELD bKillOnDeactivate : 1;
    BITFIELD bKillOnCompleted : 1;
    BYTE* ParticleData = nullptr;
    WORD* ParticleIndices = nullptr;
    TMap<UParticleModule*, DWORD> ModuleOffsets;
    // what modules keep once per instance
    BYTE* InstanceData = nullptr;
    DWORD InstancePayloadSize = 0;
    TMap<UParticleModule*, DWORD> ModuleInstanceOffsets;
    INT PayloadOffset = 0; // of the payloads in a particle
    INT ParticleSize = 0;
    INT ParticleStride = 0;
    INT ActiveParticles = 0;
    INT MaxActiveParticles = 0;
    FLOAT SpawnFraction = 0.f; // of the next particle
    FLOAT SecondsSinceCreation = 0.f;
    FLOAT EmitterTime = 0.f;
    FVector OldLocation{};
    FBox ParticleBoundingBox{};
    // for each level of detail, which bursts were fired in this loop
    TArray<TArray<UBOOL>> BurstFired;
    INT LoopCount = 0;
    UBOOL IsRenderDataDirty = 0;
    UParticleModuleOrientationAxisLock* ModuleAxisLock = nullptr;
    // the length of a loop at the level in use, and for every level
    FLOAT EmitterDuration = 0.f;
    TArray<FLOAT> EmitterDurations;
    INT TrianglesToRender = 0;
    INT MaxVertexIndex = 0;

protected:
    void ResetParticles(FLOAT deltaTime);
    void StoreLocation();
    FLOAT AdvanceEmitterTime(const UParticleModuleRequired& required, FLOAT deltaTime, FLOAT duration);
    void MakeRoom(INT number, FLOAT deltaTime);
    UBOOL MaySpawn(const UParticleModuleRequired& required, FLOAT duration, UBOOL firstFrame) const;
    FVector GetParticleScale() const;
    UParticleLODLevel* GetDrawnLevel();
    void KillParticle(INT i);
    void FinishBoundingBox(FLOAT border);
    void FillDynamicData(struct FDynamicSpriteEmitterDataBase& data, const UParticleLODLevel& level, UBOOL bSelected) const;
};

struct FParticleMeshEmitterInstance : FEmitterInstance {
    static const FParticleEmitterInstanceType StaticType;
    const FParticleEmitterInstanceType* GetType() const override { return &StaticType; } // 8246cc70

    void InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL clearResources = 1) override; // 82464da0
    void Init() override;                                             // 82464f28
    void Resize(INT newMaxActiveParticles, UBOOL setPeak = 1) override; // 82465348
    void Tick(FLOAT deltaTime, UBOOL bSuppressSpawning) override;     // 82465508
    void TickLOD(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT deltaTime, UBOOL bSuppressSpawning) override; // 82465708
    void UpdateBoundingBox(FLOAT deltaTime) override;                 // 82465888
    DWORD RequiredBytes() override;                                   // 82465d50
    void PostSpawn(FBaseParticle& particle, FLOAT interpolation, FLOAT spawnTime) override; // 82465d90
    FDynamicEmitterDataBase* GetDynamicData(UBOOL bSelected) override; // 82465e78

    UParticleModuleTypeDataMesh* MeshTypeData = nullptr;
    INT MeshComponentIndex = -1; // in the component's SMComponents
    void TurnMeshes(FLOAT deltaTime);
    UBOOL MeshRotationActive = 0;
    INT MeshRotationOffset = 0;

    FMeshRotationPayloadData* GetRotation(FBaseParticle* particle) const
    {
        return reinterpret_cast<FMeshRotationPayloadData*>(reinterpret_cast<BYTE*>(particle) + MeshRotationOffset);
    }
};

struct FParticleSpriteEmitterInstance : FEmitterInstance {
    FDynamicEmitterDataBase* GetDynamicData(UBOOL bSelected) override; // 82464428
};

struct FParticleSubUVEmitterInstance : FEmitterInstance {
    static const FParticleEmitterInstanceType StaticType;
    const FParticleEmitterInstanceType* GetType() const override { return &StaticType; } // 8246cdd0
    void KillParticles() override;                                   // 82464738
    FDynamicEmitterDataBase* GetDynamicData(UBOOL bSelected) override; // 82464a28
};

// the beams of the second kind. the ends that game code sets are kept for each beam.
struct FParticleBeam2EmitterInstance : FEmitterInstance {
    static const FParticleEmitterInstanceType StaticType;
    const FParticleEmitterInstanceType* GetType() const override { return &StaticType; } // 8246cd08

    // game code still calls these three, the values come from the modules
    virtual void SetBeamType(INT newMethod) {}              // 0x70
    virtual void SetTessellationFactor(FLOAT newFactor) {}  // 0x74
    virtual void SetEndPoint(const FVector& newEndPoint);   // 0x78, 82466748
    virtual void SetDistance(FLOAT distance) {}             // 0x7c
    virtual void SetSourcePoint(const FVector& newSourcePoint, INT sourceIndex);     // 0x80, 824667b8
    virtual void SetSourceTangent(const FVector& newTangentPoint, INT sourceIndex);  // 0x84, 82466850
    virtual void SetSourceStrength(FLOAT newSourceStrength, INT sourceIndex);        // 0x88, 824668e8
    virtual void SetTargetPoint(const FVector& newTargetPoint, INT targetIndex);     // 0x8c, 82466968
    virtual void SetTargetTangent(const FVector& newTangentPoint, INT targetIndex);  // 0x90, 82466a00
    virtual void SetTargetStrength(FLOAT newTargetStrength, INT targetIndex);        // 0x94, 82466a98

    TArray<FVector> UserSetSourceArray;           // 0x118
    TArray<FVector> UserSetSourceTangentArray;    // 0x124
    TArray<FLOAT> UserSetSourceStrengthArray;     // 0x130
    TArray<FLOAT> UserSetTargetStrengthArray;     // 0x160
    TArray<FVector> UserSetTargetArray;           // 0x180
    TArray<FVector> UserSetTargetTangentArray;    // 0x18c
};

// a copy of an emitter's particles for the renderer
enum EDynamicEmitterType { DET_Sprite = 1, DET_SubUV = 2, DET_Mesh = 3 };
struct FDynamicEmitterDataBase {
    explicit FDynamicEmitterDataBase(EDynamicEmitterType type) : Type(type) {}
    virtual ~FDynamicEmitterDataBase() = default; // 8246cfc8
    EDynamicEmitterType Type;
};
struct FDynamicSpriteEmitterDataBase : FDynamicEmitterDataBase {
    FDynamicSpriteEmitterDataBase(EDynamicEmitterType type, INT maxParticles, INT stride, FMaterialInstance* material, INT maxDrawCount);
    ~FDynamicSpriteEmitterDataBase() override;
    FDynamicSpriteEmitterDataBase(const FDynamicSpriteEmitterDataBase&) = delete;

    INT ActiveParticles = 0;
    INT MaxParticles;
    INT ParticleStride;
    BYTE* ParticleData = nullptr;
    WORD* ParticleIndices = nullptr;
    FVector Scale = {1.f, 1.f, 1.f};
    FMaterialInstance* Material;
    UBOOL bSelected = 0;
    BYTE ScreenAlignment = 0;
    UBOOL bUseLocalSpace = 0;
    UBOOL bLockAxis = 0;
    BYTE LockAxisFlag = 0;
    INT MaxDrawCount; // -1: all of them
};
struct FDynamicSpriteEmitterData : FDynamicSpriteEmitterDataBase {
    FDynamicSpriteEmitterData(INT maxParticles, INT stride, FMaterialInstance* material, INT maxDrawCount) // 8246d438
        : FDynamicSpriteEmitterDataBase(DET_Sprite, maxParticles, stride, material, maxDrawCount) {}
    INT VertexCount = 0;
    INT IndexCount = 0;
    INT IndexStride = 0;
};
struct FDynamicSubUVEmitterData : FDynamicSpriteEmitterDataBase {
    FDynamicSubUVEmitterData(INT maxParticles, INT stride, FMaterialInstance* material, INT maxDrawCount) // 8246d258
        : FDynamicSpriteEmitterDataBase(DET_SubUV, maxParticles, stride, material, maxDrawCount) {}
    INT SubUVDataOffset = 0;
    INT SubImages_Horizontal = 0;
    INT SubImages_Vertical = 0;
    UBOOL bDirectUV = 0;
    INT VertexCount = 0;
    INT IndexCount = 0;
    INT IndexStride = 0;
};
struct FDynamicMeshEmitterData : FDynamicSpriteEmitterDataBase {
    struct FElement {
        UMaterialInstance* Material;
        INT LightingType; // 0 no light, 1 lit, 2 with a shadow of its own
    };
    struct FLOD {
        FLOD(UStaticMeshComponent* component, INT level); // 82589c00
        TArray<FElement> Elements;
    };
    FDynamicMeshEmitterData(INT maxParticles, INT stride, FMaterialInstance* material, BYTE interpolationMethod, INT subUVDataOffset,
                            UStaticMesh* mesh, UStaticMeshComponent* component, INT maxDrawCount); // 825899f8
    BYTE InterpolationMethod;
    INT SubUVDataOffset;
    INT SubImages_Horizontal = 0;
    INT SubImages_Vertical = 0;
    FVector LastFrameLocation{};
    UBOOL bScaleUV = 0;
    INT MeshRotationOffset = 0;
    BYTE MeshAlignment = 0;
    UBOOL bMeshRotationActive = 0;
    UStaticMesh* StaticMesh;
    TArray<FLOD> LODs;
};

// the particles of all instances of a component for one frame
struct FParticleDynamicData {
    explicit FParticleDynamicData(UParticleSystemComponent* component); // 82588cd0
    virtual ~FParticleDynamicData(); // 0x0, 82590f50
    TArray<FDynamicEmitterDataBase*> Emitters;
};
// the settings of a frame and the point it is seen from, only what the particles read
struct FSceneViewFamily {
    QWORD ShowFlags; // 0x14
};
struct FSceneView {
    const FSceneViewFamily* Family; // 0x0
};
// what a primitive draws, owned by the rendering thread
struct FPrimitiveSceneProxy {
    virtual ~FPrimitiveSceneProxy() = default;
};
struct FParticleSystemSceneProxy : FPrimitiveSceneProxy {
    explicit FParticleSystemSceneProxy(const UParticleSystemComponent* component); // 82589d90
    void UpdateData(FParticleDynamicData* data); // 8258a758
    void SetDynamicData(FParticleDynamicData* data); // 8258a820, on the rendering thread
    FParticleDynamicData* DynamicData = nullptr;     // 0x124
    FParticleDynamicData* LastDynamicData = nullptr; // 0x128
    BYTE LODMethod = 0;                              // 0x15c
    FLOAT PendingLODDistance = 0.f;                  // 0x160, from the camera
};
// the head of a primitive's scene info
struct FParticleSceneInfoHead {
    FParticleSystemSceneProxy* Proxy; // 0x8
};

// the components whose particles have to go to the renderer in this frame
struct FParticleDataManager {
    void Add(UParticleSystemComponent* component); // 824e8890
    void Remove(UParticleSystemComponent* component);
    void Update(); // 824e87d8, once a frame
    TMap<UParticleSystemComponent*, UBOOL> Pending;
};
extern FParticleDataManager GParticleDataManager;
extern UBOOL GIsAllowingParticles;

inline FEmitterInstance* GetEmitterInstance(const UParticleSystemComponent* component, INT index)
{
    const TArray<void*>& instances = component->EmitterInstances;
    return index >= 0 && index < instances.Num() ? static_cast<FEmitterInstance*>(instances(index)) : nullptr;
}

// 824e7bc8: the instance as one of type T, null when it is not
template<class T>
T* CastEmitterInstance(FEmitterInstance* instance)
{
    return instance && instance->IsA(T::StaticType) ? static_cast<T*>(instance) : nullptr;
}

// a parameter value from the input range to the output range, mode is one of EDistributionParamMode
FLOAT MapParameter(FLOAT value, BYTE mode, FLOAT minInput, FLOAT maxInput, FLOAT minOutput, FLOAT maxOutput);

inline FVector Multiply(const FVector& a, const FVector& b) { return MakeVector(a.X * b.X, a.Y * b.Y, a.Z * b.Z); }
// the larger number, the second one when they do not compare
inline FLOAT Larger(FLOAT a, FLOAT b) { return a - b >= 0.f ? a : b; }
inline FLOAT GetLargestSide(const FVector& size) { return Larger(Larger(std::fabs(size.X), std::fabs(size.Y)), std::fabs(size.Z)); }
inline FLOAT WrapAngle(FLOAT radians) { return static_cast<FLOAT>(std::fmod(static_cast<DOUBLE>(radians), static_cast<DOUBLE>(6.2831855f))); }
void AddPoint(FBox& box, const FVector& point);
void AddBox(FBox& box, const FBox& other); // 82324778
FBox TransformBox(const FBox& box, const FMatrix& matrix); // 8238abd8

inline void MoveParticle(FBaseParticle& particle, FLOAT deltaTime)
{
    particle.OldLocation = particle.Location;
    if (particle.Flags & PARTICLE_Frozen)
        return;
    if (!(particle.Flags & PARTICLE_FreezeTranslation))
        particle.Location = particle.Location + particle.Velocity * deltaTime;
    if (!(particle.Flags & PARTICLE_FreezeRotation))
        particle.Rotation = particle.RotationRate * deltaTime + particle.Rotation;
}

// calls f for every live particle that is not frozen, the newest first
template<class F>
void ForEachParticle(FEmitterInstance* owner, F f)
{
    BYTE* const data = owner->ParticleData;
    const INT stride = owner->ParticleStride;
    for (INT i = owner->ActiveParticles - 1; i >= 0; i--) {
        FBaseParticle& particle = *reinterpret_cast<FBaseParticle*>(data + owner->ParticleIndices[i] * stride);
        if (!(particle.Flags & PARTICLE_Frozen))
            f(particle);
    }
}

// a random number from 0 up to 1, from the seed that all distributions share
FLOAT DistributionRand();

// raw distributions: a baked table, or the distribution object when there is none
FLOAT GetValue(const FRawDistributionFloat& raw, FLOAT time, UObject* data = nullptr);
FVector GetValue(const FRawDistributionVector& raw, FLOAT time, UObject* data = nullptr, INT lastExtreme = 0);

// the value of this level of detail and the lower one, multiplier is the share of this one
inline FLOAT BlendLOD(FLOAT current, FLOAT lower, FLOAT multiplier) { return current * multiplier + lower * (1.f - multiplier); }
inline FVector BlendLOD(const FVector& current, const FVector& lower, FLOAT multiplier)
{
    return current * multiplier + lower * (1.f - multiplier);
}

// a module value at a time, blended with the same value of the lower level's module
template<class Raw>
auto BlendedValue(const Raw& current, const Raw& lower, FLOAT time, UObject* data, FLOAT multiplier)
{
    const auto a = GetValue(current, time, data);
    const auto b = GetValue(lower, time, data);
    return BlendLOD(a, b, multiplier);
}

inline FVector GetOrigin(const UPrimitiveComponent* component)
{
    return MakeVector(component->LocalToWorld.WPlane.X, component->LocalToWorld.WPlane.Y, component->LocalToWorld.WPlane.Z);
}
// the first instance of the component whose emitter has the name
inline FEmitterInstance* FindEmitterInstance(const UParticleSystemComponent* component, FName emitterName)
{
    for (INT i = 0; i < component->EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = static_cast<FEmitterInstance*>(component->EmitterInstances(i));
        if (instance && instance->SpriteTemplate->EmitterName == emitterName)
            return instance;
    }
    return nullptr;
}

// 82194768: makes v a unit vector, one that is too short stays as it is
inline UBOOL NormalizeInPlace(FVector& v)
{
    const FLOAT squareSum = Dot(v, v);
    if (squareSum == 1.f)
        return 1;
    if (squareSum < 1e-8f)
        return 0;
    v = v * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
    return 1;
}

inline void AddStartVelocity(FBaseParticle& particle, const FVector& velocity)
{
    particle.Velocity = particle.Velocity + velocity;
    particle.BaseVelocity = particle.BaseVelocity + velocity;
}

// starting in or on a primitive
inline FLOAT& Axis(FVector& v, INT axis) { return axis == 0 ? v.X : axis == 1 ? v.Y : v.Z; }
// the axes of a cylinder: two across and one along
struct FCylinderAxes {
    explicit FCylinderAxes(BYTE heightAxis)
        : Radial0(heightAxis == PMLPC_HEIGHTAXIS_X ? 1 : 0), Radial1(heightAxis <= PMLPC_HEIGHTAXIS_Y ? 2 : 1),
          Height(heightAxis <= PMLPC_HEIGHTAXIS_Y ? heightAxis : 2)
    {
    }
    INT Radial0, Radial1, Height;
};

// one axis of the direction, random between the sides that are allowed
FLOAT PickSide(FLOAT random, UBOOL positive, UBOOL negative);
FVector GetCylinderOffset(const FCylinderAxes& axes, FVector direction, FLOAT radius, FLOAT halfHeight, UBOOL surfaceOnly);
// moves the particle by offset from the start and returns the way from the start. offset is turned first when the particles are in the
// world, the start is not.
FVector PlaceParticle(FEmitterInstance* owner, UBOOL localSpace, FBaseParticle& particle, const FVector& start, const FVector& offset);

FLinearColor MakeLinearColor(const FColor& color);
FColor MakeRandomColor(); // 8238a870

// drawing for the previews of the editor
struct FPrimitiveDrawInterface {
    virtual void DrawLine(const FVector& start, const FVector& end, const FLinearColor& color, BYTE depthPriority) = 0; // 0x10
};
// x and y are the unit vectors of the plane of the circle, z of the cylinder is its length
void DrawWireCircle(FPrimitiveDrawInterface* pdi, const FVector& base, const FVector& x, const FVector& y, const FColor& color, FLOAT radius,
                    INT sides, BYTE depthPriority);
void DrawWireCylinder(FPrimitiveDrawInterface* pdi, const FVector& base, const FVector& x, const FVector& y, const FVector& z,
                      const FColor& color, FLOAT radius, FLOAT halfHeight, INT sides, BYTE depthPriority);
void DrawWireBox(FPrimitiveDrawInterface* pdi, const FBox& box, const FColor& color, BYTE depthPriority);
void DrawWireStar(FPrimitiveDrawInterface* pdi, const FVector& position, FLOAT size, const FColor& color, BYTE depthPriority);

// pushes the rigid body of a component, or of one of its bones, at a place in the world
void AddImpulseToBody(UPrimitiveComponent* component, FName boneName, const FVector& impulse, const FVector& location);

// the shortest turn between two unit vectors, and a turn as roll, pitch and yaw in degrees
FQuat FindQuatBetween(const FVector& from, const FVector& to);
FVector QuatToEuler(const FQuat& q);
