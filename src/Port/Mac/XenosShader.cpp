#include "XenosShader.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <set>

namespace xenos {

namespace {

uint32_t Be32(const uint8_t* p)
{
    return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

struct Writer {
    std::string Text;
    void Line(const char* format, ...) __attribute__((format(printf, 2, 3)))
    {
        va_list args;
        va_start(args, format);
        va_list copy;
        va_copy(copy, args);
        const int length = std::vsnprintf(nullptr, 0, format, copy);
        va_end(copy);
        std::string buffer(static_cast<size_t>(length > 0 ? length : 0) + 1, '\0');
        std::vsnprintf(buffer.data(), buffer.size(), format, args);
        va_end(args);
        buffer.resize(buffer.size() - 1);
        Text += buffer;
        Text += '\n';
    }
};

const char* const VertexPrelude = R"(
struct AttributeInfo { uint Stream; uint Offset; uint Stride; uint Type; };
struct VertexContext {
    AttributeInfo Attributes[24];
    uint Swap;
    uint ScreenSpace;
    float2 WindowScale;
    float2 PixelShift;
    float PointSize;
    float4 ClipPlanes[6];
};
inline uint HostWord(uint word, uint swap)
{
    return swap != 0 ? ((word >> 24) | ((word >> 8) & 0xff00) | ((word << 8) & 0xff0000) | (word << 24)) : word;
}
inline uint ReadWord(const device uint* stream, uint at, uint swap) { return HostWord(stream[at >> 2], swap); }
// where x, y, z and w come from: three bits each from bit 10 of the type. 4 is 0 and 5 is 1.
inline float4 ApplyDeclSwizzle(float4 v, uint type)
{
    float4 out;
    for (uint i = 0; i < 4; i++) {
        const uint pick = (type >> (10 + i * 3)) & 7;
        out[i] = pick < 4 ? v[pick] : pick == 5 ? 1.0 : 0.0;
    }
    return out;
}
inline float4 FetchAttribute(uint vertexId, constant VertexContext& context, uint slot, const device uint* stream0, const device uint* stream1, const device uint* stream2, const device uint* stream3)
{
    const AttributeInfo info = context.Attributes[slot];
    if (info.Type == 0)
        return float4(0.0, 0.0, 0.0, 1.0);
    const device uint* s = info.Stream == 0 ? stream0 : info.Stream == 1 ? stream1 : info.Stream == 2 ? stream2 : stream3;
    const uint swap = (context.Swap >> info.Stream) & 1;
    const uint at = vertexId * info.Stride + info.Offset;
    const uint format = info.Type & 0x3f;
    switch (format) {
    case 0x24:
        return float4(as_type<float>(ReadWord(s, at, swap)), 0.0, 0.0, 1.0);
    case 0x25:
        return float4(as_type<float>(ReadWord(s, at, swap)), as_type<float>(ReadWord(s, at + 4, swap)), 0.0, 1.0);
    case 0x39:
        return float4(as_type<float>(ReadWord(s, at, swap)), as_type<float>(ReadWord(s, at + 4, swap)), as_type<float>(ReadWord(s, at + 8, swap)), 1.0);
    case 0x26:
        return float4(as_type<float>(ReadWord(s, at, swap)), as_type<float>(ReadWord(s, at + 4, swap)), as_type<float>(ReadWord(s, at + 8, swap)), as_type<float>(ReadWord(s, at + 12, swap)));
    case 0x06: {
        // channel n is byte n of the word. bit 9 of the type keeps whole numbers, else they scale to 0 to 1.
        const uint w = ReadWord(s, at, swap);
        const float4 raw = float4(float(w & 0xff), float(w >> 8 & 0xff), float(w >> 16 & 0xff), float(w >> 24 & 0xff));
        return ApplyDeclSwizzle((info.Type & 0x200) != 0 ? raw : raw / 255.0, info.Type);
    }
    // pairs of 16 bit values: the first is the high half of a big endian word, the low half of a host one
    case 0x19: {
        const uint w = ReadWord(s, at, swap);
        const uint a = swap != 0 ? w >> 16 : w & 0xffff, b = swap != 0 ? w & 0xffff : w >> 16;
        return float4(float(int(a << 16) >> 16), float(int(b << 16) >> 16), 0.0, 1.0);
    }
    case 0x1a: {
        const uint w0 = ReadWord(s, at, swap);
        const uint w1 = ReadWord(s, at + 4, swap);
        const uint a = swap != 0 ? w0 >> 16 : w0 & 0xffff, b = swap != 0 ? w0 & 0xffff : w0 >> 16;
        const uint c = swap != 0 ? w1 >> 16 : w1 & 0xffff, d = swap != 0 ? w1 & 0xffff : w1 >> 16;
        return float4(float(int(a << 16) >> 16), float(int(b << 16) >> 16), float(int(c << 16) >> 16), float(int(d << 16) >> 16));
    }
    case 0x1f: {
        const uint w = ReadWord(s, at, swap);
        const uint a = swap != 0 ? w >> 16 : w & 0xffff, b = swap != 0 ? w & 0xffff : w >> 16;
        return float4(float(as_type<half>(ushort(a))), float(as_type<half>(ushort(b))), 0.0, 1.0);
    }
    case 0x20: {
        const uint w0 = ReadWord(s, at, swap);
        const uint w1 = ReadWord(s, at + 4, swap);
        const uint a = swap != 0 ? w0 >> 16 : w0 & 0xffff, b = swap != 0 ? w0 & 0xffff : w0 >> 16;
        const uint c = swap != 0 ? w1 >> 16 : w1 & 0xffff, d = swap != 0 ? w1 & 0xffff : w1 >> 16;
        return float4(float(as_type<half>(ushort(a))), float(as_type<half>(ushort(b))), float(as_type<half>(ushort(c))), float(as_type<half>(ushort(d))));
    }
    default:
        return float4(0.0, 0.0, 0.0, 1.0);
    }
}
)";

const char* const CommonPrelude = R"(#include <metal_stdlib>
using namespace metal;
#define FLT_BIG 3.402823466e+38
inline float RecipClamp(float a) { float r = 1.0 / a; return clamp(r, -FLT_BIG, FLT_BIG); }
inline float RecipFlush(float a) { return a == 0.0 ? 0.0 : 1.0 / a; }
inline float MulPrev2(float a, float b, float ps) { return (ps == -FLT_BIG || !isfinite(ps) || !isfinite(b) || b <= 0.0) ? -FLT_BIG : a * ps; }
inline float LogClamp(float a) { float r = log2(a); return isinf(r) ? -FLT_BIG : r; }
// xenos multiplies give 0 when either side is 0, whatever the other (0 * inf and 0 * nan included)
inline float4 Mul0(float4 a, float4 b) { return select(a * b, float4(0.0), a == 0.0 || b == 0.0); }
inline float Mul0(float a, float b) { return (a == 0.0 || b == 0.0) ? 0.0 : a * b; }
inline float Dot0(float4 a, float4 b) { float4 m = Mul0(a, b); return (m.x + m.y) + (m.z + m.w); }
// a 1d fetch; a 1d texture wider than metal allows is kept as rows, read at the nearest flattened texel
inline float4 Fetch1D(texture2d<float> t, sampler s, float u)
{
    uint w = t.get_width(), h = t.get_height();
    if (h <= 1)
        return t.sample(s, float2(u, 0.5));
    uint n = w * h;
    uint i = uint(clamp(u, 0.0, 1.0) * float(n));
    i = min(i, n - 1);
    return t.read(uint2(i % w, i / w));
}
// a memory export: eA.y holds 2^23 + the element index, eA.w 2^23 + the element count, eA.z the format word
inline void MemExportWrite(device uchar* buffer, float4 address, float4 data)
{
    const uint index = as_type<uint>(address.y) & 0x7fffff;
    const uint count = as_type<uint>(address.w) & 0x7fffff;
    const uint format = as_type<uint>(address.z) >> 8 & 0x3f;
    if (index >= count)
        return;
    if (format == 2)
        buffer[index] = uchar(clamp(data.x, 0.0, 255.0));
}
// development aid: a float4 per element (EDAY_EXPORT_FLOAT)
inline void MemExportWriteF(device uchar* buffer, float4 address, float4 data)
{
    const uint index = as_type<uint>(address.y) & 0x7fffff;
    const uint count = as_type<uint>(address.w) & 0x7fffff;
    if (index < count)
        reinterpret_cast<device float4*>(buffer)[index] = data;
}
)";

// the temporaries a shader declares: only as many as it names, unless it indexes them relatively (all 64 then)
void ShrinkRegisters(std::string* source)
{
    const std::string declaration = "    float4 r[64];\n    for (int i = 0; i < 64; i++) r[i] = float4(0.0);\n";
    const size_t at = source->find(declaration);
    if (at == std::string::npos || source->find("r[(") != std::string::npos)
        return;
    int highest = -1;
    for (size_t i = source->find("r["); i != std::string::npos; i = source->find("r[", i + 2)) {
        if (i > 0 && (std::isalnum(static_cast<unsigned char>((*source)[i - 1])) || (*source)[i - 1] == '_'))
            continue;
        if (i == at + 11)
            continue;
        const int index = std::atoi(source->c_str() + i + 2);
        highest = index > highest ? index : highest;
    }
    const int count = highest + 1 > 0 ? highest + 1 : 1;
    source->replace(at, declaration.size(), "    float4 r[" + std::to_string(count) + "];\n    for (int i = 0; i < " + std::to_string(count) + "; i++) r[i] = float4(0.0);\n");
    // the vertex exports the same way (they are only ever named)
    const std::string exportsDeclaration = "    float4 exports[32];\n    for (int i = 0; i < 32; i++) exports[i] = float4(0.0);\n";
    const size_t exportsAt = source->find(exportsDeclaration);
    if (exportsAt == std::string::npos)
        return;
    int highestExport = -1;
    for (size_t i = source->find("exports[", exportsAt + exportsDeclaration.size()); i != std::string::npos; i = source->find("exports[", i + 8))
        highestExport = std::max(highestExport, std::atoi(source->c_str() + i + 8));
    const int exportCount = highestExport + 1 > 0 ? highestExport + 1 : 1;
    source->replace(exportsAt, exportsDeclaration.size(), "    float4 exports[" + std::to_string(exportCount) + "];\n    for (int i = 0; i < " +
                    std::to_string(exportCount) + "; i++) exports[i] = float4(0.0);\n");
}

std::string FloatLiteral(float value)
{
    uint32_t bits;
    std::memcpy(&bits, &value, 4);
    char text[48];
    std::snprintf(text, sizeof(text), "as_type<float>(0x%08xu)", bits);
    return text;
}

class Translator {
public:
    explicit Translator(const ParsedShader& shader) : S(shader) {}

