// levels that come and go while the game runs: loading them, taking them into the world and out again,
// and the change from one set of levels to the next.
#include "PortCensus.h"
#include "PortStages.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "CoreEnums.h"
#include "EngineNames.h"
#include "EngineXdk.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnParticleRender.h"
#include "UnWorld.h"
#include "UnUI.h"

void FlushRenderingCommands();                 // 824453f8
void NotifyStreamingOfLevelChange();           // slot 0xc of 82be81e4
void SendUnheardEvents();                      // port: UnSequenceLevels.cpp

UBOOL GViewportNeedsRedraw = 0;                // 82bfa0d4
static TArray<ULevelStreaming*> LevelsToUnload; // 82c0c8dc
static TArray<FName> UnloadedPackages;          // 82c0c8e8

namespace {

constexpr INT ComponentsPerStep = 50;
constexpr INT BodiesPerStep = 50;
constexpr DOUBLE MillisecondsPerFrame = 5.0;
constexpr DWORD CALLBACK_LevelAdded = 0x2b;
constexpr DWORD CALLBACK_LevelRemoved = 0x2c;
constexpr INT StreamingVolumeDelay = 3;

DOUBLE Now() { return static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle; }

// 82374118: whether the work on a level took all the time it may have in a frame
UBOOL IsOutOfTime(DOUBLE start) { return (Now() - start) * 1000.0 > MillisecondsPerFrame; }

FName PackageNameOf(const UObject* object) { return object->GetOutermost()->GetFName(); }

ULevel* FindLoadedLevel(FName packageName)
{
    UObject* const package = UObject::StaticFindObjectFast(UPackage::StaticClass(), nullptr, packageName, 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading);
    UObject* const world
        = package ? UObject::StaticFindObjectFast(UWorld::StaticClass(), package, NAME_TheWorld, 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading) : nullptr;
    return world ? static_cast<UWorld*>(world)->PersistentLevel : nullptr;
}

// starts to load a package, and the one with its texts when there is one
void LoadLevelPackage(FName packageName, UObject::FAsyncCompletionCallback callback, void* argument)
{
    const FString localized = packageName.ToString() + TEXT("_LOC");
    FString file;
    if (GPackageFileCache->FindPackageFile(*localized, nullptr, file, nullptr))
        UObject::LoadPackageAsync(localized, nullptr, nullptr);
    Xdk::BeginPackageLoad(*packageName.ToString());
    UObject::LoadPackageAsync(packageName.ToString(), callback, argument);
}

// 82374da0
void CancelUnload(ULevelStreaming* streaming)
{
    for (INT i = 0; i < LevelsToUnload.Num(); i++)
        if (LevelsToUnload(i) == streaming)
            LevelsToUnload.Remove(i--);
    streaming->bHasUnloadRequestPending = 0;
}

// 82375118
void LevelPackageLoaded(UObject* package, void*)
{
    if (!GWorld || !package)
        return;
    UObject* const world = UObject::StaticFindObjectFast(UWorld::StaticClass(), package, NAME_TheWorld, 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading);
    ULevel* const level = world ? static_cast<UWorld*>(world)->PersistentLevel : nullptr;
    if (!level)
        return;
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
        ULevelStreaming* const streaming = info->StreamingLevels(i);
        if (streaming && streaming->PackageName == package->GetFName()) {
            streaming->LoadedLevel = level;
            CancelUnload(streaming);
        }
    }
}

// 82426c98: the levels stand in the order they came in, one that failed is an empty entry
void MapChangePackageLoaded(UObject* package, void* argument)
{
    UGameEngine* const engine = static_cast<UGameEngine*>(argument);
    // port: a level that arrives after its map change was given up is wanted by nobody, and the list would hold all of it
    const TArray<FName>& wanted = engine->LevelsToLoadForPendingMapChange;
    if (!wanted.Num() || (package && wanted.FindItem(package->GetFName()) == -1))
        return;
    ULevel* level = nullptr;
    if (package) {
        UObject* const world = UObject::StaticFindObject(UWorld::StaticClass(), package, TEXT("TheWorld"));
        level = world ? static_cast<UWorld*>(world)->PersistentLevel : nullptr;
        if (!level)
            engine->PendingMapChangeFailureDescription = Printf(TEXT("Couldn't find level in package %s"), *package->GetName());
    }
    engine->LoadedLevelsForPendingMapChange.AddItem(level);
}

