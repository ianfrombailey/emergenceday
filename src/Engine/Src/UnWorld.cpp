// how a world is made, started and taken down, and the change to another world with the players kept.
#include "PortCensus.h"
#include "EngineNames.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnInit.h"
#include "UnLinker.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOctree.h"
#include "UnPaths.h"
#include "UnScene.h"
#include "UnScript.h"
#include "UnPhysicsScene.h"
#include "UnWorld.h"
#include "UnStatChart.h"

#include <algorithm>
#include <cmath>

void FlushRenderingCommands();                                  // 824453f8
FPrimitiveHashBase* CreatePrimitiveHash();                      // 8256bb10
FSceneInterface* AllocateScene(UWorld* world);                  // 82547570

extern FString DefaultTransitionMap; // 82c0cae4
extern UBOOL GViewportNeedsRedraw;   // 82bfa0d4
UBOOL GIsInSeamlessTravel = 0;       // 82c0c8f8

namespace {

constexpr INT MaxPlayersForFullRate = 16;
constexpr INT RateForManyPlayers = 10000;
constexpr INT MinInternetRate = 2500;
constexpr INT EngineVersionNumber = 2451;
constexpr INT MinNetVersionNumber = 2327;

// 8237a288: the objects no longer know a node, the children go away
void EmptyObjectTree(FNavigationOctreeNode* node)
{
    for (INT i = 0; i < node->Objects.Num(); i++)
        node->Objects(i)->OctreeNode = nullptr;
    node->Objects.Empty();
    if (node->Children) {
        for (INT i = 7; i >= 0; i--)
            EmptyObjectTree(&node->Children[i]);
        delete[] node->Children;
        node->Children = nullptr;
    }
}

FName OutermostName(const UObject* object) { return object->GetOutermost()->GetFName(); }

UPackage* FindPackage(const TCHAR* packageName) // 822b3a80
{
    UObject* outer = nullptr;
    FString name(packageName);
    UObject::ResolveName(outer, name, 1, 0);
    if (!appStricmp(*name, TEXT("None")))
        return nullptr;
    return static_cast<UPackage*>(UObject::StaticFindObject(UPackage::StaticClass(), outer, *name));
}

// calls an event of the script with its parameters
template <class T>
void CallEvent(UObject* object, const TCHAR* name, T& parms)
{
    object->ProcessEvent(object->FindFunctionChecked(FName(name)), &parms);
}

void DetachIfAny(UActorComponent* component)
{
    if (component)
        component->ConditionalDetach();
}

// every option of the address with its question mark in front
FString OptionsOf(const FURL& url)
{
    FString options;
    for (INT i = 0; i < url.Op.Num(); i++)
        options = options + TEXT("?") + url.Op(i);
    return options;
}

} // namespace

// 8237a0c0
UClass* AGameInfo::CallSetGameType(const FString& mapName, const FString& options)
{
    struct {
        FString MapName;
        FString Options;
        UClass* ReturnValue = nullptr;
    } parms;
    parms.MapName = mapName;
    parms.Options = options;
    CallEvent(this, TEXT("SetGameType"), parms);
    return parms.ReturnValue;
}

// 82379fd8
void AGameInfo::CallInitGame(const FString& options, FString& error)
{
    struct {
        FString Options;
        FString ErrorMessage;
    } parms;
    parms.Options = options;
    parms.ErrorMessage = error;
    CallEvent(this, TEXT("InitGame"), parms);
    error = parms.ErrorMessage;
}

// 82373430: gives the world its search trees and its scene
void UWorld::Init()
{
    UWorld* const world = GWorld;
    if (world->PersistentLevel->Outer != world)
        world->PersistentLevel->Rename(*world->PersistentLevel->GetName(), world);
    world->Hash = CreatePrimitiveHash();
    world->NavigationOctree = new FNavigationOctree;
    world->NavigationOctree->RootNode = new FNavigationOctreeNode;
    world->Scene = AllocateScene(world);
    if (!world->DecalManager) {
        world->DecalManager = static_cast<UDecalManager*>(StaticConstructObject(UDecalManager::StaticClass(), world));
        world->DecalManager->Init();
    }
    world->URL = world->PersistentLevel->URL;
    world->CurrentLevel = world->PersistentLevel;
    world->Levels.Empty(1);
    world->Levels.AddItem(world->PersistentLevel);

    AWorldInfo* const info = world->GetWorldInfo();
    for (INT i = 0; i < world->PersistentLevel->Actors.Num(); i++) {
        AActor* const actor = world->PersistentLevel->Actors(i);
        if (!actor)
            continue;
        actor->WorldInfo = info;
        actor->SetZone(0, 1);
    }
    world->bIsInitialized = 1;
}

