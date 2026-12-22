// the tree of navigation points and paths by place.
#pragma once
#include "UnNavigation.h"

struct FNavigationOctreeNode {
    FNavigationOctreeNode* Children; // eight of them or none
    TArray<FNavigationOctreeObject*> Objects; // 0x04
};

void RemoveFromNode(FNavigationOctreeObject* object); // 823b18a8
