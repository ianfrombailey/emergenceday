// how the game's pawns move: along cover, over ledges, up and down steps, and the ragdolls of the dead.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "UnClass.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

namespace {

constexpr DWORD TRACE_Floor = 0x6286;
constexpr DWORD TRACE_LedgeHere = 0x20df;
constexpr DWORD TRACE_LedgeAhead = 0x22c6;
constexpr FLOAT LedgeDepth = 96.f;
constexpr FLOAT LedgeStartHeight = 8.f;
constexpr FLOAT MeshStepSpeed = 64.f;
constexpr FLOAT CoverSnapDistance = 32.f;
constexpr FLOAT DeadBodySoundTime = 1.5f;

FLOAT Saturate(FLOAT value) { return value >= 0.f ? value >= 1.f ? 1.f : value : 0.f; }
FLOAT SizeSquared2D(const FVector& v) { return v.X * v.X + v.Y * v.Y; }

void SendEvent(UObject* object, FName name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(name), parms); }

FVector SlotLocation(ACoverLink* link, INT slot) { return slot < 0 ? link->Location : link->GetSlotLocation(slot); }

FVector GetCollisionLocation(const AActor* actor)
{
    return actor->CollisionComponent ? actor->CollisionComponent->Translation + actor->Location : actor->Location;
}

// the unit vector along the ground. a vector that is one long already and has no height is taken as it is.
FVector GroundDirection(const FVector& v)
{
    const FLOAT squareSum = SizeSquared2D(v);
    if (squareSum == 1.f)
        return MakeVector(v.X, v.Y, 0.f);
    if (squareSum < SMALL_NUMBER)
        return MakeVector(0.f, 0.f, 0.f);
    const FLOAT scale = static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
    return MakeVector(v.X * scale, v.Y * scale, 0.f);
}

// where between two slots a place is, 0 at the left one and 1 at the right one
FLOAT PlaceBetweenSlots(const FVector& place, const FVector& left, const FVector& leftToRight)
{
    return Dot(place - left, GroundDirection(leftToRight)) / std::sqrt(SizeSquared2D(leftToRight));
}

void TakeVelocity(URB_BodyInstance* body, const FVector& velocity)
{
    body->PreviousVelocity = body->Velocity;
    body->Velocity = velocity;
}

FLOAT GetVelocityChangeSquared(const URB_BodyInstance* body) { return SizeSquared(body->Velocity - body->PreviousVelocity); }

void PlayGibEffect(AWarPawn* pawn, const FVector& location, FLOAT velocityChangeSquared)
{
    struct {
        FVector HitLocation;
        FVector HitNormal;
        FLOAT Impact;
    } parms;
    parms.HitLocation = location;
    parms.HitNormal = MakeVector(0.f, 0.f, 0.f);
    parms.Impact = velocityChangeSquared;
    SendEvent(pawn, WARFAREGAME_PlayGibEffect, &parms);
}

// the sound of a dead body that hits something. true when it is not decided yet whether there is one.
UBOOL WaitsForDeadBodyImpact(AWarPawn* pawn)
{
    URB_BodyInstance* const torso = pawn->Mesh->FindBodyInstanceNamed(pawn->TorsoBoneName);
    if (!torso || !torso->GetNxActor())
        return 0;
    TakeVelocity(torso, torso->GetUnrealWorldVelocity());
    if (GetVelocityChangeSquared(torso) <= pawn->DeadBodyImpactThreshold * pawn->DeadBodyImpactThreshold
        && SizeSquared(torso->Velocity) != 0.f && pawn->WorldInfo->TimeSeconds - pawn->TimeOfDeath <= DeadBodySoundTime)
        return 1;
    pawn->PlaySound(pawn->DeadBodyImpactSound, 0, 0, 0, nullptr);
    return 0;
}

void TickGibs(AWarPawn* pawn)
{
    const FLOAT thresholdSquared = pawn->GibEffectsSpeedThreshold * pawn->GibEffectsSpeedThreshold;
    // (the effect is a script's, which can end the pawn or its ragdoll. a mesh given another asset can have fewer bodies than it)
    for (INT i = 0; !pawn->bDeleteMe && pawn->Mesh && pawn->Mesh->PhysicsAsset && pawn->Mesh->PhysicsAssetInstance
                    && i < pawn->Mesh->PhysicsAsset->BodySetup.Num() && i < pawn->Mesh->PhysicsAssetInstance->Bodies.Num(); i++) {
        URB_BodyInstance* const body = pawn->Mesh->PhysicsAssetInstance->Bodies(i);
        if (!body || !body->GetNxActor())
            continue;
        const FVector velocity = body->GetUnrealWorldVelocity();
        if (body->Velocity != velocity)
            TakeVelocity(body, velocity);
        const FLOAT change = GetVelocityChangeSquared(body);
        if (!(thresholdSquared < change))
            continue;
        const FMatrix frame = body->GetUnrealWorldTM();
        if (pawn->TimeBetweenGibEffects + body->LastEffectPlayedTime < GWorld->GetTimeSeconds())
            PlayGibEffect(pawn, MakeVector(frame.WPlane.X, frame.WPlane.Y, frame.WPlane.Z), change);
    }
}

