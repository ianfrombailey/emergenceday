// the factories that place an actor for an asset, in the editor and from kismet.
#include "UnMemStack.h"
#include "UnNavigation.h"
#include "UnProp.h"
#include "UnStaticMesh.h"

// 82446808: whether a pawn stands where the new one goes. without the check of the script action other actors count too
static UBOOL IsPlaceBlockedByPawn(const FVector* location, const USeqAct_ActorFactory* factoryData)
{
    FMemMark mark(GMem);
    const DWORD traceFlags = factoryData && !factoryData->bCheckSpawnCollision ? TRACE_World : TRACE_AllColliding;
    const FCheckResult* hit = GWorld->MultiPointCheck(GMem, *location, MakeVector(36.f, 36.f, 78.f), traceFlags);
    while (hit && !(hit->Actor && hit->Actor->IsA(APawn::StaticClass())))
        hit = hit->Next;
    const UBOOL blocked = hit != nullptr;
    mark.Pop();
    return blocked;
}

// 82447bd0
AActor* UActorFactoryVehicle::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    if (!VehicleClass || IsPlaceBlockedByPawn(location, factoryData))
        return nullptr;
    NewActorClass = VehicleClass;
    return Super::CreateActor(location, rotation, factoryData);
}

// 82447f38
AActor* UActorFactoryAmbientSound::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    auto* const actor = static_cast<AAmbientSound*>(Super::CreateActor(location, rotation, factoryData));
    if (actor && AmbientSoundCue) {
        actor->ClearComponents();
        actor->AudioComponent->SoundCue = AmbientSoundCue;
        actor->ConditionalUpdateComponents();
    }
    return actor;
}

// 82447ff8
UBOOL UActorFactoryAmbientSound::CanCreateActor(FString& error)
{
    if (AmbientSoundCue)
        return 1;
    error = TEXT("Error_CouldNotCreateActor_NoSoundCue");
    return 0;
}

// 82448098
AActor* UActorFactoryAmbientSoundSimple::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    auto* const actor = static_cast<AAmbientSoundSimple*>(Super::CreateActor(location, rotation, factoryData));
    if (actor && SoundNodeWave) {
        actor->ClearComponents();
        actor->AmbientProperties->Wave = SoundNodeWave;
        actor->ConditionalUpdateComponents();
    }
    return actor;
}

// 82448158
UBOOL UActorFactoryAmbientSoundSimple::CanCreateActor(FString& error)
{
    if (SoundNodeWave)
        return 1;
    error = TEXT("Error_CouldNotCreateActor_NoSoundWave");
    return 0;
}

// 82448590
AActor* UActorFactoryArchetype::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory*)
{
    if (!ArchetypeActor || !(ArchetypeActor->ObjectFlags & RF_ArchetypeObject))
        return nullptr;
    UClass* const actorClass = ArchetypeActor->Class;
    const FRotator newRotation = rotation ? *rotation : static_cast<AActor*>(actorClass->GetDefaultObject())->Rotation;
    return GWorld->SpawnActor(actorClass, FName(), *location, newRotation, ArchetypeActor);
}

// 82448678
UBOOL UActorFactoryArchetype::CanCreateActor(FString& error)
{
    if (ArchetypeActor && (ArchetypeActor->ObjectFlags & RF_ArchetypeObject))
        return 1;
    error = TEXT("Error_CouldNotCreateActor_NoArchetype");
    return 0;
}

// in a running game an actor class that only a level can hold gives way to the one for gameplay
static void UseGameplayClass(UActorFactory* factory, UClass* gameplayClass)
{
    if (!HasBegunPlay() || !factory->NewActorClass)
        return;
    const auto* const defaults = static_cast<UActorFactory*>(factory->Class->GetDefaultObject());
    if (factory->NewActorClass == defaults->NewActorClass && static_cast<AActor*>(factory->NewActorClass->GetDefaultObject())->bNoDelete)
        factory->NewActorClass = gameplayClass;
}

// tells the propagator that a property of the object was set. the one of this build ignores it
static void PropagateProperty(UObject* object, const TCHAR* name)
{
    if (auto* const property = object->Class->FindField<UProperty, CLASS_IsAUProperty>(name))
        PropagatePropertyChange(object, property, property->Offset);
}

