// what the renderer asks a particle component, and the emitter actor.
#include "UnMisc.h"
#include "UnOutputDevice.h"
#include "UnParticle.h"
#include "UnScript.h"
#include "UnStaticMesh.h"
#include "UnWorld.h"

constexpr QWORD SHOW_Particles = QWORD(1) << 58;

// 8244cdc0
UBOOL UParticleSystemComponent::IsShown(const FSceneView* view) const { return (view->Family->ShowFlags & SHOW_Particles) != 0; }

// the base material of what an emitter draws: that of the first element of its mesh, or its own
static const UMaterial* GetDrawnMaterial(const UParticleSpriteEmitter& emitter)
{
    UMaterialInstance* material = emitter.Material;
    if (const UParticleLODLevel* level = emitter.LODLevels(0))
        if (const auto* type = Cast<UParticleModuleTypeDataMesh>(level->TypeDataModule))
            if (type->Mesh) {
                const FStaticMeshRenderData& model = type->Mesh->LODModels(0);
                if (model.Elements.Num() && model.Elements(0).Material)
                    material = model.Elements(0).Material;
            }
    return material ? material->GetMaterial() : nullptr;
}
// true when check is true for the material of one of the template's emitters
template<class F>
static UBOOL AnyMaterial(const UParticleSystem* system, F check)
{
    if (system)
        for (INT i = 0; i < system->Emitters.Num(); i++)
            if (const auto* emitter = Cast<UParticleSpriteEmitter>(system->Emitters(i)))
                if (const UMaterial* material = GetDrawnMaterial(*emitter))
                    if (check(*material))
                        return 1;
    return 0;
}
static bool IsUnlitTranslucent(const UMaterial& material)
{
    return material.LightingModel == MLM_Unlit && material.BlendMode != BLEND_Opaque && material.BlendMode != BLEND_Masked;
}
// 82590890
UBOOL UParticleSystemComponent::HasUnlitDistortion() const
{
    return AnyMaterial(Template, [](const UMaterial& material) { return material.bUsesDistortion && IsUnlitTranslucent(material); });
}
// 82590768
UBOOL UParticleSystemComponent::HasUnlitTranslucency() const { return AnyMaterial(Template, IsUnlitTranslucent); }
// 825909c8
UBOOL UParticleSystemComponent::UsesSceneColor() const
{
    return AnyMaterial(Template, [](const UMaterial& material) -> bool { return material.bUsesSceneColor; });
}
// 82590ae0
FPrimitiveSceneProxy* UParticleSystemComponent::CreateSceneProxy() { return bIsActive ? new FParticleSystemSceneProxy(this) : nullptr; }

// 8244a390
void AEmitter::CheckForErrors()
{
    AActor::CheckForErrors();
    if (Cast<ULevel>(Outer) && !ParticleSystemComponent)
        GWarn->MapCheck_Add(MCTYPE_WARNING, this,
                            *Printf(TEXT("%s : Emitter actor has NULL ParticleSystemComponent property - please delete!"), *GetName()),
                            MCACTION_DELETE, TEXT("ParticleSystemComponentNull"));
}
// 8244a488
void AEmitter::execSetTemplate(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UParticleSystem, newTemplate);
    P_GET_UBOOL_OPTX(bDestroyOnFinish, 0);
    P_FINISH;
    if (ParticleSystemComponent) {
        ParticleSystemComponent->bDirty = 1;
        ParticleSystemComponent->SetTemplate(newTemplate);
    }
    bDestroyOnSystemFinish = bDestroyOnFinish;
}
