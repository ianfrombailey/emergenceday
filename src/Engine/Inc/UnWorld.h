// the world, its levels and the result of a trace through them.
#pragma once

#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnModel.h"

class ULightComponent;
class UNetDriver;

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

FURL DefaultURL(const TCHAR* filename = nullptr); // 8242d688
// an absolute travel keeps the player's own options, a partial one all options and a relative one the address too
FURL ParseURL(const FURL* base, const TCHAR* text, ETravelType type); // 8242d748
FString URLToString(const FURL& url, UBOOL bFullyQualified = 0);      // 8242e1e0
UBOOL IsLocalInternalURL(const FURL& url);                            // 8242e440
void InitURLDefaults();                                               // 8242d1d8
// the options of an address are texts such as "Name=Value", their names do not care about case
void AddURLOption(FURL& url, const TCHAR* option);                                                    // 8242e4b0
UBOOL HasURLOption(const FURL& url, const TCHAR* option); // 8242e990
void RemoveURLOption(FURL& url, const TCHAR* option, const TCHAR* section = nullptr, const TCHAR* filename = nullptr); // 8242e608
const TCHAR* GetURLOption(const FURL& url, const TCHAR* match, const TCHAR* defaultValue);             // 8242ea20
void LoadURLConfig(FURL& url, const TCHAR* section, const TCHAR* filename);                            // 8242e7c0
void SaveURLConfig(const FURL& url, const TCHAR* section, const TCHAR* item, const TCHAR* filename); // 8242e8b0

class ULevelBase : public UObject {
    DECLARE_CLASS(ULevelBase, UObject, UObject, 0x10000001, "Engine", "Engine")

    TTransArray<AActor*> Actors; // 0x3c
    FURL URL;                    // 0x4c

    ULevelBase() : Actors(this), URL(DefaultURL()) {} // 82443548
    void StaticConstructor();              // 8243ec98
    void Serialize(FArchive& ar) override; // 8243ecd0
};

// a place where a streamed texture is seen
struct FStreamableTextureInstance {
    FVector Center;
    FLOAT Radius;
    FLOAT TexelFactor;
};
// where the cooked shape of a static mesh at a scale is
struct FCachedPhysSMData {
    FVector Scale3D;
    INT CachedDataIndex;
};
class FRBPhysScene;
class NxActor;
class NxTriangleMesh;

struct FKCachedPerTriData {
    TArray<BYTE> CachedPerTriData;
};

class ULevel : public ULevelBase {
    DECLARE_CLASS(ULevel, ULevelBase, UObject, 0x10000000, "Engine", "Engine")

    UModel* Model;                                                                   // 0x90
    TArray<UModelComponent*> ModelComponents;                                        // 0x94
    TArray<USequence*> GameSequences;                                                // 0xa0
    TMap<UTexture2D*, TArray<FStreamableTextureInstance>> TextureToInstancesMap;     // 0xac
    TMap<UTexture2D*, UBOOL> ForceStreamTextures;                                    // 0xc0
    INT iFirstNetRelevantActor;                                                      // 0xd4
    INT iFirstDynamicActor;                                                          // 0xd8, the actors before it never go away in play
    INT SceneIndex = -1;                                                             // 0xdc, of the physics scene the level is in
    NxTriangleMesh* LevelBSPTriMesh[2] = {};                                         // 0xe0, one for each scene
    NxActor* LevelBSPActor[2] = {};                                                  // 0xe8
    TArray<BYTE> CachedPhysBSPData;                                                  // 0xf0
    INT CachedPhysBSPDataVersion;                                                    // 0xfc
    TMap<UStaticMesh*, FCachedPhysSMData> CachedPhysSMDataMap;                       // 0x100, a mesh has one for each scale
    INT CachedPhysSMDataVersion;                                                     // 0x114
    TArray<FKCachedConvexData> CachedPhysSMDataStore;                                // 0x118
    TMap<UStaticMesh*, FCachedPhysSMData> CachedPhysPerTriSMDataMap;                 // 0x124
    TArray<FKCachedPerTriData> CachedPhysPerTriSMDataStore;                          // 0x138
    // the part of the world's lists that is in this level
    ANavigationPoint* NavListStart; // 0x144
    ANavigationPoint* NavListEnd;   // 0x148
    ACoverLink* CoverListStart;     // 0x14c
    ACoverLink* CoverListEnd;       // 0x150
    TArray<AActor*> CrossLevelActors; // 0x154

