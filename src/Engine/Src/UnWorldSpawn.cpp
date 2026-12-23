// how actors come into the world and leave it.
#include "UnMatrix.h"
#include "UnMemStack.h"
#include "UnNavigation.h"
#include "UnNetwork.h"

UBOOL GIsAssociatingLevel = 0; // 82bf7a9c, while a level is put into the world

void NetDriverActorDestroyed(UNetDriver* driver, AActor* actor); // slot 0xec
BYTE NetConnectionState(UNetConnection* connection);
void CloseChannel(UChannel* channel); // slot 0xd0
UBOOL TermRBBody(URB_BodyInstance* body, void* scene); // 8245a988

constexpr BYTE USOCK_Closed = 1;
constexpr BYTE TICK_PostAsync = 2; // after the rigid bodies have moved

static UBOOL HasBegunPlay(const UWorld* world) { return world->PersistentLevel->Actors.Num() && world->GetWorldInfo()->bBegunPlay; }

static void CallEvent(UObject* object, FName name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(name), parms); }

// tells the undo of the editor
static void ModifyLevel(ULevel* level)
{
    if (GUndo && level) {
        level->Modify();
        level->Model->Modify();
    }
}

// 8239c928
AActor* UWorld::SpawnActor(UClass* actorClass, FName name, const FVector& location, const FRotator& rotation, AActor* templ, UBOOL bNoCollisionFail,
    UBOOL bRemoteOwned, AActor* owner, APawn* instigator, UBOOL bNoFail)
{
    const UBOOL bBegunPlay = HasBegunPlay(this);
    if (!actorClass || actorClass->HasAnyClassFlags(CLASS_Deprecated | CLASS_Abstract) || !actorClass->IsChildOf(AActor::StaticClass()))
        return nullptr;
    if (bBegunPlay) {
        const AActor* const defaults = static_cast<AActor*>(actorClass->GetDefaultObject());
        if ((defaults->bStatic || defaults->bNoDelete) && !bNoFail)
            return nullptr;
    }
    if (templ && templ->Class != actorClass && !bNoFail)
        return nullptr;
    if (!templ)
        templ = static_cast<AActor*>(actorClass->GetDefaultObject());

    FVector newLocation = location;
    if ((templ->bCollideWorld || (templ->bCollideWhenPlacing && GetWorldInfo()->NetMode != NM_Client)) && !bNoCollisionFail
        && !FindSpot(templ->GetCylinderExtent(), newLocation))
        return nullptr;

    ULevel* const level = owner ? static_cast<ULevel*>(owner->Outer) : CurrentLevel;
    AActor* const actor = static_cast<AActor*>(UObject::StaticConstructObject(actorClass, level, name, RF_Transactional, templ));
    ModifyLevel(level);
    level->Actors.AddItem(actor);

    if (actor->Tag == NAME_None)
        actor->Tag = actorClass->GetFName();
    actor->bTicked = !Ticked;
    actor->CreationTime = GetTimeSeconds();
    actor->WorldInfo = GetWorldInfo();
    if (bRemoteOwned) {
        const BYTE role = actor->Role;
        actor->Role = actor->RemoteRole;
        actor->RemoteRole = role;
    }
    actor->Location = newLocation;
    actor->Rotation = rotation;
    actor->ConditionalUpdateComponents(0);
    actor->PhysicsVolume = GetWorldInfo()->PhysicsVolume;
    actor->SetOwner(owner);
    actor->Instigator = instigator;

    if (bBegunPlay)
        actor->InitRBPhys();
    actor->InitExecution();
    actor->Spawned();
    if (bBegunPlay) {
        actor->PreBeginPlay();
        if (actor->bDeleteMe && !bNoFail)
            return nullptr;
        for (INT i = 0; i < actor->Components.Num(); i++)
            if (UActorComponent* const component = actor->Components(i))
                if (component->bAttached)
                    component->BeginPlay();
    }

    if (!bNoCollisionFail) {
        if (CheckEncroachment(actor, actor->Location, actor->Rotation, 1)) {
            DestroyActor(actor);
            return nullptr;
        }
    } else if (actor->bCollideActors) {
        actor->FindTouchingActors();
    }
    if (bBegunPlay)
        actor->PostBeginPlay();
    if (InTick)
        SpawnedThisTick.AddUniqueItem(actor);
    if (!bBegunPlay) {
        // it is not saved for the undo as a living actor
        actor->bDeleteMe = 1;
        actor->Modify();
        actor->bDeleteMe = 0;
    }
    return actor;
}

