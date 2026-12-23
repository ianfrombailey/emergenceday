// what the map check of the editor says about the single classes of actors.
#include "EngineEnums.h"
#include "UnMisc.h"
#include "UnModel.h"
#include "UnNavigation.h"
#include "UnOutputDevice.h"

constexpr DWORD CLASS_Placeable = 0x200;

ANavigationPoint* ResolveNavReference(const FNavReference& reference);

// format gets the name of the actor
static void WarnAbout(AActor* actor, const TCHAR* format, const TCHAR* group, INT action = MCACTION_NONE)
{
    GWarn->MapCheck_Add(MCTYPE_WARNING, actor, *Printf(format, *actor->GetName()), action, group);
}

// 82322b60: the second actor of a level is the brush the editor builds with
UBOOL ABrush::IsABuilderBrush() const
{
    return !GIsGame && static_cast<const ULevel*>(Outer)->Actors(1) == this;
}

// 823b26f0
void ABrush::CheckForErrors()
{
    Super::CheckForErrors();
    if (!BrushComponent) {
        WarnAbout(this, TEXT("%s : Brush has NULL BrushComponent property - please delete!"), TEXT("BrushComponentNull"), MCACTION_DELETE);
        return;
    }
    if (!Brush || IsABuilderBrush() || IsVolumeBrush())
        return;
    const TArray<FPoly>& polys = Brush->Polys->Element;
    for (INT i = 0; i < polys.Num(); i++)
        if (!polys(i).Material) {
            WarnAbout(this, TEXT("%s : Brush has NULL material reference(s)"), TEXT("BrushNullMaterial"));
            break;
        }
    for (INT i = 0; i < polys.Num(); i++) {
        const FPoly& poly = polys(i);
        for (INT j = 0; j < poly.Vertices.Num(); j++)
            if (std::fabs(Dot(poly.Vertices(j), poly.Normal) - Dot(poly.Vertices(0), poly.Normal)) > 0.1f) {
                WarnAbout(this, TEXT("%s : Brush has non-coplanar polygons"), TEXT("NonCoPlanarPolys"));
                return;
            }
    }
}

// 823b24e8
void APhysicsVolume::CheckForErrors()
{
    Super::CheckForErrors();
    if (bWaterVolume && !(Class->ClassFlags & CLASS_Placeable))
        WarnAbout(this, TEXT("%s is not placeable and should be removed!!!"), TEXT("NotPlaceable"), MCACTION_DELETE);
    if (bPainCausing && !DamageType)
        WarnAbout(this, TEXT("%s causes damage, but has no damagetype defined."), TEXT("NoDamageType"));
}

// 822e63e0
void AAmbientSound::CheckForErrors()
{
    Super::CheckForErrors();
    if (!AudioComponent)
        WarnAbout(this, TEXT("%s : Ambient sound actor has NULL AudioComponent property - please delete!"), TEXT("AudioComponentNull"), MCACTION_DELETE);
    else if (!AudioComponent->SoundCue)
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("Ambient sound actor's AudioComponent has a NULL SoundCue property!"), MCACTION_NONE, TEXT("SoundCueNull"));
}

// 824ef8d8
void ADecalActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (!Decal)
        WarnAbout(this, TEXT("%s : Decal actor has NULL Decal property - please delete!"), TEXT("DecalComponentNull"), MCACTION_DELETE);
}

// 823b2d60
void ADynamicSMActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (!StaticMeshComponent)
        WarnAbout(this, TEXT("%s : DynamicSMActor has NULL StaticMeshComponent property - please delete!"), TEXT("DynamicStaticMeshComponent"), MCACTION_DELETE);
    else if (!StaticMeshComponent->StaticMesh)
        WarnAbout(this, TEXT("%s : DynamicSMActor has a StaticMeshComponent with NULL StaticMesh property"), TEXT("DynamicStaticMeshNull"), MCACTION_DELETE);
}

