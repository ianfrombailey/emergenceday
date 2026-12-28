// the pixel shaders that stand in for one the package does not have. the list tool puts them on every list, so they are always there
#pragma once

#include <string>

namespace port::vita {

// sampler: the texture that is shown by the first texture coordinates, darkened as if in the shade. -1: grey without one
inline std::string PlainPixelText(int sampler)
{
    if (sampler < 0)
        return "float4 main() : COLOR { return float4(0.1, 0.1, 0.1, 0.0); }\n";
    const std::string n = std::to_string(sampler);
    return "uniform sampler2D t" + n + " : TEXUNIT" + n + ";\nfloat4 main(float4 v0 : TEXCOORD0) : COLOR { return float4(tex2D(t" + n + ", v0.xy).xyz * 0.35, 0.0); }\n";
}

}
