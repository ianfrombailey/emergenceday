// the script action that spawns enemies in waves: which places it takes, how many live at once, and what each
// new pawn is told.
#include <algorithm>
#include <cmath>

#include "EngineNames.h"
#include "UnActorIterator.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevices.h"
#include "UnScript.h"
#include "UnMemStack.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

namespace {

constexpr INT ResolvedClassesVersion = 0x10e;
constexpr DWORD TraceSpawnSpot = 0x209f;
constexpr FLOAT RetryDelay = 0.25f;

// event log: what stood on the last place a factory was refused, and how often a factory may say so
FName GLastInTheWay; // (a name: the actor can be collected before the line is written)
DOUBLE GNextWaitLine;
constexpr INT MaxVariablesPerLink = 255;
constexpr INT NoSlot = -1;

enum { INPUT_Start, INPUT_Stop, INPUT_KillAll };
enum { OUTPUT_AllSpawned, OUTPUT_AllDead, OUTPUT_SpawnersDisabled, OUTPUT_Spawned, OUTPUT_DeadCount };
enum { ASSIGN_InOrder, ASSIGN_Random };

void SendEvent(UObject* object, const TCHAR* name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(FName(name)), parms); }

// 821ffc00
void SetTether(AWarAI_Drone* drone, AActor* tether, UBOOL bInterruptable)
{
    struct {
        AActor* Tether;
        BITFIELD bInterruptable;
    } parms = { tether, bInterruptable ? 1u : 0u };
    SendEvent(drone, TEXT("SpawnerSetTether"), &parms);
}

// 821ffc70
void SetSquadName(AWarAI_Drone* drone, const FAISpawnInfo& set)
{
    struct {
        FName SquadName;
        BITFIELD bLeader;
    } parms = { set.SquadName, set.bSquadLeader };
    SendEvent(drone, TEXT("SetSquadName"), &parms);
}

// 821fd3d8
UBOOL GetSpawnSlot(AWarSpawner* spawner, INT& slot, FVector& location, FRotator& rotation)
{
    struct {
        INT SlotIdx;
        FVector SpawnLocation;
        FRotator SpawnRotation;
        BITFIELD ReturnValue;
    } parms = { slot, location, rotation, 0 };
    SendEvent(spawner, TEXT("GetSpawnSlot"), &parms);
    slot = parms.SlotIdx;
    location = parms.SpawnLocation;
    rotation = parms.SpawnRotation;
    return parms.ReturnValue != 0;
}

UObject* FindClass(const FName& name) { return UObject::StaticFindObject(UClass::StaticClass(), reinterpret_cast<UObject*>(-1), *name.ToString()); }

UBOOL IsUsed(const TArray<INT>& used, INT index) { return used.FindItem(index) != -1; }

// all spawned pawns that are gone count as dead
void CountDead(USeqAct_AIFactory* factory, FAISpawnInfo& set, UBOOL bCheckDeleted)
{
    for (INT i = 0; i < set.WatchList.Num(); i++) {
        const AWarPawn* const pawn = set.WatchList(i);
        if (pawn && !(bCheckDeleted && pawn->bDeleteMe) && pawn->Health >= 1)
            continue;
        factory->DeadCount++;
        set.WatchList.Remove(i--);
    }
}

UBOOL IsSpawnedOut(const FAISpawnInfo& set) { return set.SpawnTotal <= set.CurrentSpawns.Num() + set.SpawnedCount; }

AWarPawn* FindPawnOfClass(const UClass* pawnClass)
{
    for (FDynamicActorIterator it; it; ++it) {
        AWarPawn* const pawn = Cast<AWarPawn>(*it);
        if (pawn && pawn->IsA(const_cast<UClass*>(pawnClass)))
            return pawn;
    }
    return nullptr;
}

INT NextIndex(INT index, INT count) { return static_cast<INT>(static_cast<DWORD>(index + 1) % static_cast<DWORD>(count)); }

AWarPC* FindLocalPlayer()
{
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        const ULocalPlayer* const player = GEngine->GamePlayers(i);
        if (player && player->Actor && player->Actor->IsLocalPlayerController())
            if (AWarPC* const controller = Cast<AWarPC>(player->Actor))
                return controller;
    }
    return nullptr;
}

AWarGameSP* GetCampaign() { return Cast<AWarGameSP>(GWorld->GetWorldInfo()->Game); }

UBOOL IsCoop()
{
    INT count = 0;
    for (const AController* c = GWorld->GetWorldInfo()->ControllerList; c; c = c->NextController)
        if (c->IsA(AWarPC::StaticClass()) && ++count > 1)
            return 1;
    return 0;
}

