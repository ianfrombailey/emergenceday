// actors in the world: spawning, moving, placing and destroying them.
#include "PortStages.h"
#include "PortCensus.h"
#include <algorithm>
#include <new>

#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnMemStack.h"
#include "UnNavigation.h"

UBOOL ModelPointCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix* toWorld, FVector location, FVector extent); // 8256ea38
UBOOL ModelLineCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix* toWorld, FVector end, FVector start, FVector extent, DWORD flags); // 82570220

// 823a0f98
UBOOL UWorld::LevelPointCheck(FCheckResult& hit, AActor* owner, const FVector& location, const FVector& extent)
{
    for (INT i = 0; i < Levels.Num(); i++) {
        if (!ModelPointCheck(Levels(i)->Model, hit, owner, nullptr, location, extent)) {
            hit.Level = Levels(i);
            return 0;
        }
    }
    return 1;
}

constexpr DWORD TRACE_Encroach = 0x609f;
constexpr DWORD TRACE_StopAtFirst = 0x400, TRACE_Material = 0x800, TRACE_Complex = 0x20000;

// what MoveActor does different
enum EMoveFlags : DWORD {
    MOVE_IgnoreBases = 0x1, // what the actor stands on does not stop it
    MOVE_NoFail = 0x2,      // nothing stops it
    MOVE_TraceHitMaterial = 0x4,
};

static UBOOL IsBasedOnActor(const AActor* actor, const AActor* base)
{
    for (; actor; actor = actor->Base)
        if (actor == base)
            return 1;
    return 0;
}

// moved by physics or a matinee, it pushes others
static UBOOL IsPusher(const AActor* actor) { return actor->bCollideActors && (actor->Physics == PHYS_RigidBody || actor->Physics == PHYS_Interpolating); }

static UBOOL IsZeroVector(const FVector& v) { return v.X == 0.f && v.Y == 0.f && v.Z == 0.f; }

// 823a27c0
UBOOL AActor::eventEncroachingOn(AActor* Other)
{
    struct { AActor* Other; UBOOL ReturnValue; } parms = {Other, 0};
    if (IsProbing(ENGINE_EncroachingOn))
        ProcessEvent(FindFunctionChecked(ENGINE_EncroachingOn), &parms);
    return parms.ReturnValue;
}

void AActor::eventRanInto(AActor* Other) { ProcessEvent(FindFunctionChecked(ENGINE_RanInto), &Other); }

// 8239ff18
UBOOL UWorld::EncroachingWorldGeometry(FCheckResult& hit, const FVector& location, const FVector& extent)
{
    FMemMark mark(GMem);
    const FCheckResult* const first = MultiPointCheck(GMem, location, extent, TRACE_StaticSight);
    if (first)
        hit = *first;
    mark.Pop();
    return first != nullptr;
}

// 8239d8d0
UBOOL UWorld::AdjustSpot(FVector& location, const FVector& extent, UBOOL& bNoWay)
{
    FCheckResult hit;
    const FVector flat = MakeVector(extent.X, extent.Y, 1.f);
    bNoWay = EncroachingWorldGeometry(hit, location, flat);
    if (bNoWay)
        return 0;

    // the ground below, and the wall at it
    SingleLineCheck(hit, nullptr, MakeVector(location.X, location.Y, location.Z - extent.Z * 2.f), location, TRACE_WorldSlice, flat);
    const FVector normal = hit.Normal;
    const auto awayFromWall = [&]() -> UBOOL {
        location = location + MakeVector(normal.X, normal.Y, 0.f) * extent.X;
        return !EncroachingWorldGeometry(hit, location, extent);
    };
    if (hit.Actor && !(hit.Time > 0.5f)) {
        location.Z = location.Z + extent.Z * ((0.5f - hit.Time) * 2.f) + 1.f;
        return !EncroachingWorldGeometry(hit, location, extent) || awayFromWall();
    }
    location.Z = hit.Actor ? location.Z - extent.Z * (hit.Time * 2.f - 1.f) + 1.f : location.Z - extent.Z;
    if (EncroachingWorldGeometry(hit, location, extent))
        return awayFromWall();
    SingleLineCheck(hit, nullptr, MakeVector(location.X, location.Y, location.Z + extent.Z), location, TRACE_WorldSlice, extent);
    if (hit.Actor)
        location = hit.Location;
    return 1;
}

