// how the drone finds and rates cover, and where the members of a squad go.
#include <cmath>

#include "UnNavigation.h"
#include "UnOctree.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

namespace {

// how far a search goes in one move, and the least gain of a new cover
constexpr FLOAT kMaxMove = 1572.f;
constexpr FLOAT kGoodMove = 786.f;
constexpr FLOAT kMinGain = 393.f;

FLOAT Distance(const FVector& a, const FVector& b) { return std::sqrt(SizeSquared(a - b)); }

// what all searches ask of a cover slot, null when it is not to be used
ACoverSlotMarker* GetUsableMarker(ANavigationPoint* nav, APawn* seeker, AWarAI_Drone*& drone)
{
    if (nav == seeker->Anchor)
        return nullptr;
    ACoverSlotMarker* marker = Cast<ACoverSlotMarker>(nav);
    if (!marker || !marker->OwningSlot.Link || marker->FearCost > 0)
        return nullptr;
    drone = Cast<AWarAI_Drone>(seeker->Controller);
    if (!AWarAI_Drone::IsValidCover(marker->OwningSlot)
        || !marker->OwningSlot.Link->IsValidClaim(drone, marker->OwningSlot.SlotIdx, 0, 0))
        return nullptr;
    return marker;
}

// a cover on the other side of an enemy is worth a tenth
FLOAT ReduceForPassingEnemies(FLOAT rating, const AWarAI_Drone* drone, const ACoverSlotMarker* marker, const APawn* seeker)
{
    for (INT i = 0; i < drone->EnemyList.Num(); i++) {
        const APawn* enemy = drone->EnemyList(i).Pawn;
        if (enemy && Dot(SafeNormal(seeker->Location - enemy->Location), SafeNormal(marker->Location - enemy->Location)) < -0.1f)
            rating *= 0.1f;
    }
    return rating;
}

// 821a8e30: cover against the berserker, near the goal's pawn but not too near
FLOAT CoverFromBerzerkerWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight)
{
    if (nav == seeker->Anchor)
        return -1.f;
    AWarAI_Drone* drone = Cast<AWarAI_Drone>(seeker->Controller);
    const AController* goal = Cast<AController>(drone->SearchGoalActor);
    const APawn* enemy = seeker->Controller->Enemy;
    ACoverSlotMarker* marker = Cast<ACoverSlotMarker>(nav);
    if (!marker || !marker->OwningSlot.Link || !goal || !goal->Pawn || !enemy || !AWarAI_Drone::IsValidCover(marker->OwningSlot)
        || !marker->OwningSlot.Link->IsValidClaim(drone, marker->OwningSlot.SlotIdx, 0, 0))
        return -1.f;
    const FLOAT goalDistance = SizeSquared(marker->Location - goal->Pawn->Location);
    if (goalDistance < Square(768.f) || goalDistance > Square(1400.f))
        return -1.f;
    FLOAT rating = SizeSquared(marker->Location - enemy->Location) * (1.f / Square(768.f));
    if (!(rating < bestWeight))
        drone->AdjustMarkerRating(marker, bestWeight, rating);
    return rating;
}

// 821a8fc8
FLOAT CoverNearGoalWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight)
{
    AWarAI_Drone* drone;
    ACoverSlotMarker* marker = GetUsableMarker(nav, seeker, drone);
    if (!marker)
        return -1.f;
    const FLOAT goalDistance = SizeSquared(drone->SearchGoalActor->Location - marker->Location);
    if (goalDistance > Square(drone->TetherDistance)
        || (!drone->bSkipMinMoveDistCheck && SizeSquared(marker->Location - seeker->Location) < Square(256.f)))
        return -1.f;
    FLOAT rating = (1.f - goalDistance / Square(drone->TetherDistance)) * 0.5f;
    if (!(rating < bestWeight))
        drone->AdjustMarkerRating(marker, bestWeight, rating);
    return rating;
}