// 82322f58
void AInterpActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (Base && Base->Physics == PHYS_RigidBody && StaticMeshComponent && StaticMeshComponent->BlockRigidBody)
        WarnAbout(this, TEXT("%s : InterpActor's StaticMeshComponent has BlockRigidBody, but is based on an actor with PHYS_RigidBody"), TEXT("BlockRigidBodyWithRigidBody"));
}

// 823bbbb0
void AKActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (!StaticMeshComponent || !StaticMeshComponent->StaticMesh)
        return;
    if (!StaticMeshComponent->StaticMesh->BodySetup)
        WarnAbout(this, TEXT("%s : KActor has a StaticMeshComponent whose StaticMesh's BodySetup is NULL"), TEXT("StaticMeshWithNullBodySetup"));
    if (StaticMeshComponent->BlockRigidBody)
        return;
    // a joint is a reason to have no collision
    for (FActorIterator it; it; ++it) {
        const ARB_ConstraintActor* const joint = Cast<ARB_ConstraintActor>(*it);
        if (joint && (joint->ConstraintActor1 == this || joint->ConstraintActor2 == this))
            return;
    }
    WarnAbout(this, TEXT("%s : KActor has BlockRigidBody set to FALSE and no joints."), TEXT("KActorWithNoBlockRigidBodyAndNoJoints"));
}

// 8245c9a8
void AKAsset::CheckForErrors()
{
    Super::CheckForErrors();
    if (!SkeletalMeshComponent) {
        WarnAbout(this, TEXT("%s : KAsset actor has NULL SkeletalMeshComponent property - please delete!"), TEXT("KAssetSkeletalComponentNull"), MCACTION_DELETE);
        return;
    }
    if (!SkeletalMeshComponent->SkeletalMesh)
        WarnAbout(this, TEXT("%s : KAsset actor has a SkeletalMeshComponent with a NULL skeletal mesh"), TEXT("KAssetSkeletalMeshNull"));
    if (!SkeletalMeshComponent->PhysicsAsset)
        WarnAbout(this, TEXT("%s : KAsset actor has a SkeletalMeshComponent with a NULL physics asset"), TEXT("KAssetPhysicsAssetNull"));
}

// 823b1dd0
void AWorldInfo::CheckForErrors()
{
    Super::CheckForErrors();
    if (GWorld->GetWorldInfo() != this)
        WarnAbout(this, TEXT("Duplicate level info!"), TEXT("DuplicateLevelInfo"));
}

// 823b2680
void ANote::CheckForErrors()
{
    Super::CheckForErrors();
    GWarn->MapCheck_Add(MCTYPE_NOTE, this, *Text, MCACTION_NONE, TEXT(""));
}

// 823b3398
void ALight::CheckForErrors()
{
    Super::CheckForErrors();
    if (!LightComponent)
        WarnAbout(this, TEXT("%s : Light actor has NULL LightComponent property - please delete!"), TEXT("LightComponentNull"), MCACTION_DELETE);
}

// 823b2bc8
void AStaticMeshActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (!StaticMeshComponent)
        WarnAbout(this, TEXT("%s : Static mesh actor has NULL StaticMeshComponent property - please delete!"), TEXT("StaticMeshComponent"), MCACTION_DELETE);
    else if (!StaticMeshComponent->StaticMesh)
        WarnAbout(this, TEXT("%s : Static mesh actor has NULL StaticMesh property"), TEXT("StaticMeshNull"), MCACTION_DELETE);
}

// 824bc110
void ATerrain::CheckForErrors()
{
    for (INT i = 0; i < Layers.Num(); i++)
        if (!Layers(i).Setup)
            GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(TEXT("%s - Layer missing setup at index %d!"), *GetName(), i), MCACTION_DELETE, TEXT(""));
}

// 823b3538
void ALevelStreamingVolume::CheckForErrors()
{
    Super::CheckForErrors();
    if (Outer != GWorld->PersistentLevel)
        WarnAbout(this, TEXT("LevelStreamingVolume is not in the persistent level - please delete"), TEXT("LevelStreamingVolume"), MCACTION_DELETE);
}