// 8239dc90
UBOOL UWorld::FindSpot(const FVector& extent, FVector& location)
{
    FCheckResult hit;
    if (!EncroachingWorldGeometry(hit, location, extent))
        return 1;
    if (IsZeroVector(extent))
        return 0;
    const FVector start = location;
    UBOOL bNoWay = 1;
    if (AdjustSpot(location, extent, bNoWay))
        return 1;
    if (!bNoWay)
        return 0;

    // goes toward the corners where a smaller box fits
    location = start;
    const FVector half = MakeVector(extent.X * 0.5f, extent.Y * 0.5f, 1.f);
    INT numOpen = 0;
    for (INT i = -1; i < 2; i += 2) {
        for (INT j = -1; j < 2; j += 2) {
            const FVector offset = MakeVector(static_cast<FLOAT>(i) * extent.X * 0.55f, static_cast<FLOAT>(j) * extent.Y * 0.55f, 0.f);
            if (numOpen < 2 && !EncroachingWorldGeometry(hit, start + offset, half)) {
                location = location + offset * 1.1f;
                numOpen++;
            }
        }
    }
    if (!numOpen)
        return 0;
    if (numOpen == 1)
        location = location * 2.f - start;
    SingleLineCheck(hit, nullptr, location, start, TRACE_WorldSlice);
    if (hit.Actor)
        return 0;
    if (EncroachingWorldGeometry(hit, location, extent) && !AdjustSpot(location, extent, bNoWay))
        return 0;
    // and back, as near to the start as it gets
    SingleLineCheck(hit, nullptr, start + (start - location) * 0.2f, location, TRACE_WorldSlice, extent);
    if (hit.Actor)
        location = hit.Location;
    return 1;
}

// 8239f500
UBOOL UWorld::CheckEncroachment(AActor* actor, FVector testLocation, FRotator testRotation, UBOOL bTouchNotify)
{
    if (!actor->bCollideActors)
        return 0;
    const FVector startLocation = actor->Location;
    const FRotator startRotation = actor->Rotation;
    FMatrix worldToLocal = {}, testToWorld = {};
    if (IsPusher(actor)) {
        worldToLocal = actor->WorldToLocal();
        if (actor->Location != testLocation || !(actor->Rotation == testRotation)) {
            actor->Location = testLocation;
            actor->Rotation = testRotation;
            actor->ForceUpdateComponents(InTick);
        }
        testToWorld = actor->LocalToWorld();
    }

    FLOAT radius, height;
    actor->GetBoundingCylinder(radius, height);
    const UBOOL bZeroExtent = radius == 0.f && height == 0.f;
    const auto blocksExtent = [&](const UPrimitiveComponent* component) -> UBOOL {
        return !component || (bZeroExtent ? component->BlockZeroExtent : component->BlockNonZeroExtent);
    };

    FMemMark mark(GMem);
    FCheckResult* const first = Hash ? Hash->ActorEncroachmentCheck(GMem, actor, testLocation, testRotation, TRACE_Encroach) : nullptr;
    for (FCheckResult* test = first; test; test = test->Next) {
        AActor* const other = test->Actor;
        if (other == actor || other->bWorldGeometry || IsBasedOnActor(other, actor) || !blocksExtent(test->Component)
            || !actor->IsBlockedBy(other, test->Component))
            continue;

        UBOOL bAsk = 1;
        if (actor->IsEncroacher() && !IsPusher(other)) {
            // tries to push it away
            FVector moveDelta = testLocation - startLocation;
            if (!(testRotation == startRotation))
                moveDelta = moveDelta + (TransformPoint(testToWorld, TransformPoint(worldToLocal, other->Location)) - other->Location) * 1.5f;
            const UBOOL bOldBlockActors = actor->bBlockActors;
            actor->bBlockActors = 0;
            other->MoveSmooth(moveDelta);
            FCheckResult hit;
            UBOOL bInside = other->IsOverlapping(actor, &hit);
            if (bInside && other->GetAPawn()) {
                FCheckResult side;
                actor->ActorLineCheck(side, actor->Location, other->Location, MakeVector(0.f, 0.f, 0.f), TRACE_Encroach);
                if (side.Time < 1.f) {
                    const FVector away = MakeVector(side.Normal.X, side.Normal.Y, side.Normal.Z + 0.1f) * other->GetAPawn()->CylinderComponent->CollisionRadius;
                    other->MoveSmooth(away);
                    bInside = other->IsOverlapping(actor, &hit);
                    moveDelta = moveDelta + away;
                }
            }
            actor->bBlockActors = bOldBlockActors;
            if (!bInside) { // it can get out of the way, so it goes back until the actor really moves
                MoveActor(other, moveDelta * -1.f, other->Rotation, 0, hit);
                bAsk = actor->bAlwaysNotifyOnEncroach;
            }
        }
        if (bAsk && actor->eventEncroachingOn(other)) {
            mark.Pop();
            actor->Location = startLocation;
            actor->Rotation = startRotation;
            actor->ConditionalUpdateComponents(InTick);
            return 1;
        }
        actor->eventRanInto(other);
    }

    if (bTouchNotify)
        actor->UnTouchActors();
    for (FCheckResult* test = first; test; test = test->Next) {
        AActor* const other = test->Actor;
        if (other == actor || IsBasedOnActor(other, actor) || other == GetWorldInfo() || !blocksExtent(test->Component))
            continue;
        if (actor->IsBlockedBy(other, test->Component)) {
            if (other->IsProbing(ENGINE_EncroachedBy))
                other->ProcessEvent(other->FindFunctionChecked(ENGINE_EncroachedBy), &actor);
        } else if (bTouchNotify) {
            const FVector hitLocation = IsZeroVector(test->Location) ? testLocation : test->Location;
            FVector hitNormal = IsZeroVector(test->Normal) ? testLocation - actor->Location : test->Normal;
            if (IsZeroVector(hitNormal))
                hitNormal = testLocation - other->Location;
            if (SizeSquared(hitNormal) > 1e-8f)
                hitNormal = hitNormal * (1.f / sqrtf(SizeSquared(hitNormal)));
            if (actor->BeginTouch(other, hitLocation, hitNormal))
                other->BeginTouch(actor, hitLocation, hitNormal);
        }
    }
    mark.Pop();
    return 0;
}

