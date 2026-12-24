// a reader for the xbox disc file system (xdvdfs) of a 360 disc image. portable: it reads through Source.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace port::xdvdfs {

constexpr uint32_t SectorSize = 2048;

// where the image's bytes come from
class Source {
public:
    virtual ~Source() = default;
    virtual uint64_t Size() = 0;
    // false unless all of size was read
    virtual bool Read(uint64_t offset, void* data, size_t size) = 0;
};

struct Entry {
    // relative to the root, '/' between folders
    std::string Path;
    uint32_t Sector;
    uint32_t Size;
    bool Folder;
};

class Image {
public:
    explicit Image(Source& source) : m_source(source) {}
    // finds the game partition. false when the image has none.
    bool Open();
    uint64_t Partition() const { return m_partition; }
    // every file and folder, each folder before what it holds. false for a damaged table.
    bool List(std::vector<Entry>& entries);
    // a piece of a file, at offset within it
    bool ReadFile(const Entry& entry, uint64_t offset, void* data, size_t size);

private:
    bool ReadTable(const std::string& folder, uint32_t sector, uint32_t size, int depth, std::vector<Entry>& entries);

    Source& m_source;
    uint64_t m_partition = 0;
    uint32_t m_rootSector = 0;
    uint32_t m_rootSize = 0;
};

}