// types of pawns that are no longer there become the first one. 82201e28
void ReplaceOldTypes(USeqAct_AIFactory* factory)
{
    for (INT i = 0; i < factory->SpawnSets.Num(); i++) {
        BYTE& type = factory->SpawnSets(i).AIType;
        if (type == 13 || type == 14 || type == 15 || type == 19 || type == 20 || type == 22) {
            type = 0;
            factory->Modify(1);
        }
    }
}

// 82201af8
UBOOL HasUnresolvedClasses(const USeqAct_AIFactory* factory)
{
    for (INT i = 0; i < factory->SpawnSets.Num(); i++) {
        const FAISpawnInfo& set = factory->SpawnSets(i);
        if (!set.ControllerClass || !set.WarPawnClass || appStricmp(*set.WarPawnClass->GetName(), TEXT("Pawn_GeistWretch")) == 0
            || appStricmp(*set.WarPawnClass->GetName(), TEXT("Pawn_COGGear")) == 0)
            return 1;
    }
    return 0;
}

// 82201f10
void ResolveClasses(USeqAct_AIFactory* factory)
{
    for (INT i = 0; i < factory->SpawnSets.Num(); i++) {
        FAISpawnInfo& set = factory->SpawnSets(i);
        set.ControllerClass = static_cast<UClass*>(FindClass(factory->SpawnInfo(set.AIType).ControllerClassName));
        set.WarPawnClass = static_cast<UClass*>(FindClass(factory->SpawnInfo(set.AIType).PawnClassName));
        set.LoadoutClasses.Empty();
        for (INT j = 0; j < set.WeaponLoadOut.Num(); j++)
            if (UObject* const weapon = FindClass(factory->InventoryTypeNames(set.WeaponLoadOut(j))))
                set.LoadoutClasses.AddItem(static_cast<UClass*>(weapon));
    }
}

// 822033f0
void ResetSets(USeqAct_AIFactory* factory)
{
    const UBOOL bCoop = IsCoop();
    for (INT i = 0; i < factory->SpawnSets.Num(); i++) {
        FAISpawnInfo& set = factory->SpawnSets(i);
        set.CurrentDelay = 0.f;
        set.CurrentSpawns.Empty();
        set.WatchList.Empty();
        if (set.MaxAlive < 1)
            set.MaxAlive = set.SpawnTotal;
        set.SpawnedCount = set.bSpawnOnlyIfCoop && bCoop ? set.SpawnTotal : 0;
    }
}

// 822035c8: the next place that is free, from the given index on. a spawner decides on its own place.
AActor* FindSpawnPoint(USeqAct_AIFactory* factory, const FVector& extent, FVector& location, FRotator& rotation, AWarSpawner*& spawner, INT& slot, INT& index)
{
    TArray<AActor*>& points = factory->SpawnPoints;
    if (index >= points.Num())
        index = 0;
    if (index == 0 && factory->SpawnPointSelectionMethod == 0)
        for (INT i = 0; i < points.Num(); i++) {
            const INT other = static_cast<INT>(static_cast<DWORD>(appRand()) % static_cast<DWORD>(points.Num() - i)) + i;
            if (other != i)
                std::swap(points(other), points(i));
        }
    while (index < points.Num()) {
        AActor* const point = points(index);
        UBOOL bFound = 0;
        if (point) {
            spawner = Cast<AWarSpawner>(point);
            if (spawner) {
                bFound = GetSpawnSlot(spawner, slot, location, rotation);
                if (!bFound) {
                    spawner = nullptr;
                    slot = NoSlot;
                }
            } else {
                location = point->Location;
                rotation = point->Rotation;
                bFound = factory->CanSpawnAtLocation(location, extent, point);
            }
        }
        index++;
        if (bFound)
            return point;
    }
    spawner = nullptr;
    return nullptr;
}

