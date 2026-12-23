// what the server sends of the world: which actors a player has to know about and in what order they go out.
#include "UnMemStack.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include <algorithm>

FLOAT DistributionRand();
FLOAT GetEngineMaxTickRate(UEngine* engine);

// a player on the other end with the place it looks from
struct FNetViewer {
    explicit FNetViewer(UNetConnection* connection); // 823ca3d0

    APlayerController* InViewer; // 0x00
    AActor* Viewer;              // 0x04
    FVector ViewLocation;        // 0x08
    FVector ViewDir;             // 0x14
};

// an actor that may be sent and how much it matters
struct FActorPriority {
    FActorPriority(UNetConnection* connection, UActorChannel* channel, AActor* actor, const TArray<FNetViewer>& viewers, UBOOL bLowBandwidth); // 823ca630

    INT Priority = 0;       // 0x0
    AActor* Actor;          // 0x4
    UActorChannel* Channel; // 0x8
};

// some updates look from where the viewer will be a little later
FNetViewer::FNetViewer(UNetConnection* connection)
    : InViewer(connection->Actor)
    , Viewer(connection->Viewer)
    , ViewLocation(connection->Viewer->Location)
{
    FRotator rotation = InViewer->Rotation;
    InViewer->eventGetPlayerViewPoint(ViewLocation, rotation);
    const FMatrix axes = MakeRotationMatrix(rotation);
    ViewDir = MakeVector(axes.XPlane.X, axes.XPlane.Y, axes.XPlane.Z);

    if (!(connection->TickCount & 1))
        return;
    const FLOAT seconds = connection->TickCount & 2 ? 0.4f : 0.9f;
    FVector ahead = Viewer->Velocity * seconds;
    if (Viewer->Base)
        ahead = ahead + Viewer->Base->Velocity * seconds;
    if (ahead.X == 0.f && ahead.Y == 0.f && ahead.Z == 0.f)
        return;
    FCheckResult hit;
    const FVector end = ViewLocation + ahead;
    hit.Location = end;
    GWorld->LevelLineCheck(hit, nullptr, end, ViewLocation, FVector {}, 0x1000);
    ViewLocation = hit.Location;
}

FActorPriority::FActorPriority(UNetConnection* connection, UActorChannel* channel, AActor* actor, const TArray<FNetViewer>& viewers, UBOOL bLowBandwidth)
    : Actor(actor)
    , Channel(channel)
{
    const FLOAT time = channel ? static_cast<FLOAT>(connection->Driver->Time - channel->LastUpdateTime) : connection->Driver->SpawnPrioritySeconds;
    for (INT i = 0; i < viewers.Num(); i++) {
        const FNetViewer& viewer = viewers(i);
        const FLOAT priority = actor->GetNetPriority(viewer.ViewLocation, viewer.ViewDir, viewer.InViewer, channel, time, bLowBandwidth);
        Priority = std::max(Priority, static_cast<INT>(std::floor(priority * 65536.f + 0.5f)));
    }
}

constexpr FLOAT NearSquared = 500.f * 500.f;
constexpr FLOAT FarSquared = 2000.f * 2000.f;
constexpr FLOAT VeryFarSquared = 3162.f * 3162.f;

static UBOOL IsBehind(const FVector& direction, const FVector& viewDir) { return Dot(viewDir, direction) < 0.f; }

// what is behind the viewer matters less with its distance
static FLOAT ScaleBehind(FLOAT time, FLOAT distSquared, FLOAT farScale)
{
    if (distSquared > FarSquared)
        return time * farScale;
    return distSquared > NearSquared ? time * 0.5f : time;
}

// 8231e250
FLOAT AActor::GetNetPriority(const FVector& viewPos, const FVector& viewDir, APlayerController* viewer, UActorChannel*, FLOAT time, UBOOL bLowBandwidth)
{
    if (Instigator && Instigator == viewer->Pawn)
        return NetPriority * (time * 4.f);
    if (bHidden)
        return NetPriority * time;

    const FVector direction = Location - viewPos;
    const FLOAT distSquared = SizeSquared(direction);
    if (IsBehind(direction, viewDir))
        time = ScaleBehind(time, distSquared, bLowBandwidth ? 0.2f : 0.3f);
    if (bLowBandwidth) {
        if (distSquared > VeryFarSquared)
            return NetPriority * (time * 0.35f);
        if (Base && Base == viewer->Pawn)
            return NetPriority * (time * 3.f);
    }
    return NetPriority * time;
}