// 821a9160
FLOAT CoverAwayFromGoalWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight)
{
    AWarAI_Drone* drone;
    ACoverSlotMarker* marker = GetUsableMarker(nav, seeker, drone);
    if (!marker)
        return -1.f;
    const AActor* goal = drone->SearchGoalActor;
    FLOAT move = Distance(marker->Location, seeker->Location);
    const FLOAT markerDistance = Distance(goal->Location, marker->Location);
    const FLOAT seekerDistance = Distance(goal->Location, seeker->Location);
    if (!(move < kMaxMove) || !(seekerDistance + kMinGain < markerDistance))
        return -1.f;
    if (move > kGoodMove)
        move -= kGoodMove;
    FLOAT rating = ((markerDistance - seekerDistance) * (1.f / (2.f * kMaxMove)) + (1.f - move * (1.f / kGoodMove)) * 0.5f) * 0.5f;
    if (rating < bestWeight)
        return rating;
    rating = ReduceForPassingEnemies(rating, drone, marker, seeker);
    if (!(rating < bestWeight))
        drone->AdjustMarkerRating(marker, bestWeight, rating);
    return rating;
}

// 821a9510
FLOAT CoverTowardsGoalWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight)
{
    AWarAI_Drone* drone;
    ACoverSlotMarker* marker = GetUsableMarker(nav, seeker, drone);
    if (!marker)
        return -1.f;
    const AActor* goal = drone->SearchGoalActor;
    FLOAT move = Distance(marker->Location, seeker->Location);
    const FLOAT markerDistance = Distance(goal->Location, marker->Location);
    const FLOAT seekerDistance = Distance(goal->Location, seeker->Location);
    const bool nearer = markerDistance < seekerDistance - kMinGain;
    if (!(move < kMaxMove) || (!drone->bSkipMinMoveDistCheck && !nearer))
        return -1.f;
    if (move > kGoodMove)
        move -= kGoodMove;
    FLOAT moveRating = (1.f - move * (1.f / kGoodMove)) * 0.5f;
    if (nearer)
        moveRating *= 0.5f;
    FLOAT rating = ((1.f - markerDistance / seekerDistance) * 0.5f + moveRating) * 0.5f;
    if (rating < bestWeight)
        return rating;
    rating = ReduceForPassingEnemies(rating, drone, marker, seeker);
    if (!(rating < bestWeight))
        drone->AdjustMarkerRating(marker, bestWeight, rating);
    return rating;
}

constexpr FLOAT kSquadDistanceScale = 1.f / (2048.f * 2048.f);
FLOAT GSquadPositionBias = 1.1f; // 82bc64b0

// 821ab1e8: also writes the best point of every place of the formation
FLOAT SquadPositionWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight)
{
    AActor* searcher;
    if (const AWarAI_Drone* leader = Cast<AWarAI_Drone>(seeker->Controller))
        searcher = leader->SearchGoalActor;
    else if (const AWarPC* player = Cast<AWarPC>(seeker->Controller))
        searcher = player->SearchGoalActor;
    else
        return 1.f;
    AWarAI_Drone* drone = Cast<AWarAI_Drone>(searcher);
    if (!drone || !drone->Pawn)
        return 1.f;
    if ((drone->Pawn->Anchor && drone->Pawn->Anchor->NetworkID != nav->NetworkID) || nav == drone->SearchGoalActor
        || (nav->AnchoredPawn && nav->AnchoredPawn != drone->Pawn) || nav->FearCost > 0)
        return -1.f;

    TArray<FFormationPosition>& positions = drone->SquadFormation->Positions;
    INT best = -1;
    FLOAT weight = 0.f;
    if (drone->SearchIndex < 0) {
        for (INT i = 0; i < positions.Num(); i++) {
            if (!positions(i).AI)
                continue;
            const FLOAT w = GSquadPositionBias - SizeSquared(nav->Location - positions(i).IdealPosition) * kSquadDistanceScale;
            if (w > weight && w > positions(i).BestWeight) {
                best = i;
                weight = w;
            }
        }
    } else {
        const FFormationPosition& position = positions(drone->SearchIndex);
        weight = GSquadPositionBias - SizeSquared(nav->Location - position.IdealPosition) * kSquadDistanceScale;
        if (weight > 0.f && weight > position.BestWeight)
            best = drone->SearchIndex;
    }
    if (best >= 0 && weight > 0.f) {
        positions(best).BestWeight = weight;
        positions(best).Nav = nav;
    }
    return 1.f - SizeSquared(nav->Location - drone->SearchGoalActor->Location) * kSquadDistanceScale;
}