    MslResult Run()
    {
        MslResult result;
        Scan();
        Writer out;
        out.Text += CommonPrelude;
        if (!S.Pixel)
            out.Text += VertexPrelude;
        out.Line("struct Interpolated {");
        if (!S.Pixel) {
            out.Line("    float4 Position [[position, invariant]];");
            out.Line("    float PointSize [[point_size]];");
            out.Text += ClipOutputMsl;
        }
        for (uint32_t i = 0; i < SemanticSlots; i++) {
            if (S.Pixel && !PixelInputs[i])
                continue;
            out.Line("    float4 V%u [[user(s%u)]];", i, i);
        }
        out.Line("};");
        if (S.Pixel) {
            out.Line("struct PixelOut {");
            for (uint32_t i = 0; i < 4; i++)
                if (ColorOutputs >> i & 1)
                    out.Line("    float4 C%u [[color(%u)]];", i, i);
            if (WritesDepth)
                out.Line("    float Depth [[depth(any)]];");
            out.Line("};");
            out.Line("struct PixelContext { uint AlphaTest; uint AlphaFunc; float AlphaRef; float4 ColorScale; float4 ColorMin; float4 ColorMax; };");
        }
        EmitMain(out);
        result.Source = out.Text;
        ShrinkRegisters(&result.Source);
        result.TextureMask = Textures;
        return result;
    }

private:
    // the exec clauses, each with its fetch and alu slots
    struct Cf {
        uint32_t Opcode;
        uint32_t W0, W1;
    };

    void ReadCf(uint32_t index, uint32_t* w0, uint32_t* w1) const
    {
        const uint32_t triple = index / 2 * 3;
        const uint32_t a = triple < S.Code.size() ? S.Code[triple] : 0;
        const uint32_t b = triple + 1 < S.Code.size() ? S.Code[triple + 1] : 0;
        const uint32_t c = triple + 2 < S.Code.size() ? S.Code[triple + 2] : 0;
        if (index & 1) {
            *w0 = b >> 16 | c << 16;
            *w1 = c >> 16;
        } else {
            *w0 = a;
            *w1 = b & 0xffff;
        }
    }

    // walks everything once to learn the textures, inputs and outputs
    void Scan()
    {
        for (const ShaderSemantic& semantic : S.Semantics)
            if (S.Pixel)
                PixelInputs[SemanticSlot(semantic.Usage, semantic.UsageIndex)] = true;
        uint32_t index = 0;
        for (;; index++) {
            uint32_t w0, w1;
            ReadCf(index, &w0, &w1);
            const uint32_t op = w1 >> 12;
            Clauses.push_back({op, w0, w1});
            if (op == 1 || op == 2 || (op >= 3 && op <= 6) || op == 13 || op == 14) {
                const uint32_t address = w0 & 0xfff, count = w0 >> 12 & 7, sequence = w0 >> 16 & 0xfff;
                for (uint32_t i = 0; i < count; i++) {
                    const uint32_t slot = (address + i) * 3;
                    if (slot + 2 >= S.Code.size())
                        continue;
                    if (sequence >> (i * 2) & 1) {
                        const uint32_t f0 = S.Code[slot];
                        if ((f0 & 0x1f) != 0) {
                            const uint32_t bit = 1u << (f0 >> 20 & 0x1f), dimension = S.Code[slot + 2] >> 14 & 3;
                            Textures |= bit;
                            (dimension == 3 ? CubeTextures : dimension == 2 ? VolumeTextures : FlatTextures) |= bit;
                        }
                    } else {
                        const uint32_t a0 = S.Code[slot];
                        if (a0 & 0x8000) {
                            const uint32_t dest = a0 & 0x3f;
                            if (S.Pixel) {
                                if (dest < 4)
                                    ColorOutputs |= 1u << dest;
                                if (dest == 61)
                                    WritesDepth = true;
                            }
                        }
                    }
                }
            }
            if (op == 7 || op == 8 || op == 9 || op == 10 || op == 11)
                HasFlow = true;
            if (op == 2 || op == 4 || op == 6 || op == 14)
                HasEnd = true;
            // a clause table ends where the first instruction starts
            const uint32_t firstSlot = FirstInstructionSlot();
            if ((index + 1) / 2 >= firstSlot && (index + 1) % 2 == 0)
                break;
            if ((index + 1) / 2 * 3 >= S.Code.size())
                break;
        }
    }

