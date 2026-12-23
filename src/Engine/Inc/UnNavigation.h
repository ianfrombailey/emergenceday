// helpers and constants of the movement, path finding and AI code.
#pragma once

#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnScript.h"
#include "UnWorld.h"

// what the state of a controller waits for (FStateFrame::LatentAction)
enum EAILatentAction : INT {
    AI_PollMoveTo = 501,
    AI_PollMoveToward = 503,
    AI_PollFinishRotation = 509,
    AI_PollWaitForLanding = 528,
};

// trace flags of the checks here
constexpr DWORD TRACE_StaticSight = 0x2286; // the level and movers, stops at any hit
constexpr DWORD TRACE_World = 0x2086;
constexpr DWORD TRACE_WorldSlice = 0x6086;

constexpr DWORD TRACE_ReachTest = 0x20de;  // what stops a pawn on a tried way
constexpr DWORD TRACE_AllBlocking = 0x20df; // with other pawns
constexpr DWORD TRACE_AllColliding = 0x209f;
constexpr DWORD TRACE_BaseCheck = 0x60df;    // what an actor can stand on

// flags of a path, what a pawn must be able to do (UReachSpec::reachFlags)
enum EReachFlags : INT {
    R_WALK = 1,
    R_FLY = 2,
    R_SWIM = 4,
    R_JUMP = 8,
    R_SPECIAL = 16,
};

// how one step of a tried way ended
enum ETestMoveResult : INT {
    TESTMOVE_Stopped = 0,
    TESTMOVE_Moved = 1,
    TESTMOVE_Fell = 2,
    TESTMOVE_HitGoal = 5,
};

constexpr FLOAT MINMOVETHRESHOLD = 4.1f;     // a shorter step counts as stopped
constexpr INT BlockedPathCost = 10000000;
constexpr FLOAT MaxPathTestDistSq = 1200.f * 1200.f;

typedef FLOAT (*NodeEvaluator)(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight);
FLOAT RandomDestinationWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight); // 82396590

inline FLOAT SizeSquared(const FVector& v) { return v.X * v.X + v.Y * v.Y + v.Z * v.Z; }
inline FLOAT Square(FLOAT f) { return f * f; }
inline FLOAT appFrand() { return appRand() * (1.f / 32767.f); }
void PropagatePropertyChange(UObject* object, UProperty* property, INT offset); // tells the object propagator, 82bbdeb0
inline FVector RotatorVector(const FRotator& r) { return TransformNormal(MakeRotationMatrix(r), MakeVector(1.f, 0.f, 0.f)); }

// FVector::Normalize 82194768: leaves a vector that is too short as it is
inline FVector NormalizeOrKeep(const FVector& v) { return SizeSquared(v) < 1e-8f ? v : SafeNormal(v); }

// a line or box against the bsp of a brush. false when it hits
UBOOL ModelLineCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix* toWorld, FVector end, FVector start, FVector extent, DWORD flags); // 82570220
INT fixedTurn(INT current, INT desired, INT rate); // 823beea8

// the center of the collision of an actor
inline FVector CollisionLocation(const AActor* actor)
{
    return actor->CollisionComponent ? actor->CollisionComponent->Translation + actor->Location : actor->Location;
}
inline UBOOL IsZero(const FVector& v) { return v.X == 0.f && v.Y == 0.f && v.Z == 0.f; }
inline FLOAT Size(const FVector& v) { return std::sqrt(SizeSquared(v)); }
inline FLOAT Size2D(const FVector& v) { return std::sqrt(v.X * v.X + v.Y * v.Y); }

// the direction in the plane
inline FVector SafeNormal2D(const FVector& v) { return SafeNormal(MakeVector(v.X, v.Y, 0.f)); }
// 82569808
inline UBOOL Intersects(const FBox& a, const FBox& b)
{
    return !(a.Min.X > b.Max.X || b.Min.X > a.Max.X || a.Min.Y > b.Max.Y || b.Min.Y > a.Max.Y || a.Min.Z > b.Max.Z || b.Min.Z > a.Max.Z);
}
inline UBOOL HasBegunPlay() { return GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay; }

// whether a pawn with these values can use the path
inline UBOOL Supports(const UReachSpec* path, INT radius, INT height, INT moveFlags, INT maxFallSpeed)
{
    return path->CollisionRadius >= radius && path->CollisionHeight >= height && (path->reachFlags & moveFlags) == path->reachFlags
        && path->MaxLandingVelocity <= maxFallSpeed;
}

// 822c7780
template <class T>
INT AddUniqueItem(TArray<T>& array, const T& item)
{
    for (INT i = 0; i < array.Num(); i++)
        if (array(i) == item)
            return i;
    return array.AddItem(item);
}

// 8233d930: takes out every copy and gives their count
template <class T>
INT RemoveItem(TArray<T>& array, const T& item)
{
    const T value = item;
    INT removed = 0;
    for (INT i = array.Num() - 1; i >= 0; i--)
        if (array(i) == value) {
            array.Remove(i);
            removed++;
        }
    return removed;
}

// 821946a0
template <class T>
void InsertItem(TArray<T>& array, INT index, const T& item)
{
    const T value = item;
    array.AddZeroed();
    for (INT i = array.Num() - 1; i > index; i--)
        array(i) = array(i - 1);
    array(index) = value;
}

// one of the two sides of a hit between bodies
struct FRigidBodyCollisionInfo {
    AActor* Actor;
    UPrimitiveComponent* Component;
};
void AddImpulseToInstance(const FVector& impulse, const FVector& position, UBOOL bVelChange, URB_BodyInstance* body); // 82415400

extern UBOOL GIsAssociatingLevel; // 82bf7a9c

// goes through the actors of all levels
class FActorIterator {
public:
    FActorIterator(); // 821bcc98

    explicit operator bool() const { return Actor != nullptr; }
    AActor* operator*() const { return Actor; }
    AActor* operator->() const { return Actor; }
    void operator++(); // 821bcb70

private:
    INT ActorIndex = -1;
    INT LevelIndex = 0;
    AActor* Actor = nullptr;
};