FOctreeNodeBounds RootNodeBounds = {{0.f, 0.f, 0.f}, 262144.f}; // 82bbe1c4

}

// 821c2910
void FNavigationOctree::RadiusCheck(const FVector& point, FLOAT radius, TArray<FNavigationOctreeObject*>& objects)
{
    const FVector size = MakeVector(radius, radius, radius);
    FBox extent;
    extent.Min = point - size;
    extent.Max = point + size;
    extent.IsValid = 1;
    RootNode->RadiusCheck(point, radius * radius, extent, objects, RootNodeBounds);
}

// 821ac2b0
UBOOL AWarAI_Drone::IsValidCover(const FCoverInfo& testCover)
{
    const ACoverLink* link = testCover.Link;
    return testCover.SlotIdx >= 0 && testCover.SlotIdx < link->Slots.Num() && !link->bPlayerOnly && !link->bCircular
        && link->Slots(testCover.SlotIdx).bEnabled;
}

// 821ac240
UBOOL AWarAI_Drone::HasValidCover()
{
    return Cover.Link && IsValidCover(Cover) && Cover.Link->IsValidClaim(this, Cover.SlotIdx, 0, 0);
}

// 821a98e0
UBOOL AWarAI_Drone::IsWithinCoverGroup(FCoverInfo testCover)
{
    if (!testCover.Link)
        return 0;
    if (CoverGroupList.Num() < 1)
        return 1;
    for (INT i = 0; i < CoverGroupList.Num(); i++) {
        const ACoverGroup* group = CoverGroupList(i);
        if (!group)
            continue;
        for (INT j = 0; j < group->CoverLinkRefs.Num(); j++) {
            if (group->CoverLinkRefs(j).Nav == testCover.Link)
                return 1;
        }
    }
    return 0;
}

// 821ac4a8
UBOOL AWarAI_Drone::GetNavigationPointsNear(FVector chkLocation, FLOAT chkDistance, TArray<ANavigationPoint*>& nodes)
{
    nodes.Empty();
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        if (!nav->bBlocked && Distance(nav->Location, chkLocation) <= chkDistance)
            nodes.AddItem(nav);
    }
    return nodes.Num() > 0;
}

// 821ab8b0
UBOOL AWarAI_Drone::GetPlayerCover(AWarPawn* chkPlayer, FCoverInfo& outCover, UBOOL bCanGuess)
{
    outCover.Link = nullptr;
    outCover.SlotIdx = -1;
    if (!chkPlayer || Cast<AVehicle>(chkPlayer->Owner))
        return 0;
    for (INT i = 0; i < EnemyList.Num(); i++) {
        if (EnemyList(i).Pawn == chkPlayer) {
            outCover = EnemyList(i).Cover;
            if (outCover.Link)
                return 1;
            break;
        }
    }
    if (AWarAI_Drone* other = Cast<AWarAI_Drone>(chkPlayer->Controller)) {
        if (other->HasValidCover()) {
            outCover = other->Cover;
            return 1;
        }
        if (other->CoverGoal.Link && IsValidCover(other->CoverGoal)) {
            outCover = other->CoverGoal;
            return 1;
        }
    }
    if (!bCanGuess)
        return 0;
    chkPlayer->GuessAtCover(outCover);
    return outCover.Link != nullptr;
}