// 823732e8
void UWorld::FinishDestroy()
{
    if (bIsInitialized) {
        delete Hash;
        Hash = nullptr;
        if (NavigationOctree) {
            if (NavigationOctree->RootNode) {
                EmptyObjectTree(NavigationOctree->RootNode);
                delete NavigationOctree->RootNode;
            }
            delete NavigationOctree;
        }
        NavigationOctree = nullptr;
        static_cast<FSceneInterface*>(Scene)->Release();
        Scene = nullptr;
    }
    Super::FinishDestroy();
}

// 82373c88
void UWorld::NotifyProgress(const TCHAR* title, const TCHAR* message, FLOAT seconds) { GEngine->SetProgress(title, message, seconds); }

// the level is saved with its components. they are taken out again when they were not there before
UBOOL UWorld::PreSaveRoot(const TCHAR*)
{
    const UBOOL needsCleanup = !PersistentLevel->bAreComponentsUpdated;
    PersistentLevel->IncrementalUpdateComponents(0);
    return needsCleanup;
}
UBOOL UWorld::IsCurrentWorld() const { return this == GWorld; }

// 82373738: an empty world in place of the one that is there
void UWorld::CreateNew()
{
    if (GWorld) {
        GWorld->FlushLevelStreaming(nullptr, 1);
        GWorld->TermWorldRBPhys();
        GWorld->CleanupWorld(1);
        GWorld->ObjectFlags &= ~RF_RootSet;
        GWorld = nullptr;
    }
    UPackage* const package = CreatePackage(nullptr, nullptr);
    GWorld = static_cast<UWorld*>(StaticConstructObject(UWorld::StaticClass(), package, FName(TEXT("TheWorld"))));
    GWorld->ObjectFlags |= RF_Transactional;
    GWorld->PersistentLevel = static_cast<ULevel*>(StaticConstructObject(ULevel::StaticClass(), GWorld, FName(TEXT("PersistentLevel"))));
    GWorld->PersistentLevel->Model = static_cast<UModel*>(StaticConstructObject(UModel::StaticClass(), GWorld->PersistentLevel));
    GWorld->PersistentLevel->Model->RootOutside = 1;
    GWorld->PersistentLevel->Model->EmptyModel(1, 1);
    GWorld->PersistentLevel->ObjectFlags |= RF_Transactional;
    GWorld->PersistentLevel->Model->ObjectFlags |= RF_Transactional;
    GWorld->CurrentLevel = GWorld->PersistentLevel;

    // the map can want a class of its own that comes from the package of the engine's
    UClass* const infoClass = static_cast<UClass*>(
        StaticLoadObject(UClass::StaticClass(), AWorldInfo::StaticClass()->Outer, TEXT("WorldInfo")));
    GWorld->SpawnActor(infoClass, NAME_None, FVector{}, FRotator{});
    GWorld->Init();
    GWorld->UpdateComponents(0);
    GWorld->ObjectFlags |= RF_RootSet;
}

// 82373ca0
void UWorld::UpdateComponents(UBOOL bCurrentLevelOnly)
{
    CENSUS_SCOPE("game/actors", "components of the world updated");
    for (ULineBatchComponent** batcher : {&LineBatcher, &PersistentLineBatcher}) {
        if (!*batcher)
            *batcher = static_cast<ULineBatchComponent*>(StaticConstructObject(ULineBatchComponent::StaticClass(), GObjTransientPkg));
        (*batcher)->ConditionalDetach();
        (*batcher)->ConditionalAttach(Scene, nullptr, MatrixIdentity);
    }
    if (bCurrentLevelOnly) {
        CurrentLevel->IncrementalUpdateComponents(0);
        return;
    }
    for (INT i = 0; i < Levels.Num(); i++)
        Levels(i)->IncrementalUpdateComponents(0);
}

