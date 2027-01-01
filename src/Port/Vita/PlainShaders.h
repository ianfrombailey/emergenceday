// the pixel shaders that stand in for one the package does not have. the list tool puts them on every list, so they are always there
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>

#include "XenosCg.h"

namespace port::vita {

// sampler: the texture that is shown by the first texture coordinates, darkened as if in the shade. -1: grey without one
inline std::string PlainPixelText(int sampler)
{
    if (sampler < 0)
        return "float4 main() : COLOR { return float4(0.1, 0.1, 0.1, 0.0); }\n";
    const std::string n = std::to_string(sampler);
    return "uniform sampler2D t" + n + " : TEXUNIT" + n + ";\nfloat4 main(float4 v0 : TEXCOORD0) : COLOR { return float4(tex2D(t" + n + ", v0.xy).xyz * 0.35, 0.0); }\n";
}

// a distortion pixel shader's bent form: its colour, read as the console's offsets, moves a read of the picture in the lowest
// free sampler, by one more constant (1 / target size, the offsets' scale, the most of a pixel it may cover). the picture holds
// an eighth of the scene. the list tool makes the same texts through here
inline bool BentPixelText(const xenos::CgResult& result, uint32_t* sampler, std::string* out)
{
    uint32_t slot = 0;
    while (slot < 16 && (result.Textures >> slot & 1))
        slot++;
    std::string text = result.Source;
    const std::string n = std::to_string(slot), last = std::to_string(result.Constants);
    const size_t head = text.find("void main(\n"), tail = text.rfind("    outColor = color;\n");
    const std::string counted = "uniform float4 c[" + last + "];\n";
    const size_t count = result.Constants ? text.find(counted) : text.find("#define c pixelConstants\n");
    if (slot >= 16 || result.Unsupported || !result.Bools.empty() || head == std::string::npos || tail == std::string::npos || tail < head || count == std::string::npos || count > head)
        return false;
    const std::string k = "c[" + last + "]";
    text.replace(tail, std::strlen("    outColor = color;\n"),
                 "    {\n        float2 bend = float2(color.x - color.z, color.w - color.y) * " + k + ".z;\n        float2 bentAt = saturate(windowPosition.xy * " + k +
                     ".xy + bend);\n        outColor = float4(tex2D(t" + n + ", min(bentAt * tv" + n + ".xy, tv" + n +
                     ".zw)).xyz * 8.0, min((abs(bend.x) + abs(bend.y)) * 400.0, " + k + ".w));\n    }\n");
    if (text.find("windowPosition : WPOS") == std::string::npos)
        text.insert(head + std::strlen("void main(\n"), "    float4 windowPosition : WPOS,\n");
    text.insert(head, "uniform sampler2D t" + n + " : TEXUNIT" + n + ";\nuniform float4 tv" + n + ";\n");
    const std::string wider = "uniform float4 c[" + std::to_string(result.Constants + 1) + "];\n";
    if (result.Constants)
        text.replace(count, counted.size(), wider);
    else
        text.insert(count + std::strlen("#define c pixelConstants\n"), wider);
    *sampler = slot;
    *out = text;
    return true;
}

// a translucent pixel shader that mixes the scene behind it into its colour, in a form that does not read the scene: the share
// of the scene goes into the alpha, and the blend adds what is there now. the shader's own code runs with two scenes, black and
// white, which gives its colour and the share. for shaders where the scene comes in with one share for all three colours and
// not in the alpha (MixesSceneByColor). the list tool makes the same texts through here
inline bool SceneFreePixelText(const xenos::CgResult& result, uint32_t scene, std::string* out)
{
    std::string text = result.Source;
    const std::string n = std::to_string(scene), start = "void main(\n", fetch = "tex2D(t" + n + ",";
    const size_t head = text.find(start), body = head == std::string::npos ? head : text.find(")\n{\n", head);
    if (result.Unsupported || !result.Bools.empty() || body == std::string::npos || !(result.Textures >> scene & 1))
        return false;
    const std::string taken = text.substr(head + start.size(), body - head - start.size());
    // the names of what the vertex shader gives, in their order
    std::string names;
    for (size_t at = 0; at < taken.size();) {
        const size_t end = std::min(taken.find('\n', at), taken.size());
        const std::string line = taken.substr(at, end - at);
        at = end + 1;
        if (line.find(" out ") != std::string::npos)
            continue;
        const size_t last = line.find(" :"), first = last == std::string::npos ? last : line.rfind(' ', last - 1);
        if (first == std::string::npos)
            return false;
        names += line.substr(first + 1, last - first - 1) + ", ";
    }
    size_t reads = 0;
    for (size_t at; (at = text.find(fetch, head)) != std::string::npos; reads++) {
        size_t end = at + std::strlen("tex2D(");
        for (int depth = 1; depth && end < text.size(); end++)
            depth += text[end] == '(' ? 1 : text[end] == ')' ? -1 : 0;
        text.replace(at, end - at, "sceneIs");
    }
    const std::string sampler = "uniform sampler2D t" + n + " : TEXUNIT" + n + ";\n";
    const size_t declared = text.find(sampler);
    if (!reads || declared == std::string::npos || declared > head)
        return false;
    text.replace(head, start.size(), "void Whole(\n    float4 sceneIs,\n");
    text.erase(declared, sampler.size());
    // (the scene's texture holds an eighth of the scene)
    text += "\nvoid main(\n" + taken + ")\n{\n    float4 onBlack, onWhite;\n    Whole(float4(0.0, 0.0, 0.0, 0.0), " + names + "onBlack);\n    Whole(float4(0.125, 0.125, 0.125, 0.125), " + names +
            "onWhite);\n    float own = 1.0 - saturate(onWhite.y - onBlack.y);\n    outColor = float4(onBlack.xyz / max(own, 0.001), onBlack.w * own);\n}\n";
    *out = text;
    return true;
}
// the disc's translucent shaders that multiply the scene by a colour, by the hash of their code: no one alpha says that
inline bool MixesSceneByColor(uint64_t content)
{
    for (const uint64_t one : {0xa43976a8841bededull, 0xeb8fc278cc36bdbdull, 0xc39ca9dd31cb060full, 0xd790b9b2c552c04bull, 0x3fd7ab2f90871c31ull, 0xa0248028b0ea4625ull})
        if (content == one)
            return true;
    return false;
}

}
