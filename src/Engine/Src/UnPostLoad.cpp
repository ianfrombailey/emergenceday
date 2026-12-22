// what objects do once they are read from a package.
#include "EngineClasses.h"
#include "UnLinker.h"

// 8231ff40
void AActor::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < Attached.Num(); i++)
        if (!Attached(i) || Attached(i)->Base != this || Attached(i)->bDeleteMe)
            Attached.Remove(i--);
    for (INT i = 0; i < Touching.Num(); i++)
        if (!Touching(i) || Touching(i)->bDeleteMe)
            Touching.Remove(i--);
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->Owner = this;

    if (GetLinkerVersion() < 0xf2)
        for (INT i = 0; i < Components.Num(); i++)
            if (UPrimitiveComponent* component = Cast<UPrimitiveComponent>(Components(i))) {
                const UBOOL dynamic = UseCharacterLights || !IsStatic();
                component->LightingChannels.bInitialized = 1;
                component->LightingChannels.Dynamic = dynamic;
                component->LightingChannels.Static = !dynamic;
            }
}

// 823a1ee0
void AWorldInfo::PostLoad()
{
    Super::PostLoad();
    bBlockActors = 1;
}

// 82539938
void USkyLightComponent::PostLoad()
{
    Super::PostLoad();
    CastShadows = 0;
}

// sequences: 8234aa20 is also the start of the other three
void USequenceObject::PostLoad()
{
    if (!ParentSequence)
        ParentSequence = Cast<USequence>(Outer);
    Super::PostLoad();
}

// 82353a98: the duration had another name once
void USeqAct_Delay::PostLoad()
{
    Super::PostLoad();
    const USeqAct_Delay* defaults = static_cast<const USeqAct_Delay*>(Class->GetDefaultObject());
    if (DefaultDuration != defaults->DefaultDuration && Duration == defaults->Duration)
        Duration = DefaultDuration;
}

// 82351670, one function for both
void USeqVar_External::PostLoad()
{
    Super::PostLoad();
    if (ExpectedType)
        ObjColor = static_cast<const USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjColor;
}
void USeqVar_Named::PostLoad()
{
    Super::PostLoad();
    if (ExpectedType)
        ObjColor = static_cast<const USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjColor;
}

// inputs of older files that have no volume are at full volume
static void AddInputVolumes(TArray<FLOAT>& volumes, INT children)
{
    for (INT i = volumes.Num() > 0 ? 0 : volumes.Num(); i < children; i++)
        volumes.InsertItem(1.f, i);
}
// 8246e8e8
void USoundNodeMixer::PostLoad()
{
    Super::PostLoad();
    if (Linker && Linker->ArVer < 0xfc) {
        AddInputVolumes(InputVolume, ChildNodes.Num());
        MarkPackageDirty();
    }
}
// 82471c68
void USoundNodeConcatenator::PostLoad()
{
    Super::PostLoad();
    if (Linker && Linker->ArVer < 0x11c) {
        AddInputVolumes(InputVolume, ChildNodes.Num());
        MarkPackageDirty();
    }
}

// 82407890: the sets of the tracks go to the group
void UInterpGroup::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < InterpTracks.Num(); i++)
        if (!InterpTracks(i))
            InterpTracks.Remove(i--);
    for (INT i = 0; i < InterpTracks.Num(); i++) {
        UInterpTrackAnimControl* track = Cast<UInterpTrackAnimControl>(InterpTracks(i));
        if (!track)
            continue;
        for (INT j = 0; j < track->AnimSets.Num(); j++)
            GroupAnimSets.AddUniqueItem(track->AnimSets(j));
        track->AnimSets.Empty();
    }
}

// 824d6398
void UParticleModuleRequired::PostLoad()
{
    Super::PostLoad();
    if (SubImages_Horizontal < 1)
        SubImages_Horizontal = 1;
    if (SubImages_Vertical < 1)
        SubImages_Vertical = 1;
}
