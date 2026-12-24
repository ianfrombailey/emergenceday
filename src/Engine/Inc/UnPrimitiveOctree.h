// the octree that finds the components near a line, a box or a sphere.
#pragma once

#include "UnOctree.h"
#include "UnWorld.h"

class FPrimitiveOctree;

class FPrimitiveOctreeNode {
public:
    TArray<UPrimitiveComponent*> Primitives;
    FPrimitiveOctreeNode* Children = nullptr; // eight of them or none
    INT Index = 0;                            // the place in the node list of the tree

    ~FPrimitiveOctreeNode() { delete[] Children; } // 82569878

    void RemoveAllPrimitives(FPrimitiveOctree& tree); // 825698e8
    // puts a component into the one smallest node that holds it whole
    void SingleNodeFilter(UPrimitiveComponent* primitive, FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds); // 82569988
    // puts a component into every small node it touches. false when that takes too many nodes
    UBOOL MultiNodeFilter(UPrimitiveComponent* primitive, FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds); // 82569a20
    void StorePrimitive(UPrimitiveComponent* primitive, FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds);   // 82569f08

    void GetPrimitives(TArray<UPrimitiveComponent*>& primitives); // 82569b88
    void GetIntersectingPrimitives(const FBox& box, TArray<UPrimitiveComponent*>& primitives, const FOctreeNodeBounds& bounds); // 82569c80
    // enter and leave are the times at which the line passes the sides of this node
    void ActorZeroExtentLineCheck(FPrimitiveOctree& tree, FVector enter, FVector leave, const FOctreeNodeBounds& bounds); // 8256a228
    void ActorNonZeroExtentLineCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds);          // 8256a940
    void ActorEncroachmentCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds);               // 8256ace0
    void ActorPointCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds);                      // 8256afc0
    void ActorRadiusCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds);                     // 8256b290
    void ActorRadiusOverlapCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds, FLOAT radiusSquared); // 8256b4d0
    void ActorOverlapCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds, FLOAT radiusSquared);       // 8256b758
    void Draw(ULineBatchComponent* lines, FColor color, UBOOL bDrawChildren, const FOctreeNodeBounds& bounds) const; // 8256ba08
    void GetChildNodes(TArray<FPrimitiveOctreeNode*>& nodes); // 8256ccd8
};

class FPrimitiveOctree : public FPrimitiveHashBase {
public:
    FPrimitiveOctreeNode* RootNode; // 0x04
    TArray<FPrimitiveOctreeNode*> Nodes; // what the numbers in OctreeNodes of a component stand for

    // the check that runs now
    FCheckResult* Result = nullptr; // 0x0c
    FMemStack* Mem = nullptr;       // 0x10
    FVector End = {};               // 0x14
    FVector Start = {};             // 0x20
    FVector Direction = {};         // 0x38
    FVector OneOverDirection = {};  // 0x44
    FVector Extent = {};            // 0x50
    DWORD TraceFlags = 0;           // 0x5c
    AActor* SourceActor = nullptr;  // 0x60
    ULightComponent* SourceLight = nullptr; // 0x64
    FLOAT RadiusSquared = 0.f;      // 0x68
    FBox Box = {};                  // 0x6c
    UBOOL bIsZeroExtent = 0;        // 0x8c
    TArray<UPrimitiveComponent*> FailedPrimitives; // 0x90, those that a split would put into too many nodes
    FCheckResult* NearestResult = nullptr; // 0x9c
    // the line of a check without extent is mirrored until it runs upwards along every axis
    FVector MirroredStart = {};     // 0xa0
    INT ParallelAxes = 0;           // 0xac, the axes along which the line does not move
    INT ChildMirror = 0;            // 0xb0, the bits of a child's number that are mirrored
    UBOOL bShowOctree = 0;          // 0xb4

    FPrimitiveOctree();
    ~FPrimitiveOctree() override; // 8256bbf0
    void Tick() override; // 8256bc68
    void AddPrimitive(UPrimitiveComponent* primitive) override;    // 8256bce0
    void RemovePrimitive(UPrimitiveComponent* primitive) override; // 8256bee0
    FCheckResult* ActorLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags, AActor* source,
        ULightComponent* light) override; // 8256bf98
    FCheckResult* ActorPointCheck(FMemStack& mem, const FVector& location, const FVector& extent, DWORD traceFlags) override; // 8256c658
    FCheckResult* ActorRadiusCheck(FMemStack& mem, const FVector& location, FLOAT radius, UBOOL bUseOverlapCheck) override; // 8256c7e0
    FCheckResult* ActorEncroachmentCheck(FMemStack& mem, AActor* actor, FVector location, FRotator rotation, DWORD traceFlags) override; // 8256c960
    FCheckResult* ActorOverlapCheck(FMemStack& mem, AActor* owner, const FVector& location, FLOAT radius) override; // 8256cb48
    void GetIntersectingPrimitives(const FBox& box, TArray<UPrimitiveComponent*>& primitives) override; // 8256ccb0
    void GetPrimitives(TArray<UPrimitiveComponent*>& primitives) override; // 8256cc98
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override; // 8256cd40

    void AddResult(const FCheckResult& hit);
    void BeginCheck(FMemStack& mem);
};

// whether a line reaches into a box
UBOOL LineBoxIntersect(const FVector& center, const FVector& extent, const FVector& start, const FVector& direction, const FVector& oneOverDirection); // 82569688
