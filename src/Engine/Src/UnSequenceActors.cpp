// kismet actions that spawn, possess and compare actors, play sounds, and connect sequences with each other.
#include <cstdlib>
#include <cmath>
#include "UnAudio.h"
#include "UnNavigation.h"

static void ActivateOutput(USequenceOp* op, INT index)
{
    if (!op->OutputLinks(index).bDisabled)
        op->OutputLinks(index).bHasImpulse = 1;
}

// 82351838: takes the type and the colour of the link
void USeqVar_Named::OnConnect(USequenceObject* object, INT linkIndex)
{
    const USequenceOp* const op = Cast<USequenceOp>(object);
    if (!op)
        return;
    const FSeqVarLink& link = op->VariableLinks(linkIndex);
    if (link.LinkedVariables.FindItem(this) == -1)
        return;
    ExpectedType = link.ExpectedType;
    ObjColor = static_cast<USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjColor;
}

// 823518d8
FString USeqVar_Named::GetValueStr()
{
    return FindVarName == NAME_None ? FString(TEXT("< ??? >")) : Printf(TEXT("< %s >"), *FindVarName.ToString());
}

// 82351c60: the first actor of the targets
void USeqAct_SetCameraTarget::Activated()
{
    CameraTarget = nullptr;
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Cam Target"));
    for (INT i = 0; i < targets.Num() && !CameraTarget; i++)
        CameraTarget = Cast<AActor>(*targets(i));
    Super::Activated();
}

// 82351d30: an action that no actor took is over at once
void USeqAct_Latent::Activated()
{
    bAborted = 0;
    Super::Activated();
    if (!LatentActors.Num())
        bAborted = 1;
}

// 82351d88
void USeqAct_Possess::Activated()
{
    PawnToPossess = nullptr;
    TArray<UObject**> pawns;
    GetObjectVars(pawns, TEXT("Pawn Target"));
    if (pawns.Num() > 0)
        PawnToPossess = Cast<APawn>(*pawns(0));
    Super::Activated();
}

template <class T>
static void SwapItems(TArray<T>& items, INT a, INT b)
{
    if (a == b)
        return;
    const T item = items(a);
    items(a) = items(b);
    items(b) = item;
}

// 82342888: the inputs after the first are enable, disable and toggle
void USeqAct_ActorFactory::CheckToggle()
{
    if (InputLinks(1).bHasImpulse)
        bEnabled = 1;
    else if (InputLinks(2).bHasImpulse)
        bEnabled = 0;
    else if (InputLinks(3).bHasImpulse)
        bEnabled = !bEnabled;
}

// 82351e08
void USeqAct_ActorFactory::Activated()
{
    if (!InputLinks(0).bHasImpulse || !Factory) {
        CheckToggle();
        return;
    }
    RemainingDelay = 0.f;
    SpawnedCount = 0;
    bIsSpawning = 1;
}

// 82351e50: one actor for each delay, at the next spawn point that has room. over when all are spawned.
UBOOL USeqAct_ActorFactory::UpdateOp(FLOAT deltaTime)
{
    CheckToggle();
    if (!bEnabled || !bIsSpawning || !Factory || SpawnPoints.Num() <= 0)
        return 1;
    if (RemainingDelay > 0.f) {
        RemainingDelay -= deltaTime;
        return SpawnedCount >= SpawnCount;
    }

    if (SpawnPoints.Num() > 1) {
        if (PointSelection == PS_Random) {
            for (INT i = 0; i < SpawnPoints.Num(); i++) {
                const INT other = i + appRand() % (SpawnPoints.Num() - i);
                SwapItems(SpawnPoints, i, other);
            }
            LastSpawnIdx = -1;
        } else if (PointSelection == PS_Reverse) {
            for (INT i = 0; i < SpawnPoints.Num() / 2; i++)
                SwapItems(SpawnPoints, i, SpawnPoints.Num() - i - 1);
        }
    }

    AActor* spawned = nullptr;
    INT index = LastSpawnIdx;
    for (INT i = 0; i < SpawnPoints.Num() && !spawned; i++) {
        if (++index >= SpawnPoints.Num())
            index = 0;
        AActor* const point = SpawnPoints(index);
        if (!point)
            continue;
        spawned = Factory->CreateActor(&point->Location, &point->Rotation, this);
        if (spawned) {
            spawned->bKillDuringLevelTransition = 1;
            spawned->ProcessEvent(spawned->FindFunctionChecked(ENGINE_SpawnedByKismet), nullptr);
            SpawnedCount++;
            OnSpawned(spawned);
            LastSpawnIdx = index;
        }
    }
    RemainingDelay = SpawnDelay;
    return SpawnedCount >= SpawnCount;
}