// 823957b0
FLOAT APawn::GetNetPriority(const FVector& viewPos, const FVector& viewDir, APlayerController* viewer, UActorChannel*, FLOAT time, UBOOL bLowBandwidth)
{
    if (this == viewer->Pawn)
        return NetPriority * (time * 4.f);
    if (bHidden)
        return NetPriority * time;

    const FVector direction = Location - viewPos;
    const FLOAT distSquared = SizeSquared(direction);
    const UBOOL bBehind = IsBehind(direction, viewDir);
    if (!bLowBandwidth)
        return NetPriority * (bBehind ? ScaleBehind(time, distSquared, 0.3f) : time);

    UBOOL bImportant;
    if (bBehind) {
        time = ScaleBehind(time, distSquared, 0.2f);
        bImportant = DrivenVehicle && DrivenVehicle->Controller == viewer;
    } else {
        bImportant = Dot(viewDir, SafeNormal(direction)) > 0.7f;
    }
    if (bImportant)
        time *= 2.5f;
    if (viewer->LODDistanceFactor * viewer->LODDistanceFactor * distSquared > VeryFarSquared)
        time *= 0.5f;
    return NetPriority * time;
}

// 82395d80
FLOAT APlayerController::GetNetPriority(const FVector&, const FVector&, APlayerController* viewer, UActorChannel*, FLOAT time, UBOOL)
{
    return NetPriority * (viewer == this ? time * 4.f : time);
}

// 823959f0
FLOAT AProjectile::GetNetPriority(const FVector& viewPos, const FVector& viewDir, APlayerController* viewer, UActorChannel*, FLOAT time, UBOOL bLowBandwidth)
{
    if (Instigator && Instigator == viewer->Pawn)
        return NetPriority * (time * 4.f);
    if (bHidden)
        return NetPriority * time;

    const FVector direction = Location - viewPos;
    const FLOAT distSquared = SizeSquared(direction);
    if (IsBehind(direction, viewDir))
        time = ScaleBehind(time, distSquared, bLowBandwidth ? 0.2f : 0.3f);
    else if (bLowBandwidth && Dot(viewDir, SafeNormal(direction)) > 0.7f)
        time *= 2.5f;
    if (bLowBandwidth && distSquared > VeryFarSquared)
        time *= 0.2f;
    return NetPriority * time;
}

// the actors of all levels that can be sent
class FNetActorIterator {
public:
    // 823d0440
    FNetActorIterator()
        : ActorIndex(GWorld->Levels(0)->iFirstDynamicActor - 1)
    {
        ++*this;
    }

    explicit operator bool() const { return !bEnd; }
    AActor* operator*() const { return Actor; }

    // 823d0330
    void operator++()
    {
        Actor = nullptr;
        while (!Actor && !bEnd) {
            const ULevel* level = GWorld->Levels(LevelIndex);
            if (!IsReady(level) || ++ActorIndex >= level->Actors.Num()) {
                if (++LevelIndex >= GWorld->Levels.Num()) {
                    ActorIndex = 0;
                    LevelIndex = 0;
                    bEnd = 1;
                    return;
                }
                level = GWorld->Levels(LevelIndex);
                if (!IsReady(level))
                    continue;
                ActorIndex = level->iFirstDynamicActor;
                if (ActorIndex >= level->Actors.Num())
                    continue;
            }
            Actor = level->Actors(ActorIndex);
        }
    }

private:
    static UBOOL IsReady(const ULevel* level) { return !level->Field164 || GIsAssociatingLevel; }

    INT ActorIndex;
    INT LevelIndex = 0;
    UBOOL bEnd = 0;
    AActor* Actor = nullptr;
};

// 82288128
static INT NumDynamicActors()
{
    INT count = 0;
    for (INT i = 0; i < GWorld->Levels.Num(); i++)
        count += GWorld->Levels(i)->Actors.Num() - GWorld->Levels(i)->iFirstDynamicActor;
    return count;
}

template <class T>
static T* PushArray(INT count) { return reinterpret_cast<T*>(GMem.PushBytes(count * sizeof(T))); }

// calls it for a connection and the other players of its machine until it returns false
template <class T>
static void ForEachPlayer(UNetConnection* connection, T call)
{
    call(connection);
    for (INT i = 0; i < connection->Children.Num() && connection->Children(i); i++)
        call(static_cast<UNetConnection*>(connection->Children(i)));
}

static UBOOL IsRelevantToAny(AActor* actor, const TArray<FNetViewer>& viewers)
{
    for (INT i = 0; i < viewers.Num(); i++)
        if (actor->IsNetRelevantFor(viewers(i).InViewer, viewers(i).Viewer, viewers(i).ViewLocation))
            return 1;
    return 0;
}

