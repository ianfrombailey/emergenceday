// script natives of actors: place, state code that waits, timers, and what an actor can see.
#include "EngineClasses.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"
#include "UnScript.h"
#include "UnTraceHitInfo.h"
#include "UnWorld.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <cstring>

// the native indices that poll a latent function
enum { EPOLL_Sleep = 384, EPOLL_FinishAnim = 385 };
constexpr DWORD FASTTRACE_Flags = 0x2286;
constexpr DWORD COMPONENTTRACE_Flags = 0x20df;
// what the script's trace asks for besides the flags of ETraceFlags
enum : DWORD { TRACE_WantMaterial = 0x800, TRACE_Visible = 0x4000, TRACE_Bullet = 0x20000 };
constexpr INT MIN_NetSpeed = 1800;

// 822a6118
void AActor::execSetHidden(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewHidden);
    P_FINISH;
    bNetDirty = 1;
    bHidden = bNewHidden;
    MarkComponentsAsDirty();
}

// 822a4900
void AActor::execSleep(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(seconds);
    P_FINISH;
    StateFrame->LatentAction = EPOLL_Sleep;
    LatentFloat = seconds;
}

// 8236b4c8: the wait ends in the tick that comes nearest to its time
void AActor::execPollSleep(FFrame& Stack, RESULT_DECL)
{
    const FLOAT deltaSeconds = *static_cast<FLOAT*>(Result);
    LatentFloat -= deltaSeconds;
    if (!(deltaSeconds * 0.5 <= LatentFloat))
        StateFrame->LatentAction = 0;
}

// 822a49a8
void AActor::execFinishAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UAnimNodeSequence, seqNode);
    P_FINISH;
    StateFrame->LatentAction = EPOLL_FinishAnim;
    LatentSeqNode = seqNode;
}

// 822a4b30
void AActor::execSetDrawScale(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newScale);
    P_FINISH;
    DrawScale = newScale;
    MarkComponentsAsDirty();
    bNetDirty = 1;
}

// 822a4be0
void AActor::execSetDrawScale3D(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newScale3D);
    P_FINISH;
    DrawScale3D = newScale3D;
    MarkComponentsAsDirty();
}

// 822a4c90
void AActor::execMove(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, delta);
    P_FINISH;
    FCheckResult hit;
    *static_cast<UBOOL*>(Result) = GWorld->MoveActor(this, delta, Rotation, 0, hit);
}

// 822a4db8
void AActor::execSetLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newLocation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GWorld->FarMoveActor(this, newLocation);
}

// 8236b680
void AActor::execSetBase(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, newBase);
    P_GET_OPTX(FVector, newFloor, (FVector{0.f, 0.f, 1.f}));
    P_GET_OPTX(USkeletalMeshComponent*, skelComp, nullptr);
    P_GET_NAME_OPTX(attachName, NAME_None);
    P_FINISH;
    SetBase(newBase, newFloor, 1, skelComp, attachName);
}

// 82372850
void AActor::execIsBasedOn(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, testActor);
    P_FINISH;
    const AActor* actor = this;
    while (actor && actor != testActor)
        actor = actor->Base;
    *static_cast<UBOOL*>(Result) = actor != nullptr;
}

// 82372920
void AActor::execIsOwnedBy(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, testActor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsOwnedBy(testActor);
}

// 8236b500: what the script leaves out stays as it is
void AActor::execSetCollision(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bNewColActors, bCollideActors);
    P_GET_UBOOL_OPTX(bNewBlockActors, bBlockActors);
    P_GET_UBOOL_OPTX(bNewIgnoreEncroachers, bIgnoreEncroachers);
    P_FINISH;
    SetCollision(bNewColActors, bNewBlockActors, bNewIgnoreEncroachers);
}

// 822a53c0
void AActor::execFlushPersistentDebugLines(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    GWorld->PersistentLineBatcher->BatchedLines.Empty();
}

// 822a6548
void AActor::execSetTickGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(newTickGroup);
    P_FINISH;
    TickGroup = newTickGroup;
}

// 822a6838
void AActor::execTouchingActor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, other);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsOverlapping(other);
}

// 822a68e0
void AActor::execGetComponentsBoundingBox(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FBox, actorBox);
    P_FINISH;
    *actorBox = GetComponentsBoundingBox();
}

