// what an actor does every frame: timers, states and physics by its network role.
#include "PortStages.h"
#include "UnNavigation.h"

constexpr INT TICK_PlayersOnly = 1; // the game stands still but for the players

// 823d04c0
void AActor::eventTick(FLOAT DeltaTime)
{
    if (IsProbing(ENGINE_Tick))
        ProcessEvent(FindFunctionChecked(ENGINE_Tick), &DeltaTime);
}

// 823cb090: standing actors that were not seen for a while
UBOOL AActor::InStasis()
{
    if (Physics != PHYS_None && Physics != PHYS_Rotating)
        return 0;
    const AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    return worldInfo->TimeSeconds - LastRenderTime > 5.f && worldInfo->NetMode == NM_Standalone;
}

// 823cb0f0
UBOOL AActor::Tick(FLOAT deltaSeconds, INT tickType)
{
    bTicked = GWorld->Ticked;
    if (bStasis && InStasis())
        return 1;
    if (tickType == TICK_PlayersOnly && !IgnoresPlayersOnly())
        return 1;

    if (RemoteRole == ROLE_AutonomousProxy) {
        // the player's own machine moves it, except for what the server always moves
        APlayerController* const player = GetOwningPlayerController();
        if ((player && player->IsLocalPlayerController()) || Physics == PHYS_RigidBody || Physics == PHYS_Interpolating) {
            TickAuthoritative(deltaSeconds);
        } else {
            eventTick(deltaSeconds);
            ProcessState(deltaSeconds);
            UpdateTimers(deltaSeconds);
        }
    } else if (Role > ROLE_SimulatedProxy) {
        TickAuthoritative(deltaSeconds);
    } else if (Role == ROLE_SimulatedProxy) {
        TickSimulated(deltaSeconds);
    } else if (!bDeleteMe
        && (Physics == PHYS_Falling || Physics == PHYS_Rotating || Physics == PHYS_Projectile || Physics == PHYS_Interpolating)) {
        performPhysics(deltaSeconds);
    }
    if (!bDeleteMe)
        TickSpecial(deltaSeconds);
    return 1;
}

// 823ca878
void AActor::TickAuthoritative(FLOAT deltaSeconds)
{
    {
        STAGE_SCOPE("tick: scripts (Tick event, state code, timers)");
        eventTick(deltaSeconds);
        ProcessState(deltaSeconds);
        UpdateTimers(deltaSeconds);
    }
    if (LifeSpan != 0.f) {
        LifeSpan -= deltaSeconds;
        if (!(LifeSpan > 0.0001f)) {
            GWorld->DestroyActor(this);
            return;
        }
    }
    if (!bDeleteMe && Physics != PHYS_None && Role != ROLE_AutonomousProxy)
        performPhysics(deltaSeconds);
}

// 823ca970: a pawn that another machine moves goes on by its last speed
void APawn::TickSimulated(FLOAT deltaSeconds)
{
    const auto simulate = [&] {
        if (bHardAttach) {
            Acceleration = MakeVector(0.f, 0.f, 0.f);
            if (Physics == PHYS_RigidBody)
                SetPhysics(PHYS_None);
            else
                Physics = PHYS_None;
            return;
        }
        if (Physics == PHYS_RigidBody || Physics == PHYS_Interpolating) {
            performPhysics(deltaSeconds);
            return;
        }
        if (Physics == PHYS_Spider) {
            Acceleration = SafeNormal(Velocity);
            MoveSmooth(Velocity * deltaSeconds);
            return;
        }

        // guesses how it moves
        if (!PhysicsVolume)
            SetZone(0, 0);
        Acceleration = SafeNormal(Velocity);
        if (PhysicsVolume->bWaterVolume)
            Physics = PHYS_Swimming;
        else if (bCanClimbLadders && PhysicsVolume->IsA(ALadderVolume::StaticClass()))
            Physics = PHYS_Ladder;
        else
            Physics = bSimulateGravity ? PHYS_Walking : PHYS_Flying;
        MoveSmooth(Velocity * deltaSeconds);
        if (!bSimulateGravity || bSimGravityDisabled)
            return;

        FCheckResult hit;
        const FVector start = CylinderComponent->Translation + Location;
        if (!(Velocity.Z > 0.f)) {
            if (Velocity.Z == 0.f) {
                const FLOAT radius = CylinderComponent->CollisionRadius;
                GWorld->SingleLineCheck(hit, this, MakeVector(start.X, start.Y, start.Z - CylinderComponent->CollisionHeight * 1.5f), start,
                    TRACE_AllBlocking, MakeVector(radius, radius, 4.f));
            } else {
                GWorld->SingleLineCheck(
                    hit, this, MakeVector(start.X, start.Y, start.Z - 8.f), start, TRACE_AllBlocking, GetCylinderExtent());
            }
            if (hit.Time != 1.f && !(hit.Normal.Z < WalkableFloorZ)) {
                Velocity.Z = 0.f;
                return;
            }
        }
        if (Velocity.Z == 0.f)
            Velocity.Z = GetGravityZ() * 0.15f;
        Velocity.Z = GetGravityZ() * deltaSeconds + Velocity.Z;
        Physics = PHYS_Falling;
    };
    simulate();
    eventTick(deltaSeconds);
    ProcessState(deltaSeconds);
    UpdateTimers(deltaSeconds);
}

