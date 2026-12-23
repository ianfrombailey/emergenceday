// particle modules: type data, that says which kind of instance an emitter gets.
#include "UnParticle.h"
#include "UnStaticMesh.h"

template<class Instance>
static FEmitterInstance* MakeInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    FEmitterInstance* instance = new Instance;
    instance->InitParameters(emitter, component);
    return instance;
}

// 824d9dc0
FEmitterInstance* UParticleModuleTypeDataMesh::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FParticleMeshEmitterInstance>(emitter, component);
}
// 824d9e58: a cube when no mesh was picked. it is only found when its package is loaded, as for all objects on the console.
void UParticleModuleTypeDataMesh::SetToSensibleDefaults()
{
    if (!Mesh)
        Mesh = static_cast<UStaticMesh*>(
            UObject::StaticFindObject(UStaticMesh::StaticClass(), nullptr, TEXT("EditorMeshes.TexPropCube")));
}
// 824d9ce8
FEmitterInstance* UParticleModuleTypeDataSubUV::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    return MakeInstance<FParticleSubUVEmitterInstance>(emitter, component);
}

// the old beams keep the end point that they started with, when it comes from the distribution
static FVector& GetEndPoint(FEmitterInstance* owner, INT offset)
{
    return *reinterpret_cast<FVector*>(reinterpret_cast<BYTE*>(owner->GetNewParticle()) + offset);
}
// 824da160
DWORD UParticleModuleTypeDataBeam::RequiredBytes(FEmitterInstance*)
{
    return EndPointMethod == PEBEPM_Distribution_Constant ? sizeof(FVector) : 0;
}
// 824d9fa0
void UParticleModuleTypeDataBeam::Spawn(FEmitterInstance* owner, INT offset, FLOAT)
{
    if (EndPointMethod == PEBEPM_Distribution_Constant)
        GetEndPoint(owner, offset) = GetValue(EndPointDirection, owner->EmitterTime, owner->Component);
}
// 824da028: both values come from this module, that of the lower level is not looked at
void UParticleModuleTypeDataBeam::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT, UParticleModule*, FLOAT multiplier)
{
    if (EndPointMethod == PEBEPM_Distribution_Constant)
        GetEndPoint(owner, offset) = BlendedValue(EndPointDirection, EndPointDirection, owner->EmitterTime, owner->Component, multiplier);
}