// 8239e048
UBOOL UWorld::FarMoveActor(AActor* actor, const FVector& dest, UBOOL bTest, UBOOL bNoCheck, UBOOL bAttachedMove)
{
    if ((actor->bStatic || !actor->bMovable) && PersistentLevel->Actors.Num() && GetWorldInfo()->bBegunPlay)
        return 0;
    if (bTest && actor->Location == dest)
        return 1;

    const FVector oldLocation = actor->Location;
    FVector newLocation = dest;
    UBOOL bFits = 1;
    if (!bNoCheck && (actor->bCollideWorld || (actor->bCollideWhenPlacing && GetWorldInfo()->NetMode != NM_Client)))
        bFits = FindSpot(actor->GetCylinderExtent(), newLocation);
    if (bFits && !bTest && !bNoCheck)
        bFits = !CheckEncroachment(actor, newLocation, actor->Rotation, 0);
    // an event of the check moved it
    if (oldLocation != actor->Location && !bTest && !IsPusher(actor))
        return bFits;

    if (bFits) {
        if (!bTest) {
            actor->bJustTeleported = 1;
            if (!bAttachedMove)
                actor->SetBase(nullptr);
            for (INT i = 0; i < actor->Attached.Num(); i++)
                if (AActor* const attached = actor->Attached(i))
                    FarMoveActor(attached, attached->Location + newLocation - actor->Location, 0, bNoCheck, 1);
        }
        actor->Location = newLocation;
    }
    actor->ForceUpdateComponents(InTick);
    if (!bTest && actor->bCollideActors) {
        actor->UnTouchActors();
        actor->FindTouchingActors();
    }
    if (bFits)
        actor->SetZone(bTest, 0);
    return bFits;
}