    uint32_t FirstInstructionSlot() const
    {
        uint32_t first = 0xffffffff;
        for (const Cf& cf : Clauses) {
            if (cf.Opcode == 1 || cf.Opcode == 2 || (cf.Opcode >= 3 && cf.Opcode <= 6) || cf.Opcode == 13 || cf.Opcode == 14) {
                const uint32_t address = cf.W0 & 0xfff;
                if ((cf.W0 >> 12 & 7) && address < first)
                    first = address;
            }
        }
        return first == 0xffffffff ? 0x7fffffff : first;
    }

    std::string TempName(uint32_t index, bool relative) const
    {
        char text[32];
        if (relative)
            std::snprintf(text, sizeof(text), "r[(aL + %u) & 63]", index);
        else
            std::snprintf(text, sizeof(text), "r[%u]", index);
        return text;
    }

    // one source of an alu instruction, as a float4 expression before its swizzle
    std::string SourceRegister(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t which, bool constant = false) const
    {
        const uint32_t reg = which == 1 ? a2 >> 16 & 0xff : which == 2 ? a2 >> 8 & 0xff : a2 & 0xff;
        const bool temp = !constant && (a2 >> (which == 1 ? 31 : which == 2 ? 30 : 29) & 1);
        const bool negate = a1 >> (which == 1 ? 26 : which == 2 ? 25 : 24) & 1;
        std::string text;
        bool absolute;
        if (temp) {
            text = TempName(reg & 0x3f, reg & 0x40);
            absolute = reg & 0x80;
        } else {
            uint32_t slot = 0;
            if (which == 2)
                slot = (a2 >> 31 & 1) ? 0 : 1;
            else if (which == 3)
                slot = ((a2 >> 31 & 1) && (a2 >> 30 & 1)) ? 0 : 1;
            const bool relative = a1 >> (slot == 0 ? 31 : 30) & 1;
            const bool useAddress = a1 >> 29 & 1;
            char buffer[48];
            const LiteralRange* literal = S.Literals.empty() ? nullptr : &S.Literals[0];
            if (!relative && literal && reg >= literal->Start && (reg - literal->Start) * 4 < literal->Values.size())
                std::snprintf(buffer, sizeof(buffer), "literals[%u]", reg - literal->Start);
            else if (relative && useAddress)
                std::snprintf(buffer, sizeof(buffer), "c[(a0 + %u) & 255]", reg);
            else if (relative)
                std::snprintf(buffer, sizeof(buffer), "c[(aL + %u) & 255]", reg);
            else
                std::snprintf(buffer, sizeof(buffer), "c[%u]", reg);
            text = buffer;
            absolute = a0 >> 7 & 1;
        }
        if (absolute)
            text = "abs(" + text + ")";
        if (negate)
            text = "(-" + text + ")";
        return text;
    }

    static char Component(uint32_t c)
    {
        return "xyzw"[c & 3];
    }

    std::string VectorSource(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t which) const
    {
        const uint32_t swizzle = which == 1 ? a1 >> 16 & 0xff : which == 2 ? a1 >> 8 & 0xff : a1 & 0xff;
        std::string text = SourceRegister(a0, a1, a2, which) + ".";
        for (uint32_t i = 0; i < 4; i++)
            text += Component((swizzle >> (i * 2)) + i);
        return text;
    }

    // scalar sources: a is the w slot's component and b the x slot's, of src3
    std::string ScalarSource(uint32_t a0, uint32_t a1, uint32_t a2, bool second, bool constant = false) const
    {
        const uint32_t swizzle = a1 & 0xff;
        const uint32_t component = second ? swizzle & 3 : ((swizzle >> 6) + 3) & 3;
        return SourceRegister(a0, a1, a2, 3, constant) + "." + Component(component);
    }

    std::string VectorOp(uint32_t op, uint32_t a0, uint32_t a1, uint32_t a2, Writer& out)
    {
        const std::string x = VectorSource(a0, a1, a2, 1);
        const std::string y = VectorSource(a0, a1, a2, 2);
        const std::string z = VectorSource(a0, a1, a2, 3);
        switch (op) {
        case 0: return x + " + " + y;
        case 1: return "Mul0(" + x + ", " + y + ")";
        case 2: return "max(" + x + ", " + y + ")";
        case 3: return "min(" + x + ", " + y + ")";
        case 4: return "float4(" + x + " == " + y + ")";
        case 5: return "float4(" + x + " > " + y + ")";
        case 6: return "float4(" + x + " >= " + y + ")";
        case 7: return "float4(" + x + " != " + y + ")";
        case 8: return "fract(" + x + ")";
        case 9: return "trunc(" + x + ")";
        case 10: return "floor(" + x + ")";
        case 11: return "Mul0(" + x + ", " + y + ") + " + z;
        case 12: return "select(" + z + ", " + y + ", " + x + " == 0.0)";
        case 13: return "select(" + z + ", " + y + ", " + x + " >= 0.0)";
        case 14: return "select(" + z + ", " + y + ", " + x + " > 0.0)";
        case 15: return "float4(Dot0(" + x + ", " + y + "))";
        case 16: return "float4(Dot0(float4((" + x + ").xyz, 0.0), float4((" + y + ").xyz, 0.0)))";
        case 17: return "float4(Dot0(float4((" + x + ").xy, 0.0, 0.0), float4((" + y + ").xy, 0.0, 0.0)) + (" + z + ").x)";
        case 18:
            // the fetch that follows samples by direction: src1 is d.zzxy, src2 d.yxzz
            out.Line("        cubeDirection = float3((%s).z, (%s).w, (%s).x);", x.c_str(), x.c_str(), x.c_str());
            return "float4(0.0, 0.0, 2.0 * max3(abs(cubeDirection.x), abs(cubeDirection.y), abs(cubeDirection.z)), 0.0)";
        case 19: {
            const std::string t = "(" + x + ")";
            return "float4(max(max(" + t + ".x, " + t + ".y), max(" + t + ".z, " + t + ".w)))";
        }
        case 20: case 21: case 22: case 23: {
            const char* cmp = op == 20 ? "==" : op == 21 ? "!=" : op == 22 ? ">" : ">=";
            // the first operand counts the branches that are off around this one, so only 0 goes on to compare the second
            out.Line("        p0 = (%s).w == 0.0 && (%s).w %s 0.0;", x.c_str(), y.c_str(), cmp);
            return "((" + x + ").x == 0.0 && (" + y + ").x " + cmp + " 0.0) ? float4(0.0) : float4((" + x + ").x + 1.0)";
        }
        case 24: case 25: case 26: case 27: {
            const char* cmp = op == 24 ? "==" : op == 25 ? ">" : op == 26 ? ">=" : "!=";
            out.Line("        if (any(%s %s %s)) discard_fragment();", x.c_str(), cmp, y.c_str());
            return "float4(any(" + x + " " + cmp + " " + y + "))";
        }
        case 28:
            return "float4(1.0, (" + x + ").y * (" + y + ").y, (" + x + ").z, (" + y + ").w)";
        case 29:
            out.Line("        a0 = int(clamp(floor((%s).w + 0.5), -256.0, 255.0));", x.c_str());
            return "max(" + x + ", " + y + ")";
        }
        return "float4(0.0)";
    }