// tells the server which levels the local players see
void SendLevelVisibility(const ULevel* level, UBOOL isVisible)
{
    if (!GEngine)
        return;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        if (!GEngine->GamePlayers(i) || !GEngine->GamePlayers(i)->Actor)
            continue;
        APlayerController* const player = GEngine->GamePlayers(i)->Actor;
        struct {
            FName PackageName;
            BITFIELD bIsVisible : 1;
        } parms = {};
        parms.PackageName = PackageNameOf(level);
        parms.bIsVisible = isVisible;
        player->ProcessEvent(player->FindFunctionChecked(FName(TEXT("ServerUpdateLevelVisibility"))), &parms);
    }
}

UBOOL IsAnyLevelComing(const AWorldInfo* info)
{
    for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
        const ULevelStreaming* const streaming = info->StreamingLevels(i);
        if (streaming && streaming->LoadedLevel && streaming->LoadedLevel->Field164)
            return 1;
    }
    return 0;
}

} // namespace

// 82374e28: takes what is to be unloaded out of everything that holds it, so the collector can have it
void PrepareLevelsForCollection()
{
    constexpr QWORD Gone = RF_PendingKill;
    for (INT i = 0; i < LevelsToUnload.Num(); i++) {
        ULevelStreaming* const streaming = LevelsToUnload(i);
        ULevel* const level = streaming->LoadedLevel;
        UnloadedPackages.AddItem(PackageNameOf(level));
        level->ObjectFlags |= Gone;
        for (INT c = 0; c < level->ModelComponents.Num(); c++)
            if (level->ModelComponents(c))
                level->ModelComponents(c)->ObjectFlags |= Gone;
        for (INT a = 0; a < level->Actors.Num(); a++) {
            AActor* const actor = level->Actors(a);
            if (!actor)
                continue;
            if (GWorld && GWorld->NetDriver) {
                GWorld->NetDriver->NotifyActorDestroyed(actor);
                if (UNetConnection* const server = GWorld->NetDriver->ServerConnection)
                    {
                    if (UActorChannel* const* const found = server->ActorChannels.Find(actor)) {
                        UActorChannel* const channel = *found;
                        server->ActorChannels.Remove(actor);
                        channel->Actor = nullptr;
                        channel->Broken = 1;
                    }
                }
            }
            actor->MarkComponentsAsPendingKill();
            actor->ObjectFlags |= Gone;
        }
        for (INT s = 0; s < level->GameSequences.Num(); s++)
            if (level->GameSequences(s))
                level->GameSequences(s)->ObjectFlags |= Gone;
        streaming->LoadedLevel = nullptr;
        streaming->bHasUnloadRequestPending = 0;
    }
    LevelsToUnload.Empty();
}

// 823750e0
void ForgetUnloadedPackages() { UnloadedPackages.Empty(); }

namespace {
// 82ab8400, 82ab8418
struct FRegisterCollectionCallbacks {
    FRegisterCollectionCallbacks()
    {
        GPreGarbageCollectionCallbacks[1] = PrepareLevelsForCollection;
        GPostGarbageCollectionCallbacks[0] = ForgetUnloadedPackages;
    }
} RegisterCollectionCallbacks;
} // namespace

// 8243fe50
void ULevel::ClearComponents()
{
    bAreComponentsUpdated = 0;
    for (INT i = 0; i < ModelComponents.Num(); i++)
        if (ModelComponents(i))
            ModelComponents(i)->ConditionalDetach();
    for (INT i = 0; i < Actors.Num(); i++)
        if (Actors(i))
            Actors(i)->ClearComponents();
}

// 824811a0: 0 is for all actors. what was cooked for the shapes is not needed after the last one
void ULevel::IncrementalInitActorsRBPhys(INT count)
{
    if (!count)
        count = Actors.Num();
    count = std::min(count, Actors.Num() - NumActorsWithBodies);
    for (; count > 0; count--)
        if (AActor* const actor = Actors(NumActorsWithBodies++))
            actor->InitRBPhys();
    if (NumActorsWithBodies == Actors.Num()) {
        CachedPhysSMDataMap.Empty();
        CachedPhysSMDataStore.Empty();
        CachedPhysPerTriSMDataMap.Empty();
        CachedPhysPerTriSMDataStore.Empty();
        NumActorsWithBodies = 0;
        bAreBodiesMade = 1;
    }
}

// port: a level keeps where its actors were left when a frame's time was up: another level may come to lie at the address of one
// that went half way in. EDAY_LEVELS_AT_ONCE=1: a level's actors all in one frame, as the console
static UBOOL StopsHere(DOUBLE start, INT done)
{
    static const UBOOL bAtOnce = std::getenv("EDAY_LEVELS_AT_ONCE") != nullptr;
    return !bAtOnce && start > 0. && done % 8 == 0 && IsOutOfTime(start);
}