    // how far the level is on its way into the world
    UBOOL bAreComponentsUpdated = 0;   // 0x160
    UBOOL Field164; // attached actors of the level do not move while it is set
    UBOOL bAreActorsMoved = 0;         // 0x168
    UBOOL bWereComponentsUpdated = 0;  // 0x16c
    UBOOL bAreActorsInitialized = 0;   // 0x174
    UBOOL bHavePlayStarted = 0;        // 0x178
    UBOOL bAreCrossLevelPathsMade = 0; // 0x17c
    UBOOL bAreSequencesStarted = 0;    // 0x180
    UBOOL bIsActorListSorted = 0;      // 0x184
    INT NumActorsUpdated = 0;          // 0x188, how far the components of the actors are
    UBOOL bIsPhysicsMade = 0;          // 0x18c
    UBOOL bAreBodiesMade = 0;          // 0x190
    INT NumActorsWithBodies = 0;       // 0x194, how far that is
    // port: how far the actors are that are made ready and begin to play over many frames. Step: 0 not begun, then the pass
    struct FActorsLeft {
        INT Step = 0, Next = 0;
    };
    FActorsLeft ActorsLeft;

    void StaticConstructor();              // 8243ee88
    void Serialize(FArchive& ar) override; // 8243eff0
    void PreSave() override;               // 8243f848
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 8243ef90
    void PostLoad() override;              // 8243fd68
    void FinishDestroy() override;         // 824812f8

    const FKCachedConvexData* GetStaticMeshPhysData(UStaticMesh* mesh, const FVector& scale3D) const; // 82481418
    AWorldInfo* GetWorldInfo() const; // 82440848
    void RemoveFromNavList(ANavigationPoint* nav); // 82440d78
    void AddToNavList(ANavigationPoint* nav);      // 82440cd0
    void SortActorList();                          // 8243f5b0
    void AddListsToWorld();                        // 82376858
    void ClearComponents();                        // 8243fe50
    void IncrementalUpdateComponents(INT count);   // 8243ffd8, 0 for all of them
    void BuildPhysBSPData();                       // 82480af0
    void InitLevelRBPhys();                        // 82480d98
    void IncrementalInitActorsRBPhys(INT count);   // 824811a0
    void TermLevelRBPhys(FRBPhysScene* scene);             // 82481268
    // both go on where they stopped until they give 1. a start of 0 does all at once
    UBOOL InitializeActors(DOUBLE start = 0.);     // 824408d0
    UBOOL RouteBeginPlay(DOUBLE start = 0.);       // 82440a60
};

struct FMemStack;

// finds the components near a place
class FPrimitiveHashBase {
public:
    virtual ~FPrimitiveHashBase() = default;
    virtual void Tick() = 0;                                          // 0x04
    virtual void AddPrimitive(UPrimitiveComponent* primitive) = 0;    // 0x08
    virtual void RemovePrimitive(UPrimitiveComponent* primitive) = 0; // 0x0c
    // the list of what a trace hits, it lives in mem
    virtual FCheckResult* ActorLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags,
        AActor* source, ULightComponent* light) = 0; // 0x10
    // the list of what a box at location is in, it lives in mem
    virtual FCheckResult* ActorPointCheck(FMemStack& mem, const FVector& location, const FVector& extent, DWORD traceFlags) = 0; // 0x14
    // the actors whose collision, or whose location without the overlap check, is within radius
    virtual FCheckResult* ActorRadiusCheck(FMemStack& mem, const FVector& location, FLOAT radius, UBOOL bUseOverlapCheck) = 0; // 0x18
    // what an actor would touch with its collision at location
    virtual FCheckResult* ActorEncroachmentCheck(FMemStack& mem, AActor* actor, FVector location, FRotator rotation, DWORD traceFlags) = 0; // 0x1c
    // the actors a sphere overlaps, those of the owner are left out
    virtual FCheckResult* ActorOverlapCheck(FMemStack& mem, AActor* owner, const FVector& location, FLOAT radius) = 0; // 0x20
    // the components whose bounds overlap the box
    virtual void GetIntersectingPrimitives(const FBox& box, TArray<UPrimitiveComponent*>& primitives) = 0; // 0x24
    virtual void GetPrimitives(TArray<UPrimitiveComponent*>& primitives) = 0; // 0x28
    virtual UBOOL Exec(const TCHAR* cmd, class FOutputDevice& ar) = 0; // 0x2c
};