    std::string ScalarOp(uint32_t op, uint32_t a0, uint32_t a1, uint32_t a2, Writer& out)
    {
        const std::string a = ScalarSource(a0, a1, a2, false);
        const std::string b = ScalarSource(a0, a1, a2, true);
        // these take a constant and a register named by bits of the opcode; src3's temp bit is part of that register
        std::string constant, temp;
        if (op >= 42 && op <= 47) {
            constant = ScalarSource(a0, a1, a2, false, true);
            const uint32_t swizzle = a1 & 0xff;
            const uint32_t reg = (op & 1) | (a2 >> 29 & 1) << 1 | (swizzle & 0x3c);
            std::string text = "r[" + std::to_string(reg) + "]." + Component(swizzle & 3);
            if (a1 >> 24 & 1)
                text = "(-" + text + ")";
            temp = text;
        }
        switch (op) {
        case 0: return a + " + " + b;
        case 1: return a + " + ps";
        case 2: return "Mul0(" + a + ", " + b + ")";
        case 3: return "Mul0(" + a + ", ps)";
        case 4: return "MulPrev2(" + a + ", " + b + ", ps)";
        case 5: return "max(" + a + ", " + b + ")";
        case 6: return "min(" + a + ", " + b + ")";
        case 7: return "float(" + a + " == 0.0)";
        case 8: return "float(" + a + " > 0.0)";
        case 9: return "float(" + a + " >= 0.0)";
        case 10: return "float(" + a + " != 0.0)";
        case 11: return "fract(" + a + ")";
        case 12: return "trunc(" + a + ")";
        case 13: return "floor(" + a + ")";
        case 14: return "pow(2.0, " + a + ")";
        case 15: return "LogClamp(" + a + ")";
        case 16: return "log2(" + a + ")";
        case 17: return "RecipClamp(" + a + ")";
        case 18: return "RecipFlush(" + a + ")";
        case 19: return "1.0 / " + a;
        case 20: return "RecipClamp(sqrt(" + a + "))";
        case 21: return "RecipFlush(sqrt(" + a + "))";
        case 22: return "1.0 / sqrt(" + a + ")";
        case 23:
            out.Line("        a0 = int(clamp(floor(%s + 0.5), -256.0, 255.0));", a.c_str());
            return "max(" + a + ", " + b + ")";
        case 24:
            out.Line("        a0 = int(clamp(floor(%s), -256.0, 255.0));", a.c_str());
            return "max(" + a + ", " + b + ")";
        case 25: return a + " - " + b;
        case 26: return a + " - ps";
        case 27: case 28: case 29: case 30: {
            const char* cmp = op == 27 ? "==" : op == 28 ? "!=" : op == 29 ? ">" : ">=";
            out.Line("        p0 = %s %s 0.0;", a.c_str(), cmp);
            return "p0 ? 0.0 : 1.0";
        }
        case 31:
            out.Line("        p0 = %s == 1.0;", a.c_str());
            return "p0 ? 0.0 : (" + a + " == 0.0 ? 1.0 : " + a + ")";
        case 32:
            out.Line("        p0 = %s - 1.0 <= 0.0;", a.c_str());
            return "p0 ? 0.0 : " + a + " - 1.0";
        case 33:
            out.Line("        p0 = false;");
            return "FLT_BIG";
        case 34:
            out.Line("        p0 = %s == 0.0;", a.c_str());
            return a;
        case 35: case 36: case 37: case 38: case 39: {
            const char* cmp = op == 35 ? "== 0.0" : op == 36 ? "> 0.0" : op == 37 ? ">= 0.0" : op == 38 ? "!= 0.0" : "== 1.0";
            out.Line("        if (%s %s) discard_fragment();", a.c_str(), cmp);
            return std::string("float(") + a + " " + cmp + ")";
        }
        case 40: return "sqrt(" + a + ")";
        case 42: case 43: return "Mul0(" + constant + ", " + temp + ")";
        case 44: case 45: return constant + " + " + temp;
        case 46: case 47: return constant + " - " + temp;
        case 48: return "sin(" + a + ")";
        case 49: return "cos(" + a + ")";
        case 50: return "ps";
        }
        return "0.0";
    }

    static std::string MaskName(uint32_t mask)
    {
        std::string text;
        for (uint32_t i = 0; i < 4; i++)
            if (mask >> i & 1)
                text += Component(i);
        return text;
    }

    std::string ExportTarget(uint32_t dest) const
    {
        if (S.Pixel) {
            if (dest < 4)
                return "o.C" + std::to_string(dest);
            if (S.MemExport && dest == 32)
                return "exportAddress";
            if (S.MemExport && dest >= 33 && dest <= 37)
                return "exportData[" + std::to_string(dest - 33) + "]";
            return "pixelDepth";
        }
        if (dest == 62)
            return "position";
        if (dest == 63 || dest >= 32)
            return "unusedExport";
        return "exports[" + std::to_string(dest) + "]";
    }

    void EmitAlu(uint32_t a0, uint32_t a1, uint32_t a2, Writer& out)
    {
        const uint32_t vectorDest = a0 & 0x3f;
        const bool vectorRel = a0 >> 6 & 1;
        const uint32_t scalarDest = a0 >> 8 & 0x3f;
        const bool scalarRel = a0 >> 14 & 1;
        const bool isExport = a0 >> 15 & 1;
        const uint32_t vectorMaskRaw = a0 >> 16 & 0xf;
        const uint32_t scalarMaskRaw = a0 >> 20 & 0xf;
        const bool vectorClamp = a0 >> 24 & 1;
        const bool scalarClamp = a0 >> 25 & 1;
        const uint32_t scalarOp = a0 >> 26 & 0x3f;
        const uint32_t vectorOp = a2 >> 24 & 0x1f;
        const bool predicated = a1 >> 28 & 1;
        const bool predicateCondition = a1 >> 27 & 1;

        uint32_t vectorMask = vectorMaskRaw;
        uint32_t scalarMask = scalarMaskRaw;
        uint32_t oneMask = 0, zeroMask = 0;
        if (isExport) {
            vectorMask = vectorMaskRaw & ~scalarMaskRaw;
            scalarMask = scalarMaskRaw & ~vectorMaskRaw;
            oneMask = vectorMaskRaw & scalarMaskRaw;
            zeroMask = scalarRel ? 0xf & ~(vectorMaskRaw | scalarMaskRaw) : 0;
        }

        if (predicated)
            out.Line("    if (p0 == %s) {", predicateCondition ? "true" : "false");
        else
            out.Line("    {");
        const bool vectorKill = vectorOp >= 24 && vectorOp <= 27;
        const bool vectorSideEffect = vectorKill || (vectorOp >= 20 && vectorOp <= 23) || vectorOp == 29 || vectorOp == 18;
        const bool runVector = vectorMask != 0 || vectorSideEffect;
        if (runVector) {
            const std::string text = VectorOp(vectorOp, a0, a1, a2, out);
            out.Line("        float4 v = %s;", text.c_str());
            if (vectorClamp)
                out.Line("        v = saturate(v);");
        }
        const bool keepsScalar = scalarOp == 50;
        if (!keepsScalar) {
            const std::string text = ScalarOp(scalarOp, a0, a1, a2, out);
            out.Line("        float s = %s;", text.c_str());
            if (scalarClamp)
                out.Line("        s = saturate(s);");
            out.Line("        ps = s;");
        } else {
            out.Line("        float s = ps;");
            if (scalarClamp)
                out.Line("        s = saturate(s);");
        }
        if (vectorMask) {
            const std::string name = MaskName(vectorMask);
            const std::string target = isExport ? ExportTarget(vectorDest) : TempName(vectorDest, vectorRel);
            out.Line("        %s.%s = v.%s;", target.c_str(), name.c_str(), name.c_str());
        }
        if (scalarMask) {
            const std::string name = MaskName(scalarMask);
            const std::string target = isExport ? ExportTarget(vectorDest) : TempName(scalarDest, scalarRel);
            out.Line("        %s.%s = float%s(s);", target.c_str(), name.c_str(), name.size() > 1 ? std::to_string(name.size()).c_str() : "");
        }
        if (oneMask || zeroMask) {
            const std::string target = ExportTarget(vectorDest);
            if (oneMask)
                out.Line("        %s.%s = float%s(1.0);", target.c_str(), MaskName(oneMask).c_str(), MaskName(oneMask).size() > 1 ? std::to_string(MaskName(oneMask).size()).c_str() : "");
            if (zeroMask)
                out.Line("        %s.%s = float%s(0.0);", target.c_str(), MaskName(zeroMask).c_str(), MaskName(zeroMask).size() > 1 ? std::to_string(MaskName(zeroMask).size()).c_str() : "");
        }
        if (isExport && S.Pixel && S.MemExport && vectorDest == 33)
            out.Line("        MemExportWrite(exportBuffer, exportAddress, exportData[0]);");
        out.Line("    }");
    }