// a pawn that has come out of its hole gets its orders and is handed to the script
void ReleasePawn(USeqAct_AIFactory* factory, FAISpawnInfo& set, AWarPawn* pawn)
{
    if (AWarAI_Drone* const drone = Cast<AWarAI_Drone>(pawn->Controller)) {
        const INT numTargets = factory->MoveTargets.Num();
        if (numTargets > 0) {
            if (factory->MoveAssignment == ASSIGN_Random)
                factory->MoveTargetIdx = static_cast<INT>(static_cast<DWORD>(appRand()) % static_cast<DWORD>(numTargets));
            if (factory->MoveTargetIdx >= 0 && factory->MoveTargetIdx < numTargets) {
                SetTether(drone, factory->MoveTargets(factory->MoveTargetIdx), factory->bMoveInterruptable);
                if (factory->MoveAssignment == ASSIGN_InOrder)
                    factory->MoveTargetIdx = NextIndex(factory->MoveTargetIdx, numTargets);
            }
        }
        if (set.bAutoAcquireEnemy)
            SendEvent(drone, TEXT("AutoAcquireEnemy"));
        if (set.bAutoNotifyEnemy)
            SendEvent(drone, TEXT("AutoNotifyEnemy"));
    }

    TArray<UObject**> variables;
    factory->GetObjectVars(variables, TEXT("Last Spawned"));
    if (set.SpawnedCount < set.VarLinkDescs.Num())
        factory->GetObjectVars(variables, *set.VarLinkDescs(set.SpawnedCount));
    for (INT i = 0; i < variables.Num(); i++)
        *variables(i) = pawn;
    if (set.SpawnedCount < set.OutLinkDescs.Num())
        for (INT i = 0; i < factory->OutputLinks.Num(); i++) {
            FSeqOpOutputLink& link = factory->OutputLinks(i);
            if (!link.bDisabled && appStricmp(*link.LinkDesc, *set.OutLinkDescs(set.SpawnedCount)) == 0)
                link.bHasImpulse = 1;
        }
    factory->OutputLinks(OUTPUT_Spawned).bHasImpulse = 1;
    set.SpawnedCount++;
}

void AssignCover(USeqAct_AIFactory* factory, AWarAI_Drone* drone)
{
    const INT numGroups = factory->CoverGroups.Num();
    if (numGroups <= 0)
        return;
    if (factory->CoverAssignment == ASSIGN_Random) {
        // the second way is not a random one here: the pawn may use all groups
        for (INT i = 0; i < numGroups; i++)
            if (factory->CoverGroups(i))
                drone->CoverGroupList.AddItem(factory->CoverGroups(i));
    } else if (factory->CoverAssignment == ASSIGN_InOrder && factory->CoverGroupIdx >= 0 && factory->CoverGroupIdx < numGroups) {
        drone->CoverGroupList.AddItem(factory->CoverGroups(factory->CoverGroupIdx));
        factory->CoverGroupIdx = NextIndex(factory->CoverGroupIdx, numGroups);
    }
}

void GiveController(USeqAct_AIFactory* factory, const FAISpawnInfo& set, AWarPawn* pawn, const FVector& location, const FRotator& rotation)
{
    AAIController* const controller = Cast<AAIController>(GWorld->SpawnActor(set.ControllerClass, FName(), location, rotation, nullptr, 1));
    if (!controller)
        return;
    INT team = factory->SpawnInfo(set.AIType).TeamIdx;
    SendEvent(controller, TEXT("SetTeam"), &team);
    controller->eventPossess(pawn, 0);
    if (AWarAI_Drone* const drone = Cast<AWarAI_Drone>(controller)) {
        SetSquadName(drone, set);
        AssignCover(factory, drone);
    }
}

void GiveWeapons(const FAISpawnInfo& set, AWarPawn* pawn)
{
    if (set.LoadoutClasses.Num() <= 0)
        return;
    if (set.bClearDefaultWeapons) {
        pawn->bAllowInventoryDrops = 0;
        SendEvent(pawn->InvManager, TEXT("DiscardInventory"));
        BITFIELD bChanged = 0;
        SendEvent(pawn, TEXT("RestoreAnimSetsToDefault"), &bChanged);
        if (bChanged && pawn->Mesh->Animations) {
            pawn->Mesh->TickTag++;
            pawn->Mesh->Animations->AnimSetsUpdated();
        }
    }
    for (INT i = 0; i < set.LoadoutClasses.Num(); i++) {
        struct {
            UClass* DesiredClass;
            BITFIELD bAllowSubclass;
            AInventory* ReturnValue;
        } find = { set.LoadoutClasses(i), 0, nullptr };
        SendEvent(pawn->InvManager, TEXT("FindInventoryType"), &find);
        if (find.ReturnValue)
            continue;
        struct {
            UClass* NewInvClass;
            UBOOL bDoNotActivate;
            AInventory* ReturnValue;
        } create = { set.LoadoutClasses(i), 0, nullptr };
        SendEvent(pawn, TEXT("CreateInventory"), &create);
    }
}