// 823521c0
void USeqAct_ActorFactory::DeActivated() { bIsSpawning = 0; }

// 824466e0
AActor* UActorFactory::CreateActor(const FVector* location, const FRotator* rotation, const USeqAct_ActorFactory* factoryData)
{
    const AActor* const defaults = static_cast<AActor*>(NewActorClass->GetDefaultObject());
    if (GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay && (defaults->bStatic || defaults->bNoDelete))
        return nullptr;
    return GWorld->SpawnActor(NewActorClass, NAME_None, *location, rotation ? *rotation : defaults->Rotation);
}

// 823520e0
void USeqAct_ActorFactory::OnSpawned(AActor* actor)
{
    TArray<UObject**> variables;
    GetObjectVars(variables, TEXT("Spawned"));
    for (INT i = 0; i < variables.Num(); i++)
        *variables(i) = actor;
    OutputLinks(0).bHasImpulse = 1;
}

// 82352748: the variable and the output with the number of the actor
void USeqAct_ActorFactoryEx::OnSpawned(AActor* actor)
{
    const FString description = Printf(TEXT("Spawned %d"), SpawnedCount);
    TArray<UObject**> variables;
    GetObjectVars(variables, *description);
    for (INT i = 0; i < variables.Num(); i++)
        *variables(i) = actor;
    ActivateOutput(this, 0);
    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (!appStricmp(*OutputLinks(i).LinkDesc, *description)) {
            ActivateOutput(this, i);
            break;
        }
}

// 823521d0: an output and a variable link for each actor
void USeqAct_ActorFactoryEx::UpdateDynamicLinks()
{
    const INT extra = OutputLinks.Num() - SpawnCount - 2;
    if (extra > 0)
        for (INT i = 0; i < extra; i++)
            OutputLinks.Remove(OutputLinks.Num() - 1);
    else if (extra < 0) {
        while (OutputLinks.Num() < SpawnCount + 2)
            OutputLinks.AddZeroed();
        for (INT i = 2; i < SpawnCount + 2; i++)
            OutputLinks(i).LinkDesc = Printf(TEXT("Spawned %d"), i - 1);
    }

    TArray<INT> used;
    for (INT i = 1; i <= SpawnCount; i++) {
        const FString description = Printf(TEXT("Spawned %d"), i);
        INT index = 0;
        while (index < VariableLinks.Num() && appStricmp(*VariableLinks(index).LinkDesc, *description) != 0)
            index++;
        if (index == VariableLinks.Num()) {
            FSeqVarLink& link = VariableLinks(VariableLinks.AddZeroed());
            link.LinkDesc = description;
            link.ExpectedType = USeqVar_Object::StaticClass();
            link.MinVars = 0;
            link.MaxVars = 255;
            link.bWriteable = 1;
        }
        used.AddItem(index);
    }
    // links to a member of the action stay
    for (INT i = 0; i < VariableLinks.Num(); i++)
        if (VariableLinks(i).PropertyName == NAME_None && used.FindItem(i) == -1)
            VariableLinks.Remove(i--);
}

// 82352980: goes on at the output of the sequence around that stands for this action
void USeqAct_FinishSequence::Activated()
{
    USequence* const sequence = ParentSequence;
    if (!sequence)
        return;
    for (INT i = 0; i < sequence->OutputLinks.Num(); i++) {
        const FSeqOpOutputLink& output = sequence->OutputLinks(i);
        if (output.LinkedOp != this || output.bDisabled)
            continue;
        for (INT j = 0; j < output.Links.Num(); j++) {
            const FSeqOpOutputInputLink& link = output.Links(j);
            if (!link.LinkedOp || link.InputLinkIdx < 0 || link.InputLinkIdx >= link.LinkedOp->InputLinks.Num())
                continue;
            FSeqOpInputLink& input = link.LinkedOp->InputLinks(link.InputLinkIdx);
            if (!input.bDisabled) {
                input.bHasImpulse = 1;
                sequence->ParentSequence->QueueSequenceOp(link.LinkedOp, 1);
            }
        }
        return;
    }
}