// 824408d0: a client throws away the actors it gets from the server, and swaps the roles of the others
UBOOL ULevel::InitializeActors(DOUBLE start)
{
    STAGE_SCOPE("game: a level's actors made ready");
    FActorsLeft& left = ActorsLeft;
    if (start <= 0.)
        left = {};
    const UBOOL isServer = !GWorld->NetDriver || !GWorld->NetDriver->ServerConnection;
    APhysicsVolume* const volume = GWorld->GetWorldInfo()->GetDefaultPhysicsVolume();
    for (INT i = left.Next; i < Actors.Num(); i++) {
        if (i > left.Next && StopsHere(start, i)) {
            left.Next = i;
            return 0;
        }
        AActor* const actor = Actors(i);
        if (!actor)
            continue;
        if (!isServer && !actor->bScriptInitialized) {
            if (!actor->bStatic && !actor->bNoDelete) {
                GWorld->DestroyActor(actor);
            } else if (!actor->bExchangedRoles) {
                std::swap(actor->Role, actor->RemoteRole);
                actor->bExchangedRoles = 1;
            }
        }
        if (actor->IsPendingKill())
            continue;
        actor->LastRenderTime = 0.f;
        actor->PhysicsVolume = volume;
        actor->Touching.Empty();
        if (!actor->bScriptInitialized || !actor->StateFrame)
            actor->InitExecution();
    }
    left = {};
    return 1;
}

// 82440a60: static actors only take part when they ask for it
UBOOL ULevel::RouteBeginPlay(DOUBLE start)
{
    STAGE_SCOPE("game: a level's actors begin to play");
    FActorsLeft& left = ActorsLeft;
    if (start <= 0. || !left.Step) {
        left = {1, 0};
        AddListsToWorld();
    }
    const auto takesPart = [](const AActor* actor) { return !actor->bStatic || actor->bRouteBeginPlayEvenIfStatic; };
    TArray<AActor*> volumes;
    for (INT i = 0; i < Actors.Num(); i++) {
        AActor* const actor = Actors(i);
        if (!actor)
            continue;
        if (left.Step == 1 && i >= left.Next) {
            if (i > left.Next && StopsHere(start, i)) {
                left.Next = i;
                return 0;
            }
            if (!actor->bScriptInitialized && takesPart(actor))
                actor->PreBeginPlay();
        }
        if (AVolume* const volume = actor->GetAVolume())
            volumes.AddItem(volume);
    }
    if (left.Step == 1)
        left = {2, 0};
    for (INT i = left.Next; i < Actors.Num(); i++) {
        if (i > left.Next && StopsHere(start, i)) {
            left.Next = i;
            return 0;
        }
        AActor* const actor = Actors(i);
        if (!actor)
            continue;
        if (!actor->bScriptInitialized)
            actor->SetVolumes(volumes);
        if (takesPart(actor))
            for (INT c = 0; c < actor->Components.Num(); c++)
                if (actor->Components(c) && actor->Components(c)->bAttached)
                    actor->Components(c)->BeginPlay();
        if (!actor->bScriptInitialized) {
            if (takesPart(actor))
                actor->PostBeginPlay();
            else
                actor->bScriptInitialized = 1;
        }
    }
    left = {};
    return 1;
}

// 82376900: takes the lists of the level out of those of the world
void UWorld::RemoveLevelLists(ULevel* level)
{
    if (!level->NavListStart || !level->NavListEnd)
        return;
    AWorldInfo* const info = GetWorldInfo();
    if (level->NavListStart == info->NavigationPointList) {
        info->NavigationPointList = level->NavListEnd->nextNavigationPoint;
    } else {
        for (INT i = 0; i < Levels.Num(); i++) {
            const ULevel* const other = Levels(i);
            if (other != level && other->NavListEnd && other->NavListEnd->nextNavigationPoint == level->NavListStart) {
                other->NavListEnd->nextNavigationPoint = level->NavListEnd->nextNavigationPoint;
                break;
            }
        }
    }
    level->NavListEnd->nextNavigationPoint = nullptr;

    if (!level->CoverListStart)
        return;
    if (level->CoverListStart == info->CoverList) {
        info->CoverList = level->CoverListEnd->NextCoverLink;
    } else {
        for (INT i = 0; i < Levels.Num(); i++) {
            const ULevel* const other = Levels(i);
            if (other != level && other->CoverListEnd && other->CoverListEnd->NextCoverLink == level->CoverListStart) {
                other->CoverListEnd->NextCoverLink = level->CoverListEnd->NextCoverLink;
                break;
            }
        }
    }
    if (level->CoverListEnd)
        level->CoverListEnd->NextCoverLink = nullptr;
}