// wretches that come out of a wall start on it
void PutOnWall(AWarPawn* pawn, AActor* point)
{
    AWarWallPathNode* const node = Cast<AWarWallPathNode>(point);
    if (!node || !pawn->IsA(APawn_GeistWretch::StaticClass()))
        return;
    if (!node->Base)
        node->FindBase();
    FVector up = MakeVector(0.f, 0.f, 1.f);
    node->GetUpDir(up);
    pawn->SetPhysics(PHYS_Spider, node->Base, up);
    pawn->SetAnchor(node);
}

// gives 0 when the world has no room for the pawn
UBOOL SpawnPawn(USeqAct_AIFactory* factory, FAISpawnInfo& set, AActor* point, AWarSpawner* spawner, INT slot, const FVector& location, const FRotator& rotation)
{
    if (factory->SpawnInfo(set.AIType).bUnique)
        if (AWarPawn* const existing = FindPawnOfClass(set.WarPawnClass)) {
            set.CurrentSpawns.AddItem(existing);
            set.WatchList.AddItem(existing);
            return 1;
        }

    AWarPawn* const pawn = Cast<AWarPawn>(GWorld->SpawnActor(set.WarPawnClass, FName(), location, rotation, nullptr, 1));
    if (!pawn)
        return 0;
    set.CurrentSpawns.AddItem(pawn);
    pawn->bEnableEncroachCheckOnRagdoll = factory->bEnableEncroachCheckOnRagdoll;
    GiveController(factory, set, pawn, location, rotation);
    GiveWeapons(set, pawn);
    pawn->bAllowInventoryDrops = set.bAllowInventoryDrops;
    set.WatchList.AddItem(pawn);
    if (!spawner) {
        PutOnWall(pawn, point);
        return 1;
    }
    struct {
        AWarPawn* NewSpawn;
        INT SlotIdx;
    } parms = { pawn, slot };
    SendEvent(spawner, TEXT("HandleSpawn"), &parms);
    return 1;
}

// when the youngest of the pawns still coming out was made, for the event line below
static DOUBLE GNextStuckLine;
static FLOAT LastSpawnAt(const FAISpawnInfo& set)
{
    FLOAT last = -1000.f;
    for (INT i = 0; i < set.CurrentSpawns.Num(); i++)
        if (const AWarPawn* const pawn = set.CurrentSpawns(i))
            last = std::max(last, pawn->CreationTime);
    return last;
}

// port: to make a pawn takes a tenth of a second, and several factories that start together stopped the game for half a second. an
// enemy waits for the next tick when this one has made an enemy. not in a scene, whose script may want it at once
static FLOAT GEnemyMadeAt = -1.f;
static UBOOL IsEnemyInPlay(USeqAct_AIFactory* factory, const FAISpawnInfo& set)
{
    const AWarPC* const player = FindLocalPlayer();
    return player && player->Pawn && !player->bCinematicMode && !factory->SpawnInfo(set.AIType).bUnique && set.WarPawnClass
        && appStrnicmp(*set.WarPawnClass->GetName(), TEXT("Pawn_Geist"), 10) == 0;
}