// 8236cdb0
void AActor::execDestroy(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GWorld->DestroyActor(this);
}

// 8236ce40: a rate of zero stops a timer that runs
void AActor::SetTimer(FLOAT rate, UBOOL bLoop, FName funcName, UObject* object)
{
    if (bStatic)
        return;
    if (!object)
        object = this;
    for (INT i = 0; i < Timers.Num(); i++) {
        FTimerData& timer = Timers(i);
        if (timer.FuncName != funcName || timer.TimerObj != object)
            continue;
        if (rate == 0.f) {
            timer.Rate = 0.f;
        } else {
            timer.bLoop = bLoop;
            timer.Rate = rate;
            timer.Count = 0.f;
        }
        return;
    }
    FTimerData& timer = Timers(Timers.AddZeroed());
    timer.TimerObj = object;
    timer.FuncName = funcName;
    timer.bLoop = bLoop;
    timer.Rate = rate;
}

static const FTimerData* FindTimer(const AActor* actor, FName funcName, const UObject* object)
{
    for (INT i = 0; i < actor->Timers.Num(); i++)
        if (actor->Timers(i).FuncName == funcName && actor->Timers(i).TimerObj == object)
            return &actor->Timers(i);
    return nullptr;
}

// (a script asks for its timers at every tick: the name is made once)
static const FName& DefaultTimer()
{
    static const FName name(TEXT("Timer"));
    return name;
}

// 822a6b58
void AActor::execSetTimer(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(rate);
    P_GET_UBOOL_OPTX(bLoop, 0);
    P_GET_NAME_OPTX(timerFunc, DefaultTimer());
    P_GET_OPTX(UObject*, object, nullptr);
    P_FINISH;
    SetTimer(rate, bLoop, timerFunc, object);
}

// 822a6cf0
void AActor::execClearTimer(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME_OPTX(timerFunc, DefaultTimer());
    P_GET_OPTX(UObject*, object, nullptr);
    P_FINISH;
    if (!object)
        object = this;
    for (INT i = 0; i < Timers.Num(); i++)
        if (Timers(i).FuncName == timerFunc && Timers(i).TimerObj == object)
            Timers(i).Rate = 0.f;
}

// 822a6e70
void AActor::execIsTimerActive(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME_OPTX(timerFunc, DefaultTimer());
    P_GET_OPTX(UObject*, object, nullptr);
    P_FINISH;
    const FTimerData* const timer = FindTimer(this, timerFunc, object ? object : this);
    *static_cast<UBOOL*>(Result) = timer && timer->Rate > 0.f;
}

// 822a7020
void AActor::execGetTimerCount(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME_OPTX(timerFunc, DefaultTimer());
    P_GET_OPTX(UObject*, object, nullptr);
    P_FINISH;
    const FTimerData* const timer = FindTimer(this, timerFunc, object ? object : this);
    *static_cast<FLOAT*>(Result) = timer ? timer->Count : -1.f;
}

// 822a71b0
void AActor::execGetTimerRate(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME_OPTX(timerFunc, DefaultTimer());
    P_GET_OPTX(UObject*, object, nullptr);
    P_FINISH;
    const FTimerData* const timer = FindTimer(this, timerFunc, object ? object : this);
    *static_cast<FLOAT*>(Result) = timer ? timer->Rate : -1.f;
}

// 822a74a0
void AActor::execMakeNoise(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(loudness);
    P_GET_NAME_OPTX(noiseType, NAME_None);
    P_FINISH;
    if (GWorld->GetWorldInfo()->NetMode != NM_Client && Instigator)
        Instigator->CheckNoiseHearing(this, loudness, noiseType);
}

// 822a75c8: without other players it is enough that the actor was drawn in the last second
void AActor::execPlayerCanSeeMe(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    UBOOL bSeen = 0;
    if (info->NetMode == NM_Standalone || info->NetMode == NM_Client) {
        bSeen = !(info->TimeSeconds - LastRenderTime >= 1.f);
    } else {
        for (AController* controller = info->ControllerList; controller && !bSeen; controller = controller->NextController)
            bSeen = TestCanSeeMe(controller->GetAPlayerController()) != 0;
    }
    *static_cast<UBOOL*>(Result) = bSeen;
}