// a float that only the script class of the object knows, null for an object of another class
FLOAT* FindScriptFloat(UObject* object, const TCHAR* className, const TCHAR* name, INT& offset)
{
    if (!object || object->Class->GetFName() != FName(className))
        return nullptr;
    if (offset < 0) {
        const UProperty* const property = object->Class->FindField<UProperty, CLASS_IsAUProperty>(FName(name));
        if (!property)
            return nullptr;
        offset = property->Offset;
    }
    return reinterpret_cast<FLOAT*>(reinterpret_cast<BYTE*>(object) + offset);
}

// two scripts step by the tick where they mean the time: the turn of the view that spoils the aim, and the growth of a pool of
// blood. their factors follow the length of the tick here. EDAY_STEP_BY_FRAME=1: as on the disc
void PaceScriptSteps(AWarPawn* pawn, FLOAT deltaSeconds)
{
    static const bool byFrame = std::getenv("EDAY_STEP_BY_FRAME") != nullptr;
    if (byFrame || !(deltaSeconds > 0.f))
        return;
    constexpr FLOAT TicksPerSecond = 30.f;
    static INT growthAt = -1, spoilAt = -1, haltAt = -1;
    if (pawn->ABloodPool)
        if (FLOAT* const growth = FindScriptFloat(pawn->ABloodPool, TEXT("BloodPool"), TEXT("Blood_ScaleIncrementAmount"), growthAt))
            *growth = 0.003f * TicksPerSecond * deltaSeconds;
    if (!pawn->InvManager || !pawn->IsHumanControlled())
        return;
    FLOAT* const spoil = FindScriptFloat(pawn->InvManager, TEXT("WarInventoryManager"), TEXT("mod_Acc_ViewTurn"), spoilAt);
    FLOAT* const halt = FindScriptFloat(pawn->InvManager, TEXT("WarInventoryManager"), TEXT("mul_Interp_ViewTurn"), haltAt);
    if (!spoil || !halt)
        return;
    const BYTE* const defaults = reinterpret_cast<const BYTE*>(pawn->InvManager->Class->GetDefaultObject());
    const FLOAT share = 1.f / (TicksPerSecond * deltaSeconds);
    *spoil = *reinterpret_cast<const FLOAT*>(defaults + spoilAt) * share;
    *halt = *reinterpret_cast<const FLOAT*>(defaults + haltAt) * share * share; // the script squares the turn
}

}