// 8239e3f8
UBOOL UWorld::MoveActor(AActor* actor, const FVector& delta, const FRotator& newRotation, DWORD moveFlags, FCheckResult& hit)
{
    CENSUS_SCOPE("game/collision", "MoveActor");
    STAGE_SCOPE("tick: MoveActor");
    if (actor->bDeleteMe)
        return 0;
    if ((actor->bStatic || !actor->bMovable) && PersistentLevel->Actors.Num() && GetWorldInfo()->bBegunPlay)
        return 0;

    hit.Actor = nullptr;
    hit.Time = 1.f;
    FLOAT deltaSize = 0.f;
    FVector direction = delta;
    if (IsNearlyZero(delta)) {
        if (newRotation == actor->Rotation && !actor->bAlwaysEncroachCheck)
            return 1;
    } else {
        deltaSize = sqrtf(SizeSquared(delta));
        direction = delta * (1.f / deltaSize);
    }

    const UBOOL bIgnoreBases = (moveFlags & MOVE_IgnoreBases) != 0, bNoFail = (moveFlags & MOVE_NoFail) != 0;
    const FRotator oldRotation = actor->Rotation;
    const FVector testDelta = delta + direction * 2.f; // looks a bit farther than it goes
    FVector finalDelta = delta;
    UBOOL bMaybeTouched = 0, bMoved = 1, bPlaced = 0;
    FMemMark mark(GMem);
    FCheckResult* first = nullptr;

    if (IsPusher(actor)) {
        if (!actor->bNoEncroachCheck && !bNoFail) {
            if (CheckEncroachment(actor, actor->Location + finalDelta, newRotation, 1)) {
                mark.Pop();
                return 0;
            }
            bPlaced = 1; // the check left it there
        }
    } else if ((actor->bCollideActors || actor->bCollideWorld) && actor->CollisionComponent && deltaSize != 0.f) {
        DWORD traceFlags = 0;
        if (moveFlags & MOVE_TraceHitMaterial)
            traceFlags |= TRACE_Material;
        if (actor->bCollideActors)
            traceFlags |= TRACE_Pawns | TRACE_Volumes | TRACE_Others;
        if (actor->bCollideWorld)
            traceFlags |= TRACE_WorldSlice;
        if (actor->bCollideComplex)
            traceFlags |= TRACE_Complex;
        const FVector start = actor->CollisionComponent->IsValidComponent() ? actor->CollisionComponent->Bounds.Origin : actor->Location;
        first = MultiLineCheck(GMem, start + testDelta, start, actor->GetCylinderExtent(), traceFlags, actor);

        if (actor->bCollideWorld || actor->bBlockActors) {
            hit = FCheckResult();
            for (FCheckResult* test = first; test; test = test->Next) {
                if ((bIgnoreBases && IsBasedOnActor(actor, test->Actor)) || IsBasedOnActor(test->Actor, actor))
                    continue;
                bMaybeTouched = 1;
                if (actor->IsBlockedBy(test->Actor, test->Component)) {
                    hit = *test;
                    break;
                }
            }
            if (hit.Time < 1.f && !bNoFail) {
                // stops two units before it
                const FLOAT hitTime = hit.Time, finalSize = (deltaSize + 2.f) * hitTime;
                if (finalSize > 2.f) {
                    hit.Time = (finalSize - 2.f) / deltaSize;
                    finalDelta = testDelta * hitTime - direction * 2.f;
                } else {
                    hit.Time = 0.f;
                    finalDelta = MakeVector(0.f, 0.f, 0.f);
                    bMoved = !(actor->Rotation == newRotation);
                    bPlaced = !bMoved;
                }
            }
        }
    }
    if (!bPlaced) {
        actor->Location = actor->Location + finalDelta;
        actor->Rotation = newRotation;
        actor->ForceUpdateComponents(InTick);
    }

    const UBOOL bTurned = !(oldRotation == actor->Rotation);
    if (actor->Attached.Num() > 0 && bMoved) {
        const FMatrix oldMatrix = MakeRotationMatrix(oldRotation), newMatrix = MakeRotationMatrix(newRotation);
        const FMatrix actorToWorld = MakeTransform(actor->Rotation, actor->Location);
        FRotator turn = {};
        if (bTurned)
            turn = FRotator{(actor->Rotation.Pitch & 0xfffc) - (oldRotation.Pitch & 0xfffc), (actor->Rotation.Yaw & 0xfffc) - (oldRotation.Yaw & 0xfffc),
                (actor->Rotation.Roll & 0xfffc) - (oldRotation.Roll & 0xfffc)};
        for (INT i = 0; i < actor->Attached.Num(); i++) {
            AActor* const other = actor->Attached(i);
            if (!other || other->BaseSkelComponent)
                continue;
            FCheckResult otherHit;
            if (other->Physics == PHYS_Interpolating || (other->bHardAttach && !other->bBlockActors)) {
                const FMatrix m = MakeTransform(other->RelativeRotation, other->RelativeLocation) * actorToWorld;
                MoveActor(other, MatrixRow(m, 3) - other->Location, MatrixRotator(m), MOVE_IgnoreBases, otherHit);
            } else if (other->bIgnoreBaseRotation) {
                MoveActor(other, finalDelta, other->Rotation, MOVE_IgnoreBases, otherHit);
            } else {
                FRotator otherRotation = other->Rotation + turn;
                FVector around = MakeVector(0.f, 0.f, 0.f);
                if (bTurned) {
                    if (APawn* const pawn = other->GetAPawn()) {
                        AController* const controller = pawn->Controller;
                        const FLOAT roll = controller ? static_cast<FLOAT>(controller->Rotation.Roll) : 0.f;
                        if (controller)
                            controller->Rotation = controller->Rotation + turn;
                        if (!pawn->bCrawler) { // only crawlers lean over
                            otherRotation.Roll = other->Rotation.Roll;
                            if (controller)
                                controller->Rotation.Roll = appTrunc(roll);
                        }
                    }
                    const FVector r = other->RelativeLocation;
                    const FVector local = MakeVector(Dot(r, MatrixRow(oldMatrix, 0)), Dot(r, MatrixRow(oldMatrix, 1)), Dot(r, MatrixRow(oldMatrix, 2)));
                    around = TransformNormal(newMatrix, local) - r;
                }
                MoveActor(other, finalDelta + around, otherRotation, MOVE_IgnoreBases, otherHit);
            }

            // did it get out of the way
            if (bNoFail || (actor->bNoEncroachCheck && other->bNoEncroachCheck) || !other->IsBlockedBy(actor, actor->CollisionComponent))
                continue;
            const UBOOL bStillBased = other->Base == actor;
            if (bStillBased)
                other->Base = nullptr;
            const UBOOL bInside = other->IsOverlapping(actor);
            if (bStillBased)
                other->Base = actor;
            if (!bInside || !actor->eventEncroachingOn(other))
                continue;
            actor->Location = actor->Location - finalDelta;
            actor->Rotation = oldRotation;
            actor->ForceUpdateComponents(InTick);
            for (INT j = 0; j < actor->Attached.Num(); j++)
                if (AActor* const attached = actor->Attached(j))
                    MoveActor(attached, finalDelta * -1.f, attached->Rotation, attached == other ? 0 : MOVE_IgnoreBases, otherHit);
            mark.Pop();
            return 0;
        }
    }

    if (actor->Base && !actor->bHardAttach && actor->Physics != PHYS_Interpolating && !actor->BaseSkelComponent) {
        actor->RelativeLocation = actor->Location - actor->Base->Location;
        if (!actor->Base->bWorldGeometry && bTurned)
            actor->UpdateRelativeRotation();
    }

    if (hit.Actor) {
        if (hit.Actor->bWorldGeometry) {
            actor->NotifyBumpLevel(hit.Location, hit.Normal);
        } else if (!IsBasedOnActor(actor, hit.Actor)) {
            hit.Actor->NotifyBump(actor, hit.Normal);
            actor->NotifyBump(hit.Actor, hit.Normal);
        }
    }

    // what it went through on the way
    if (bMaybeTouched || (!actor->bBlockActors && !actor->bCollideWorld && actor->bCollideActors)) {
        for (FCheckResult* test = first; test && test->Time < hit.Time; test = test->Next) {
            if ((bIgnoreBases && IsBasedOnActor(actor, test->Actor)) || actor->IsBlockedBy(test->Actor, test->Component) || actor == test->Actor)
                continue;
            if (actor->BeginTouch(test->Actor, test->Location, test->Normal))
                test->Actor->BeginTouch(actor, test->Location, test->Normal);
        }
    }
    actor->UnTouchActors();
    actor->SetZone(0, 0);
    mark.Pop();
    return hit.Time > 0.f;
}