static UBOOL IsPartOfLevel(const AActor* actor) { return actor->bStatic || actor->bNoDelete; }

// an actor with bOnlyDirtyReplication that did not change is left out
static UBOOL HasNews(const AActor* actor, const UActorChannel* channel)
{
    return !actor->bOnlyDirtyReplication || !channel || channel->bActorDirty || !channel->Recent.Num() || channel->Dirty.Num();
}

static UActorChannel* FindChannel(UNetConnection* connection, AActor* actor)
{
    UActorChannel** const channel = connection->ActorChannels.Find(actor);
    return channel ? *channel : nullptr;
}

// the connections that will be served get their viewers and an empty list for the actors only they have to know about
static void PrepareConnection(UNetConnection* connection, INT listSize)
{
    const UNetDriver* const driver = connection->Driver;
    const UBOOL bReady = connection->Actor && connection->State == USOCK_Open && driver->Time - connection->LastReceiveTime < 1.5;
    ForEachPlayer(connection, [&](UNetConnection* player) {
        player->Viewer = bReady && player->Actor ? player->Actor->GetViewTarget() : nullptr;
        if (player->Viewer) {
            player->OwnedConsiderList = PushArray<AActor*>(listSize);
            player->OwnedConsiderListSize = 0;
        }
    });
}

// a new channel for an actor, when the other end can make sense of it
static UActorChannel* OpenActorChannel(UNetConnection* connection, AActor* actor, FLOAT timeSeconds)
{
    if (!connection->PackageMap->SupportsObject(actor->Class)
        || !connection->PackageMap->SupportsObject(IsPartOfLevel(actor) ? actor : actor->ObjectArchetype))
        return nullptr;
    if (connection->ClientWorldPackageName == GWorld->GetOutermost()->GetFName()
        && (!IsPartOfLevel(actor) || connection->ClientHasInitializedLevelFor(actor))) {
        UActorChannel* const channel = static_cast<UActorChannel*>(connection->CreateChannel(CHTYPE_Actor, 1));
        if (channel)
            channel->SetChannelActor(actor);
        return channel;
    }
    if (actor->NetUpdateFrequency < 1.f)
        actor->NetUpdateTime = timeSeconds + 0.2f * appFrand();
    return nullptr;
}

// closes the channel of an actor that is no longer relevant and those of what hangs on it
static void CloseActorChannels(UNetConnection* connection, UActorChannel* channel, AActor* actor)
{
    channel->Close();
    for (INT i = 0; i < actor->Attached.Num(); i++) {
        AActor* const attached = actor->Attached(i);
        if (attached && !attached->bAlwaysRelevant && (attached->BaseSkelComponent || (attached->Owner == actor && !attached->bOnlyOwnerSee)))
            if (UActorChannel* const attachedChannel = FindChannel(connection, attached))
                attachedChannel->Close();
    }
}