// 823759a8
UBOOL UWorld::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    UWorld* const world = GWorld;
    if (world->NetDriver && world->NetDriver->Exec(cmd, ar))
        return 1;
    if (ParseCommand(&cmd, TEXT("SHOWEXTENTLINECHECK"))) {
        world->bShowExtentLineChecks = !world->bShowExtentLineChecks;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SHOWLINECHECK"))) {
        world->bShowLineChecks = !world->bShowLineChecks;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SHOWPOINTCHECK"))) {
        world->bShowPointChecks = !world->bShowPointChecks;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("FLUSHPERSISTENTDEBUGLINES"))) {
        world->PersistentLineBatcher->BatchedLines.Empty();
        return 1;
    }
    return world->Hash->Exec(cmd, ar) || world->NavigationOctree->Exec(cmd, ar) || ExecRBCommands(cmd, ar);
}

// 82375b40: makes the rules of the game. a client gets none
void UWorld::SetGameInfo(const FURL& url)
{
    UWorld* const world = GWorld;
    AWorldInfo* const info = world->GetWorldInfo();
    if ((world->NetDriver && world->NetDriver->ServerConnection) || info->Game)
        return;

    TCHAR gameName[256] = {};
    for (INT i = 0; i < url.Op.Num(); i++)
        Parse(*url.Op(i), TEXT("GAME="), gameName, 256);
    const auto loadClass = [](const TCHAR* name) {
        return static_cast<UClass*>(StaticLoadClass(AGameInfo::StaticClass(), nullptr, name));
    };
    UClass* gameClass = gameName[0] ? loadClass(gameName) : nullptr;
    if (!gameClass)
        gameClass = loadClass(GEngine->Client ? TEXT("game-ini:Engine.GameInfo.DefaultGame") : TEXT("game-ini:Engine.GameInfo.DefaultServerGame"));
    if (!gameClass)
        gameClass = AGameInfo::StaticClass();
    else
        gameClass = static_cast<AGameInfo*>(gameClass->GetDefaultObject())->CallSetGameType(url.Map, OptionsOf(url));
    info->Game = static_cast<AGameInfo*>(world->SpawnActor(gameClass, NAME_None, FVector{}, FRotator{}));
}

// 82376b90
FLOAT UWorld::GetRBGravityZ() const
{
    AWorldInfo* const info = GWorld->GetWorldInfo();
    return info->GetGravityZ() * info->RBPhysicsGravityScaling;
}

// 82375e40: starts the game in the levels that are there
void UWorld::BeginPlay(const FURL& url, UBOOL bResetTime)
{
    UWorld* const world = GWorld;
    AWorldInfo* const info = world->GetWorldInfo();
    const FString options = OptionsOf(url);
    FString error;
    if (!GetURLOption(url, TEXT("load"), nullptr))
        world->URL = url;
    info->EngineVersion = Printf(TEXT("%i"), EngineVersionNumber);
    info->MinNetVersion = Printf(TEXT("%i"), MinNetVersionNumber);
    info->ComputerName = TEXT("Xenon");

    world->UpdateComponents(1);
    if (GStatChart)
        GStatChart->Reset();
    for (INT i = 0; i < world->Levels.Num(); i++) {
        world->Levels(i)->iFirstDynamicActor = 0;
        world->Levels(i)->iFirstNetRelevantActor = 0;
    }

    if (!world->RBPhysScene)
        world->RBPhysScene = CreateRBPhysScene(MakeVector(0.f, 0.f, world->GetRBGravityZ()));
    world->PersistentLevel->InitLevelRBPhys();
    world->PersistentLevel->IncrementalInitActorsRBPhys(0);

    ULevel* const level = world->PersistentLevel;
    if (!level->Actors.Num() || !world->GetWorldInfo()->bBegunPlay) {
        if (bResetTime) {
            world->GetWorldInfo()->TimeSeconds = 0.f;
            world->GetWorldInfo()->RealTimeSeconds = 0.f;
        }
        world->GetWorldInfo()->GetDefaultPhysicsVolume()->bNoDelete = 1;
        level->InitializeActors();
        info->bBegunPlay = 1;
        info->bStartup = 1;
        if (info->Game && !info->Game->bScriptInitialized)
            info->Game->CallInitGame(options, error);
        level->RouteBeginPlay();
        ULevel* const current = world->CurrentLevel;
        if (current->GameSequences.Num() && current->GameSequences(0))
            current->GameSequences(0)->BeginPlay();
        info->bStartup = 0;
    }
    for (INT i = 0; i < world->Levels.Num(); i++)
        world->Levels(i)->SortActorList();
}