// 821ee520
void AWarPawn::TickSpecial(FLOAT deltaSeconds)
{
    APawn::TickSpecial(deltaSeconds);
    PaceScriptSteps(this, deltaSeconds);

#if defined(__vita__)
    // the script keeps so many dead bodies in rigid body physics before the oldest goes. a pile of them is what the physics
    // thread is waited for in a fight. EDAY_DEAD_BODIES=n (3; 0: the disc's own number)
    static const INT bodies = std::getenv("EDAY_DEAD_BODIES") ? std::atoi(std::getenv("EDAY_DEAD_BODIES")) : 3;
    if (bodies > 0 && MaxAllowedDeadRagDollPawns > bodies)
        MaxAllowedDeadRagDollPawns = bodies;
#endif
    // dev aid: EDAY_WARP=x,y,z@seconds puts the player there at that time of the level and holds him in the air for eight
    // seconds while the pieces around that place come in. then the view looks up a little and turns an eighth of a circle
    // every three seconds, with a line for each, so pictures of two runs can be taken at the same views
    static const char* const warp = std::getenv("EDAY_WARP");
    static FVector warpTo;
    static FLOAT warpAt = -1.f;
    static INT warpState = warp && std::sscanf(warp, "%f,%f,%f@%f", &warpTo.X, &warpTo.Y, &warpTo.Z, &warpAt) == 4 ? 1 : 0;
    static INT warpView = -1;
    if (warpState && IsHumanControlled() && Health > 0) {
        const FLOAT now = GWorld->GetWorldInfo()->TimeSeconds;
        if (warpState == 1 && now >= warpAt) {
            SetPhysics(PHYS_None);
            const UBOOL moved = GWorld->FarMoveActor(this, warpTo, 0, 1);
            std::fprintf(stderr, "player warped to %.0f %.0f %.0f at %.1f s of the level (%s)\n", warpTo.X, warpTo.Y, warpTo.Z, now, moved ? "moved" : "NOT MOVED");
            warpState = 2;
        } else if (warpState == 2 && now >= warpAt + 8.f) {
            SetPhysics(PHYS_Falling);
            std::fprintf(stderr, "player warped: let go at %.0f %.0f %.0f\n", Location.X, Location.Y, Location.Z);
            warpState = 3;
        } else if (warpState == 3 && now >= warpAt + 14.f && Controller) {
            // (a second round two and a half minutes on: what the texture streaming did meanwhile shows there)
            const FLOAT since = now - warpAt - 14.f;
            // (EDAY_WARP_VIEW=n keeps to view n)
            static const char* const kept = std::getenv("EDAY_WARP_VIEW");
            const INT view = kept ? std::atoi(kept) : since < 48.f ? static_cast<INT>(since / 3.f) : since < 150.f ? -1 : std::min(16 + static_cast<INT>((since - 150.f) / 3.f), 32);
            if (view >= 32) {
                warpState = 0;
            } else if (view >= 0) {
                Controller->Rotation = FRotator{view >= 8 ? 6000 : 2500, (view % 8) * 8192, 0};
                if (view != warpView)
                    std::fprintf(stderr, "player warped: view %d at %.0f %.0f %.0f\n", view, Location.X, Location.Y, Location.Z);
                warpView = view;
            }
        }
    }
#if defined(__vita__)
    // a dead body whose parts flew apart has bounds as wide as the level: it lights, shadows and collides with everything in
    // them. it goes with the next tick. EDAY_KEEP_BURST_BODIES=1: it stays
    static const bool keeps = std::getenv("EDAY_KEEP_BURST_BODIES") != nullptr;
    constexpr FLOAT MostRadius = 4096.f;
    if (!keeps && Physics == PHYS_RigidBody && bPlayedDeath && Mesh && Mesh->Bounds.SphereRadius > MostRadius && (LifeSpan == 0.f || LifeSpan > 0.05f)) {
        char name[48];
        int n = 0;
        const FString whole = GetName();
        for (const TCHAR* c = *whole; *c && n < 47; c++)
            name[n++] = static_cast<char>(*c);
        name[n] = 0;
        std::fprintf(stderr, "dead body burst: %s has bounds of %.0f units, it goes\n", name, Mesh->Bounds.SphereRadius);
        LifeSpan = 0.05f;
    }
#endif

    if (ScaleLimitTimeToGo > 0.f) {
        ScaleLimitTimeToGo -= deltaSeconds;
        const FLOAT alpha = 1.f - Saturate(ScaleLimitTimeToGo / TimeToScaleLimits);
        if (Mesh && Mesh->PhysicsAsset && Mesh->PhysicsAssetInstance) {
            for (INT i = 0; i < RagdollLimitScaleTable.Num(); i++) {
                const FDeadRagdollLimitScale& scale = RagdollLimitScaleTable(i);
                const INT index = Mesh->PhysicsAsset->FindConstraintIndex(scale.RB_ConstraintName);
                if (index != -1)
                    Mesh->PhysicsAssetInstance->Constraints(index)->SetAngularDOFLimitScale((scale.Swing1Scale - 1.f) * alpha + 1.f,
                        (scale.Swing2Scale - 1.f) * alpha + 1.f, (scale.TwistScale - 1.f) * alpha + 1.f, Mesh);
            }
        }
    }

    // after a hit the body goes from the ragdoll back to its animation
    if (Physics != PHYS_RigidBody && !bPlayedDeath && Mesh && Mesh->PhysicsAssetInstance
        && (PhysicsImpactBlendTimeToGo > 0.f || Mesh->PhysicsWeight > 0.f)) {
        if (Mesh->PhysicsWeight <= KINDA_SMALL_NUMBER || PhysicsImpactBlendTimeToGo <= deltaSeconds) {
            if (PhysicsImpactBlendTimeToGo != 0.f) {
                Mesh->PhysicsWeight = 0.f;
                PhysicsImpactBlendTimeToGo = 0.f;
                SendEvent(this, WARFAREGAME_BodyImpactBlendOutNotify);
            }
        } else {
            PhysicsImpactBlendTimeToGo -= deltaSeconds;
            const FLOAT alpha = 1.f - Saturate(PhysicsImpactBlendTimeToGo / PhysicsImpactBlendOutTime);
            Mesh->PhysicsWeight = -(alpha * alpha * alpha - 1.f);
        }
    }

    if (Physics == PHYS_RigidBody && bPlayedDeath && WorldInfo->TimeSeconds - LastRenderTime < 1.f && GWorld
        && Mesh && Mesh->PhysicsAsset && Mesh->PhysicsAssetInstance) {
        if (bIsGore)
            TickGibs(this);
        else if (DeadBodyImpactSound && !WaitsForDeadBodyImpact(this))
            DeadBodyImpactSound = nullptr;
    }

    if (SpecialMove != SM_None && SpecialMoves(SpecialMove))
        SpecialMoves(SpecialMove)->TickSpecialMove(deltaSeconds);
}

