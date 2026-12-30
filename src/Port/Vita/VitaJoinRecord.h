// port: what putting several pairs of shaders together came to (VitaShaderJoin.h), kept from run to run and shipped in the package. the
// texts are long and only name their compiled shaders, so a record has their names and what a draw needs to know of them. read and
// written by the game (VitaGfx.cpp) and by the tool that makes the package's records from the disc's shaders.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "VitaShaderJoin.h"
#include "XenosCg.h"

namespace joinrecord {

constexpr uint32_t Mark = 0x434a5247, Version = 2; // GRJC
constexpr uint32_t MostHalves = 4;

inline uint64_t Mix(uint64_t hash, const void* data, size_t bytes)
{
    const uint8_t* const at = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < bytes; i++)
        hash = (hash ^ at[i]) * 0x100000001b3ull;
    return hash;
}
constexpr uint64_t Seed = 0xcbf29ce484222325ull;

// what a file of records holds for: another translator writes other texts
inline uint64_t StampOf(uint64_t translator) { return Mix(translator ^ Seed, &Version, sizeof(Version)); }

// one pair of a set. the contents are the same in every run (VitaGfx ContentOf), the names decide what two pairs share
struct Half {
    uint64_t Vertex, Pixel;
    const shaderjoin::Names *VertexNames, *PixelNames;
    const xenos::CgVariant* Variant;
    bool PreSkinned;
    const uint8_t* Slots; // 16
    uint32_t Reads;       // the elements of a vertex that the vertex shader reads (ReadsOf)
};
inline uint32_t ReadsOf(const xenos::ParsedShader& vertex)
{
    uint32_t reads = 0;
    for (const xenos::VertexFetchBinding& fetch : vertex.Fetches)
        if (const uint32_t slot = xenos::SemanticSlot(fetch.Usage, fetch.UsageIndex); slot < xenos::SemanticSlots)
            reads |= 1u << slot;
    return reads;
}
inline uint64_t MixNames(uint64_t hash, const shaderjoin::Names* names)
{
    const uint32_t has = names != nullptr;
    hash = Mix(hash, &has, sizeof(has));
    if (!names)
        return hash;
    hash = Mix(hash, names->Registers, sizeof(names->Registers));
    hash = Mix(hash, names->Samplers, sizeof(names->Samplers));
    for (const bool lights : names->LightsRegister)
        hash = (hash ^ uint8_t(lights)) * 0x100000001b3ull;
    for (const bool lights : names->LightsSampler)
        hash = (hash ^ uint8_t(lights)) * 0x100000001b3ull;
    return hash;
}
// everything the joined texts are made from
inline uint64_t KeyOf(const Half* halves, uint32_t count, bool straightReads)
{
    const uint32_t head[2] = {count, straightReads};
    uint64_t key = Mix(Seed, head, sizeof(head));
    for (uint32_t h = 0; h < count; h++) {
        const Half& half = halves[h];
        const xenos::CgVariant& v = *half.Variant;
        // a vertex's form counts only where the text depends on it: two meshes may differ in elements this shader never reads, and the
        // order of the bytes is asked for where the number of components is not given
        uint64_t components = 0;
        uint32_t reversed = 0, swapped = 0;
        for (uint32_t slot = 0; slot < xenos::SemanticSlots; slot++) {
            if (!(half.Reads >> slot & 1))
                continue;
            if (const uint64_t given = v.Components >> (slot * 2) & 3)
                components |= given << (slot * 2);
            else if (v.Reversed >> slot & 1)
                reversed |= 1u << slot;
            else if (v.Swapped >> slot & 1)
                swapped |= 1u << slot;
        }
        key = Mix(key, &half.Vertex, sizeof(half.Vertex));
        key = Mix(key, &half.Pixel, sizeof(half.Pixel));
        key = MixNames(key, half.VertexNames);
        key = MixNames(key, half.PixelNames);
        const uint32_t looks[] = {uint32_t(v.AlphaFunc), uint32_t(v.ColorScale), uint32_t(v.ScreenSpace), uint32_t(v.DepthBias), uint32_t(v.ClipPlanes), uint32_t(v.ViewSamplers),
                                  uint32_t(v.ViewTarget), reversed, swapped, uint32_t(v.Curve), uint32_t(half.PreSkinned)};
        key = Mix(key, looks, sizeof(looks));
        key = Mix(key, &components, sizeof(components));
        const float colors[2] = {float(v.ColorMin), float(v.ColorMax)};
        key = Mix(key, colors, sizeof(colors));
        key = Mix(key, half.Slots, 16);
    }
    return key;
}

struct Record {
    bool Good = false; // false: they cannot be joined
    uint64_t Texts[2] = {}, Contents[2] = {}; // vertex, pixel
    uint32_t Attributes = 0, Sizes = 0;
    std::vector<shaderjoin::From> Constants[2];
    std::vector<shaderjoin::Same> Sames;
};

