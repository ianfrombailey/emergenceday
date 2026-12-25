// the copy of an emitter's particles that the renderer gets every frame.
#include "UnParticle.h"
#include "UnClass.h"
#include "UnMaterial.h"
#include "UnStaticMesh.h"
#include "UnWorld.h"
#include <cstring>
#include <new>

FDynamicSpriteEmitterDataBase::FDynamicSpriteEmitterDataBase(EDynamicEmitterType type, INT maxParticles, INT stride,
                                                             FMaterialInstance* material, INT maxDrawCount)
    : FDynamicEmitterDataBase(type), MaxParticles(maxParticles), ParticleStride(stride), Material(material), MaxDrawCount(maxDrawCount)
{
    if (maxParticles > 0) {
        ParticleData = static_cast<BYTE*>(appRealloc(ParticleData, maxParticles * stride));
        ParticleIndices = static_cast<WORD*>(appRealloc(ParticleIndices, maxParticles * sizeof(WORD)));
    }
}

FDynamicSpriteEmitterDataBase::~FDynamicSpriteEmitterDataBase()
{
    appFree(ParticleData);
    appFree(ParticleIndices);
}

// the level to draw, null when there is nothing to draw
UParticleLODLevel* FEmitterInstance::GetDrawnLevel()
{
    UParticleLODLevel* level = SpriteTemplate ? SpriteTemplate->GetCurrentLODLevel(this) : nullptr;
    return level && level->RequiredModule->bEnabled && ActiveParticles > 0 ? level : nullptr;
}

static INT GetMaxDrawCount(const UParticleModuleRequired& required) { return required.bUseMaxDrawCount ? required.MaxDrawCount : -1; }

// 82501d70: the material was compiled for the vertices of particles
static UBOOL IsUsableForSprites(UMaterialInstance* material)
{
    const UMaterial* base = material->GetMaterial();
    return base && (base->bUsedWithParticleSystem || base->bUsedAsSpecialEngineMaterial);
}
FMaterialInstance* GetSpriteMaterial(const UParticleEmitter* emitter, UBOOL bSelected)
{
    UMaterialInstance* material = static_cast<const UParticleSpriteEmitter*>(emitter)->Material;
    if (!material || !IsUsableForSprites(material))
        material = GEngine->DefaultMaterial;
    return material->GetInstance(bSelected);
}

void FEmitterInstance::FillDynamicData(FDynamicSpriteEmitterDataBase& data, const UParticleLODLevel& level, UBOOL bSelected) const
{
    if (Component)
        data.Scale = GetParticleScale();
    data.ActiveParticles = ActiveParticles;
    data.bSelected = bSelected;
    data.ScreenAlignment = static_cast<UParticleSpriteEmitter*>(SpriteTemplate)->ScreenAlignment;
    data.bUseLocalSpace = level.RequiredModule->bUseLocalSpace;
    if (ModuleAxisLock && ModuleAxisLock->bEnabled && ModuleAxisLock->LockAxisFlags != EPAL_NONE) {
        data.LockAxisFlag = ModuleAxisLock->LockAxisFlags;
        data.bLockAxis = 1;
    }
    // only the live ones, in the order they are drawn in
    for (INT i = 0; i < ActiveParticles; i++) {
        std::memcpy(data.ParticleData + i * ParticleStride, ParticleData + ParticleIndices[i] * ParticleStride, ParticleStride);
        data.ParticleIndices[i] = static_cast<WORD>(i);
    }
}

// 82464428
FDynamicEmitterDataBase* FParticleSpriteEmitterInstance::GetDynamicData(UBOOL bSelected)
{
    const UParticleLODLevel* level = GetDrawnLevel();
    if (!level)
        return nullptr;
    auto* data = new FDynamicSpriteEmitterData(MaxActiveParticles, ParticleStride, GetSpriteMaterial(SpriteTemplate, bSelected),
                                               GetMaxDrawCount(*level->RequiredModule));
    FillDynamicData(*data, *level, bSelected);
    data->MaxParticles = ActiveParticles;
    data->VertexCount = ActiveParticles * 4;
    data->IndexCount = ActiveParticles * 6;
    data->IndexStride = sizeof(WORD);
    return data;
}

