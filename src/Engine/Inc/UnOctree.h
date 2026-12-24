// the octree of the navigation points.
#pragma once

#include "EngineClasses.h"

// a cube
struct FOctreeNodeBounds {
    FVector Center;
    FLOAT Extent;
};

// the child with this index: bit 2 is the upper half in x, bit 1 in y and bit 0 in z
FOctreeNodeBounds GetChildBounds(const FOctreeNodeBounds& bounds, INT child); // 825695e8
// the child that holds the whole box, -1 when it reaches into more than one
INT FindChild(const FOctreeNodeBounds& bounds, const FBox& box); // 823b1d58
// every child the box reaches into, the last one first
INT FindChildren(const FOctreeNodeBounds& bounds, const FBox& box, INT (&children)[8]); // 823b1c10

class FNavigationOctreeNode {
public:
    FNavigationOctreeNode* Children = nullptr; // eight of them or none
    TArray<FNavigationOctreeObject*> Objects;  // 0x04

    // adds every object of this node and its children that reaches into the sphere, extent is the box around the sphere
    void RadiusCheck(const FVector& point, FLOAT radiusSquared, const FBox& extent, TArray<FNavigationOctreeObject*>& objects,
        const FOctreeNodeBounds& bounds); // 823b13a8
    void AddObject(FNavigationOctreeObject* object, const FOctreeNodeBounds& bounds); // 823b1150
    // adds every object that the box overlaps, a path only when the box reaches into its cylinder
    void OverlapCheck(const FBox& box, TArray<FNavigationOctreeObject*>& objects, const FOctreeNodeBounds& bounds); // 823b1638
    void CollectStats(INT& numNodes, INT& numObjects) const; // 823b1940
};

class FNavigationOctree {
public:
    FNavigationOctreeNode* RootNode; // 0x00

    void RadiusCheck(const FVector& point, FLOAT radius, TArray<FNavigationOctreeObject*>& objects); // 821c2910
    UBOOL Exec(const TCHAR* cmd, class FOutputDevice& ar); // 823b19b0
    void AddObject(FNavigationOctreeObject* object); // 823b1838
    void OverlapCheck(const FVector& point, const FVector& extent, TArray<FNavigationOctreeObject*>& objects); // 82372ef0
};