// 823b35b0
void ADynamicBlockingVolume::CheckForErrors()
{
    Super::CheckForErrors();
    const UPrimitiveComponent* const shape = CollisionComponent;
    const UBOOL bBlocksPlayers = bCollideActors && bBlockActors && shape && shape->CollideActors && shape->BlockActors && shape->BlockNonZeroExtent;
    if (!bBlocksPlayers && shape && shape->BlockRigidBody)
        WarnAbout(this, TEXT("DynamicBlockingVolume does not block players but does block ragdolls (BlockRigidBody is TRUE)."), TEXT("DynamicBVNotPlayerButRB"));
}

// 8245e840
void ARB_ConstraintActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (!ConstraintSetup)
        WarnAbout(this, TEXT("%s : RB_ConstraintActor actor has NULL ConstraintSetup property - please delete!"), TEXT("ConstraintSetupNull"), MCACTION_DELETE);
    if (!ConstraintInstance)
        WarnAbout(this, TEXT("%s : RB_ConstraintActor actor has NULL ConstraintInstance property - please delete!"), TEXT("ConstraintInstanceNull"), MCACTION_DELETE);

    if (ConstraintActor1 && ConstraintActor2) {
        if (ConstraintActor1->bStatic && ConstraintActor2->bStatic)
            WarnAbout(this, TEXT("%s : RB_ConstraintActor actor connects two static actors!"), TEXT("BothConstraintsStatic"));
    } else if (const AActor* const single = ConstraintActor1 ? ConstraintActor1 : ConstraintActor2) {
        if (single->bStatic)
            WarnAbout(this, TEXT("%s : RB_ConstraintActor actor is connected to a single static actor"), TEXT("ConstraintStaticOnly"));
    } else
        WarnAbout(this, TEXT("%s : both of RB_ConstraintActor's ConstraintActors are NULL"), TEXT("BothConstraintsNull"));
}

// the names of an ambient sound and of its owner go in front of the text
static void WarnAboutSound(AActor* sound, const TCHAR* format, const TCHAR* group)
{
    const FString owner = sound->Owner ? sound->Owner->GetName() : FString(TEXT(""));
    GWarn->MapCheck_Add(MCTYPE_WARNING, sound, *Printf(format, *sound->GetName(), *owner), MCACTION_NONE, group);
}

// 822e6c48
void AAmbientSoundSimple::CheckForErrors()
{
    Super::CheckForErrors();
    if (!AmbientProperties)
        WarnAboutSound(this, TEXT("%s::%s : Ambient sound has NULL AmbientProperties"), TEXT("NullAmbientProperties"));
    else if (!AmbientProperties->Wave && !IsA(AAmbientSoundNonLoop::StaticClass()))
        WarnAboutSound(this, TEXT("%s::%s : Ambient sound's AmbientProperties has a NULL Wave"), TEXT("NullAmbientWave"));
    if (!SoundNodeInstance)
        WarnAboutSound(this, TEXT("%s::%s : Ambient sound has NULL SoundNodeInstance"), TEXT("NullSoundNodeInstance"));
}

// 822e6570
void AAmbientSoundNonLoop::CheckForErrors()
{
    Super::CheckForErrors();
    if (!SoundNodeInstance)
        return;
    const USoundNodeAmbientNonLoop* const node = Cast<USoundNodeAmbientNonLoop>(SoundNodeInstance);
    if (!node) {
        WarnAboutSound(this, TEXT("%s::%s : AmbientSoundNonLoop has a non-USoundNodeAmbientNonLoop SoundNodeInstance"), TEXT("NonAmbientSoundNonLoopInstance"));
        return;
    }
    for (INT i = 0; i < node->SoundSlots.Num(); i++)
        if (node->SoundSlots(i).Wave)
            return;
    WarnAboutSound(this, TEXT("%s::%s : AmbientSoundNonLoop has no Slots containing a Wave"), TEXT("NoSlotsWithWave"));
}

// 823b2ef8
void APawn::CheckForErrors()
{
    Super::CheckForErrors();
}