// 821f01c0: the mesh stays behind when the pawn goes up or down a step and catches up after it
void AWarPawn::performPhysics(FLOAT deltaSeconds)
{
    const FLOAT oldHeight = Location.Z;
    if (SpecialMove != SM_None && SpecialMoves(SpecialMove))
        SpecialMoves(SpecialMove)->PrePerformPhysics(deltaSeconds);
    APawn::performPhysics(deltaSeconds);
    if (!Mesh)
        return;

    const FLOAT climbed = Location.Z - oldHeight;
    UBOOL bSmooth = 0;
    if (bCanDoStepsSmoothing && (Physics == PHYS_Falling || Physics == PHYS_Walking || Physics == PHYS_Spider)) {
        bSmooth = 1;
        if (Physics == PHYS_Falling) {
            FCheckResult hit;
            const FVector start = GetCollisionLocation(this);
            const FVector end = MakeVector(start.X, start.Y, start.Z - MaxStepHeight);
            const FVector extent = MakeVector(CylinderComponent->CollisionRadius, CylinderComponent->CollisionRadius, CylinderComponent->CollisionHeight);
            GWorld->SingleLineCheck(hit, this, end, start, TRACE_Floor, extent);
            bSmooth = hit.Actor != nullptr;
        }
    }

    AWarPawn* const defaults = Cast<AWarPawn>(Class->GetDefaultObject());
    if (!defaults || !defaults->Mesh)
        return;
    const FLOAT target = defaults->Mesh->Translation.Z;
    if (bSmooth && climbed != 0.f) {
        const FLOAT height = Mesh->Translation.Z - climbed;
        const FLOAT lowest = target - MaxStepHeight;
        const FLOAT highest = MaxStepHeight + target;
        Mesh->Translation.Z = lowest <= height ? height < highest ? height : highest : lowest;
    }
    Mesh->Translation.Z = FInterpTo(Mesh->Translation.Z, defaults->Mesh->Translation.Z, deltaSeconds, MeshStepSpeed);
}

// 821f0458: pulls a pawn in cover onto the line between the slots
void AWarPawn::PostProcessPhysics(FLOAT deltaSeconds, const FVector& oldVelocity)
{
    if (Physics == PHYS_RigidBody || bPlayedDeath || Health <= 0)
        return;

    const UBOOL bInCover = CoverType != CT_None && CurrentLink && CurrentSlotIdx >= 0;
    const UBOOL bEntersCover = !bWasInCover && bInCover;
    bWasInCover = bInCover;
    const FVector relativeVelocity = Velocity - (Base ? Base->Velocity : MakeVector(0.f, 0.f, 0.f));
    if (!bInCover || (SizeSquared(oldVelocity + relativeVelocity) <= KINDA_SMALL_NUMBER && !bEntersCover))
        return;

    FVector target;
    if (CurrentLink->bCircular) {
        target = CurrentLink->CircularOrigin + SafeNormal(Location - CurrentLink->CircularOrigin) * CurrentLink->CircularRadius;
    } else if (CurrentLink->Slots.Num() == 1 || LeftSlotIdx == RightSlotIdx) {
        target = SlotLocation(CurrentLink, CurrentSlotIdx);
    } else {
        const FVector left = SlotLocation(CurrentLink, LeftSlotIdx);
        const FVector leftToRight = SlotLocation(CurrentLink, RightSlotIdx) - left;
        if ((!Controller || !Controller->bPreciseDestination) && KINDA_SMALL_NUMBER < SizeSquared(relativeVelocity)
            && CurrentSlotPct > 0.f && CurrentSlotPct < 1.f) {
            CurrentSlotPct = Saturate(PlaceBetweenSlots(Location, left, leftToRight));
            // the half next to a slot that is switched off is not used
            if ((!CurrentLink->Slots(LeftSlotIdx).bEnabled && CurrentSlotPct < 0.5f)
                || (!CurrentLink->Slots(RightSlotIdx).bEnabled && 0.5f < CurrentSlotPct))
                CurrentSlotPct = 0.5f;
        }
        target = left + leftToRight * CurrentSlotPct;
    }

    const FVector away = MakeVector(target.X - Location.X, target.Y - Location.Y, 0.f);
    if (SizeSquared2D(away) <= KINDA_SMALL_NUMBER)
        return;
    const FLOAT perSecond = 1.f / deltaSeconds;
    const FLOAT maxSpeed = GroundSpeed * MaxSpeedModifier();
    FVector pull = away * perSecond;
    if (maxSpeed * maxSpeed < SizeSquared(pull))
        pull = SafeNormal(pull) * maxSpeed;
    // what the pawn already moves that way by itself counts
    const FLOAT done = Dot(SafeNormal(pull), Velocity) / std::sqrt(SizeSquared(pull));
    if (done >= 1.f)
        pull = MakeVector(0.f, 0.f, 0.f);
    else if (done > 0.f)
        pull = pull * (1.f - done);

    const FVector delta = pull * deltaSeconds;
    if (SizeSquared(delta) <= KINDA_SMALL_NUMBER)
        return;
    const FVector oldLocation = Location;
    FCheckResult hit;
    GWorld->MoveActor(this, delta, Rotation, 0, hit);
    Velocity = (Location - oldLocation) * perSecond + Velocity;
}