struct FLevelViewportInfo {
    FVector CamPosition;
    FRotator CamRotation;
    FLOAT CamOrthoZoom;
};

// what the network code asks the world or a level that is on its way. the calls are not written yet.
class FNetworkNotify {
public:
    virtual ~FNetworkNotify() = default;
    // whether a new player may come in: 0 is no, 1 is yes and 2 is not now
    virtual INT NotifyAcceptingConnection() { return 0; } // 0x00
    virtual void NotifyAcceptedConnection(class UNetConnection* connection) {} // 0x04, 82482408
    // whether a channel that the other end opens is wanted
    virtual UBOOL NotifyAcceptingChannel(class UChannel* channel) { return 1; } // 0x08
    virtual class UWorld* NotifyGetWorld() { return nullptr; }                   // 0x0c
    virtual void NotifyReceivedText(class UNetConnection* connection, const TCHAR* text) {} // 0x10
    virtual UBOOL NotifySendingFile(class UNetConnection* connection, FGuid guid) { return 0; } // 0x14
    // a file from the other end is there, or error says why it is not
    virtual void NotifyReceivedFile(class UNetConnection* connection, INT packageIndex, const TCHAR* error, UBOOL bSkipped) {} // 0x18
    virtual void NotifyProgress(const TCHAR* title, const TCHAR* message, FLOAT seconds) {}    // 0x1c
};

DWORD GetTypeHash(const ULightComponent* light);

class UWorld : public UObject, public FNetworkNotify {
    DECLARE_CLASS(UWorld, UObject, UObject, 0x10000000, "Engine", "Engine")

    void* Scene;                        // 0x40, what the renderer draws
    TArray<ULevel*> Levels;             // 0x44, the levels that are visible
    ULevel* PersistentLevel;            // 0x50
    ULevel* CurrentLevel;               // 0x54
    ULevel* CurrentLevelPendingVisibility; // 0x58
    FLevelViewportInfo EditorViews[4];  // 0x5c
    UObject* SaveGameSummary;           // 0xcc
    UNetDriver* NetDriver;              // 0xd0
    FURL URL;                           // 0xd4
    FPrimitiveHashBase* Hash;           // 0x118
    class FNavigationOctree* NavigationOctree; // 0x120
    TArray<UObject*> SpawnedThisTick;          // 0x124
    UBOOL InTick;                       // 0x130, while the actors are ticked
    UBOOL Ticked;                       // 0x134, flips every frame, actors that were ticked have the same value
    INT TickGroup;                      // 0x138, the group that is ticked now
    INT NetTag;                         // 0x13c, counts the connections that were served
    INT PlayerNum;                      // 0x140, how many controllers there have been
    ULineBatchComponent* LineBatcher;           // 0x144
    ULineBatchComponent* PersistentLineBatcher; // 0x148
    UBOOL bShowLineChecks;              // 0x14c, draws the traces and point checks
    UBOOL bShowExtentLineChecks;        // 0x150
    UBOOL bShowPointChecks;             // 0x154
    FRBPhysScene* RBPhysScene;                  // 0x158, the scene of the rigid bodies
    FLOAT TimeSinceGarbageCollection;   // 0x160
    UDecalManager* DecalManager;        // 0x164
    UBOOL bIsInitialized = 0;           // 0x168, the search trees and the scene are there
    TArray<TArray<FString>> DynamicShadowStats;    // 0x16c, rows of a table
    UBOOL bGatherDynamicShadowStatsSnapshot = 0;   // 0x178, the next frame fills the table
    TDynamicSet<ULightComponent*> LightComponents; // 0x17c, the enabled lights in the scene
    INT AllowLevelLoadOverride = 0;     // 0x18c, above 0 allows loading and under 0 forbids it, whatever else is going on
    UBOOL bDelaySequenceStart = 0;      // 0x190, new levels do not start their sequences while a checkpoint is loaded
    INT StreamingVolumeUpdateDelay;     // 0x194, frames until the streaming volumes are looked at again

