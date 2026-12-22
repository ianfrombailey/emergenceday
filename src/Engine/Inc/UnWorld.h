// the world, its levels and the result of a trace through them.
#pragma once

#include "EngineClasses.h"

class ULightComponent;

// what a trace hit (0x44 bytes)
struct FCheckResult {
    FCheckResult* Next = nullptr;            // 0x00
    AActor* Actor = nullptr;                 // 0x04
    FVector Location = {};                   // 0x08
    FVector Normal = {};                     // 0x14
    FLOAT Time = 1.f;                        // 0x20
    INT Item = -1;                           // 0x24
    UMaterialInstance* Material = nullptr;  // 0x28
    UPhysicalMaterial* PhysMaterial = nullptr; // 0x2c
    UPrimitiveComponent* Component = nullptr; // 0x30
    FName BoneName;                          // 0x34
    ULevel* Level = nullptr;                 // 0x3c
    INT LevelIndex = 0;                      // 0x40
};

// what a trace tests
enum ETraceFlags : DWORD {
    TRACE_Pawns = 0x1,
    TRACE_Movers = 0x2,
    TRACE_Level = 0x4,
    TRACE_Volumes = 0x8,
    TRACE_Others = 0x10,
    TRACE_OnlyProjActor = 0x20,
    TRACE_BlockingToSource = 0x40, // only what blocks the source
    TRACE_LevelGeometry = 0x80,
    TRACE_SingleResult = 0x200,
    TRACE_Blocking = 0x2000,
    TRACE_PhysicsVolumes = 0x8000,
    TRACE_ComplexCollision = 0x40000,
};

// only the members code of other classes reads
class ULevel : public UObject {
public:
    TArray<AActor*> Actors{NoInit}; // 0x3c
    // the part of the world's lists that is in this level
    ANavigationPoint* NavListStart; // 0x144
    ANavigationPoint* NavListEnd;   // 0x148
    ACoverLink* CoverListStart;     // 0x14c
    ACoverLink* CoverListEnd;       // 0x150

    void RemoveFromNavList(ANavigationPoint* nav); // 82440d78
};

struct FMemStack;

// finds the components near a place
class FPrimitiveHashBase {
public:
    virtual ~FPrimitiveHashBase() = default;
    // the list of what a box at location is in, it lives in mem
    virtual FCheckResult* ActorPointCheck(FMemStack& mem, const FVector& location, const FVector& extent, DWORD traceFlags) = 0; // 0x14
    // what an actor would touch with its collision at location
    virtual FCheckResult* ActorEncroachmentCheck(FMemStack& mem, AActor* actor, FVector location, FRotator rotation, DWORD traceFlags) = 0; // 0x1c
};

class UWorld : public UObject {
public:
    TArray<ULevel*> Levels{NoInit}; // 0x44, the levels that are visible
    ULevel* PersistentLevel; // 0x50
    FPrimitiveHashBase* Hash; // 0x118
    class FNavigationOctree* NavigationOctree; // 0x120
    UBOOL Ticked; // 0x134, flips every frame, actors that were ticked have the same value

    // the first actor of the level that always stays
    AWorldInfo* GetWorldInfo() const { return static_cast<AWorldInfo*>(PersistentLevel->Actors(0)); }
    FLOAT GetTimeSeconds() const { return GetWorldInfo()->TimeSeconds; }

    void AddPawn(APawn* pawn); // 82376b10

    // true when nothing is between start and end
    UBOOL SingleLineCheck(FCheckResult& hit, AActor* source, const FVector& end, const FVector& start, DWORD traceFlags,
        const FVector& extent = FVector{}, ULightComponent* light = nullptr); // 823a01b8
    // every hit from start to end, sorted by distance. the list lives in mem
    FCheckResult* MultiLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags,
        AActor* source, ULightComponent* light = nullptr); // 823a02f0
    // moves location to a near place where the box fits. false when there is none
    UBOOL FindSpot(const FVector& extent, FVector& location); // 8239dc90
    // moves an actor by delta and turns it, as far as it can. true when it could move at all
    UBOOL MoveActor(AActor* actor, const FVector& delta, const FRotator& newRotation, DWORD moveFlags, FCheckResult& hit); // 8239e3f8
    UBOOL DestroyActor(AActor* actor, UBOOL bNetForce = 0, UBOOL bShouldModifyLevel = 1); // 8239ced8
    // puts an actor at dest without a move. false when it does not fit there
    UBOOL FarMoveActor(AActor* actor, const FVector& dest, UBOOL bTest = 0, UBOOL bNoCheck = 0, UBOOL bAttachedMove = 0); // 8239e048
    AActor* SpawnActor(UClass* actorClass, FName name, const FVector& location, const FRotator& rotation, AActor* templ = nullptr,
        UBOOL bNoCollisionFail = 0, UBOOL bRemoteOwned = 0, AActor* owner = nullptr, APawn* instigator = nullptr, UBOOL bNoFail = 0); // 8239c928
};

extern UWorld* GWorld; // 82bfa09c
