// emergence holes, repulsors, grenades and other actors the scripts ask small things of.
#include "EngineNames.h"
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnDebugRender.h"
#include "CoreEnums.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNavigationOctree.h"
#include "UnOctree.h"
#include "UnParticle.h"
#include "UnPaths.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include <cmath>
#include <cstdlib>

AScout* GetScout();

namespace {

constexpr FColor Red{0, 0, 255, 255};
constexpr FColor Blue{255, 0, 0, 255};

struct FEmergenceHoleSceneProxy final : FDebugRenderSceneProxy {
    // 821ad9d8: a star over each place where a selected hole spawns, and the size of who comes out where it is in use
    explicit FEmergenceHoleSceneProxy(const UEmergenceHoleRenderingComponent* component) : FDebugRenderSceneProxy(component)
    {
        const AWarSpawner_EmergenceHole* const hole = Cast<AWarSpawner_EmergenceHole>(component->Owner);
        if (!hole || !(hole->ObjectFlags & RF_EdSelected))
            return;
        constexpr FLOAT SpawnRadius = 36.f, SpawnHalfHeight = 78.f, StarHeight = 200.f, StarSize = 16.f;
        const FMatrix rotation = MakeRotationMatrix(hole->Rotation);
        for (INT i = 0; i < hole->SpawnSlots.Num(); i++) {
            const FSpawnerSlot& slot = hole->SpawnSlots(i);
            const FVector place = hole->Location + TransformNormal(rotation, slot.LocationOffset);
            if (slot.bEnabled)
                Cylinders.AddItem({place, SpawnRadius, SpawnHalfHeight, Blue});
            Stars.AddItem({MakeVector(place.X, place.Y, place.Z + StarHeight), slot.bEnabled ? Blue : Red, StarSize});
        }
    }
};

FString LocalizeGame(const TCHAR* section, const FString& key) { return Localize(section, *key, TEXT("warfaregame")); }

} // namespace

// 821adc80
FPrimitiveSceneProxy* UEmergenceHoleRenderingComponent::CreateSceneProxy() { return new FEmergenceHoleSceneProxy(this); }

// 821adce0
void AWarSpawner_EmergenceHole::PostLoad()
{
    Super::PostLoad();
    ApplySourceMaterial();
}
// 821add18
void AWarSpawner_EmergenceHole::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    ApplySourceMaterial();
    for (INT i = 0; i < Components.Num(); i++) {
        UMeshComponent* const mesh = Cast<UMeshComponent>(Components(i));
        if (!mesh)
            continue;
        mesh->SetLightingChannels(LightingChannels);
        mesh->bForceDirectLightMap = bForceDirectLightMap;
        if (UStaticMeshComponent* const staticMesh = Cast<UStaticMeshComponent>(mesh)) {
            staticMesh->bOverrideLightMapResolution = bOverrideLightMapResolution;
            staticMesh->OverriddenLightMapResolution = OverriddenLightMapResolution;
        }
    }
}
// 821addf8
void AWarSpawner_EmergenceHole::ApplySourceMaterial()
{
    if (MatInst) {
        MatInst->SetTextureParameterValue(FName(TEXT("SourceTexture")), SourceTexture);
        CoverMesh->SetMaterial(0, MatInst);
    }
    if (SourceMaterial) {
        BaseMesh->SetMaterial(0, SourceMaterial);
        BrokenMesh->SetMaterial(0, SourceMaterial);
        Mesh->SetMaterial(0, SourceMaterial);
    }
}

// 821fa400: with nothing of the level between the place and the sky
UBOOL AHammerOfDawnBeamManagerBase::IsAValidHODTarget(FVector& loc)
{
    constexpr FLOAT SkyDistance = 20000.f;
    constexpr DWORD TRACE_Level = 0x2086;
    if (!bEnabled)
        return 0;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, nullptr, loc + DirectionToDeathRayOriginNorm * SkyDistance, loc, TRACE_Level);
    return hit.Actor == nullptr;
}