// 82373b40
INT UWorld::RemoveActor(AActor* actor, UBOOL bShouldModifyLevel)
{
    ULevel* const level = static_cast<ULevel*>(actor->Outer);
    INT numRemoved = 0;
    if (HasBegunPlay(this)) {
        for (INT i = level->iFirstDynamicActor; i < level->Actors.Num(); i++) {
            if (level->Actors(i) == actor) {
                level->Actors(i) = nullptr;
                numRemoved++;
            }
        }
        return numRemoved;
    }
    for (INT i = 0; i < level->Actors.Num(); i++) {
        if (level->Actors(i) == actor) {
            ModifyLevel(level);
            level->Actors(i) = nullptr;
            numRemoved++;
        }
    }
    return numRemoved;
}

// 8239ced8
UBOOL UWorld::DestroyActor(AActor* actor, UBOOL bNetForce, UBOOL bShouldModifyLevel)
{
    if (HasBegunPlay(this)) {
        if (actor->bStatic || actor->bNoDelete)
            return 0;
        if (actor->bDeleteMe)
            return 1;
        if (actor->Role != ROLE_Authority && !bNetForce && !actor->bNetTemporary)
            return 0;
        // a player on the network goes when its connection is closed
        if (APlayerController* const controller = actor->GetAPlayerController()) {
            if (UNetConnection* const connection = Cast<UNetConnection>(controller->Player)) {
                if (connection->Channels[0] && NetConnectionState(connection) != USOCK_Closed) {
                    controller->bPendingDestroy = 1;
                    CloseChannel(connection->Channels[0]);
                }
                return 0;
            }
        }
    } else {
        actor->Modify();
    }

    actor->bPendingDelete = 1;
    for (INT i = 0; i < actor->GeneratedEvents.Num(); i++)
        if (USeqEvent_Destroyed* const event = Cast<USeqEvent_Destroyed>(actor->GeneratedEvents(i)))
            event->CheckActivate(actor, actor, 0, nullptr);
    actor->TermRBPhys(nullptr);

    // the events below can destroy it too
    if (actor->StateFrame && actor->StateFrame->StateNode) {
        actor->eventEndState(NAME_None);
        if (actor->bDeleteMe)
            return 1;
    }
    if (actor->IsProbing(ENGINE_Destroyed))
        CallEvent(actor, ENGINE_Destroyed);
    actor->PostScriptDestroyed();
    if (actor->Base) {
        actor->SetBase(nullptr);
        if (actor->bDeleteMe)
            return 1;
    }
    const TArray<AActor*> attached = actor->Attached;
    for (INT i = 0; i < attached.Num(); i++)
        if (AActor* const other = attached(i))
            if (other->Base == actor && !other->bDeleteMe)
                other->SetBase(nullptr);
    actor->Attached.Empty();
    if (actor->bDeleteMe)
        return 1;

    for (INT i = 0; i < actor->Touching.Num(); i++) {
        AActor* const other = actor->Touching(i);
        if (other && other->Touching.FindItem(actor) >= 0) {
            actor->EndTouch(other, 1);
            i--;
            if (actor->bDeleteMe)
                return 1;
        }
    }
    if (AActor* const owner = actor->Owner) {
        owner->eventLostChild(actor);
        if (actor->bDeleteMe)
            return 1;
    }

    if (NetDriver)
        NetDriverActorDestroyed(NetDriver, actor);
    RemoveActor(actor, 1);
    actor->bDeleteMe = 1;
    actor->MarkPackageDirty();
    actor->MarkComponentsAsPendingKill();
    actor->ClearComponents();
    return 1;
}

