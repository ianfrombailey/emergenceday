// kismet actions that load levels, change the map and look at the world, and events about actors.
#include <cmath>
#include <cstdlib>
#include "UnNavigation.h"
#include "UnOutputDevices.h"

static void ActivateOutput(USequenceOp* op, INT index)
{
    if (!op->OutputLinks(index).bDisabled)
        op->OutputLinks(index).bHasImpulse = 1;
}

static AWorldInfo* GetWorldInfoOrNull() { return GWorld ? GWorld->GetWorldInfo() : nullptr; }

static AController* FirstController()
{
    const AWorldInfo* const info = GetWorldInfoOrNull();
    return info ? info->ControllerList : nullptr;
}

static UObject* PawnOrController(AActor* actor)
{
    if (actor->IsA(AController::StaticClass()) && static_cast<AController*>(actor)->Pawn)
        return static_cast<AController*>(actor)->Pawn;
    return actor;
}

static void SetObjects(USequenceOp* op, const TCHAR* description, UObject* object)
{
    TArray<UObject**> variables;
    op->GetObjectVars(variables, description);
    for (INT i = 0; i < variables.Num(); i++)
        *variables(i) = object;
}

// the middle of the actors, 0 when there is none
static FVector AverageLocation(const TArray<UObject**>& objects)
{
    FVector sum = {0.f, 0.f, 0.f};
    INT count = 0;
    for (INT i = 0; i < objects.Num(); i++)
        if (AActor* const actor = Cast<AActor>(*objects(i))) {
            sum = sum + static_cast<AActor*>(PawnOrController(actor))->Location;
            count++;
        }
    return count > 0 ? sum * (1.f / static_cast<FLOAT>(count)) : sum;
}

// 823552b8
void USeqAct_GetDistance::Activated()
{
    TArray<UObject**> a, b;
    GetObjectVars(a, TEXT("A"));
    GetObjectVars(b, TEXT("B"));
    if (a.Num() > 0 && b.Num() > 0)
        Distance = std::sqrt(SizeSquared(AverageLocation(a) - AverageLocation(b)));
}

// 823555a8: the speeds of all targets together
void USeqAct_GetVelocity::Activated()
{
    Velocity = 0.f;
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++)
        if (AActor* const actor = Cast<AActor>(*targets(i)))
            Velocity += std::sqrt(SizeSquared(static_cast<AActor*>(PawnOrController(actor))->Velocity));
}

// 823556c0: the targets, with the controller of each pawn and the pawn of each controller
static INT GetTargetsAndPartners(USequenceOp* op, const TCHAR* description, TArray<UObject*>& objects)
{
    if (op) {
        TArray<UObject**> targets;
        op->GetObjectVars(targets, description);
        for (INT i = 0; i < targets.Num(); i++) {
            UObject* const object = *targets(i);
            if (!object || object->IsPendingKill())
                continue;
            objects.AddUniqueItem(object);
            AActor* partner = nullptr;
            if (object->IsA(APawn::StaticClass()))
                partner = static_cast<APawn*>(object)->Controller;
            else if (object->IsA(AController::StaticClass()))
                partner = static_cast<AController*>(object)->Pawn;
            if (partner && !partner->IsPendingKill())
                objects.AddUniqueItem(partner);
        }
    }
    return objects.Num();
}

template <class T>
static void SetAll(const TArray<T*>& variables, const T& value)
{
    for (INT i = 0; i < variables.Num(); i++)
        *variables(i) = value;
}