// 821f9090
UBOOL AKryllRepulsor::Encompasses(FVector testLoc)
{
    const FVector way = testLoc - Location;
    return Dot(way, way) < Radius * Radius;
}
// 821ee0b0
UBOOL AWarGame::ProtectedByRepulsor(FVector testLocation)
{
    for (INT i = 0; i < KryllRepulsorCache.Num(); i++)
        if (KryllRepulsorCache(i) && KryllRepulsorCache(i)->Encompasses(testLocation))
            return 1;
    return 0;
}
// 821f90e8: navigation points that no repulsor covers any more frighten everybody off
void AKryllRepulsor::UpdateFearCost()
{
    constexpr INT UnprotectedCost = 1000000;
    AWarGame* const game = Cast<AWarGame>(WorldInfo->Game);
    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->RadiusCheck(Location, Radius, objects);
    for (INT i = 0; i < objects.Num(); i++) {
        ANavigationPoint* const nav = (objects(i)->OwnerType & NAVOCTREE_NavigationPoint) ? static_cast<ANavigationPoint*>(objects(i)->Owner) : nullptr;
        if (!nav || !Encompasses(nav->Location))
            continue;
        if (bEnabled) {
            nav->FearCost = 0;
            continue;
        }
        if (!game)
            continue;
        UBOOL bProtected = 0;
        for (INT r = 0; r < game->KryllRepulsorCache.Num() && !bProtected; r++) {
            AKryllRepulsor* const other = game->KryllRepulsorCache(r);
            if (!other)
                game->KryllRepulsorCache.Remove(r--, 1);
            else
                bProtected = other->bEnabled && other->Encompasses(nav->Location);
        }
        if (!bProtected)
            nav->FearCost = UnprotectedCost;
    }
}

// 821f1f00
void AProj_Grenade::physProjectile(FLOAT deltaTime, INT iterations)
{
    if (bPerformGravity)
        Velocity.Z += GravityScale * GetGravityZ() * deltaTime;
    Super::physProjectile(deltaTime, iterations);
}
// 821f1f88: a client that hears of a grenade late moves it on to where it is by now
void AProj_Grenade::RunPhysicsSimulationTilEnd(FLOAT grenadeLifeSpan)
{
    constexpr FLOAT Step = 0.05f;
    for (INT i = 0; i < Components.Num(); i++)
        if (UParticleSystemComponent* const particles = Cast<UParticleSystemComponent>(Components(i))) {
            particles->KillParticlesForced();
            particles->bSkipUpdateDynamicDataDuringTick = 1;
            particles->Tick(Step);
        }
    for (FLOAT time = 0.f; Physics != PHYS_None && time < grenadeLifeSpan; time += Step) {
        physProjectile(Step, 0);
        for (INT i = 0; i < Components.Num(); i++)
            if (Components(i) && Components(i)->bAttached)
                Components(i)->Tick(Step);
    }
    for (INT i = 0; i < Components.Num(); i++)
        if (UParticleSystemComponent* const particles = Cast<UParticleSystemComponent>(Components(i))) {
            particles->bSkipUpdateDynamicDataDuringTick = 0;
            if (particles->bAttached)
                particles->Tick(0.f);
        }
}

// 821fb518: keeps the blood as large on the screen at every field of view
void AEmit_CameraBlood::UpdateLocation(FVector& camLoc, FRotator& camRot, FLOAT camFOVDeg)
{
    constexpr DOUBLE DegreesToRadians = 0.017453292519943295;
    constexpr DOUBLE UsualHalfFOV = 40. * DegreesToRadians;
    FMatrix m = MakeRotationMatrix(camRot);
    const FVector forward = MatrixRow(m, 0);
    MirrorMatrix(m, 0, AXIS_X);
    FRotator rotation = MatrixRotator(m);
    rotation.Roll = -rotation.Roll;
    const FLOAT distance = static_cast<FLOAT>(DistFromCamera / static_cast<FLOAT>(std::tan(camFOVDeg * 0.5f * DegreesToRadians))
        * static_cast<FLOAT>(std::tan(UsualHalfFOV)));
    GWorld->FarMoveActor(this, camLoc + forward * distance);
    SetRotation(rotation);
    if (!bDeleteMe && !(ObjectFlags & (RF_PendingKill | RF_ClassDefaultObject | RF_ArchetypeObject)))
        UpdateComponents(0);
}