// 8236c8c0
void AActor::execFastTrace(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, traceEnd);
    P_GET_OPTX(FVector, traceStart, Location);
    P_GET_OPTX(FVector, boxExtent, {});
    P_FINISH;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, traceEnd, traceStart, FASTTRACE_Flags, boxExtent);
    *static_cast<UBOOL*>(Result) = !hit.Actor;
}

// 8229ecc8
void APawn::execIsHumanControlled(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Controller && Controller->GetAPlayerController();
}

// 8229e020
void APlayerController::execGetPlayerControllerFromNetId(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FUniqueNetId, playerNetId);
    P_FINISH;
    APlayerController* found = nullptr;
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller && !found; controller = controller->NextController) {
        APlayerController* const player = controller->GetAPlayerController();
        if (player && player->PlayerReplicationInfo && !memcmp(&player->PlayerReplicationInfo->UniqueId, &playerNetId, sizeof(playerNetId)))
            found = player;
    }
    *static_cast<APlayerController**>(Result) = found;
}

// 8229cdf0
void APlayerController::execGetServerNetworkAddress(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const bool bHasServer = GWorld->NetDriver && GWorld->NetDriver->ServerConnection;
    *static_cast<FString*>(Result) = bHasServer ? GWorld->NetDriver->ServerConnection->LowLevelGetRemoteAddress() : FString(TEXT(""));
}

// 8229ccc8
void APlayerController::execGetPlayerNetworkAddress(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    auto* const connection = Cast<UNetConnection>(Player);
    *static_cast<FString*>(Result) = connection ? connection->LowLevelGetRemoteAddress() : FString(TEXT(""));
}

// 8236cab8
void AActor::execSpawn(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, spawnClass);
    P_GET_OPTX(AActor*, spawnOwner, nullptr);
    P_GET_NAME_OPTX(spawnTag, NAME_None);
    P_GET_OPTX(FVector, spawnLocation, Location);
    P_GET_OPTX(FRotator, spawnRotation, Rotation);
    P_GET_OPTX(AActor*, actorTemplate, nullptr);
    P_GET_UBOOL_OPTX(bNoCollisionFail, 0);
    P_FINISH;
    AActor* spawned = nullptr;
    if (spawnClass) {
        spawned = GWorld->SpawnActor(spawnClass, NAME_None, spawnLocation, spawnRotation, actorTemplate, bNoCollisionFail, 0,
            spawnOwner, Instigator);
        if (spawned && spawnTag != NAME_None)
            spawned->Tag = spawnTag;
    }
    *static_cast<AActor**>(Result) = spawned;
}

// 82372bf8: the physical material of the first element of a static mesh actor that has one
static UBOOL GetStaticMeshPhysMaterial(const FCheckResult& hit, FTraceHitInfo& info)
{
    const AStaticMeshActor* const actor = Cast<AStaticMeshActor>(hit.Actor);
    if (!actor || !actor->StaticMeshComponent || !actor->StaticMeshComponent->StaticMesh)
        return 0;
    const UStaticMeshComponent* const component = actor->StaticMeshComponent;
    for (INT i = 0; i < component->StaticMesh->LODModels(0).Elements.Num(); i++) {
        UMaterialInstance* const instance = component->GetElementMaterial(i);
        const UMaterial* const material = instance ? instance->GetMaterial() : nullptr;
        if (material && material->PhysMaterial) {
            info.PhysMaterial = material->PhysMaterial;
            return 1;
        }
    }
    return 0;
}

// 82372b58: an override of the component comes first, then what the trace found, then the material's own
static void FindHitPhysMaterial(const FCheckResult& hit, FTraceHitInfo& info)
{
    if (hit.Component && hit.Component->PhysMaterialOverride)
        info.PhysMaterial = hit.Component->PhysMaterialOverride;
    else if (hit.PhysMaterial)
        info.PhysMaterial = hit.PhysMaterial;
    else if (hit.Material)
        info.PhysMaterial = hit.Material->GetPhysicalMaterial();
    else if (!GetStaticMeshPhysMaterial(hit, info))
        info.PhysMaterial = nullptr;
}

void SetTraceHitInfo(const FCheckResult& hit, FTraceHitInfo& info)
{
    FindHitPhysMaterial(hit, info);
    info.Material = hit.Material ? hit.Material->GetMaterial() : nullptr;
    info.Item = hit.Item;
    info.BoneName = hit.BoneName;
    info.HitComponent = hit.Component;
}