// the point at the end of the only path, when that path is a special one
static ANavigationPoint* OnlySpecialEnd(const ANavigationPoint* nav)
{
    if (nav->PathList.Num() != 1 || !nav->PathList(0) || !nav->PathList(0)->bSkipPrune)
        return nullptr;
    return ResolveNavReference(nav->PathList(0)->End);
}

// 823b2f00
void ANavigationPoint::CheckForErrors()
{
    Super::CheckForErrors();
    for (FActorIterator it; it; ++it) {
        const ANavigationPoint* const other = Cast<ANavigationPoint>(*it);
        if (other && other != this && other->NavGuid == NavGuid)
            GWarn->MapCheck_Add(MCTYPE_ERROR, this, *Printf(TEXT("Nav %s shares GUID with %s"), *GetName(), *other->GetName()), MCACTION_NONE, TEXT("SamePathNodeGUID"));
    }

    const AWorldInfo* const info = GWorld->GetWorldInfo();
    if (!info->bHasPathNodes)
        return;
    if (!CylinderComponent)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("NavigationPoint has NULL CylinderComponent - please delete!"), MCACTION_DELETE, TEXT("CylinderComponentNull"));
    if (!bDestinationOnly && !info->bNoPathWarnings) {
        if (PathList.Num() == 0)
            WarnAbout(this, TEXT("No paths from %s"), TEXT("NoPathsFromPoint"));
        else if (ANavigationPoint* const end = OnlySpecialEnd(this))
            if (OnlySpecialEnd(end) == this)
                GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(TEXT("Only special action path to world: %s"), *end->GetName()), MCACTION_NONE, TEXT("OnlySpecialPathsFromPoint"));
    }
    if (ExtraCost < 0)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("Extra Cost cannot be less than zero!"), MCACTION_NONE, TEXT("ExtraCostZero"));
    if (Location.Z > info->StallZ)
        WarnAbout(this, TEXT("NavigationPoint above level's StallZ!"), TEXT("NavPointAboveStallZ"));
}

// 823af188
void ADoorMarker::CheckForErrors()
{
    Super::CheckForErrors();
    if (!MyDoor)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("DoorMarker with no door"), MCACTION_NONE, TEXT("DoorMarkerNoDoor"));
}

// 823a6e30
void ACoverLink::CheckForErrors()
{
    Super::CheckForErrors();
    for (INT i = 0; i < Slots.Num(); i++) {
        const FCoverSlot& slot = Slots(i);
        if (slot.CoverType == CT_None)
            GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(TEXT("%s Slot %d has not CoverType"), *GetName(), i), MCACTION_NONE, TEXT(""));
        const ACoverLink* const mantleLink = Cast<ACoverLink>(ResolveNavReference(slot.MantleTarget));
        if (mantleLink && (slot.MantleTarget.SlotIdx < 0 || slot.MantleTarget.SlotIdx >= mantleLink->Slots.Num()))
            GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(TEXT("%s Slot %d has invalid mantle target!"), *GetName(), i), MCACTION_NONE, TEXT(""));
    }
}

// 823ac6e0
void ACoverGroup::CheckForErrors()
{
    Super::CheckForErrors();
    TArray<INT> networks;
    for (INT i = 0; i < CoverLinkRefs.Num(); i++)
        if (const ACoverLink* const link = Cast<ACoverLink>(ResolveNavReference(CoverLinkRefs(i))))
            networks.AddUniqueItem(link->NetworkID);
    if (networks.Num() > 1)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("Contains references to links in different navigation networks!"), MCACTION_NONE, TEXT(""));
}

// 823afa00
void ARoute::CheckForErrors()
{
    Super::CheckForErrors();
    for (INT i = 0; i < NavList.Num(); i++)
        if (!ResolveNavReference(NavList(i)))
            GWarn->MapCheck_Add(MCTYPE_ERROR, this, *Printf(TEXT("NavList Index %d Has Invalid NavigationPoint"), i), MCACTION_NONE, TEXT(""));
}