// 82464a28
FDynamicEmitterDataBase* FParticleSubUVEmitterInstance::GetDynamicData(UBOOL bSelected)
{
    const UParticleLODLevel* level = GetDrawnLevel();
    if (!level)
        return nullptr;
    const UParticleModuleRequired& required = *level->RequiredModule;
    auto* data = new FDynamicSubUVEmitterData(MaxActiveParticles, ParticleStride, GetSpriteMaterial(SpriteTemplate, bSelected),
                                              GetMaxDrawCount(required));
    FillDynamicData(*data, *level, bSelected);
    data->SubUVDataOffset = SubUVDataOffset;
    data->SubImages_Horizontal = required.SubImages_Horizontal;
    data->SubImages_Vertical = required.SubImages_Vertical;
    data->bDirectUV = required.bDirectUV;
    data->VertexCount = ActiveParticles * 4;
    data->IndexCount = ActiveParticles * 6;
    data->IndexStride = sizeof(WORD);
    return data;
}

// 82589c00: the materials of one level of the mesh
FDynamicMeshEmitterData::FLOD::FLOD(UStaticMeshComponent* component, INT level)
{
    const INT count = component->StaticMesh->LODModels(level).Elements.Num();
    for (INT i = 0; i < count; i++) {
        UMaterialInstance* material = component->GetMaterial(i, level);
        if (!material)
            material = GEngine->DefaultMaterial;
        const UMaterial* base = material->GetMaterial();
        INT lighting = 0;
        if ((!component->bForceDirectLightMap && base->LightingModel != MLM_Unlit) || component->bCastDynamicShadow)
            lighting = component->bCastDynamicShadow ? 2 : 1;
        Elements.AddItem({material, lighting});
    }
}

// 825899f8
FDynamicMeshEmitterData::FDynamicMeshEmitterData(INT maxParticles, INT stride, FMaterialInstance* material, BYTE interpolationMethod,
                                                 INT subUVDataOffset, UStaticMesh* mesh, UStaticMeshComponent* component, INT maxDrawCount)
    : FDynamicSpriteEmitterDataBase(DET_Mesh, maxParticles, stride, material, maxDrawCount), InterpolationMethod(interpolationMethod),
      SubUVDataOffset(subUVDataOffset), StaticMesh(mesh)
{
    for (INT level = 0; level < StaticMesh->LODModels.Num(); level++)
        new (&LODs(LODs.AddZeroed(1))) FLOD(component, level);
}

// 82465e78: the material is that of the sprite emitter, a mesh may use one that sprites can not
FDynamicEmitterDataBase* FParticleMeshEmitterInstance::GetDynamicData(UBOOL bSelected)
{
    const UParticleLODLevel* level = GetDrawnLevel();
    if (!level || MeshComponentIndex == -1 || MeshComponentIndex >= Component->SMComponents.Num())
        return nullptr;
    UStaticMeshComponent* meshComponent = Component->SMComponents(MeshComponentIndex);
    if (!meshComponent)
        return nullptr;
    const UParticleModuleRequired& required = *level->RequiredModule;
    UMaterialInstance* material = static_cast<UParticleSpriteEmitter*>(SpriteTemplate)->Material;
    if (!material)
        material = GEngine->DefaultMaterial;
    auto* data = new FDynamicMeshEmitterData(MaxActiveParticles, ParticleStride, material->GetInstance(bSelected), required.InterpolationMethod,
                                             SubUVDataOffset, MeshTypeData->Mesh, meshComponent, GetMaxDrawCount(required));
    FillDynamicData(*data, *level, bSelected);
    data->MeshAlignment = MeshTypeData->MeshAlignment;
    data->bMeshRotationActive = MeshRotationActive;
    data->MeshRotationOffset = MeshRotationOffset;
    data->bScaleUV = required.bScaleUV;
    data->SubImages_Horizontal = required.SubImages_Horizontal;
    data->SubImages_Vertical = required.SubImages_Vertical;
    return data;
}
