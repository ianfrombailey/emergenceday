// the actors of a world by tick groups, the levels that streaming volumes ask for and the regular garbage collection.
#include "PortCensus.h"
#include "PortStages.h"
#include "UnActorIterator.h"
#include "UnMap.h"
#include "UnMemStack.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnParticle.h"
#include "UnTickable.h"
#include "UnPhysicsScene.h"
#include "UnScenePrivate.h"
#include "UnBakeTour.h"
#include "UnTickTimes.h"

constexpr INT TICK_PlayersOnly = 1;
constexpr INT TICK_All = 2;
constexpr INT TG_PreAsyncWork = 0;
// while and after the physics scene runs
constexpr INT TG_DuringAsyncWork = 1;
constexpr INT TG_PostAsyncWork = 2;

constexpr DWORD CALLBACK_WorldTickFinished = 0x30;
constexpr FLOAT MIN_FRAME_TIME = 0.0005f;
constexpr FLOAT MAX_FRAME_TIME = 0.4f;

// the second stack of short lived memory, 82becba4. the start of the engine sets its block size
FMemStack GEngineMem;

// what waits for a later group of the frame, 82c0c98c
struct FDeferredTicks {
    TArray<AActor*> DuringActors;             // 0x00
    TArray<UActorComponent*> DuringComponents; // 0x0c
    TArray<AActor*> PostActors;               // 0x18
    TArray<UActorComponent*> PostComponents;  // 0x24

    void Reset(); // 823ca768
};

template <class T>
static void ResetList(TArray<T>& list, INT minSize)
{
    list.Empty(list.Num() > minSize ? list.Num() : minSize);
}

void FDeferredTicks::Reset()
{
    ResetList(DuringActors, 500);
    ResetList(DuringComponents, 2000);
    ResetList(PostActors, 500);
    ResetList(PostComponents, 2000);
}

static UBOOL IsGoingAway(const AActor* actor) { return actor->bDeleteMe || (actor->ObjectFlags & RF_PendingKill); }

// 823cde38
UBOOL UWorld::IsPaused() const
{
    const AWorldInfo* const worldInfo = GetWorldInfo();
    if ((worldInfo->Pauser && worldInfo->PauseDelay <= worldInfo->TimeSeconds) || worldInfo->bRequestedBlockOnAsyncLoading)
        return 1;
    return GEngine->IsA(UGameEngine::StaticClass()) && static_cast<UGameEngine*>(GEngine)->bShouldCommitPendingMapChange;
}

// 823cdf00: without a list to put them in, the components of the later groups are ticked too
static void TickComponents(AActor* actor, FLOAT deltaSeconds, INT tickType, FDeferredTicks* deferred)
{
    const UBOOL bTickAll = tickType != TICK_PlayersOnly || actor->IgnoresPlayersOnly();
    for (INT i = 0; i < actor->AllComponents.Num(); i++) {
        UActorComponent* const component = actor->AllComponents(i);
        if (!component || !(bTickAll || (component->bTickInEditor && !HasBegunPlay())))
            continue;
        if (deferred && GWorld->TickGroup < TG_DuringAsyncWork && component->TickGroup == TG_DuringAsyncWork)
            deferred->DuringComponents.AddItem(component);
        else if (deferred && GWorld->TickGroup < TG_PostAsyncWork && component->TickGroup == TG_PostAsyncWork)
            deferred->PostComponents.AddItem(component);
        else if (component->bAttached) {
            FTickTime time(component->Class);
            component->Tick(deltaSeconds);
        }
    }
}

// 823ce050
void UWorld::TickNewlySpawned(FLOAT deltaSeconds, INT tickType)
{
    for (INT i = 0; i < SpawnedThisTick.Num(); i++) {
        auto* const actor = static_cast<AActor*>(SpawnedThisTick(i));
        if (actor && actor->bTicked != static_cast<DWORD>(Ticked) && !IsGoingAway(actor) && actor->Tick(deltaSeconds, tickType) == 1)
            TickComponents(actor, deltaSeconds, tickType, nullptr);
    }
    SpawnedThisTick.Empty();
}

// 823ce188
void UWorld::DeferNewlySpawned(TArray<AActor*>& list)
{
    for (INT i = 0; i < SpawnedThisTick.Num(); i++) {
        auto* const actor = static_cast<AActor*>(SpawnedThisTick(i));
        if (actor && actor->bTicked != static_cast<DWORD>(Ticked) && !IsGoingAway(actor))
            list.AddItem(actor);
    }
    SpawnedThisTick.Empty();
}