    void EmitFetch(uint32_t slot, uint32_t f0, uint32_t f1, uint32_t f2, Writer& out)
    {
        const uint32_t opcode = f0 & 0x1f;
        const uint32_t dest = f0 >> 12 & 0x3f;
        const uint32_t destSwizzle = f1 & 0xfff;
        bool predicated, condition;
        std::string value;
        if (opcode == 0) {
            predicated = f1 >> 31 & 1;
            condition = f2 >> 31 & 1;
            uint32_t attribute = SemanticSlots;
            for (const VertexFetchBinding& binding : S.Fetches)
                if (binding.Slot == slot)
                    attribute = SemanticSlot(binding.Usage, binding.UsageIndex);
            // the vertex number is the one component of a register (r0.x starts as the index); word 1 bit 15 rounds it
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            const std::string index = "r[" + std::to_string(srcReg) + "]." + Component(f0 >> 30 & 3);
            const std::string vertex = (f1 >> 15 & 1) ? "uint(rint(" + index + "))" : "uint(floor(" + index + "))";
            if (attribute == SemanticSlots)
                value = "float4(0.0, 0.0, 0.0, 1.0)";
            else
                value = "FetchAttribute(" + vertex + ", context, " + std::to_string(attribute) + ", stream0, stream1, stream2, stream3)";
        } else if (opcode == 1) {
            predicated = f1 >> 31 & 1;
            condition = f2 >> 31 & 1;
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            const uint32_t srcSwizzle = f0 >> 26 & 0x3f;
            const uint32_t sampler = f0 >> 20 & 0x1f;
            const uint32_t dimension = f2 >> 14 & 3;
            std::string coordinate = "r[" + std::to_string(srcReg) + "].";
            const bool lodFromRegister = f1 >> 29 & 1;
            for (uint32_t i = 0; i < 3; i++)
                coordinate += Component((srcSwizzle >> (i * 2)) & 3);
            const std::string t = "t" + std::to_string(sampler);
            const std::string s = "s" + std::to_string(sampler);
            std::string lod = lodFromRegister ? ", level(lod)" : S.Pixel ? "" : ", level(0.0)";
            // word 2 bit 0: the gradients come from what setGradientH and setGradientV kept
            if ((f2 & 1) != 0)
                lod = dimension == 3 ? ", gradientcube(gradientH, gradientV)" : dimension == 2 ? ", gradient3d(gradientH, gradientV)"
                                                                                              : ", gradient2d(gradientH.xy, gradientV.xy)";
            // word 0 bit 25: coordinates in texels; word 2 bits 16..30: signed offsets in half texels
            const bool denorm = f0 >> 25 & 1;
            const auto offset = [&](uint32_t shift) { return float(int32_t(f2 >> shift << 27) >> 27) * 0.5f; };
            const float ox = offset(16), oy = offset(21), oz = offset(26);
            const auto place = [&](const std::string& c, const std::string& size, const std::string& off, bool any) {
                if (denorm)
                    return "((" + c + " + " + off + ") / " + size + ")";
                return any ? "(" + c + " + " + off + " / " + size + ")" : c;
            };
            char buffer[160];
            if (dimension == 3) {
                value = "cubeT" + std::to_string(sampler) + ".sample(" + s + ", cubeDirection" + lod + ")";
            } else if (dimension == 2) {
                const std::string t3 = "t3" + std::to_string(sampler);
                std::snprintf(buffer, sizeof buffer, "float3(%.1f, %.1f, %.1f)", ox, oy, oz);
                const std::string size = "float3(" + t3 + ".get_width(), " + t3 + ".get_height(), " + t3 + ".get_depth())";
                value = t3 + ".sample(" + s + ", " + place("(" + coordinate + ").xyz", size, buffer, ox != 0 || oy != 0 || oz != 0) + lod + ")";
            } else if (dimension == 0) {
                std::snprintf(buffer, sizeof buffer, "%.1f", ox);
                const std::string size = "float(" + t + ".get_width() * " + t + ".get_height())";
                value = "Fetch1D(" + t + ", " + s + ", " + place("(" + coordinate + ").x", size, buffer, ox != 0) + ")";
            } else {
                std::snprintf(buffer, sizeof buffer, "float2(%.1f, %.1f)", ox, oy);
                const std::string size = "float2(" + t + ".get_width(), " + t + ".get_height())";
                value = t + ".sample(" + s + ", " + place("(" + coordinate + ").xy", size, buffer, ox != 0 || oy != 0) + lod + ")";
            }
        } else if (opcode == 17 || opcode == 18) {
            // getCompTexLOD: the level the fetch would pick, in x (vertex shaders pick none); getGradients: the
            // coordinate's screen derivatives, horizontal in x and y, vertical in z and w
            predicated = f1 >> 31 & 1;
            condition = f2 >> 31 & 1;
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            const uint32_t srcSwizzle = f0 >> 26 & 0x3f;
            const uint32_t sampler = f0 >> 20 & 0x1f;
            const uint32_t dimension = f2 >> 14 & 3;
            std::string coordinate = "r[" + std::to_string(srcReg) + "].";
            for (uint32_t i = 0; i < 3; i++)
                coordinate += Component((srcSwizzle >> (i * 2)) & 3);
            const std::string s = "s" + std::to_string(sampler);
            if (opcode == 18) {
                value = S.Pixel ? "float4(dfdx((" + coordinate + ").xy), dfdy((" + coordinate + ").xy))" : "float4(0.0)";
            } else if (!S.Pixel) {
                value = "float4(0.0)";
            } else if (dimension == 3) {
                value = "float4(cubeT" + std::to_string(sampler) + ".calculate_unclamped_lod(" + s + ", cubeDirection), 0.0, 0.0, 0.0)";
            } else if (dimension == 2) {
                value = "float4(t3" + std::to_string(sampler) + ".calculate_unclamped_lod(" + s + ", (" + coordinate + ").xyz), 0.0, 0.0, 0.0)";
            } else {
                value = "float4(t" + std::to_string(sampler) + ".calculate_unclamped_lod(" + s + ", (" + coordinate + ").xy), 0.0, 0.0, 0.0)";
            }
        } else if (opcode == 24) {
            // setTexLOD
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            out.Line("    lod = r[%u].x;", srcReg);
            return;
        } else if (opcode == 25 || opcode == 26) {
            // setGradientH, setGradientV
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            const uint32_t srcSwizzle = f0 >> 26 & 0x3f;
            out.Line("    %s = r[%u].%c%c%c;", opcode == 25 ? "gradientH" : "gradientV", srcReg, Component(srcSwizzle & 3),
                     Component(srcSwizzle >> 2 & 3), Component(srcSwizzle >> 4 & 3));
            return;
        } else {
            std::fprintf(stderr, "xenos shader: fetch opcode %u is not translated\n", opcode);
            return;
        }
        if (predicated)
            out.Line("    if (p0 == %s) {", condition ? "true" : "false");
        else
            out.Line("    {");
        out.Line("        float4 f = %s;", value.c_str());
        for (uint32_t i = 0; i < 4; i++) {
            const uint32_t pick = destSwizzle >> (i * 3) & 7;
            if (pick == 7 || pick == 6)
                continue;
            if (pick == 4)
                out.Line("        r[%u].%c = 0.0;", dest, Component(i));
            else if (pick == 5)
                out.Line("        r[%u].%c = 1.0;", dest, Component(i));
            else
                out.Line("        r[%u].%c = f.%c;", dest, Component(i), Component(pick));
        }
        out.Line("    }");
    }