// the bits a script sets in ExtraTraceFlags
enum { SCRIPTTRACE_Bullet = 1, SCRIPTTRACE_PhysicsVolumes = 2, SCRIPTTRACE_ComplexCollision = 4 };

#if defined(__vita__)
// whether a log line that comes every so many seconds is due. the world's clock begins again with each map
static bool IsTimeFor(FLOAT nextAt, FLOAT every)
{
    const FLOAT now = GWorld->GetTimeSeconds();
    return now >= nextAt || nextAt > now + every;
}
// port dev aid, EDAY_PROBE_PAWNS=1: every five seconds a grid of lines is sent past each pawn near the player, with the flags of a
// shot, and what stops on the pawn says how far its collision reaches from where it stands (a man is about 35 wide and 90 high)
static void ProbePawns(AActor* player, DWORD traceFlags)
{
    static const UBOOL bOn = std::getenv("EDAY_PROBE_PAWNS") != nullptr;
    static FLOAT nextAt;
    if (!bOn || !IsTimeFor(nextAt, 5.f))
        return;
    nextAt = GWorld->GetTimeSeconds() + 5.f;
    for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn; pawn = pawn->NextPawn) {
        const FVector at = pawn->Location;
        const FLOAT x = at.X - player->Location.X, y = at.Y - player->Location.Y, z = at.Z - player->Location.Z;
        if (pawn == player || x * x + y * y + z * z > 1000.f * 1000.f)
            continue;
        // lines along x that pass it at every sideways and upward offset, then the same along y
        for (INT along = 0; along < 2; along++) {
            FLOAT leastSide = 1e9f, mostSide = -1e9f, leastUp = 1e9f, mostUp = -1e9f, leastDepth = 1e9f, mostDepth = -1e9f;
            INT hits = 0, direct = 0;
            FName widest;
            for (INT side = -200; side <= 200; side += 10)
                for (INT up = -120; up <= 120; up += 20) {
                    // (a little off the axis: a line exactly along one is a special case of its own in the tests)
                    const FVector start = along ? MakeVector(at.X + side - 3.f, at.Y - 400.f, at.Z + up - 2.f) : MakeVector(at.X - 400.f, at.Y + side - 3.f, at.Z + up - 2.f);
                    const FVector end = along ? MakeVector(at.X + side + 3.f, at.Y + 400.f, at.Z + up + 2.f) : MakeVector(at.X + 400.f, at.Y + side + 3.f, at.Z + up + 2.f);
                    // (asked of the mesh itself as well: a line the mesh stops and the world's search does not find is lost on the
                    // way to it, in the tree of bounds)
                    if (pawn->Mesh) {
                        FCheckResult own;
                        direct += !pawn->Mesh->LineCheck(own, end, start, MakeVector(0.f, 0.f, 0.f), traceFlags);
                    }
                    FCheckResult hit;
                    GWorld->SingleLineCheck(hit, nullptr, end, start, traceFlags, MakeVector(0.f, 0.f, 0.f));
                    if (hit.Actor != pawn)
                        continue;
                    hits++;
                    const FLOAT depth = along ? hit.Location.Y - at.Y : hit.Location.X - at.X;
                    if (static_cast<FLOAT>(std::abs(side)) > std::max(std::fabs(leastSide), std::fabs(mostSide)) || hits == 1)
                        widest = hit.BoneName;
                    leastSide = std::min(leastSide, static_cast<FLOAT>(side));
                    mostSide = std::max(mostSide, static_cast<FLOAT>(side));
                    leastUp = std::min(leastUp, static_cast<FLOAT>(up));
                    mostUp = std::max(mostUp, static_cast<FLOAT>(up));
                    leastDepth = std::min(leastDepth, depth);
                    mostDepth = std::max(mostDepth, depth);
                }
            if (pawn->Mesh && !along) {
                const FBoxSphereBounds& bounds = pawn->Mesh->Bounds;
                GLog->Logf(TEXT("probe %s: its mesh's bounds lie %d %d %d from where it stands, half sizes %d %d %d"), *pawn->GetName(),
                           static_cast<INT>(bounds.Origin.X - at.X), static_cast<INT>(bounds.Origin.Y - at.Y), static_cast<INT>(bounds.Origin.Z - at.Z),
                           static_cast<INT>(bounds.BoxExtent.X), static_cast<INT>(bounds.BoxExtent.Y), static_cast<INT>(bounds.BoxExtent.Z));
            }
            GLog->Logf(TEXT("probe %s along %s: %d lines stop on it (%d when its mesh is asked itself); sideways %d to %d, up %d to %d, first met %d to %d before its middle; widest at bone %s"),
                       *pawn->GetName(), along ? TEXT("y") : TEXT("x"), hits, direct, static_cast<INT>(leastSide), static_cast<INT>(mostSide), static_cast<INT>(leastUp),
                       static_cast<INT>(mostUp), static_cast<INT>(leastDepth), static_cast<INT>(mostDepth), *widest.ToString());
        }
    }
}
#endif