// 821ad360: removes the enemies that are gone from the list
UBOOL AWarAI_Drone::IsCoverExposedToAnEnemy(FCoverInfo testCover, APawn* testEnemy, UBOOL bActualLocation)
{
    if (!testCover.Link || testCover.SlotIdx < 0 || testCover.SlotIdx >= testCover.Link->Slots.Num())
        return 0;
    const FVector slotLocation = testCover.Link->GetSlotLocation(testCover.SlotIdx);
    const FMatrix axes = MakeRotationMatrix(testCover.Link->GetSlotRotation(testCover.SlotIdx));
    const FCoverSlot& slot = testCover.Link->Slots(testCover.SlotIdx);

    UBOOL exposed = 0;
    for (INT i = 0; i < EnemyList.Num() && !exposed; i++) {
        APawn* enemy = EnemyList(i).Pawn;
        if (!enemy) {
            EnemyList.Remove(i--);
            continue;
        }
        if ((testEnemy && testEnemy != enemy) || !enemy->IsValidTargetFor(this))
            continue;

        FCoverInfo enemyCover = {nullptr, -1};
        AWarPawn* enemyPawn = Cast<AWarPawn>(enemy);
        FVector enemyLocation;
        if (bActualLocation) {
            enemyLocation = enemy->Location;
            if (enemyPawn && enemyPawn->CoverType != CT_None && enemyPawn->CurrentLink && enemyPawn->CurrentSlotIdx >= 0) {
                enemyCover.Link = enemyPawn->CurrentLink;
                enemyCover.SlotIdx = enemyPawn->CurrentSlotIdx;
            }
        } else {
            enemyLocation = GetEnemyLocationByIndex(i, LT_Known);
            if (enemyPawn)
                GetPlayerCover(enemyPawn, enemyCover, 0);
        }
        if (enemyCover.Link)
            exposed = testCover.Link->IsExposedTo(testCover.SlotIdx, enemyCover);
        if (exposed)
            break;

        const FVector delta = enemyLocation - slotLocation;
        const FVector direction = SafeNormal(delta);
        const FLOAT side = Dot(direction, MakeVector(axes.YPlane.X, axes.YPlane.Y, axes.YPlane.Z));
        // the cover protects less on the side the slot leans to, and against a weapon of short range
        FLOAT minimum = 0.4f;
        if ((slot.bLeanLeft && side < -0.25f) || (slot.bLeanRight && side > 0.25f))
            minimum = 0.85f;
        const AWarWeapon* weapon = Cast<AWarWeapon>(enemy->Weapon);
        if (weapon && !(SizeSquared(delta) < Square(weapon->Range_Medium)))
            minimum *= 0.75f;
        if (!(Dot(direction, MakeVector(axes.XPlane.X, axes.XPlane.Y, axes.XPlane.Z)) > minimum))
            exposed = 1;
    }
    return exposed;
}