    void EmitClause(const Cf& cf, Writer& out)
    {
        const uint32_t address = cf.W0 & 0xfff, count = cf.W0 >> 12 & 7, sequence = cf.W0 >> 16 & 0xfff;
        for (uint32_t i = 0; i < count; i++) {
            const uint32_t slot = address + i;
            if (slot * 3 + 2 >= S.Code.size())
                continue;
            const uint32_t w0 = S.Code[slot * 3], w1 = S.Code[slot * 3 + 1], w2 = S.Code[slot * 3 + 2];
            if (sequence >> (i * 2) & 1)
                EmitFetch(slot, w0, w1, w2, out);
            else
                EmitAlu(w0, w1, w2, out);
        }
    }

    // the loop constant a loop runs with: the shader's first integer literal, else one pass from 0
    uint32_t LoopConstant() const { return S.IntLiterals.empty() ? 1u : S.IntLiterals[0]; }

    bool IsForwardOnly() const
    {
        for (uint32_t i = 0; i < Clauses.size(); i++) {
            const uint32_t op = Clauses[i].Opcode;
            if (op == 7 || op == 8 || op == 9 || op == 10)
                return false;
            if (op == 11 && (Clauses[i].W0 & 0x1fff) <= i)
                return false;
        }
        return true;
    }

    // one clause of a forward only shader: a jump sets the counter, an end stops it
    void EmitClauseFlow(const Cf& cf, uint32_t i, Writer& out)
    {
        switch (cf.Opcode) {
        case 1:
        case 2:
            EmitClause(cf, out);
            break;
        case 3:
        case 4: {
            const uint32_t bit = cf.W1 >> 2 & 0xff;
            out.Line("    if (((b[%u] >> %u) & 1) == %u) {", bit >> 5, bit & 31, cf.W1 >> 10 & 1);
            EmitClause(cf, out);
            out.Line("    }");
            break;
        }
        case 5:
        case 6:
            out.Line("    if (p0 == %s) {", (cf.W1 >> 10 & 1) ? "true" : "false");
            EmitClause(cf, out);
            out.Line("    }");
            break;
        case 13:
        case 14: {
            const uint32_t bit = cf.W1 >> 2 & 0xff;
            out.Line("    p0 = ((b[%u] >> %u) & 1) == %u;", bit >> 5, bit & 31, cf.W1 >> 10 & 1);
            out.Line("    if (p0) {");
            EmitClause(cf, out);
            out.Line("    }");
            break;
        }
        case 11: {
            const uint32_t target = cf.W0 & 0x1fff;
            const bool always = cf.W0 >> 13 & 1;
            const bool predicate = cf.W0 >> 14 & 1;
            const uint32_t condition = cf.W1 >> 10 & 1;
            std::string test = always ? "true" : predicate ? (condition ? "p0" : "!p0") : "((b[" + std::to_string((cf.W1 >> 2 & 0xff) >> 5) + "] >> " + std::to_string((cf.W1 >> 2 & 0xff) & 31) + ") & 1) == " + std::to_string(condition);
            out.Line("    if (%s) pc = %u;", test.c_str(), target);
            break;
        }
        default:
            break;
        }
        (void)i;
        if (cf.Opcode == 2 || cf.Opcode == 4 || cf.Opcode == 6 || cf.Opcode == 14)
            out.Line("    pc = -1;");
    }

    void EmitBody(Writer& out)
    {
        for (uint32_t i = 0; i < Clauses.size(); i++) {
            const Cf& cf = Clauses[i];
            if (ForwardOnly) {
                out.Line("    if (pc == %u) {", i);
                EmitClauseFlow(cf, i, out);
                out.Line("    if (pc == %u) pc = %u; }", i, i + 1);
                if (cf.Opcode == 2)
                    return;
                continue;
            }
            if (HasFlow)
                out.Line("    case %u:", i);
            switch (cf.Opcode) {
            case 1:
            case 2:
                EmitClause(cf, out);
                break;
            case 3:
            case 4: {
                const uint32_t bit = cf.W1 >> 2 & 0xff;
                const uint32_t condition = cf.W1 >> 10 & 1;
                out.Line("    if (((b[%u] >> %u) & 1) == %u) {", bit >> 5, bit & 31, condition);
                EmitClause(cf, out);
                out.Line("    }");
                break;
            }
            case 5:
            case 6:
                out.Line("    if (p0 == %s) {", (cf.W1 >> 10 & 1) ? "true" : "false");
                EmitClause(cf, out);
                out.Line("    }");
                break;
            case 13:
            case 14: {
                // cond_exec_pred_clean: a bool constant's test, which also becomes the predicate the clause's
                // predicated instructions read (how an if on a bool constant compiles)
                const uint32_t bit = cf.W1 >> 2 & 0xff;
                const uint32_t condition = cf.W1 >> 10 & 1;
                out.Line("    p0 = ((b[%u] >> %u) & 1) == %u;", bit >> 5, bit & 31, condition);
                out.Line("    if (p0) {");
                EmitClause(cf, out);
                out.Line("    }");
                break;
            }
            case 7: {
                // loop start: count, start and step from the shader's integer literal (the game sets no integer
                // constants); without one, a single pass. a count of 0 jumps past the loop
                const uint32_t target = cf.W0 & 0x1fff;
                const uint32_t loop = LoopConstant();
                out.Line("    aLoop[++loopDepth] = 0; aL = %u; if (%u == 0) { loopDepth--; pc = %u; continue; }", loop >> 8 & 0xff, loop & 0xff, target);
                break;
            }
            case 8: {
                const uint32_t target = cf.W0 & 0x1fff;
                const uint32_t loop = LoopConstant();
                // (bit 21: the loop is left early when the predicate has the condition's value)
                if (cf.W0 >> 21 & 1)
                    out.Line("    if (p0 == %s) aLoop[loopDepth] = %u;", cf.W1 >> 10 & 1 ? "true" : "false", loop & 0xff);
                out.Line("    if (++aLoop[loopDepth] < %u) { aL = %u + aLoop[loopDepth] * %u; pc = %u; continue; }", loop & 0xff, loop >> 8 & 0xff,
                         loop >> 16 & 0xff, target);
                out.Line("    loopDepth--;");
                break;
            }
            case 9: {
                const uint32_t target = cf.W0 & 0x1fff;
                const bool always = cf.W0 >> 13 & 1;
                const bool predicate = cf.W0 >> 14 & 1;
                const uint32_t condition = cf.W1 >> 10 & 1;
                std::string test = always ? "true" : predicate ? (condition ? "p0" : "!p0") : "((b[" + std::to_string((cf.W1 >> 2 & 0xff) >> 5) + "] >> " + std::to_string((cf.W1 >> 2 & 0xff) & 31) + ") & 1) == " + std::to_string(condition);
                out.Line("    if (%s) { returnStack[++returnDepth] = %u; pc = %u; continue; }", test.c_str(), i + 1, target);
                break;
            }
            case 10:
                out.Line("    pc = returnStack[returnDepth--]; continue;");
                break;
            case 11: {
                const uint32_t target = cf.W0 & 0x1fff;
                const bool always = cf.W0 >> 13 & 1;
                const bool predicate = cf.W0 >> 14 & 1;
                const uint32_t condition = cf.W1 >> 10 & 1;
                std::string test = always ? "true" : predicate ? (condition ? "p0" : "!p0") : "((b[" + std::to_string((cf.W1 >> 2 & 0xff) >> 5) + "] >> " + std::to_string((cf.W1 >> 2 & 0xff) & 31) + ") & 1) == " + std::to_string(condition);
                out.Line("    if (%s) { pc = %u; continue; }", test.c_str(), target);
                break;
            }
            default:
                break;
            }
            const bool ends = cf.Opcode == 2 || cf.Opcode == 4 || cf.Opcode == 6 || cf.Opcode == 14;
            if (ends) {
                if (cf.Opcode != 2)
                    out.Line("    break;");
                if (HasFlow)
                    out.Line("    pc = -1; continue;");
                else if (cf.Opcode == 2)
                    return;
            }
        }
    }