// 8236bf50: a controller traces for its pawn
void AActor::execTrace(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, hitLocation);
    P_GET_STRUCT_REF(FVector, hitNormal);
    P_GET_STRUCT(FVector, traceEnd);
    P_GET_OPTX(FVector, traceStart, Location);
    P_GET_UBOOL_OPTX(bTraceActors, bCollideActors);
    P_GET_OPTX(FVector, extent, {});
    P_GET_OPTX_POINTER(FTraceHitInfo, hitInfo);
    P_GET_INT_OPTX(extraTraceFlags, 0);
    P_FINISH;
    DWORD traceFlags = TRACE_Blocking | TRACE_LevelGeometry | TRACE_Level | TRACE_Movers | TRACE_Visible;
    if (bTraceActors)
        traceFlags |= TRACE_Pawns | TRACE_Volumes | TRACE_Others | TRACE_OnlyProjActor;
    if (hitInfo)
        traceFlags |= TRACE_WantMaterial;
    if (extraTraceFlags & SCRIPTTRACE_PhysicsVolumes)
        traceFlags |= TRACE_PhysicsVolumes;
    if (extraTraceFlags & SCRIPTTRACE_Bullet)
        traceFlags |= TRACE_Bullet;
    if (extraTraceFlags & SCRIPTTRACE_ComplexCollision)
        traceFlags |= TRACE_ComplexCollision;
    AActor* source = this;
    const AController* const controller = GetAController();
    if (controller && controller->Pawn)
        source = controller->Pawn;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, source, traceEnd, traceStart, traceFlags, extent);