// 82373e20: paths between levels are cut when one goes and tied by their ids when it comes back
void UWorld::UpdateCrossLevelPaths(UBOOL bIsRemovingLevel, ULevel* level)
{
    if (!level->NavListStart || !level->NavListEnd)
        return;
    for (AController* controller = GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (!controller->IsPendingKill() && !controller->bDeleteMe)
            controller->ClearCrossLevelPaths(level);

    TArray<FNavReference*> references;
    for (INT i = 0; i < Levels.Num(); i++)
        for (INT a = 0; a < Levels(i)->CrossLevelActors.Num(); a++)
            if (Levels(i)->CrossLevelActors(a))
                Levels(i)->CrossLevelActors(a)->GetActorReferences(references, bIsRemovingLevel);

    if (!bIsRemovingLevel) {
        for (ANavigationPoint* nav = GetWorldInfo()->NavigationPointList; nav && references.Num() > 0; nav = nav->nextNavigationPoint) {
            const FGuid& guid = nav->NavGuid;
            if (!(guid.A | guid.B | guid.C | guid.D))
                continue;
            for (INT i = 0; i < references.Num(); i++) {
                if (references(i)->Guid == guid) {
                    references(i)->Nav = nav;
                    references.Remove(i--);
                }
            }
        }
        return;
    }
    for (INT i = 0; i < references.Num(); i++)
        if (references(i)->Nav && references(i)->Nav->Outer == level)
            references(i)->Nav = nullptr;
    RemoveLevelLists(level);
    for (ANavigationPoint* nav = level->NavListStart; nav; nav = nav->nextNavigationPoint)
        nav->RemoveFromNavigationOctree();
}

// 82374188: takes a loaded level into the world, some steps in each frame
void UWorld::AddToWorld(ULevelStreaming* streaming, const FVector& offset)
{
    ULevel* const level = streaming->LoadedLevel;
    GIsAssociatingLevel = 1;
    const DOUBLE start = Now();
    // one level at a time
    UBOOL goOn = CurrentLevelPendingVisibility == level || !CurrentLevelPendingVisibility;
    level->Field164 = 1;
    UBOOL isDone = 0;

    if (goOn && !level->bAreActorsMoved) {
        CurrentLevelPendingVisibility = level;
        level->Field164 = 1;
        Levels.AddUniqueItem(level);
        const UBOOL isMoved = std::sqrt(offset.Z * offset.Z + offset.X * offset.X + offset.Y * offset.Y) > 0.0001;
        AWorldInfo* const info = GetWorldInfo();
        for (INT i = 0; i < level->Actors.Num(); i++) {
            AActor* const actor = level->Actors(i);
            if (!actor)
                continue;
            if (isMoved) {
                actor->Location.X += offset.X;
                actor->Location.Y += offset.Y;
                actor->Location.Z += offset.Z;
                actor->PostEditMove(1);
            }
            actor->WorldInfo = info;
            actor->SetZone(0, 1);
            if (GIsGame)
                actor->GeneratedEvents.Empty();
        }
        if (isMoved)
            level->MarkPackageDirty();
        level->bAreActorsMoved = 1;
        goOn = !IsOutOfTime(start);
    }
    if (goOn && !level->bWereComponentsUpdated) {
        level->bAreComponentsUpdated = 0;
        do
            level->IncrementalUpdateComponents(ComponentsPerStep);
        while (!IsOutOfTime(start) && !level->bAreComponentsUpdated);
        goOn = level->bWereComponentsUpdated = level->bAreComponentsUpdated;
    }

    if (!GIsGame) {
        isDone = 1;
    } else {
        if (goOn && !level->bIsPhysicsMade) {
            STAGE_SCOPE("game: a level's physics made");
            level->InitLevelRBPhys();
            level->bIsPhysicsMade = 1;
            goOn = !IsOutOfTime(start);
        }
        if (goOn && !level->bAreBodiesMade) {
            do
                level->IncrementalInitActorsRBPhys(BodiesPerStep);
            while (!IsOutOfTime(start) && !level->bAreBodiesMade);
            goOn = level->bAreBodiesMade;
        }
        GCallbackEvent->Send(CALLBACK_LevelAdded, level);
        if (goOn && !level->bAreActorsInitialized) {
            goOn = level->bAreActorsInitialized = level->InitializeActors(start);
            goOn = goOn && !IsOutOfTime(start);
        }
        if (goOn && !level->bHavePlayStarted) {
            goOn = level->bHavePlayStarted = level->RouteBeginPlay(start);
            goOn = goOn && !IsOutOfTime(start);
        }
        if (goOn && !level->bAreCrossLevelPathsMade) {
            STAGE_SCOPE("game: a level's paths tied");
            UpdateCrossLevelPaths(0, level);
            level->bAreCrossLevelPathsMade = 1;
            goOn = !IsOutOfTime(start);
        }
        if (goOn && !level->bAreSequencesStarted) {
            USequence* parent = PersistentLevel->GameSequences.Num() ? PersistentLevel->GameSequences(0) : nullptr;
            if (parent) {
                // a level that another streamed level brings along goes under the sequence of that one
                const FName name = PackageNameOf(level);
                const AWorldInfo* const info = GetWorldInfo();
                UBOOL isFound = 0;
                for (INT i = 0; i < info->StreamingLevels.Num() && !isFound; i++) {
                    const ULevel* const other = info->StreamingLevels(i)->LoadedLevel;
                    const AWorldInfo* const otherInfo = other && other != level ? static_cast<AWorldInfo*>(other->Actors(0)) : nullptr;
                    if (!otherInfo)
                        continue;
                    for (INT s = 0; s < otherInfo->StreamingLevels.Num() && !isFound; s++) {
                        if (otherInfo->StreamingLevels(s)->PackageName == name) {
                            parent = other->GameSequences.Num() ? other->GameSequences(0) : nullptr;
                            isFound = 1;
                        }
                    }
                }
                for (INT i = 0; i < level->GameSequences.Num(); i++) {
                    USequence* const sequence = level->GameSequences(i);
                    if (!sequence)
                        continue;
                    parent->SequenceObjects.AddItem(sequence);
                    parent->NestedSequences.AddItem(sequence);
                    sequence->ParentSequence = parent;
                    if (!bDelaySequenceStart)
                        sequence->BeginPlay();
                }
            }
            level->bAreSequencesStarted = 1;
            goOn = !IsOutOfTime(start);
        }
        if (goOn && !level->bIsActorListSorted) {
            level->SortActorList();
            level->bIsActorListSorted = 1;
            isDone = 1;
        }
    }
    GIsAssociatingLevel = 0;

    if (isDone) {
        level->Field164 = 0;
        level->bAreActorsMoved = 0;
        level->bWereComponentsUpdated = 0;
        level->bIsPhysicsMade = 0;
        level->bAreBodiesMade = 0;
        level->bAreActorsInitialized = 0;
        level->bHavePlayStarted = 0;
        level->bAreCrossLevelPathsMade = 0;
        level->bAreSequencesStarted = 0;
        level->bIsActorListSorted = 0;
        CurrentLevelPendingVisibility = nullptr;
        SendLevelVisibility(level, 1);
        GViewportNeedsRedraw = 1;
    }
    streaming->bIsVisible = !level->Field164;
}

// 823749f8
void UWorld::RemoveFromWorld(ULevelStreaming* streaming)
{
    ULevel* const level = streaming->LoadedLevel;
    GCallbackEvent->Send(CALLBACK_LevelRemoved, level);
    if (CurrentLevelPendingVisibility)
        return;
    if (GIsGame) {
        UpdateCrossLevelPaths(1, level);
        for (INT i = 0; i < level->GameSequences.Num(); i++) {
            USequence* const sequence = level->GameSequences(i);
            if (!sequence)
                continue;
            sequence->CleanUp();
            if (USequence* const parent = sequence->ParentSequence) {
                RemoveItem<USequenceObject*>(parent->SequenceObjects, sequence);
                RemoveItem(parent->NestedSequences, sequence);
            }
        }
        level->TermLevelRBPhys(nullptr);
        for (INT i = 0; i < level->Actors.Num(); i++) {
            if (AActor* const actor = level->Actors(i)) {
                actor->TermRBPhys(nullptr);
                actor->bScriptInitialized = 0;
            }
        }
        AWorldInfo* const info = GetWorldInfo();
        for (APawn* pawn = info->PawnList; pawn; pawn = pawn->NextPawn) {
            if (pawn->Outer != level)
                continue;
            if (pawn == info->PawnList) {
                info->PawnList = pawn->NextPawn;
                continue;
            }
            for (APawn* before = info->PawnList; before; before = before->NextPawn) {
                if (before->NextPawn == pawn) {
                    before->NextPawn = pawn->NextPawn;
                    break;
                }
            }
        }
    }
    for (INT i = 0; i < Levels.Num(); i++)
        if (Levels(i) == level)
            Levels.Remove(i--);
    level->ClearComponents();
    SendLevelVisibility(level, 0);
    streaming->bIsVisible = 0;
}

// 82375950: levels are loaded while nothing else is, or when it is asked for
UBOOL UWorld::AllowLevelLoadRequests() const
{
    if (AllowLevelLoadOverride)
        return AllowLevelLoadOverride > 0;
    return !UObject::IsAsyncLoading() || GetWorldInfo()->TimeSeconds <= 1.f;
}

// 82375258: loads, shows, hides and unloads the levels as their streaming objects ask for it
void UWorld::UpdateLevelStreaming(const TArray<FSceneView*>* views)
{
    CENSUS_SCOPE("game/loading", "level streaming updated");
    STAGE_SCOPE("game: levels brought in and out");
    AWorldInfo* const info = GWorld->GetWorldInfo();
    UBOOL isAnyLoading = 0;
    for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
        ULevelStreaming* const streaming = info->StreamingLevels(i);
        if (!streaming)
            continue;
        const UBOOL isComing = streaming->LoadedLevel && streaming->LoadedLevel->Field164;
        const UBOOL isBlocking = streaming->bShouldBlockOnLoad;
        // one that is half in the world is finished first
        UBOOL isWanted = isComing;
        UBOOL isShown = isComing;
        if (!streaming->bIsRequestingUnloadAndRemoval) {
            if (!views) {
                const FVector origin = {};
                isWanted = isComing || !GIsGame || streaming->ShouldBeLoaded(origin);
                isShown = isWanted && (isComing || streaming->ShouldBeVisible(origin));
            } else {
                for (INT v = 0; v < views->Num(); v++) {
                    const FVector& origin = (*views)(v)->ViewOrigin;
                    isWanted = isWanted || !GIsGame || streaming->ShouldBeLoaded(origin);
                    isShown = isShown || (isWanted && streaming->ShouldBeVisible(origin));
                }
            }
        }

        const UBOOL isAllowed = AllowLevelLoadRequests() || isBlocking;
        if (isWanted && !streaming->LoadedLevel) {
            if (!streaming->bHasLoadRequestPending) {
                if (ULevel* const level = FindLoadedLevel(streaming->PackageName)) {
                    streaming->LoadedLevel = level;
                } else if (isAllowed) {
                    LoadLevelPackage(streaming->PackageName, LevelPackageLoaded, nullptr);
                    streaming->bHasLoadRequestPending = !streaming->LoadedLevel;
                }
            }
            if (streaming->bHasLoadRequestPending && isBlocking)
                GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = 1;
        }
        if (streaming->LoadedLevel) {
            streaming->bHasLoadRequestPending = 0;
            if (isShown) {
                if (!streaming->bIsVisible) {
                    const FVector offset = {streaming->Offset.X - streaming->OldOffset.X, streaming->Offset.Y - streaming->OldOffset.Y,
                        streaming->Offset.Z - streaming->OldOffset.Z};
                    streaming->OldOffset = streaming->Offset;
                    AddToWorld(streaming, offset);
                }
            } else if (streaming->bIsVisible) {
                RemoveFromWorld(streaming);
            }
            if (isWanted || streaming->bIsVisible) {
                CancelUnload(streaming);
            } else if (!streaming->bHasUnloadRequestPending) {
                LevelsToUnload.AddItem(streaming);
                streaming->bHasUnloadRequestPending = 1;
            }
        }
        if (streaming->bIsRequestingUnloadAndRemoval && !isWanted && !streaming->bIsVisible)
            info->StreamingLevels.Remove(i--);
        isAnyLoading = isAnyLoading || streaming->bHasLoadRequestPending;
    }
    SendUnheardEvents();
    // before the game has begun nothing is worth more than the levels
    if (isAnyLoading && (!PersistentLevel->Actors.Num() || !GetWorldInfo()->bBegunPlay || GetWorldInfo()->TimeSeconds < 1.f))
        UObject::FlushAsyncLoading();
}