#if defined(__vita__)
// the poses of a group of ticks are made together at its end (UnSkeletalComponentUpdate.cpp)
void MakeOwedPoses();
void ReportPoseBatches();
#endif

#if defined(__vita__)
// an effect of the game's pool that waits for its next use: hidden, in stasis, its particle systems finished. a tick of it and of
// them would return at once, and there are hundreds. EDAY_TICK_IDLE_EFFECTS=1: ticked
static bool IsIdleEffect(AActor* actor)
{
    static const bool off = std::getenv("EDAY_TICK_IDLE_EFFECTS") != nullptr;
    if (off || !actor->bStasis || !actor->bHidden || !actor->IsA(AEmitter::StaticClass()) || !actor->InStasis())
        return false;
    for (INT i = 0; i < actor->AllComponents.Num(); i++) {
        const UActorComponent* const component = actor->AllComponents(i);
        if (!component)
            continue;
        if (component->Class != UParticleSystemComponent::StaticClass())
            return false;
        const auto* const system = static_cast<const UParticleSystemComponent*>(component);
        if (system->bIsActive || system->bAutoActivate)
            return false;
    }
    return true;
}
#endif

// ticks an actor or leaves it to the group it belongs to
static void TickOrDefer(AActor* actor, FLOAT deltaSeconds, INT tickType, FDeferredTicks& deferred)
{
    if (IsGoingAway(actor))
        return;
#if defined(__vita__)
    if (IsIdleEffect(actor)) {
        actor->bTicked = GWorld->Ticked;
        return;
    }
#endif
    if (GWorld->TickGroup < TG_DuringAsyncWork && actor->TickGroup == TG_DuringAsyncWork)
        deferred.DuringActors.AddItem(actor);
    else if (GWorld->TickGroup < TG_PostAsyncWork && actor->TickGroup == TG_PostAsyncWork)
        deferred.PostActors.AddItem(actor);
    else {
        FTickTime time(actor->Class);
        if (actor->Tick(deltaSeconds, tickType) == 1)
            TickComponents(actor, deltaSeconds, tickType, &deferred);
    }
}

// 823cfec0
void UWorld::TickActors(FLOAT deltaSeconds, INT tickType, FDeferredTicks& deferred)
{
    CENSUS_SCOPE("game/actors", "actors ticked");
    STAGE_SCOPE("tick: actors before the physics");
    SpawnedThisTick.Empty();
    for (FDynamicActorIterator it; it; ++it)
        TickOrDefer(*it, deltaSeconds, tickType, deferred);
    // while the physics runs no new actor may touch it
    if (TickGroup == TG_DuringAsyncWork)
        DeferNewlySpawned(deferred.PostActors);
    else
        TickNewlySpawned(deltaSeconds, tickType);
}

// 823d0040 for the group during the physics, 823d01b8 for the one after it
void UWorld::TickDeferredActors(FLOAT deltaSeconds, INT tickType, FDeferredTicks& deferred, TArray<AActor*>& list)
{
    CENSUS_SCOPE("game/actors", "actors ticked after those they wait for");
    STAGE_SCOPE("tick: actors during and after the physics");
    SpawnedThisTick.Empty();
    for (INT i = 0; i < list.Num(); i++)
        TickOrDefer(list(i), deltaSeconds, tickType, deferred);
    if (TickGroup == TG_DuringAsyncWork)
        DeferNewlySpawned(deferred.PostActors);
    else
        TickNewlySpawned(deltaSeconds, tickType);
}

// what the volumes around the players want of a level
struct FStreamingWish {
    UBOOL bShouldBeVisible = 0;
    UBOOL bShouldBlockOnLoad = 0;
    UBOOL bShouldChangeVisibility = 0;

    UBOOL IsComplete() const { return bShouldBeVisible && bShouldBlockOnLoad; }
    void Add(BYTE usage)
    {
        bShouldBeVisible |= usage == SVB_LoadingAndVisibility || usage == SVB_VisibilityBlockingOnLoad;
        bShouldBlockOnLoad |= usage == SVB_VisibilityBlockingOnLoad || usage == SVB_BlockingOnLoad;
        bShouldChangeVisibility |= usage == SVB_LoadingAndVisibility || usage == SVB_VisibilityBlockingOnLoad || usage == SVB_LoadingNotVisible;
    }
};
using FStreamingWishes = TMap<ULevelStreamingKismet*, FStreamingWish>;

