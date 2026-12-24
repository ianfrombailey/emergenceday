// port: the console's shader microcode as cg, for the vita's shader compiler.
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
    // a pixel shader that exports to memory, which the vita cannot do
    bool MemExport = false;
    // a vertex shader that takes all its vertex data by a quarter of the vertex number (a sprite's four corners read one
    // particle) and tells the corners apart by the number. the d3d layer gives each corner its copy of the particle and its
    // number within the sprite, in the attribute slot CornerSlot.
    bool Corners = false;
};

bool ParseShader(const void* container, ParsedShader* out);
// the slot a semantic takes between a vertex and a pixel shader, and among a vertex shader's attributes
uint32_t SemanticSlot(uint32_t usage, uint32_t index);
constexpr uint32_t SemanticSlots = 24;
constexpr uint32_t CornerSlot = 18; // usage 4 (point size), which no shader of the game's reads

// a value a short pixel shader takes ready made from the vertices: its type and its sum, of the console's interpolators (s<slot>) and of
// pixel constants lent to the vertex shader (pk[n])
struct CgLink {
    std::string Type;
    std::string Value;
};

// what a program is compiled for, apart from its microcode
struct CgVariant {
    // a vertex shader: the slots its pixel shader reads
    uint32_t Interpolators = 0;
    // a vertex shader: what its pixel shader takes instead (CgResult::Links and Borrowed), null or empty for the slots above
    const std::vector<CgLink>* Links = nullptr;
    const std::vector<uint16_t>* Borrowed = nullptr;
    // a vertex shader: the components its vertices give of each attribute, two bits a slot (0 for all four). the rest read
    // 0, 0 and 1, which the vita's gpu does not fill in itself.
    uint64_t Components = 0;
    // a vertex shader: positions come in pixels
    bool ScreenSpace = false;
    // a vertex shader: the console's user clip planes in use (a bit each, six), against u_clip[plane] in clip space
    uint32_t ClipPlanes = 0;
    // dynamic resolution (VitaGfx): the samplers that read a screen sized picture, of which only the part tv<sampler>.xy is
    // drawn (their 2d fetches are scaled into it and kept at tv.zw); and a pixel shader drawing into one, whose window position
    // is scaled back by u_viewInv
    uint32_t ViewSamplers = 0;
    bool ViewTarget = false;
    // a pixel shader: the compare of its alpha test, 7 (always) for none
    uint32_t AlphaFunc = 7;
    // a pixel shader: its colour is scaled by u_scale
    bool ColorScale = false;
    // a pixel shader: what its target holds on the console, which the vita's is wider than (equal for any)
    float ColorMin = 0.f, ColorMax = 0.f;
    // a pixel shader: its colour is then multiplied by u_blendScale and u_blendAdd added (constant blend factors, see
    // ResolveConstantBlend)
    bool BlendConstant = false;
    // a pixel shader drawn without blending into a target whose alpha is still its clear colour's, 0: it writes that 0, so that the
    // colour mask can be whole (a partial one makes the gpu shade hidden surfaces too)
    bool OpaqueAlpha = false;
    // the bool constants (eight words), which what they turn off is left out for. without them they are uniforms.
    const uint32_t* BoolValues = nullptr;
    // instancing: console constant registers each instance gives instead. a vertex shader reads its own (VertexRegisters) as
    // attributes instV<reg> and passes the pixel shader's (PixelRegisters, attributes instJ<reg>) on in the interpolator slots
    // PixelSlots; a pixel shader reads its own from those slots
    uint32_t VertexInstanced = 0, PixelInstanced = 0;
    // a sprite's vertex shader (ParsedShader::Corners): the kind of sprite drawn and the turn of its picture, which the game
    // gives in constants 51 and 100. -1 leaves the shader to handle them all, which the compiler dies on for the lit ones.
    int SpriteKind = -1, SpriteTurn = 0;
    uint16_t VertexRegisters[12] = {};
    uint16_t PixelRegisters[12] = {};
    uint8_t PixelSlots[12] = {};
};

struct CgResult {
    // the samplers whose fetches read tv<sampler> (CgVariant::ViewSamplers)
    uint32_t Views = 0;
    std::string Source;
    // the attribute slots a vertex shader reads (named a<slot>)
    uint32_t Attributes = 0;
    // the interpolator slots a pixel shader reads
    uint32_t Interpolators = 0;
    // when not empty a pixel shader reads these instead (TEXCOORD0 on), and its vertex shader must be made with them. Borrowed are the
    // pixel constants they need: the vertex shader's uniform pk
    std::vector<CgLink> Links;
    std::vector<uint16_t> Borrowed;
    // samplers (named t<n>): all, the cubes and volumes among them, and those whose size it reads (ts<n>)
    uint32_t Textures = 0, Cubes = 0, Volumes = 0, Sizes = 0;
    // the constants it reads (c[0] to c[Constants - 1])
    uint32_t Constants = 0;
    // when not empty the constants are packed: c[k] is the console's register ConstantMap[k] (Constants entries)
    std::vector<uint16_t> ConstantMap;
    // the bool constants it reads (b<n>)
    std::vector<uint32_t> Bools;
    // its jumps became nested blocks (else a chain of clause tests, far slower)
    bool Structured = false;
    // control flow the translation leaves out
    bool Unsupported = false;
};

CgResult TranslateToCg(const ParsedShader& shader, const CgVariant& variant);
// differs for every version of the translator's source: what was kept of another one's results must not be used
uint64_t TranslatorStamp();

// the console's constant blend factors (12-15), which the vita's gpu lacks, moved into the pixel shader where that is exact.
// a constant source factor becomes one with the colour multiplied by it; a constant destination factor whose source factor
// is zero becomes the source colour (or alpha) with the shader writing the constant. the factors are the console's numbers.
struct ConstantBlend {
    // the shader does it (CgVariant::BlendConstant), with these for u_blendScale and u_blendAdd
    bool Shader = false;
    float Scale[4] = {1.f, 1.f, 1.f, 1.f};
    float Add[4] = {0.f, 0.f, 0.f, 0.f};
    // the factors to blend with then; a constant one left is not exact (its destination factor with a nonzero source)
    uint32_t Src = 1, Dest = 0, SrcAlpha = 1, DestAlpha = 0;
};

// op and opAlpha are the console's blend ops (2 and 3, min and max, take no factors); factor is the blend factor's rgba
ConstantBlend ResolveConstantBlend(uint32_t src, uint32_t dest, uint32_t srcAlpha, uint32_t destAlpha, uint32_t op, uint32_t opAlpha,
                                   const float* factor);

}