// 82355860: numbers are added, strings joined, and the last object counts. a number of the other type is not converted,
// its bits are taken as they are.
void USeqAct_GetProperty::Activated()
{
    if (PropertyName == NAME_None)
        return;
    TArray<UObject*> targets;
    if (GetTargetsAndPartners(this, TEXT("Target"), targets) <= 0)
        return;
    TArray<UObject**> objects;
    TArray<INT*> ints, bools;
    TArray<FLOAT*> floats;
    TArray<FString*> strings;
    GetObjectVars(objects, TEXT("Object"));
    GetIntVars(ints, TEXT("Int"));
    GetFloatVars(floats, TEXT("Float"));
    GetStringVars(strings, TEXT("String"));
    GetBoolVars(bools, TEXT("Bool"));

    UObject* object = nullptr;
    INT intValue = 0;
    FLOAT floatValue = 0.f;
    FString text(TEXT(""));
    UBOOL boolValue = 1;
    for (INT i = 0; i < targets.Num(); i++) {
        const BYTE* const target = reinterpret_cast<const BYTE*>(targets(i));
        UProperty* const property = targets(i)->Class->FindField<UProperty, CLASS_IsAUProperty>(PropertyName);
        if (!property)
            continue;
        const BYTE* const value = target + property->Offset;
        const UBOOL isNumber = property->IsA(UIntProperty::StaticClass()) || property->IsA(UFloatProperty::StaticClass());
        if (objects.Num() > 0 && property->IsA(UObjectProperty::StaticClass()))
            object = *reinterpret_cast<UObject* const*>(value);
        if (ints.Num() > 0 && isNumber)
            intValue += *reinterpret_cast<const INT*>(value);
        if (floats.Num() > 0) {
            if (isNumber)
                floatValue += *reinterpret_cast<const FLOAT*>(value);
            else if (const UStructProperty* const structure = Cast<UStructProperty>(property))
                if (structure->Struct->GetFName() == NAME_Vector)
                    floatValue += std::sqrt(SizeSquared(*reinterpret_cast<const FVector*>(value)));
        }
        if (strings.Num() > 0) {
            if (property->IsA(UStrProperty::StaticClass()))
                text += **reinterpret_cast<const FString*>(value);
            else {
                FString exported;
                property->ExportElement(0, exported, target, target, targets(i), 1);
                text += *exported;
            }
        }
        if (bools.Num() > 0 && property->IsA(UBoolProperty::StaticClass()))
            boolValue = boolValue && *reinterpret_cast<const INT*>(value) != 0;
    }
    SetAll(objects, object);
    SetAll(ints, intValue);
    SetAll(floats, floatValue);
    SetAll(strings, text);
    SetAll(bools, boolValue);
}

// levels that are played from the editor have a prefix
static FName GetPlayedLevelName(FName name)
{
    return GIsPlayInEditor ? FName(*Printf(TEXT("UEDPIE_%s"), *name.ToString())) : name;
}

// 82356058
static ULevelStreamingKismet* FindStreamingLevel(ULevelStreamingKismet*& level, FName name)
{
    if (!level && !(name == NAME_None)) {
        name = GetPlayedLevelName(name);
        const AWorldInfo* const info = GWorld->GetWorldInfo();
        for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
            ULevelStreamingKismet* const streaming = Cast<ULevelStreamingKismet>(info->StreamingLevels(i));
            if (streaming && streaming->PackageName == name) {
                level = streaming;
                break;
            }
        }
    }
    return level;
}

// 821bc208
void APlayerController::eventLevelStreamingStatusChanged(ULevelStreaming* level, UBOOL bShouldBeLoaded, UBOOL bShouldBeVisible, UBOOL bShouldBlockOnLoad)
{
    struct {
        ULevelStreaming* LevelObject;
        BITFIELD bNewShouldBeLoaded : 1;
        BITFIELD : 0;
        BITFIELD bNewShouldBeVisible : 1;
        BITFIELD : 0;
        BITFIELD bNewShouldBlockOnLoad : 1;
    } parms = {level, bShouldBeLoaded != 0, bShouldBeVisible != 0, bShouldBlockOnLoad != 0};
    ProcessEvent(FindFunctionChecked(ENGINE_LevelStreamingStatusChanged), &parms);
}

// 821b5d48
void APlayerController::eventClientPrepareMapChange(FName levelName, UBOOL bFirst, UBOOL bLast)
{
    struct {
        FName LevelName;
        BITFIELD bFirst : 1;
        BITFIELD : 0;
        BITFIELD bLast : 1;
    } parms = {levelName, bFirst != 0, bLast != 0};
    ProcessEvent(FindFunctionChecked(ENGINE_ClientPrepareMapChange), &parms);
}