// 821f0c98
FLOAT AWarPawn::MaxSpeedModifier()
{
    const AWalkVolume* const walkVolume = Cast<AWalkVolume>(PhysicsVolume);
    if (SpecialMove == SM_UsingCommLink || bIsConversing || (walkVolume && walkVolume->bActive))
        return WalkingPct;

    if (SpecialMove == SM_None || SpecialMove == SM_ChainSawHold) {
        if (CoverType != CT_None) {
            FLOAT pct = CoverMovementPct(CoverType);
            if (CurrentLink && CurrentLink->bCircular)
                pct *= 0.75f;
            return (bIsWalking ? WalkingPct : MovementPct) * pct;
        }
    } else {
        if (SpecialMove == SM_Run2Idle)
            return MovementPct;
        if (SpecialMove == SM_Walk2Idle)
            return WalkingPct;
        if (SpecialMove < SpecialMoves.Num() && SpecialMoves(SpecialMove))
            return SpecialMoves(SpecialMove)->SpeedModifier;
    }

    FLOAT pct = bIsCrouched ? CrouchedPct : bIsWalking ? WalkingPct : MovementPct;
    if (Physics == PHYS_Walking && GroundSpeed * 0.1f < Size2D(Velocity)
        && Dot(RotatorVector(Rotation), GroundDirection(Velocity)) < 0.3f)
        pct = BackwardMovementSpeedPercentage * pct;
    return pct;
}

// 821f0f30: a player who walks off a ledge stops there and climbs down, or falls when that is allowed
FVector AWarPawn::CheckForLedges(FVector accelDir, FVector delta, FVector gravDir, INT& bCheckedFall, INT& bMustJump)
{
    if (!Base)
        return delta;

    const FVector extent = MakeVector(1.f, 1.f, 1.f);
    const FVector location = GetCollisionLocation(this);
    const FVector start = MakeVector(location.X, location.Y, location.Z - (CylinderComponent->CollisionHeight - LedgeStartHeight));
    FCheckResult hit;
    FLOAT depth = LedgeDepth;
    if (!GWorld->SingleLineCheck(hit, this, start + gravDir * LedgeDepth, start, TRACE_LedgeHere, extent))
        depth += Size(hit.Location - start);

    FVector ahead = location + delta + accelDir * CylinderComponent->CollisionRadius;
    ahead.Z -= CylinderComponent->CollisionHeight - LedgeStartHeight;
    if (!GWorld->SingleLineCheck(hit, this, ahead + gravDir * depth, ahead, TRACE_LedgeAhead, extent)) {
        bCheckedFall = 1;
        return delta;
    }

    if (AWarPC* const player = Cast<AWarPC>(Controller)) {
        struct {
            BITFIELD ReturnValue : 1;
        } allowed = {};
        SendEvent(player, WARFAREGAME_AllowEvadeOffLedge, &allowed);
        if (allowed.ReturnValue) {
            bCheckedFall = 1;
            return delta;
        }
        if (player->IsLocalPlayerController()) {
            struct {
                BYTE NewMove;
                UBOOL bForceMove; // (a bit field would share the byte's word, the script has it at 4)
            } parms = {};
            parms.NewMove = SM_MantleDown;
            SendEvent(player, WARFAREGAME_DoSpecialMove, &parms);
        }
    }
    return MakeVector(0.f, 0.f, 0.f);
}

