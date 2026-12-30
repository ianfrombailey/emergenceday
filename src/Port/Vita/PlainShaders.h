// the pixel shaders that stand in for one the package does not have. the list tool puts them on every list, so they are always there
#pragma once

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
// free sampler, by one more constant (1 / target size, then the offsets' scale). the list tool makes the same texts through here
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
                 "    {\n        float2 bend = float2(color.x - color.z, color.y - color.w) * " + k + ".zw;\n        float2 bentAt = saturate(windowPosition.xy * " + k +
                     ".xy + bend);\n        outColor = float4(tex2D(t" + n + ", min(bentAt * tv" + n + ".xy, tv" + n +
                     ".zw)).xyz * u_scale.xyz, saturate((abs(bend.x) + abs(bend.y)) * 400.0));\n    }\n");
    if (text.find("windowPosition : WPOS") == std::string::npos)
        text.insert(head + std::strlen("void main(\n"), "    float4 windowPosition : WPOS,\n");
    text.insert(head, "uniform sampler2D t" + n + " : TEXUNIT" + n + ";\nuniform float4 tv" + n + ";\nuniform float4 u_scale;\n");
    const std::string wider = "uniform float4 c[" + std::to_string(result.Constants + 1) + "];\n";
    if (result.Constants)
        text.replace(count, counted.size(), wider);
    else
        text.insert(count + std::strlen("#define c pixelConstants\n"), wider);
    *sampler = slot;
    *out = text;
    return true;
}

}