static void NotifyPlayers(ULevelStreamingKismet* level)
{
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (APlayerController* const player = Cast<APlayerController>(controller))
            player->eventLevelStreamingStatusChanged(level, level->bShouldBeLoaded, level->bShouldBeVisible, level->bShouldBlockOnLoad);
}

// 823561b0: the first input loads the level, the second unloads it
void USeqAct_LevelStreamingBase::ActivateLevel(ULevelStreamingKismet* level)
{
    if (!level)
        return;
    if (InputLinks(0).bHasImpulse) {
        level->bShouldBeLoaded = 1;
        level->bShouldBeVisible = level->bShouldBeVisible || bMakeVisibleAfterLoad;
        level->bShouldBlockOnLoad = bShouldBlockOnLoad;
    } else if (InputLinks(1).bHasImpulse) {
        level->bShouldBeLoaded = 0;
        level->bShouldBeVisible = 0;
    }
    NotifyPlayers(level);
}

// 823562a8: 1 when the level is as it should be
UBOOL USeqAct_LevelStreamingBase::UpdateLevel(ULevelStreamingKismet* level)
{
    if (!level)
        return 1;
    const UBOOL stays = level->LoadedLevel && !level->bHasUnloadRequestPending;
    if (!stays && !level->bShouldBeLoaded)
        return 1;
    return level->LoadedLevel && level->bShouldBeLoaded && (!bMakeVisibleAfterLoad || level->bIsVisible);
}

// 82356328
void USeqAct_LevelStreaming::Activated() { ActivateLevel(FindStreamingLevel(Level, LevelName)); }

// 82356368
UBOOL USeqAct_LevelStreaming::UpdateOp(FLOAT deltaTime) { return UpdateLevel(Level); }

// 82356370
void USeqAct_MultiLevelStreaming::Activated()
{
    for (INT i = 0; i < Levels.Num(); i++)
        ActivateLevel(FindStreamingLevel(Levels(i).Level, Levels(i).LevelName));
}

// 823563d0
UBOOL USeqAct_MultiLevelStreaming::UpdateOp(FLOAT deltaTime)
{
    for (INT i = 0; i < Levels.Num(); i++)
        if (!UpdateLevel(Levels(i).Level))
            return 0;
    return 1;
}

// 82356448: the first input shows the level, the second hides it
void USeqAct_LevelVisibility::Activated()
{
    ULevelStreamingKismet* const level = FindStreamingLevel(Level, LevelName);
    if (!level)
        return;
    if (InputLinks(0).bHasImpulse) {
        level->bShouldBeLoaded = 1;
        level->bShouldBeVisible = 1;
    } else if (InputLinks(1).bHasImpulse)
        level->bShouldBeVisible = 0;
    NotifyPlayers(level);
}

// 82356528
UBOOL USeqAct_LevelVisibility::UpdateOp(FLOAT deltaTime) { return !Level || Level->bShouldBeVisible == Level->bIsVisible; }

// 82356560
UBOOL USeqAct_WaitForLevelsVisible::UpdateOp(FLOAT deltaTime)
{
    if (InputLinks(0).bHasImpulse && LevelNames.Num())
        GLog->Logf(TEXT("kismet waits for levels: %s, the first is %s"), *GetName(), *LevelNames(0).ToString());
    for (INT i = 0; i < LevelNames.Num(); i++) {
        const FName name = GetPlayedLevelName(LevelNames(i));
        if (name == NAME_None)
            continue;
        const QWORD notLoaded = GIsAsyncLoading ? 0 : RF_AsyncLoading;
        UPackage* const package = Cast<UPackage>(StaticFindObjectFast(UPackage::StaticClass(), nullptr, name, 0, 0, notLoaded));
        const UWorld* const world =
            package ? Cast<UWorld>(StaticFindObjectFast(UWorld::StaticClass(), package, NAME_TheWorld, 0, 0, notLoaded)) : nullptr;
        if (!world) {
            if (bShouldBlockOnLoad)
                GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = 1;
            return 0;
        }
        if (GWorld->Levels.FindItem(world->PersistentLevel) == -1 || world->PersistentLevel->Field164)
            return 0;
    }
    return 1;
}