// 82203798
void UpdateSpawning(USeqAct_AIFactory* factory, FLOAT deltaTime)
{
    INT pointIndex = 0;
    for (INT i = 0; i < factory->SpawnSets.Num(); i++) {
        FAISpawnInfo& set = factory->SpawnSets(i);
        for (INT j = 0; j < set.CurrentSpawns.Num(); j++) {
            AWarPawn* const pawn = set.CurrentSpawns(j);
            if (!pawn || pawn->bDeleteMe) {
                set.CurrentSpawns.Remove(j--);
            } else if (!pawn->bSpawning) {
                ReleasePawn(factory, set, pawn);
                set.CurrentSpawns.Remove(j--);
            }
        }
        // (a pawn that never finishes coming out of its hole keeps its place in the set, and the set waits for it for good)
        if (set.CurrentSpawns.Num() && GWorld->GetTimeSeconds() - LastSpawnAt(set) > 12.f && appSeconds() >= GNextStuckLine) {
            GNextStuckLine = appSeconds() + 10.;
            const AWarPawn* const stuck = set.CurrentSpawns(0);
            GLog->Logf(TEXT("factory: %s waits for %s to finish coming out: health %d, physics %d, at %d %d %d, drawn %d ms ago; %d of %d spawned"), *factory->GetName(),
                       *stuck->GetName(), stuck->Health, static_cast<INT>(stuck->Physics), static_cast<INT>(stuck->Location.X), static_cast<INT>(stuck->Location.Y),
                       static_cast<INT>(stuck->Location.Z), static_cast<INT>((GWorld->GetTimeSeconds() - stuck->LastRenderTime) * 1000.f), set.SpawnedCount, set.SpawnTotal);
        }
        if (IsSpawnedOut(set))
            continue;
        if (set.CurrentDelay > 0.f) {
            set.CurrentDelay -= deltaTime;
            continue;
        }
        CountDead(factory, set, 0);
        UBOOL bFailed = 0;
        const UBOOL bTakesTurns = IsEnemyInPlay(factory, set);
        while (!(bTakesTurns && GEnemyMadeAt == GWorld->GetTimeSeconds()) && set.WatchList.Num() < set.MaxAlive && !(set.CurrentDelay > 0.f) && !IsSpawnedOut(set) && !bFailed) {
            const FVector extent = static_cast<AActor*>(set.WarPawnClass->GetDefaultObject())->GetCylinderExtent();
            FVector location = {};
            FRotator rotation = {};
            AWarSpawner* spawner = nullptr;
            INT slot = NoSlot;
            AActor* const point = FindSpawnPoint(factory, extent, location, rotation, spawner, slot, pointIndex);
            if (!point) {
                set.CurrentDelay = RetryDelay;
                if (appSeconds() >= GNextWaitLine) {
                    GNextWaitLine = appSeconds() + 5.;
                    INT spawners = 0, active = 0;
                    for (INT k = 0; k < factory->SpawnPoints.Num(); k++)
                        if (const AWarSpawner* const each = Cast<AWarSpawner>(factory->SpawnPoints(k))) {
                            spawners++;
                            active += each->bActive != 0;
                        }
                    GLog->Logf(TEXT("factory waits: %s finds no free place for a %s among %d (%d spawners, %d of them on); %d of %d spawned, %d alive; last in the way: %s"),
                               *factory->GetName(), *set.WarPawnClass->GetName(), factory->SpawnPoints.Num(), spawners, active, set.SpawnedCount, set.SpawnTotal,
                               set.WatchList.Num(), GLastInTheWay != FName() ? *GLastInTheWay.ToString() : TEXT("nothing"));
                    // a hole gives places once it is open (2). one that stays at 1 past 9.3 lost the calls that open it
                    for (INT k = 0; k < factory->SpawnPoints.Num(); k++)
                        if (const AWarSpawner_EmergenceHole* const hole = Cast<AWarSpawner_EmergenceHole>(factory->SpawnPoints(k)))
                            GLog->Logf(TEXT("emergence hole: %s status %d, opening for %.1f, %d timed calls, last named %s"), *hole->GetName(),
                                       static_cast<INT>(hole->HoleStatus), hole->CurrentFXTime, hole->OpenDelegates.Num(),
                                       hole->OpenDelegates.Num() ? *hole->OpenDelegates(hole->OpenDelegates.Num() - 1).Delegate.FunctionName.ToString() : TEXT("none"));
                    GLastInTheWay = FName();
                }
            } else {
                bFailed = !SpawnPawn(factory, set, point, spawner, slot, location, rotation);
                if (bTakesTurns && !bFailed)
                    GEnemyMadeAt = GWorld->GetTimeSeconds();
                if (bFailed)
                    GLog->Logf(TEXT("factory spawn refused: %s could not put a %s at %d %d %d (%s)"), *factory->GetName(), *set.WarPawnClass->GetName(),
                               static_cast<INT>(location.X), static_cast<INT>(location.Y), static_cast<INT>(location.Z), *point->GetName());
            }
            if (0.f < set.MaxSpawnDelay)
                set.CurrentDelay = (set.MaxSpawnDelay - set.MinSpawnDelay) * static_cast<FLOAT>(appRand()) * (1.f / 32767.f) + set.MinSpawnDelay;
        }
    }
}

UBOOL IsFartherThan(const USeqAct_AIFactory* factory, const FVector& a, const FVector& b)
{
    const FLOAT x = a.X - b.X, y = a.Y - b.Y;
    return (0.f < factory->TeleportDistance && factory->TeleportDistance < std::sqrt(x * x + y * y))
        || (0.f < factory->TeleportZDistance && factory->TeleportZDistance < std::fabs(a.Z - b.Z));
}