static void UpdateOuterConnectors(const UObject* object)
{
    if (USequence* const sequence = Cast<USequence>(object->Outer))
        sequence->UpdateConnectors();
}

// 82352a80
void USeqAct_FinishSequence::PostEditChange(UProperty* property)
{
    UpdateOuterConnectors(this);
    Super::PostEditChange(property);
}

// 82352a80
void USeqEvent_SequenceActivated::PostEditChange(UProperty* property)
{
    UpdateOuterConnectors(this);
    Super::PostEditChange(property);
}

// 82352ae0
void USeqAct_FinishSequence::OnCreated()
{
    ObjInstanceVersion = ObjClassVersion;
    UpdateOuterConnectors(this);
}

// 82352ae0
void USeqEvent_SequenceActivated::OnCreated()
{
    ObjInstanceVersion = ObjClassVersion;
    UpdateOuterConnectors(this);
}

// 82352b28
UBOOL USeqEvent_Used::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    if (!(std::sqrt(SizeSquared(originator->Location - instigator->Location)) <= InteractDistance))
        return 0;
    const UBOOL activated = Super::CheckActivate(originator, instigator, bTest, outputs);
    if (activated && originator && instigator) {
        TArray<FLOAT*> distances;
        GetFloatVars(distances, TEXT("Distance"));
        for (INT i = 0; i < distances.Num(); i++)
            *distances(i) = std::sqrt(SizeSquared(instigator->Location - originator->Location));
    }
    return activated;
}

// 82352c48: a random int is asked for its value, the text of it is only its range
void USeqAct_Log::Activated()
{
    FString text(TEXT("Kismet: "));
    for (INT i = 0; i < VariableLinks.Num(); i++)
        for (INT j = 0; j < VariableLinks(i).LinkedVariables.Num(); j++) {
            USequenceVariable* const variable = VariableLinks(i).LinkedVariables(j);
            if (!variable)
                continue;
            if (variable->IsA(USeqVar_RandomInt::StaticClass()))
                text = Printf(TEXT("%s %d"), *text, *variable->GetIntRef());
            else
                text = Printf(TEXT("%s %s"), *text, *variable->GetValueStr());
        }
    if (bIncludeObjComment)
        text += *ObjComment;
    if (bOutputToScreen && GEngine->bOnScreenKismetWarnings)
        for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
            if (controller->IsA(APlayerController::StaticClass()))
                static_cast<APlayerController*>(controller)->eventClientMessage(text);
}

// a controller is the same as its pawn
static UBOOL IsSameObject(UObject*& a, UObject* b)
{
    if (a == b)
        return 1;
    if (const AController* const controller = Cast<AController>(a)) {
        a = controller->Pawn;
        return b == a;
    }
    if (const AController* const controller = Cast<AController>(b))
        return controller->Pawn == a;
    return 0;
}

// 82353188: the first output when every object of one side is every object of the other
void USeqCond_CompareObject::Activated()
{
    TArray<UObject**> a, b;
    GetObjectVars(a, TEXT("A"));
    GetObjectVars(b, TEXT("B"));
    UBOOL same = 1;
    for (INT i = 0; i < a.Num() && same; i++) {
        UObject* object = *a(i);
        for (INT j = 0; j < b.Num() && same; j++)
            same = IsSameObject(object, *b(j));
    }
    ActivateOutput(this, same ? 0 : 1);
}

// 82353368: the output of the first class in the list that the object is of
void USeqCond_SwitchClass::Activated()
{
    TArray<UObject**> objects;
    GetObjectVars(objects, TEXT("Object"));
    for (INT i = 0; i < objects.Num(); i++) {
        if (!objects(i) || !*objects(i))
            continue;
        UBOOL found = 0;
        for (INT j = 0; j < ClassArray.Num() && !found; j++) {
            if (ClassArray(j).ClassName == NAME_Default) {
                ActivateOutput(this, j);
                break;
            }
            for (const UStruct* c = (*objects(i))->Class; c; c = static_cast<const UStruct*>(c->SuperField))
                if (c->GetFName() == ClassArray(j).ClassName) {
                    ActivateOutput(this, j);
                    if (!ClassArray(j).bFallThru) {
                        found = 1;
                        break;
                    }
                }
        }
    }
}