// the replicated priority of the loading, sent with the next update
static void SetHighPriorityLoading(AWorldInfo* info, UBOOL bHighPriority)
{
    info->NetUpdateTime = info->TimeSeconds - 1.f;
    info->bNetDirty = 1;
    info->bHighPriorityLoading = bHighPriority;
}

// 82356938: a client loads what the server tells it. the local player's controller hands the names to the engine itself.
void USeqAct_PrepareMapChange::Activated()
{
    AWorldInfo* const info = GetWorldInfoOrNull();
    if (info->NetMode == NM_Client)
        return;
    UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    if ((engine && engine->LevelsToLoadForPendingMapChange.Num() > 0) || MainLevelName == NAME_None)
        return;
    TArray<FName> names;
    names.AddItem(MainLevelName);
    for (INT i = 0; i < InitiallyLoadedSecondaryLevelNames.Num(); i++)
        names.AddItem(InitiallyLoadedSecondaryLevelNames(i));

    UBOOL bLocal = 0;
    for (AController* controller = FirstController(); controller; controller = controller->NextController)
        if (APlayerController* const player = controller->GetAPlayerController()) {
            bLocal = bLocal || player->IsLocalPlayerController();
            for (INT i = 0; i < names.Num(); i++)
                player->eventClientPrepareMapChange(names(i), i == 0, i == names.Num() - 1);
        }
    if (!bLocal && engine)
        engine->PrepareMapChange(names);
    if (bIsHighPriority)
        SetHighPriorityLoading(info, 1);
}

// 82356b18
UBOOL USeqAct_PrepareMapChange::UpdateOp(FLOAT deltaTime)
{
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    return engine && engine->LevelsToLoadForPendingMapChange.Num() > 0
        && engine->LevelsToLoadForPendingMapChange.Num() == engine->LoadedLevelsForPendingMapChange.Num();
}

// 82356ba0
void USeqAct_PrepareMapChange::DeActivated()
{
    Super::DeActivated();
    if (bIsHighPriority)
        SetHighPriorityLoading(GetWorldInfoOrNull(), 0);
}

// 82356c20
void USeqAct_CommitMapChange::Activated()
{
    if (GetWorldInfoOrNull()->NetMode == NM_Client)
        return;
    UBOOL bLocal = 0;
    for (AController* controller = FirstController(); controller; controller = controller->NextController)
        if (APlayerController* const player = controller->GetAPlayerController()) {
            bLocal = bLocal || player->IsLocalPlayerController();
            struct {
                BITFIELD bShouldSkipLevelStartupEvent : 1;
                BITFIELD : 0;
                BITFIELD bShouldSkipLevelBeginningEvent : 1;
            } parms = {0, 0};
            player->ProcessEvent(player->FindFunctionChecked(ENGINE_ClientCommitMapChange), &parms);
        }
    if (!bLocal)
        GetWorldInfoOrNull()->CommitMapChange(0, 0);
}

// 82356d70
UBOOL USeqEvent_SeeDeath::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    const UBOOL activated = Super::CheckActivate(originator, instigator, bTest, outputs);
    APawn* const victim = activated && bEnabled && !bTest ? Cast<APawn>(instigator) : nullptr;
    if (victim) {
        SetObjects(this, TEXT("Victim"), victim);
        SetObjects(this, TEXT("Killer"), victim->LastHitBy ? victim->LastHitBy->Pawn : nullptr);
        SetObjects(this, TEXT("Witness"), originator);
    }
    return activated;
}

// 82356fc0
UBOOL USeqEvent_ProjectileLanded::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    const UBOOL activated = Super::CheckActivate(originator, instigator, bTest, outputs);
    if (!activated || !bEnabled || bTest)
        return activated;
    AProjectile* const projectile = Cast<AProjectile>(instigator);
    if (!projectile || (MaxDistance > 0.f && SizeSquared(projectile->Location - Originator->Location) > MaxDistance * MaxDistance))
        return 0;
    SetObjects(this, TEXT("Projectile"), projectile);
    SetObjects(this, TEXT("Shooter"), projectile->Instigator);
    SetObjects(this, TEXT("Witness"), originator);
    return activated;
}

