// the tree of navigation points and paths by place.
#pragma once
#include "UnNavigation.h"
#include "UnOctree.h"

// what the owner of an object is
enum ENavOctreeOwner : BYTE {
    NAVOCTREE_NavigationPoint = 1,
    NAVOCTREE_ReachSpec = 2,
};

constexpr FLOAT HalfWorldSize = 262144.f;
constexpr FOctreeNodeBounds NavigationRootBounds = {{0.f, 0.f, 0.f}, HalfWorldSize}; // 82bbe1c4

void RemoveFromNode(FNavigationOctreeObject* object); // 823b18a8