// 82353580: an output for each class, the last one is the default
void USeqCond_SwitchClass::UpdateDynamicLinks()
{
    if (ClassArray.Num() < OutputLinks.Num())
        for (INT i = OutputLinks.Num() - 1; i >= 0; i--) {
            INT index = ClassArray.Num() - 1;
            while (index >= 0 && appStricmp(*OutputLinks(i).LinkDesc, *ClassArray(index).ClassName.ToString()) != 0)
                index--;
            if (index < 0) {
                OutputLinks(i).Links.Empty();
                OutputLinks.Remove(i);
            }
        }
    while (OutputLinks.Num() < ClassArray.Num()) {
        const INT index = OutputLinks.Num() > 0 ? OutputLinks.Num() - 1 : 0;
        FSeqOpOutputLink link{};
        OutputLinks.InsertItem(link, index);
    }
    if (!OutputLinks.Num() || appStricmp(*OutputLinks(OutputLinks.Num() - 1).LinkDesc, TEXT("Default")) != 0) {
        OutputLinks.AddZeroed();
        ClassArray.AddZeroed();
    }
    const INT last = OutputLinks.Num() - 1;
    OutputLinks(last).LinkDesc = TEXT("Default");
    ClassArray(last).ClassName = FName(TEXT("Default"));
    ClassArray(last).bFallThru = 0;
    for (INT i = 0; i < OutputLinks.Num(); i++)
        OutputLinks(i).LinkDesc = ClassArray(i).ClassName.ToString();
}

// 82353b10
void USeqAct_Delay::Activated()
{
    RemainingTime = Duration;
    LastUpdateTime = GWorld->GetWorldInfo()->TimeSeconds;
}

// 82353b38: start, stop and pause. the first output is for a delay that ran to its end.
UBOOL USeqAct_Delay::UpdateOp(FLOAT deltaTime)
{
    if (InputLinks(0).bHasImpulse)
        bDelayActive = 1;
    else if (InputLinks(1).bHasImpulse) {
        bDelayActive = 0;
        return 1;
    } else if (InputLinks(2).bHasImpulse)
        bDelayActive = 0;
    if (!bDelayActive || GWorld->GetWorldInfo()->TimeSeconds == LastUpdateTime)
        return 0;
    RemainingTime -= deltaTime;
    if (RemainingTime > 0.f)
        return 0;
    ActivateOutput(this, 0);
    return 1;
}

static UBOOL AllTrue(const TArray<INT*>& values)
{
    for (INT i = 0; i < values.Num(); i++)
        if (!*values(i))
            return 0;
    return 1;
}

// 82353c18
void USeqCond_CompareBool::Activated()
{
    TArray<INT*> values;
    GetBoolVars(values, TEXT("Bool"));
    ActivateOutput(this, AllTrue(values) ? 0 : 1);
}

// 82353d10: alone, dedicated server, listen server
void USeqCond_GetServerType::Activated()
{
    const BYTE mode = GWorld->GetWorldInfo()->NetMode;
    if (mode <= NM_ListenServer)
        OutputLinks(mode).bHasImpulse = 1;
}

// 82353d78
void USeqCond_IsSameTeam::Activated()
{
    TArray<UObject**> players;
    GetObjectVars(players, TEXT("Players"));
    UBOOL same = 1;
    INT count = 0;
    BYTE firstTeam = 0;
    for (INT i = 0; i < players.Num() && same; i++) {
        AActor* const actor = Cast<AActor>(*players(i));
        if (!actor)
            continue;
        BYTE team = 0;
        actor->ProcessEvent(actor->FindFunctionChecked(ENGINE_GetTeamNum), &team);
        if (count++ == 0)
            firstTeam = team;
        else if (team != firstTeam)
            same = 0;
    }
    OutputLinks(same ? 0 : 1).bHasImpulse = 1;
}

// 82353ee0: the first output when any of the players is
void USeqCond_IsInCombat::Activated()
{
    TArray<UObject**> players;
    GetObjectVars(players, TEXT("Players"));
    for (INT i = 0; i < players.Num(); i++) {
        AController* controller = Cast<AController>(*players(i));
        if (!controller)
            if (const APawn* const pawn = Cast<APawn>(*players(i)))
                controller = pawn->Controller;
        if (!controller)
            continue;
        UBOOL inCombat = 0;
        controller->ProcessEvent(controller->FindFunctionChecked(ENGINE_IsInCombat), &inCombat);
        if (inCombat) {
            OutputLinks(0).bHasImpulse = 1;
            return;
        }
    }
    OutputLinks(1).bHasImpulse = 1;
}