    void EmitMain(Writer& out)
    {
        std::string textures;
        // the slots MetalGfx binds: i, i + 20 and i + 40, the sampler at i (a vertex sampler at i & 15)
        for (uint32_t i = 0; i < 20; i++) {
            if (Textures >> i & 1) {
                // only the kinds it reads: each unused one costs the compiler as much as a good part of the shader
                char text[96];
                const auto declare = [&](const uint32_t mask, const char* type, const char* name, const uint32_t slot) {
                    if (!(mask >> i & 1))
                        return;
                    std::snprintf(text, sizeof(text), ", %s<float> %s%u [[texture(%u)]]", type, name, i, slot);
                    textures += text;
                };
                declare(FlatTextures, "texture2d", "t", i);
                declare(CubeTextures, "texturecube", "cubeT", i + 20);
                declare(VolumeTextures, "texture3d", "t3", i + 40);
                std::snprintf(text, sizeof(text), ", sampler s%u [[sampler(%u)]]", i, S.Pixel ? i : i & 15);
                textures += text;
            }
        }
        if (S.Pixel) {
            // the alpha test is compiled out of pipelines that have it off, so those keep early depth tests
            out.Line("constant bool AlphaTestOn [[function_constant(0)]];");
            out.Line("fragment PixelOut xenos_main(Interpolated in [[stage_in]], constant float4* c [[buffer(0)]], constant uint* b [[buffer(1)]], constant PixelContext& pixelContext [[buffer(2)]]%s%s%s)", textures.c_str(), S.ParamGen ? ", float4 fragCoord [[position]]" : "", S.MemExport ? ", device uchar* exportBuffer [[buffer(3)]]" : "");
        } else {
            out.Line("vertex Interpolated xenos_main(uint vertexId [[vertex_id]], const device uint* stream0 [[buffer(0)]], const device uint* stream1 [[buffer(1)]], const device uint* stream2 [[buffer(2)]], const device uint* stream3 [[buffer(3)]], constant float4* c [[buffer(16)]], constant uint* b [[buffer(17)]], constant VertexContext& context [[buffer(18)]]%s)", textures.c_str());
        }
        out.Line("{");
        if (!S.Literals.empty()) {
            const LiteralRange& literal = S.Literals[0];
            out.Text += "    const float4 literals[] = {";
            for (size_t i = 0; i + 3 < literal.Values.size(); i += 4) {
                out.Text += "float4(" + FloatLiteral(literal.Values[i]) + ", " + FloatLiteral(literal.Values[i + 1]) + ", " +
                            FloatLiteral(literal.Values[i + 2]) + ", " + FloatLiteral(literal.Values[i + 3]) + "), ";
            }
            out.Text += "};\n";
        }
        out.Line("    float4 r[64];");
        out.Line("    for (int i = 0; i < 64; i++) r[i] = float4(0.0);");
        out.Line("    bool p0 = false; int a0 = 0; int aL = 0; float ps = 0.0; float lod = 0.0; float3 gradientH = float3(0.0), gradientV = float3(0.0); float3 cubeDirection = float3(0.0, 0.0, 1.0);");
        if (S.Pixel) {
            out.Line("    PixelOut o = {};");
            if (S.MemExport)
                out.Line("    float4 exportAddress = float4(0.0); float4 exportData[5] = {};");
            out.Line("    float4 pixelDepth = float4(0.0); (void)pixelDepth;");
            for (const ShaderSemantic& semantic : S.Semantics) {
                const uint32_t slot = SemanticSlot(semantic.Usage, semantic.UsageIndex);
                out.Line("    r[%u] = in.V%u;", semantic.Register, slot);
            }
            // the generated parameters in the register after the inputs: the pixel's position (whole pixels, as d3d9's
            // vpos), z and w left 0
            if (S.ParamGen)
                out.Line("    r[%u] = float4(floor(fragCoord.xy), 0.0, 0.0);", uint32_t(S.Semantics.size()));
        } else {
            out.Line("    r[0].x = float(vertexId);");
            out.Line("    float4 position = float4(0.0, 0.0, 0.0, 1.0); float4 unusedExport = float4(0.0); (void)unusedExport;");
            out.Line("    float4 exports[32];");
            out.Line("    for (int i = 0; i < 32; i++) exports[i] = float4(0.0);");
        }
        ForwardOnly = HasFlow && IsForwardOnly();
        if (ForwardOnly) {
            out.Line("    int pc = 0;");
        } else if (HasFlow) {
            out.Line("    int pc = 0; int loopDepth = -1; int aLoop[4] = {0, 0, 0, 0}; int returnDepth = -1; int returnStack[4] = {0, 0, 0, 0};");
            out.Line("    while (pc >= 0) { switch (pc) {");
        }
        EmitBody(out);
        if (HasFlow && !ForwardOnly)
            out.Line("    default: pc = -1; continue; } pc = -1; }");
        if (S.Pixel) {
            if (ColorOutputs & 1) {
                out.Line("    if (AlphaTestOn && pixelContext.AlphaTest != 0) {");
                out.Line("        const float alpha = o.C0.a; const float ref = pixelContext.AlphaRef; bool pass;");
                out.Line("        switch (pixelContext.AlphaFunc) { case 0: pass = false; break; case 1: pass = alpha < ref; break; case 2: pass = alpha == ref; break; case 3: pass = alpha <= ref; break; case 4: pass = alpha > ref; break; case 5: pass = alpha != ref; break; case 6: pass = alpha >= ref; break; default: pass = true; break; }");
                out.Line("        if (!pass) discard_fragment();");
                out.Line("    }");
            }
            // the target's colour exp bias: the whole colour (alpha too, after the alpha test) is written times 2^bias,
            // then clamped to the target format's range
            for (uint32_t i = 0; i < 4; i++)
                if (ColorOutputs >> i & 1)
                    out.Line("    o.C%u = clamp(o.C%u * pixelContext.ColorScale[%u], pixelContext.ColorMin[%u], pixelContext.ColorMax[%u]);", i, i, i, i, i);
            if (WritesDepth)
                out.Line("    o.Depth = pixelDepth.x;");
            out.Line("    return o;");
        } else {
            out.Line("    Interpolated out = {};");
            // with the viewport transform off the position is in pixels, measured from the top left
            out.Line("    if (context.ScreenSpace != 0) position.xy = float2(position.x * context.WindowScale.x - position.w, position.w - position.y * context.WindowScale.y);");
            // d3d's pixel centres are on whole coordinates
            out.Line("    position.xy += context.PixelShift * position.w;");
            out.Line("    out.Position = position;");
            out.Line("    out.PointSize = context.PointSize;");
            out.Text += ClipDistancesMsl("out");
            for (const ShaderSemantic& semantic : S.Semantics) {
                const uint32_t slot = SemanticSlot(semantic.Usage, semantic.UsageIndex);
                if (semantic.Register < 32)
                    out.Line("    out.V%u = exports[%u];", slot, semantic.Register);
            }
            out.Line("    return out;");
        }
        out.Line("}");
    }

