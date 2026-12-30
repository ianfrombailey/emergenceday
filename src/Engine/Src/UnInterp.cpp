// the sequence action that plays a matinee.
#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnWorld.h"

constexpr FLOAT END_TOLERANCE = 0.0001f;
// the links of the action
enum { INPUT_Play, INPUT_Reverse, INPUT_Stop, INPUT_Pause, INPUT_ChangeDirection, INPUT_Count };
enum { OUTPUT_Completed, OUTPUT_Aborted };

void AMatineeActor::eventUpdate() { ProcessEvent(FindFunctionChecked(ENGINE_Update), nullptr); }

static void ForgetLatentAction(AActor* actor, USeqAct_Interp* action)
{
    for (INT i = actor->LatentActions.Num() - 1; i >= 0; i--)
        if (actor->LatentActions(i) == action)
            actor->LatentActions.Remove(i);
}

static UInterpGroupInst* AddGroupInst(USeqAct_Interp* action, UClass* instanceClass, UInterpGroup* group, AActor* actor)
{
    auto* const instance = static_cast<UInterpGroupInst*>(UObject::StaticConstructObject(instanceClass, action, NAME_None, RF_Transactional));
    action->GroupInst.AddItem(instance);
    instance->InitGroupInst(group, actor);
    return instance;
}

// 824054c0: the data may be linked directly, through the variable links of the sequence around this one, or by name
UInterpData* USeqAct_Interp::FindInterpDataFromVariable()
{
    USequence* root = Cast<USequence>(Outer);
    for (USequence* sequence = ParentSequence; sequence; sequence = sequence->ParentSequence)
        root = sequence;
    if (!root || VariableLinks.Num() <= 0 || VariableLinks(0).ExpectedType != UInterpData::StaticClass() || VariableLinks(0).LinkedVariables.Num() <= 0)
        return nullptr;

    USequenceVariable* variable = VariableLinks(0).LinkedVariables(0);
    while (variable) {
        if (auto* const data = Cast<UInterpData>(variable))
            return data;
        if (auto* const external = Cast<USeqVar_External>(variable)) {
            variable = nullptr;
            USequence* const sequence = Cast<USequence>(external->Outer);
            if (!sequence)
                return nullptr;
            for (INT i = 0; i < sequence->VariableLinks.Num(); i++) {
                const FSeqVarLink& link = sequence->VariableLinks(i);
                if (link.LinkVar != external->GetFName())
                    continue;
                variable = nullptr;
                for (INT j = 0; j < link.LinkedVariables.Num() && !variable; j++)
                    variable = link.LinkedVariables(j);
            }
        } else if (auto* const named = Cast<USeqVar_Named>(variable)) {
            TArray<USequenceVariable*> variables;
            root->FindNamedVariables(named->FindVarName, 0, variables, 1);
            return variables.Num() == 1 ? Cast<UInterpData>(variables(0)) : nullptr;
        } else {
            return nullptr;
        }
    }
    return nullptr;
}

// 82406bb8
void USeqAct_Interp::InitInterp()
{
    InterpData = FindInterpDataFromVariable();
    if (!InterpData)
        return;
    for (INT i = 0; i < InterpData->InterpGroups.Num(); i++) {
        UInterpGroup* const group = InterpData->InterpGroups(i);
        if (auto* const director = Cast<UInterpGroupDirector>(group)) {
            // every player looks through the director
            UBOOL bHasPlayer = 0;
            if (GIsGame) {
                for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController) {
                    if (auto* const player = Cast<APlayerController>(controller)) {
                        AddGroupInst(this, UInterpGroupInstDirector::StaticClass(), director, player);
                        bHasPlayer = 1;
                    }
                }
            }
            if (!bHasPlayer)
                AddGroupInst(this, UInterpGroupInstDirector::StaticClass(), director, nullptr);
            continue;
        }
        // the others have an instance for each actor that is linked to their name, or one without an actor
        TArray<UObject**> objects;
        GetObjectVars(objects, *group->GroupName.ToString());
        for (INT j = 0; j < objects.Num() || j == 0; j++)
            AddGroupInst(this, UInterpGroupInst::StaticClass(), group, j < objects.Num() ? Cast<AActor>(*objects(j)) : nullptr);
    }
}

// 82406ff0
void USeqAct_Interp::TermInterp()
{
    for (INT i = 0; i < GroupInst.Num(); i++)
        GroupInst(i)->TermGroupInst(1);
    GroupInst.Empty();
    InterpData = nullptr;
}