// 82354030: the pawns of controllers that have one, other objects as they are
static void GetSoundTargets(USequenceOp* op, TArray<UObject*>& targets, UBOOL& bAny)
{
    TArray<UObject**> objects;
    op->GetObjectVars(objects, TEXT("Target"));
    bAny = objects.Num() != 0;
    for (INT i = 0; i < objects.Num(); i++) {
        const AController* const controller = Cast<AController>(*objects(i));
        targets.AddItem(controller && controller->Pawn ? controller->Pawn : *objects(i));
    }
}

// calls the function for every player and every target, with no target once when the action has none
template <class T>
static void ForEachPlayer(USequenceOp* op, const T& function)
{
    TArray<UObject*> targets;
    UBOOL hasTargets;
    GetSoundTargets(op, targets, hasTargets);
    const auto forTarget = [&function](AActor* target) {
        for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
            if (APlayerController* const player = controller->GetAPlayerController())
                function(player, target);
    };
    if (!hasTargets)
        forTarget(nullptr);
    for (INT i = 0; i < targets.Num(); i++)
        if (AActor* const target = Cast<AActor>(targets(i)))
            forTarget(target);
}

// 82359430
static void StopSoundFor(APlayerController* player, USoundCue* sound, AActor* source, FLOAT fadeOutTime)
{
    struct {
        USoundCue* ASound;
        AActor* SourceActor;
        FLOAT FadeOutTime;
    } parms = {sound, source, fadeOutTime};
    player->ProcessEvent(player->FindFunctionChecked(ENGINE_Kismet_ClientStopSound), &parms);
}

// 82200be0: the first wave found from the node down
USoundNodeWave* FindWave(USoundNode* first)
{
    TArray<USoundNode*> nodes;
    nodes.AddItem(first);
    while (nodes.Num() > 0) {
        USoundNode* const node = nodes(nodes.Num() - 1);
        nodes.Remove(nodes.Num() - 1);
        if (!node)
            continue;
        if (USoundNodeWave* const wave = Cast<USoundNodeWave>(node))
            return wave;
        for (INT i = 0; i < node->ChildNodes.Num(); i++)
            nodes.AddItem(node->ChildNodes(i));
    }
    return nullptr;
}

// port: whether a line has been heard to its end. its length is counted from the start of the frame that began it, its voice begins after
// that frame: what follows cut it off by a frame, and by a whole hitch when one fell into that frame. (a negative delay is meant to
// overlap.) EDAY_SPEECH_CUTS=1: as on the disc
UBOOL IsSpeechOver(const USoundCue* cue, FLOAT durationLeft, FLOAT extraDelay)
{
    static const bool asDisc = std::getenv("EDAY_SPEECH_CUTS") != nullptr;
    constexpr FLOAT longestWait = 5.f, small = 0.03f;
    return asDisc || durationLeft < -longestWait || GetSpeechSecondsLeft(cue) <= std::max(-extraDelay, 0.f) + small;
}

// 82354178: the first input plays the sound, the second stops it
void USeqAct_PlaySound::Activated()
{
    bStopped = 0;
    if (PlaySound) {
        if (InputLinks(0).bHasImpulse) {
            ForEachPlayer(this, [this](APlayerController* player, AActor* source) {
                struct {
                    USoundCue* ASound;
                    AActor* SourceActor;
                    FLOAT VolumeMultiplier, PitchMultiplier, FadeInTime;
                    BITFIELD bSuppressSubtitles : 1;
                    BITFIELD : 0;
                    BITFIELD bSuppressSpatialization : 1;
                } parms = {PlaySound, source ? source : player, VolumeMultiplier, PitchMultiplier, FadeInTime, bSuppressSubtitles, !source};
                player->ProcessEvent(player->FindFunctionChecked(ENGINE_Kismet_ClientPlaySound), &parms);
            });
            const USoundNodeWave* const wave = FindWave(PlaySound->FirstNode);
            SoundDuration = wave ? wave->Duration + ExtraDelay : 0.f;
            InputLinks(0).bHasImpulse = 0;
        } else if (InputLinks(1).bHasImpulse)
            ForEachPlayer(this, [this](APlayerController* player, AActor* source) { StopSoundFor(player, PlaySound, source ? source : player, FadeOutTime); });
    }
    ActivateOutput(this, 0);
}