// 821a9968: stops as soon as the rating is under the best one
void AWarAI_Drone::AdjustMarkerRating(ACoverSlotMarker* marker, FLOAT bestRating, FLOAT& rating)
{
    if (!marker || !Pawn || !marker->OwningSlot.Link || marker->OwningSlot.SlotIdx < 0
        || marker->OwningSlot.SlotIdx >= marker->OwningSlot.Link->Slots.Num()) {
        rating = 0.f;
        return;
    }
    ACoverLink* link = marker->OwningSlot.Link;
    const INT slotIdx = marker->OwningSlot.SlotIdx;

    if (CoverGroupList.Num() > 0)
        rating *= IsWithinCoverGroup(marker->OwningSlot) ? 1.35f : 0.5f;
    if (TetherActor) {
        const FLOAT gain = Distance(TetherActor->Location, Pawn->Location) / Distance(TetherActor->Location, marker->Location);
        rating *= gain < 0.5f ? 0.5f : gain < 1.5f ? gain : 1.5f;
    }
    if (CombatMood == CM_Normal && eventGetDistanceFromSquadLeader(marker->Location) > 512.f)
        rating *= 0.5f;
    if (rating < bestRating)
        return;

    if (IsCoverExposedToAnEnemy(marker->OwningSlot, nullptr, 1))
        rating *= 0.01f;
    if (rating < bestRating)
        return;

    if (EnemyList.Num() > 0) {
        if (!link->Slots(slotIdx).FireLinks.Num()) {
            rating *= 0.1f;
        } else {
            for (INT i = 0; i < EnemyList.Num(); i++) {
                const APawn* enemy = EnemyList(i).Pawn;
                if (!enemy || !enemy->IsValidTargetFor(this))
                    continue;
                const FLOAT distance = Distance(enemy->Location, marker->Location);
                if (distance < EnemyDistance_Medium) {
                    rating *= distance < EnemyDistance_Short ? 0.2f : 0.45f;
                    break;
                }
            }
            for (INT i = 0; i < EnemyList.Num(); i++) {
                AWarPawn* enemy = Cast<AWarPawn>(EnemyList(i).Pawn);
                FCoverInfo enemyCover;
                if (enemy && enemy->IsValidTargetFor(this) && GetPlayerCover(enemy, enemyCover, 1) && link->HasFireLinkTo(slotIdx, enemyCover))
                    rating *= 1.25f;
            }
        }
    }
    if (rating < bestRating)
        return;

    // spreads the squad
    UBOOL friendNear = 0;
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController) {
        AWarPawn* other = Cast<AWarPawn>(controller->Pawn);
        FCoverInfo otherCover;
        if (controller == this || !other || !other->PlayerReplicationInfo || other->PlayerReplicationInfo->Team != PlayerReplicationInfo->Team
            || !GetPlayerCover(other, otherCover, 1))
            continue;
        const FVector location = otherCover.SlotIdx >= 0 ? otherCover.Link->GetSlotLocation(otherCover.SlotIdx) : otherCover.Link->Location;
        if (!(Distance(location, marker->Location) > 256.f)) {
            friendNear = 1;
            rating *= 0.65f;
        }
    }
    if (!friendNear)
        rating *= 1.25f;
}

// 821ad6a0
FLOAT AWarAI_Drone::ReduceCoverRating(FLOAT rating, FCoverInfo testCover, ACoverGroup* group)
{
    if (!(rating > 0.f) || !testCover.Link)
        return rating;
    ACoverLink* link = testCover.Link;
    const FVector location = testCover.SlotIdx >= 0 ? link->GetSlotLocation(testCover.SlotIdx) : link->Location;
    if (!bIgnoreFireLinks) {
        if (EnemyList.Num() > 0) {
            const FCoverSlot& slot = link->Slots(testCover.SlotIdx);
            if (!slot.FireLinks.Num() && !slot.RejectedFireLinks.Num()) {
                if (Cover.Link)
                    return -1.f;
                rating *= 0.1f;
            }
        }
        if (FireTarget == Enemy && Enemy) {
            UBOOL hasAction = 1;
            if (group || TetherActor) {
                hasAction = eventGetCoverAction(testCover, nullptr, 0, 0, 1, FName());
            } else {
                FCoverInfo enemyCover;
                if (GetPlayerCover(Cast<AWarPawn>(FireTarget), enemyCover, 1))
                    hasAction = link->HasFireLinkTo(testCover.SlotIdx, enemyCover);
            }
            if (!hasAction) {
                if (Cover.Link)
                    return -1.f;
                rating *= 0.1f;
            }
        }
    }
    if (!group && std::fabs(location.Z - Pawn->Location.Z) > 256.f)
        rating *= 0.1f;
    return IsCoverExposedToAnEnemy(testCover, nullptr, 0) ? -1.f : rating;
}

// 821ab058
UBOOL AWarAI_Drone::FindCover(BYTE type, AActor* goalActor, FCoverInfo& outCover)
{
    outCover.Link = nullptr;
    outCover.SlotIdx = -1;
    if (!goalActor || !Pawn)
        return 0;
    SearchGoalActor = goalActor;
    const BYTE searchType = Pawn->PathSearchType;
    Pawn->PathSearchType = PST_Breadth;
    NodeEvaluator weight = CoverTowardsGoalWeight;
    if (type == SearchType_Away)
        weight = CoverAwayFromGoalWeight;
    else if (type == SearchType_Near)
        weight = CoverNearGoalWeight;
    else if (type == SearchType_vsBerzerker)
        weight = CoverFromBerzerkerWeight;
    bSkipMinMoveDistCheck = !HasValidCover();
    if (Pawn->findPathToward(nullptr, FVector{}, weight, 0.f, 0, 0.f, 0) > 0.f) {
        SetPath(1);
        if (const ACoverSlotMarker* marker = Cast<ACoverSlotMarker>(RouteCache(RouteCache.Num() - 1)))
            outCover = marker->OwningSlot;
    }
    Pawn->PathSearchType = searchType;
    return outCover.Link && outCover.SlotIdx != -1;
}

