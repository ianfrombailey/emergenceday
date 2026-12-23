// what the map check of the editor says about the single classes of actors.
#include "EngineEnums.h"
#include "UnMisc.h"
#include "UnModel.h"
#include "UnNavigation.h"
#include "UnOutputDevice.h"

constexpr DWORD CLASS_Placeable = 0x200;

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