static UBOOL FailWith(FString& error, const TCHAR* text)
{
    error = text;
    return 0;
}

// 824481f8
static UBOOL IsDecalMaterial(const UMaterialInstance* material) { return material && material->IsA(UDecalMaterial::StaticClass()); }

// 82448278: the decal lies in front of the surface and looks at it
AActor* UActorFactoryDecal::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    FVector decalLocation;
    FRotator decalRotation;
    if (rotation) {
        const FVector normal = RotatorVector(*rotation);
        decalRotation = VectorRotation(-normal);
        if (location) {
            decalLocation = *location + normal;
            location = &decalLocation;
        }
        rotation = &decalRotation;
    }
    auto* const actor = static_cast<ADecalActor*>(Super::CreateActor(location, rotation, factoryData));
    if (actor && IsDecalMaterial(DecalMaterial)) {
        actor->ClearComponents();
        actor->Decal->DecalMaterial = DecalMaterial;
        PropagateProperty(actor->Decal, TEXT("DecalMaterial"));
        actor->ConditionalUpdateComponents();
    }
    return actor;
}

// 82448430
UBOOL UActorFactoryDecal::CanCreateActor(FString& error)
{
    return IsDecalMaterial(DecalMaterial) || FailWith(error, TEXT("Error_CouldNotCreateActor_NoDecalMaterial"));
}

// 82446948
AActor* UActorFactoryStaticMesh::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    AActor* const actor = Super::CreateActor(location, rotation, factoryData);
    if (!actor || !StaticMesh)
        return actor;
    actor->TermRBPhys(nullptr);
    actor->ClearComponents();
    UStaticMeshComponent* component = nullptr;
    for (INT i = 0; i < actor->Components.Num() && !component; i++)
        component = Cast<UStaticMeshComponent>(actor->Components(i));
    component->StaticMesh = StaticMesh;
    actor->DrawScale3D = DrawScale3D;
    PropagateProperty(component, TEXT("StaticMesh"));
    PropagateProperty(actor, TEXT("DrawScale3D"));
    actor->ConditionalUpdateComponents();
    actor->InitRBPhys();
    return actor;
}

// 82446b00
UBOOL UActorFactoryStaticMesh::CanCreateActor(FString& error)
{
    return StaticMesh || FailWith(error, TEXT("Error_CouldNotCreateActor_NoStaticMesh"));
}

// 82446b58
AActor* UActorFactoryDynamicSM::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    auto* const actor = static_cast<ADynamicSMActor*>(Super::CreateActor(location, rotation, factoryData));
    if (!actor || !StaticMesh)
        return actor;
    actor->TermRBPhys(nullptr);
    actor->ClearComponents();
    UStaticMeshComponent* const component = actor->StaticMeshComponent;
    component->StaticMesh = StaticMesh;
    actor->ReplicatedMesh = StaticMesh;
    component->bNotifyRigidBodyCollision = bNotifyRigidBodyCollision;
    actor->DrawScale3D = DrawScale3D;
    actor->bCollideActors = bBlockActors;
    actor->bBlockActors = bBlockActors;
    actor->bNoEncroachCheck = bNoEncroachCheck;
    component->bUseHardwareScene = bUseHardwarePhysics;
    PropagateProperty(component, TEXT("StaticMesh"));
    PropagateProperty(component, TEXT("bNotifyRigidBodyCollision"));
    PropagateProperty(actor, TEXT("DrawScale3D"));
    PropagateProperty(actor, TEXT("bBlockActors"));
    PropagateProperty(actor, TEXT("bNoEncroachCheck"));
    actor->ConditionalUpdateComponents();
    actor->InitRBPhys();
    return actor;
}

UBOOL UActorFactoryDynamicSM::CanCreateActor(FString& error)
{
    return StaticMesh || FailWith(error, TEXT("Error_CouldNotCreateActor_NoStaticMesh"));
}