    UWorld() : URL(DefaultURL()) {}        // 8237a5b0
    void StaticConstructor();              // 82373030
    void Serialize(FArchive& ar) override; // 82373150
    void PostLoad() override;              // 823733a0
    void FinishDestroy() override;         // 823732e8
    UBOOL PreSaveRoot(const TCHAR* filename) override; // 823733d8
    virtual UBOOL IsCurrentWorld() const;  // 0xc8, 82373c70

    static void CreateNew();                    // 82373738
    void Init();                                // 82373430
    void UpdateComponents(UBOOL bCurrentLevelOnly); // 82373ca0
    UBOOL Exec(const TCHAR* cmd, class FOutputDevice& ar); // 823759a8
    void SetGameInfo(const FURL& url);          // 82375b40
    void BeginPlay(const FURL& url, UBOOL bResetTime = 1); // 82375e40
    void TermWorldRBPhys();                     // 824816a8
    void Tick(INT tickType, FLOAT deltaTime);   // 823ceab8
    void CleanupWorld(UBOOL bSessionEnded = 1); // 82376468
    FLOAT GetRBGravityZ() const;                // 82376b90
    void WelcomePlayer(UNetConnection* connection); // 82376cc8
    // 0 while the package is still being loaded
    UBOOL VerifyPackageInfo(struct FPackageInfo& info); // 82376e68
    UBOOL Listen(FURL url, FString& error);     // 82378190

    // the first actor of the level that always stays
    AWorldInfo* GetWorldInfo() const { return static_cast<AWorldInfo*>(PersistentLevel->Actors(0)); }
    FLOAT GetTimeSeconds() const { return GetWorldInfo()->TimeSeconds; }

    UBOOL IsPaused() const; // 823cde38
    void TickNetServer(FLOAT deltaSeconds);         // 823cdbb0
    INT ServerReplicateActors(FLOAT deltaSeconds);  // 823cc5e0
    void TickNewlySpawned(FLOAT deltaSeconds, INT tickType);                             // 823ce050
    void DeferNewlySpawned(TArray<AActor*>& list);                                       // 823ce188
    void TickActors(FLOAT deltaSeconds, INT tickType, struct FDeferredTicks& deferred);  // 823cfec0
    void TickDeferredActors(FLOAT deltaSeconds, INT tickType, FDeferredTicks& deferred, TArray<AActor*>& list); // 823d0040, 823d01b8
    // asks for the levels whose volumes a player is in. an override takes the place of the players' views
    void UpdateStreamingVolumes(const FVector* viewLocationOverride = nullptr); // 823ce290
    void CollectGarbageAndPurgeActors(); // 823cf798

    void AddPawn(APawn* pawn); // 82376b10