// 823a2728
void AActor::eventBump(AActor* Other, FVector HitNormal)
{
    struct { AActor* Other; FVector HitNormal; } parms = {Other, HitNormal};
    if (IsProbing(ENGINE_Bump))
        ProcessEvent(FindFunctionChecked(ENGINE_Bump), &parms);
}

// 8239f420
void AActor::NotifyBump(AActor* other, const FVector& hitNormal) { eventBump(other, hitNormal); }

// 823b6230
UBOOL AActor::ActorLineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    UBOOL bHit = 0;
    for (INT i = 0; i < Components.Num(); i++)
        if (UPrimitiveComponent* const primitive = Cast<UPrimitiveComponent>(Components(i)))
            if (!primitive->LineCheck(result, end, start, extent, traceFlags))
                bHit = 1;
    return !bHit;
}

// 821913d0: the inverse of LocalToWorld
FMatrix AActor::WorldToLocal() const
{
    const FMatrix rotation = MakeRotationMatrix(Rotation);
    const FVector axes[3] = {MakeVector(1.f, 0.f, 0.f), MakeVector(0.f, 1.f, 0.f), MakeVector(0.f, 0.f, 1.f)};
    FMatrix m = {};
    for (INT row = 0; row < 3; row++) {
        const FVector scaled = MakeVector(Dot(axes[row], MatrixRow(rotation, 0)), Dot(axes[row], MatrixRow(rotation, 1)), Dot(axes[row], MatrixRow(rotation, 2)));
        MatrixRow(m, row) = MakeVector(scaled.X / (DrawScale3D.X * DrawScale), scaled.Y / (DrawScale3D.Y * DrawScale), scaled.Z / (DrawScale3D.Z * DrawScale));
    }
    MatrixRow(m, 3) = PrePivot - TransformNormal(m, Location);
    (&m.XPlane)[3].W = 1.f;
    return m;
}