#if defined(__vita__)
    // port: what a line of the player's (a shot) stops at when that is close by, a line a second at most
    if (controller && const_cast<AController*>(controller)->IsLocalPlayerController() && (extraTraceFlags & SCRIPTTRACE_Bullet))
        ProbePawns(source, traceFlags);
    static const bool bProbe = std::getenv("EDAY_PROBE_PAWNS") != nullptr;
    // port: who is alive, every 20 seconds (a fight that does not end has someone left in it: where, and when last seen)
    if (controller && const_cast<AController*>(controller)->IsLocalPlayerController()) {
        static FLOAT nextList;
        if (IsTimeFor(nextList, 20.f)) {
            nextList = GWorld->GetTimeSeconds() + 20.f;
            INT listed = 0;
            for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn && listed < 16; pawn = pawn->NextPawn, listed++)
                GLog->Logf(TEXT("alive: %s (%s) at %d %d %d, health %d, physics %d, hidden %d, drawn %d ms ago, controller %s"), *pawn->GetName(),
                           *pawn->Class->GetName(), static_cast<INT>(pawn->Location.X), static_cast<INT>(pawn->Location.Y), static_cast<INT>(pawn->Location.Z),
                           pawn->Health, static_cast<INT>(pawn->Physics), static_cast<INT>(pawn->bHidden),
                           static_cast<INT>((GWorld->GetTimeSeconds() - pawn->LastRenderTime) * 1000.f),
                           pawn->Controller ? *pawn->Controller->Class->GetName() : TEXT("none"));
        }
    }
    if (bProbe && hit.Actor && controller && const_cast<AController*>(controller)->IsLocalPlayerController() && extent.X == 0.f && extent.Z == 0.f) {
        const FLOAT x = hit.Location.X - traceStart.X, y = hit.Location.Y - traceStart.Y, z = hit.Location.Z - traceStart.Z;
        const FLOAT distanceSquared = x * x + y * y + z * z;
        static FLOAT nextAt;
        if (distanceSquared < 500.f * 500.f && IsTimeFor(nextAt, 1.f)) {
            nextAt = GWorld->GetTimeSeconds() + 1.f;
            const UStaticMeshComponent* const meshComponent = hit.Component && hit.Component->IsA(UStaticMeshComponent::StaticClass())
                                                                ? static_cast<const UStaticMeshComponent*>(hit.Component) : nullptr;
            GLog->Logf(TEXT("player's line stopped close: %d units from its start at %s (%s), component %s, mesh %s, hidden %d, flags %x extra %x, item %d"),
                       static_cast<INT>(std::sqrt(distanceSquared)), *hit.Actor->GetName(), *hit.Actor->Class->GetName(),
                       hit.Component ? *hit.Component->Class->GetName() : TEXT("none"),
                       meshComponent && meshComponent->StaticMesh ? *meshComponent->StaticMesh->GetName() : TEXT("none"), static_cast<INT>(hit.Actor->bHidden),
                       static_cast<unsigned>(traceFlags), static_cast<unsigned>(extraTraceFlags), hit.Item);
            // (a pawn in the way: where it stands, where its mesh and its bounds are, where the line began and hit, which bone,
            // and when it was last drawn. a hit far from where it stands is a body that is not where the pawn is)
            if (hit.Component && hit.Actor->GetAPawn()) {
                const FBoxSphereBounds& bounds = hit.Component->Bounds;
                const FMatrix& toWorld = hit.Component->LocalToWorld;
                const FVector& from = source ? source->Location : traceStart;
                GLog->Logf(TEXT("  it stands at %d %d %d, its mesh at %d %d %d, its bounds at %d %d %d (radius %d); the hit at %d %d %d on bone %s, the line from %d %d %d, the one who fires at %d %d %d; drawn %d ms ago (its mesh %d ms ago)"),
                           static_cast<INT>(hit.Actor->Location.X), static_cast<INT>(hit.Actor->Location.Y), static_cast<INT>(hit.Actor->Location.Z),
                           static_cast<INT>(toWorld.WPlane.X), static_cast<INT>(toWorld.WPlane.Y), static_cast<INT>(toWorld.WPlane.Z),
                           static_cast<INT>(bounds.Origin.X), static_cast<INT>(bounds.Origin.Y), static_cast<INT>(bounds.Origin.Z), static_cast<INT>(bounds.SphereRadius),
                           static_cast<INT>(hit.Location.X), static_cast<INT>(hit.Location.Y), static_cast<INT>(hit.Location.Z), *hit.BoneName.ToString(),
                           static_cast<INT>(traceStart.X), static_cast<INT>(traceStart.Y), static_cast<INT>(traceStart.Z),
                           static_cast<INT>(from.X), static_cast<INT>(from.Y), static_cast<INT>(from.Z),
                           static_cast<INT>((GWorld->GetTimeSeconds() - hit.Actor->LastRenderTime) * 1000.f),
                           static_cast<INT>((GWorld->GetTimeSeconds() - hit.Component->LastRenderTime) * 1000.f));
            }
        }
    }
#endif
    *static_cast<AActor**>(Result) = hit.Actor;
    *hitLocation = hit.Location;
    *hitNormal = hit.Normal;
    if (hitInfo)
        SetTraceHitInfo(hit, *hitInfo);
}

// 8236c470
void AActor::execTraceComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, hitLocation);
    P_GET_STRUCT_REF(FVector, hitNormal);
    P_GET_OBJECT(UPrimitiveComponent, component);
    P_GET_STRUCT(FVector, traceEnd);
    P_GET_OPTX(FVector, traceStart, Location);
    P_GET_OPTX(FVector, extent, {});
    P_GET_OPTX_POINTER(FTraceHitInfo, hitInfo);
    P_FINISH;
    FCheckResult hit;
    UBOOL bMissed = 1;
    if (component) {
        bMissed = component->LineCheck(hit, traceEnd, traceStart, extent, COMPONENTTRACE_Flags);
        *hitLocation = hit.Location;
        *hitNormal = hit.Normal;
        if (hitInfo)
            SetTraceHitInfo(hit, *hitInfo);
    }
    *static_cast<UBOOL*>(Result) = !bMissed;
}

