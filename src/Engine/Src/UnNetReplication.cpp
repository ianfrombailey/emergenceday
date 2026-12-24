// which native properties of an actor changed since the other end got them.
#include "UnNetReplication.h"

#include "EngineClasses.h"
#include "UnNavigation.h"
#include "UnWorld.h"

using namespace NetReplication;

UProperty* NetReplication::FindReplicatedProperty(UClass* c, const TCHAR* name)
{
    return static_cast<UProperty*>(UObject::StaticFindObject(UProperty::StaticClass(), c, name));
}

// 82318b70
UBOOL NetReplication::StateDiffers(const FRigidBodyState& current, const FRigidBodyState& sent)
{
    const FQuat &a = current.Quaternion, &b = sent.Quaternion;
    return SizeSquared(current.Position - sent.Position) > 0.4f
        || (a.X - b.X) * (a.X - b.X) + (a.Y - b.Y) * (a.Y - b.Y) + (a.Z - b.Z) * (a.Z - b.Z) + (a.W - b.W) * (a.W - b.W) > 0.001f;
}

static bool IsZeroVector(const FVector& v) { return v.X == 0.f && v.Y == 0.f && v.Z == 0.f; }

// 823190d8
INT* AActor::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    if ((bSkipActorPropertyReplication && !bNetInitial) || Role != ROLE_Authority)
        return list;

    REP_FLAG(bHardAttach);
    if (bReplicateMovement) {
        // the state of the rigid body holds the place
        const bool bRigidBody = Physics == PHYS_RigidBody && old->Physics == PHYS_RigidBody && (!bNetInitial || bStatic || bNoDelete);
        if (RemoteRole == ROLE_AutonomousProxy) {
            if (bNetInitial && !bNetInitialRotation)
                REP(Rotation);
        } else {
            if (bRigidBody) {
                if (bReplicateRigidBodyLocation)
                    REP(Location);
            } else {
                bool bLocationAdded = false;
                if (!Base && old->Base) {
                    REP_ADD(Location);
                    bLocationAdded = true;
                }
                REP_OBJECT(Base);
                if (Base && !Base->bWorldGeometry && map->CanSerializeObject(Base)) {
                    if (bUpdateSimulatedPosition) {
                        REP(RelativeLocation);
                        REP(RelativeRotation);
                    }
                    if (!old->Base) {
                        if (!bNetInitial || bUpdateSimulatedPosition)
                            REP(Location);
                        if (!bNetInitial || bUpdateSimulatedPosition || (!bNetInitialRotation && !bStatic && !bNoDelete))
                            REP(Rotation);
                    }
                } else if (bUpdateSimulatedPosition) {
                    if (!bLocationAdded) {
                        // it came to a stop
                        if (IsZeroVector(Velocity) && Differs(Velocity, old->Velocity))
                            REP_ADD(Location);
                        else
                            REP(Location);
                    }
                    if (!bNetInitial) {
                        REP(Physics);
                        REP(Rotation);
                    } else if (!bNetInitialRotation) {
                        REP(Rotation);
                    }
                } else if (bNetInitial && !bNetInitialRotation && !bStatic && !bNoDelete) {
                    REP(Rotation);
                }
            }

            if (RemoteRole == ROLE_SimulatedProxy) {
                if (!bRigidBody && (bNetInitial || bUpdateSimulatedPosition)) {
                    if (bReplicatePredictedVelocity) {
                        const FVector velocity = Velocity;
                        GetPredictedVelocity(Velocity);
                        REP(Velocity);
                        Velocity = velocity;
                    } else {
                        REP(Velocity);
                    }
                }
                if (bNetInitial)
                    REP(Physics);
            }
        }
    }

    if (bNetDirty) {
        REP(DrawScale);
        REP_FLAG(bCollideActors);
        REP_FLAG(bCollideWorld);
        REP_FLAG(bHidden);
        if (bCollideActors || bCollideWorld) {
            REP_FLAG(bProjTarget);
            REP_FLAG(bBlockActors);
        }
        if (!bSkipActorPropertyReplication) {
            if (bNetOwner)
                REP_OBJECT(Owner);
            if (bReplicateInstigator && (!bNetTemporary || (Instigator && map->CanSerializeObject(Instigator))))
                REP_OBJECT(Instigator);
        }
    }

    REP(Role);
    REP(RemoteRole);
    REP_FLAG(bNetOwner);
    REP_FLAG(bTearOff);
    return list;
}

