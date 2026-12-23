// the camera of a player: what it looks at.
#include "EngineNames.h"
#include "UnNavigation.h"

static UBOOL IsAlive(const AActor* actor) { return actor && !actor->bDeleteMe; }

void AActor::eventBecomeViewTarget(APlayerController* PC)
{
    struct {
        APlayerController* PC;
    } parms = {PC};
    ProcessEvent(FindFunctionChecked(ENGINE_BecomeViewTarget), &parms);
}

void AActor::eventEndViewTarget(APlayerController* PC)
{
    struct {
        APlayerController* PC;
    } parms = {PC};
    ProcessEvent(FindFunctionChecked(ENGINE_EndViewTarget), &parms);
}

// 824216c0
void ACamera::AssignViewTarget(AActor* newTarget, FTViewTarget& VT)
{
    if (!newTarget || newTarget == VT.Target)
        return;
    AActor* const oldTarget = VT.Target;
    VT.Target = newTarget;
    VT.AspectRatio = DefaultAspectRatio;
    VT.POV.FOV = DefaultFOV;
    newTarget->eventBecomeViewTarget(PCOwner);
    if (oldTarget)
        oldTarget->eventEndViewTarget(PCOwner);
    if (!PCOwner->IsLocalPlayerController() && GWorld->GetWorldInfo()->NetMode != NM_Client)
        PCOwner->eventClientSetViewTarget(VT.Target, 0.f);
}

// 824215c8
void ACamera::SetViewTarget(AActor* newViewTarget, FLOAT transitionTime)
{
    if (!newViewTarget)
        newViewTarget = PCOwner;
    CheckViewTarget(ViewTarget);
    if (PendingViewTarget.Target)
        CheckViewTarget(PendingViewTarget);
    if (newViewTarget != ViewTarget.Target) {
        if (transitionTime > 0.f) {
            BlendLength = BlendTimeToGo = transitionTime;
            AssignViewTarget(newViewTarget, PendingViewTarget);
            CheckViewTarget(PendingViewTarget);
            return;
        }
        AssignViewTarget(newViewTarget, ViewTarget);
        CheckViewTarget(ViewTarget);
    }
    PendingViewTarget.Target = nullptr;
}

// 824217e8: follows a player to the new pawn, and falls back to the own one
void ACamera::CheckViewTarget(FTViewTarget& VT)
{
    if (!VT.Target)
        VT.Target = PCOwner;
    if (VT.Target == PCOwner || (VT.Target->GetAPawn() && VT.Target == PCOwner->Pawn))
        VT.PRI = nullptr;
    else if (VT.Target->GetAController())
        VT.PRI = VT.Target->GetAController()->PlayerReplicationInfo;
    else if (VT.Target->GetAPawn())
        VT.PRI = VT.Target->GetAPawn()->PlayerReplicationInfo;
    else
        VT.PRI = Cast<APlayerReplicationInfo>(VT.Target);

    if (IsAlive(VT.PRI) && !(IsAlive(VT.Target) && VT.Target->GetAPawn() && VT.Target->GetAPawn()->PlayerReplicationInfo == VT.PRI)) {
        VT.Target = nullptr;
        AController* const controller = VT.PRI->Owner ? VT.PRI->Owner->GetAController() : nullptr;
        if (controller && IsAlive(controller->Pawn))
            AssignViewTarget(controller->Pawn, VT);
        else
            VT.PRI = nullptr;
    }
    if (!IsAlive(VT.Target)) {
        APawn* const pawn = PCOwner->Pawn;
        AssignViewTarget(IsAlive(pawn) && !pawn->bPendingDelete ? static_cast<AActor*>(pawn) : PCOwner, VT);
    }
    PCOwner->ViewTarget = VT.Target;
    PCOwner->RealViewTarget = VT.PRI;
}