// 821ab688
AActor* AWarSquadFormation::GetSquadLeaderPosition()
{
    if (!Leader || !Leader->Pawn)
        return nullptr;
    if (const AWarAI_Drone* drone = Cast<AWarAI_Drone>(Leader)) {
        if (drone->MoveAction && drone->TetherActor)
            return drone->TetherActor;
        if (drone->bMovingToGoal && drone->MoveGoal)
            return drone->MoveGoal;
        if (Leader->Pawn->Anchor)
            return Leader->Pawn->Anchor;
    }
    FLOAT distance = 0.f;
    Leader->Pawn->SetAnchor(Leader->Pawn->GetBestAnchor(Leader->Pawn, Leader->Pawn->Location, 1, 0, distance));
    if (Leader->Pawn->Anchor)
        return Leader->Pawn->Anchor;
    return Leader->Pawn;
}

// 821ab438: one search from the leader's place rates the points around every place of the formation
void AWarAI_Drone::FindSquadPosition(AController* leader, INT posIdx)
{
    if (!leader->Pawn)
        return;
    SearchGoalActor = SquadFormation->GetSquadLeaderPosition();
    if (!SearchGoalActor)
        return;
    for (INT i = 0; i < SquadFormation->Positions.Num(); i++) {
        FFormationPosition& position = SquadFormation->Positions(i);
        if (position.AI) {
            position.BestWeight = 0.f;
            position.Nav = nullptr;
            position.LastUpdateTime = WorldInfo->TimeSeconds;
            position.LastUpdatePosition = SearchGoalActor->Location;
        }
    }
    if (AWarAI_Drone* drone = Cast<AWarAI_Drone>(leader))
        drone->SearchGoalActor = this;
    else if (AWarPC* player = Cast<AWarPC>(leader))
        player->SearchGoalActor = this;
    else
        return;

    const BYTE searchType = leader->Pawn->PathSearchType;
    leader->Pawn->PathSearchType = PST_Breadth;
    ANavigationPoint* anchor = leader->Pawn->Anchor;
    ANavigationPoint* start = Cast<ANavigationPoint>(SearchGoalActor);
    if (!start) {
        FLOAT distance = 0.f;
        start = leader->Pawn->GetBestAnchor(leader->Pawn, SearchGoalActor->Location, 1, 0, distance);
    }
    leader->Pawn->SetAnchor(start);
    if (leader->Pawn->Anchor)
        leader->Pawn->bForceKeepAnchor = 1;
    leader->Pawn->findPathToward(nullptr, FVector{}, SquadPositionWeight, 0.f, 0, 0.f, 0);
    leader->Pawn->bForceKeepAnchor = 0;
    leader->Pawn->SetAnchor(anchor);
    leader->Pawn->PathSearchType = searchType;
}

// 821f4548: the near slot the pawn looks at most, kept for 0.3 seconds
UBOOL AWarPawn::GuessAtCover(FCoverInfo& outCover)
{
    if (WorldInfo->TimeSeconds - LastCoverGuessTime < 0.3f) {
        outCover = CachedCoverGuess;
        return outCover.Link != nullptr;
    }
    outCover.Link = nullptr;
    outCover.SlotIdx = -1;
    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->RadiusCheck(Location, 256.f, objects);
    FLOAT best = -1.f;
    for (INT i = 0; i < objects.Num(); i++) {
        const ACoverSlotMarker* marker = Cast<ACoverSlotMarker>(objects(i)->Owner);
        if (!marker || !marker->OwningSlot.Link || marker->OwningSlot.SlotIdx < 0
            || marker->OwningSlot.SlotIdx >= marker->OwningSlot.Link->Slots.Num()
            || !marker->OwningSlot.Link->Slots(marker->OwningSlot.SlotIdx).bEnabled)
            continue;
        const FVector delta = marker->Location - Location;
        const FLOAT nearness = 1.f - std::sqrt(SizeSquared(delta)) * (1.f / 256.f);
        const FLOAT rating = Dot(SafeNormal(delta), RotatorVector(Rotation)) + nearness;
        if (rating > best) {
            outCover = marker->OwningSlot;
            best = rating;
        }
    }
    CachedCoverGuess = outCover;
    LastCoverGuessTime = WorldInfo->TimeSeconds;
    return outCover.Link != nullptr;
}