// 8231a588
INT* APawn::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    // the other players' pawns get their full update only every 90 ms
    if (!bTearOff && !bNetOwner && DOUBLE(GWorld->GetTimeSeconds()) - channel->LastFullUpdateTime < DOUBLE(0.09f)) {
        REP_OBJECT(PlayerReplicationInfo);
        return Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    }
    channel->LastFullUpdateTime = GWorld->GetTimeSeconds();

    if (bTearOff && Role == ROLE_Authority && bNetDirty)
        REP(TearOffMomentum);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Role != ROLE_Authority)
        return list;
    if (!bNetOwner)
        REP(RemoteViewPitch);
    if (!bNetDirty)
        return list;

    REP_OBJECT(PlayerReplicationInfo);
    REP(Health);
    if (bNetOwner && !(Controller && !map->CanSerializeObject(Controller)))
        REP_OBJECT(Controller);
    else if (old->Controller && old->Controller != Controller)
        REP_ADD(Controller);
    if (bNetOwner) {
        REP(GroundSpeed);
        REP(WaterSpeed);
        REP(AirSpeed);
        REP(AccelRate);
        REP(JumpZ);
        REP(AirControl);
        REP_OBJECT(InvManager);
    }
    if (!bNetOwner) {
        REP_FLAG(bIsCrouched);
        REP(FlashCount);
        REP(FiringMode);
    }
    REP(FlashLocation);
    REP_OBJECT(HitDamageType);
    REP(TakeHitLocation);
    REP_FLAG(bSimulateGravity);
    REP_FLAG(bIsWalking);
    REP_OBJECT(DrivenVehicle);
    if (!bTearOff)
        REP(TearOffMomentum);
    return list;
}

// 8231b2e8
INT* AVehicle::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Role == ROLE_Authority && bNetDirty) {
        REP_FLAG(bDriving);
        if (bNetOwner || !Driver || !Driver->bHidden)
            REP_OBJECT(Driver);
    }
    return list;
}

// 8231b490
INT* ASVehicle::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Physics == PHYS_RigidBody && (Controller || StateDiffers(VState.RBState, old->VState.RBState)))
        REP_ADD(VState);
    return list;
}

// 8231b568
INT* AController::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty && Role == ROLE_Authority) {
        REP_OBJECT(PlayerReplicationInfo);
        REP_OBJECT(Pawn);
    }
    return list;
}

// 8231b720
INT* APlayerController::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    // the view of another player's pawn
    if (bNetOwner && Role == ROLE_Authority && ViewTarget != Pawn && ViewTarget && ViewTarget->GetAPawn()) {
        REP(TargetViewRotation);
        REP(TargetEyeHeight);
    }
    return list;
}

// 8231b8b0
INT* APhysicsVolume::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Role == ROLE_Authority && bSkipActorPropertyReplication && !bNetInitial) {
        REP(Location);
        REP(Rotation);
        REP_OBJECT(Base);
        if (Base && !Base->bWorldGeometry) {
            REP(RelativeLocation);
            REP(RelativeRotation);
        }
    }
    return list;
}

// 8231e180
INT* AVolume::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bSkipActorPropertyReplication && !bNetInitial)
        REP_FLAG(bCollideActors);
    return list;
}

// 8231bc10
INT* AWorldInfo::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty) {
        REP_OBJECT(Pauser);
        REP(TimeDilation);
        REP(WorldGravityZ);
        REP_FLAG(bHighPriorityLoading);
    }
    return list;
}

// 8231be48
INT* AReplicationInfo::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    return bSkipActorPropertyReplication ? list : Super::GetOptimizedRepList(recent, retirement, list, map, channel);
}