// 824070b0
void USeqAct_Interp::AddPlayerToDirectorTracks(APlayerController* PC)
{
    if (!PC || !InterpData || GroupInst.Num() <= 0 || !GIsGame)
        return;
    for (INT i = 0; i < InterpData->InterpGroups.Num(); i++) {
        auto* const director = Cast<UInterpGroupDirector>(InterpData->InterpGroups(i));
        if (!director)
            continue;
        UBOOL bIsKnown = 0;
        for (INT j = 0; j < GroupInst.Num() && !bIsKnown; j++)
            bIsKnown = GroupInst(j)->Group == director && GroupInst(j)->GroupActor == PC;
        if (!bIsKnown)
            AddGroupInst(this, UInterpGroupInstDirector::StaticClass(), director, PC);
    }
}

// 824071f8
void USeqAct_Interp::UpdateInterp(FLOAT newPosition, UBOOL bPreview, UBOOL bJump)
{
    if (!InterpData)
        return;
    if (newPosition < 0.f)
        newPosition = 0.f;
    else if (!(newPosition < InterpData->InterpLength))
        newPosition = InterpData->InterpLength;
    for (INT i = 0; i < GroupInst.Num(); i++)
        GroupInst(i)->Group->UpdateGroup(newPosition, GroupInst(i), bPreview, bJump);

    // the cover that moved along is looked at again once the time of the path building is passed
    if (bInterpForPathBuilding && !(Position > InterpData->PathBuildTime) && newPosition > InterpData->PathBuildTime) {
        for (INT i = 0; i < LinkedCover.Num(); i++) {
            ACoverLink* const link = LinkedCover(i);
            if (!link->IsEnabled())
                continue;
            for (INT j = 0; j < link->Slots.Num(); j++)
                if (link->Slots(j).bEnabled)
                    link->AutoAdjustSlot(j, 1);
        }
    }
    Position = newPosition;
}

// 82407368
void USeqAct_Interp::ResetMovementInitialTransforms()
{
    if (!InterpData)
        return;
    for (INT i = 0; i < GroupInst.Num(); i++) {
        UInterpGroupInst* const group = GroupInst(i);
        for (INT j = 0; j < group->TrackInst.Num(); j++)
            if (auto* const move = Cast<UInterpTrackInstMove>(group->TrackInst(j)))
                move->CalcInitialTransform(static_cast<UInterpTrackMove*>(group->Group->InterpTracks(j)), 1);
    }
}

// 824074c0
UInterpGroupInst* USeqAct_Interp::FindFirstGroupInstByName(FName groupName)
{
    if (groupName == NAME_None)
        return nullptr;
    for (INT i = 0; i < GroupInst.Num(); i++)
        if (GroupInst(i)->Group->GroupName == groupName)
            return GroupInst(i);
    return nullptr;
}

// 82407538
void USeqAct_Interp::FindMovedActors(TArray<AActor*>& actors)
{
    for (INT i = 0; i < GroupInst.Num(); i++) {
        if (!GroupInst(i)->GroupActor)
            continue;
        TArray<UInterpTrack*> tracks;
        GroupInst(i)->Group->FindTracksByClass(UInterpTrackMove::StaticClass(), tracks);
        if (tracks.Num() > 0)
            actors.AddUniqueItem(GroupInst(i)->GroupActor);
    }
}

// 82406878
void USeqAct_Interp::Play()
{
    if (bForceStartPos && !bIsPlaying) {
        UpdateInterp(ForceStartPosition, 0, 1);
    } else if (bRewindOnPlay && (!bIsPlaying || bRewindIfAlreadyPlaying)) {
        if (bNoResetOnRewind)
            ResetMovementInitialTransforms();
        UpdateInterp(0.f, 0, 1);
    }
    bIsPlaying = 1;
    bPaused = 0;
    bReversePlayback = 0;
}

// 82407610
void USeqAct_Interp::SetPosition(FLOAT newPosition, UBOOL bJump)
{
    const UBOOL bWasActive = bActive;
    if (!bWasActive)
        InitInterp();
    UpdateInterp(newPosition, 0, bJump);

    // the actors go to their place now, not with their next tick
    TArray<UObject**> objects;
    GetObjectVars(objects, nullptr);
    for (INT i = 0; i < objects.Num(); i++) {
        AActor* const actor = Cast<AActor>(*objects(i));
        if (!actor || actor->bDeleteMe || actor->Physics != PHYS_Interpolating)
            continue;
        // a playing matinee is in the list already, the entry taken out below must be the one added here
        const INT index = actor->LatentActions.AddItem(this);
        actor->physInterpolating(0.f);
        actor->LatentActions.Remove(index);
    }
    if (!bWasActive)
        TermInterp();
    if (ReplicatedActor)
        ReplicatedActor->eventUpdate();
}

