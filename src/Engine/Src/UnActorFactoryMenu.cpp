// how the editor offers the actor factories: their name in the menu, and what they take from the selection.
#include "UnClass.h"
#include "UnMaterial.h"
#include "UnStaticMesh.h"

// what is selected in the editor
class USelection : public UObject {
public:
    TArray<UObject*> SelectedObjects; // 0x3c
};

// 82448758
static UObject* FindSelected(const USelection* selection, const UClass* objectClass)
{
    for (INT i = 0; i < selection->SelectedObjects.Num(); i++)
        if (UObject* const object = selection->SelectedObjects(i); object && object->IsA(objectClass))
            return object;
    return nullptr;
}

static FString MenuText(const FString& menuName, const FString& objectName)
{
    return Printf(TEXT("%s: %s"), *menuName, *objectName);
}

// 82446df0
void UActorFactoryStaticMesh::AutoFillFields(USelection* selection)
{
    StaticMesh = static_cast<UStaticMesh*>(FindSelected(selection, UStaticMesh::StaticClass()));
}
// 82446e38
FString UActorFactoryStaticMesh::GetMenuName() { return StaticMesh ? MenuText(MenuName, GetFullName(StaticMesh)) : MenuName; }

// 82447ef0
void UActorFactorySkeletalMesh::AutoFillFields(USelection* selection)
{
    SkeletalMesh = static_cast<USkeletalMesh*>(FindSelected(selection, USkeletalMesh::StaticClass()));
}
// 82446e38
FString UActorFactorySkeletalMesh::GetMenuName() { return SkeletalMesh ? MenuText(MenuName, GetFullName(SkeletalMesh)) : MenuName; }

// 82447578
void UActorFactoryEmitter::AutoFillFields(USelection* selection)
{
    ParticleSystem = static_cast<UParticleSystem*>(FindSelected(selection, UParticleSystem::StaticClass()));
}
// 824475c0
FString UActorFactoryEmitter::GetMenuName() { return ParticleSystem ? MenuText(MenuName, ParticleSystem->GetName()) : MenuName; }

// 82447910
void UActorFactoryPhysicsAsset::AutoFillFields(USelection* selection)
{
    PhysicsAsset = static_cast<UPhysicsAsset*>(FindSelected(selection, UPhysicsAsset::StaticClass()));
}
// 824475c0
FString UActorFactoryPhysicsAsset::GetMenuName() { return PhysicsAsset ? MenuText(MenuName, PhysicsAsset->GetName()) : MenuName; }

// 82448050
void UActorFactoryAmbientSound::AutoFillFields(USelection* selection)
{
    AmbientSoundCue = static_cast<USoundCue*>(FindSelected(selection, USoundCue::StaticClass()));
}
// 824475c0
FString UActorFactoryAmbientSound::GetMenuName() { return AmbientSoundCue ? MenuText(MenuName, AmbientSoundCue->GetName()) : MenuName; }

// 824481b0
void UActorFactoryAmbientSoundSimple::AutoFillFields(USelection* selection)
{
    SoundNodeWave = static_cast<USoundNodeWave*>(FindSelected(selection, USoundNodeWave::StaticClass()));
}
// 824475c0
FString UActorFactoryAmbientSoundSimple::GetMenuName() { return SoundNodeWave ? MenuText(MenuName, SoundNodeWave->GetName()) : MenuName; }

// 82448498
void UActorFactoryDecal::AutoFillFields(USelection* selection)
{
    DecalMaterial = static_cast<UMaterialInstance*>(FindSelected(selection, UMaterialInstance::StaticClass()));
}
// 824484e0
FString UActorFactoryDecal::GetMenuName()
{
    return DecalMaterial && DecalMaterial->IsA(UDecalMaterial::StaticClass()) ? MenuText(MenuName, GetFullName(DecalMaterial)) : MenuName;
}

// 824486e0: the first selected actor that is an archetype
void UActorFactoryArchetype::AutoFillFields(USelection* selection)
{
    ArchetypeActor = nullptr;
    for (INT i = 0; i < selection->SelectedObjects.Num() && !ArchetypeActor; i++)
        if (AActor* const actor = Cast<AActor>(selection->SelectedObjects(i)); actor && actor->HasAnyFlags(RF_ArchetypeObject))
            ArchetypeActor = actor;
}
// 82446e38
FString UActorFactoryArchetype::GetMenuName() { return ArchetypeActor ? MenuText(MenuName, GetFullName(ArchetypeActor)) : MenuName; }