// 82375868: carries on until the levels are as they are asked for
void UWorld::FlushLevelStreaming(const TArray<FSceneView*>* views, UBOOL bOnlyFlushVisibility)
{
    AWorldInfo* const info = GWorld->GetWorldInfo();
    const INT allowed = GWorld->AllowLevelLoadOverride;
    GWorld->AllowLevelLoadOverride = !bOnlyFlushVisibility;
    GWorld->UpdateLevelStreaming(nullptr);
    do {
        if (!bOnlyFlushVisibility)
            UObject::FlushAsyncLoading();
        GWorld->UpdateLevelStreaming(nullptr);
    } while (IsAnyLevelComing(info));
    GWorld->UpdateLevelStreaming(nullptr);
    if (!bOnlyFlushVisibility)
        GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = 0;
    GWorld->AllowLevelLoadOverride = allowed;
}

// 82426d98
UBOOL UGameEngine::PrepareMapChange(const TArray<FName>& levelNames)
{
    if (LevelsToLoadForPendingMapChange.Num() > 0) {
        PendingMapChangeFailureDescription = TEXT("Current map change still in progress");
        return 0;
    }
    LevelsToLoadForPendingMapChange = levelNames;
    if (GWorld)
        GWorld->GetWorldInfo()->PreparingLevelNames = levelNames;
    for (INT i = 0; i < LevelsToLoadForPendingMapChange.Num(); i++)
        LoadLevelPackage(LevelsToLoadForPendingMapChange(i), MapChangePackageLoaded, this);
    return 1;
}

