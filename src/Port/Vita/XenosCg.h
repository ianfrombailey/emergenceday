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
};

bool ParseShader(const void* container, ParsedShader* out);
// the slot a semantic takes between a vertex and a pixel shader, and among a vertex shader's attributes
uint32_t SemanticSlot(uint32_t usage, uint32_t index);
constexpr uint32_t SemanticSlots = 24;

// a value a short pixel shader takes ready made from the vertices: its type and its sum, of the console's interpolators (s<slot>) and of
// pixel constants lent to the vertex shader (pk[n])
struct CgLink {
    std::string Type;
    std::string Value;
};

// what a program is compiled for, apart from its microcode
// the one scene frame: a pixel shader drawn straight into the picture that is shown ends with what the final pass did to the
// wide one (the levels, the desaturation, the colour scale, the overlay and the gamma), from six pixel registers the frame
// sets once (CurveRegister on, in the final pass's order; their spare fourth numbers carry the level below).
// CurveWhole: a colour that stands in the picture or is laid over it by its alpha. CurveAlone: a colour the blend multiplies
// the picture by, which takes the two powers only. CurveAdded: a colour the blend adds to the picture. the curve is steep at
// its foot, so a faint layer sent through it from black comes out many times too bright: it goes through from a level
// taken to lie under it (register 3's w) and that level's own result (the w of registers 1, 2 and 5) is taken off again.
// CurveAddedByAlpha: the same for a blend that adds the colour times its alpha: the alpha is multiplied in ahead of the
// curve and divided out after it, as the blend multiplies by it once more
constexpr uint32_t CurveNone = 0, CurveWhole = 1, CurveAlone = 2, CurveAdded = 3, CurveAddedByAlpha = 4;
constexpr uint32_t CurveRegister = 250, CurveRegisters = 6;
constexpr const char* CurveBegin = "    // curve\n";
constexpr const char* CurveEnd = "    // curve done\n";
// the lines that do it to the float4 named colour; reg writes register CurveRegister + k as the text reads its constants
template <class Reg>
inline std::string CurveTail(uint32_t form, const std::string& colour, Reg reg)
{
    const std::string c0 = reg(0), c1 = reg(1), c2 = reg(2), c3 = reg(3), c4 = reg(4), c5 = reg(5);
    const std::string least = "float3(1.0e-30, 1.0e-30, 1.0e-30)";
    if (form == CurveAlone)
        return "    " + colour + ".xyz = pow(max(saturate(" + colour + ".xyz), " + least + "), " + c2 + ".xyz * " + c4 + ".www);\n";
    if (form != CurveWhole && form != CurveAdded && form != CurveAddedByAlpha)
        return {};
    const bool whole = form == CurveWhole, byAlpha = form == CurveAddedByAlpha;
    const std::string taken = whole ? colour + ".xyz" : "(" + colour + ".xyz" + (byAlpha ? " * " + colour + ".w" : "") + " + " + c3 + ".www)";
    std::string text = "    {\n        float3 curved1 = pow(max(saturate(" + taken + " - " + c0 + ".xyz) * " + c1 + ".xyz, " + least + "), " + c2 +
                       ".xyz);\n        float3 mixed1 = curved1 * " + c0 + ".w + dot(curved1, " + c3 + ".xyz) + " + c5 + ".xyz;\n        " + colour +
                       ".xyz = pow(max(saturate(mixed1 * " + c4 + ".xyz), " + least + "), " + c4 + ".www);\n";
    if (!whole)
        text += "        " + colour + ".xyz = max(" + colour + ".xyz - float3(" + c1 + ".w, " + c2 + ".w, " + c5 + ".w), float3(0.0, 0.0, 0.0))" +
                (byAlpha ? " / max(" + colour + ".w, 0.004)" : "") + ";\n";
    return text + "    }\n";
}

struct CgVariant {
    // a pixel shader: its colour ends with the one scene frame's curve in this form (CurveNone for none)
    uint32_t Curve = CurveNone;
    // a pixel shader: texture coordinates that are an interpolator's numbers times and plus fixed numbers are worked out by
    // the vertex shader and read straight (CgResult::Links); its vertex shader is then made with those links
    bool StraightReads = false;
    // of them at most so many links, and whether they may read the pixel registers (lent to the vertex shader)
    uint32_t MostLinks = 16;
    bool LendsRegisters = true;
    // a vertex shader: the slots its pixel shader reads
    uint32_t Interpolators = 0;
    // a vertex shader: what its pixel shader takes instead (CgResult::Links and Borrowed), null or empty for the slots above
    const std::vector<CgLink>* Links = nullptr;
    const std::vector<uint16_t>* Borrowed = nullptr;
    // a vertex shader: the components its vertices give of each attribute, two bits a slot (0 for all four). the rest read
    // 0, 0 and 1, which the vita's gpu does not fill in itself.
    uint64_t Components = 0;
    // a vertex shader: the attributes whose four bytes its vertices hold last first, a bit a slot
    uint32_t Reversed = 0;
    // the same for a colour held blue first (its red and blue change places)
    uint32_t Swapped = 0;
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
    // a vertex shader: u_bias is added to its depth
    bool DepthBias = false;
    // a vertex shader with bones, for vertices the cpu has skinned: every bone reads as no move at all (TakeBonesAsDone)
    bool PreSkinned = false;
    // the bool constants (eight words), which what they turn off is left out for. without them they are uniforms.
    const uint32_t* BoolValues = nullptr;
    // instancing: console constant registers each instance gives instead. a vertex shader reads its own (VertexRegisters) as
    // attributes instV<reg> and passes the pixel shader's (PixelRegisters, attributes instJ<reg>) on in the interpolator slots
    // PixelSlots; a pixel shader reads its own from those slots
    uint32_t VertexInstanced = 0, PixelInstanced = 0;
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
// a bit for each sampler the shader fetches from
uint32_t TexturesRead(const ParsedShader& shader);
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