static UBOOL IsUsable(const ALevelStreamingVolume* volume) { return volume && !volume->bEditorPreVisOnly && !volume->bDisabled; }

// adds what the volumes around one view want
static void AddWishesOfView(const FVector& viewLocation, const TArray<ULevelStreamingKismet*>& levels, FStreamingWishes& wishes)
{
    TMap<ALevelStreamingVolume*, UBOOL> inVolume;
    for (INT i = 0; i < levels.Num(); i++) {
        ULevelStreamingKismet* const level = levels(i);
        FStreamingWish wish = wishes.FindRef(level);
        if (wish.IsComplete())
            continue;
        for (INT j = 0; j < level->EditorStreamingVolumes.Num() && !wish.IsComplete(); j++) {
            ALevelStreamingVolume* const volume = level->EditorStreamingVolumes(j);
            if (!IsUsable(volume))
                continue;
            const UBOOL* const known = inVolume.Find(volume);
            if (!(known ? *known : inVolume.Set(volume, volume->Encompasses(viewLocation))))
                continue;
            wish.Add(volume->Usage);
            wishes.Set(level, wish);
        }
    }
}

// sets what the level should do. gives whether that is a change
static UBOOL ApplyWish(ULevelStreamingKismet* level, const FStreamingWish* wish, UBOOL bVolumesUnload)
{
    const UBOOL bLoaded = level->bShouldBeLoaded, bVisible = level->bShouldBeVisible, bBlock = level->bShouldBlockOnLoad;
    if (wish) {
        level->bShouldBeLoaded = 1;
        level->bShouldBeVisible = wish->bShouldChangeVisibility ? wish->bShouldBeVisible : bVisible;
        level->bShouldBlockOnLoad = wish->bShouldBlockOnLoad;
    } else if (bVolumesUnload) {
        // a player at the edge of a volume must not make it load again and again
        const FLOAT now = GWorld->GetTimeSeconds();
        if (now - level->LastVolumeUnloadRequestTime > level->MinTimeBetweenVolumeUnloadRequests || level->LastVolumeUnloadRequestTime < 0.1f) {
            level->LastVolumeUnloadRequestTime = now;
            level->bShouldBeLoaded = 0;
            level->bShouldBeVisible = 0;
        }
    }
    return bLoaded != static_cast<UBOOL>(level->bShouldBeLoaded) || bVisible != static_cast<UBOOL>(level->bShouldBeVisible)
        || bBlock != static_cast<UBOOL>(level->bShouldBlockOnLoad);
}

// 823ce290
void UWorld::UpdateStreamingVolumes(const FVector* viewLocationOverride)
{
    if (StreamingVolumeUpdateDelay) {
        StreamingVolumeUpdateDelay--;
        return;
    }
    const AWorldInfo* const worldInfo = GetWorldInfo();
    TArray<ULevelStreamingKismet*> levels;
    TMap<ULevelStreamingKismet*, UBOOL> unloadLevels; // the first usable volume of these also unloads
    for (INT i = 0; i < worldInfo->StreamingLevels.Num(); i++) {
        ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(worldInfo->StreamingLevels(i));
        for (INT j = 0; level && j < level->EditorStreamingVolumes.Num(); j++) {
            if (!IsUsable(level->EditorStreamingVolumes(j)))
                continue;
            levels.AddItem(level);
            if (level->EditorStreamingVolumes(j)->Usage != SVB_BlockingOnLoad)
                unloadLevels.Set(level, 1);
            break;
        }
    }

    FStreamingWishes wishes;
    for (AController* controller = worldInfo->ControllerList; controller; controller = controller->NextController) {
        APlayerController* const player = controller->GetAPlayerController();
        if (!player || !player->bIsUsingStreamingVolumes)
            continue;
        FVector viewLocation;
        FRotator viewRotation = MakeRotator(0, 0, 0);
        if (viewLocationOverride)
            viewLocation = *viewLocationOverride;
        else
            player->eventGetPlayerViewPoint(viewLocation, viewRotation);
        AddWishesOfView(viewLocation, levels, wishes);
    }

    for (INT i = 0; i < levels.Num(); i++) {
        ULevelStreamingKismet* const level = levels(i);
        if (!ApplyWish(level, wishes.Find(level), unloadLevels.Find(level) != nullptr))
            continue;
        for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
            if (auto* const player = Cast<APlayerController>(controller))
                player->eventLevelStreamingStatusChanged(level, level->bShouldBeLoaded, level->bShouldBeVisible, level->bShouldBlockOnLoad);
    }
}

