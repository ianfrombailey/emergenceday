// a box that moves through the bsp of a brush, or stands in it.
#pragma once

#include "UnModel.h"

struct FCheckResult;

constexpr INT INDEX_NONE = -1;

// the four words at 0x28 of a node. FBspNode has their names one place too late, these give what the words are.

// 825707e8: the line where two planes meet, false when they are parallel
UBOOL IntersectPlanes(FVector& point, FVector& direction, const FPlane& a, const FPlane& b);

class FBoxCheck {
public:
    FBoxCheck(FCheckResult& hit, const UModel& model, AActor* owner, const FVector& extent, DWORD nodeFlags);
    // 8256f458: walks down to the leaves the box can touch and tests the hull of each solid one
    void CheckNode(INT iParent, INT iNode, UBOOL bIsFront, UBOOL bOutside);
    // 8256dfb8: the same for a box that stands at End, false when it is in a solid leaf
    UBOOL CheckPoint(INT iParent, INT iNode, UBOOL bOutside);

    FCheckResult& Hit;           // 0x00
    const UModel& Model;         // 0x04
    AActor* Owner;               // 0x08
    FMatrix LocalToWorld;        // 0x10
    FVector Extent;              // 0x50
    DWORD NodeFlags;             // 0x5c
    INT NumHulls = 0;            // 0x60
    FVector EnterNormal = {};    // 0x64
    FVector HullMin = {};        // 0x70
    FVector HullMax = {};        // 0x7c
    FLOAT EnterTime = 0.f;       // 0x8c
    FLOAT LeaveTime = 0.f;       // 0x90
    FMatrix LocalToWorldAdjoint; // 0xa0
    FLOAT Determinant;           // 0xe0

    FVector End = {};      // 0x5f0
    FVector Start = {};    // 0x5fc
    FVector Delta = {};    // 0x608
    FLOAT BestDistance = 0.f; // 0x5fc, only for a point: the least depth so far
    FLOAT Distance = 0.f;  // 0x614
    UBOOL bHit = 0;        // 0x618

private:
    static constexpr INT MaxHulls = 64;

    void SetupHull(const FBspNode& node);      // 8256dc10
    // both are false when the box cannot be in the hull, item is the node of the plane
    typedef UBOOL (FBoxCheck::*FClip)(const FPlane& plane, INT item);
    UBOOL ClipLine(const FPlane& plane, INT item);  // 8256f318
    UBOOL ClipPoint(const FPlane& plane, INT item); // 8256de70
    UBOOL ClipToHull(FClip clip);

    FPlane Hulls[MaxHulls];     // 0xe4
    INT HullNodes[MaxHulls];    // the list at 0x5e4 without its flags
    DWORD HullSigns[MaxHulls];  // 0x4e4, two bits for each axis: 1 below zero, 2 above
};