// 823cc5e0
INT UWorld::ServerReplicateActors(FLOAT deltaSeconds)
{
    if (!NetDriver->ClientConnections.Num())
        return 0;
    INT updates = 0;
    AWorldInfo* const worldInfo = GetWorldInfo();
    const INT listSize = NumDynamicActors() + 2;
    FMemMark listMark(GMem);
    for (INT i = NetDriver->ClientConnections.Num() - 1; i >= 0; i--)
        PrepareConnection(NetDriver->ClientConnections(i), listSize);

    // 82bc6010
    static UBOOL bEvenFrame = 1;
    bEvenFrame = !bEvenFrame;

    AActor** const considerList = PushArray<AActor*>(listSize);
    INT considerCount = 0;
    if (worldInfo->RemoteRole != ROLE_None)
        considerList[considerCount++] = worldInfo;

    const FLOAT maxTickRate = GetEngineMaxTickRate(GEngine);
    const FLOAT serverTickTime = maxTickRate != 0.f ? 1.f / maxTickRate : deltaSeconds;
    for (FNetActorIterator it; it; ++it) {
        AActor* const actor = *it;
        if (!actor || actor->RemoteRole == ROLE_None || !(actor->NetUpdateTime < worldInfo->TimeSeconds))
            continue;
        UBOOL bScheduleNext = 1;
        if (worldInfo->bHalfClientUpdateRate) {
            // every connection is served in one of two frames, the actor waits until both had it
            if (bEvenFrame)
                actor->bUpdatedOnEvenClients = 1;
            else
                actor->bUpdatedOnOddClients = 1;
            bScheduleNext = actor->bUpdatedOnEvenClients && actor->bUpdatedOnOddClients;
            if (bScheduleNext) {
                actor->bUpdatedOnEvenClients = 0;
                actor->bUpdatedOnOddClients = 0;
            }
        }
        if (bScheduleNext)
            actor->NetUpdateTime = DistributionRand() * serverTickTime + 1.f / actor->NetUpdateFrequency + worldInfo->TimeSeconds;

        if (actor->bAlwaysRelevant || !actor->bOnlyRelevantToOwner) {
            considerList[considerCount++] = actor;
            continue;
        }
        AActor* owner = actor->Owner;
        if (!owner && (actor->GetAPlayerController() || actor->GetAPawn()))
            owner = actor;
        for (INT i = 0; owner && i < NetDriver->ClientConnections.Num(); i++) {
            if (!NetDriver->ClientConnections(i))
                continue;
            ForEachPlayer(NetDriver->ClientConnections(i), [&](UNetConnection* player) {
                if (player->Viewer && (owner == player->Actor || player->Viewer->IsRelevancyOwnerFor(actor, owner)))
                    player->OwnedConsiderList[player->OwnedConsiderListSize++] = actor;
            });
        }
    }

    const UBOOL bCpuSaturated = deltaSeconds > 1.2f / GetEngineMaxTickRate(GEngine);
    for (INT i = NetDriver->ClientConnections.Num() - 1; i >= 0; i--) {
        UNetConnection* const connection = NetDriver->ClientConnections(i);
        if (worldInfo->bHalfClientUpdateRate && i % 2 == (bEvenFrame != 0)) {
            connection->TimeSensitive = 0;
            continue;
        }
        if (!connection->Viewer)
            continue;

        FMemMark connectionMark(GMem);
        NetTag++;
        connection->TickCount++;
        for (INT j = 0; j < connection->SentTemporaries.Num(); j++)
            connection->SentTemporaries(j)->NetTag = NetTag;

        TArray<FNetViewer> viewers;
        ForEachPlayer(connection, [&](UNetConnection* player) {
            if (player->Viewer)
                viewers.AddItem(FNetViewer(player));
        });

        FActorPriority* const priorities = PushArray<FActorPriority>(NumDynamicActors() + 2);
        FActorPriority** const sorted = PushArray<FActorPriority*>(NumDynamicActors() + 2);
        INT priorityCount = 0;

        const AGameInfo* const game = GWorld->GetWorldInfo()->Game;
        const FLOAT speedPerPlayer = static_cast<FLOAT>(connection->CurrentNetSpeed) / static_cast<FLOAT>(game->NumPlayers + game->NumBots);
        const UBOOL bLowBandwidth = !bCpuSaturated && !(speedPerPlayer >= (game->bAllowVehicles ? 500.f : 300.f));

        // the order only matters when not all fits
        UBOOL bSort = 0;
        for (INT j = 0; j < viewers.Num(); j++) {
            APlayerController* const viewer = viewers(j).InViewer;
            bSort |= viewer->bWasSaturated;
            viewer->bWasSaturated = viewer->bWasSaturated && bLowBandwidth;
        }

        const auto consider = [&](UNetConnection* player, AActor* actor) {
            if (actor->NetTag == NetTag)
                return;
            UActorChannel* const channel = FindChannel(connection, actor);
            if (!HasNews(actor, channel)) {
                channel->RelevantTime = NetDriver->Time;
                return;
            }
            actor->NetTag = NetTag;
            sorted[priorityCount] = new (priorities + priorityCount) FActorPriority(player, channel, actor, viewers, bLowBandwidth);
            priorityCount++;
        };
        for (INT j = 0; j < considerCount; j++)
            consider(connection, considerList[j]);
        ForEachPlayer(connection, [&](UNetConnection* player) {
            for (INT j = 0; j < player->OwnedConsiderListSize; j++)
                consider(player, player->OwnedConsiderList[j]);
            player->OwnedConsiderList = nullptr;
            player->OwnedConsiderListSize = 0;
        });
        // 823cfcc0
        if (bSort)
            std::sort(sorted, sorted + priorityCount, [](const FActorPriority* a, const FActorPriority* b) { return a->Priority > b->Priority; });

        UBOOL bSaturated = 0;
        INT index = 0;
        for (; index < priorityCount; index++) {
            UActorChannel* channel = sorted[index]->Channel;
            if (channel && !channel->Actor)
                continue;
            AActor* const actor = sorted[index]->Actor;
            UBOOL bRelevant = 0;
            if (!actor->bTearOff && (!channel || NetDriver->Time - channel->RelevantTime > 1.0))
                bRelevant = IsRelevantToAny(actor, viewers);
            if (!bRelevant && !(channel && NetDriver->Time - channel->RelevantTime < NetDriver->RelevantTimeout)) {
                if (channel)
                    CloseActorChannels(connection, channel, actor);
                continue;
            }
            if (!channel)
                channel = OpenActorChannel(connection, actor, worldInfo->TimeSeconds);
            if (!channel)
                continue;

            if (connection->IsNetReady(0)) {
                if (bRelevant)
                    channel->RelevantTime = NetDriver->Time + DistributionRand() * 0.5f;
                if (channel->NumOutRec < UChannel::RELIABLE_BUFFER - 1 && channel->Connection->IsNetReady(0)) {
                    channel->ReplicateActor();
                    updates++;
                } else {
                    actor->NetUpdateTime = GetTimeSeconds() - 1.f;
                }
            }
            if (!connection->IsNetReady(0)) {
                bSaturated = 1;
                break;
            }
        }
        for (INT j = 0; j < viewers.Num(); j++)
            viewers(j).InViewer->bWasSaturated = bSaturated;

        // what was left out comes again in the next frame
        for (; index < priorityCount; index++) {
            AActor* const actor = sorted[index]->Actor;
            UActorChannel* const channel = sorted[index]->Channel;
            if (channel && NetDriver->Time - channel->RelevantTime <= 1.0) {
                actor->NetUpdateTime = GetTimeSeconds() - 1.f;
            } else if (IsRelevantToAny(actor, viewers)) {
                actor->NetUpdateTime = GetTimeSeconds() - 1.f;
                if (channel)
                    channel->RelevantTime = NetDriver->Time + DistributionRand() * 0.5f;
            }
        }
        connectionMark.Pop();
    }
    listMark.Pop();
    return updates;
}