// 823caf40
void APawn::TickSpecial(FLOAT deltaSeconds)
{
    if (Role != ROLE_Authority || !(BreathTime > 0.f))
        return;
    BreathTime -= deltaSeconds;
    if (BreathTime < 0.001f) {
        BreathTime = 0.f;
        ProcessEvent(FindFunctionChecked(ENGINE_BreathTimer), nullptr);
    }
}

// 823cafc8
void AProjectile::TickSpecial(FLOAT deltaSeconds)
{
    if (bRotationFollowsVelocity)
        Rotation = VectorRotation(Velocity);
}

// 823cbc68
void AActor::UpdateTimers(FLOAT deltaSeconds)
{
    for (INT i = 0; i < Timers.Num(); i++)
        Timers(i).Count += deltaSeconds;

    // the functions can add and clear timers, so each one is looked up again
    TArray<BYTE> parms;
    for (INT i = 0; i < Timers.Num() && !IsPendingKill(); i++) {
        if (Timers(i).Rate == 0.f) {
            Timers.Remove(i--);
            continue;
        }
        if (!(Timers(i).Rate < Timers(i).Count))
            continue;

        UObject* const object = Timers(i).TimerObj;
        INT calls = Timers(i).bLoop ? appTrunc(Timers(i).Count / Timers(i).Rate) : 1;
        UFunction* const function = object->FindFunctionChecked(Timers(i).FuncName);
        UBOOL bRemove = 1;
        if (function && Timers(i).bLoop) {
            Timers(i).Count -= Timers(i).Rate * static_cast<FLOAT>(calls);
            bRemove = 0;
        }
        for (; function && calls > 0; calls--) {
            parms.Empty();
            parms.AddZeroed(function->ParmsSize);
            object->ProcessEvent(function, function->ParmsSize ? &parms(0) : nullptr);
            if (IsPendingKill())
                continue;
            if (Timers(i).Rate == 0.f) {
                bRemove = 1; // cleared by the function
                break;
            }
            if (Timers(i).Count == 0.f)
                bRemove = 0; // set again by it
        }
        if (bRemove && !IsPendingKill())
            Timers.Remove(i--);
    }
}

void AActor::eventRecoverFromBadStateCode() { ProcessEvent(FindFunctionChecked(ENGINE_RecoverFromBadStateCode), nullptr); }

constexpr DWORD STATE_Simulated = 0x4;
constexpr INT MaxStateSteps = 1000000, MaxStateChanges = 4;

// 82370288: runs the code of the state until it waits for something
void AActor::ProcessState(FLOAT deltaSeconds)
{
    if (!StateFrame || !StateFrame->Code)
        return;
    if (Role < ROLE_AutonomousProxy && !(StateFrame->StateNode->StateFlags & STATE_Simulated))
        return;
    if (IsPendingKill())
        return;

    const UState* state = StateFrame->StateNode;
    if (StateFrame->LatentAction)
        (this->*GNatives[StateFrame->LatentAction])(*StateFrame, &deltaSeconds);

    INT numStateChanges = 0, numSteps = 0;
    BYTE buffer[64];
    while (!bDeleteMe && StateFrame->Code && !StateFrame->LatentAction && !bBadStateCode) {
        StateFrame->Step(this, buffer);
        if (numSteps++ > MaxStateSteps) {
            bBadStateCode = 1;
            StateFrame->Code = nullptr;
        }
        if (bBadStateCode) {
            eventRecoverFromBadStateCode();
            return;
        }
        if (StateFrame->StateNode != state) {
            state = StateFrame->StateNode;
            if (++numStateChanges > MaxStateChanges)
                return;
        }
    }
}