// 823cf798: waits while a level is on its way in
static UBOOL IsLevelOnItsWay()
{
    const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
    for (INT i = 0; i < streaming.Num(); i++)
        if (streaming(i) && streaming(i)->bHasLoadRequestPending)
            return 1;
    return UObject::IsAsyncLoading();
}
void UWorld::CollectGarbageAndPurgeActors()
{
    if (IsLevelOnItsWay())
        return;

    UObject::CollectGarbage(RF_Native, 0);
    for (INT i = 0; i < Levels.Num(); i++) {
        ULevel* const level = Levels(i);
        if (level->Field164)
            continue;
        // the first two places belong to the world info and the brush
        const INT first = level->iFirstDynamicActor > 2 ? level->iFirstDynamicActor : 2;
        for (INT j = level->Actors.Num() - 1; j >= first; j--)
            if (!level->Actors(j))
                level->Actors.Remove(j);
    }
    TimeSinceGarbageCollection = 0.f;
}

// 8218fdc0
void AController::eventGetPlayerViewPoint(FVector& out_Location, FRotator& out_Rotation)
{
    struct {
        FVector out_Location;
        FRotator out_Rotation;
    } parms = {out_Location, out_Rotation};
    ProcessEvent(FindFunctionChecked(ENGINE_GetPlayerViewPoint), &parms);
    out_Location = parms.out_Location;
    out_Rotation = parms.out_Rotation;
}

void UPlayerInput::eventPlayerInput(FLOAT deltaTime) { ProcessEvent(FindFunctionChecked(ENGINE_PlayerInput), &deltaTime); }
void ACamera::eventUpdateCamera(FLOAT deltaTime) { ProcessEvent(FindFunctionChecked(ENGINE_UpdateCamera), &deltaTime); }

static FDeferredTicks GDeferredTicks; // 82c0c98c

static UBOOL HasServerConnection(const UWorld* world) { return world->NetDriver && world->NetDriver->ServerConnection; }

static UBOOL IsServerConnectionPending(const UWorld* world)
{
    return HasServerConnection(world) && world->NetDriver->ServerConnection->State != USOCK_Open;
}

// the components that waited for their group
static void TickDeferredComponents(const TArray<UActorComponent*>& components, FLOAT deltaSeconds)
{
    for (INT i = 0; i < components.Num(); i++)
        if (!components(i)->IsPendingKill() && components(i)->bAttached) {
            FTickTime time(components(i)->Class);
            components(i)->Tick(deltaSeconds);
        }
}

// a pause stops all but the input of the players and what always ticks
static void TickPaused(UWorld* world, FLOAT deltaSeconds, INT tickType)
{
    AWorldInfo* const worldInfo = world->GetWorldInfo();
    world->SpawnedThisTick.Empty();
    for (FDynamicActorIterator it; it; ++it) {
        AActor* const actor = *it;
        auto* const player = Cast<APlayerController>(actor);
        if (player && player->PlayerInput) {
            player->PlayerInput->eventPlayerInput(deltaSeconds);
            for (TFieldIterator<UFloatProperty, 0> property(player->PlayerInput->Class); property; ++property)
                if (property->PropertyFlags & CPF_Input)
                    *reinterpret_cast<FLOAT*>(reinterpret_cast<BYTE*>(player->PlayerInput) + property->Offset) = 0.f;
            player->bTicked = world->Ticked;
        } else if (actor->bAlwaysTick && !IsGoingAway(actor)) {
            actor->Tick(deltaSeconds, tickType);
        } else {
            actor->bTicked = world->Ticked;
        }
    }
    world->TickNewlySpawned(deltaSeconds, tickType);

    if (worldInfo->RealTimeToUnPause != 0.f && worldInfo->RealTimeToUnPause < worldInfo->RealTimeSeconds) {
        if (GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor) {
            APlayerController* const player = GEngine->GamePlayers(0)->Actor;
            UBOOL bDesiredPauseState = 0;
            player->ProcessEvent(player->FindFunctionChecked(ENGINE_ConditionalPause), &bDesiredPauseState);
        }
        worldInfo->RealTimeToUnPause = 0.f;
    }

    // what is drawn has to stay up to date
    STAGE_SCOPE("tick: particle places brought up to date");
    for (FDynamicActorIterator it; it; ++it) {
        for (INT i = 0; i < it->AllComponents.Num(); i++) {
            auto* const particles = Cast<UParticleSystemComponent>(it->AllComponents(i));
            if (particles && particles->bAttached)
                particles->UpdateTransform();
        }
    }
}

