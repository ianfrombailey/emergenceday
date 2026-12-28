// kismet events: what may start them, and starting them.
#include "UnNavigation.h"
#include "UnClient.h"
#include "UnNetwork.h"

// 8234bea0
UBOOL USequence::IsEnabled() const { return bEnabled && (!ParentSequence || ParentSequence->IsEnabled()); }

// 8234e160
UBOOL USequenceEvent::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    if (bClientSideOnly ? !GEngine->Client : GWorld->NetDriver && GWorld->NetDriver->ServerConnection)
        return 0;
    if (!GWorld->PersistentLevel->Actors.Num() || !GWorld->GetWorldInfo()->bBegunPlay || IsPendingKill() || (ParentSequence && !ParentSequence->IsEnabled())
        || !originator || (bPlayerOnly && !(instigator && instigator->IsControlledByPlayer())))
        return 0;
    if ((MaxTriggerCount && TriggerCount >= MaxTriggerCount)
        || (ReTriggerDelay != 0.f && TriggerCount && !(ReTriggerDelay < GWorld->GetTimeSeconds() - ActivationTime)))
        return 0;
    if (!bTest && bEnabled)
        ActivateEvent(originator, instigator, outputs);
    return 1;
}

// 8234df08
void USequenceEvent::ActivateEvent(AActor* originator, AActor* instigator, const TArray<INT>* outputs, UBOOL bPushTop)
{
    Originator = originator;
    Instigator = instigator;
    ActivationTime = GWorld->GetTimeSeconds();
    bActive = 1;
    TriggerCount++;
    Activated();
    ProcessEvent(FindFunctionChecked(ENGINE_Activated), nullptr);
    InitializeLinkedVariableValues();
    PopulateLinkedVariableValues();

    const INT num = outputs ? outputs->Num() : OutputLinks.Num();
    for (INT i = 0; i < num; i++) {
        const INT index = outputs ? (*outputs)(i) : i;
        if (index >= 0 && index < OutputLinks.Num() && !OutputLinks(index).bDisabled)
            OutputLinks(index).bHasImpulse = 1;
    }
    if (GEngine->bOnScreenKismetWarnings && bOutputObjCommentToScreen)
        for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
            if (APlayerController* const player = Cast<APlayerController>(controller))
                player->eventClientMessage(ObjComment);
    ParentSequence->QueueSequenceOp(this, bPushTop);
}

// 8233e088
void APlayerController::eventClientMessage(const FString& S, FName Type, FLOAT MsgLifeTime)
{
    struct { FString S; FName Type; FLOAT MsgLifeTime; } parms = {S, Type, MsgLifeTime};
    ProcessEvent(FindFunctionChecked(ENGINE_ClientMessage), &parms);
}

// 8234e5b8: never starts it by itself, CheckTouchActivate and CheckUnTouchActivate do
UBOOL USeqEvent_Touch::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    if (!bEnabled || !instigator)
        return 0;
    UBOOL bClassFits = ClassProximityTypes.Num() == 0;
    for (INT i = 0; i < ClassProximityTypes.Num() && !bClassFits; i++)
        bClassFits = !ClassProximityTypes(i) || instigator->IsA(ClassProximityTypes(i));
    return bClassFits && USequenceEvent::CheckActivate(originator, instigator, 1, outputs);
}

// the one who shot counts when the event asks for it
static AActor* TouchInstigator(const USeqEvent_Touch* event, AActor* instigator)
{
    const AProjectile* const projectile = event->bUseInstigator ? Cast<AProjectile>(instigator) : nullptr;
    return projectile && projectile->Instigator ? projectile->Instigator : instigator;
}

// 8234e7b8
UBOOL USeqEvent_Touch::CheckTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest)
{
    instigator = TouchInstigator(this, instigator);
    if (!CheckActivate(originator, instigator, bTest) || (bForceOverlapping && !instigator->IsOverlapping(originator)))
        return 0;
    if (!bTest) {
        TArray<INT> outputs;
        outputs.AddItem(0);
        ActivateEvent(originator, instigator, &outputs);
        TouchedList.AddItem(instigator); // one entry for each touch, each end of a touch takes one out
    }
    return 1;
}

// 8234e8d8
UBOOL USeqEvent_Touch::CheckUnTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest)
{
    instigator = TouchInstigator(this, instigator);
    // the delay does not hold back the end of a touch
    const FLOAT oldTime = ActivationTime;
    ActivationTime = 0.f;
    const INT index = CheckActivate(originator, instigator, bTest) ? TouchedList.FindItem(instigator) : -1;
    ActivationTime = oldTime;
    if (index < 0)
        return 0;
    if (!bTest) {
        TArray<INT> outputs;
        outputs.AddItem(1);
        ActivateEvent(originator, instigator, &outputs);
        TouchedList.Remove(index);
    }
    return 1;
}