    // true when nothing is between start and end
    UBOOL SingleLineCheck(FCheckResult& hit, AActor* source, const FVector& end, const FVector& start, DWORD traceFlags,
        const FVector& extent = FVector{}, ULightComponent* light = nullptr); // 823a01b8
    // true when no level model is between start and end, it does not tell where the hit is
    UBOOL FastLineCheck(const FVector& end, const FVector& start); // 823a0ed8
    // the navigation point of the levels in the world that has this id
    ANavigationPoint* FindNavigationPointByGuid(const FGuid& guid); // 82376a58
    // every hit from start to end, sorted by distance. the list lives in mem
    FCheckResult* MultiLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags,
        AActor* source, ULightComponent* light = nullptr); // 823a02f0
    // true when a box at location is in no level's model, hit.Level is the one it is in
    UBOOL LevelPointCheck(FCheckResult& hit, AActor* owner, const FVector& location, const FVector& extent); // 823a0f98
    // true when the level or a mover is in a box at location
    UBOOL EncroachingWorldGeometry(FCheckResult& hit, const FVector& location, const FVector& extent); // 8239ff18
    // the same for a trace through the models of the levels
    UBOOL LevelLineCheck(FCheckResult& hit, AActor* owner, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags); // 823a0c70
    FCheckResult* MultiPointCheck(FMemStack& mem, const FVector& location, const FVector& extent, DWORD traceFlags); // 8239ffa8
    // moves location up, down or away from a wall. bNoWay is set when even a flat box does not fit
    UBOOL AdjustSpot(FVector& location, const FVector& extent, UBOOL& bNoWay); // 8239d8d0
    // what an actor at a place pushes away or touches. true when something is in the way that does not give in.
    // an actor that pushes others is left at the place
    UBOOL CheckEncroachment(AActor* actor, FVector testLocation, FRotator testRotation, UBOOL bTouchNotify); // 8239f500
    // moves location to a near place where the box fits. false when there is none
    UBOOL FindSpot(const FVector& extent, FVector& location); // 8239dc90
    // moves an actor by delta and turns it, as far as it can. true when it could move at all
    UBOOL MoveActor(AActor* actor, const FVector& delta, const FRotator& newRotation, DWORD moveFlags, FCheckResult& hit); // 8239e3f8
    INT NotifyAcceptingConnection() override;                                          // 82376be8
    void NotifyProgress(const TCHAR* title, const TCHAR* message, FLOAT seconds) override; // 82373c88
    UBOOL NotifyAcceptingChannel(UChannel* channel) override;                          // 82376c68
    UWorld* NotifyGetWorld() override { return this; }                                 // 8237a4e0
    void NotifyReceivedText(UNetConnection* connection, const TCHAR* text) override;   // 82377410
    UBOOL NotifySendingFile(UNetConnection* connection, FGuid guid) override;          // 82378178
    UBOOL DestroyActor(AActor* actor, UBOOL bNetForce = 0, UBOOL bShouldModifyLevel = 1); // 8239ced8
    // puts an actor at dest without a move. false when it does not fit there
    UBOOL FarMoveActor(AActor* actor, const FVector& dest, UBOOL bTest = 0, UBOOL bNoCheck = 0, UBOOL bAttachedMove = 0); // 8239e048
    // takes the actor out of its level. returns how often it was in it
    INT RemoveActor(AActor* actor, UBOOL bShouldModifyLevel); // 82373b40
    // destroys what the coming level does not want and forgets the music that plays
    static void CleanUpForLevelTransition(); // 8239d4e8
    // the views say where the players are. without them only what is asked for counts
    void UpdateLevelStreaming(const TArray<struct FSceneView*>* views = nullptr);                          // 82375258
    void FlushLevelStreaming(const TArray<FSceneView*>* views = nullptr, UBOOL bOnlyFlushVisibility = 0); // 82375868
    UBOOL AllowLevelLoadRequests() const;                         // 82375950
    void AddToWorld(ULevelStreaming* streaming, const FVector& offset); // 82374188
    void RemoveFromWorld(ULevelStreaming* streaming);             // 823749f8
    void UpdateCrossLevelPaths(UBOOL bIsRemovingLevel, ULevel* level); // 82373e20
    void RemoveLevelLists(ULevel* level);                         // 82376900
    // logs a player in and gives it its controller. error says why not
    APlayerController* SpawnPlayActor(UPlayer* player, BYTE remoteRole, const FURL& url, FString& error); // 8239d5d0
    AActor* SpawnActor(UClass* actorClass, FName name, const FVector& location, const FRotator& rotation, AActor* templ = nullptr,
        UBOOL bNoCollisionFail = 0, UBOOL bRemoteOwned = 0, AActor* owner = nullptr, APawn* instigator = nullptr, UBOOL bNoFail = 0); // 8239c928
};

// the change to another world while the connections stay
UBOOL StartSeamlessTravel(const FURL& url); // 82378480
void TickSeamlessTravel();                  // 82378650
void CancelSeamlessTravel();

// what the collector is told before and after it runs
void PrepareLevelsForCollection(); // 82374e28
void ForgetUnloadedPackages();     // 823750e0

extern UWorld* GWorld;   // 82bfa09c
extern UEngine* GEngine; // 82bed138
