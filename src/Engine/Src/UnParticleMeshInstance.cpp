// the instances of emitters whose particles are meshes: they turn on three axes, and the materials are those of the mesh.
#include "UnParticle.h"
#include "UnClass.h"
#include "UnStaticMesh.h"

// 8238b6e0: the shortest turn from one unit vector to the other
FQuat FindQuatBetween(const FVector& from, const FVector& to)
{
    const FVector axis = MakeVector(to.Z * from.Y - to.Y * from.Z, to.X * from.Z - from.X * to.Z, from.X * to.Y - to.X * from.Y);
    const FLOAT length = std::sqrt(axis.Z * axis.Z + (axis.X * axis.X + axis.Y * axis.Y));
    if (!(length >= 0.0001))
        return MakeQuat(0.f, 0.f, 0.f, 1.f);
    constexpr DOUBLE pi = 3.1415927f;
    FLOAT angle = static_cast<FLOAT>(std::asin(static_cast<DOUBLE>(length < 1.f ? length : 1.f))); // rounding can pass 1
    if (from.Y * to.Y + from.X * to.X + from.Z * to.Z < 0.f)
        angle = static_cast<FLOAT>(pi - angle);
    const FLOAT half = angle * 0.5f;
    const FLOAT sine = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(half)));
    const FVector unit = axis * (1.f / length);
    return MakeQuat(unit.X * sine, unit.Y * sine, unit.Z * sine, static_cast<FLOAT>(std::cos(static_cast<DOUBLE>(half))));
}

// 8238b618: roll, pitch and yaw in degrees
FVector QuatToEuler(const FQuat& q)
{
    const FRotator rotation = MatrixRotator(MakeQuatMatrix(q, MakeVector(0.f, 0.f, 0.f)));
    constexpr FLOAT degrees = 360.f / 65536.f;
    return MakeVector(rotation.Roll * degrees, rotation.Pitch * degrees, rotation.Yaw * degrees);
}

// the rotation of a mesh whose x axis points along the way of the particle
static FVector GetVelocityRotation(FVector direction)
{
    NormalizeInPlace(direction);
    return QuatToEuler(FindQuatBetween(MakeVector(1.f, 0.f, 0.f), direction));
}
static UBOOL IsAlignedToVelocity(const UParticleEmitter* emitter)
{
    return static_cast<const UParticleSpriteEmitter*>(emitter)->ScreenAlignment == PSA_Velocity;
}

// 82464d00: empties its place in the component's list, the other instances keep theirs
FParticleMeshEmitterInstance::~FParticleMeshEmitterInstance()
{
    if (Component && MeshComponentIndex >= 0 && MeshComponentIndex < Component->SMComponents.Num()) {
        Component->SMComponents(MeshComponentIndex) = nullptr;
        MeshComponentIndex = -1;
    }
}

// 82464da0: the payload of rotations is used when a module or the alignment needs it
void FParticleMeshEmitterInstance::InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL)
{
    Component = component;
    SpriteTemplate = emitter;
    SetupEmitterDuration();
    const UParticleLODLevel* first = emitter->LODLevels.Num() > 0 ? emitter->LODLevels(0) : nullptr;
    MeshTypeData = static_cast<UParticleModuleTypeDataMesh*>(first->TypeDataModule);
    MeshRotationActive = IsAlignedToVelocity(emitter);
    for (INT i = 0; i < first->Modules.Num() && !MeshRotationActive; i++) {
        const UParticleModule* module = first->Modules(i);
        MeshRotationActive = module->IsA(UParticleModuleMeshRotationRate::StaticClass()) || module->IsA(UParticleModuleMeshRotation::StaticClass())
                             || module->IsA(UParticleModuleUberRainImpacts::StaticClass())
                             || module->IsA(UParticleModuleUberRainSplashA::StaticClass());
    }
}

// 82464f28: every material of the mesh gets an instance of its own in the component. the original also looks for emitters that are lit in
// another way than the component, and does nothing with the result.
void FParticleMeshEmitterInstance::Init()
{
    FEmitterInstance::Init();
    UStaticMesh* mesh = MeshTypeData->Mesh;
    if (!mesh)
        return;
    UStaticMeshComponent* meshComponent = nullptr;
    if (MeshComponentIndex != -1) {
        if (MeshComponentIndex < Component->SMComponents.Num())
            meshComponent = Component->SMComponents(MeshComponentIndex);
        if (!meshComponent)
            MeshComponentIndex = -1;
    }
    const TArray<FStaticMeshElement>& elements = mesh->LODModels(0).Elements;
    if (MeshComponentIndex == -1) {
        meshComponent = static_cast<UStaticMeshComponent*>(UObject::StaticConstructObject(UStaticMeshComponent::StaticClass(), Component));
        meshComponent->bAcceptsDecals = 0;
        meshComponent->CollideActors = 0;
        meshComponent->BlockActors = 0;
        meshComponent->BlockZeroExtent = 0;
        meshComponent->BlockNonZeroExtent = 0;
        meshComponent->BlockRigidBody = 0;
        meshComponent->Materials.AddZeroed(elements.Num());
        meshComponent->StaticMesh = mesh;
        meshComponent->CastShadow = MeshTypeData->CastShadows;
        meshComponent->bAcceptsLights = Component->bAcceptsLights;
        Component->SMComponents.AddItem(meshComponent);
        MeshComponentIndex = Component->SMComponents.Num() - 1;
    }
    for (INT i = 0; i < elements.Num(); i++) {
        UMaterialInstance* parent = elements(i).Material;
        if (!parent)
            continue;
        TArray<UMaterialInstance*>& materials = meshComponent->Materials;
        UMaterialInstanceConstant* instance = i < materials.Num() ? Cast<UMaterialInstanceConstant>(materials(i)) : nullptr;
        if (!instance) {
            instance = static_cast<UMaterialInstanceConstant*>(
                UObject::StaticConstructObject(UMaterialInstanceConstant::StaticClass(), meshComponent));
            if (i < materials.Num())
                materials(i) = instance;
            else
                materials.AddItem(instance);
        }
        instance->Parent = parent;
        instance->InitResources();
        instance->ObjectFlags |= RF_Transient;
    }
}