// 822a61e0
void AActor::execClock(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(time);
    P_FINISH;
    *time -= static_cast<FLOAT>(static_cast<DWORD>(appCycles()));
}

// 822a62e8: turns cycles into milliseconds, the clock itself is not read again
void AActor::execUnClock(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(time);
    P_FINISH;
    *time = static_cast<FLOAT>(*time * GSecondsPerCycle * 1000.0);
}

// the actor is based again, so the place relative to its base is taken anew
static void RebaseHard(AActor* actor, UBOOL bNewHardAttach, const FVector& floor)
{
    AActor* const oldBase = actor->Base;
    USkeletalMeshComponent* const oldComponent = actor->BaseSkelComponent;
    const FName oldBone = actor->BaseBoneName;
    actor->SetBase(nullptr, FVector{0.f, 0.f, 1.f}, 0);
    actor->bHardAttach = bNewHardAttach;
    actor->SetBase(oldBase, floor, 0, oldComponent, oldBone);
}

// 82323760
void AActor::SetHardAttach(UBOOL bNewHardAttach)
{
    if (bNewHardAttach == static_cast<UBOOL>(bHardAttach))
        return;
    if (Base)
        RebaseHard(this, bNewHardAttach, FVector{0.f, 0.f, 1.f});
    else
        bHardAttach = bNewHardAttach;
}

// 82323878: a pawn keeps its floor
void APawn::SetHardAttach(UBOOL bNewHardAttach)
{
    if (bNewHardAttach == static_cast<UBOOL>(bHardAttach))
        return;
    if (Base)
        RebaseHard(this, bNewHardAttach, Floor);
    else
        bHardAttach = bNewHardAttach;
}

// 823729f0
void AActor::execSetHardAttach(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bNewHardAttach, bHardAttach);
    P_FINISH;
    SetHardAttach(bNewHardAttach);
}

// 822a6488
void AActor::execDetachComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UActorComponent, component);
    P_FINISH;
    DetachComponent(component);
}

// 822a76d8
void AActor::execGetURLMap(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = static_cast<UGameEngine*>(GEngine)->LastURL.Map;
}

// 8236fd30
void AActor::execPlaySound(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USoundCue, cue);
    P_GET_UBOOL_OPTX(bNotReplicated, 0);
    P_GET_UBOOL_OPTX(bNoRepToOwner, 0);
    P_GET_UBOOL_OPTX(bStopWhenOwnerDestroyed, 0);
    P_GET_OPTX(FVector, soundLocation, Location);
    P_FINISH;
    if (cue)
        PlaySound(cue, bNotReplicated, bNoRepToOwner, bStopWhenOwnerDestroyed, &soundLocation);
}

// 8229e590: only the high byte of the angle goes over the net
void APawn::execSetRemoteViewPitch(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(newRemoteViewPitch);
    P_FINISH;
    RemoteViewPitch = static_cast<BYTE>(newRemoteViewPitch >> 8);
}

// 8229df00
void APlayerController::execIsPlayerMuted(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FUniqueNetId, sender);
    P_FINISH;
    UBOOL bMuted = 0;
    for (INT i = 0; i < VoicePacketFilter.Num() && !bMuted; i++)
        bMuted = !memcmp(&VoicePacketFilter(i), sender, sizeof(FUniqueNetId));
    *static_cast<UBOOL*>(Result) = bMuted;
}

// 8229cbd8
void APlayerController::execSetNetSpeed(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(newSpeed);
    P_FINISH;
    const UNetDriver* const driver = GWorld->NetDriver;
    if (!Player || !driver)
        return;
    Player->CurrentNetSpeed = newSpeed < MIN_NetSpeed ? MIN_NetSpeed : newSpeed < driver->MaxClientRate ? newSpeed : driver->MaxClientRate;
    if (driver->ServerConnection)
        driver->ServerConnection->CurrentNetSpeed = Player->CurrentNetSpeed;
}

// 8229de48: levels that are loading for the next map change are left alone
void APlayerController::execClientFlushLevelStreaming(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    if (engine && engine->bShouldCommitPendingMapChange)
        return;
    GWorld->UpdateLevelStreaming();
    WorldInfo->bRequestedBlockOnAsyncLoading = 1;
    GWorld->TimeSinceGarbageCollection = GEngine->TimeBetweenPurgingPendingKillObjects + 1.f;
}
