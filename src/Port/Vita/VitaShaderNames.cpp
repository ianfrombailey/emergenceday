// port: the names in a shader's constant table (VitaShaderNames.h).
#include "VitaShaderNames.h"

#include <cstddef>
#include <cstring>

namespace shaderjoin {
namespace {

uint32_t Word(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
uint32_t Half(const uint8_t* p) { return uint32_t(p[0]) << 8 | p[1]; }

// the baked light belongs to the mesh, everything else named after a light to that light
bool IsLights(const char* name)
{
    if (!std::strncmp(name, "LightMap", 8))
        return false;
    return !std::strncmp(name, "Light", 5) || !std::strncmp(name, "Spot", 4) || !std::strcmp(name, "ShadowTexture") || !std::strcmp(name, "ShadowCoordinateScaleBias");
}

}

void ReadNames(const void* container, Names* out)
{
    *out = {};
    const uint8_t* const bytes = static_cast<const uint8_t*>(container);
    const size_t size = size_t(Word(bytes + 4)) + Word(bytes + 8);
    // the table's head: its own size, the creator's name, the shader's version, the number of entries and where they start
    constexpr size_t head = 28, entry = 20;
    for (size_t at = 0; at + head <= size && at < 4096; at += 4) {
        const uint8_t* const table = bytes + at;
        if (Word(table) != head || Word(table + 16) != head || Word(table + 8) >> 16 < 0xfffe)
            continue;
        const uint32_t count = Word(table + 12);
        for (uint32_t i = 0; i < count && at + head + (i + 1) * entry <= size; i++) {
            const uint8_t* const one = table + head + i * entry;
            const size_t text = at + Word(one);
            if (text >= size || !std::memchr(bytes + text, 0, size - text))
                continue;
            const char* const name = reinterpret_cast<const char*>(bytes + text);
            const uint32_t set = Half(one + 4), first = Half(one + 6), registers = Half(one + 8);
            if (set != 2 && set != 3)
                continue;
            uint32_t hash = 0x811c9dc5;
            for (const char* c = name; *c; c++)
                hash = (hash ^ uint8_t(*c)) * 0x01000193;
            const bool lights = IsLights(name);
            for (uint32_t k = 0; k < registers; k++) {
                uint32_t number = (hash ^ k) * 0x01000193;
                number ^= number >> 15;
                number += number == 0;
                if (set == 2 && first + k < 256) {
                    out->Registers[first + k] = number;
                    out->LightsRegister[first + k] = lights;
                } else if (set == 3 && first + k < 16) {
                    out->Samplers[first + k] = number;
                    out->LightsSampler[first + k] = lights;
                }
            }
        }
        return;
    }
}

}