// 8243f5b0: first the actors that never go away, those that are always relevant at the end, then the rest
void ULevel::SortActorList()
{
    TArray<AActor*> sorted;
    sorted.AddItem(Actors(0));
    sorted.AddItem(Actors(1));
    const auto add = [this, &sorted](auto wanted) {
        for (INT i = 2; i < Actors.Num(); i++)
            if (Actors(i) && !Actors(i)->bDeleteMe && wanted(Actors(i)))
                sorted.AddItem(Actors(i));
    };
    add([](const AActor* actor) { return actor->bStatic && !actor->bAlwaysRelevant; });
    iFirstNetRelevantActor = sorted.Num();
    add([](const AActor* actor) { return actor->bStatic && actor->bAlwaysRelevant; });
    iFirstDynamicActor = sorted.Num();
    add([](const AActor* actor) { return !actor->bStatic; });
    Actors.Empty(sorted.Num());
    for (INT i = 0; i < sorted.Num(); i++)
        Actors.AddItem(sorted(i));
    if (!GIsGame) {
        iFirstNetRelevantActor = 0;
        iFirstDynamicActor = 0;
    }
}

// 82357730: destroys actors that otherwise can not be
void USeqAct_Nuke::Activated()
{
    for (INT i = 0; i < GWorld->Levels.Num(); i++)
        GWorld->Levels(i)->iFirstDynamicActor = 0;
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++)
        if (AActor* const actor = Cast<AActor>(*targets(i))) {
            actor->bStatic = 0;
            actor->bNoDelete = 0;
            GWorld->DestroyActor(actor, 0, 1);
        }
    for (INT i = 0; i < GWorld->Levels.Num(); i++)
        GWorld->Levels(i)->SortActorList();
}

static AActor* GetTraceActor(USequenceOp* op, const TCHAR* description)
{
    TArray<UObject**> objects;
    op->GetObjectVars(objects, description);
    for (INT i = 0; i < objects.Num(); i++) {
        AActor* const actor = Cast<AActor>(*objects(i));
        if (actor && !actor->IsPendingKill())
            return static_cast<AActor*>(PawnOrController(actor));
    }
    return nullptr;
}

// 82357890: the first output when nothing is in the way, the second when something is
void USeqAct_Trace::Activated()
{
    AActor* const startActor = GetTraceActor(this, TEXT("Start"));
    AActor* const endActor = GetTraceActor(this, TEXT("End"));
    if (startActor && endActor && (bTraceActors || bTraceWorld)) {
        const DWORD flags = (bTraceActors ? TRACE_AllColliding | TRACE_OnlyProjActor : 0) | (bTraceWorld ? TRACE_World : 0);
        const FVector start = startActor->Location + TransformNormal(MakeRotationMatrix(startActor->Rotation), StartOffset);
        const FVector end = endActor->Location + TransformNormal(MakeRotationMatrix(endActor->Rotation), EndOffset);
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, startActor, end, start, flags, TraceExtent);
        HitObject = hit.Actor;
        if (hit.Actor) {
            Distance = std::sqrt(SizeSquared(hit.Location - start));
            OutputLinks(1).bHasImpulse = 1;
            return;
        }
        Distance = std::sqrt(SizeSquared(start - end));
    }
    OutputLinks(0).bHasImpulse = 1;
}