// 82428010
void UGameEngine::CancelPendingMapChange()
{
    LevelsToLoadForPendingMapChange.Empty();
    LoadedLevelsForPendingMapChange.Empty();
    PendingMapChangeFailureDescription = TEXT("");
    bShouldCommitPendingMapChange = 0;
    if (GWorld)
        GWorld->GetWorldInfo()->PreparingLevelNames.Empty();
}

// 82427248
void UGameEngine::ConditionalCommitMapChange()
{
    if (!bShouldCommitPendingMapChange || LevelsToLoadForPendingMapChange.Num() <= 0)
        return;
    if (LevelsToLoadForPendingMapChange.Num() != LoadedLevelsForPendingMapChange.Num())
        UObject::FlushAsyncLoading();
    CommitMapChange(bShouldSkipLevelStartupEventOnMapCommit, bShouldSkipLevelBeginningEventOnMapCommit);
    bShouldCommitPendingMapChange = 0;
}

// 823783f8
void AWorldInfo::CommitMapChange(UBOOL bShouldSkipLevelStartupEvent, UBOOL bShouldSkipLevelBeginningEvent)
{
    UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    if (!engine || engine->LevelsToLoadForPendingMapChange.Num() <= 0)
        return;
    engine->bShouldCommitPendingMapChange = 1;
    engine->bShouldSkipLevelStartupEventOnMapCommit = bShouldSkipLevelStartupEvent;
    engine->bShouldSkipLevelBeginningEventOnMapCommit = bShouldSkipLevelBeginningEvent;
}