// tells all connections that an actor changed
static void FlushNetDirty(UNetDriver* driver, AActor* actor, UBOOL bSend)
{
    if (!actor || !actor->bNetDirty)
        return;
    for (INT i = driver->ClientConnections.Num() - 1; bSend && i >= 0; i--)
        driver->ClientConnections(i)->SetActorDirty(actor);
    actor->bNetDirty = 0;
}

// 823cdbb0
void UWorld::TickNetServer(FLOAT deltaSeconds)
{
    FlushNetDirty(NetDriver, GetWorldInfo(), 1);
    for (FNetActorIterator it; it; ++it)
        FlushNetDirty(NetDriver, *it, *it && (*it)->RemoteRole != ROLE_None);
    ServerReplicateActors(deltaSeconds);
}

static UBOOL IsServer() { return !GWorld->NetDriver || !GWorld->NetDriver->ServerConnection; }
static FName CurrentWorldName() { return GWorld->GetOutermost()->GetFName(); }

// 8239c360: a client that is in the world of the server is taken over from the travel
void APlayerController::ServerNotifyLoadedWorld(FName worldPackageName)
{
    if (!IsServer())
        return;
    if (UNetConnection* const connection = Cast<UNetConnection>(Player))
        connection->ClientWorldPackageName = worldPackageName;
    AGameInfo* const game = GWorld->GetWorldInfo()->Game;
    if (!GIsInSeamlessTravel && worldPackageName == CurrentWorldName() && game) {
        AController* controller = this;
        game->ProcessEvent(game->FindFunctionChecked(ENGINE_HandleSeamlessTravelPlayer), &controller);
    }
}

// 8239c4a8
UBOOL APlayerController::HasClientLoadedCurrentWorld()
{
    UNetConnection* connection = Cast<UNetConnection>(Player);
    if (!connection)
        return 1;
    if (connection->GetUChildConnection())
        connection = static_cast<UChildConnection*>(connection)->Parent;
    return connection->ClientWorldPackageName == CurrentWorldName();
}

// 82396770
void APlayerController::ServerUpdateLevelVisibility(FName packageName, UBOOL bIsVisible)
{
    UNetConnection* const connection = Cast<UNetConnection>(Player);
    if (!connection)
        return;
    if (bIsVisible) {
        connection->ClientVisibleLevelNames.AddUniqueItem(packageName);
        return;
    }
    TArray<FName>& names = connection->ClientVisibleLevelNames;
    for (INT i = 0; i < names.Num(); i++)
        if (names(i) == packageName)
            names.Remove(i--);
}

// 823724f0
void APlayerController::ServerValidationResponse(const FString& response)
{
    if (UNetConnection* const connection = Cast<UNetConnection>(Player))
        connection->ValidationResponse = response;
}