// 824816a8: takes the bodies of all levels out of the physics scene and the scene away
void UWorld::TermWorldRBPhys()
{
    UWorld* const world = GWorld;
    if (!world->RBPhysScene)
        return;
    for (FObjectIterator it(ULevel::StaticClass()); it; ++it) {
        if (it->HasAnyFlags(RF_ClassDefaultObject))
            continue;
        ULevel* const level = static_cast<ULevel*>(*it);
        for (INT i = 0; i < level->Actors.Num(); i++)
            if (level->Actors(i))
                level->Actors(i)->TermRBPhys(world->RBPhysScene);
        level->TermLevelRBPhys(world->RBPhysScene);
    }
    for (FObjectIterator it(UPrimitiveComponent::StaticClass()); it; ++it)
        if (!it->HasAnyFlags(RF_ClassDefaultObject))
            static_cast<UPrimitiveComponent*>(*it)->TermComponentRBPhys(world->RBPhysScene);
    DestroyRBPhysScene(world->RBPhysScene);
    world->RBPhysScene = nullptr;
}

// 82376468
void UWorld::CleanupWorld(UBOOL bSessionEnded)
{
    UWorld* const world = GWorld;
    if (bSessionEnded && GEngine && GEngine->GameViewport) {
        UObject* const viewport = GEngine->GameViewport;
        viewport->ProcessEvent(viewport->FindFunctionChecked(FName(TEXT("GameSessionEnded"))), nullptr);
    }
    for (INT i = 0; i < world->Levels.Num(); i++)
        world->Levels(i)->ClearComponents();
    DetachIfAny(world->LineBatcher);
    DetachIfAny(world->PersistentLineBatcher);
    if (FNavigationOctree* const octree = world->NavigationOctree) {
        if (octree->RootNode) {
            EmptyObjectTree(octree->RootNode);
            delete octree->RootNode;
        }
        octree->RootNode = new FNavigationOctreeNode;
    }
}

// 82376be8: a player that comes while the map changes has to wait
INT UWorld::NotifyAcceptingConnection()
{
    if (NetDriver->ServerConnection)
        return 0;
    return appStricmp(*GetWorldInfo()->NextURL, TEXT("")) ? 2 : 1;
}

// 8243bed0: names the packages of the server and the ways to get one that is missing
static void SendPackageMap(UNetConnection* connection)
{
    for (INT i = 0; i < connection->PackageMap->List.Num(); i++)
        connection->SendPackageInfo(connection->PackageMap->List(i));
    const TArray<FString>& managers = connection->Driver->DownloadManagers;
    for (INT i = 0; i < managers.Num(); i++) {
        UClass* const c = StaticLoadClass(UDownload::StaticClass(), nullptr, *managers(i));
        if (!c)
            continue;
        const UDownload* const defaults = static_cast<UDownload*>(c->GetDefaultObject());
        if (defaults->DownloadParams.Len())
            connection->Logf(TEXT("DLMGR CLASS=%s PARAMS=%s COMPRESSION=%d"), *c->GetPathName(), *defaults->DownloadParams, defaults->UseCompression);
    }
}

// 82376cc8: tells a client which packages and which map to load
void UWorld::WelcomePlayer(UNetConnection* connection)
{
    connection->PackageMap->Copy(connection->Driver->MasterMap);
    SendPackageMap(connection);
    const FString levelName = CurrentLevel ? CurrentLevel->GetOutermost()->GetName() : FString(TEXT("None"));
    connection->ClientWorldPackageName = OutermostName(this);
    connection->Logf(TEXT("WELCOME LEVEL=%s"), *levelName);
    connection->FlushNet();
    connection->bWelcomed = 1;
}

namespace {

void LoadPackageInBackground(const FString& name)
{
    UObject::LoadPackageAsync(name, nullptr, nullptr);
}

// starts to load a package of the server and the one with its texts. false when there is no such file
UBOOL LoadServerPackage(const FString& name, const FGuid* guid)
{
    FString file;
    if (!GPackageFileCache->FindPackageFile(*name, guid, file, nullptr))
        return 0;
    const FString localized = name + TEXT("_LOC");
    if (GPackageFileCache->FindPackageFile(*localized, nullptr, file, nullptr))
        LoadPackageInBackground(localized);
    LoadPackageInBackground(name);
    return 1;
}

void FailConnection(UWorld* world, const FString& message)
{
    constexpr FLOAT MessageSeconds = 4.f;
    GEngine->SetClientTravel(TEXT("?failed"), 0);
    GEngine->SetProgress(*message, TEXT(""), MessageSeconds);
    world->NetDriver->ServerConnection->Close();
}

} // namespace