// 821e5df0
void AWarAI_Drone::execGetNavigationPointsNear(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, chkLocation);
    P_GET_FLOAT(chkDistance);
    P_GET_REF(TArray<ANavigationPoint*>, nodes, TArray<ANavigationPoint*>());
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetNavigationPointsNear(chkLocation, chkDistance, *nodes);
}

// 821e67e8
void AWarAI_Drone::execIsMeleeRange(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, testLocation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Pawn && !(SizeSquared(testLocation - Pawn->Location) > Square(EnemyDistance_Melee));
}

// 821e68d0
void AWarAI_Drone::execIsValidCover(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FCoverInfo, testCover);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = testCover->Link && IsValidCover(*testCover);
}

// 821e69c8
void AWarAI_Drone::execHasValidCover(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasValidCover();
}

// 821e6a48
void AWarAI_Drone::execIsWithinCoverGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FCoverInfo, testCover);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsWithinCoverGroup(testCover);
}

// 821e6ae8
void AWarAI_Drone::execFindCover(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(type);
    P_GET_OBJECT(AActor, goalActor);
    P_GET_STRUCT_REF(FCoverInfo, outCover);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FindCover(type, goalActor, *outCover);
}

// 821e6c38
void AWarAI_Drone::execFindSquadPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AController, leader);
    P_GET_INT(posIdx);
    P_FINISH;
    FindSquadPosition(leader, posIdx);
}

// 821e6d18
void AWarAI_Drone::execAdjustMarkerRating(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ACoverSlotMarker, marker);
    P_GET_FLOAT(bestRating);
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
    P_GET_FLOAT_REF(rating);
    P_FINISH;
    AdjustMarkerRating(marker, bestRating, *rating);
}

// 821e6e88
void AWarAI_Drone::execIsCoverExposedToAnEnemy(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FCoverInfo, testCover);
    P_GET_OPTX(APawn*, testEnemy, nullptr);
    P_GET_UBOOL_OPTX(bActualLocation, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsCoverExposedToAnEnemy(testCover, testEnemy, bActualLocation);
}

// 821e6fc0
void AWarAI_Drone::execReduceCoverRating(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(rating);
    P_GET_STRUCT(FCoverInfo, testCover);
    P_GET_OPTX(ACoverGroup*, group, nullptr);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = ReduceCoverRating(rating, testCover, group);
}

// 821e70e0
void AWarAI_Drone::execGetPlayerCover(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarPawn, chkPlayer);
    P_GET_STRUCT_REF(FCoverInfo, outCover);
    P_GET_UBOOL_OPTX(bCanGuess, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetPlayerCover(chkPlayer, *outCover, bCanGuess);
}

// 821e7258: a tether at a navigation point has no distance once it was reached
void AWarAI_Drone::execIsWithinTether(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, testPoint);
    P_FINISH;
    UBOOL within = 1;
    if (TetherActor && (!bReachedTether || !Cast<ANavigationPoint>(TetherActor)))
        within = SizeSquared(testPoint - TetherActor->Location) < Square(TetherDistance);
    *static_cast<UBOOL*>(Result) = within;
}

// 821c4300
void AWarPawn::execGuessAtCover(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FCoverInfo, outCover);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GuessAtCover(*outCover);
}

// 821e7738
void AWarSquadFormation::execGetSquadLeaderPosition(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<AActor**>(Result) = GetSquadLeaderPosition();
}
