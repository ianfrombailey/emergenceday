// what an animation does at a moment of it: a sound, a function of the actor, a script of the notify, a footstep.
#include "Decomp.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnProp.h"
#include "UnWorld.h"

constexpr DWORD FUNC_Delegate = 0x100000;

static UBOOL HasBegunPlay()
{
    const ULevel* level = GWorld->PersistentLevel;
    return level->Actors.Num() != 0 && GWorld->GetWorldInfo()->bBegunPlay;
}

// 823e5b50
void UAnimNotify_Sound::Notify(UAnimNodeSequence* nodeSequence)
{
    USkeletalMeshComponent* component = nodeSequence->SkelComponent;
    AActor* owner = component->Owner;
    UAudioComponent* audio = CreateAudioComponent(SoundCue, component->Scene, owner, 0, 0);
    if (!audio)
        return;
    if (BoneName != NAME_None) {
        audio->bUseOwnerLocation = 0;
        audio->Location = component->GetBoneLocation(BoneName);
    } else if (!bFollowActor || !owner) {
        audio->bUseOwnerLocation = 0;
        audio->Location = component->LocalToWorld.WPlane;
    }
    audio->SubtitlePriority = 10000.f;
    audio->bNonRealtime = !GIsGame;
    audio->bAllowSpatialization = audio->bAllowSpatialization && GIsGame;
    audio->bAutoDestroy = 1;
    PlayAudioComponent(audio);
}

// 823e5c88
void UAnimNotify_Script::Notify(UAnimNodeSequence* nodeSequence)
{
    AActor* owner = nodeSequence->SkelComponent->Owner;
    if (!owner || NotifyName == NAME_None || !HasBegunPlay())
        return;
    UFunction* function = owner->FindFunctionChecked(NotifyName);
    if (!function)
        return;
    if (function->FunctionFlags & FUNC_Delegate) {
        const FString propertyName = Printf(TEXT("__%s__Delegate"), *NotifyName.ToString());
        const UDelegateProperty* property = owner->Class->FindField<UDelegateProperty, 0>(*propertyName);
        owner->ProcessDelegate(NotifyName, reinterpret_cast<FScriptDelegate*>(reinterpret_cast<BYTE*>(owner) + property->Offset), nullptr);
    } else {
        owner->ProcessEvent(function, nullptr);
    }
}

void UAnimNotify_Scripted::eventNotify(AActor* Owner, UAnimNodeSequence* AnimSeqInstigator)
{
    struct {
        AActor* Owner;
        UAnimNodeSequence* AnimSeqInstigator;
    } parms = {Owner, AnimSeqInstigator};
    ProcessEvent(FindFunctionChecked(ENGINE_Notify), &parms);
}

// 823e5de0
void UAnimNotify_Scripted::Notify(UAnimNodeSequence* nodeSequence)
{
    AActor* owner = nodeSequence->SkelComponent->Owner;
    if (owner && HasBegunPlay())
        eventNotify(owner, nodeSequence);
}

void APawn::eventPlayFootStepSound(INT FootDown)
{
    struct {
        INT FootDown;
    } parms = {FootDown};
    ProcessEvent(FindFunctionChecked(ENGINE_PlayFootStepSound), &parms);
}

// 823e5e80
void UAnimNotify_Footstep::Notify(UAnimNodeSequence* nodeSequence)
{
    AActor* owner = nodeSequence && nodeSequence->SkelComponent ? nodeSequence->SkelComponent->Owner : nullptr;
    if (owner && owner->GetAPawn())
        owner->GetAPawn()->eventPlayFootStepSound(FootDown);
}