// 82465348
void FParticleMeshEmitterInstance::Resize(INT newMaxActiveParticles, UBOOL setPeak)
{
    const INT oldMax = MaxActiveParticles;
    FEmitterInstance::Resize(newMaxActiveParticles, setPeak);
    if (MeshRotationActive)
        for (INT i = oldMax; i < newMaxActiveParticles; i++)
            GetRotation(GetParticle(i))->RotationRateBase = MakeVector(0.f, 0.f, 0.f);
}

void FParticleMeshEmitterInstance::TurnMeshes(FLOAT deltaTime)
{
    if (MeshRotationActive)
        for (INT i = 0; i < ActiveParticles; i++) {
            FMeshRotationPayloadData& payload = *GetRotation(GetParticle(i));
            payload.Rotation = payload.Rotation + payload.RotationRate * deltaTime;
        }
}

// 82465508
void FParticleMeshEmitterInstance::Tick(FLOAT deltaTime, UBOOL bSuppressSpawning)
{
    if (MeshRotationActive)
        for (INT i = 0; i < ActiveParticles; i++) {
            FBaseParticle* particle = GetParticle(i);
            FMeshRotationPayloadData& payload = *GetRotation(particle);
            payload.RotationRate = payload.RotationRateBase;
            if (IsAlignedToVelocity(SpriteTemplate))
                payload.Rotation = GetVelocityRotation(particle->Velocity);
        }
    FEmitterInstance::Tick(deltaTime, bSuppressSpawning);
    TurnMeshes(deltaTime);
    if (ActiveParticles == 0 && bSuppressSpawning)
        RemovedFromScene();
}

// 82465708
void FParticleMeshEmitterInstance::TickLOD(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT deltaTime,
                                           UBOOL bSuppressSpawning)
{
    if (MeshRotationActive)
        for (INT i = 0; i < ActiveParticles; i++) {
            FMeshRotationPayloadData& payload = *GetRotation(GetParticle(i));
            payload.RotationRate = payload.RotationRateBase;
        }
    FEmitterInstance::TickLOD(level, lower, multiplier, deltaTime, bSuppressSpawning);
    TurnMeshes(deltaTime);
    if (ActiveParticles == 0 && bSuppressSpawning)
        RemovedFromScene();
}

// 82465888: the box holds the sphere around the mesh of every particle
void FParticleMeshEmitterInstance::UpdateBoundingBox(FLOAT deltaTime)
{
    if (!Component)
        return;
    const FVector scale = GetParticleScale();
    const FLOAT radius = MeshTypeData->Mesh->Bounds.SphereRadius;
    FLOAT largest = 1.f;
    ParticleBoundingBox = FBox{};
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        MoveParticle(particle, deltaTime);
        const FVector size = Multiply(particle.Size, scale);
        AddPoint(ParticleBoundingBox, particle.Location + size * radius);
        AddPoint(ParticleBoundingBox, particle.Location - size * radius);
        particle.Rotation = WrapAngle(particle.Rotation);
        largest = Larger(largest, GetLargestSide(size));
    }
    FinishBoundingBox(largest);
}

// 82465d50
DWORD FParticleMeshEmitterInstance::RequiredBytes()
{
    const DWORD bytes = FEmitterInstance::RequiredBytes();
    MeshRotationOffset = PayloadOffset + bytes;
    return bytes + sizeof(FMeshRotationPayloadData);
}

// 82465d90
void FParticleMeshEmitterInstance::PostSpawn(FBaseParticle& particle, FLOAT interpolation, FLOAT spawnTime)
{
    FEmitterInstance::PostSpawn(particle, interpolation, spawnTime);
    if (IsAlignedToVelocity(SpriteTemplate)) {
        FMeshRotationPayloadData& payload = *GetRotation(&particle);
        payload.Rotation = payload.Rotation + GetVelocityRotation(particle.Velocity);
    }
}

// 824526c8: the material of the component, or that of the mesh when it has none
UMaterialInstance* UStaticMeshComponent::GetMaterial(INT index, INT level) const
{
    if (index < Materials.Num() && Materials(index))
        return Materials(index);
    if (StaticMesh && index < StaticMesh->LODModels(level).Elements.Num())
        return StaticMesh->LODModels(level).Elements(index).Material;
    return nullptr;
}