namespace {

// -1 to go to the left slot, 1 to go to the right one, 0 to stay
FLOAT GetCoverMoveDirection(AWarPawn* pawn)
{
    const FLOAT aimSide = pawn->CurrentSlotDirection == CD_Left ? -1.f : pawn->CurrentSlotDirection == CD_Right ? 1.f : 0.f;
    if (pawn->bDoing360Aiming)
        return aimSide;

    const FLOAT direction = pawn->bIsTargeting ? aimSide : 0.f;
    const bool bRuns = pawn->SpecialMove == SM_CoverRun;
    if (pawn->IsHumanControlled()) {
        if (pawn->bIsMirrored)
            return pawn->CurrentSlotDirection == CD_Left || bRuns ? -1.f : direction;
        return pawn->CurrentSlotDirection == CD_Right || bRuns ? 1.f : direction;
    }
    if (pawn->CurrentSlotDirection == CD_Left || (pawn->bIsMirrored && bRuns))
        return -1.f;
    if (pawn->CurrentSlotDirection == CD_Right || bRuns)
        return 1.f;
    return direction;
}

bool IsStopping(const AWarPawn* pawn) { return pawn->SpecialMove == SM_Run2Idle || pawn->SpecialMove == SM_Walk2Idle; }

void SendReachedCoverSlot(AWarPawn* pawn, INT slot) { SendEvent(pawn, WARFAREGAME_ReachedCoverSlot, &slot); }

FLOAT GetSlotDistance(AWarPawn* pawn)
{
    return Size2D(SlotLocation(pawn->CurrentLink, pawn->RightSlotIdx) - SlotLocation(pawn->CurrentLink, pawn->LeftSlotIdx));
}

// whether a pawn goes on to the next pair of slots without a stop at this one
UBOOL PassesSlot(AWarPawn* pawn, INT slot)
{
    return !Cast<ACoverLink_Stationary>(pawn->CurrentLink) && (pawn->IsHumanControlled() || pawn->TargetSlotIdx != slot);
}

// goes a distance along the line of slots, in the direction of its sign. gives the way to go.
FVector MoveAlongSlots(AWarPawn* pawn, FVector left, FVector leftToRight, FLOAT distance)
{
    ACoverLink* const link = pawn->CurrentLink;
    const INT leftSlot = pawn->LeftSlotIdx;
    const INT rightSlot = pawn->RightSlotIdx;
    const INT numSlots = link->Slots.Num();
    const FLOAT length = Size2D(leftToRight);
    const FVector from = left + leftToRight * pawn->CurrentSlotPct;
    pawn->CurrentSlotPct = distance / length + pawn->CurrentSlotPct;

    if ((!link->Slots(leftSlot).bEnabled && pawn->CurrentSlotPct < 0.5f) || (!link->Slots(rightSlot).bEnabled && 0.5f < pawn->CurrentSlotPct)) {
        pawn->CurrentSlotPct = 0.5f;
    } else if (!(pawn->CurrentSlotPct > 0.f && pawn->CurrentSlotPct < 1.f)) {
        bool bNewSlots = false;
        INT reached;
        if (pawn->CurrentSlotPct > 0.f) {
            reached = rightSlot;
            if (!link->bLooped && rightSlot == numSlots - 1) {
                pawn->CurrentSlotPct = 1.f;
            } else {
                bNewSlots = true;
                pawn->LeftSlotIdx = leftSlot + 1 >= numSlots ? leftSlot + 1 - numSlots : leftSlot + 1;
                pawn->RightSlotIdx = rightSlot + 1 >= numSlots ? rightSlot + 1 - numSlots : rightSlot + 1;
                pawn->CurrentSlotPct = PassesSlot(pawn, rightSlot) ? Saturate((pawn->CurrentSlotPct - 1.f) / GetSlotDistance(pawn) * length) : 0.f;
            }
        } else {
            reached = leftSlot;
            if (!link->bLooped && leftSlot == 0) {
                pawn->CurrentSlotPct = 0.f;
            } else {
                bNewSlots = true;
                pawn->LeftSlotIdx = leftSlot - 1 < 0 ? leftSlot - 1 + numSlots : leftSlot - 1;
                pawn->RightSlotIdx = rightSlot - 1 < 0 ? rightSlot - 1 + numSlots : rightSlot - 1;
                pawn->CurrentSlotPct = PassesSlot(pawn, leftSlot) ? Saturate(length / GetSlotDistance(pawn) * pawn->CurrentSlotPct + 1.f) : 1.f;
            }
        }
        SendReachedCoverSlot(pawn, reached);
        if (bNewSlots) {
            left = SlotLocation(pawn->CurrentLink, pawn->LeftSlotIdx);
            leftToRight = SlotLocation(pawn->CurrentLink, pawn->RightSlotIdx) - left;
        }
    }
    return left + leftToRight * pawn->CurrentSlotPct - from;
}

}

