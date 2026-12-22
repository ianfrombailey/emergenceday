#include "NpScene.h"

NpPhysicsSDK* GNpPhysicsSDK;

// 8295b450
u32 NxIdPool::Take()
{
    if (Free.Size() == 0)
        return Next++;
    u32 lowest = 0;
    for (u32 i = 1; i < Free.Size(); ++i)
        if (Free[i] < Free[lowest])
            lowest = i;
    const u32 id = Free[lowest];
    Free.ReplaceWithLast(lowest);
    return id;
}