namespace {

// port: a remote event that nobody has while a level that was asked for is still being read. the console reads it in time
struct FUnheardEvent {
    FName Name;
    UBOOL bByPlayer;
    TArray<FName> Levels;
};
TArray<FUnheardEvent> UnheardEvents;

UBOOL IsLevelOnItsWay(ULevelStreaming* streaming)
{
    const FVector origin = {};
    return streaming && !streaming->bIsVisible && !streaming->bIsRequestingUnloadAndRemoval && streaming->ShouldBeLoaded(origin)
        && streaming->ShouldBeVisible(origin);
}

void KeepUnheardEvent(FName name, AActor* instigator)
{
    static const bool bDrops = std::getenv("EDAY_DROP_UNHEARD") != nullptr;
    const AWorldInfo* const info = GetWorldInfoOrNull();
    if (bDrops || !info || UnheardEvents.Num() >= 64)
        return;
    FUnheardEvent event = {name, instigator && instigator->IsControlledByPlayer(), {}};
    for (INT i = 0; i < info->StreamingLevels.Num(); i++)
        if (IsLevelOnItsWay(info->StreamingLevels(i)))
            event.Levels.AddItem(info->StreamingLevels(i)->PackageName);
    if (!event.Levels.Num())
        return;
    GLog->Logf(TEXT("kismet event kept: %s, %d levels on their way, the first is %s"), *name.ToString(), event.Levels.Num(), *event.Levels(0).ToString());
    UnheardEvents.AddItem(event);
}

} // namespace

// a kept event goes to each level it waited for as that comes in, and is dropped when none is asked for any more (a checkpoint's load)
void SendUnheardEvents()
{
    AWorldInfo* const info = UnheardEvents.Num() ? GetWorldInfoOrNull() : nullptr;
    if (!info || GWorld->bDelaySequenceStart)
        return;
    for (INT i = 0; i < UnheardEvents.Num(); i++) {
        FUnheardEvent& kept = UnheardEvents(i);
        for (INT l = kept.Levels.Num() - 1; l >= 0; l--) {
            ULevelStreaming* streaming = nullptr;
            for (INT s = 0; s < info->StreamingLevels.Num() && !streaming; s++)
                if (info->StreamingLevels(s) && info->StreamingLevels(s)->PackageName == kept.Levels(l))
                    streaming = info->StreamingLevels(s);
            if (IsLevelOnItsWay(streaming))
                continue;
            kept.Levels.Remove(l);
            const ULevel* const level = streaming && streaming->bIsVisible ? streaming->LoadedLevel : nullptr;
            if (!level)
                continue;
            APlayerController* player = nullptr;
            for (AController* c = info->ControllerList; c && !player; c = c->NextController)
                player = Cast<APlayerController>(c);
            AActor* const instigator = kept.bByPlayer && player && player->Pawn ? static_cast<AActor*>(player->Pawn) : info;
            TArray<USequenceObject*> events;
            for (INT s = 0; s < level->GameSequences.Num(); s++)
                if (level->GameSequences(s))
                    level->GameSequences(s)->FindSeqObjectsByClass(USeqEvent_RemoteEvent::StaticClass(), events, 1);
            INT heard = 0;
            for (INT e = 0; e < events.Num(); e++) {
                USeqEvent_RemoteEvent* const event = static_cast<USeqEvent_RemoteEvent*>(events(e));
                if (event && event->EventName == kept.Name && event->bEnabled)
                    heard += event->CheckActivate(info, instigator) != 0;
            }
            GLog->Logf(TEXT("kismet event sent late: %s to %s, started %d"), *kept.Name.ToString(), *streaming->PackageName.ToString(), heard);
        }
        if (!kept.Levels.Num())
            UnheardEvents.Remove(i--);
    }
}

// 82357d78: the events with the name in all sequences of the level
void USeqAct_ActivateRemoteEvent::Activated()
{
    AWorldInfo* const info = GetWorldInfoOrNull();
    if (!Instigator)
        Instigator = info;
    const USequence* root = Cast<USequence>(static_cast<USequenceObject*>(this));
    for (const USequence* sequence = ParentSequence; sequence; sequence = sequence->ParentSequence)
        root = sequence;
    TArray<USequenceObject*> events;
    root->FindSeqObjectsByClass(USeqEvent_RemoteEvent::StaticClass(), events, 1);
    INT heard = 0, off = 0;
    for (INT i = 0; i < events.Num(); i++) {
        USeqEvent_RemoteEvent* const event = static_cast<USeqEvent_RemoteEvent*>(events(i));
        if (event && event->EventName == EventName && event->bEnabled)
            heard += event->CheckActivate(info, Instigator) != 0;
        else if (event && event->EventName == EventName)
            off++;
    }
    GLog->Logf(TEXT("kismet event: %s, started %d, switched off %d"), *EventName.ToString(), heard, off);
    if (!heard && !off)
        KeepUnheardEvent(EventName, Instigator);
}