// 82354588: over when the sound is
UBOOL USeqAct_PlaySound::UpdateOp(FLOAT deltaTime)
{
    if (InputLinks(0).bHasImpulse)
        Activated();
    else if (InputLinks(1).bHasImpulse) {
        ForEachPlayer(this, [this](APlayerController* player, AActor* source) { StopSoundFor(player, PlaySound, source ? source : player, FadeOutTime); });
        SoundDuration = 0.f;
        InputLinks(1).bHasImpulse = 0;
        bStopped = 1;
    } else
        SoundDuration -= deltaTime;
    return SoundDuration <= 0.f && IsSpeechOver(PlaySound, SoundDuration, ExtraDelay);
}

// 82354778: the second output is for a sound that ended, the third for one that was stopped
void USeqAct_PlaySound::DeActivated()
{
    const INT index = bStopped ? 2 : 1;
    if (index < OutputLinks.Num())
        ActivateOutput(this, index);
}

// 823547c8: puts the node in front of the first node of the sound where it plays on the targets
void USeqAct_ApplySoundNode::Activated()
{
    if (!PlaySound || !ApplyNode)
        return;
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++) {
        const AActor* const actor = Cast<AActor>(*targets(i));
        for (INT j = 0; actor && j < actor->Components.Num(); j++) {
            UAudioComponent* const component = Cast<UAudioComponent>(actor->Components(j));
            // a second activation while the sound plays would make the node its own child
            if (component && component->SoundCue == PlaySound && component->CueFirstNode != ApplyNode) {
                ApplyNode->ChildNodes.AddItem(component->CueFirstNode);
                component->CueFirstNode = ApplyNode;
            }
        }
    }
}

// 823548c8
void USeqAct_SetBool::Activated()
{
    TArray<INT*> values, targets;
    GetBoolVars(values, TEXT("Value"));
    const UBOOL value = values.Num() > 0 ? AllTrue(values) : DefaultValue;
    GetBoolVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++)
        *targets(i) = value;
}

// 82354a30
void USeqAct_SetObject::Activated()
{
    if (!Value)
        Value = DefaultValue;
    for (INT i = 0; i < Targets.Num(); i++)
        Targets(i) = Value;
}

// 82354a80: every actor gets a copy of the events
void USeqAct_AttachToEvent::Activated()
{
    TArray<UObject**> attachees;
    GetObjectVars(attachees, TEXT("Attachee"));
    TArray<AActor*> actors;
    for (INT i = 0; i < attachees.Num(); i++)
        if (AActor* actor = Cast<AActor>(*attachees(i))) {
            if (actor->IsA(AController::StaticClass()) && static_cast<AController*>(actor)->Pawn)
                actor = static_cast<AController*>(actor)->Pawn;
            actors.AddUniqueItem(actor);
        }
    TArray<USequenceEvent*> events;
    for (INT i = 0; i < EventLinks(0).LinkedEvents.Num(); i++)
        if (EventLinks(0).LinkedEvents(i))
            events.AddUniqueItem(EventLinks(0).LinkedEvents(i));

    for (INT i = 0; i < actors.Num(); i++)
        for (INT j = 0; j < events.Num(); j++) {
            USequenceEvent* const copy =
                static_cast<USequenceEvent*>(StaticConstructObject(events(j)->Class, ParentSequence, NAME_None, 0, events(j)));
            if (ParentSequence->AddSequenceObject(copy, 0)) {
                copy->Originator = actors(i);
                actors(i)->GeneratedEvents.AddItem(copy);
            }
        }
}

// 82354e10: any input starts it again
UBOOL USeqAct_AIMoveToActor::UpdateOp(FLOAT deltaTime)
{
    for (INT i = 0; i < InputLinks.Num(); i++)
        if (InputLinks(i).bHasImpulse) {
            USeqAct_Latent::Activated();
            OutputLinks(2).bHasImpulse = 1;
            break;
        }
    return Super::UpdateOp(deltaTime);
}
