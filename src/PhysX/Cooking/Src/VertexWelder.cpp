#include "VertexWelder.h"

#include "IceCore.h"

#include <cstring>

// 82935d88
WeldedPoints WeldPoints(const NxVec3* points, u32 count)
{
    WeldedPoints out;
    if (!count)
        return out;
    std::vector<u32> bits(count * 3), keys(count);
    std::memcpy(bits.data(), points, count * sizeof(NxVec3));
    RadixSort sorter;
    for (u32 axis = 0; axis < 3; ++axis)
    {
        for (u32 i = 0; i < count; ++i)
            keys[i] = bits[i * 3 + axis];
        sorter.Sort(keys.data(), count, RADIX_UNSIGNED);
    }

    const u32* ranks = sorter.GetRanks();
    out.Remap.resize(count);
    out.Points.reserve(count);
    u32 previous[3] = {0xffffffff, 0xffffffff, 0xffffffff};
    for (u32 i = 0; i < count; ++i)
    {
        const u32 point = ranks[i];
        const u32* current = &bits[point * 3];
        if (std::memcmp(current, previous, sizeof(previous)))
            out.Points.push_back(points[point]);
        std::memcpy(previous, current, sizeof(previous));
        out.Remap[point] = static_cast<u32>(out.Points.size()) - 1;
    }
    return out;
}