    const ParsedShader& S;
    std::vector<Cf> Clauses;
    bool PixelInputs[SemanticSlots] = {};
    uint32_t Textures = 0;
    // the slots read as a flat, a cube and a volume texture
    uint32_t FlatTextures = 0, CubeTextures = 0, VolumeTextures = 0;
    uint32_t ColorOutputs = 0;
    bool WritesDepth = false;
    bool HasFlow = false;
    // flow that only jumps forward (no loops, calls or backward jumps): emitted as straight code, each clause
    // guarded by the clause counter, which the metal compiler handles far better than a dispatch loop
    bool ForwardOnly = false;
    bool HasEnd = false;
};

}

uint32_t SemanticSlot(uint32_t usage, uint32_t index)
{
    switch (usage) {
    case 5: return index < 8 ? index : 19;
    case 10: return index < 2 ? 8 + index : 9;
    case 3: return 10;
    case 6: return 11;
    case 7: return 12;
    case 0: return 13;
    case 1: return 14;
    case 2: return 15;
    case 11: return 16;
    case 12: return 17;
    case 4: return 18;
    default: return 20 + (usage & 3);
    }
}

bool ParseShader(const void* container, ParsedShader* out)
{
    const uint8_t* p = static_cast<const uint8_t*>(container);
    const uint32_t magic = Be32(p);
    // 0x102a1110: a pixel shader that exports to memory
    if (magic != 0x102a1100 && magic != 0x102a1101 && magic != 0x102a1110)
        return false;
    out->Pixel = magic != 0x102a1101;
    out->MemExport = magic == 0x102a1110;
    const uint32_t physicalOffset = Be32(p + 4);
    const uint32_t sectionOffset = Be32(p + 0x18);
    const uint8_t* section = p + sectionOffset;
    const uint32_t literalBytes = Be32(section);
    const uint32_t codeBytes = Be32(section + 4);

    // the literal range follows the constant table, 0x14 in: start << 16 | floats.
    // pixel shader registers start at 256.
    const uint32_t ctabOffset = Be32(p + 0x10);
    const uint32_t extraBytes = Be32(p + 0x14);
    if (literalBytes && extraBytes >= 0x18) {
        const uint8_t* extra = p + ctabOffset + 4 + Be32(p + ctabOffset);
        const uint8_t* physical = p + physicalOffset;
        const uint32_t word = Be32(extra + 0x14);
        uint32_t start = word >> 16;
        const uint32_t count = word & 0xffff;
        if (out->Pixel && start >= 256)
            start -= 256;
        if (start < 256 && count * 4 <= literalBytes) {
            LiteralRange range;
            range.Start = start;
            range.Values.resize(count);
            for (uint32_t i = 0; i < count; i++) {
                const uint32_t bits = Be32(physical + i * 4);
                std::memcpy(&range.Values[i], &bits, 4);
            }
            out->Literals.push_back(std::move(range));
        }
        // then the integer literals: a word with their count in the low half, then the values
        if (extraBytes >= 0x24) {
            const uint32_t ints = Be32(extra + 0x20) & 0xffff;
            for (uint32_t i = 0; i < ints && 0x24 + i * 4 + 4 <= extraBytes; i++)
                out->IntLiterals.push_back(Be32(extra + 0x24 + i * 4));
        }
    }

    const uint8_t* code = p + physicalOffset + literalBytes;
    out->Code.resize(codeBytes / 4);
    for (uint32_t i = 0; i < codeBytes / 4; i++)
        out->Code[i] = Be32(code + i * 4);

    // 5 words on. a pixel shader: a word, a bit for each input register, a word, then the inputs. a vertex shader: a
    // word, a word, its fetches, its outputs, the position word, then the fetches and outputs. an output or input is
    // register << 8 and usage << 4 and usage index.
    const uint8_t* meta = section + 0x14;
    const auto ReadSemantic = [](uint32_t word) {
        return ShaderSemantic{word >> 8 & 0xf, word >> 4 & 0xf, word & 0xf, word >> 12 & 0xf};
    };
    if (out->Pixel) {
        // bit 18 of the section's third word: the shader takes the generated parameters
        out->ParamGen = (Be32(section + 8) >> 18 & 1) != 0;
        const uint32_t inputs = uint32_t(__builtin_popcount(Be32(meta + 4) & 0xffff));
        for (uint32_t i = 0; i < inputs; i++)
            out->Semantics.push_back(ReadSemantic(Be32(meta + 12 + i * 4)));
    } else {
        const uint32_t fetches = Be32(meta + 8);
        // the list goes on with words that are no outputs. bits 20 to 23 of the section's third word hold the number of
        // interpolators less one.
        const uint32_t outputs = std::min(Be32(meta + 12), (Be32(section + 8) >> 20 & 0xf) + 1);
        const uint8_t* list = meta + 20;
        for (uint32_t i = 0; i < fetches; i++, list += 4) {
            const uint32_t word = Be32(list);
            out->Fetches.push_back({word & 0xfff, word >> 12 & 0xf, word >> 16 & 0xf});
        }
        for (uint32_t i = 0; i < outputs; i++, list += 4)
            out->Semantics.push_back(ReadSemantic(Be32(list)));
    }
    return !out->Code.empty();
}

// only in the variant for draws with clip planes; the planes not in use are zero, which cuts nothing
const char* const ClipOutputMsl = "#ifdef CLIP_PLANES\n    float ClipDistance [[clip_distance]] [6];\n#endif\n";
std::string ClipDistancesMsl(const char* output)
{
    return std::string("#ifdef CLIP_PLANES\n    for (int plane = 0; plane < 6; plane++) ") + output +
           ".ClipDistance[plane] = dot(" + output + ".Position, context.ClipPlanes[plane]);\n#endif\n";
}

const char* VertexFetchMsl()
{
    return VertexPrelude;
}

MslResult TranslateToMsl(const ParsedShader& shader)
{
    return Translator(shader).Run();
}

}