// 82376e68: compares a package of the server with the one here. 0 while it is still being loaded
UBOOL UWorld::VerifyPackageInfo(FPackageInfo& info)
{
    const FString name = info.PackageName.ToString();
    UPackage* const package = FindPackage(*name);
    info.Parent = package;
    UNetConnection* const server = NetDriver->ServerConnection;
    if (!package) {
        if (IsAsyncLoading())
            return 0;
        if (info.FileSize > 0 && LoadServerPackage(name, &info.Guid))
            return 0;
        if (info.ForcedExportBasePackageName != NAME_None && LoadServerPackage(info.ForcedExportBasePackageName.ToString(), nullptr))
            return 0;
        FailConnection(this, Printf(TEXT("Failed to find required package '%s'"), *name));
    } else if (package->Guid.A == info.Guid.A && package->Guid.B == info.Guid.B && package->Guid.C == info.Guid.C
        && package->Guid.D == info.Guid.D) {
        info.LocalGeneration = package->GenerationNetObjectCount.Num();
        const FString guid = Printf(TEXT("%08X%08X%08X%08X"), package->Guid.A, package->Guid.B, package->Guid.C, package->Guid.D);
        server->Logf(TEXT("HAVE GUID=%s GEN=%i"), *guid, info.LocalGeneration);
    } else {
        FailConnection(this, Printf(TEXT("Package '%s' version mismatch"), *info.Parent->GetName()));
    }
    NetDriver->ServerConnection->PackageMap->AddPackageInfo(info);
    return 1;
}

// 82378190: opens the world for other players
UBOOL UWorld::Listen(FURL url, FString& error)
{
    UWorld* const world = GWorld;
    if (world->NetDriver) {
        error = LocalizeError(TEXT("NetAlready"), TEXT("Engine"));
        return 0;
    }
    UClass* const driverClass = static_cast<UClass*>(
        StaticLoadClass(UNetDriver::StaticClass(), nullptr, TEXT("engine-ini:Engine.Engine.NetworkDevice")));
    world->NetDriver = static_cast<UNetDriver*>(StaticConstructObject(driverClass, GObjTransientPkg));
    if (!world->NetDriver->InitListen(world, url, error)) {
        world->NetDriver = nullptr;
        return 0;
    }

    static const UBOOL isLanPlay = ParseParam(GCmdLine, TEXT("lanplay"));
    UNetDriver* const driver = world->NetDriver;
    if (!isLanPlay && driver->MaxInternetClientRate < driver->MaxClientRate && driver->MaxInternetClientRate > MinInternetRate)
        driver->MaxClientRate = driver->MaxInternetClientRate;
    AWorldInfo* const info = world->GetWorldInfo();
    if (info->Game && info->Game->MaxPlayers > MaxPlayersForFullRate)
        driver->MaxClientRate = std::min(driver->MaxClientRate, RateForManyPlayers);

    if (!GUseSeekFreePackageMap) {
        driver->MasterMap->AddNetPackages();
        GNetObjectNotify = driver;
    }
    GEngine->SpawnServerActors();
    info->NetMode = GEngine->Client ? NM_ListenServer : NM_DedicatedServer;
    info->NextSwitchCountdown = driver->ServerTravelPause;
    return 1;
}

