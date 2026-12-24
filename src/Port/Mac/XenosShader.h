// port: xenos shader containers and their translation to metal shading language.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace xenos {

struct VertexFetchBinding {
    uint32_t Slot;
    uint32_t Usage;
    uint32_t UsageIndex;
};

struct ShaderSemantic {
    uint32_t Register;
    uint32_t Usage;
    uint32_t UsageIndex;
    uint32_t Mask;
};

struct LiteralRange {
    uint32_t Start;
    std::vector<float> Values;
};

struct ParsedShader {
    bool Pixel = false;
    std::vector<uint32_t> Code;
    std::vector<LiteralRange> Literals;
    // the integer (loop) constants the shader carries: count in bits 0-7, start 8-15, step 16-23
    std::vector<uint32_t> IntLiterals;
    std::vector<VertexFetchBinding> Fetches;
    std::vector<ShaderSemantic> Semantics;
    // a pixel shader that reads the generated parameters (screen position) from the register after its inputs
    bool ParamGen = false;
    // a pixel shader that exports to memory (eA, eM0..4): its writes go to a device buffer (buffer 3)
    bool MemExport = false;
};

bool ParseShader(const void* container, ParsedShader* out);
// the slot a semantic takes between a vertex and a pixel shader
uint32_t SemanticSlot(uint32_t usage, uint32_t index);
constexpr uint32_t SemanticSlots = 24;

struct MslResult {
    std::string Source;
    // the bound attributes of a vertex shader, by attribute index
    std::vector<VertexFetchBinding> Attributes;
    uint32_t TextureMask = 0;
};

MslResult TranslateToMsl(const ParsedShader& shader);
// the msl of FetchAttribute and its context, shared with the hlsl path
const char* VertexFetchMsl();
// the clip distances of a vertex shader's output struct, and the lines that fill them
extern const char* const ClipOutputMsl;
std::string ClipDistancesMsl(const char* output);

}