// 82406448
void USeqAct_Interp::NotifyLatentActors()
{
    for (INT i = 0; i < LatentActors.Num(); i++)
        if (LatentActors(i) && !LatentActors(i)->IsPendingKill())
            LatentActors(i)->eventInterpolationChanged(this);
    if (ReplicatedActor)
        ReplicatedActor->eventUpdate();
}

// 82406538
UBOOL USeqAct_Interp::UpdateOp(FLOAT deltaTime)
{
    if (!bIsPlaying)
        return 1;
    UBOOL bNotify = 1;
    if (InputLinks(INPUT_Play).bHasImpulse) {
        Play();
    } else if (InputLinks(INPUT_Reverse).bHasImpulse) {
        bReversePlayback = 1;
        bIsPlaying = 1;
        bPaused = 0;
    } else if (InputLinks(INPUT_Stop).bHasImpulse) {
        bIsPlaying = 0;
        bPaused = 0;
        bNotify = 0;
    } else if (InputLinks(INPUT_Pause).bHasImpulse) {
        bPaused = !bPaused;
    } else if (InputLinks(INPUT_ChangeDirection).bHasImpulse) {
        bReversePlayback = !bReversePlayback;
        bIsPlaying = 1;
        bPaused = 0;
    } else {
        bNotify = 0;
    }
    if (bNotify)
        NotifyLatentActors();
    for (INT i = 0; i < INPUT_Count; i++)
        InputLinks(i).bHasImpulse = 0;
    StepInterp(deltaTime, 0);
    return 0;
}

// 824066a0
void USeqAct_Interp::DeActivated()
{
    if (InterpData) {
        if (Position < END_TOLERANCE) {
            if (!OutputLinks(OUTPUT_Aborted).bDisabled)
                OutputLinks(OUTPUT_Aborted).bHasImpulse = 1;
        } else if (Position > InterpData->InterpLength - END_TOLERANCE) {
            if (!OutputLinks(OUTPUT_Completed).bDisabled)
                OutputLinks(OUTPUT_Completed).bHasImpulse = 1;
        }
    }
    for (INT i = 0; i < LatentActors.Num(); i++) {
        AActor* const actor = LatentActors(i);
        if (!actor || actor->IsPendingKill())
            continue;
        ForgetLatentAction(actor, this);
        actor->eventInterpolationFinished(this);
    }
    if (ReplicatedActor)
        ReplicatedActor->eventUpdate();
    LatentActors.Empty();
    TermInterp();
}

// 82405068
void USeqAct_Interp::CleanUp()
{
    TermInterp();
    if (ReplicatedActor)
        GWorld->DestroyActor(ReplicatedActor);
    for (INT i = 0; i < LatentActors.Num(); i++)
        if (LatentActors(i))
            ForgetLatentAction(LatentActors(i), this);
}

// 82406928
void USeqAct_Interp::StepInterp(FLOAT deltaTime, UBOOL bPreview)
{
    if (!bIsPlaying || bPaused || !InterpData)
        return;
    if (bClientSideOnly) {
        // nobody has to see it move when nobody looks
        TArray<UObject**> objects;
        GetObjectVars(objects, nullptr);
        UBOOL bIsSeen = 0;
        for (INT i = 0; i < objects.Num() && !bIsSeen; i++) {
            const AActor* const actor = Cast<AActor>(*objects(i));
            bIsSeen = actor && actor->LastRenderTime > actor->WorldInfo->TimeSeconds - 1.f;
        }
        if (!bIsSeen)
            return;
    }

    UBOOL bLooped = 0;
    FLOAT newPosition;
    if (!bReversePlayback) {
        newPosition = PlayRate * deltaTime + Position;
        if (newPosition > InterpData->InterpLength) {
            if (bLooping) {
                UpdateInterp(InterpData->InterpLength, bPreview, 0);
                if (bNoResetOnRewind)
                    ResetMovementInitialTransforms();
                UpdateInterp(0.f, bPreview, 1);
                // a sequence without a length would never get there
                while (InterpData->InterpLength > 0.f && newPosition > InterpData->InterpLength)
                    newPosition -= InterpData->InterpLength;
                bLooped = 1;
            } else {
                newPosition = InterpData->InterpLength;
                bIsPlaying = 0;
            }
        }
    } else {
        newPosition = Position - PlayRate * deltaTime;
        if (newPosition < 0.f) {
            if (bLooping) {
                UpdateInterp(0.f, bPreview, 0);
                UpdateInterp(InterpData->InterpLength, bPreview, 1);
                while (InterpData->InterpLength > 0.f && newPosition < 0.f)
                    newPosition += InterpData->InterpLength;
                bLooped = 1;
            } else {
                newPosition = 0.f;
                bIsPlaying = 0;
            }
        }
    }
    UpdateInterp(newPosition, bPreview, 0);

    if (ReplicatedActor) {
        if (bLooped)
            ReplicatedActor->eventUpdate();
        else
            ReplicatedActor->Position = newPosition;
    }
}