// 8239d4e8
void UWorld::CleanUpForLevelTransition()
{
    for (INT i = 0; i < GWorld->PersistentLevel->Actors.Num(); i++)
        if (AActor* const actor = GWorld->PersistentLevel->Actors(i))
            if (actor->bKillDuringLevelTransition)
                GWorld->DestroyActor(actor);
    if (AWorldInfo* const info = GWorld->GetWorldInfo()) {
        if (info->LastMusicAction) {
            if (UAudioComponent* const music = info->LastMusicAction->CurrPlayingTrack) {
                // fades to nothing in a tenth of a second
                music->FadeOutStartTime = music->PlaybackTime;
                music->FadeOutTargetVolume = 0.f;
                music->FadeOutStopTime = music->PlaybackTime + 0.1f;
                info->LastMusicAction->CurrPlayingTrack = nullptr;
            }
            info->LastMusicAction = nullptr;
        }
        info->LastMusicTrack.TheSoundCue = nullptr;
    }
}

// 823a2840
APlayerController* AGameInfo::eventLogin(const FString& Portal, const FString& Options, FString& ErrorMessage)
{
    struct { FString Portal, Options, ErrorMessage; APlayerController* ReturnValue; } parms = {Portal, Options, ErrorMessage, nullptr};
    CallEvent(this, ENGINE_Login, &parms);
    ErrorMessage = parms.ErrorMessage;
    return parms.ReturnValue;
}

// 8231fd58
void APlayerController::SetPlayer(UPlayer* player)
{
    if (player->Actor)
        player->Actor->Player = nullptr;
    Player = player;
    player->Actor = this;

    // a client asks for the speed the server allows
    UNetDriver* const driver = GWorld->NetDriver;
    if (ClientCap >= 2600 && driver && driver->ServerConnection) {
        driver->ServerConnection->CurrentNetSpeed = ClientCap < 1800 ? 1800 : ClientCap < driver->MaxClientRate ? ClientCap : driver->MaxClientRate;
        Player->CurrentNetSpeed = driver->ServerConnection->CurrentNetSpeed;
    }
    if (Cast<ULocalPlayer>(player))
        CallEvent(this, ENGINE_InitInputSystem);
    if (GWorld->GetWorldInfo()->NetMode != NM_Client)
        CallEvent(this, ENGINE_InitUniquePlayerId);
    CallEvent(this, ENGINE_SpawnPlayerCamera);
    CallEvent(this, ENGINE_ReceivedPlayer);
}

// 8239d5d0
APlayerController* UWorld::SpawnPlayActor(UPlayer* player, BYTE remoteRole, const FURL& url, FString& error)
{
    error = TEXT("");
    FString options;
    for (INT i = 0; i < url.Op.Num(); i++) {
        options += TEXT("?");
        options += *url.Op(i);
    }
    AGameInfo* const game = GetWorldInfo()->Game;
    APlayerController* actor = game->eventLogin(url.Portal, options, error);
    if (!actor)
        return nullptr;
    actor->SetPlayer(player);
    actor->Role = ROLE_Authority;
    actor->RemoteRole = remoteRole;
    CallEvent(game, ENGINE_PostLogin, &actor);
    return actor;
}

// 823a1dd0
void AActor::PreBeginPlay()
{
    if (IsProbing(ENGINE_PreBeginPlay))
        CallEvent(this, ENGINE_PreBeginPlay);
    if (bDeleteMe)
        return;
    SetZone(!(HasBegunPlay(GWorld) && !GIsAssociatingLevel), 1);
    if (Physics == PHYS_RigidBody && TickGroup != TICK_PostAsync)
        TickGroup = TICK_PostAsync;
}

// 823a1cc8
void AActor::PostBeginPlay()
{
    if (IsProbing(ENGINE_PostBeginPlay))
        CallEvent(this, ENGINE_PostBeginPlay);
    if (bDeleteMe)
        return;
    CallEvent(this, ENGINE_SetInitialState);
    if (!Base && bCollideWorld && bShouldBaseAtStartup && (Physics == PHYS_None || Physics == PHYS_Rotating))
        FindBase();
}