void DrawWireBox(ULineBatchComponent* lines, const FBox& box, FColor color); // 823e9f28

void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color);

static FColor MakeColor(BYTE r, BYTE g, BYTE b)
{
    FColor color;
    color.R = r;
    color.G = g;
    color.B = b;
    color.A = 255;
    return color;
}

static FBox BoxAround(const FVector& center, const FVector& extent)
{
    FBox box;
    box.Min = center - extent;
    box.Max = center + extent;
    box.IsValid = 1;
    return box;
}

// 8239ffa8
FCheckResult* UWorld::MultiPointCheck(FMemStack& mem, const FVector& location, const FVector& extent, DWORD traceFlags)
{
    if (bShowPointChecks)
        DrawWireBox(LineBatcher, BoxAround(location, extent), MakeColor(0, 128, 255));

    FCheckResult* levelHit = nullptr;
    if (traceFlags & TRACE_Level) {
        FCheckResult hit;
        if (!LevelPointCheck(hit, nullptr, location, extent)) {
            levelHit = new (mem.PushBytes(sizeof(FCheckResult))) FCheckResult(hit);
            levelHit->Actor = GetWorldInfo();
            if (traceFlags & TRACE_SingleResult)
                return levelHit;
        }
    }
    FCheckResult* const hits = Hash->ActorPointCheck(mem, location, extent, traceFlags);
    if (!levelHit)
        return hits;
    levelHit->Next = hits;
    return levelHit;
}

constexpr DWORD TRACE_Hash = 0x209b; // what is found through the hash
constexpr INT MaxTraceHits = 64;

// 823a2680
static INT CompareHits(const FCheckResult& a, const FCheckResult& b) { return a.Time < b.Time ? -1 : a.Time > b.Time ? 1 : 0; }

// hits at the same time come out in the order of the console's qsort, which does up to eight entries this way
static void SortHits(FCheckResult** hits, INT num)
{
    for (INT last = num - 1; last > 0; last--) {
        INT latest = 0;
        for (INT i = 1; i <= last; i++)
            if (CompareHits(*hits[i], *hits[latest]) > 0)
                latest = i;
        std::swap(hits[latest], hits[last]);
    }
}