// 82357f80
void USeqAct_SetMatInstScalarParam::Activated()
{
    if (MatInst)
        MatInst->SetScalarParameterValue(ParamName, ScalarValue);
}

// 82357fa0
void USeqAct_SetMatInstTexParam::Activated()
{
    if (NewTexture && MatInst)
        MatInst->SetTextureParameterValue(ParamName, NewTexture);
}

// 82357fc8
void USeqAct_SetMatInstVectorParam::Activated()
{
    if (MatInst)
        MatInst->SetVectorParameterValue(ParamName, VectorValue);
}

// 82357ff0
void USeqAct_CameraLookAt::Activated()
{
    RemainingTime = TotalTime;
    if (TotalTime > 0.f)
        bUsedTimer = 1;
    Super::Activated();
}

// 82358018
UBOOL USeqAct_CameraLookAt::UpdateOp(FLOAT deltaTime)
{
    if (!bUsedTimer)
        return 1;
    RemainingTime -= deltaTime;
    return RemainingTime <= 0.f;
}

// 82358058: the second output is for a look that had a time
void USeqAct_CameraLookAt::DeActivated()
{
    if (bUsedTimer) {
        TArray<UObject**> targets;
        GetObjectVars(targets, TEXT("Target"));
        for (INT i = 0; i < targets.Num(); i++) {
            UObject* target = *targets(i);
            if (target && target->IsA(APawn::StaticClass()))
                target = static_cast<APawn*>(target)->Controller;
            if (target && target->IsA(APlayerController::StaticClass())) {
                USeqAct_CameraLookAt* action = this;
                target->ProcessEvent(target->FindFunctionChecked(ENGINE_CameraLookAtFinished), &action);
            }
        }
    }
    ActivateOutput(this, bUsedTimer ? 1 : 0);
}

// 823581d0: waits some frames after the collection is over
UBOOL USeqAct_ForceGarbageCollection::UpdateOp(FLOAT deltaTime)
{
    if (!bWasGCTriggered) {
        for (AController* controller = FirstController(); controller; controller = controller->NextController)
            if (APlayerController* const player = controller->GetAPlayerController())
                player->ProcessEvent(player->FindFunctionChecked(ENGINE_ClientForceGarbageCollection), nullptr);
        bWasGCTriggered = 1;
    } else if (!FrameDelay) {
        if (!GObjIncrementalPurgeIsInProgress && !GObjPurgeIsRequired)
            FrameDelay = NumFramesToDelay;
    } else if (--FrameDelay == 0) {
        ActivateOutput(this, 0);
        bWasGCTriggered = 0;
        return 1;
    }
    return 0;
}

// 82358380
void USeqAct_ForceMaterialMipsResident::Activated()
{
    ModifiedTextures.Empty();
    for (INT i = 0; i < ForceMaterials.Num(); i++) {
        if (!ForceMaterials(i))
            continue;
        TArray<UTexture*> textures;
        ForceMaterials(i)->GetTextures(textures);
        for (INT j = 0; j < textures.Num(); j++)
            if (UTexture2D* const texture = Cast<UTexture2D>(textures(j))) {
                texture->bForceMiplevelsToBeResident = 1;
                ModifiedTextures.AddUniqueItem(texture);
            }
    }
    RemainingTime = ForceDuration;
}

// 82358500
UBOOL USeqAct_ForceMaterialMipsResident::UpdateOp(FLOAT deltaTime)
{
    RemainingTime -= deltaTime;
    if (RemainingTime > 0.f)
        return 0;
    for (INT i = 0; i < ModifiedTextures.Num(); i++)
        ModifiedTextures(i)->bForceMiplevelsToBeResident = 0;
    ModifiedTextures.Empty();
    return 1;
}