// a pawn that exists once only is brought to the place when it is too far away from it
void BringUniquePawn(USeqAct_AIFactory* factory, const FAISpawnInfo& set)
{
    AWarPawn* const pawn = FindPawnOfClass(set.WarPawnClass);
    if (!pawn)
        return;
    const FVector extent = static_cast<AActor*>(set.WarPawnClass->GetDefaultObject())->GetCylinderExtent();
    FVector location = {};
    FRotator rotation = {};
    AWarSpawner* spawner = nullptr;
    INT slot = NoSlot;
    INT pointIndex = 0;
    AActor* const point = FindSpawnPoint(factory, extent, location, rotation, spawner, slot, pointIndex);
    if (!point)
        return;

    if (AWarAI_Drone* const drone = Cast<AWarAI_Drone>(pawn->Controller)) {
        SetSquadName(drone, set);
        const AWarPC* const player = FindLocalPlayer();
        if (IsFartherThan(factory, pawn->Location, location) || (player && player->bShouldCheckPointTeleport)) {
            struct {
                FVector Location;
                FRotator Rotation;
                UBOOL ReturnValue;
            } parms = { location, rotation, 0 };
            SendEvent(drone, TEXT("TeleportToLocation"), &parms);
        } else if (factory->bForceMoveToSpawnLocation) {
            SetTether(drone, point, 0);
        }
        return;
    }
    if (!IsFartherThan(factory, pawn->Location, location))
        return;
    AWarPC* const player = Cast<AWarPC>(pawn->Controller);
    ANavigationPoint* const node = Cast<ANavigationPoint>(point);
    if (player && node) {
        struct {
            APawn* P;
            ANavigationPoint* Nav;
            BITFIELD bCheckOthers;
            BITFIELD ReturnValue;
        } parms = { pawn, node, 1, 0 };
        SendEvent(player, TEXT("FindAvailableTeleportSpot"), &parms);
        if (parms.ReturnValue)
            return;
    }
    GWorld->FarMoveActor(pawn, location);
    pawn->SetRotation(rotation);
}

void KillAll(USeqAct_AIFactory* factory)
{
    for (INT i = 0; i < factory->SpawnSets.Num(); i++) {
        const FAISpawnInfo& set = factory->SpawnSets(i);
        for (INT j = 0; j < set.WatchList.Num(); j++) {
            AWarPawn* const pawn = set.WatchList(j);
            if (!pawn || pawn->Health <= 0)
                continue;
            if (factory->bUseDamageForKillAll) {
                SendEvent(pawn, TEXT("ScriptedDeath"));
                continue;
            }
            AAIController* const controller = Cast<AAIController>(pawn->Controller);
            struct {
                AController* Killer;
                UClass* DamageType;
                FVector HitLocation;
                BYTE DeathType;
                UBOOL ReturnValue;
            } parms = { nullptr, UWarDamageType::StaticClass(), pawn->Location, 0, 0 };
            SendEvent(pawn, TEXT("WarDied"), &parms);
            GWorld->DestroyActor(pawn);
            if (controller)
                GWorld->DestroyActor(controller);
        }
    }
}

// tells the spawners and the campaign that the factory is at work, or no longer
void NotifySpawners(USeqAct_AIFactory* factory, const TCHAR* spawnerEvent, const TCHAR* campaignEvent)
{
    for (INT i = 0; i < factory->SpawnPoints.Num(); i++)
        if (AWarSpawner* const spawner = Cast<AWarSpawner>(factory->SpawnPoints(i)))
            SendEvent(spawner, spawnerEvent, &factory);
    if (AWarGameSP* const game = GetCampaign())
        if (AActor* const monitor = game->BattleMonitor)
            SendEvent(monitor, campaignEvent, &factory);
}

// the names of the links that a set has of its own. one more than there are pawns.
void NameLinks(TArray<FString>& names, const TCHAR* format, INT set, INT count)
{
    names.Empty();
    for (INT i = 0; i <= count; i++)
        names.AddItem(Printf(format, set + 1, i + 1));
}

void AddVariableLinks(USeqAct_AIFactory* factory, const TArray<FString>& names, TArray<INT>& used)
{
    for (INT i = 0; i < names.Num(); i++) {
        INT index = 0;
        while (index < factory->VariableLinks.Num() && appStricmp(*factory->VariableLinks(index).LinkDesc, *names(i)) != 0)
            index++;
        if (index == factory->VariableLinks.Num()) {
            FSeqVarLink& link = factory->VariableLinks(factory->VariableLinks.AddZeroed());
            link.LinkDesc = names(i);
            link.ExpectedType = USeqVar_Object::StaticClass();
            link.MinVars = 0;
            link.MaxVars = MaxVariablesPerLink;
            link.bWriteable = 1;
            link.bHidden = 1;
        }
        used.AddItem(index);
    }
}