// 821eeeb0
void AWarPawn::CalcVelocity(FVector& accelDir, FLOAT deltaTime, FLOAT maxSpeed, FLOAT friction, INT bFluid, INT bBrake, INT bBuoyant)
{
    const UBOOL bRootMotion = Mesh && Mesh->PreviousRMM != RMM_Ignore && !bForceRegularVelocity;
    if (bForceRMVelocity || (bRootMotion && Mesh->RootMotionMode == RMM_Accel)) {
        APawn::CalcVelocity(accelDir, deltaTime, maxSpeed, friction, bFluid, bBrake, bBuoyant);
        return;
    }

    const UBOOL bInCover = CoverType != CT_None && CurrentLink && CurrentSlotIdx >= 0;
    if (!bInCover || (Controller && Controller->bPreciseDestination) || Cast<ACoverLink_Stationary>(CurrentLink)) {
        const bool bAccelerates = Acceleration != MakeVector(0.f, 0.f, 0.f);
        if (bDoWalk2IdleTransitions && !bInCover && SpecialMove == SM_None && !bAccelerates && Velocity != MakeVector(0.f, 0.f, 0.f))
            SendEvent(this, WARFAREGAME_ConditionalMove2IdleTransition);
        else if (IsStopping(this) && bAccelerates)
            SendEvent(this, WARFAREGAME_Move2IdleTransitionFinished);
        APawn::CalcVelocity(accelDir, deltaTime, maxSpeed, friction, bFluid, bBrake, bBuoyant);
        RMVelocity = Velocity;
        return;
    }

    // the animation gives the speed when it moves the pawn
    const UBOOL bRootVelocity = bRootMotion && Mesh->RootMotionMode == RMM_Velocity;
    FLOAT speed = 0.f;
    if (bRootVelocity) {
        const FVector rootDelta = Mesh->RootMotionDelta.Translation;
        Mesh->RootMotionDelta.Translation = MakeVector(0.f, 0.f, 0.f);
        speed = Size(rootDelta) / deltaTime;
    }
    const FLOAT modifier = MaxSpeedModifier();
    FLOAT acceleration = AccelRate * modifier;
    if (bRootVelocity && acceleration - speed / deltaTime < 0.f)
        acceleration = speed / deltaTime;

    const UBOOL bTurns = bIsMirrored != bWantsToBeMirrored || bDoingMirrorTransition;
    FLOAT direction = !bIsInStationaryCover && !bTurns ? GetCoverMoveDirection(this) : 0.f;
    if (bDoWalk2IdleTransitions && SpecialMove == SM_None && direction == 0.f && Velocity != MakeVector(0.f, 0.f, 0.f))
        SendEvent(this, WARFAREGAME_ConditionalMove2IdleTransition);
    else if (IsStopping(this) && direction != 0.f)
        SendEvent(this, WARFAREGAME_Move2IdleTransitionFinished);
    if (!bIsInStationaryCover && IsStopping(this) && (KINDA_SMALL_NUMBER < speed || bForceMaxAccel))
        direction = bIsMirrored ? -1.f : 1.f;

    const FVector left = SlotLocation(CurrentLink, LeftSlotIdx);
    const FVector leftToRight = SlotLocation(CurrentLink, RightSlotIdx) - left;
    if (direction != 0.f && LeftSlotIdx != RightSlotIdx)
        CurrentSlotPct = Saturate(PlaceBetweenSlots(Location, left, leftToRight));
    if (!bRootVelocity)
        speed = modifier * maxSpeed;

    // cover that moves takes the pawn along before it goes anywhere itself
    FVector move = MakeVector(0.f, 0.f, 0.f);
    bool bOnLine = true;
    if (!CurrentLink->bStatic) {
        const FLOAT place = LeftSlotIdx != RightSlotIdx ? PlaceBetweenSlots(Location, left, leftToRight) : 0.f;
        move = left + leftToRight * CurrentSlotPct - Location;
        bOnLine = std::fabs(place - CurrentSlotPct) <= 0.1f && Size2D(move) <= CoverSnapDistance;
    }
    if (bOnLine && direction != 0.f) {
        const FLOAT distance = speed * direction * deltaTime;
        if (CurrentLink->bCircular)
            move = SafeNormal(Cross(MakeVector(0.f, 0.f, 1.f), SafeNormal(CurrentLink->CircularOrigin - Location))) * distance;
        else if (CurrentLink->Slots.Num() == 1 || LeftSlotIdx == RightSlotIdx)
            move = SlotLocation(CurrentLink, LeftSlotIdx) - Location;
        else if (CurrentLink->Slots.Num() >= 2)
            move = MoveAlongSlots(this, left, leftToRight, distance);
    }
    move.Z = 0.f;

    if (SizeSquared2D(move) <= KINDA_SMALL_NUMBER) {
        Acceleration = MakeVector(0.f, 0.f, 0.f);
        Velocity = MakeVector(0.f, 0.f, 0.f);
    } else {
        accelDir = SafeNormal(move);
        Velocity = Velocity - (Velocity - accelDir * Size(Velocity)) * deltaTime * friction;
        Velocity = Velocity * (1.f - static_cast<FLOAT>(bFluid) * deltaTime * friction) + accelDir * acceleration * deltaTime;
        const FLOAT needed = Size2D(move) / deltaTime;
        const FLOAT limit = speed - needed < 0.f ? speed : needed;
        if (limit * limit < SizeSquared(Velocity))
            Velocity = SafeNormal(Velocity) * limit;
    }
    RMVelocity = Velocity;
}

// 821f49c0
void AWarWeapon::GetActiveReloadValues(FLOAT& activeReloadStartTime, FLOAT& preReactionWindowDuration, FLOAT& superSweetSpotDuration,
    FLOAT& sweetSpotDuration)
{
    const AWarPawn* const pawn = Cast<AWarPawn>(Owner);
    if (!pawn)
        return;
    activeReloadStartTime = AR_PossibleSuccessStartPoint == -1.f ? ReloadDuration * 0.5f : AR_PossibleSuccessStartPoint;
    preReactionWindowDuration = AR_PreReactionWindowDuration == -1.f ? 0.25f : AR_PreReactionWindowDuration;
    superSweetSpotDuration = AR_SuperSweetSpotDuration == -1.f ? ActiveReload_SuperSweetSpotDurations.Value(pawn->ActiveReload_CurrTier) : 0.125f;
    sweetSpotDuration = AR_SweetSpotDuration == -1.f ? 0.25f : AR_SweetSpotDuration;
}

// 821f4a88: the time between the two presses of the reload button says how well it went
void AWarWeapon::DetermineActiveReloadSuccessOrFailure()
{
    // (nothing is given for a weapon without a pawn)
    FLOAT start = 0.f, preReaction = 0.f, superSweetSpot = 0.f, sweetSpot = 0.f;
    GetActiveReloadValues(start, preReaction, superSweetSpot, sweetSpot);
    const AWarPawn* const pawn = Cast<AWarPawn>(Owner);
    if (pawn && pawn->CoverType != CT_None) {
        preReaction *= 0.8f;
        superSweetSpot *= 1.2f;
        sweetSpot *= 1.2f;
    }

    struct {
        BITFIELD bValue : 1;
    } parms = {};
    const FLOAT time = GWorld->GetTimeSeconds() - AR_TimeReloadButtonWasPressed;
    if (start <= time && time <= start + superSweetSpot + sweetSpot) {
        parms.bValue = time <= start + superSweetSpot;
        SendEvent(this, WARFAREGAME_LocalActiveReloadSuccess, &parms);
        return;
    }
    // 821ce318
    parms.bValue = 1;
    SendEvent(this, WARFAREGAME_LocalFailedActiveReload, &parms);
}

