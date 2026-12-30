// what controllers see and hear, and the goals they walk to on the way to a goal.
#include "PortStages.h"
#include "UnNames.h"
#include "UnNavigation.h"

namespace {

FLOAT RandomFraction() { return appRand() * (1.f / 32767.f); }

// 82c12e20: the first steps the current SetPath already tried
AActor* TriedGoals[4];

}

// 8239a150: checks that may be skipped are left out more often the farther the pawn is
UBOOL AController::CanSee(APawn* other, UBOOL bMaySkipChecks)
{
    if (!other || !Pawn || other->IsInvisible())
        return 0;
    if (other == Enemy)
        return LineOfSightTo(other);
    bLOSflag = !bLOSflag;
    const FVector delta = other->Location - Pawn->Location;
    const FLOAT distSquared = SizeSquared(delta);
    const FLOAT sightRadius = Pawn->SightRadius;
    if (distSquared > sightRadius * sightRadius)
        return 0;
    const FLOAT dist = std::sqrt(distSquared);
    if (bMaySkipChecks && RandomFraction() * dist > sightRadius * 0.1f)
        return 0;

    FVector dir = SafeNormal(delta);
    const FVector look = MakeRotationMatrix(Rotation).XPlane;
    if (Dot(look, dir) < Pawn->PeripheralVision)
        return 0;
    // pawns above or below are noticed later
    if (bMaySkipChecks && bSlowerZAcquire && RandomFraction() * dist > sightRadius * 0.1f) {
        dir.Z *= 2.f;
        dir = SafeNormal(dir);
        if (Dot(look, dir) < Pawn->PeripheralVision)
            return 0;
        if (RandomFraction() * dist < std::fabs(other->Location.Z - Pawn->Location.Z))
            return 0;
    }
    return LineOfSightTo(other, bMaySkipChecks);
}

// 8239a958
UBOOL AController::LineOfSightTo(AActor* other, INT useLOSFlag, FVector* location)
{
    if (!other)
        return 0;
    FVector view;
    if (location) {
        view = *location;
    } else {
        AActor* const viewTarget = GetViewTarget();
        view = viewTarget->Location;
        if (viewTarget == Pawn)
            view.Z += Pawn->BaseEyeHeight;
    }
    FLOAT radius, height;
    other->GetBoundingCylinder(radius, height);
    const FVector& at = other->Location;
    FCheckResult hit;
    const auto visible = [&](const FVector& point) {
        GWorld->SingleLineCheck(hit, this, point, view, TRACE_StaticSight);
        return !hit.Actor || hit.Actor == other;
    };

    if (other == Enemy) {
        if (visible(at) || visible(MakeVector(at.X, at.Y, at.Z + Enemy->BaseEyeHeight))) {
            UpdateEnemyInfo(Enemy);
            return 1;
        }
        if (radius / SizeSquared(at - view) * radius < 0.0001f)
            return 0;
    } else {
        if (visible(at))
            return 1;
        const FLOAT distSquared = SizeSquared(at - view);
        if (distSquared > 64000000.f)
            return 0;
        if ((!bIsPlayer || !other->GetAPawn()) && distSquared > 4000000.f)
            return 0;
        if ((!useLOSFlag || !bLOSflag) && visible(MakeVector(at.X, at.Y, at.Z + height)))
            return 1;
        if (useLOSFlag && !bLOSflag)
            return 0;
        if (radius / distSquared * radius < 0.00015f)
            return 0;
    }

    // the sides. the original measures the corners from the world's origin, not from the viewer, and never tries the last one.
    const FVector corners[4] = {
        MakeVector(at.X - radius, at.Y + radius, at.Z),
        MakeVector(at.X + radius, at.Y + radius, at.Z),
        MakeVector(at.X - radius, at.Y - radius, at.Z),
        MakeVector(at.X + radius, at.Y - radius, at.Z),
    };
    INT nearest = 0, farthest = 0;
    FLOAT nearestDist = SizeSquared(corners[0]), farthestDist = nearestDist;
    for (INT i = 1; i < 4; i++) {
        const FLOAT dist = SizeSquared(corners[i]);
        if (dist > farthestDist) {
            farthestDist = dist;
            farthest = i;
        } else if (dist < nearestDist) {
            nearestDist = dist;
            nearest = i;
        }
    }
    for (INT i = 0; i < 3; i++)
        if (i != nearest && i != farthest && visible(corners[i]))
            return 1;
    return 0;
}

// 8239aee0
UBOOL AController::CanHear(const FVector& noiseLocation, FLOAT loudness, AActor* other, FName noiseType)
{
    if (bUsePlayerHearing || !other->Instigator || !other->Instigator->Controller || !Pawn)
        return 0;
    const FLOAT distSquared = SizeSquared(Pawn->Location - noiseLocation);
    const FLOAT alertness = Pawn->Alertness + 1.f;
    const FLOAT perceived = Pawn->HearingThreshold * Pawn->HearingThreshold * loudness * (-alertness >= 0.f ? 0.f : alertness);
    if (perceived < distSquared)
        return 0;
    if (!Pawn->bLOSHearing)
        return 1;
    FCheckResult hit;
    const FVector ears = MakeVector(Pawn->Location.X, Pawn->Location.Y, Pawn->Location.Z + Pawn->BaseEyeHeight);
    GWorld->SingleLineCheck(hit, this, noiseLocation, ears, TRACE_Level);
    if (hit.Time == 1.f)
        return 1;
    return Pawn->bMuffledHearing && !(perceived < distSquared * 0.25f);
}

