#include "PxcContactCache.h"

#include <algorithm>

PxcContactCache::PxcContactCache()
{
    SphereQuery.Touched = &Touched;
    CapsuleQuery.Touched = &Touched;
    PlanesQuery.Touched = &Touched;
    BoxQuery.Touched = &Touched;
}

// 82a75b18
void PxcContactCache::ReserveStamps(u32 count)
{
    if (count <= Stamps.size())
        return;
    Stamps.assign((count + 256) & ~255u, 0);
    Stamp = static_cast<u32>(Stamps.size());
}

// 82a9a090
u32 PxcContactCache::NextStamp()
{
    if (++Stamp == 0)
    {
        std::fill(Stamps.begin(), Stamps.end(), 0);
        Stamp = static_cast<u32>(Stamps.size());
    }
    return Stamp;
}