// 824053d8: a new action gets its data at once, drawn below it and linked to its first variable
void USeqAct_Interp::OnCreated()
{
    ObjInstanceVersion = ObjClassVersion;
    auto* const sequence = static_cast<USequence*>(Outer);
    auto* const data = static_cast<UInterpData*>(UObject::StaticConstructObject(UInterpData::StaticClass(), Outer, NAME_None, RF_Transactional));
    if (!sequence->AddSequenceObject(data, 0))
        return;
    data->ObjPosX = ObjPosX;
    data->ObjPosY = ObjPosY + 200;
    data->OnCreated();
    data->Modify(0);
    VariableLinks(0).LinkedVariables.AddItem(data);
}

// 824052d0: takes number and names of the inputs from the class, the other links stay
void USeqAct_Interp::UpdateObject()
{
    Modify(0);
    const auto& links = static_cast<USeqAct_Interp*>(Class->GetDefaultObject())->InputLinks;
    while (InputLinks.Num() > links.Num())
        InputLinks.Remove(InputLinks.Num() - 1);
    while (InputLinks.Num() < links.Num())
        InputLinks.AddItem(FSeqOpInputLink{});
    for (INT i = 0; i < InputLinks.Num(); i++)
        InputLinks(i).LinkDesc = links(i).LinkDesc;
    ObjInstanceVersion = ObjClassVersion;
}

// 82405138
INT UInterpData::FindGroupByName(FName groupName) const
{
    if (groupName != NAME_None)
        for (INT i = 0; i < InterpGroups.Num(); i++)
            if (InterpGroups(i)->GroupName == groupName)
                return i;
    return -1;
}

// 824051a8
void UInterpData::GetAllEventNames(TArray<FName>& eventNames) const
{
    TArray<UInterpTrack*> tracks;
    for (INT i = 0; i < InterpGroups.Num(); i++)
        InterpGroups(i)->FindTracksByClass(UInterpTrackEvent::StaticClass(), tracks);
    for (INT t = 0; t < tracks.Num(); t++) {
        const auto& keys = static_cast<UInterpTrackEvent*>(tracks(t))->EventTrack;
        for (INT i = 0; i < keys.Num(); i++)
            eventNames.AddUniqueItem(keys(i).EventName);
    }
}

// 82405720: one variable link for each group that needs an actor, one output for each event of the data
void USeqAct_Interp::UpdateConnectorsFromData()
{
    UInterpData* const data = FindInterpDataFromVariable();
    if (!data) {
        // the link to the data and the two fixed outputs stay
        if (VariableLinks.Num() > 1)
            VariableLinks.Remove(1, VariableLinks.Num() - 1);
        if (OutputLinks.Num() > 2)
            OutputLinks.Remove(2, OutputLinks.Num() - 2);
        return;
    }

    for (INT i = VariableLinks.Num() - 1; i > 0; i--) {
        if (VariableLinks(i).PropertyName != NAME_None)
            continue;
        const INT group = data->FindGroupByName(FName(*VariableLinks(i).LinkDesc));
        if (group == -1 || data->InterpGroups(group)->IsA(UInterpGroupDirector::StaticClass()))
            VariableLinks.Remove(i);
    }
    for (INT i = 0; i < data->InterpGroups.Num(); i++) {
        const UInterpGroup* const group = data->InterpGroups(i);
        if (group->IsA(UInterpGroupDirector::StaticClass()))
            continue;
        const FString name = group->GroupName.ToString();
        UBOOL bFound = 0;
        for (INT j = 0; j < VariableLinks.Num() && !bFound; j++)
            bFound = VariableLinks(j).LinkDesc == name;
        if (bFound)
            continue;
        FSeqVarLink& link = VariableLinks(VariableLinks.AddZeroed());
        link.ExpectedType = USeqVar_Object::StaticClass();
        link.LinkDesc = name;
        link.MinVars = 0;
        link.MaxVars = 255;
    }

    TArray<FName> eventNames;
    data->GetAllEventNames(eventNames);
    for (INT i = OutputLinks.Num() - 1; i > 1; i--)
        if (eventNames.FindItem(FName(*OutputLinks(i).LinkDesc)) == -1)
            OutputLinks.Remove(i);
    for (INT i = 0; i < eventNames.Num(); i++) {
        const FString name = eventNames(i).ToString();
        UBOOL bFound = 0;
        for (INT j = 0; j < OutputLinks.Num() && !bFound; j++)
            bFound = OutputLinks(j).LinkDesc == name;
        if (!bFound)
            OutputLinks(OutputLinks.AddZeroed()).LinkDesc = name;
    }
}

