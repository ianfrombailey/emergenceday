#include "WarContent.h"
#include "Decomp.h"

DWORD XContentGetDeviceData(DWORD deviceId, FContentDeviceData& data) { NOT_PORTED(0x82611878); }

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

DWORD XContentCreate(DWORD user, const char* root, const FContentData& data, DWORD flags) { NOT_PORTED(0x82611900); }
DWORD XContentClose(const char* root) { NOT_PORTED(0x82611858); }
DWORD XContentDelete(DWORD user, const FContentData& data) { NOT_PORTED(0x82611850); }
DWORD XContentGetCreator(DWORD user, const FContentData& data, UBOOL& isCreator) { NOT_PORTED(0x82611860); }
DWORD XContentCreateEnumerator(DWORD user, DWORD device, DWORD type, DWORD flags, DWORD count, DWORD& bufferSize, void*& handle) { NOT_PORTED(0x82611868); }
DWORD XContentEnumerate(void* handle, void* buffer, DWORD bufferSize, DWORD& count) { NOT_PORTED(0x826120b0); }
DWORD XUserGetName(DWORD user, char* name, DWORD size) { NOT_PORTED(0x82611bd8); }
UBOOL ContentFileExists(const char* path) { NOT_PORTED(0x82611e90); }
DWORD ReadContentFile(const char* path, void*& data, DWORD& size) { NOT_PORTED(0x82612390); }
void WriteContentFile(const char* path, const void* data, DWORD size) { NOT_PORTED(0x826120c8); }
DWORD XNetGetTitleXnAddr(FTitleNetAddress& address) { NOT_PORTED(0x826ba108); }