// where the constants of each joined shader stand among a draw's registers: the first pair's in their own, the others' from register
// 256 on in the order they come. false when there are more than fit
inline bool MapOf(const std::vector<shaderjoin::From>& constants, std::vector<uint16_t>& map)
{
    uint32_t next = 256;
    for (const shaderjoin::From& one : constants)
        map.push_back(one.Half ? uint16_t(next++) : one.Register);
    return next <= 512;
}
// a record's constants and contents, from the texts just joined. names: the texts' names in the shader cache
inline bool Take(Record& r, const shaderjoin::Joined& joined, uint64_t vertexName, uint64_t pixelName)
{
    r.Texts[0] = vertexName;
    r.Texts[1] = pixelName;
    r.Constants[0] = joined.VertexConstants;
    r.Constants[1] = joined.PixelConstants;
    r.Sames = joined.Sames;
    for (int pixel = 0; pixel < 2; pixel++) {
        std::vector<uint16_t> map;
        if (!MapOf(r.Constants[pixel], map))
            return false;
        // (VitaGfx ContentOf of a shader that is only a text; the program index goes by it, and keeps the constants' places)
        const std::string& text = pixel ? joined.Pixel : joined.Vertex;
        const uint8_t flags[4] = {uint8_t(pixel), true, false, false};
        r.Contents[pixel] = Mix(Mix(Mix(Seed, text.data(), text.size()), flags, sizeof(flags)), map.data(), map.size() * sizeof(uint16_t));
    }
    return r.Good = true;
}

// a record's words: the mark, how many words, the key, then the rest. registers are below 4096, halves below 4
inline std::vector<uint32_t> Write(uint64_t key, const Record& r)
{
    std::vector<uint32_t> words = {Mark, 0, uint32_t(key), uint32_t(key >> 32), uint32_t(r.Good)};
    if (r.Good) {
        for (const uint64_t* pair : {r.Texts, r.Contents})
            for (int i = 0; i < 2; i++) {
                words.push_back(uint32_t(pair[i]));
                words.push_back(uint32_t(pair[i] >> 32));
            }
        words.push_back(r.Attributes);
        words.push_back(r.Sizes);
        words.push_back(uint32_t(r.Constants[0].size()) | uint32_t(r.Constants[1].size()) << 10 | uint32_t(r.Sames.size()) << 20);
        std::vector<uint16_t> all;
        const auto put = [&all](const shaderjoin::From& from) { all.push_back(uint16_t(from.Half << 12 | from.Register)); };
        for (const auto& constants : r.Constants)
            for (const shaderjoin::From& from : constants)
                put(from);
        for (const shaderjoin::Same& same : r.Sames) {
            put(same.A);
            put(same.B);
            all.back() |= uint16_t(same.Pixel << 15);
        }
        if (all.size() & 1)
            all.push_back(0);
        const size_t at = words.size();
        words.resize(at + all.size() / 2);
        std::memcpy(words.data() + at, all.data(), all.size() * 2);
    }
    words[1] = uint32_t(words.size());
    return words;
}
// the words from the mark on; false when they are not a whole record of that key
inline bool Read(const uint32_t* words, size_t count, uint64_t key, Record& r)
{
    if (count < 5 || words[0] != Mark || words[1] > count || words[2] != uint32_t(key) || words[3] != uint32_t(key >> 32))
        return false;
    r = Record();
    if (!words[4])
        return words[1] == 5;
    if (words[1] < 16)
        return false;
    std::memcpy(r.Texts, words + 5, 16);
    std::memcpy(r.Contents, words + 9, 16);
    r.Attributes = words[13];
    r.Sizes = words[14];
    const uint32_t vertex = words[15] & 1023, pixel = words[15] >> 10 & 1023, sames = words[15] >> 20;
    const size_t halves = vertex + pixel + sames * 2;
    if (words[1] != 16 + (halves + 1) / 2)
        return false;
    std::vector<uint16_t> all(halves);
    std::memcpy(all.data(), words + 16, halves * 2);
    size_t at = 0;
    const auto take = [&](uint16_t mask) {
        const uint16_t one = all[at++] & mask;
        return shaderjoin::From{uint8_t(one >> 12), uint16_t(one & 0xfff)};
    };
    for (uint32_t i = 0; i < vertex; i++)
        r.Constants[0].push_back(take(0xffff));
    for (uint32_t i = 0; i < pixel; i++)
        r.Constants[1].push_back(take(0xffff));
    for (uint32_t i = 0; i < sames; i++) {
        const shaderjoin::From a = take(0xffff);
        const bool ofPixels = all[at] >> 15;
        r.Sames.push_back({a, take(0x7fff), ofPixels});
    }
    r.Good = true;
    return true;
}

}
