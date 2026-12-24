// the game's disc, read in place from the player's image. only the vita has this, elsewhere the files lie in a folder.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace port::disc {

struct Place {
    uint64_t Offset; // in the image
    uint32_t Size;
    bool Folder;
};

// what paths into the image start with (GameRoot)
constexpr char Root[] = "image:";
// a path within the disc, '/' between folders, capitals or not
bool Find(const std::string& path, Place& place);
void List(const std::string& folder, const std::function<void(const char* name, const Place& place)>& each);
// from any thread. false unless all of it was read
bool Read(uint64_t offset, void* data, uint32_t size);

}