// 82446ee0
AActor* UActorFactoryRigidBody::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    UseGameplayClass(this, GameplayActorClass);
    auto* const actor = static_cast<AKActor*>(Super::CreateActor(location, rotation, factoryData));
    if (!actor)
        return nullptr;
    FVector velocity = InitialVelocity;
    if (AdditionalVelocity)
        velocity = AdditionalVelocity->GetValue() + velocity;
    FVector angularVelocity = MakeVector(0.f, 0.f, 0.f);
    if (InitialAngularVelocity)
        angularVelocity = InitialAngularVelocity->GetValue();
    if (bLocalSpaceInitialVelocity) {
        const FMatrix localToWorld = MakeRotationMatrix(rotation ? *rotation : MakeRotator(0, 0, 0));
        velocity = TransformNormal(localToWorld, velocity);
        angularVelocity = TransformNormal(localToWorld, angularVelocity);
    }
    UStaticMeshComponent* const component = actor->StaticMeshComponent;
    component->SetRBLinearVelocity(velocity, 0);
    component->SetRBAngularVelocity(angularVelocity, 0);
    if (bStartAwake)
        component->WakeRigidBody();
    actor->SetCollision(bCollideActors, bBlockActors, actor->bIgnoreEncroachers);
    component->SetRigidBodyIgnorePawns(bRigidBodyIgnorePawns);
    actor->DrawScaleX = actor->DrawScale3D.X;
    actor->DrawScaleY = actor->DrawScale3D.Y;
    actor->DrawScaleZ = actor->DrawScale3D.Z;
    actor->bDamageAppliesImpulse = bDamageAppliesImpulse;
    return actor;
}

// 82447298
UBOOL UActorFactoryRigidBody::CanCreateActor(FString& error)
{
    if (!StaticMesh)
        return FailWith(error, TEXT("Error_CouldNotCreateActor_NoStaticMesh"));
    return StaticMesh->BodySetup || FailWith(error, TEXT("Error_CouldNotCreateActor_NoRigidBodySetup"));
}

// 82447c40
AActor* UActorFactorySkeletalMesh::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    UseGameplayClass(this, GameplayActorClass);
    auto* const actor = static_cast<ASkeletalMeshActor*>(Super::CreateActor(location, rotation, factoryData));
    if (!actor || !SkeletalMesh)
        return actor;
    actor->ClearComponents();
    USkeletalMeshComponent* const component = actor->SkeletalMeshComponent;
    component->SkeletalMesh = SkeletalMesh;
    actor->ReplicatedMesh = SkeletalMesh;
    if (AnimSet)
        component->AnimSets.AddItem(AnimSet);
    auto* const sequence = Cast<UAnimNodeSequence>(component->Animations);
    if (sequence)
        sequence->AnimSeqName = AnimSequenceName;
    PropagateProperty(component, TEXT("SkeletalMesh"));
    PropagateProperty(component, TEXT("AnimSets"));
    if (sequence)
        PropagateProperty(sequence, TEXT("AnimSeqName"));
    actor->ConditionalUpdateComponents();
    return actor;
}

// 82447e98
UBOOL UActorFactorySkeletalMesh::CanCreateActor(FString& error)
{
    return SkeletalMesh || FailWith(error, TEXT("Error_CouldNotCreateActor_NoSkeletalMesh"));
}

// 82447680
AActor* UActorFactoryPhysicsAsset::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    if (!PhysicsAsset)
        return nullptr;
    USkeletalMesh* const mesh = SkeletalMesh ? SkeletalMesh : PhysicsAsset->DefaultSkelMesh;
    UseGameplayClass(this, GameplayActorClass);
    auto* const actor = static_cast<AKAsset*>(Super::CreateActor(location, rotation, factoryData));
    if (!actor)
        return nullptr;
    actor->TermRBPhys(nullptr);
    actor->ClearComponents();
    USkeletalMeshComponent* const component = actor->SkeletalMeshComponent;
    component->SkeletalMesh = mesh;
    actor->ReplicatedMesh = mesh;
    component->PhysicsAsset = PhysicsAsset;
    component->bNotifyRigidBodyCollision = bNotifyRigidBodyCollision;
    component->bUseHardwareScene = bUseHardwarePhysics;
    actor->DrawScale3D = DrawScale3D;
    actor->ConditionalUpdateComponents();
    actor->InitRBPhys();
    component->SetRBLinearVelocity(InitialVelocity, 0);
    if (bStartAwake)
        component->WakeRigidBody();
    actor->bDamageAppliesImpulse = bDamageAppliesImpulse;
    return actor;
}