namespace {

// the change to another world while the connections stay. first to a small map between, then to the wanted one.
struct FSeamlessTravel {
    FURL PendingURL;               // 82c0c8fc
    UBOOL bSwitchedToDefaultMap = 0; // 82c0c940
    UObject* LoadedPackage = nullptr; // 82c0c944
};
FSeamlessTravel GSeamlessTravel;

// 82378468
void TravelPackageLoaded(UObject* package, void*)
{
    if (GIsInSeamlessTravel)
        GSeamlessTravel.LoadedPackage = package;
}

template <class F>
void ForEachLocalPlayer(F function)
{
    if (!GEngine)
        return;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
        if (GEngine->GamePlayers(i) && GEngine->GamePlayers(i)->Actor)
            function(GEngine->GamePlayers(i)->Actor);
}

// what the script wants to take along
void AddTravellingActors(UObject* object, TArray<AActor*>& actors)
{
    struct {
        BITFIELD bToEntry : 1;
        TArray<AActor*> ActorList;
    } parms = {};
    parms.bToEntry = !GSeamlessTravel.bSwitchedToDefaultMap;
    parms.ActorList = actors;
    CallEvent(object, TEXT("GetSeamlessTravelActorList"), parms);
    actors = parms.ActorList;
}

void MoveActorToWorld(AActor* actor, UWorld* world, AWorldInfo* info)
{
    actor->ObjectFlags &= ~RF_Marked;
    actor->Rename(nullptr, world->PersistentLevel);
    actor->WorldInfo = info;
    if (AController* const controller = actor->GetAController()) {
        controller->NextController = world->GetWorldInfo()->ControllerList;
        world->GetWorldInfo()->ControllerList = controller;
    } else if (APawn* const pawn = actor->GetAPawn()) {
        world->AddPawn(pawn);
    }
    world->PersistentLevel->Actors.AddItem(actor);
}

void ThrowActorAway(AActor* actor)
{
    actor->ObjectFlags &= ~RF_Marked;
    actor->ObjectFlags |= RF_PendingKill;
    actor->MarkComponentsAsPendingKill();
    UNetDriver* const driver = GWorld->NetDriver;
    if (!driver)
        return;
    driver->NotifyActorDestroyed(actor);
    if (UNetConnection* const server = driver->ServerConnection) {
        if (UActorChannel* const channel = server->ActorChannels.FindRef(actor)) {
            server->ActorChannels.Remove(actor);
            channel->Actor = nullptr;
            channel->Broken = 1;
        }
    }
}

} // namespace

void CancelSeamlessTravel()
{
    GSeamlessTravel.LoadedPackage = nullptr;
    GIsInSeamlessTravel = 0;
}

// 82378480: false when there is no such map or a change is going on
UBOOL StartSeamlessTravel(const FURL& url)
{
    FString file;
    if (!GPackageFileCache->FindPackageFile(*url.Map, nullptr, file, nullptr) || GIsInSeamlessTravel)
        return 0;
    GSeamlessTravel.PendingURL = url;
    GSeamlessTravel.bSwitchedToDefaultMap = 0;
    GSeamlessTravel.LoadedPackage = nullptr;
    GIsInSeamlessTravel = 1;
    const FString transition = BaseNameOf(DefaultTransitionMap);
    // the map between is where the players already are
    if (FName(*transition) == OutermostName(GWorld)) {
        GSeamlessTravel.bSwitchedToDefaultMap = 1;
        UObject::LoadPackageAsync(GSeamlessTravel.PendingURL.Map, TravelPackageLoaded, nullptr);
    } else {
        UObject::LoadPackageAsync(transition, TravelPackageLoaded, nullptr);
    }
    return 1;
}