// 821c5c20
UBOOL AWarPawn::IsValidTargetFor(const AController* controller) const
{
    if (bInStateReviving || !controller || Health <= 0 || bDeleteMe)
        return 0;
    if (!PlayerReplicationInfo || !controller->PlayerReplicationInfo || (WorldInfo->Game && !WorldInfo->Game->bTeamGame))
        return 1;
    return PlayerReplicationInfo->Team != controller->PlayerReplicationInfo->Team;
}

// 821ee408: bodies fall faster
FLOAT AWarPawn::GetGravityZ() { return Super::GetGravityZ() * (Health < 1 ? 2.f : 1.f); }

// 821ee480
void AWarPawn::NotifyBumpLevel(const FVector& hitLocation, const FVector& hitNormal)
{
    struct {
        FVector HitLocation, HitNormal;
    } parms = {hitLocation, hitNormal};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_BumpLevel), &parms);
    LastBumpTime = GWorld->GetWorldInfo()->TimeSeconds;
}

// 821f0128
void AWarPawn::TickSimulated(FLOAT deltaSeconds)
{
    if (!bHardAttach && Physics != PHYS_RigidBody && Physics != PHYS_Interpolating && SpecialMove && SpecialMoves(SpecialMove))
        SpecialMoves(SpecialMove)->PrePerformPhysics(deltaSeconds);
    Super::TickSimulated(deltaSeconds);
}

// 821f0c38
void AWarPawn::physicsRotation(FLOAT deltaTime, FVector oldVelocity)
{
    if (SpecialMove && SpecialMoves(SpecialMove) && SpecialMoves(SpecialMove)->bLockPawnRotation)
        return;
    Super::physicsRotation(deltaTime, oldVelocity);
}

// 821f1c58: a slot for each named node, with all its channels but the first
void AWarPawn::GetAnimControlSlotDesc(TArray<FAnimSlotDesc>& slotDescs)
{
    if (!Mesh)
        return;
    if (!Mesh->Animations) {
        appMsgf(0, TEXT("SkeletalMeshActorMAT has no AnimTree Instance."));
        return;
    }
    for (INT i = 0; i < BodyStanceNodes.Num(); i++) {
        const INT channels = BodyStanceNodes(i)->Children.Num() - 1;
        if (BodyStanceNodes(i)->NodeName == NAME_None || channels <= 0)
            continue;
        FAnimSlotDesc desc;
        desc.SlotName = BodyStanceNodes(i)->NodeName;
        desc.NumChannels = channels;
        slotDescs.AddItem(desc);
    }
}

static void RefreshPose(USkeletalMeshComponent* mesh)
{
    mesh->UpdateSkelPose(0.f, 0);
    if (mesh->bAttached)
        mesh->UpdateTransform();
}

// 821f1d58
void AWarPawn::PreviewBeginAnimControl(const TArray<UAnimSet*>& animSets)
{
    if (!Mesh)
        return;
    if (!Mesh->Animations && Mesh->AnimTreeTemplate)
        Mesh->Animations = Mesh->AnimTreeTemplate->CopyAnimTree(Mesh);
    MAT_BeginAnimControl(animSets);
    Mesh->InitAnimTree();
}

// 821f1de8
void AWarPawn::PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition)
{
    if (!Mesh)
        return;
    MAT_SetAnimPosition(slotName, channelIndex, inAnimSeqName, inPosition, 0);
    RefreshPose(Mesh);
}

// 821f1e78
void AWarPawn::PreviewFinishAnimControl()
{
    if (!Mesh)
        return;
    MAT_FinishAnimControl();
    Mesh->Animations = nullptr;
    RefreshPose(Mesh);
}

// 821fba20: the light at the muzzle pulses
void AWarWeapon::TickSpecial(FLOAT deltaSeconds)
{
    if (!MuzzleFlashLight || !MuzzleFlashLight->bEnabled)
        return;
    const AWarWeapon* const defaults = Cast<AWarWeapon>(Class->GetDefaultObject());
    if (!defaults || !defaults->MuzzleFlashLight)
        return;
    const FLOAT pulse = std::clamp(MuzzleLightPulseExp * std::cos(MuzzleLightPulseTime), 0.f, 1.f);
    MuzzleFlashLight->Brightness = defaults->MuzzleFlashLight->Brightness * pulse;
    MuzzleFlashLight->bDirty = 1;
    MuzzleLightPulseTime += MuzzleLightPulseFreq * deltaSeconds;
}