// 824478b8
UBOOL UActorFactoryPhysicsAsset::CanCreateActor(FString& error)
{
    return PhysicsAsset || FailWith(error, TEXT("Error_CouldNotCreateActor_NoPhysicsAsset"));
}

// 82447318: an emitter that kismet spawns on a server is sent to the clients
AActor* UActorFactoryEmitter::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    UseGameplayClass(this, GameplayActorClass);
    auto* const actor = static_cast<AEmitter*>(Super::CreateActor(location, rotation, factoryData));
    if (!actor || !ParticleSystem)
        return actor;
    actor->ClearComponents();
    actor->ParticleSystemComponent->Template = ParticleSystem;
    if (HasBegunPlay() && GWorld->GetWorldInfo()->NetMode != NM_Client && factoryData) {
        actor->NetUpdateFrequency = 0.1f;
        actor->RemoteRole = ROLE_SimulatedProxy;
        actor->bAlwaysRelevant = 1;
        actor->eventSetTemplate(ParticleSystem, actor->bDestroyOnSystemFinish);
    }
    actor->ConditionalUpdateComponents();
    return actor;
}

// 82447520
UBOOL UActorFactoryEmitter::CanCreateActor(FString& error)
{
    return ParticleSystem || FailWith(error, TEXT("Error_CouldNotCreateActor_NoParticleSystem"));
}

// 82447958: the pawn, its controller with team and name, and what the pawn carries
AActor* UActorFactoryAI::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    if (!PawnClass || IsPlaceBlockedByPawn(location, factoryData))
        return nullptr;
    NewActorClass = PawnClass;
    auto* const pawn = static_cast<APawn*>(Super::CreateActor(location, rotation, factoryData));
    if (!pawn)
        return nullptr;
    if (ControllerClass) {
        NewActorClass = ControllerClass;
        if (auto* const controller = static_cast<AController*>(Super::CreateActor(location, rotation, factoryData))) {
            controller->eventSetTeam(TeamIndex);
            controller->eventPossess(pawn, 0);
            if (controller->PlayerReplicationInfo && PawnName.Len())
                controller->PlayerReplicationInfo->eventSetPlayerName(PawnName);
        }
    }
    if (bGiveDefaultInventory && pawn->WorldInfo->Game)
        pawn->WorldInfo->Game->eventAddDefaultInventory(pawn);
    for (INT i = 0; i < InventoryList.Num(); i++)
        pawn->eventCreateInventory(InventoryList(i), 0);
    return pawn;
}

void AEmitter::eventSetTemplate(UParticleSystem* NewTemplate, UBOOL bDestroyOnFinish)
{
    struct {
        UParticleSystem* NewTemplate;
        UBOOL bDestroyOnFinish;
    } parms = {NewTemplate, bDestroyOnFinish};
    ProcessEvent(FindFunctionChecked(ENGINE_SetTemplate), &parms);
}

void AController::eventSetTeam(INT inTeamIdx)
{
    ProcessEvent(FindFunctionChecked(ENGINE_SetTeam), &inTeamIdx);
}

void AController::eventPossess(APawn* inPawn, UBOOL bVehicleTransition)
{
    struct {
        APawn* inPawn;
        UBOOL bVehicleTransition;
    } parms = {inPawn, bVehicleTransition};
    ProcessEvent(FindFunctionChecked(ENGINE_Possess), &parms);
}

void APlayerReplicationInfo::eventSetPlayerName(const FString& S)
{
    struct {
        FString S;
    } parms = {S};
    ProcessEvent(FindFunctionChecked(ENGINE_SetPlayerName), &parms);
}

void AGameInfo::eventAddDefaultInventory(APawn* P)
{
    ProcessEvent(FindFunctionChecked(ENGINE_AddDefaultInventory), &P);
}

// 821fc2c8
AInventory* APawn::eventCreateInventory(UClass* NewInvClass, UBOOL bNoActivate)
{
    struct {
        UClass* NewInvClass;
        UBOOL bNoActivate;
        AInventory* ReturnValue;
    } parms = {NewInvClass, bNoActivate, nullptr};
    ProcessEvent(FindFunctionChecked(ENGINE_CreateInventory), &parms);
    return parms.ReturnValue;
}