// 821fab98: what the player did in the round as the values of the leaderboard
void UWarLeaderboardWriteBase::UpdateFromPRI(AWarPRI* PRI)
{
    if (!PRI)
        return;
    for (INT i = 0; i < Properties.Num(); i++) {
        FSettingsData& data = Properties(i).Data;
        switch (Properties(i).PropertyId) {
        case 0x10000007: data.SetData(static_cast<INT>(PRI->Deaths)); break;
        case 0x10000008: data.SetData(PRI->Stats_Kills); break;
        case 0x10000013: data.SetData(PRI->Stats_HeadShots); break;
        case 0x10000014: data.SetData(PRI->Stats_Executions); break;
        case 0x10000015: data.SetData(PRI->Stats_Chainsaws); break;
        case 0x10000016: data.SetData(PRI->Stats_CurbStomps); break;
        case 0x10000017: data.SetData(PRI->Stats_Melee); break;
        case 0x10000018: data.SetData(PRI->Stats_Suicides); break;
        case 0x10000019: data.SetData(PRI->Stats_Revives); break;
        case 0x1000001a: data.SetData(PRI->Stats_TakeDowns); break;
        case 0x1000001b: data.SetData(static_cast<INT>(PRI->Score)); break;
        case 0x1000001c: data.SetData(PRI->Stats_GrenadeTags); break;
        // the one that sorts the board. a score of 0 does not count.
        case 0x20000009: data.SetData(PRI->Score == 0.f ? -1 : static_cast<INT>(PRI->Score)); break;
        default: break;
        }
    }
}

// 821f95c8
FString AWarHUD::RetrieveObjectiveString(const FString& tagName) { return LocalizeGame(TEXT("OBJECTIVES"), tagName); }

// the script takes a fixed step from each hit marker at every draw. what the frame's length asks for beyond it is taken here, so a
// marker fades in the same time at every frame rate. EDAY_STEP_BY_FRAME=1: the script's step alone
void AWarHUD::ProcessEvent(UFunction* function, void* parms, void* result)
{
    static const bool byFrame = std::getenv("EDAY_STEP_BY_FRAME") != nullptr;
    if (byFrame || function->GetFName() != ENGINE_PostRender || !WorldInfo) {
        Super::ProcessEvent(function, parms, result);
        return;
    }
    constexpr FLOAT Step = 0.05f, StepsPerSecond = 30.f;
    FLOAT before[3];
    for (INT i = 0; i < 3; i++)
        before[i] = HitLocatorList[i].HitLocationFadePercent;
    Super::ProcessEvent(function, parms, result);
    for (INT i = 0; i < 3; i++) {
        FLOAT& now = HitLocatorList[i].HitLocationFadePercent;
        if (HitLocatorList[i].bFadeHitLocator && std::fabs(before[i] - Step - now) < 0.001f)
            now = before[i] - Step * StepsPerSecond * WorldInfo->DeltaSeconds;
    }
}
// 821f9560
FString AWarPointOfInterest::RetrievePOIString(const FString& tagName) { return LocalizeGame(TEXT("POIS"), tagName); }
// 821f9630
FString AWarSpectatorPoint::RetrieveDisplayString(const FString& tagName) { return LocalizeGame(TEXT("SpectatorCams"), tagName); }