// 824272c0: puts the prepared levels in the place of the streamed levels of the world. the persistent level of
// the new map becomes a streamed level too, and brings those it streams itself.
UBOOL UGameEngine::CommitMapChange(UBOOL bShouldSkipLevelStartupEvent, UBOOL bShouldSkipLevelBeginningEvent)
{
    if (LevelsToLoadForPendingMapChange.Num() < 1) {
        PendingMapChangeFailureDescription = TEXT("No map change is being prepared");
        return 0;
    }
    if (LevelsToLoadForPendingMapChange.Num() != LoadedLevelsForPendingMapChange.Num()) {
        PendingMapChangeFailureDescription = TEXT("Map change is not ready yet");
        return 0;
    }

    // a level that could not be loaded is an empty entry, without the first one there is no map
    UBOOL bHasPersistent = 0;
    for (INT i = 0; i < LoadedLevelsForPendingMapChange.Num(); i++)
        bHasPersistent = bHasPersistent || (LoadedLevelsForPendingMapChange(i)
            && PackageNameOf(LoadedLevelsForPendingMapChange(i)) == LevelsToLoadForPendingMapChange(0));
    if (!bHasPersistent) {
        std::fprintf(stderr, "map change: the level could not be loaded\n");
        CancelPendingMapChange();
        return 0;
    }

    AWorldInfo* const info = GWorld->GetWorldInfo();
    if (AGameInfo* const game = info->Game) {
        struct {
            FString PreviousMapName;
            FString NextMapName;
        } parms;
        parms.PreviousMapName = GWorld->PersistentLevel->GetOutermost()->GetName();
        parms.NextMapName = LevelsToLoadForPendingMapChange(0).ToString();
        for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
            if (const auto* const streaming = Cast<ULevelStreamingPersistent>(info->StreamingLevels(i))) {
                parms.PreviousMapName = streaming->PackageName.ToString();
                break;
            }
        }
        game->ProcessEvent(game->FindFunctionChecked(FName(TEXT("PreCommitMapChange"))), &parms);
    }

    info->PreparingLevelNames.Empty();
    info->CommittedLevelNames = LevelsToLoadForPendingMapChange;
    for (INT i = 0; i < info->StreamingLevels.Num(); i++)
        if (info->StreamingLevels(i))
            info->StreamingLevels(i)->bIsRequestingUnloadAndRemoval = 1;
    UObject::CollectGarbage(RF_Native, 1);
    FlushRenderingCommands();

    const FName persistentName = LevelsToLoadForPendingMapChange(0);
    ULevel* persistent = nullptr;
    for (INT i = 0; i < LoadedLevelsForPendingMapChange.Num(); i++) {
        ULevel* const level = LoadedLevelsForPendingMapChange(i);
        if (level && PackageNameOf(level) == persistentName) {
            persistent = level;
            break;
        }
    }
    auto* const streaming = static_cast<ULevelStreamingPersistent*>(
        UObject::StaticConstructObject(ULevelStreamingPersistent::StaticClass(), UObject::GObjTransientPkg,
            FName(*Printf(TEXT("LevelStreamingPersistent_%s"), *persistent->GetOutermost()->GetName()))));
    streaming->LoadedLevel = persistent;
    streaming->PackageName = persistentName;
    info->StreamingLevels.AddItem(streaming);
    const AWorldInfo* const newInfo = persistent->GetWorldInfo();
    if (newInfo != info)
        for (INT i = 0; i < newInfo->StreamingLevels.Num(); i++)
            info->StreamingLevels.AddItem(newInfo->StreamingLevels(i));

    for (INT i = 0; i < info->StreamingLevels.Num(); i++) {
        ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(info->StreamingLevels(i));
        if (!level || LevelsToLoadForPendingMapChange.FindItem(level->PackageName) == -1)
            continue;
        level->bShouldBeLoaded = 1;
        level->bShouldBeVisible = 1;
        for (AController* controller = info->ControllerList; controller; controller = controller->NextController)
            if (APlayerController* const player = Cast<APlayerController>(controller))
                player->eventLevelStreamingStatusChanged(level, level->bShouldBeLoaded, level->bShouldBeVisible, level->bShouldBlockOnLoad);
    }

    GWorld->CleanUpForLevelTransition();
    GWorld->FlushLevelStreaming(nullptr, 1);
    if (Client && Client->GetAudioDevice())
        GEngine->Client->GetAudioDevice()->StopAllSounds(0);
    UObject::CollectGarbage(RF_Native, 1);
    FlushRenderingCommands();

    if (PendingLevelStreamingStatusUpdates.Num() < 1) {
        GWorld->FlushLevelStreaming(nullptr, 1);
    } else {
        for (INT i = 0; i < PendingLevelStreamingStatusUpdates.Num(); i++) {
            const FLevelStreamingStatus& status = PendingLevelStreamingStatusUpdates(i);
            for (INT s = 0; s < info->StreamingLevels.Num(); s++) {
                if (!info->StreamingLevels(s) || info->StreamingLevels(s)->PackageName != status.PackageName)
                    continue;
                if (ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(info->StreamingLevels(s))) {
                    level->bShouldBeLoaded = status.bShouldBeLoaded;
                    level->bShouldBeVisible = status.bShouldBeVisible;
                }
                break;
            }
        }
        PendingLevelStreamingStatusUpdates.Empty();
        GWorld->FlushLevelStreaming(nullptr, 0);
    }
    GWorld->StreamingVolumeUpdateDelay = StreamingVolumeDelay;

    for (INT i = 0; i < LoadedLevelsForPendingMapChange.Num(); i++) {
        const ULevel* const level = LoadedLevelsForPendingMapChange(i);
        for (INT s = 0; level && s < level->GameSequences.Num(); s++)
            if (level->GameSequences(s))
                level->GameSequences(s)->NotifyMatchStarted(!bShouldSkipLevelStartupEvent, !bShouldSkipLevelBeginningEvent, 0);
    }
    LevelsToLoadForPendingMapChange.Empty();
    LoadedLevelsForPendingMapChange.Empty();
    PendingMapChangeFailureDescription = TEXT("");
    NotifyStreamingOfLevelChange();
    if (AGameInfo* const game = GWorld->GetWorldInfo()->Game)
        game->ProcessEvent(game->FindFunctionChecked(FName(TEXT("PostCommitMapChange"))), nullptr);
    return 1;
}

