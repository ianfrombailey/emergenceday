#include "Xdvdfs.h"

#include <cstring>

namespace port::xdvdfs {

namespace {

const char Magic[] = "MICROSOFT*XBOX*MEDIA";
constexpr size_t MagicSize = sizeof(Magic) - 1;
// the volume descriptor's sector in the partition
constexpr uint64_t DescriptorAt = 32 * SectorSize;
// plain xiso, xgd2, xgd3, xgd1
const uint64_t PartitionOffsets[] = {0, 0xFD90000, 0x2080000, 0x18300000};
constexpr uint32_t MaxTable = 2 * 1024 * 1024; // a folder of 30,000 files: more is a damaged image, not a request for memory
constexpr int MaxDepth = 64;
constexpr uint8_t FolderBit = 0x10;

uint32_t Word(const uint8_t* p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24;
}

uint16_t Half(const uint8_t* p)
{
    return static_cast<uint16_t>(p[0] | p[1] << 8);
}

}

bool Image::Open()
{
    const uint64_t size = m_source.Size();
    for (uint64_t offset : PartitionOffsets) {
        uint8_t sector[SectorSize];
        if (offset + DescriptorAt + SectorSize > size || !m_source.Read(offset + DescriptorAt, sector, sizeof(sector)))
            continue;
        if (std::memcmp(sector, Magic, MagicSize) != 0 || std::memcmp(sector + 0x7EC, Magic, MagicSize) != 0)
            continue;
        m_partition = offset;
        m_rootSector = Word(sector + 20);
        m_rootSize = Word(sector + 24);
        return true;
    }
    return false;
}

bool Image::List(std::vector<Entry>& entries)
{
    entries.clear();
    return ReadTable(std::string(), m_rootSector, m_rootSize, 0, entries);
}

bool Image::ReadTable(const std::string& folder, uint32_t sector, uint32_t size, int depth, std::vector<Entry>& entries)
{
    if (size == 0)
        return true;
    if (depth > MaxDepth || size > MaxTable)
        return false;
    std::vector<uint8_t> table(size);
    if (!m_source.Read(m_partition + static_cast<uint64_t>(sector) * SectorSize, table.data(), size))
        return false;
    // an empty folder's table is all fill
    if (Half(&table[0]) == 0xFFFF && Half(&table[2]) == 0xFFFF)
        return true;

    // in order through the tree, so names come out sorted; a sector's unused end is 0xff fill the links skip over
    std::vector<uint8_t> seen(size / 4 + 1);
    std::vector<uint32_t> stack;
    uint32_t at = 0;
    bool have = true;
    while (have || !stack.empty()) {
        while (have) {
            if (at + 14 > size || seen[at / 4])
                return false;
            seen[at / 4] = 1;
            stack.push_back(at);
            const uint16_t left = Half(&table[at]);
            have = left != 0 && left != 0xFFFF;
            at = left * 4u;
        }
        const uint32_t node = stack.back();
        stack.pop_back();
        const uint8_t* p = &table[node];
        const uint8_t nameSize = p[13];
        if (nameSize == 0 || node + 14 + nameSize > size)
            return false;
        const std::string name(reinterpret_cast<const char*>(p + 14), nameSize);
        if (name == "." || name == ".." || name.find_first_of("/\\:") != std::string::npos ||
            name.find('\0') != std::string::npos)
            return false;
        Entry entry;
        entry.Path = folder.empty() ? name : folder + "/" + name;
        entry.Sector = Word(p + 4);
        entry.Size = Word(p + 8);
        entry.Folder = (p[12] & FolderBit) != 0;
        entries.push_back(entry);
        if (entry.Folder && !ReadTable(entry.Path, entry.Sector, entry.Size, depth + 1, entries))
            return false;
        const uint16_t right = Half(p + 2);
        have = right != 0 && right != 0xFFFF;
        at = right * 4u;
    }
    return true;
}

bool Image::ReadFile(const Entry& entry, uint64_t offset, void* data, size_t size)
{
    if (offset > entry.Size || size > entry.Size - offset)
        return false;
    return m_source.Read(m_partition + static_cast<uint64_t>(entry.Sector) * SectorSize + offset, data, size);
}

}