// the three groups of a frame with the physics between them
static void TickGroups(UWorld* world, FLOAT deltaSeconds, INT tickType)
{
    const AWorldInfo* const worldInfo = world->GetWorldInfo();
    if (!worldInfo->bPlayersOnly && GIsGame) {
        STAGE_SCOPE("tick: level scripts");
        for (INT i = 0; i < world->CurrentLevel->GameSequences.Num(); i++)
            if (USequence* const sequence = world->CurrentLevel->GameSequences(i))
                sequence->UpdateOp(deltaSeconds);
    }

    world->TickGroup = TG_PreAsyncWork;
    GDeferredTicks.Reset();
    world->TickActors(deltaSeconds, tickType, GDeferredTicks);
    const UBOOL bAcross = StepsRBPhysAcrossFrames();
#if defined(__vita__)
    MakeOwedPoses();
#endif
    if (!bAcross) {
        STAGE_SCOPE("tick: physics step begun");
        StartWorldRBPhysFrame(world, worldInfo->bPlayersOnly ? 0.f : deltaSeconds);
    }

    world->TickGroup = TG_DuringAsyncWork;
    world->TickDeferredActors(deltaSeconds, tickType, GDeferredTicks, GDeferredTicks.DuringActors);
    TickDeferredComponents(GDeferredTicks.DuringComponents, deltaSeconds);
#if defined(__vita__)
    MakeOwedPoses();
#endif
    if (world->RBPhysScene) {
        if (!bAcross)
            WaitRBPhysScene(world->RBPhysScene);
        DrawRBPhysDebugLines(world->RBPhysScene, GWorld->LineBatcher);
    }

    world->TickGroup = TG_PostAsyncWork;
    if (world->RBPhysScene) {
        STAGE_SCOPE("tick: collisions told to scripts");
        DispatchRBCollisions(world->RBPhysScene);
    }
    world->TickDeferredActors(deltaSeconds, tickType, GDeferredTicks, GDeferredTicks.PostActors);
    TickDeferredComponents(GDeferredTicks.PostComponents, deltaSeconds);
#if defined(__vita__)
    MakeOwedPoses();
#endif

    // the field is declared for something else, it holds the decal manager
    const auto* const decals = world->DecalManager;
    STAGE_SCOPE("tick: decals' lifetimes");
    for (INT i = 0; i < decals->LifetimePolicies.Num(); i++)
        decals->LifetimePolicies(i)->Tick(deltaSeconds);
}

static void TickTickables(FLOAT deltaSeconds, UBOOL bPaused)
{
    STAGE_SCOPE("tick: tickables");
    for (INT i = 0; i < FTickableObject::Objects.Num(); i++) {
        FTickableObject* const object = FTickableObject::Objects(i);
        if (object->IsTickable() && (!bPaused || object->IsTickableWhenPaused()))
            object->Tick(deltaSeconds);
    }
}

#if defined(__vita__)
void NoteVisibilityNodes(const FVector* places, INT count, DWORD mapId); // UnLevelBake.cpp

// (every chapter runs under the one map of the address: the level it streams in is what the baked files belong to)
DWORD GetBakedMapId()
{
    FString map = static_cast<UGameEngine*>(GEngine)->LastURL.Map;
    const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
    for (INT i = 0; i < streaming.Num(); i++)
        if (const ULevelStreamingPersistent* const level = Cast<ULevelStreamingPersistent>(streaming(i))) {
            map = level->PackageName.ToString();
            break;
        }
    DWORD mapId = 2166136261u;
    for (INT i = 0; i < map.Len(); i++)
        mapId = (mapId ^ static_cast<DWORD>((*map)[i] | 0x20)) * 16777619u;
    return mapId ? mapId : 1;
}

DWORD GetStreamingVolumeSum(const FVector& place)
{
    const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
    DWORD sum = 2166136261u;
    for (INT i = 0; i < streaming.Num(); i++) {
        const ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(streaming(i));
        for (INT v = 0; level && v < level->EditorStreamingVolumes.Num(); v++)
            if (IsUsable(level->EditorStreamingVolumes(v)) && level->EditorStreamingVolumes(v)->Encompasses(place))
                sum = (sum ^ static_cast<DWORD>(i * 4096 + level->EditorStreamingVolumes(v)->Usage)) * 16777619u;
    }
    return sum;
}