// 8231be68
INT* APlayerReplicationInfo::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Role != ROLE_Authority || !bNetDirty)
        return list;

    REP(Score);
    REP(Deaths);
    REP_FLAG(bHasFlag);
    if (!bNetOwner) {
        REP(Ping);
        REP(PacketLoss);
    }
    REP_OBJECT(PlayerLocationHint);
    REP(PlayerName);
    REP_OBJECT(Team);
    REP(TeamID);
    REP_FLAG(bAdmin);
    REP_FLAG(bIsFemale);
    REP_FLAG(bIsSpectator);
    REP_FLAG(bOnlySpectator);
    REP_FLAG(bWaitingPlayer);
    REP_FLAG(bReadyToPlay);
    REP_FLAG(bOutOfLives);
    REP_FLAG(bControllerVibrationAllowed);
    REP(StartTime);
    REP(UniqueId);
    if (bNetInitial) {
        REP(PlayerID);
        REP_FLAG(bBot);
        REP(StartTime);
        REP_FLAG(bIsInactive);
    }
    return list;
}

// 8231c910
INT* AGameReplicationInfo::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Role != ROLE_Authority || !bNetDirty)
        return list;

    REP_FLAG(bStopCountDown);
    REP_FLAG(bMatchHasBegun);
    REP_FLAG(bMatchIsOver);
    REP_OBJECT(Winner);
    REP(MatchID);
    for (INT i = 0; i < 2; i++)
        if (CarriedObjectState[i] != old->CarriedObjectState[i])
            REP_ADD_ELEMENT(CarriedObjectState, i);
    for (INT i = 0; i < 2; i++)
        if (ObjectDiffers(Teams[i], old->Teams[i], map, channel))
            REP_ADD_ELEMENT(Teams, i);
    if (!bNetInitial) {
        REP(RemainingMinute);
        return list;
    }
    REP_OBJECT(GameClass);
    REP(RemainingTime);
    REP(ElapsedTime);
    REP(ServerName);
    REP(ShortName);
    REP(AdminName);
    REP(AdminEmail);
    REP(ServerRegion);
    REP(MessageOfTheDay);
    REP(GoalScore);
    REP(TimeLimit);
    REP(MaxLives);
    REP_FLAG(bTrackStats);
    REP_FLAG(bIsArbitrated);
    return list;
}

// 8231d468
INT* ATeamInfo::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (Role == ROLE_Authority) {
        if (bNetDirty)
            REP(Score);
        if (bNetInitial) {
            REP(TeamName);
            REP(TeamIndex);
        }
    }
    return list;
}

// 8231d620
INT* APickupFactory::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    REP_FLAG(bPickupHidden);
    if (!bOnlyReplicateHidden) {
        list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
        REP_FLAG(bHidden);
        if (bNetInitial)
            REP(Rotation);
    }
    return list;
}

// 8231d810
INT* AInventory::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetOwner && Role == ROLE_Authority && bNetDirty) {
        REP_OBJECT(InvManager);
        REP_OBJECT(Inventory);
    }
    return list;
}

// 8231d9d8
INT* AMatineeActor::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    if (!bSkipActorPropertyReplication)
        list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty) {
        if (bNetInitial)
            REP_OBJECT(InterpAction);
        REP_FLAG(bIsPlaying);
        REP_FLAG(bReversePlayback);
        REP_FLAG(bPaused);
        REP(PlayRate);
        REP(Position);
    }
    return list;
}

// 8231dd20
INT* AKActor::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (StateDiffers(RBState, old->RBState))
        REP_ADD(RBState);
    if (bNetInitial) {
        REP_FLAG(bWakeOnLevelStart);
        REP(DrawScaleX);
        REP(DrawScaleY);
        REP(DrawScaleZ);
    }
    return list;
}

// 8231df88
INT* AKAsset::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty) {
        if (Differs(RepHitImpulse.HitLocation, old->RepHitImpulse.HitLocation))
            REP_ADD(RepHitImpulse);
        REP_OBJECT(ReplicatedMesh);
        REP_FLAG(bTempRep);
    }
    return list;
}
