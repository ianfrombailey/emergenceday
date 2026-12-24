// the part of the system library that only counts. the other calls belong to the host.
#include "UnLiveSystem.h"

// a package holds blocks of 4 KB, with tables of hashes for each 170 blocks in up to three levels
QWORD XContentCalculateSize(QWORD contentSize, DWORD numberOfDirectories)
{
    constexpr QWORD BlockSize = 0x1000;
    constexpr QWORD BlocksPerTable = 170;
    const auto tablesFor = [](QWORD blocks) { return (blocks + BlocksPerTable - 1) / BlocksPerTable; };
    const QWORD directorySize = (static_cast<QWORD>(numberOfDirectories) * 0x40 + 0x103f) & ~(BlockSize - 1);
    const QWORD blocks = (directorySize * 2 + ((contentSize + BlockSize - 1) & ~(BlockSize - 1))) / BlockSize;
    const QWORD level0 = tablesFor(blocks);
    const QWORD level1 = level0 < 2 ? 0 : tablesFor(level0);
    const QWORD level2 = level1 < 2 ? 0 : tablesFor(level1);
    return ((level0 + level1 + level2) * 2 + blocks + 26) * BlockSize;
}