// the path nodes' places for the renderer's baked visibility, when their list has changed
static void HandOverPathNodes(const AWorldInfo* worldInfo)
{
    STAGE_SCOPE("game: path nodes to the bake");
    static DWORD ticks, lastSum;
    static TArray<FVector> places;
    // (a tour hands over its own)
    if (BakeTourOn() || ticks++ % 120)
        return;
    places.Empty(places.Num());
    DWORD sum = 0;
    for (const ANavigationPoint* nav = worldInfo->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        // (one that moves with a thing is no fixed eye point)
        if (!nav->bStatic)
            continue;
        places.AddItem(nav->Location);
        DWORD bits[3];
        static_assert(sizeof(bits) == sizeof(FVector));
        memcpy(bits, &nav->Location, sizeof(bits));
        sum = (sum ^ bits[0] ^ bits[1] << 7 ^ bits[2] << 13) * 16777619u + 1;
    }
    if (sum == lastSum)
        return;
    lastSum = sum;
    NoteVisibilityNodes(places.Num() ? &places(0) : nullptr, places.Num(), GetBakedMapId());
}
#endif

#if defined(__vita__)
// what hangs on bones, and the poses for the renderer (UnSkeletalComponentUpdate.cpp)
void FollowBones();
void SendPoses();
#endif

#if defined(__vita__)
// every 600 ticks: how many things the world holds, the kinds with the most first. a count that grows from one checkpoint
// load to the next is something that stayed behind
static void ReportWorldCounts(const UWorld* world)
{
    static DWORD ticks;
    if (++ticks % 600)
        return;
    struct FKind {
        const UClass* Class;
        INT Count;
    };
    FKind kinds[96];
    INT numKinds = 0, actors = 0, going = 0, components = 0, skeletal = 0, posed = 0;
    for (FDynamicActorIterator it; it; ++it) {
        actors++;
        going += it->bDeleteMe || (it->ObjectFlags & RF_PendingKill) != 0;
        components += it->AllComponents.Num();
        for (INT c = 0; c < it->AllComponents.Num(); c++)
            if (const auto* const mesh = Cast<USkeletalMeshComponent>(it->AllComponents(c))) {
                skeletal++;
                posed += mesh->MeshObject != nullptr;
            }
        INT k = 0;
        while (k < numKinds && kinds[k].Class != it->Class)
            k++;
        if (k == numKinds && numKinds < 96)
            kinds[numKinds++] = {it->Class, 0};
        if (k < numKinds)
            kinds[k].Count++;
    }
    std::sort(kinds, kinds + numKinds, [](const FKind& a, const FKind& b) { return a.Count > b.Count; });
    char line[700];
    int at = 0;
    for (INT k = 0; k < std::min(numKinds, 12) && at < static_cast<int>(sizeof(line)) - 80; k++) {
        char name[48];
        int n = 0;
        const FString whole = kinds[k].Class->GetName();
        for (const TCHAR* c = *whole; *c && n < 47; c++)
            name[n++] = static_cast<char>(*c);
        name[n] = 0;
        at += std::snprintf(line + at, sizeof(line) - at, "%s %s %d", k ? "," : "", name, kinds[k].Count);
    }
    // the rigid bodies the physics thread moves: a body that sleeps costs it next to nothing
    INT deadBodies = 0, dynamic = 0, awake = 0;
    for (FDynamicActorIterator it; it; ++it)
        deadBodies += it->Physics == PHYS_RigidBody && it->GetAPawn() != nullptr;
    if (NxScene* const bodies = world->RBPhysScene ? world->RBPhysScene->GetNxScene(PHYS_SCENE_Software) : nullptr) {
        NxActor** const all = bodies->getActors();
        for (u32 i = 0, count = bodies->getNbActors(); i < count; i++)
            if (all[i]->isDynamic()) {
                dynamic++;
                awake += !all[i]->isSleeping();
            }
    }
    std::fprintf(stderr, "physics counts: %d pawns in rigid body physics, %d bodies that can move, %d of them awake\n", deadBodies, dynamic, awake);
    const FScene* const scene = static_cast<const FScene*>(world->Scene);
    std::fprintf(stderr, "world counts: %d actors that can move in %d levels (%d going away), %d components, %d skeletal meshes (%d drawn ones); objects %d; "
                         "scene slots: %d primitives, %d lights, %d static meshes; most:%s\n",
                 actors, world->Levels.Num(), going, components, skeletal, posed, UObject::GObjObjects.Num(), scene ? scene->Primitives.Num() : 0,
                 scene ? scene->Lights.Num() : 0, scene ? scene->StaticMeshes.Num() : 0, line);
}
#endif