void AddOutputLinks(USeqAct_AIFactory* factory, const TArray<FString>& names, TArray<INT>& used)
{
    for (INT i = 0; i < names.Num(); i++) {
        INT index = 0;
        while (index < factory->OutputLinks.Num() && appStricmp(*factory->OutputLinks(index).LinkDesc, *names(i)) != 0)
            index++;
        if (index == factory->OutputLinks.Num()) {
            FSeqOpOutputLink& link = factory->OutputLinks(factory->OutputLinks.AddZeroed());
            link.LinkDesc = names(i);
            link.bHidden = 1;
        }
        used.AddItem(index);
    }
}

}

// 82201d98
void USeqAct_AIFactory::PostLoad()
{
    ReplaceOldTypes(this);
    if (GetLinkerVersion() < ResolvedClassesVersion || HasUnresolvedClasses(this)) {
        ResolveClasses(this);
        Modify(1);
    }
    USequenceAction::PostLoad();
}

// 82201ec0
void USeqAct_AIFactory::PostEditChange(UProperty* property)
{
    ReplaceOldTypes(this);
    ResolveClasses(this);
    USequenceAction::PostEditChange(property);
}

// 82203188: no pawn may stand there. the place is put on the ground below it.
UBOOL USeqAct_AIFactory::CanSpawnAtLocation(FVector& chkLocation, FVector chkExtent, AActor* spawnPointActor)
{
    FMemMark mark(GMem);
    UBOOL bHasPawn = 0;
    for (const FCheckResult* hit = GWorld->MultiPointCheck(GMem, chkLocation, chkExtent, TraceSpawnSpot); hit && !bHasPawn; hit = hit->Next) {
        bHasPawn = hit->Actor && hit->Actor->IsA(APawn::StaticClass());
        if (bHasPawn)
            GLastInTheWay = hit->Actor->GetFName();
    }
    mark.Pop();
    if (bHasPawn)
        return 0;

    FVector up = MakeVector(0.f, 0.f, 1.f);
    if (ANavigationPoint* const node = Cast<ANavigationPoint>(spawnPointActor))
        node->GetUpDir(up);
    const FVector end = MakeVector(chkLocation.X, chkLocation.Y, chkLocation.Z - chkExtent.Z * 2.f * up.Z);
    FCheckResult hit;
    if (!GWorld->SingleLineCheck(hit, nullptr, end, chkLocation, TraceSpawnSpot, MakeVector(chkExtent.X, chkExtent.Y, 1.f)))
        chkLocation = hit.Location + MakeVector(up.X * chkExtent.X, up.Y * chkExtent.Y, up.Z * chkExtent.Z);
    return 1;
}

// 82205088: with the last spawner gone the factory counts as finished
void USeqAct_AIFactory::NotifySpawnerDisabled(AWarSpawner* spawner)
{
    if (!bActive)
        return;
    for (INT i = 0; i < SpawnPoints.Num(); i++) {
        AActor* const point = SpawnPoints(i);
        if (!point || point == spawner)
            continue;
        const AWarSpawner* const other = Cast<AWarSpawner>(point);
        if (!other || other->bActive)
            return;
    }
    for (INT i = 0; i < SpawnSets.Num(); i++)
        SpawnSets(i).SpawnedCount = SpawnSets(i).SpawnTotal;
    OutputLinks(OUTPUT_SpawnersDisabled).bHasImpulse = 1;
}

// 822045b8
void USeqAct_AIFactory::Activated()
{
    if (!InputLinks(INPUT_Start).bHasImpulse)
        return;
    NotifySpawners(this, TEXT("RegisterFactory"), TEXT("RegisterAIFactory"));
    {
        INT total = 0, spawners = 0, active = 0;
        for (INT i = 0; i < SpawnSets.Num(); i++)
            total += SpawnSets(i).SpawnTotal;
        for (INT i = 0; i < SpawnPoints.Num(); i++)
            if (const AWarSpawner* const each = Cast<AWarSpawner>(SpawnPoints(i))) {
                spawners++;
                active += each->bActive != 0;
            }
        GLog->Logf(TEXT("factory starts: %s, %d sets, %d to spawn, %d places (%d spawners, %d of them on)"), *GetName(), SpawnSets.Num(), total, SpawnPoints.Num(),
                   spawners, active);
    }
    DeadCount = 0;
    MoveTargetIdx = 0;
    CoverGroupIdx = 0;
    bAllSpawned = 0;
    bAllDead = 0;
    bAbortSpawns = 0;
    ResetSets(this);
}