// 82192c10: out of the wall
UBOOL AWarWallPathNode::GetUpDir(FVector& up)
{
    const FMatrix m = MakeRotationMatrix(Rotation);
    up = MatrixRow(m, 0) * -1.f;
    return 1;
}
// 82193c18: the wall in front of the node is its base
void AWarWallPathNode::FindBase()
{
    constexpr FLOAT ExtentScale = 0.15f;
    SetZone(1, 1);
    if (!ShouldBeBased())
        return;
    const FLOAT size = GetScout()->GetSize(FName(TEXT("Human"), FNAME_Find)).X * ExtentScale;
    FVector extent = MakeVector(size, size, 1.f);
    if (CylinderComponent->CollisionRadius < size)
        extent.X = extent.Y = CylinderComponent->CollisionRadius;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, Location + RotatorVector(Rotation) * (CylinderComponent->CollisionHeight * 4.f), Location,
        TRACE_AllBlocking, extent);
    if (!hit.Actor)
        return;
    GWorld->FarMoveActor(this, hit.Location + hit.Normal * (CylinderComponent->CollisionHeight - 2.f), 0, 1);
    SetRotation(VectorRotation(hit.Normal * -1.f));
    SetBase(hit.Actor, hit.Normal);
}

FLOAT ScaleLength(FLOAT value, const FVector& drag);
static constexpr FLOAT RadiusDragScale = 500.f;

// 821f8fa8
void AKryllRepulsor::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL)
{
    Radius = ScaleLength(Radius, deltaScale * RadiusDragScale);
    PostEditChange(nullptr);
}

// 821f8fa8
void AHeadTrackTarget::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL)
{
    Radius = ScaleLength(Radius, deltaScale * RadiusDragScale);
    PostEditChange(nullptr);
}

template <class T>
static void UpdateSphere(T* actor)
{
    if (!actor->SphereRenderComponent)
        return;
    FComponentReattachContext reattach(actor->SphereRenderComponent);
    actor->SphereRenderComponent->SphereRadius = actor->Radius;
}
// 821f94d0
void AHeadTrackTarget::PostEditChange(UProperty*) { UpdateSphere(this); }
// 821f9040
void AKryllRepulsor::PostEditChange(UProperty*) { UpdateSphere(this); }

// 821f92c0
void AKryllRepulsorCone::PostEditChange(UProperty* property)
{
    if (ConeRenderComponent) {
        FComponentReattachContext reattach(ConeRenderComponent);
        ConeRenderComponent->ConeRadius = Radius;
        ConeRenderComponent->ConeAngle = Angle;
    }
    if (SphereRenderComponent) {
        FComponentReattachContext reattach(SphereRenderComponent);
        SphereRenderComponent->SphereRadius = Radius;
    }
}

// 821f9348
UBOOL AKryllRepulsorCone::Encompasses(FVector testLoc)
{
    const FVector offset = testLoc - Location;
    if (!(SizeSquared(offset) < Radius * Radius))
        return 0;
    const FLOAT cosine = Dot(RotatorVector(Rotation), SafeNormal(offset));
    return cosine > std::cos(Angle * (3.14159265358979323846 / 180.0));
}

// 821ee268: a change of the item shows its mesh at the factory
void AWarPickupFactory::PostEditChange(UProperty* property)
{
    if (property && (property->GetFName() == FName(TEXT("InventoryType")) || (!PickupMesh && InventoryType))) {
        UPrimitiveComponent* mesh = nullptr;
        if (InventoryType)
            if (const AInventory* const item = static_cast<const AInventory*>(InventoryType->GetDefaultObject()))
                mesh = item->DroppedPickupMesh;
        if (PickupMesh && (mesh || !InventoryType)) {
            DetachComponent(PickupMesh);
            PickupMesh = nullptr;
        }
        if (mesh) {
            PickupMesh = static_cast<UPrimitiveComponent*>(StaticConstructObject(mesh->Class, this, NAME_None, 0, mesh));
            AttachComponent(PickupMesh);
        }
    }
    if (PickupMesh && GoodSprite)
        GoodSprite->HiddenEditor = 1;
    AActor::PostEditChange(property);
}

// 821c8878
void AWarWeaponPickupFactory::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("WeaponPickupClass"))) {
        InventoryType = WeaponPickupClass;
        property = Class->FindField<UProperty, CLASS_IsAUProperty>(TEXT("InventoryType"));
    }
    Super::PostEditChange(property);
}

// 821a8188
UBOOL AWarAI_Corpser_Encroacher::ShouldTrace(UPrimitiveComponent*, AActor* source, DWORD) { return source && source->GetAPawn(); }