// port: a collection stops the game for a tenth of a second and more. one that is due waits for a moment when no fight goes on: a
// pause, a scene, the player down, or four seconds in which no pawn came, went or lost health. after three times its interval it
// comes all the same. EDAY_GC_BY_THE_CLOCK=1: when it is due
static UBOOL IsMomentForGarbage([[maybe_unused]] UWorld* world, [[maybe_unused]] FLOAT deltaSeconds, [[maybe_unused]] FLOAT interval)
{
#if defined(__vita__)
    static const bool byClock = std::getenv("EDAY_GC_BY_THE_CLOCK") != nullptr;
    if (byClock)
        return 1;
    // (asked for by a script, mostly as a part of the level was let go of: its memory is wanted at once. such a request sets the clock
    // just past the interval, which is a step no tick makes: far ahead, or back)
    static FLOAT lastSeen;
    static bool isAsked;
    const FLOAT since = world->TimeSinceGarbageCollection;
    const UBOOL bDue = since > interval;
    isAsked = bDue && (isAsked || since > lastSeen + deltaSeconds + 0.5f || since < lastSeen);
    lastSeen = since;
    static INT lastSum, lastCount;
    static FLOAT still;
    INT sum = 0, count = 0;
    for (const APawn* pawn = world->GetWorldInfo()->PawnList; pawn; pawn = pawn->NextPawn) {
        sum += pawn->Health;
        count++;
    }
    still = sum == lastSum && count == lastCount ? still + deltaSeconds : 0.f;
    lastSum = sum;
    lastCount = count;
    // (what the last one found has to be gone first)
    if (!bDue || interval <= 0.f || UObject::GObjIncrementalPurgeIsInProgress || UObject::GObjPurgeIsRequired)
        return 0;
    const APlayerController* const player = GEngine->GamePlayers.Num() && GEngine->GamePlayers(0) ? GEngine->GamePlayers(0)->Actor : nullptr;
    const char* why = nullptr;
    if (isAsked)
        why = "a script asked for it";
    else if (world->IsPaused())
        why = "a pause";
    else if (!player || !player->Pawn || player->Pawn->Health <= 0)
        why = "the player is down or away";
    else if (player->bCinematicMode)
        why = "a scene";
    else if (still > 4.f)
        why = "no fight";
    else if (world->TimeSinceGarbageCollection > 3.f * interval)
        why = "it waited three intervals";
    // (nothing is collected while a level loads)
    if (!why || IsLevelOnItsWay())
        return 0;
    std::fprintf(stderr, "garbage: collected %.0f s after the last one (due after %.0f): %s\n", static_cast<double>(world->TimeSinceGarbageCollection),
                 static_cast<double>(interval), why);
#endif
    return 1;
}

// 823ceab8. the kind of tick that is asked for does not count, the world info decides
void UWorld::Tick(INT, FLOAT deltaTime)
{
    CENSUS_SCOPE("game/frame", "world tick");
    STAGE_SCOPE("game: world tick");
    UWorld* const world = GWorld;
    FMemMark mark(GMem), engineMark(GEngineMem);
    AWorldInfo* const worldInfo = world->GetWorldInfo();
#if defined(__vita__)
    HandOverPathNodes(worldInfo);
#endif
    if (GIsGame == 1)
        GParticleDataManager.Pending.Empty();
    world->InTick = 1;
    // (the step that ran while the last frame went to the renderer)
    SettleRBPhys(0);

    if (world->NetDriver) {
        world->NetDriver->TickDispatch(deltaTime);
        if (HasServerConnection(world) && world->NetDriver->ServerConnection->State == USOCK_Closed) {
            ULocalPlayer* const player = GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0) : nullptr;
            if (!player || !player->Actor || !player->Actor->eventNotifyConnectionLost())
                GEngine->SetClientTravel(TEXT("?failed"), TRAVEL_Absolute);
        }
    }
    if (world->Hash) {
        STAGE_SCOPE("tick: collision hash");
        world->Hash->Tick();
    }
    world->PersistentLineBatcher->Tick(deltaTime);

    worldInfo->RealTimeSeconds += deltaTime;
    FLOAT deltaSeconds = deltaTime * worldInfo->TimeDilation;
    if (deltaSeconds < MIN_FRAME_TIME)
        deltaSeconds = MIN_FRAME_TIME;
    else if (!(deltaSeconds < MAX_FRAME_TIME))
        deltaSeconds = MAX_FRAME_TIME;
    worldInfo->DeltaSeconds = deltaSeconds;
    if (!world->IsPaused())
        worldInfo->TimeSeconds += deltaSeconds;

    const INT tickType = worldInfo->bPlayersOnly ? TICK_PlayersOnly : TICK_All;
    if (worldInfo->bHighPriorityLoading)
        UObject::ProcessAsyncLoading(1, 0.02f);

    if (!world->IsPaused() && !IsServerConnectionPending(world))
        TickGroups(world, deltaSeconds, tickType);
    else if (world->IsPaused())
        TickPaused(world, deltaSeconds, tickType);
    TickTickables(deltaSeconds, world->IsPaused());