// 82378650: puts the loaded world in the place of the old one
void TickSeamlessTravel()
{
    constexpr FLOAT SecondsForLoading = 0.003f;
    if (GIsInSeamlessTravel)
        UObject::ProcessAsyncLoading(1, SecondsForLoading);
    if (!GSeamlessTravel.LoadedPackage)
        return;
    UWorld* const world = static_cast<UWorld*>(UObject::StaticFindObjectFast(
        UWorld::StaticClass(), GSeamlessTravel.LoadedPackage, NAME_TheWorld, 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading));
    if (!world || !world->PersistentLevel) {
        GSeamlessTravel.LoadedPackage = nullptr;
        GIsInSeamlessTravel = 0;
        return;
    }

    const UBOOL isFinalMap = GSeamlessTravel.bSwitchedToDefaultMap;
    AWorldInfo* const info = world->GetWorldInfo();
    AWorldInfo* const oldInfo = GWorld->GetWorldInfo();
    for (INT i = 0; i < GWorld->PersistentLevel->GameSequences.Num(); i++)
        if (GWorld->PersistentLevel->GameSequences(i))
            GWorld->PersistentLevel->GameSequences(i)->CleanUp();
    GWorld->FlushLevelStreaming(nullptr, 1);
    GWorld->TermWorldRBPhys();
    GWorld->CleanupWorld(isFinalMap);
    GWorld->ObjectFlags &= ~RF_RootSet;
    if (GEngine->Client && GEngine->Client->GetAudioDevice())
        GEngine->Client->GetAudioDevice()->StopAllSounds(0);

    // the marked actors go along
    if (!isFinalMap && oldInfo->Game)
        oldInfo->Game->ObjectFlags |= RF_Marked;
    if (oldInfo->NetMode == NM_Client) {
        ForEachLocalPlayer([](APlayerController* player) { player->ObjectFlags |= RF_Marked; });
    } else {
        for (AController* controller = oldInfo->ControllerList; controller; controller = controller->NextController)
            if (controller->bIsPlayer || controller->GetAPlayerController())
                controller->ObjectFlags |= RF_Marked;
    }
    TArray<AActor*> kept;
    if (oldInfo->Game)
        AddTravellingActors(oldInfo->Game, kept);
    ForEachLocalPlayer([&](APlayerController* player) { AddTravellingActors(player, kept); });
    for (INT i = 0; i < kept.Num(); i++)
        if (kept(i))
            kept(i)->ObjectFlags |= RF_Marked;

    for (INT l = 0; l < GWorld->Levels.Num(); l++) {
        ULevel* const level = GWorld->Levels(l);
        // the world info of a streamed level is left out
        for (INT i = level == GWorld->PersistentLevel ? 0 : 1; i < level->Actors.Num(); i++) {
            AActor* const actor = level->Actors(i);
            if (!actor)
                continue;
            if (actor->Outer == GWorld->PersistentLevel && !actor->bStatic && !actor->bNoDelete
                && (actor->HasAnyFlags(RF_Marked) || actor->Role < ROLE_Authority)) {
                MoveActorToWorld(actor, world, info);
                level->Actors(i) = nullptr;
            } else {
                ThrowActorAway(actor);
            }
        }
    }
    for (FObjectIterator it; it; ++it)
        for (const UObject* outer = it->Outer; outer; outer = outer->Outer)
            if (outer == GWorld) {
                it->ObjectFlags |= RF_PendingKill;
                break;
            }

    world->NetDriver = GWorld->NetDriver;
    if (world->NetDriver)
        world->NetDriver->Notify = world;
    info->NetMode = GWorld->GetWorldInfo()->NetMode;
    info->Game = oldInfo->Game;
    info->GRI = oldInfo->GRI;
    info->TimeSeconds = oldInfo->TimeSeconds;
    info->RealTimeSeconds = oldInfo->RealTimeSeconds;
    world->ObjectFlags |= RF_RootSet;
    GWorld = world;
    world->Init();
    UObject::CollectGarbage(RF_Native, 1);
    FlushRenderingCommands();
    GViewportNeedsRedraw = 1;
    if (isFinalMap && info->NetMode != NM_Client)
        GWorld->SetGameInfo(GSeamlessTravel.PendingURL);
    GWorld->BeginPlay(GSeamlessTravel.PendingURL, 0);

    ForEachLocalPlayer([](APlayerController* player) {
        for (const TCHAR* const name : {TEXT("NotifyLoadedWorld"), TEXT("ServerNotifyLoadedWorld")}) {
            struct {
                FName WorldPackageName;
            } parms = {OutermostName(GWorld)};
            CallEvent(player, name, parms);
        }
    });

    GSeamlessTravel.LoadedPackage = nullptr;
    if (!isFinalMap) {
        GSeamlessTravel.bSwitchedToDefaultMap = 1;
        UObject::LoadPackageAsync(GSeamlessTravel.PendingURL.Map, TravelPackageLoaded, nullptr);
        return;
    }
    if (UGameEngine* const engine = Cast<UGameEngine>(GEngine))
        engine->LastURL = GSeamlessTravel.PendingURL;
    if (info->Game)
        info->Game->ProcessEvent(info->Game->FindFunctionChecked(FName(TEXT("PostSeamlessTravel"))), nullptr);
    GIsInSeamlessTravel = 0;
}

// 82379cf0: the map the travel goes to, empty when there is none
FString GetSeamlessTravelMapName() { return GIsInSeamlessTravel ? BaseNameOf(GSeamlessTravel.PendingURL.Map) : FString(TEXT("")); }

// 822996a0
void AWorldInfo::execIsInSeamlessTravel(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GIsInSeamlessTravel;
}

// 82298df0
void AWorldInfo::execSetLevelRBGravity(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newGravity);
    P_FINISH;
    if (!GWorld->RBPhysScene)
        return;
    const NxVec3 gravity = U2NPosition(newGravity);
    for (INT i = 0; i < PHYS_SCENE_Count; i++)
        if (NxScene* const scene = FindNxScene(GWorld->RBPhysScene->SceneIndex, i))
            scene->setGravity(gravity);
}
