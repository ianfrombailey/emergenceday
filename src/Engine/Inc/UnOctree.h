// the octree of the navigation points.
#pragma once

#include "EngineClasses.h"

// a cube
struct FOctreeNodeBounds {
    FVector Center;
    FLOAT Extent;
};

class FNavigationOctreeNode {
public:
    // adds every object of this node and its children that reaches into the sphere, extent is the box around the sphere
    void RadiusCheck(const FVector& point, FLOAT radiusSquared, const FBox& extent, TArray<FNavigationOctreeObject*>& objects,
        const FOctreeNodeBounds& bounds); // 823b13a8
};

class FNavigationOctree {
public:
    FNavigationOctreeNode* RootNode; // 0x00

    void RadiusCheck(const FVector& point, FLOAT radius, TArray<FNavigationOctreeObject*>& objects); // 821c2910
};