// 823a02f0
FCheckResult* UWorld::MultiLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags,
    AActor* source, ULightComponent* light)
{
    STAGE_SCOPE("tick: line checks");
    const UBOOL bThin = IsZeroVector(extent);
    if (bShowLineChecks && bThin) {
        DrawDebugLine(LineBatcher, start, end, MakeColor(0, 255, 128));
    } else if (bShowExtentLineChecks && !bThin) {
        DrawDebugLine(LineBatcher, start, end, MakeColor(0, 255, 255));
        DrawWireBox(LineBatcher, BoxAround(end, extent), MakeColor(0, 255, 255));
    }

    FCheckResult levelHit;
    FCheckResult* hits[MaxTraceHits];
    INT numHits = 0;
    FVector hashEnd = end;
    FLOAT hashTime = 1.f; // the part of the trace that is left for the hash
    if ((traceFlags & TRACE_Level) && !LevelLineCheck(levelHit, nullptr, end, start, extent, traceFlags)) {
        levelHit.Actor = GetWorldInfo();
        const FLOAT distance = sqrtf(SizeSquared(levelHit.Location - start));
        const FLOAT time = levelHit.Time * (distance + 5.f) / (distance + 0.0001f); // a bit behind the hit
        hashTime = 1.f - time >= 0.f ? time : 1.f;
        hashEnd = start + (end - start) * hashTime;
        hits[numHits++] = &levelHit;
    }
    if (hashTime > 1e-8f && !(numHits && (traceFlags & TRACE_SingleResult)) && (traceFlags & TRACE_Hash) && Hash) {
        for (FCheckResult* hit = Hash->ActorLineCheck(mem, hashEnd, start, extent, traceFlags, source, light); hit && numHits < MaxTraceHits; hit = hit->Next) {
            hit->Time *= hashTime;
            hits[numHits++] = hit;
        }
    }
    if (!numHits)
        return nullptr;

    SortHits(hits, numHits);
    FCheckResult* const result = reinterpret_cast<FCheckResult*>(mem.PushBytes(numHits * static_cast<INT>(sizeof(FCheckResult))));
    for (INT i = 0; i < numHits; i++) {
        new (&result[i]) FCheckResult(*hits[i]);
        result[i].Next = i + 1 < numHits ? &result[i + 1] : nullptr;
    }
    return result;
}

// 823a0c70
UBOOL UWorld::LevelLineCheck(FCheckResult& hit, AActor* owner, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    // the nearest hit of all levels
    FCheckResult nearest;
    UBOOL bHit = 0;
    for (INT i = 0; i < Levels.Num(); i++) {
        FCheckResult test;
        ModelLineCheck(Levels(i)->Model, test, owner, nullptr, end, start, extent, traceFlags);
        if (test.Time < nearest.Time) {
            nearest = test;
            nearest.Level = Levels(i);
            bHit = 1;
        }
    }
    if (bHit)
        hit = nearest;
    return !bHit;
}

// 823a2528: the physical material of a static mesh actor is the first one its materials have
static UBOOL FindStaticMeshPhysMaterial(const FCheckResult& test, FCheckResult& hit)
{
    const AStaticMeshActor* const actor = Cast<AStaticMeshActor>(test.Actor);
    if (!actor || !actor->StaticMeshComponent || !actor->StaticMeshComponent->StaticMesh)
        return 0;
    const UStaticMeshComponent* const component = actor->StaticMeshComponent;
    for (INT i = 0; i < component->StaticMesh->LODModels(0).Elements.Num(); i++) {
        UMaterialInstance* const instance = component->GetElementMaterial(i);
        const UMaterial* const material = instance ? instance->GetMaterial() : nullptr;
        if (material && material->PhysMaterial) {
            hit.PhysMaterial = material->PhysMaterial;
            return 1;
        }
    }
    return 0;
}

// 823a01b8
UBOOL UWorld::SingleLineCheck(FCheckResult& hit, AActor* source, const FVector& end, const FVector& start, DWORD traceFlags, const FVector& extent,
    ULightComponent* light)
{
    CENSUS_SCOPE("game/collision", "SingleLineCheck");
    FMemMark mark(GMem);
    const FCheckResult* const first = MultiLineCheck(GMem, end, start, extent, traceFlags | TRACE_StopAtFirst, source, light);
    if (first) {
        hit = *first;
        if (hit.Component && hit.Component->PhysMaterialOverride)
            hit.PhysMaterial = hit.Component->PhysMaterialOverride;
        else if (!hit.PhysMaterial && hit.Material)
            hit.PhysMaterial = hit.Material->GetPhysicalMaterial();
        else if (!hit.PhysMaterial && !FindStaticMeshPhysMaterial(hit, hit))
            hit.PhysMaterial = nullptr;
        hit.Material = hit.Material ? hit.Material->GetMaterial() : nullptr;
    } else {
        hit.Time = 1.f;
        hit.Actor = nullptr;
    }
    mark.Pop();
    return !first;
}