// 82379498: in the editor the levels are shown that are marked for it
UBOOL ULevelStreaming::ShouldBeVisible(const FVector& viewLocation) { return GIsGame ? ShouldBeLoaded(viewLocation) : bShouldBeVisibleInEditor; }

// 82379600
UBOOL ULevelStreamingKismet::ShouldBeLoaded(const FVector&) { return bShouldBeLoaded; }

// 823795c0
UBOOL ULevelStreamingKismet::ShouldBeVisible(const FVector&) { return bShouldBeVisible || (bShouldBeVisibleInEditor && !GIsGame); }

// 82379610
UBOOL ULevelStreamingDistance::ShouldBeLoaded(const FVector& viewLocation)
{
    const FLOAT x = Origin.X - viewLocation.X;
    const FLOAT y = Origin.Y - viewLocation.Y;
    const FLOAT z = Origin.Z - viewLocation.Z;
    return std::sqrt(x * x + z * z + y * y) <= MaxDistance;
}

// 823794c8: the level moves with its offset
void ULevelStreaming::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (chain.Size > 0 && chain.Head->Property && chain.Head->Property->GetFName() == FName(TEXT("Offset")))
        GWorld->UpdateLevelStreaming(nullptr);
    PostEditChange(chain.ActivePropertyNode->Property);
}

// 82358320
void USequence::CleanUp()
{
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        if (SequenceObjects(i))
            SequenceObjects(i)->CleanUp();
}