// 823ba128
void AActor::InitRBPhys()
{
    if (bDeleteMe || !GWorld->RBPhysScene)
        return;
    const UBOOL bRigidBody = Physics == PHYS_RigidBody;
    for (INT i = 0; i < Components.Num(); i++)
        if (UPrimitiveComponent* const primitive = Cast<UPrimitiveComponent>(Components(i)))
            if (!bRigidBody || primitive == CollisionComponent)
                primitive->InitComponentRBPhys(!bRigidBody);
}

// 823ba1d8
void AActor::TermRBPhys(void* scene)
{
    for (INT i = 0; i < Components.Num(); i++)
        if (UPrimitiveComponent* const primitive = Cast<UPrimitiveComponent>(Components(i)))
            primitive->TermComponentRBPhys(scene);
}

// 824186b8
void UPrimitiveComponent::TermComponentRBPhys(void* scene)
{
    if (BodyInstance && TermRBBody(BodyInstance, scene))
        BodyInstance = nullptr;
}

// 823bb6a0
void APawn::InitRBPhys()
{
    AActor::InitRBPhys();
    SetPushesRigidBodies(bPushesRigidBodies);
}

// 823bb6e8
void APawn::TermRBPhys(void* scene)
{
    AActor::TermRBPhys(scene);
    SetPushesRigidBodies(0);
}

// 823b6110
void AActor::ConditionalUpdateComponents(UBOOL bCollisionUpdate)
{
    if (!bDeleteMe && !(ObjectFlags & (RF_PendingKill | RF_ClassDefaultObject | RF_ArchetypeObject)))
        UpdateComponents(bCollisionUpdate);
}

// 823b5d30
void AActor::MarkComponentsAsPendingKill()
{
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->ObjectFlags |= RF_PendingKill;
    for (INT i = 0; i < AllComponents.Num(); i++)
        if (AllComponents(i))
            AllComponents(i)->ObjectFlags |= RF_PendingKill;
}

// 821bcc98
FActorIterator::FActorIterator() { ++*this; }

// 821bcb70
void FActorIterator::operator++()
{
    Actor = nullptr;
    while (LevelIndex < GWorld->Levels.Num()) {
        ULevel* const level = GWorld->Levels(LevelIndex);
        if (!level->Field164 || GIsAssociatingLevel) {
            while (++ActorIndex < level->Actors.Num())
                if ((Actor = level->Actors(ActorIndex)))
                    return;
        }
        // the first actor of the other levels is a world info that is not used
        LevelIndex++;
        ActorIndex = LevelIndex < GWorld->Levels.Num() && GWorld->Levels(LevelIndex) != GWorld->PersistentLevel ? 0 : -1;
    }
}

// 823a1680
void AActor::SetVolumes()
{
    for (FActorIterator it; it; ++it) {
        AVolume* const volume = it->GetAVolume();
        APhysicsVolume* const physicsVolume = it->GetAPhysicsVolume();
        if (!volume || !((bCollideActors && volume->bCollideActors) || physicsVolume || volume->bProcessAllActors) || !volume->Encompasses(Location))
            continue;
        if (bCollideActors && volume->bCollideActors) {
            volume->Touching.AddUniqueItem(this);
            Touching.AddUniqueItem(volume);
        }
        if (physicsVolume && physicsVolume->Priority > PhysicsVolume->Priority)
            PhysicsVolume = physicsVolume;
        if (volume->bProcessAllActors) {
            AActor* other = this;
            CallEvent(volume, ENGINE_ProcessActorSetVolume, &other);
        }
    }
}

// 823a36e8
void ANavigationPoint::SetVolumes()
{
    AActor::SetVolumes();
    if (PhysicsVolume)
        bMayCausePain = PhysicsVolume->DamagePerSec != 0.f;
}

// 823a4018
void ANavigationPoint::Spawned()
{
    if (!bStatic && !bNoDelete)
        return;
    GWorld->GetWorldInfo()->bPathsRebuilt = 0;
    bPathsChanged = 1;
}