#if defined(__vita__)
    MakeOwedPoses();
    ReportPoseBatches();
#endif

    {
        CENSUS_SCOPE("game/actors", "all actors looked at for components to update");
        STAGE_SCOPE("tick: components updated at the end");
        for (FDynamicActorIterator it; it; ++it)
            if (!IsGoingAway(*it) && !(it->ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject)))
                it->UpdateComponents(0);
#if defined(__vita__)
        FollowBones();
#endif
    }

    if (!world->IsPaused()) {
        if (GIsGame && GWorld->GetWorldInfo()->NetMode != NM_Client) {
            STAGE_SCOPE("tick: streaming volumes");
            world->UpdateStreamingVolumes();
        }
        STAGE_SCOPE("tick: cameras");
        for (AController* controller = world->GetWorldInfo()->ControllerList; controller; controller = controller->NextController) {
            APlayerController* const player = controller->GetAPlayerController();
            if (player && player->PlayerCamera)
                player->PlayerCamera->eventUpdateCamera(deltaSeconds);
        }
    }
    GParticleDataManager.Update();

    if (world->NetDriver) {
        if (UNetConnection* const server = world->NetDriver->ServerConnection) {
            while (server->PendingPackageInfos.Num() > 0 && world->VerifyPackageInfo(server->PendingPackageInfos(0)))
                server->PendingPackageInfos.Remove(0);
        } else {
            world->TickNetServer(deltaSeconds);
        }
        world->NetDriver->TickFlush();
    }

    TArray<FString>& commands = world->GetWorldInfo()->DeferredExecs;
    if (commands.Num() > 0) {
        for (INT i = 0; i < commands.Num(); i++)
            GEngine->DeferredCommands.AddItem(commands(i));
        commands.Empty();
    }

#if defined(__vita__)
    {
        STAGE_SCOPE("tick: poses sent at the end");
        SendPoses();
    }
#endif
#if defined(__vita__)
    ReportWorldCounts(world);
#endif
    if (StepsRBPhysAcrossFrames() && !world->IsPaused() && !IsServerConnectionPending(world)) {
        STAGE_SCOPE("tick: physics step begun");
        StartWorldRBPhysFrameAcross(world, worldInfo->bPlayersOnly ? 0.f : deltaSeconds);
    }
    ReportTickTimes();
    world->InTick = 0;
    world->Ticked = !world->Ticked;
    mark.Pop();
    engineMark.Pop();
    GCallbackEvent->Send(CALLBACK_WorldTickFinished);

    if (world->PersistentLevel->Actors.Num() && world->GetWorldInfo()->bBegunPlay) {
        world->TimeSinceGarbageCollection += deltaSeconds;
        const FLOAT interval = GEngine->TimeBetweenPurgingPendingKillObjects;
        const UBOOL bMoment = IsMomentForGarbage(world, deltaSeconds, interval);
        if (!UObject::GObjIncrementalPurgeIsInProgress && !UObject::GObjPurgeIsRequired && world->TimeSinceGarbageCollection > interval && interval > 0.f && bMoment)
            world->CollectGarbageAndPurgeActors();
        else {
            STAGE_SCOPE("game: garbage purged in slices");
            UObject::IncrementalPurgeGarbage(1);
        }
    }
}
