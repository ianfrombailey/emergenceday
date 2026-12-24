#include "NxContactReport.h"

#include <cstring>

namespace
{
// the sign of the separation tells that the two features have a word each.
constexpr u32 LARGE_FEATURE = 0x80000000;
}

template<class T>
void NxContactStreamIterator::Read(T& value)
{
    memcpy(&value, Next, sizeof(T));
    Next += sizeof(T) / sizeof(u32);
}

bool NxContactStreamIterator::goNextPair()
{
    if (PairsLeft == 0)
        return false;
    --PairsLeft;
    Read(Shapes);
    PatchesLeft = *Next & 0xffff;
    Format = *Next++ >> 16;
    return true;
}

bool NxContactStreamIterator::goNextPatch()
{
    if (PatchesLeft == 0)
        return false;
    --PatchesLeft;
    Read(Normal);
    PointsLeft = *Next++;
    return true;
}

bool NxContactStreamIterator::goNextPoint()
{
    if (PointsLeft == 0)
        return false;
    --PointsLeft;
    Read(Point);
    const u32 separation = *Next++;
    const u32 bits = separation | LARGE_FEATURE;
    memcpy(&Separation, &bits, sizeof(bits));
    if (Format & STREAM_HAS_FORCES)
        ++Next;
    if (Format & STREAM_HAS_FEATURES)
        Next += separation & LARGE_FEATURE ? 2 : 1;
    return true;
}