// 823a6728
void ACoverLink::PreBeginPlay()
{
    AActor::PreBeginPlay();
    if (!GIsGame)
        return;
    for (INT i = 0; i < Slots.Num(); i++) {
        FCoverSlot& slot = Slots(i);
        for (INT j = 0; j < slot.ForcedFireLinks.Num(); j++)
            slot.FireLinks.AddItem(slot.ForcedFireLinks(j));
    }
}

// 8239f430
void APawn::NotifyBump(AActor* other, const FVector& hitNormal)
{
    if (Controller && Controller->IsProbing(ENGINE_NotifyBump)) {
        struct { AActor* Other; FVector HitNormal; UBOOL ReturnValue; } parms = {other, hitNormal, 0};
        CallEvent(Controller, ENGINE_NotifyBump, &parms);
        if (parms.ReturnValue)
            return;
    }
    eventBump(other, hitNormal);
}

// 8241b928
UMaterial* UMaterialInstanceConstant::GetMaterial()
{
    if (ReentrantFlag) // a loop of parents
        return GEngine->DefaultMaterial;
    ReentrantFlag = 1;
    UMaterial* const material = Parent ? Parent->GetMaterial() : GEngine->DefaultMaterial;
    ReentrantFlag = 0;
    return material;
}

// 8241ba80
UPhysicalMaterial* UMaterialInstanceConstant::GetPhysicalMaterial()
{
    if (ReentrantFlag)
        return GEngine->DefaultMaterial->GetPhysicalMaterial();
    ReentrantFlag = 1;
    UPhysicalMaterial* const material = PhysMaterial ? PhysMaterial : Parent ? Parent->GetPhysicalMaterial() : nullptr;
    ReentrantFlag = 0;
    return material;
}

// 82324458
void AActor::eventLostChild(AActor* Other)
{
    if (IsProbing(ENGINE_LostChild))
        CallEvent(this, ENGINE_LostChild, &Other);
}

// 82321b90
void AActor::SetOwner(AActor* newOwner)
{
    if (Owner)
        Owner->eventLostChild(this);
    Owner = newOwner;
    if (Owner && Owner->IsProbing(ENGINE_GainedChild)) {
        AActor* child = this;
        CallEvent(Owner, ENGINE_GainedChild, &child);
    }
    bNetDirty = 1;
}

// 82322958
UBOOL AActor::IsControlledByPlayer()
{
    AActor* top = this;
    while (top->Owner)
        top = top->Owner;
    AController* const controller = top->GetAController();
    return controller ? controller->IsPlayerController() : 0;
}

// 823bb690
void APawn::SetPushesRigidBodies(UBOOL bNewPush) { bPushesRigidBodies = bNewPush; }

// 8239c220: mixes a new round trip into the average
void APlayerReplicationInfo::UpdatePing(FLOAT timeStamp)
{
    constexpr FLOAT MaxPing = 1.5f, FirstPingLimit = 0.3f, AveragePingLimit = 0.99f;
    const FLOAT elapsed = WorldInfo->TimeSeconds - timeStamp;
    FLOAT ping = elapsed <= MaxPing ? elapsed : MaxPing;
    FLOAT limit = FirstPingLimit;
    if (!(ExactPing < 0.004f)) {
        if (ping > ExactPing * 2.f) // one late packet does not count much
            ping = ping >= ExactPing * 3.f ? ExactPing * 3.f : ping;
        ping = ping * 0.01f + ExactPing * 0.99f;
        limit = AveragePingLimit;
    }
    ExactPing = ping <= limit ? ping : limit;
    const INT quarter = static_cast<INT>(floorf(ExactPing * 250.f)); // in units of 4 ms
    Ping = static_cast<BYTE>(quarter > 255 ? 255 : quarter);
}

// 8239c5a0: turns current toward target, a turn of more than 22 degrees is made at once
static INT SmoothRotation(INT current, INT target, FLOAT deltaSeconds)
{
    if (abs(current - target) > 32767) {
        if (current > target)
            target += 65536;
        else
            current += 65536;
    }
    if (abs(current - target) > 4096)
        return target & 0xffff;
    const FLOAT alpha = deltaSeconds * 24.f <= 1.f ? deltaSeconds * 24.f : 1.f;
    return static_cast<INT>(static_cast<FLOAT>(target - current) * alpha + static_cast<FLOAT>(current)) & 0xffff;
}