// 82204f80
void USeqAct_AIFactory::DeActivated()
{
    GLog->Logf(TEXT("factory ends: %s, %d dead, all spawned %d, all dead %d, stopped %d"), *GetName(), DeadCount, static_cast<INT>(bAllSpawned),
               static_cast<INT>(bAllDead), static_cast<INT>(bAbortSpawns));
    // (what the death of all sets off: a gate that stays shut after its wave is behind one of these)
    const FSeqOpOutputLink& dead = OutputLinks(OUTPUT_AllDead);
    for (INT i = 0; bAllDead && i < dead.Links.Num() && i < 6; i++)
        GLog->Logf(TEXT("factory ends: %s starts %s (output off %d, suppressed %d)"), *GetName(), dead.Links(i).LinkedOp ? *dead.Links(i).LinkedOp->GetName() : TEXT("nothing"),
                   static_cast<INT>(dead.bDisabled), static_cast<INT>(bSuppressAllDead));
    NotifySpawners(this, TEXT("UnRegisterFactory"), TEXT("UnRegisterAIFactory"));
    USequenceAction::DeActivated();
}

// 822046f0
UBOOL USeqAct_AIFactory::UpdateOp(FLOAT deltaTime)
{
    if (InputLinks(INPUT_Start).bHasImpulse)
        for (INT i = 0; i < SpawnSets.Num(); i++)
            if (SpawnInfo(SpawnSets(i).AIType).bUnique)
                BringUniquePawn(this, SpawnSets(i));
    if (InputLinks(INPUT_Stop).bHasImpulse)
        bAbortSpawns = 1;
    if (InputLinks(INPUT_KillAll).bHasImpulse) {
        KillAll(this);
        bAbortSpawns = 1;
    }

    if (!bAllSpawned) {
        bAllSpawned = 1;
        if (!bAbortSpawns) {
            UpdateSpawning(this, deltaTime);
            for (INT i = 0; i < SpawnSets.Num() && bAllSpawned; i++)
                if (SpawnSets(i).SpawnedCount < SpawnSets(i).SpawnTotal)
                    bAllSpawned = 0;
        }
        if (bAllSpawned)
            OutputLinks(OUTPUT_AllSpawned).bHasImpulse = 1;
    } else if (!bAllDead) {
        bAllDead = 1;
        for (INT i = 0; i < SpawnSets.Num() && bAllDead; i++) {
            CountDead(this, SpawnSets(i), 1);
            if (SpawnSets(i).WatchList.Num() != 0)
                bAllDead = 0;
        }
        if (bAllDead && !bSuppressAllDead)
            OutputLinks(OUTPUT_AllDead).bHasImpulse = 1;
    }
    if (!bActivatedDeadLink && ActivateDeadLinkCount <= DeadCount) {
        bActivatedDeadLink = 1;
        if (!bSuppressAllDead)
            OutputLinks(OUTPUT_DeadCount).bHasImpulse = 1;
    }
    return bAllSpawned && bAllDead;
}

// 82202390: a variable and an output for each pawn of each set
void USeqAct_AIFactory::UpdateDynamicLinks()
{
    if (SpawnSets.Num() == 0) {
        SpawnSets.AddItem(PresetSpawnSets(0));
        SpawnSets(0).PreviousAIType = SpawnSets(0).AIType;
    }
    TArray<INT> usedVariables, usedOutputs;
    for (INT i = 0; i < SpawnSets.Num(); i++) {
        FAISpawnInfo& set = SpawnSets(i);
        set.PreviousAIType = set.AIType;
        NameLinks(set.VarLinkDescs, TEXT("Set %d [%d]"), i, set.SpawnTotal);
        AddVariableLinks(this, set.VarLinkDescs, usedVariables);
        NameLinks(set.OutLinkDescs, TEXT("Spawn %d [%d]"), i, set.SpawnTotal);
        AddOutputLinks(this, set.OutLinkDescs, usedOutputs);
    }

    const USeqAct_AIFactory* const defaults = static_cast<USeqAct_AIFactory*>(Class->GetDefaultObject());
    for (INT i = VariableLinks.Num() - 1; i > defaults->VariableLinks.Num() - 1; i--)
        if (VariableLinks(i).PropertyName == FName() && !IsUsed(usedVariables, i))
            VariableLinks.Remove(i);
    for (INT i = OutputLinks.Num() - 1; i > defaults->OutputLinks.Num() - 1; i--)
        if (!IsUsed(usedOutputs, i))
            OutputLinks.Remove(i);
    ResolveClasses(this);
}