// 8239b0d8
void AController::ShowSelf()
{
    if (!Pawn)
        return;
    STAGE_SCOPE("ai: who sees whom");
    for (AController* c = GWorld->GetWorldInfo()->ControllerList; c; c = c->NextController) {
        if (c == this || !c->ShouldCheckVisibilityOf(this) || !c->CanSee(Pawn, 1))
            continue;
        if (!c->IsProbing(bIsPlayer ? NAME_SeePlayer : NAME_SeeMonster))
            continue;
        APawn* seen = Pawn;
        c->ProcessEvent(c->FindFunctionChecked(bIsPlayer ? ENGINE_SeePlayer : ENGINE_SeeMonster), &seen);
    }
}

// 8239b220
UBOOL AController::ShouldCheckVisibilityOf(AController* other)
{
    if ((!bIsPlayer && !other->bIsPlayer) || !(SightCounter < 0.f))
        return 0;
    if (!IsProbing(other->bIsPlayer ? NAME_SeePlayer : NAME_SeeMonster))
        return 0;
    if (bSeeFriendly || (WorldInfo->Game && !WorldInfo->Game->bTeamGame))
        return 1;
    return !PlayerReplicationInfo || !PlayerReplicationInfo->Team || !other->PlayerReplicationInfo || !other->PlayerReplicationInfo->Team
        || PlayerReplicationInfo->Team != other->PlayerReplicationInfo->Team;
}

// 8239b328: the first step of the route, or a goal that has to be reached before it
AActor* AController::SetPath(UBOOL bInitialPath)
{
    if (!RouteCache.Num())
        return nullptr;
    AActor* path = RouteCache(0);
    if (!Pawn->ValidAnchor())
        return path;

    if (bInitialPath) {
        for (AActor*& tried : TriedGoals)
            tried = nullptr;
        if (RouteGoal != GoalList[0]) {
            GoalList[0] = RouteGoal;
            GoalList[1] = GoalList[2] = GoalList[3] = nullptr;
        } else if (GoalList[1]) {
            // go on with the last goal of the detour
            INT last = 1;
            while (last < 3 && GoalList[last + 1])
                last++;
            AActor* const goal = GoalList[last];
            if (Pawn->actorReachable(goal)) {
                GoalList[last] = nullptr;
                bPreparingMove = 0;
                return goal;
            }
            const UBOOL wasPreparing = bPreparingMove;
            bPreparingMove = 0;
            if (Pawn->findPathToward(goal, goal->Location, nullptr, 0.f, 0, 1e7f, 0) > 0.f)
                path = SetPath(0);
            else
                bPreparingMove = wasPreparing;
        }
    } else {
        for (AActor*& goal : GoalList) {
            if (goal == RouteGoal)
                break;
            if (!goal) {
                goal = RouteGoal;
                break;
            }
        }
    }

    for (AActor*& tried : TriedGoals) {
        if (!tried) {
            tried = path;
            break;
        }
        if (tried == path)
            return path;
    }
    return path && path->IsProbing(NAME_SpecialHandling) ? HandleSpecial(path) : path;
}

// 8239b6a0: asks the path where to go first, a switch for example
AActor* AController::HandleSpecial(AActor* bestPath)
{
    if (!bCanDoSpecial || GoalList[3])
        return bestPath;
    AActor* goal = nullptr;
    if (bestPath->IsProbing(NAME_SpecialHandling)) {
        struct {
            APawn* Other;
            AActor* ReturnValue;
        } parms = {Pawn, nullptr};
        bestPath->ProcessEvent(bestPath->FindFunctionChecked(ENGINE_SpecialHandling), &parms);
        goal = parms.ReturnValue;
    }
    if (!goal || goal == bestPath)
        return bestPath;
    const UBOOL wasPreparing = bPreparingMove;
    bPreparingMove = 0;
    if (Pawn->actorReachable(goal))
        return goal;
    if (Pawn->findPathToward(goal, goal->Location, nullptr, 0.f, 0, 1e7f, 0) > 0.f)
        return SetPath(0);
    bPreparingMove = wasPreparing;
    return bestPath;
}

// 8239b820: vehicles cannot get closer, and a goal that is a pawn or that falls moves on anyway
UBOOL AAIController::AcceptNearbyPath(AActor* goal)
{
    return Cast<AVehicle>(Pawn) || (goal && (goal->GetAPawn() || goal->Physics == PHYS_Falling));
}

// 8239bd08
void AAIController::AdjustFromWall(FVector hitNormal, AActor* hitActor)
{
    if (!bAdjustFromWalls || (StateFrame->LatentAction != AI_PollMoveTo && StateFrame->LatentAction != AI_PollMoveToward))
        return;
    if (!bAdjusting) {
        Pawn->SerpentineDir = Pawn->SerpentineDir * -1.f;
        if (Pawn->PickWallAdjust(hitNormal, hitActor))
            return;
    }
    MoveTimer = -1.f;
}