// 82406148: the inputs play, reverse and change direction start the matinee
void USeqAct_Interp::Activated()
{
    const auto netMode = GWorld->GetWorldInfo()->NetMode;
    if (bIsPlaying || (bClientSideOnly && netMode == NM_DedicatedServer))
        return;
    constexpr INT playLink = 0, reverseLink = 1, changeDirLink = 4;
    if (!InputLinks(playLink).bHasImpulse && !InputLinks(reverseLink).bHasImpulse && !InputLinks(changeDirLink).bHasImpulse)
        return;

    InitInterp();
    if (InputLinks(playLink).bHasImpulse) {
        Play();
    } else {
        bReversePlayback = InputLinks(reverseLink).bHasImpulse ? 1 : !bReversePlayback;
        bIsPlaying = 1;
        bPaused = 0;
    }

    TArray<UObject**> objects;
    GetObjectVars(objects, nullptr);
    for (INT i = 0; i < objects.Num(); i++) {
        if (auto* const actor = Cast<AActor>(*objects(i))) {
            PreActorHandle(actor);
            actor->performPhysics(1.f);
            actor->eventInterpolationStarted(this);
        }
    }

    // the clients follow an actor that carries the state of the matinee
    if (bClientSideOnly || (netMode != NM_DedicatedServer && netMode != NM_ListenServer))
        return;
    if (!ReplicatedActor || ReplicatedActor->bDeleteMe) {
        ReplicatedActor = static_cast<AMatineeActor*>(GWorld->SpawnActor(AMatineeActor::StaticClass(), NAME_None, {}, {}));
        ReplicatedActor->InterpAction = this;
    }
    if (ReplicatedActor)
        ReplicatedActor->eventUpdate();
}

// 824050f0
FString UInterpData::GetValueStr() { return Printf(TEXT("Matinee Data (%3.1fs)"), InterpLength); }

// 82404de8: a client moves the matinee itself between two updates of the server
void AMatineeActor::TickSpecial(FLOAT deltaTime)
{
    if (Role < ROLE_Authority && bIsPlaying && InterpAction)
        InterpAction->StepInterp(deltaTime, 0);
}

UBOOL AController::eventMoverFinished()
{
    UBOOL result = 0;
    ProcessEvent(FindFunctionChecked(ENGINE_MoverFinished), &result);
    return result;
}

// the controllers that wait for this mover. it is watched further when one of them goes on waiting.
static void NotifyMoverFinished(AInterpActor* mover)
{
    mover->bMonitorMover = 0;
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (controller->PendingMover == mover && !controller->eventMoverFinished())
            mover->bMonitorMover = 1;
    mover->MaxZVelocity = 0.f;
}

// 82404e30: a mover is done when it stands still, a lift already when it has lost half of its speed upwards
void AInterpActor::TickSpecial(FLOAT deltaTime)
{
    if (!bMonitorMover) {
        MaxZVelocity = 0.f;
    } else if (Velocity.X == 0.f && Velocity.Y == 0.f && Velocity.Z == 0.f) {
        NotifyMoverFinished(this);
    } else {
        MaxZVelocity = MaxZVelocity - Velocity.Z < 0.f ? Velocity.Z : MaxZVelocity;
        if (bMonitorZVelocity && Velocity.Z > 0.f && MaxZVelocity > 2.f * Velocity.Z) {
            NotifyMoverFinished(this);
            bMonitorZVelocity = bMonitorMover;
        }
    }
}