// 8239c660
void APlayerController::SmoothTargetViewRotation(APawn* targetPawn, FLOAT deltaSeconds)
{
    if (targetPawn->bSimulateGravity)
        TargetViewRotation.Roll = 0;
    BlendedTargetViewRotation.Pitch = SmoothRotation(BlendedTargetViewRotation.Pitch, TargetViewRotation.Pitch & 0xffff, deltaSeconds);
    BlendedTargetViewRotation.Yaw = SmoothRotation(BlendedTargetViewRotation.Yaw, TargetViewRotation.Yaw & 0xffff, deltaSeconds);
    BlendedTargetViewRotation.Roll = SmoothRotation(BlendedTargetViewRotation.Roll, TargetViewRotation.Roll & 0xffff, deltaSeconds);
}

// 822f0548
static INT LocalPlayerIndex(const ULocalPlayer* player)
{
    for (INT i = 0; GEngine && i < GEngine->GamePlayers.Num(); i++)
        if (GEngine->GamePlayers(i) == player)
            return i;
    return -1;
}

// 8239c6d8: only the first player of the console decides
void APlayerController::SetShowSubtitles(UBOOL bValue)
{
    if (const ULocalPlayer* const player = Cast<ULocalPlayer>(Player))
        if (LocalPlayerIndex(player) == 0)
            GEngine->bSubtitlesEnabled = bValue && !GEngine->bSubtitlesForcedOff;
}

// 8239c748
UBOOL APlayerController::IsShowingSubtitles() { return GEngine->bSubtitlesEnabled; }

// 823a2208
void AWorldInfo::NotifyMatchStarted(UBOOL bShouldActivateLevelStartupEvents, UBOOL bShouldActivateLevelBeginningEvents, UBOOL bShouldActivateLevelLoadedEvents)
{
    for (INT i = 0; i < GWorld->Levels.Num(); i++) {
        const ULevel* const level = GWorld->Levels(i);
        for (INT j = 0; j < level->GameSequences.Num(); j++)
            if (level->GameSequences(j))
                level->GameSequences(j)->NotifyMatchStarted(bShouldActivateLevelStartupEvents, bShouldActivateLevelBeginningEvents, bShouldActivateLevelLoadedEvents);
    }
}

// 82440848
AWorldInfo* ULevel::GetWorldInfo() const { return Cast<AWorldInfo>(Actors(0)); }

// the world info whose defaults count. a persistent level that streams its content uses that level's
static const AWorldInfo* DefaultSettingsOwner(const AWorldInfo* info)
{
    if (info->StreamingLevels.Num() > 0) {
        const ULevelStreamingPersistent* const streaming = Cast<ULevelStreamingPersistent>(info->StreamingLevels(0));
        if (streaming && streaming->LoadedLevel)
            return streaming->LoadedLevel->GetWorldInfo();
    }
    return info;
}

// 823a22b8
APostProcessVolume* AWorldInfo::GetPostProcessSettings(const FVector& viewLocation, FPostProcessSettings& settings)
{
    APostProcessVolume* volume = HighestPriorityPostProcessVolume;
    while (volume && !volume->Encompasses(viewLocation))
        volume = volume->NextLowerPriorityVolume;
    settings = volume ? volume->Settings : DefaultSettingsOwner(this)->DefaultPostProcessSettings;
    return volume;
}

// 823a23a8
AReverbVolume* AWorldInfo::GetReverbSettings(const FVector& viewLocation, FReverbSettings& settings)
{
    AReverbVolume* volume = HighestPriorityReverbVolume;
    while (volume && !volume->Encompasses(viewLocation))
        volume = volume->NextLowerPriorityVolume;
    settings = volume ? volume->Settings : DefaultSettingsOwner(this)->DefaultReverbSettings;
    return volume;
}
