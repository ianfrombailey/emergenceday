// port: translates the console's shader microcode to cg. the mac's XenosShader.cpp is its metal twin.
#include "XenosCg.h"

#include <cstdint>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <regex>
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
        std::vsnprintf(&buffer[0], buffer.size(), format, args);
        va_end(args);
        buffer.resize(buffer.size() - 1);
        Text += buffer;
        Text += '\n';
    }
};

const char* const Prelude = R"(#define FLT_BIG 3.402823466e+38
float RecipClamp(float a) { return clamp(1.0 / a, -FLT_BIG, FLT_BIG); }
#define BIG 1.0e30
float RecipFlush(float a) { return clamp(1.0 / a, -1.0e15, 1.0e15) * saturate(abs(a) * BIG); }
float MulPrev2(float a, float b, float ps) { return (ps == -FLT_BIG || b <= 0.0) ? -FLT_BIG : a * ps; }
float LogClamp(float a) { return a == 0.0 ? -FLT_BIG : log2(a); }
)";

// the level a fetch would pick, from the coordinate's change in texels
const char* const LodPrelude = R"(float LodOf(float2 texels)
{
    float2 dx = ddx(texels);
    float2 dy = ddy(texels);
    return 0.5 * log2(max(max(dot(dx, dx), dot(dy, dy)), 1.0e-8));
}
float LodOfCube(float3 direction, float size)
{
    float3 d = direction * (0.5 * size / max(max(abs(direction.x), abs(direction.y)), abs(direction.z)));
    float3 dx = ddx(d);
    float3 dy = ddy(d);
    return 0.5 * log2(max(max(dot(dx, dx), dot(dy, dy)), 1.0e-8));
}
)";

std::string FloatLiteral(float value)
{
    uint32_t bits;
    std::memcpy(&bits, &value, 4);
    if ((bits & 0x7f800000) == 0x7f800000)
        return bits >> 31 ? "(-FLT_BIG)" : "FLT_BIG";
    char text[48];
    std::snprintf(text, sizeof(text), "%.9g", double(value));
    if (!std::strpbrk(text, ".e"))
        std::strcat(text, ".0");
    return text;
}

// the cg semantic of an interpolator slot, or null for one no pixel shader of the game reads
const char* InterpolatorSemantic(uint32_t slot)
{
    static const char* const texcoords[] = {"TEXCOORD0", "TEXCOORD1", "TEXCOORD2", "TEXCOORD3", "TEXCOORD4",
                                            "TEXCOORD5", "TEXCOORD6", "TEXCOORD7", "TEXCOORD8"};
    if (slot < 9)
        return texcoords[slot];
    if (slot == 9)
        return "COLOR0";
    if (slot == 19)
        return "TEXCOORD9";
    return nullptr;
}

class Translator {
public:
    Translator(const ParsedShader& shader, const CgVariant& variant) : S(shader), V(variant) {}

    CgResult Run()
    {
        Scan();
        Writer code;
        EmitBody(code);
        if (S.Pixel && IsBlurGather())
            code.Text = BlurGather();
        FindUses(code.Text);
        FoldAbs(&code.Text);
        Arithmetic(&code.Text);
        if (R.Structured)
            JoinPredicated(&code.Text);
        UsesPredicate = code.Text.find("p0") != std::string::npos;
        NumberPredicate(&code.Text);
        Instance(&code.Text);
        if (S.Pixel && V.StraightReads)
            StraightReads(&code.Text);
        // (the one scene frame's curve, ahead of the packing so that its registers are packed with the rest. the colour's scale
        // belongs to the value the curve takes, so it is done here and not after)
        if (S.Pixel && V.Curve != CurveNone) {
            if (V.ColorScale)
                code.Text += "    color = color * u_scale;\n";
            // (between two marks: a shader joined to another has it taken out and done to the sum of both)
            code.Text += std::string(CurveBegin) + CurveTail(V.Curve, "color", [](uint32_t k) { return "c[" + std::to_string(CurveRegister + k) + "]"; }) + CurveEnd;
            R.Constants = std::max(R.Constants, CurveRegister + CurveRegisters);
        }
        PackConstants(&code.Text);
        PlaceLiterals(&code.Text);
        Writer out;
        out.Text += Prelude;
        if (UsesLod)
            out.Text += LodPrelude;
        EmitUniforms(out);
        S.Pixel ? EmitPixel(out, code.Text) : EmitVertex(out, code.Text);
        R.Bools.assign(Bools.begin(), Bools.end());
        R.Source = out.Text;
        return R;
    }

private:
    bool IsBlurGather() const
    {
        if (S.Code.size() != 459)
            return false;
        uint64_t hash = 0xcbf29ce484222325;
        for (uint32_t word : S.Code)
            hash = (hash ^ word) * 0x100000001b3;
        return hash == 0x8da89eaa0dc3af90;
    }

    // the shader that makes the small picture for depth of field and bloom from 4 x 4 pixels of the scene. the console's holds all 16
    // colours at once, more than the vita has registers for. here a row is added up before the next is read: before never changes a
    // coordinate, it only makes the next row's reads wait for the sum.
    // a colour counts by how far its depth is out of focus, and by c[3].x more when it is brighter than 1.
    std::string BlurGather() const
    {
        Writer out;
        const auto read = [&](unsigned sampler, unsigned x, unsigned y) {
            const std::string s = std::to_string(sampler);
            std::string at = "start + float2(" + std::to_string(x) + ".0, " + std::to_string(y) + ".0) / ts" + s + ".xy";
            if (R.Views >> sampler & 1)
                at = "min((" + at + ") * tv" + s + ".xy, tv" + s + ".zw)";
            return "tex2D(t" + s + ", " + at + ")";
        };
        out.Line("    color = float4(0.0, 0.0, 0.0, 0.0);");
        out.Line("    float before = 0.0;");
        for (unsigned y = 0; y < 4; y++) {
            out.Line("    {");
            out.Line("        float2 start = max(r0.xy, before);");
            out.Line("        float4 away;");
            for (unsigned x = 0; x < 4; x++)
                out.Line("        away.%c = %s.x;", "xyzw"[x], read(1, x, y).c_str());
            out.Line("        away = clamp(1.0 / (away * c[0].z - c[0].w), -1.0e15, 1.0e15) - c[1].x;");
            out.Line("        float4 most = away < 0.0 ? c[2].xxxx : c[2].yyyy;");
            out.Line("        float4 blur = min(most, exp2(clamp(log2(max(abs(away * c[1].y), 1.0e-30)) * c[1].z, -120.0, 100.0)));");
            out.Line("        float3 seen;");
            for (unsigned x = 0; x < 4; x++) {
                out.Line("        seen = %s.xyz;", read(0, x, y).c_str());
                out.Line("        color.xyz += seen * (blur.%c + (max(max(seen.x, seen.y), seen.z) > 1.0 ? c[3].x : 0.0));", "xyzw"[x]);
            }
            out.Line("        color.w += blur.x + blur.y + blur.z + blur.w;");
            out.Line("    }");
            out.Line("    before = -abs(color.x + color.y + color.z + color.w);");
        }
        out.Line("    color *= 0.0625;");
        return out.Text;
    }

    // the console's compiler makes its zeros and ones with -|x| > 0 and |x| >= 0. compiled again they do not come out as
    // such, so they are written as what they are.
    void FoldAbs(std::string* text) const
    {
        static const std::regex idiom(R"(\((\(-abs\(r\d+\)\)|abs\(r\d+\))\.[xyzw]+ (>=|>) (0\.0|l(\d+)\.([xyzw]+))\))");
        std::string out;
        auto from = text->cbegin();
        std::smatch match;
        while (std::regex_search(from, text->cend(), match, idiom)) {
            float low = 0.f, high = 0.f;
            if (match[4].matched) {
                low = 1e30f;
                high = -1e30f;
                const std::string swizzle = match[5];
                for (char c : swizzle) {
                    const size_t at = std::stoul(match[4]) * 4 + (c == 'w' ? 3 : c - 'x');
                    const float value = !S.Literals.empty() && at < S.Literals[0].Values.size() ? S.Literals[0].Values[at] : 1e30f;
                    low = std::min(low, value);
                    high = std::max(high, value);
                }
            }
            const bool negative = match[1].str()[0] == '(', equal = match[2] == ">=";
            std::string value = match[0];
            if (negative && (equal ? low > 0.f : low >= 0.f))
                value = "(false)";
            else if (!negative && (equal ? high <= 0.f : high < 0.f))
                value = "(true)";
            out.append(from, match[0].first);
            out += value;
            from = match[0].second;
        }
        out.append(from, text->cend());
        *text = std::move(out);
    }

    // the vita's compiler puts the parts of a literal vector that is read through a swizzle in the wrong order in some products and
    // sums (the code is the same, two of its constants have changed places). such a vector is written in place, in the order it is
    // read. after everything that looks for the literals by name
    void PlaceLiterals(std::string* text) const
    {
        static const std::regex form(R"((\(-abs\(l(\d+)\)\)|\(-l(\d+)\)|abs\(l(\d+)\)|\bl(\d+))\.([xyzw]{4})\b)");
        std::string out;
        out.reserve(text->size() + text->size() / 4);
        auto from = text->cbegin();
        std::smatch match;
        while (std::regex_search(from, text->cend(), match, form)) {
            const std::string parts = match[6];
            const bool absolute = match[2].matched || match[4].matched, negative = match[2].matched || match[3].matched;
            const std::string number = match[2].matched ? match[2] : match[3].matched ? match[3] : match[4].matched ? match[4] : match[5];
            const size_t index = std::stoul(number) * 4;
            const bool plain = parts == "xyzw" || parts.find_first_not_of(parts[0]) == std::string::npos;
            out.append(from, match[0].first);
            if (plain || S.Literals.empty() || index + 3 >= S.Literals[0].Values.size()) {
                out += match[0];
            } else {
                for (uint32_t i = 0; i < 4; i++) {
                    float value = S.Literals[0].Values[index + (parts[i] == 'w' ? 3 : size_t(parts[i] - 'x'))];
                    value = absolute ? std::fabs(value) : value;
                    out += (i ? ", " : "float4(") + FloatLiteral(negative ? -value : value);
                }
                out += ")";
            }
            from = match[0].second;
        }
        out.append(from, text->cend());
        *text = std::move(out);
    }

    // where the bracket opened at a place closes
    static size_t Closing(const std::string& text, size_t open)
    {
        int depth = 0;
        for (size_t i = open; i < text.size(); i++) {
            depth += (text[i] == '(') - (text[i] == ')');
            if (depth == 0)
                return i;
        }
        return std::string::npos;
    }

    // the first of some operators outside brackets
    static size_t Outside(const std::string& text, std::initializer_list<const char*> operators, std::string* found)
    {
        int depth = 0;
        for (size_t i = 0; i < text.size(); i++) {
            depth += (text[i] == '(') - (text[i] == ')');
            for (const char* op : operators)
                if (depth == 0 && text.compare(i, std::strlen(op), op) == 0) {
                    *found = op;
                    return i;
                }
        }
        return std::string::npos;
    }

    // "(a > b) ? y : z" as sums and products. the vita's compiler keeps the outcome of such a compare in bytes, which costs
    // instructions and which vita3k gets wrong.
    static std::string Choice(const std::string& text)
    {
        // port dev aid: EDAY_NO_CHOICE keeps the compares (tests whether the sums give nans)
        static const bool keep = std::getenv("EDAY_NO_CHOICE") != nullptr;
        if (keep)
            return text;
        const size_t close = text[0] == '(' ? Closing(text, 0) : std::string::npos;
        if (close == std::string::npos || text.compare(close + 1, 3, " ? ") != 0)
            return text;
        const std::string test = text.substr(1, close - 1), rest = text.substr(close + 4);
        std::string op;
        const size_t colon = Outside(rest, {" : "}, &op);
        if (colon == std::string::npos)
            return text;
        const std::string y = rest.substr(0, colon), z = rest.substr(colon + 3);
        if (test == "true" || test == "false")
            return test == "true" ? y : z;
        if (const size_t both = Outside(test, {" && "}, &op); both != std::string::npos) {
            // one and the other: their numbers multiplied
            const std::string first = Choice("(" + test.substr(0, both) + ") ? 1.0 : 0.0"), second = Choice("(" + test.substr(both + 4) + ") ? 1.0 : 0.0");
            if (first[0] == '(' || second[0] == '(')
                return text;
            const std::string weight = "(" + first + ") * (" + second + ")";
            return y == "1.0" && z == "0.0" ? weight : "(" + y + ") * " + weight + " + (" + z + ") * (1.0 - " + weight + ")";
        }
        const size_t at = Outside(test, {" >= ", " > ", " == ", " != "}, &op);
        if (at == std::string::npos || test.find("&&") != std::string::npos)
            return text;
        const std::string a = test.substr(0, at), b = test.substr(at + op.size());
        const auto isZero = [](const std::string& e) { return e == "0.0" || e == "float4(0.0, 0.0, 0.0, 0.0)"; };
        const auto isOne = [](const std::string& e) { return e == "1.0" || e == "float4(1.0, 1.0, 1.0, 1.0)"; };
        const std::string over = isZero(b) ? "(" + a + ")" : "(" + a + " - " + b + ")";
        // 1 or 0, the other way round for >= and ==
        const bool inverse = op == " >= " || op == " == ";
        const std::string weight = "saturate(" + (op == " > " ? over : op == " >= " ? "(-" + over + ")" : "abs(" + over + ")") + " * BIG)";
        if (isOne(y) && isZero(z))
            return (inverse ? "1.0 - " : "") + weight;
        const std::string &on = inverse ? z : y, &off = inverse ? y : z;
        return "(" + on + ") * " + weight + " + (" + off + ") * (1.0 - " + weight + ")";
    }


    static void Arithmetic(std::string* text)
    {
        std::string out;
        for (size_t i = 0; i < text->size();) {
            const size_t end = text->find('\n', i);
            std::string line = text->substr(i, end - i);
            i = end + 1;
            for (const char* key : {"        float4 v = (", "        float s = ("}) {
                const size_t length = std::strlen(key) - 1;
                if (line.compare(0, length + 1, key) == 0 && line.back() == ';')
                    line = line.substr(0, length) + Choice(line.substr(length, line.size() - length - 1)) + ";";
            }
            out += line + "\n";
        }
        *text = std::move(out);
    }

    // the predicate as a number, 1 or 0, set by sums and products: as a bool the compiler keeps it in a byte (see Choice), and
    // blocks ran that it should have kept out
    static void NumberPredicate(std::string* text)
    {
        std::string out;
        for (size_t i = 0; i < text->size();) {
            const size_t end = text->find('\n', i);
            std::string line = text->substr(i, end - i);
            i = end + 1;
            const size_t from = line.find_first_not_of(' ');
            if (from != std::string::npos && line.compare(from, 5, "p0 = ") == 0) {
                const std::string value = line.substr(from + 5, line.size() - from - 6);
                line = line.substr(0, from + 5) + (value == "true" ? "1.0" : value == "false" ? "0.0" : Choice("(" + value + ") ? 1.0 : 0.0")) + ";";
            } else if (from != std::string::npos && line.compare(from, 4, "if (") == 0) {
                if (const size_t no = line.find("!p0"); no != std::string::npos)
                    line.replace(no, 3, "p0 < 0.5");
                else if (const size_t yes = line.find("p0"); yes != std::string::npos)
                    line.replace(yes, 2, "p0 > 0.5");
            }
            out += line + "\n";
        }
        *text = std::move(out);
    }

    // the code as blocks. Head opens one (empty for a line alone, held in Line)
    struct Node {
        std::string Line, Head;
        std::vector<Node> Then, Else;
    };
    using Nodes = std::vector<Node>;

    static Nodes ParseBlocks(const std::vector<std::string>& lines, size_t* at)
    {
        Nodes out;
        for (; *at < lines.size(); ++*at) {
            const std::string& line = lines[*at];
            if (line.compare(0, 5, "    }") == 0)
                break;
            Node node;
            if (line.back() == '{' || line.compare(0, 9, "    for (") == 0) {
                node.Head = line;
                ++*at;
                node.Then = ParseBlocks(lines, at);
                if (*at < lines.size() && lines[*at] == "    } else {") {
                    ++*at;
                    node.Else = ParseBlocks(lines, at);
                }
            } else {
                node.Line = line;
            }
            out.push_back(std::move(node));
        }
        return out;
    }

    static void WriteBlocks(const Nodes& nodes, std::string* out)
    {
        for (const Node& node : nodes) {
            if (node.Head.empty()) {
                *out += node.Line + "\n";
                continue;
            }
            *out += node.Head + "\n";
            WriteBlocks(node.Then, out);
            if (!node.Else.empty()) {
                *out += "    } else {\n";
                WriteBlocks(node.Else, out);
            }
            *out += "    }\n";
        }
    }

    static bool SetsPredicate(const Nodes& nodes)
    {
        for (const Node& node : nodes)
            if (node.Line.find(" p0 = ") != std::string::npos || SetsPredicate(node.Then) || SetsPredicate(node.Else))
                return true;
        return false;
    }

    // 1 for a block run when the predicate is set, -1 for one run when it is not
    static int PredicateTest(const std::string& head)
    {
        if (head == "    if (p0) {" || head == "    if (!(!p0)) {")
            return 1;
        return head == "    if (!p0) {" || head == "    if (!(p0)) {" ? -1 : 0;
    }

    // 1 for a block that always runs, -1 for one that never does
    static int ConstantTest(const std::string& head)
    {
        if (head == "    if (true) {" || head == "    if (!(false)) {")
            return 1;
        return head == "    if (false) {" || head == "    if (!(true)) {" ? -1 : 0;
    }

    static Node Bare(Nodes nodes)
    {
        Node node;
        node.Head = "    {";
        node.Then = std::move(nodes);
        return node;
    }

    // leaves out tests whose outcome is known (1 or -1, 0 for not), and joins those in a row
    static Nodes SimplifyBlocks(Nodes nodes, int* known)
    {
        Nodes out;
        for (size_t i = 0; i < nodes.size(); i++) {
            Node node = std::move(nodes[i]);
            const int test = PredicateTest(node.Head);
            if (node.Head.empty()) {
                if (node.Line.find(" p0 = ") != std::string::npos)
                    *known = node.Line == "    p0 = true;" ? 1 : node.Line == "    p0 = false;" ? -1 : 0;
            } else if (const int always = ConstantTest(node.Head)) {
                node = Bare(SimplifyBlocks(std::move(always > 0 ? node.Then : node.Else), known));
                if (node.Then.empty())
                    continue;
            } else if (test && *known) {
                node = Bare(SimplifyBlocks(std::move(*known == test ? node.Then : node.Else), known));
                if (node.Then.empty())
                    continue;
            } else if (test) {
                while (i + 1 < nodes.size() && !SetsPredicate(node.Then) && !SetsPredicate(node.Else)) {
                    const int next = PredicateTest(nodes[i + 1].Head);
                    if (!next)
                        break;
                    Node& more = nodes[++i];
                    Nodes &on = next == test ? more.Then : more.Else, &off = next == test ? more.Else : more.Then;
                    if (!on.empty())
                        node.Then.push_back(Bare(std::move(on)));
                    if (!off.empty())
                        node.Else.push_back(Bare(std::move(off)));
                }
                int set = test, unset = -test;
                node.Then = SimplifyBlocks(std::move(node.Then), &set);
                node.Else = SimplifyBlocks(std::move(node.Else), &unset);
                *known = set == unset ? set : 0;
            } else if (node.Head == "    {") {
                node.Then = SimplifyBlocks(std::move(node.Then), known);
            } else if (node.Head.compare(0, 9, "    for (") == 0) {
                if (SetsPredicate(node.Then))
                    *known = 0;
                int inside = *known;
                node.Then = SimplifyBlocks(std::move(node.Then), &inside);
            } else {
                int set = *known, unset = *known;
                node.Then = SimplifyBlocks(std::move(node.Then), &set);
                node.Else = SimplifyBlocks(std::move(node.Else), &unset);
                *known = set == unset ? set : 0;
            }
            out.push_back(std::move(node));
        }
        return out;
    }

    // the predicate tested once for all that it guards: the compiler keeps one it tests again in a byte (see Choice)
    static void JoinPredicated(std::string* text)
    {
        std::vector<std::string> lines;
        for (size_t i = 0; i < text->size();) {
            const size_t end = text->find('\n', i);
            std::string line = text->substr(i, end - i);
            i = end + 1;
            // the predicate's number, from what set it on the line before
            static const std::string number = "        float s = p0 ? 0.0 : 1.0;", set = "        p0 = ";
            if (line == number && !lines.empty() && lines.back().compare(0, set.size(), set) == 0)
                line = "        float s = " + Choice("(" + lines.back().substr(set.size(), lines.back().size() - set.size() - 1) + ") ? 0.0 : 1.0") + ";";
            if (!line.empty())
                lines.push_back(std::move(line));
        }
        size_t at = 0;
        int known = 0;
        const Nodes nodes = SimplifyBlocks(ParseBlocks(lines, &at), &known);
        if (at != lines.size())
            return;
        text->clear();
        WriteBlocks(nodes, text);
    }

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
                        if ((f0 & 0x1f) != 0)
                            Textures |= 1u << (f0 >> 20 & 0x1f);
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

    std::string TempName(uint32_t index, bool relative)
    {
        // no shader of the game indexes its temporaries; the name is only made for sources an instruction ignores
        return relative ? "rRelative" : "r" + std::to_string(index);
    }

    // one source of an alu instruction, as a float4 expression before its swizzle
    std::string SourceRegister(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t which, bool constant = false)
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
                std::snprintf(buffer, sizeof(buffer), "l%u", unsigned(reg - literal->Start));
            else if (relative) {
                std::snprintf(buffer, sizeof(buffer), "c[%s + %u]", useAddress ? "address" : "aL", unsigned(reg));
            } else {
                std::snprintf(buffer, sizeof(buffer), "c[%u]", unsigned(reg));
            }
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

    std::string VectorSource(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t which)
    {
        const uint32_t swizzle = which == 1 ? a1 >> 16 & 0xff : which == 2 ? a1 >> 8 & 0xff : a1 & 0xff;
        std::string text = SourceRegister(a0, a1, a2, which) + ".";
        for (uint32_t i = 0; i < 4; i++)
            text += Component((swizzle >> (i * 2)) + i);
        return text;
    }

    // scalar sources: a is the w slot's component and b the x slot's, of src3
    std::string ScalarSource(uint32_t a0, uint32_t a1, uint32_t a2, bool second, bool constant = false)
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
        case 1: return x + " * " + y;
        case 2: return "max(" + x + ", " + y + ")";
        case 3: return "min(" + x + ", " + y + ")";
        case 4: return "(" + x + " == " + y + ") ? float4(1.0, 1.0, 1.0, 1.0) : float4(0.0, 0.0, 0.0, 0.0)";
        case 5: return "(" + x + " > " + y + ") ? float4(1.0, 1.0, 1.0, 1.0) : float4(0.0, 0.0, 0.0, 0.0)";
        case 6: return "(" + x + " >= " + y + ") ? float4(1.0, 1.0, 1.0, 1.0) : float4(0.0, 0.0, 0.0, 0.0)";
        case 7: return "(" + x + " != " + y + ") ? float4(1.0, 1.0, 1.0, 1.0) : float4(0.0, 0.0, 0.0, 0.0)";
        case 8: return "frac(" + x + ")";
        case 9: return "trunc(" + x + ")";
        case 10: return "floor(" + x + ")";
        case 11: return x + " * " + y + " + " + z;
        case 12: return "(" + x + " == float4(0.0, 0.0, 0.0, 0.0)) ? " + y + " : " + z;
        case 13: return "(" + x + " >= float4(0.0, 0.0, 0.0, 0.0)) ? " + y + " : " + z;
        case 14: return "(" + x + " > float4(0.0, 0.0, 0.0, 0.0)) ? " + y + " : " + z;
        case 15: return Splat("dot(" + x + ", " + y + ")");
        case 16: return Splat("dot((" + x + ").xyz, (" + y + ").xyz)");
        // (as products: with dot the vita's compiler dies on some shaders that reflect a vector)
        case 17: return Splat("(" + x + ").x * (" + y + ").x + (" + x + ").y * (" + y + ").y + (" + z + ").x");
        case 18:
            // the fetch that follows samples by direction: src1 is d.zzxy, src2 d.yxzz
            out.Line("        cubeDirection = float3((%s).z, (%s).w, (%s).x);", x.c_str(), x.c_str(), x.c_str());
            return "float4(0.0, 0.0, 2.0 * max(max(abs(cubeDirection.x), abs(cubeDirection.y)), abs(cubeDirection.z)), 0.0)";
        case 19: {
            const std::string t = "(" + x + ")";
            return Splat("max(max(" + t + ".x, " + t + ".y), max(" + t + ".z, " + t + ".w))");
        }
        case 20: case 21: case 22: case 23: {
            const char* cmp = op == 20 ? "==" : op == 21 ? "!=" : op == 22 ? ">" : ">=";
            Set = true;
            // (the first is the count of tests not met around this one, always compared with 0)
            out.Line("        p0 = (%s).w == 0.0 && (%s).w %s 0.0;", x.c_str(), y.c_str(), cmp);
            return Splat(Choice("((" + x + ").x == 0.0 && (" + y + ").x " + cmp + " 0.0) ? 0.0 : (" + x + ").x + 1.0"));
        }
        case 24: case 25: case 26: case 27: {
            const char* cmp = op == 24 ? "==" : op == 25 ? ">" : op == 26 ? ">=" : "!=";
            // (mostly one component four times over)
            const auto alike = [](const std::string& e) { return e.size() > 4 && e.compare(e.size() - 4, 4, std::string(4, e.back())) == 0; };
            if (alike(x) && alike(y))
                out.Line("        if (%s %s %s) discard;", x.substr(0, x.size() - 3).c_str(), cmp, y.substr(0, y.size() - 3).c_str());
            else
                out.Line("        if (any(%s %s %s)) discard;", x.c_str(), cmp, y.c_str());
            return Splat("any(" + x + " " + cmp + " " + y + ") ? 1.0 : 0.0");
        }
        case 28:
            return "float4(1.0, (" + x + ").y * (" + y + ").y, (" + x + ").z, (" + y + ").w)";
        case 29:
            out.Line("        address = int(clamp(floor((%s).w + 0.5), -256.0, 255.0));", x.c_str());
            return "max(" + x + ", " + y + ")";
        }
        return "float4(0.0, 0.0, 0.0, 0.0)";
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
            std::string text = TempName(reg, false) + "." + Component(swizzle & 3);
            if (a1 >> 24 & 1)
                text = "(-" + text + ")";
            temp = text;
        }
        switch (op) {
        case 0: return a + " + " + b;
        case 1: return a + " + ps";
        case 2: return a + " * " + b;
        case 3: return a + " * ps";
        case 4: return "MulPrev2(" + a + ", " + b + ", ps)";
        case 5: return "max(" + a + ", " + b + ")";
        case 6: return "min(" + a + ", " + b + ")";
        case 7: return "(" + a + " == 0.0) ? 1.0 : 0.0";
        case 8: return "(" + a + " > 0.0) ? 1.0 : 0.0";
        case 9: return "(" + a + " >= 0.0) ? 1.0 : 0.0";
        case 10: return "(" + a + " != 0.0) ? 1.0 : 0.0";
        case 11: return "frac(" + a + ")";
        case 12: return "trunc(" + a + ")";
        case 13: return "floor(" + a + ")";
        // the console's multiplies give 0 when either side is 0, even with an infinity on the other. these keep to numbers a
        // multiply by 0 makes 0 of, instead of a test at every multiply.
        case 14: return "exp2(clamp(" + a + ", -120.0, 100.0))";
        case 15: return "log2(max(" + a + ", 1.0e-30))";
        case 16: return "log2(max(" + a + ", 1.0e-30))";
        case 17: return "clamp(1.0 / " + a + ", -1.0e15, 1.0e15)";
        case 18: return "RecipFlush(" + a + ")";
        case 19: return "clamp(1.0 / " + a + ", -1.0e15, 1.0e15)";
        case 20: return "1.0 / sqrt(max(" + a + ", 1.0e-30))";
        case 21: return "RecipFlush(sqrt(" + a + "))";
        case 22: return "1.0 / sqrt(max(" + a + ", 1.0e-30))";
        case 23:
            out.Line("        address = int(clamp(floor(%s + 0.5), -256.0, 255.0));", a.c_str());
            return "max(" + a + ", " + b + ")";
        case 24:
            out.Line("        address = int(clamp(floor(%s), -256.0, 255.0));", a.c_str());
            return "max(" + a + ", " + b + ")";
        case 25: return a + " - " + b;
        case 26: return a + " - ps";
        case 27: case 28: case 29: case 30: {
            const char* cmp = op == 27 ? "==" : op == 28 ? "!=" : op == 29 ? ">" : ">=";
            Set = true;
            out.Line("        p0 = %s %s 0.0;", a.c_str(), cmp);
            return Choice("(" + a + " " + cmp + " 0.0) ? 0.0 : 1.0");
        }
        case 31:
            Set = true;
            out.Line("        p0 = %s == 1.0;", a.c_str());
            return Choice("(" + a + " == 1.0) ? 0.0 : " + Choice("(" + a + " == 0.0) ? 1.0 : " + a));
        case 32:
            Set = true;
            out.Line("        p0 = 1.0 - %s >= 0.0;", a.c_str());
            return "max(" + a + " - 1.0, 0.0)";
        case 33:
            Set = true;
            out.Line("        p0 = false;");
            return "FLT_BIG";
        case 34:
            Set = true;
            out.Line("        p0 = %s == 0.0;", a.c_str());
            return a;
        case 35: case 36: case 37: case 38: case 39: {
            const char* cmp = op == 35 ? "== 0.0" : op == 36 ? "> 0.0" : op == 37 ? ">= 0.0" : op == 38 ? "!= 0.0" : "== 1.0";
            out.Line("        if (%s %s) discard;", a.c_str(), cmp);
            return "(" + a + " " + cmp + ") ? 1.0 : 0.0";
        }
        case 40: return "sqrt(" + a + ")";
        case 42: case 43: return constant + " * " + temp;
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
                return dest == 0 ? "color" : "unusedExport";
            return dest == 61 ? "pixelDepth" : "unusedExport";
        }
        if (dest == 62)
            return "position";
        if (dest == 63 || dest >= 32)
            return "unusedExport";
        return "e" + std::to_string(dest);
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

        if (predicated && Met && !predicateCondition)
            return;
        Set = false;
        const bool runs = !predicated || Met;
        if (!runs)
            out.Line("    if (%s) {", predicateCondition ? "p0" : "!p0");
        else
            out.Line("    {");
        const bool vectorKill = vectorOp >= 24 && vectorOp <= 27;
        const bool vectorSideEffect = vectorKill || (vectorOp >= 20 && vectorOp <= 23) || vectorOp == 29 || vectorOp == 18;
        const bool runVector = vectorMask != 0 || vectorSideEffect;
        if (runVector) {
            const std::string text = VectorOp(vectorOp, a0, a1, a2, out);
            if (vectorMask)
                out.Line("        float4 v = %s;", text.c_str());
            if (vectorMask && vectorClamp)
                out.Line("        v = saturate(v);");
        }
        const bool keepsScalar = scalarOp == 50;
        if (!keepsScalar) {
            const std::string text = ScalarOp(scalarOp, a0, a1, a2, out);
            out.Line("        float s = %s;", text.c_str());
            if (scalarClamp)
                out.Line("        s = saturate(s);");
            out.Line("        ps = s;");
        } else if (scalarMask) {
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
            out.Line("        %s.%s = %s;", target.c_str(), name.c_str(), Fill("s", name.size()).c_str());
        }
        if (oneMask || zeroMask) {
            const std::string target = ExportTarget(vectorDest);
            if (oneMask)
                out.Line("        %s.%s = %s;", target.c_str(), MaskName(oneMask).c_str(), Fill("1.0", MaskName(oneMask).size()).c_str());
            if (zeroMask)
                out.Line("        %s.%s = %s;", target.c_str(), MaskName(zeroMask).c_str(), Fill("0.0", MaskName(zeroMask).size()).c_str());
        }
        out.Line("    }");
        // the predicate it set is the one its clause goes on with
        if (Set) {
            Met = false;
            AnySet = true;
        }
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
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            (void)srcReg;
            // with the bones done on the cpu every bone is the unit matrix, so whose weight a vertex carries changes nothing:
            // the first bone takes all of it and the two attributes are not read (the sums over the other bones fold away)
            constexpr uint32_t weightsSlot = 14, bonesSlot = 15;
            if (attribute == SemanticSlots)
                value = "float4(0.0, 0.0, 0.0, 1.0)";
            else if (V.PreSkinned && attribute == weightsSlot)
                value = "float4(1.0, 0.0, 0.0, 0.0)";
            else if (V.PreSkinned && attribute == bonesSlot)
                value = "float4(0.0, 0.0, 0.0, 0.0)";
            else
{
                R.Attributes |= 1u << attribute;
                const std::string name = "a" + std::to_string(attribute);
                switch (V.Components >> (attribute * 2) & 3) {
                case 1: value = "float4(" + name + ".x, 0.0, 0.0, 1.0)"; break;
                case 2: value = "float4(" + name + ".xy, 0.0, 1.0)"; break;
                case 3: value = "float4(" + name + ".xyz, 1.0)"; break;
                default: value = V.Reversed >> attribute & 1 ? name + ".wzyx" : V.Swapped >> attribute & 1 ? name + ".zyxw" : name; break;
                }
            }
        } else if (opcode == 1) {
            predicated = f1 >> 31 & 1;
            condition = f2 >> 31 & 1;
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            const uint32_t srcSwizzle = f0 >> 26 & 0x3f;
            const uint32_t sampler = f0 >> 20 & 0x1f;
            const uint32_t dimension = f2 >> 14 & 3;
            std::string coordinate = TempName(srcReg, false) + ".";
            const bool lodFromRegister = f1 >> 29 & 1;
            for (uint32_t i = 0; i < 3; i++)
                coordinate += Component((srcSwizzle >> (i * 2)) & 3);
            const std::string t = "t" + std::to_string(sampler);
            const bool level = lodFromRegister || !S.Pixel;
            const std::string lod = lodFromRegister ? "lod" : "0.0";
            R.Textures |= 1u << sampler;
            // word 0 bit 25: coordinates in texels; word 2 bits 16..30: signed offsets in half texels
            const bool denorm = f0 >> 25 & 1;
            const auto offset = [&](uint32_t shift) { return float(int32_t(f2 >> shift << 27) >> 27) * 0.5f; };
            // whole texel coordinates land on a texel's corner: a little inside it, the division's rounding cannot pick the next one
            const float inside = denorm && S.Pixel ? 0.01f : 0.f;
            const float ox = offset(16) + inside, oy = offset(21) + inside;
            const auto place = [&](const std::string& c, const std::string& size, const std::string& off, bool any) {
                if (!denorm && !any)
                    return c;
                R.Sizes |= 1u << sampler;
                if (denorm)
                    return "((" + c + " + " + off + ") / " + size + ")";
                return "(" + c + " + " + off + " / " + size + ")";
            };
            char buffer[96];
            if (dimension == 3) {
                R.Cubes |= 1u << sampler;
                value = level ? "texCUBElod(" + t + ", float4(cubeDirection, " + lod + "))" : "texCUBE(" + t + ", cubeDirection)";
            } else if (dimension == 2) {
                // no volumes on the vita: the backend stacks the slices in one texture
                R.Volumes |= 1u << sampler;
                R.Sizes |= 1u << sampler;
                value = "VolumeAt(" + t + ", " + coordinate + ", ts" + std::to_string(sampler) + ")";
            } else {
                std::snprintf(buffer, sizeof buffer, inside != 0.f ? "float2(%.2f, %.2f)" : "float2(%.1f, %.1f)", double(ox), double(oy));
                const std::string at = dimension == 0
                    ? "float2(" + place("(" + coordinate + ").x", "ts" + std::to_string(sampler) + ".x", FloatLiteral(ox), ox != 0) + ", 0.5)"
                    : place("(" + coordinate + ").xy", "ts" + std::to_string(sampler) + ".xy", buffer, ox != 0 || oy != 0);
                // dynamic resolution: the drawn part of a screen sized picture, kept off the half texel at its edge
                const std::string scaled = dimension == 1 && (V.ViewSamplers >> sampler & 1)
                    ? "min((" + at + ") * tv" + std::to_string(sampler) + ".xy, tv" + std::to_string(sampler) + ".zw)"
                    : at;
                if (scaled != at)
                    R.Views |= 1u << sampler;
                value = level ? "tex2Dlod(" + t + ", float4(" + scaled + ", 0.0, " + lod + "))" : "tex2D(" + t + ", " + scaled + ")";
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
            std::string coordinate = TempName(srcReg, false) + ".";
            for (uint32_t i = 0; i < 3; i++)
                coordinate += Component((srcSwizzle >> (i * 2)) & 3);
            const std::string size = "ts" + std::to_string(sampler);
            if (!S.Pixel) {
                value = "float4(0.0, 0.0, 0.0, 0.0)";
            } else if (opcode == 18) {
                value = "float4(ddx((" + coordinate + ").xy), ddy((" + coordinate + ").xy))";
            } else {
                R.Sizes |= 1u << sampler;
                UsesLod = true;
                if (dimension == 3)
                    value = "float4(LodOfCube(cubeDirection, " + size + ".x), 0.0, 0.0, 0.0)";
                else
                    value = "float4(LodOf((" + coordinate + ").xy * " + size + ".xy), 0.0, 0.0, 0.0)";
            }
        } else if (opcode == 24) {
            // setTexLOD
            const uint32_t srcReg = f0 >> 5 & 0x3f;
            out.Line("    lod = %s.x;", TempName(srcReg, false).c_str());
            return;
        } else {
            std::fprintf(stderr, "xenos shader: fetch opcode %u is not translated\n", opcode);
            return;
        }
        if (predicated && Met && !condition)
            return;
        const bool runs = !predicated || Met;
        if (!runs)
            out.Line("    if (%s) {", condition ? "p0" : "!p0");
        else
            out.Line("    {");
        out.Line("        float4 f = %s;", value.c_str());
        for (uint32_t i = 0; i < 4; i++) {
            const uint32_t pick = destSwizzle >> (i * 3) & 7;
            if (pick == 7 || pick == 6)
                continue;
            if (pick == 4)
                out.Line("        %s.%c = 0.0;", TempName(dest, false).c_str(), Component(i));
            else if (pick == 5)
                out.Line("        %s.%c = 1.0;", TempName(dest, false).c_str(), Component(i));
            else
                out.Line("        %s.%c = f.%c;", TempName(dest, false).c_str(), Component(i), Component(pick));
        }
        out.Line("    }");
    }

    // a clause run for a bool constant ("predicate clean", opcodes 13 and 14) leaves the predicate alone: its predicated
    // instructions run under the test around it, or always where the shader has made no test yet.
    bool Met = false;
    bool UsesPredicate = false;
    bool AnySet = false; // an instruction before has set the predicate
    bool Set = false; // the last instruction set the predicate

    void EmitCleanClause(const Cf& cf, Writer& out)
    {
        Met = !AnySet;
        EmitClause(cf, out);
        Met = false;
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
            out.Line("    if (%s) {", BoolTest(bit, cf.W1 >> 10 & 1).c_str());
            EmitClause(cf, out);
            out.Line("    }");
            break;
        }
        case 5:
        case 6:
            out.Line("    if (%s) {", (cf.W1 >> 10 & 1) ? "p0" : "!p0");
            EmitClause(cf, out);
            out.Line("    }");
            break;
        case 13:
        case 14: {
            const uint32_t bit = cf.W1 >> 2 & 0xff;
            out.Line("    if (%s) {", BoolTest(bit, cf.W1 >> 10 & 1).c_str());
            EmitCleanClause(cf, out);
            out.Line("    }");
            break;
        }
        case 11: {
            const uint32_t target = cf.W0 & 0x1fff;
            const bool always = cf.W0 >> 13 & 1;
            const bool predicate = cf.W0 >> 14 & 1;
            const uint32_t condition = cf.W1 >> 10 & 1;
            std::string test = always ? "true" : predicate ? (condition ? "p0" : "!p0") : BoolTest(cf.W1 >> 2 & 0xff, condition);
            out.Line("    if (%s) pc = %u;", test.c_str(), unsigned(target));
            break;
        }
        default:
            break;
        }
        (void)i;
        if (HasFlow && (cf.Opcode == 2 || cf.Opcode == 4 || cf.Opcode == 6 || cf.Opcode == 14))
            out.Line("    pc = -1;");
    }

    // the test a jump or conditional clause makes
    std::string FlowTest(const Cf& cf, bool jump)
    {
        const uint32_t condition = cf.W1 >> 10 & 1;
        const bool predicate = jump ? cf.W0 >> 14 & 1 : cf.Opcode == 5 || cf.Opcode == 6;
        if (predicate)
            return condition ? "p0" : "!p0";
        return BoolTest(cf.W1 >> 2 & 0xff, condition);
    }

    static bool IsExec(uint32_t op) { return op == 1 || op == 2 || (op >= 3 && op <= 6) || op == 13 || op == 14; }

    // clauses [begin, end) as nested blocks, clause follow runs after them. false where the jumps do not nest, or the shader ends
    // inside a block.
    bool EmitBlocks(uint32_t begin, uint32_t end, uint32_t follow, bool top, Writer& out)
    {
        for (uint32_t i = begin; i < end;) {
            const Cf& cf = Clauses[i];
            if (cf.Opcode == 11) {
                const uint32_t target = cf.W0 & 0x1fff;
                if (target <= i || (target > end && target != follow))
                    return false;
                if (cf.W0 >> 13 & 1) {
                    i = std::min(target, end);
                    continue;
                }
                const std::string test = FlowTest(cf, true);
                if (target >= end) {
                    // past the end: it leaves out the rest of the block
                    if (target != follow)
                        return false;
                    out.Line("    if (!(%s)) {", test.c_str());
                    if (!EmitBlocks(i + 1, end, follow, false, out))
                        return false;
                    out.Line("    }");
                    return true;
                }
                // a block that ends by jumping on is the first half of an if and else
                const Cf& last = Clauses[target - 1];
                const uint32_t after = last.W0 & 0x1fff;
                if (target - 1 > i && last.Opcode == 11 && (last.W0 >> 13 & 1) && after > target && (after <= end || after == follow)) {
                    out.Line("    if (!(%s)) {", test.c_str());
                    if (!EmitBlocks(i + 1, target - 1, after, false, out))
                        return false;
                    out.Line("    } else {");
                    if (!EmitBlocks(target, std::min(after, end), after, false, out))
                        return false;
                    out.Line("    }");
                    i = std::min(after, end);
                    continue;
                }
                out.Line("    if (!(%s)) {", test.c_str());
                if (!EmitBlocks(i + 1, target, target, false, out))
                    return false;
                out.Line("    }");
                i = target;
                continue;
            }
            if (cf.Opcode == 7) {
                uint32_t close = i + 1, depth = 0;
                for (; close < end; close++) {
                    if (Clauses[close].Opcode == 7)
                        depth++;
                    if (Clauses[close].Opcode == 8 && depth-- == 0)
                        break;
                }
                if (close >= end)
                    return false;
                const uint32_t loop = LoopConstant();
                // (one pass is no loop: the vita's compiler keeps the jump back, and the stacked decals' hung the gpu)
                if ((loop & 0xff) == 1)
                    out.Line("    { aL = %u;", unsigned(loop >> 8 & 0xff));
                else
                    out.Line("    for (int pass%u = 0; pass%u < %u; pass%u++) { aL = %u + pass%u * %u;", unsigned(i), unsigned(i), unsigned(loop & 0xff),
                             unsigned(i), unsigned(loop >> 8 & 0xff), unsigned(i), unsigned(loop >> 16 & 0xff));
                if (!EmitBlocks(i + 1, close, close, false, out))
                    return false;
                // (bit 21: the loop is left when the predicate has the condition's value)
                if ((loop & 0xff) != 1 && (Clauses[close].W0 >> 21 & 1))
                    out.Line("    if (p0 %s 0.5) break;", Clauses[close].W1 >> 10 & 1 ? ">" : "<");
                out.Line("    }");
                i = close + 1;
                continue;
            }
            if (cf.Opcode == 8 || cf.Opcode == 9 || cf.Opcode == 10)
                return false;
            if (IsExec(cf.Opcode)) {
                const bool ends = cf.Opcode == 2 || cf.Opcode == 4 || cf.Opcode == 6 || cf.Opcode == 14;
                if (ends && !top)
                    return false;
                if (cf.Opcode == 1 || cf.Opcode == 2) {
                    EmitClause(cf, out);
                    if (ends)
                        return true;
                } else {
                    const std::string test = FlowTest(cf, false);
                    out.Line("    if (%s) {", test.c_str());
                    if (cf.Opcode >= 13)
                        EmitCleanClause(cf, out);
                    else
                        EmitClause(cf, out);
                    if (ends && i + 1 < end) {
                        out.Line("    } else {");
                        if (!EmitBlocks(i + 1, end, follow, true, out))
                            return false;
                        out.Line("    }");
                        return true;
                    }
                    out.Line("    }");
                }
            }
            i++;
        }
        return true;
    }

    void EmitBody(Writer& out)
    {
        Writer blocks;
        if (EmitBlocks(0, static_cast<uint32_t>(Clauses.size()), static_cast<uint32_t>(Clauses.size()), true, blocks)) {
            out.Text += blocks.Text;
            HasFlow = false;
            R.Structured = true;
            return;
        }
        std::vector<uint32_t> loops;
        // a jump back outside a loop: the blocks again from the top until pc leaves them (as the mac's
        // while and switch). each block still runs only at its own pc, so one pass takes the flow forward
        bool jumpsBack = false;
        for (uint32_t i = 0; i < Clauses.size(); i++)
            jumpsBack |= HasFlow && Clauses[i].Opcode == 11 && (Clauses[i].W0 & 0x1fff) <= i;
        if (jumpsBack)
            out.Line("    for (int flow = 0; flow < 64 && pc >= 0 && pc < %u; flow++) {", unsigned(Clauses.size()));
        for (uint32_t i = 0; i < Clauses.size(); i++) {
            const Cf& cf = Clauses[i];
            if (!HasFlow) {
                switch (cf.Opcode) {
                case 1: case 2: EmitClause(cf, out); break;
                case 3: case 4: case 5: case 6: case 13: case 14: EmitClauseFlow(cf, i, out); break;
                default: break;
                }
                if (cf.Opcode == 2)
                    break;
                continue;
            }
            if (cf.Opcode == 7) {
                // the loop constant gives the passes, the first address and its step
                const uint32_t loop = LoopConstant();
                loops.push_back(i);
                out.Line("    if (pc == %u) for (int pass%u = 0; pass%u < %u; pass%u++) { aL = %u + pass%u * %u; pc = %u;", unsigned(i), unsigned(i),
                         unsigned(i), unsigned(loop & 0xff), unsigned(i), unsigned(loop >> 8 & 0xff), unsigned(i), unsigned(loop >> 16 & 0xff),
                         unsigned(i + 1));
                continue;
            }
            if (cf.Opcode == 8) {
                if (loops.empty()) {
                    R.Unsupported = true;
                    continue;
                }
                const bool leaves = cf.W0 >> 21 & 1;
                out.Line("    if (pc != %u) break; pc = %u;%s }", unsigned(i), unsigned(i + 1), !leaves ? "" : cf.W1 >> 10 & 1 ? " if (p0 > 0.5) break;" : " if (p0 < 0.5) break;");
                loops.pop_back();
                continue;
            }
            // calls and returns (jumps back outside a loop go round the outer loop above)
            if (cf.Opcode == 9 || cf.Opcode == 10)
                R.Unsupported = true;
            out.Line("    if (pc == %u) {", unsigned(i));
            EmitClauseFlow(cf, i, out);
            out.Line("    if (pc == %u) pc = %u; }", unsigned(i), unsigned(i + 1));
            if (cf.Opcode == 2 && loops.empty() && !jumpsBack)
                break;
        }
        for (size_t i = 0; i < loops.size(); i++)
            out.Line("    }");
        if (jumpsBack)
            out.Line("    }");
    }

    static std::string Fill(const std::string& value, size_t count)
    {
        if (count == 1)
            return value;
        std::string text = "float" + std::to_string(count) + "(" + value;
        for (size_t i = 1; i < count; i++)
            text += ", " + value;
        return text + ")";
    }

    // one value in all four components
    static std::string Splat(const std::string& value) { return "(" + value + ").xxxx"; }

    std::string BoolTest(uint32_t bit, uint32_t condition)
    {
        Bools.insert(bit);
        if (V.BoolValues)
            return (V.BoolValues[bit >> 5 & 7] >> (bit & 31) & 1) == condition ? "true" : "false";
        return "b" + std::to_string(bit) + (condition ? " > 0.5" : " < 0.5");
    }

    // what the code names: its temporaries, literals and constants
    void FindUses(const std::string& code)
    {
        if (code.find("rRelative") != std::string::npos)
            R.Unsupported = true;
        for (size_t i = 0; i + 1 < code.size(); i++) {
            if (i > 0 && (std::isalnum(static_cast<unsigned char>(code[i - 1])) || code[i - 1] == '_' || code[i - 1] == '.'))
                continue;
            const bool number = std::isdigit(static_cast<unsigned char>(code[i + 1]));
            const uint32_t value = number ? uint32_t(std::atoi(code.c_str() + i + 1)) : 0;
            if (code[i] == 'r' && number)
                Temps.insert(value);
            else if (code[i] == 'l' && number)
                LiteralsUsed.insert(value);
            else if (code[i] == 'c' && code[i + 1] == '[')
            {
                // a relative read ("c[address + 22]"): a pixel shader's reach a few lights past its base (
                // the whole 256 made each draw copy 4 kb and overran vitaGL's frame pool), a vertex shader's all of them
                uint32_t reach = uint32_t(std::atoi(code.c_str() + i + 2)) + 1;
                if (code[i + 2] == 'a') {
                    const size_t plus = code.find(" + ", i);
                    reach = S.Pixel && plus != std::string::npos ? std::min(256u, uint32_t(std::atoi(code.c_str() + plus + 3)) + 64) : 256u;
                }
                R.Constants = std::max(R.Constants, reach);
            }
        }
    }

    // the registers each instance gives (CgVariant) read from inputs instead of the constants: instV<reg> in a vertex shader,
    // instP<reg> in a pixel shader
    void Instance(std::string* text)
    {
        const uint32_t count = S.Pixel ? V.PixelInstanced : V.VertexInstanced;
        const uint16_t* regs = S.Pixel ? V.PixelRegisters : V.VertexRegisters;
        for (uint32_t k = 0; k < count; k++) {
            const std::string from = "c[" + std::to_string(regs[k]) + "]", to = (S.Pixel ? "instP" : "instV") + std::to_string(regs[k]);
            for (size_t i = text->find(from); i != std::string::npos; i = text->find(from, i + to.size())) {
                if (i > 0 && (std::isalnum(static_cast<unsigned char>((*text)[i - 1])) || (*text)[i - 1] == '_' || (*text)[i - 1] == '.')) {
                    i++;
                    continue;
                }
                text->replace(i, from.size(), to);
            }
        }
    }

    // the constants read by fixed register only become one dense array (vitaGL copies a program's whole uniform block into
    // its per-frame pool on each change, so c[158] for a dozen registers cost 2.5 KB a draw)
    void PackConstants(std::string* text)
    {
        auto isConstant = [&](size_t i) {
            return text->compare(i, 2, "c[") == 0 && (i == 0 || !(std::isalnum(static_cast<unsigned char>((*text)[i - 1])) || (*text)[i - 1] == '_' || (*text)[i - 1] == '.'));
        };
        std::set<uint32_t> used;
        for (size_t i = text->find("c["); i != std::string::npos; i = text->find("c[", i + 2)) {
            if (!isConstant(i))
                continue;
            if (!std::isdigit(static_cast<unsigned char>((*text)[i + 2])))
                return;
            used.insert(uint32_t(std::atoi(text->c_str() + i + 2)));
        }
        if (used.empty())
            return;
        std::map<uint32_t, uint32_t> slot;
        for (uint32_t reg : used) {
            slot[reg] = uint32_t(R.ConstantMap.size());
            R.ConstantMap.push_back(uint16_t(reg));
        }
        std::string out;
        out.reserve(text->size());
        size_t from = 0;
        for (size_t i = text->find("c["); i != std::string::npos; i = text->find("c[", i + 2)) {
            if (!isConstant(i))
                continue;
            const size_t end = text->find(']', i);
            out.append(*text, from, i - from);
            out += "c[" + std::to_string(slot[uint32_t(std::atoi(text->c_str() + i + 2))]) + "]";
            from = end + 1;
        }
        out.append(*text, from, std::string::npos);
        *text = std::move(out);
        R.Constants = uint32_t(R.ConstantMap.size());
    }

    void EmitUniforms(Writer& out)
    {
        // each stage's constants under a name of their own: a program's stages share their uniforms' names
        out.Line("#define c %s", S.Pixel ? "pixelConstants" : "vertexConstants");
        if (R.Constants)
            out.Line("uniform float4 c[%u];", unsigned(R.Constants));
        // (the pixel registers a vertex shader works the straight reads' coordinates out with)
        if (!S.Pixel && V.Links && !V.Links->empty() && V.Borrowed && !V.Borrowed->empty())
            out.Line("uniform float4 pk[%u];", unsigned(V.Borrowed->size()));
        for (uint32_t bit : Bools)
            if (!V.BoolValues)
                out.Line("uniform float b%u;", unsigned(bit));
        for (uint32_t i = 0; i < 20; i++) {
            if (R.Textures >> i & 1)
                out.Line("uniform %s t%u : TEXUNIT%u;", R.Cubes >> i & 1 ? "samplerCUBE" : "sampler2D", unsigned(i), unsigned(S.Pixel ? i : i & 15));
            if (R.Sizes >> i & 1)
                out.Line("uniform float4 ts%u;", unsigned(i));
            if (R.Views >> i & 1)
                out.Line("uniform float4 tv%u;", unsigned(i));
        }
        if (R.Volumes) {
            out.Line("float4 VolumeAt(sampler2D t, float3 at, float4 size)");
            out.Line("{");
            out.Line("    if (at.y < 0.0 || at.y > 1.0) at.y = frac(at.y);");
            out.Line("    if (at.z < 0.0 || at.z > 1.0) at.z = frac(at.z);");
            out.Line("    float z = clamp(at.z * size.z - 0.5, 0.0, size.z - 1.0);");
            out.Line("    float k = floor(z);");
            out.Line("    float y = clamp(at.y * size.y, 0.5, size.y - 0.5);");
            out.Line("    float rows = size.y * size.z;");
            out.Line("    float4 near = tex2Dlod(t, float4(at.x, (y + k * size.y) / rows, 0.0, 0.0));");
            out.Line("    float4 far = tex2Dlod(t, float4(at.x, (y + min(k + 1.0, size.z - 1.0) * size.y) / rows, 0.0, 0.0));");
            out.Line("    return lerp(near, far, z - k);");
            out.Line("}");
        }
        if (S.Pixel && V.AlphaFunc != 7)
            out.Line("uniform float u_alpha;");
        if (S.Pixel && V.ColorScale)
            out.Line("uniform float u_scale;");
        if (S.Pixel && V.BlendConstant)
            out.Line("uniform float4 u_blendScale; uniform float4 u_blendAdd;");
        // x: 1 for d3d's pixel centres, 0 with the half pixel offset; y: 1 or -1, for targets drawn upside down; zw: 2 over the viewport's size
        if (!S.Pixel)
            out.Line("uniform float4 u_place;");
        if (!S.Pixel && V.DepthBias)
            out.Line("uniform float u_bias;");
        if (!S.Pixel && V.ClipPlanes && !V.ScreenSpace)
            out.Line("uniform float4 u_clip[6];");
    }

    void EmitLocals(Writer& out)
    {
        for (uint32_t index : LiteralsUsed) {
            const float* v = &S.Literals[0].Values[index * 4];
            out.Line("    const float4 l%u = float4(%s, %s, %s, %s);", unsigned(index), FloatLiteral(v[0]).c_str(), FloatLiteral(v[1]).c_str(),
                     FloatLiteral(v[2]).c_str(), FloatLiteral(v[3]).c_str());
        }
        for (uint32_t index : Temps) {
            out.Line("    float4 r%u = float4(0.0, 0.0, 0.0, 0.0);", unsigned(index));
        }
        // (a shader that does not use it keeps its old text, and what was compiled of it)
        out.Line("    %s int address = 0; int aL = 0; float ps = 0.0; float lod = 0.0; float3 cubeDirection = float3(0.0, 0.0, 1.0);",
                 UsesPredicate ? "float p0 = 0.0;" : "bool p0 = false;");
        out.Line("    float4 unusedExport = float4(0.0, 0.0, 0.0, 0.0);");
        if (HasFlow)
            out.Line("    int pc = 0;");
    }

    // the gpu fetches a texture ahead of the pixel shader when the coordinate is an interpolator as it comes, and inside the
    // shader, waiting for it, when the shader works the coordinate out: the materials' tiling (a coordinate times a fixed
    // number) and the second pair of an interpolator made most reads of the second kind. here a read whose coordinate is, in
    // each of its two numbers, a number of one interpolator times and plus fixed values (the shader's own numbers and its
    // constant registers, which the vertex shader is lent as pk: R.Borrowed), gets an interpolator of its own that the vertex
    // shader fills with exactly that (R.Links: a semantic the shader leaves free, and the value with s<slot> for the
    // interpolator). only the straight run of instructions before the first test is looked at.
    struct FKnown {
        int Kind = 0; // 0 unknown, 1 a fixed value B, 2 an interpolator's number times K plus B
        uint32_t Slot = 0, Part = 0;
        // as cg: numbers and pixel registers (pc[<register>].<part>). an empty K is 1, an empty B is 0
        std::string K, B;
    };
    static FKnown Times(const FKnown& a, const FKnown& b)
    {
        if (a.Kind == 1 && b.Kind == 1)
            return {1, 0, 0, {}, "(" + a.B + " * " + b.B + ")"};
        if (a.Kind == 2 && b.Kind == 1)
            return {2, a.Slot, a.Part, a.K.empty() ? b.B : "(" + a.K + " * " + b.B + ")", a.B.empty() ? std::string() : "(" + a.B + " * " + b.B + ")"};
        if (a.Kind == 1 && b.Kind == 2)
            return Times(b, a);
        return {};
    }
    static FKnown Plus(const FKnown& a, const FKnown& b)
    {
        if (a.Kind == 1 && b.Kind == 1)
            return {1, 0, 0, {}, "(" + a.B + " + " + b.B + ")"};
        if (a.Kind == 2 && b.Kind == 1)
            return {2, a.Slot, a.Part, a.K, a.B.empty() ? b.B : "(" + a.B + " + " + b.B + ")"};
        if (a.Kind == 1 && b.Kind == 2)
            return Plus(b, a);
        if (a.Kind == 2 && b.Kind == 2 && a.Slot == b.Slot && a.Part == b.Part) {
            const auto one = [](const std::string& k) { return k.empty() ? std::string("1.0") : k; };
            const std::string rest = a.B.empty() ? b.B : b.B.empty() ? a.B : "(" + a.B + " + " + b.B + ")";
            return {2, a.Slot, a.Part, "(" + one(a.K) + " + " + one(b.K) + ")", rest};
        }
        return {};
    }
    void StraightReads(std::string* text)
    {
        std::map<std::string, std::array<FKnown, 4>> known;
        uint32_t taken = 0;
        for (const ShaderSemantic& semantic : S.Semantics) {
            const uint32_t slot = SemanticSlot(semantic.Usage, semantic.UsageIndex);
            if (!InterpolatorSemantic(slot))
                continue;
            taken |= 1u << slot;
            // (a colour is no coordinate: it comes in fewer bits)
            if (slot == 9)
                continue;
            std::array<FKnown, 4>& value = known["r" + std::to_string(semantic.Register)];
            for (uint32_t i = 0; i < 4; i++)
                value[i] = {2, slot, i, {}, {}};
        }
        for (uint32_t k = 0; k < V.PixelInstanced; k++)
            taken |= 1u << V.PixelSlots[k];
        std::vector<uint32_t> spare;
        for (const uint32_t slot : {8u, 19u, 7u, 6u, 5u, 4u, 3u, 2u, 1u, 0u})
            if (!(taken >> slot & 1))
                spare.push_back(slot);
        static const char letters[] = "xyzw";
        static const auto partOf = [](char c) { return c == 'x' ? 0u : c == 'y' ? 1u : c == 'z' ? 2u : 3u; };
        // a source as the emitter writes it: a register, a literal or a constant register with four letters. false for
        // anything else
        const auto source = [&](const std::string& word, std::array<FKnown, 4>& out) {
            static const std::regex form(R"(^(?:([rl])(\d+)|c\[(\d+)\])\.([xyzw]{4})$)");
            std::smatch match;
            if (!std::regex_match(word, match, form))
                return false;
            const std::string parts = match[4];
            if (match[3].matched) {
                for (uint32_t i = 0; i < 4; i++)
                    out[i] = {1, 0, 0, {}, "pc[" + match[3].str() + "]." + parts[i]};
                return true;
            }
            if (match[1] == "l") {
                const size_t index = size_t(std::atoi(match[2].str().c_str()));
                if (S.Literals.empty() || index * 4 + 3 >= S.Literals[0].Values.size())
                    return false;
                for (uint32_t i = 0; i < 4; i++)
                    out[i] = {1, 0, 0, {}, FloatLiteral(S.Literals[0].Values[index * 4 + partOf(parts[i])])};
                return true;
            }
            const auto found = known.find("r" + match[2].str());
            for (uint32_t i = 0; i < 4; i++)
                out[i] = found == known.end() ? FKnown() : found->second[partOf(parts[i])];
            return true;
        };
        static const std::string word = R"((?:[rl]\d+|c\[\d+\])\.[xyzw]{4})";
        static const std::regex vector("^        float4 v = (" + word + ")(?: ([*+]) (" + word + "))?(?: \\+ (" + word + "))?;$");
        static const std::regex store(R"(^        (r\d+)\.([xyzw]{1,4}) = v\.([xyzw]{1,4});$)");
        static const std::regex write(R"(^\s*(r\d+)(?:\.([xyzw]{1,4}))? = )");
        static const std::regex read(R"(^(        float4 f = tex2D\((t\d+), )\((r\d+)\.([xyzw])([xyzw])[xyzw]?\)\.xy(\);)$)");
        std::array<FKnown, 4> v{};
        std::string out;
        out.reserve(text->size());
        bool straight = true; // still in the run before the first test
        for (size_t at = 0; at < text->size();) {
            const size_t end = std::min(text->find('\n', at), text->size());
            std::string line = text->substr(at, end - at);
            at = end + 1;
            if (straight && (line.find("if (") != std::string::npos || line.find("for (") != std::string::npos || line.find("while (") != std::string::npos ||
                             line.find("pc = ") != std::string::npos || line.find("discard") != std::string::npos))
                straight = false;
            std::smatch match;
            if (!straight) {
            } else if (std::regex_match(line, match, vector)) {
                std::array<FKnown, 4> a{}, b{}, c{};
                v = {};
                if (source(match[1], a)) {
                    v = a;
                    if (match[2].matched && source(match[3], b))
                        for (uint32_t i = 0; i < 4; i++)
                            v[i] = match[2] == "*" ? Times(a[i], b[i]) : Plus(a[i], b[i]);
                    else if (match[2].matched)
                        v = {};
                    if (match[4].matched) {
                        const bool good = source(match[4], c);
                        for (uint32_t i = 0; i < 4; i++)
                            v[i] = good ? Plus(v[i], c[i]) : FKnown();
                    }
                }
            } else if (line.compare(0, 19, "        float4 v = ") == 0) {
                v = {};
            } else if (std::regex_match(line, match, store)) {
                const std::string to = match[2], from = match[3];
                std::array<FKnown, 4>& value = known[match[1]];
                for (size_t i = 0; i < to.size() && i < from.size(); i++)
                    value[partOf(to[i])] = v[partOf(from[i])];
            } else if (std::regex_match(line, match, read)) {
                const auto found = known.find(match[3]);
                const FKnown a = found == known.end() ? FKnown() : found->second[partOf(match[4].str()[0])];
                const FKnown b = found == known.end() ? FKnown() : found->second[partOf(match[5].str()[0])];
                const bool asItCame = a.Kind == 2 && b.Kind == 2 && a.Part == 0 && b.Part == 1 && a.K.empty() && b.K.empty() && a.B.empty() && b.B.empty();
                // (a value that grew over many instructions is left to the pixel shader)
                const bool plain = a.K.size() + a.B.size() + b.K.size() + b.B.size() < 200;
                if (a.Kind == 2 && b.Kind == 2 && a.Slot == b.Slot && !asItCame && plain) {
                    std::string value = "s" + std::to_string(a.Slot) + "." + letters[a.Part] + letters[b.Part];
                    if (!a.K.empty() || !b.K.empty())
                        value += " * float2(" + (a.K.empty() ? std::string("1.0") : a.K) + ", " + (b.K.empty() ? std::string("1.0") : b.K) + ")";
                    if (!a.B.empty() || !b.B.empty())
                        value += " + float2(" + (a.B.empty() ? std::string("0.0") : a.B) + ", " + (b.B.empty() ? std::string("0.0") : b.B) + ")";
                    // the pixel registers it reads are lent to the vertex shader (its pk, R.Borrowed)
                    std::vector<uint16_t> lent = R.Borrowed;
                    for (size_t reg = value.find("pc["); reg != std::string::npos; reg = value.find("pc[")) {
                        const size_t close = value.find(']', reg);
                        const uint16_t number = uint16_t(std::atoi(value.c_str() + reg + 3));
                        size_t place = 0;
                        while (place < lent.size() && lent[place] != number)
                            place++;
                        if (place == lent.size())
                            lent.push_back(number);
                        value.replace(reg, close + 1 - reg, "pk[" + std::to_string(place) + "]");
                    }
                    size_t link = 0;
                    while (link < R.Links.size() && R.Links[link].Value != value)
                        link++;
                    if (link == R.Links.size() && link < spare.size() && link < V.MostLinks && lent.size() <= (V.LendsRegisters ? 16u : 0u))
                        R.Links.push_back({InterpolatorSemantic(spare[link]), value});
                    if (link < R.Links.size()) {
                        if (V.LendsRegisters)
                            R.Borrowed = lent;
                        line = match[1].str() + "sl" + std::to_string(link) + match[6].str();
                    }
                }
            } else if (std::regex_search(line, match, write)) {
                // (written some other way: what it holds is not known any more)
                std::array<FKnown, 4>& value = known[match[1]];
                const std::string parts = match[2].matched ? match[2].str() : std::string("xyzw");
                for (const char part : parts)
                    value[partOf(part)] = {};
            }
            out += line;
            if (end < text->size())
                out += '\n';
        }
        text->swap(out);
    }

    void EmitPixel(Writer& out, const std::string& code)
    {
        std::string inputs, copies;
        for (size_t i = 0; i < R.Links.size(); i++)
            inputs += "    float2 sl" + std::to_string(i) + " : " + R.Links[i].Type + ",\n";
        for (const ShaderSemantic& semantic : S.Semantics) {
            const uint32_t slot = SemanticSlot(semantic.Usage, semantic.UsageIndex);
            const char* name = InterpolatorSemantic(slot);
            if (!name || !Temps.count(semantic.Register))
                continue;
            if (!(R.Interpolators >> slot & 1)) {
                R.Interpolators |= 1u << slot;
                inputs += "    float4 v" + std::to_string(slot) + " : " + name + ",\n";
            }
            copies += "    r" + std::to_string(semantic.Register) + " = v" + std::to_string(slot) + ";\n";
        }
        for (uint32_t k = 0; k < V.PixelInstanced; k++)
            inputs += "    float4 instP" + std::to_string(V.PixelRegisters[k]) + " : " + InterpolatorSemantic(V.PixelSlots[k]) + ",\n";
        // the pixel's position (whole pixels, as d3d9's vpos) in the register after the inputs. not with floor: the compiler folds
        // abs(floor(x)) + c, which reads of it are, into c - floor(x), and every pixel then read one texel of the shadow mask
        if (S.ParamGen && Temps.count(uint32_t(S.Semantics.size()))) {
            inputs += "    float4 windowPosition : WPOS,\n";
            // (a picture drawn smaller: its pixels scaled back to the game's)
            if (V.ViewTarget)
                inputs += "    uniform float4 u_viewInv,\n";
            copies += "    r" + std::to_string(S.Semantics.size()) + (V.ViewTarget ? " = float4(windowPosition.xy * u_viewInv.xy - 0.5, 0.0, 0.0);\n"
                                                                                                   : " = float4(windowPosition.xy - 0.5, 0.0, 0.0);\n");
        }
        out.Text += "void main(\n" + inputs;
        if (WritesDepth)
            out.Line("    float out outDepth : DEPTH,");
        out.Line("    float4 out outColor : COLOR)");
        out.Line("{");
        EmitLocals(out);
        out.Line("    float4 color = float4(0.0, 0.0, 0.0, 0.0); float4 pixelDepth = float4(0.0, 0.0, 0.0, 0.0);");
        out.Text += copies;
        out.Text += code;
        static const char* const fails[] = {"true", "color.a >= u_alpha", "color.a != u_alpha", "color.a > u_alpha",
                                            "color.a <= u_alpha", "color.a == u_alpha", "color.a < u_alpha"};
        if (V.AlphaFunc < 7)
            out.Line("    if (%s) discard;", fails[V.AlphaFunc]);
        if (V.ColorMin != V.ColorMax) {
            // (max gives its other side for a NaN: the console writes 0 for one)
            if (V.ColorScale && V.Curve == CurveNone)
                out.Line("    color = color * u_scale;");
            out.Line("    color = min(max(color, %.4f), %.4f);", double(V.ColorMin), double(V.ColorMax));
            out.Line("    outColor = color;");
        } else {
            out.Line("    outColor = color%s;", V.ColorScale && V.Curve == CurveNone ? " * u_scale" : "");
        }
        // after the clamp: the console blends the value its target holds
        if (V.BlendConstant)
            out.Line("    outColor = outColor * u_blendScale + u_blendAdd;");
        if (WritesDepth)
            out.Line("    outDepth = pixelDepth.x;");
        out.Line("}");
    }

    void EmitVertex(Writer& out, const std::string& code)
    {
        std::string inputs, outputs, copies;
        for (uint32_t slot = 0; slot < SemanticSlots; slot++)
            if (R.Attributes >> slot & 1)
                inputs += "    float4 a" + std::to_string(slot) + ",\n";
        const uint32_t slots = V.Interpolators;
        for (uint32_t slot = 0; slot < SemanticSlots; slot++) {
            if (!(slots >> slot & 1))
                continue;
            outputs += "    float4 out o" + std::to_string(slot) + " : " + InterpolatorSemantic(slot) + ",\n";
            std::string value = "float4(0.0, 0.0, 0.0, 0.0)";
            for (const ShaderSemantic& semantic : S.Semantics)
                if (SemanticSlot(semantic.Usage, semantic.UsageIndex) == slot)
                    value = "e" + std::to_string(semantic.Register);
            copies += "    o" + std::to_string(slot) + " = " + value + ";\n";
        }
        // what the pixel shader reads straight (its StraightReads): each in a semantic of its own, from the interpolators'
        // values as this shader leaves them
        for (size_t i = 0; V.Links && i < V.Links->size(); i++) {
            const CgLink& link = (*V.Links)[i];
            outputs += "    float2 out ol" + std::to_string(i) + " : " + link.Type + ",\n";
            std::string value = link.Value;
            for (size_t at = value.find('s'); at != std::string::npos; at = value.find('s', at + 1)) {
                if (at + 1 >= value.size() || !std::isdigit(static_cast<unsigned char>(value[at + 1])))
                    continue;
                size_t end = at + 1;
                while (end < value.size() && std::isdigit(static_cast<unsigned char>(value[end])))
                    end++;
                const uint32_t slot = uint32_t(std::atoi(value.c_str() + at + 1));
                std::string from = "float4(0.0, 0.0, 0.0, 0.0)";
                for (const ShaderSemantic& semantic : S.Semantics)
                    if (SemanticSlot(semantic.Usage, semantic.UsageIndex) == slot)
                        from = "e" + std::to_string(semantic.Register);
                value.replace(at, end - at, from);
                at += from.size() - 1;
            }
            copies += "    ol" + std::to_string(i) + " = " + value + ";\n";
        }
        for (uint32_t k = 0; k < V.VertexInstanced; k++)
            inputs += "    float4 instV" + std::to_string(V.VertexRegisters[k]) + ",\n";
        for (uint32_t k = 0; k < V.PixelInstanced; k++) {
            const std::string reg = std::to_string(V.PixelRegisters[k]);
            inputs += "    float4 instJ" + reg + ",\n";
            outputs += "    float4 out instQ" + reg + " : " + InterpolatorSemantic(V.PixelSlots[k]) + ",\n";
            copies += "    instQ" + reg + " = instJ" + reg + ";\n";
        }
        out.Text += "void main(\n" + inputs + outputs;
        const uint32_t userClips = V.ScreenSpace ? 0u : static_cast<uint32_t>(__builtin_popcount(V.ClipPlanes & 0x3f));
        if (!V.ScreenSpace)
            out.Line("    float out outClip[%u] : CLP0,", 2u + userClips);
        out.Line("    float4 out outPosition : POSITION)");
        out.Line("{");
        EmitLocals(out);
        out.Line("    float4 position = float4(0.0, 0.0, 0.0, 1.0);");
        for (uint32_t i = 0; i < 16; i++)
            out.Line("    float4 e%u = float4(0.0, 0.0, 0.0, 0.0);", unsigned(i));
        out.Text += code;
        // with the viewport transform off the position is in pixels, measured from the top left
        if (V.ScreenSpace)
            out.Line("    position.xy = float2(position.x * u_place.z - position.w, position.w - position.y * u_place.w);");
        // d3d's pixel centres are on whole coordinates: half a pixel unless the half pixel offset state is on (u_place.x 1 or 0)
        out.Line("    position.xy += float2(u_place.z, -u_place.w) * (0.5 * u_place.x * position.w);");
        // the vita puts what is past the near or far plane on it, where the console clips it (the hair is for what is right on one)
        if (!V.ScreenSpace) {
            out.Line("    outClip[0] = position.z + position.w * 1.0e-5;");
            out.Line("    outClip[1] = position.w * 1.00001 - position.z;");
            // the console keeps what is on the plane's positive side, as the vita does
            for (uint32_t plane = 0, at = 2; plane < 6; plane++)
                if (V.ClipPlanes >> plane & 1)
                    out.Line("    outClip[%u] = dot(position, u_clip[%u]);", at++, plane);
        }
        if (V.DepthBias)
            out.Line("    position.z += u_bias * position.w;");
        // the console's depth runs from 0, gl's from -w
        out.Line("    outPosition = float4(position.x, position.y * u_place.y, position.z * 2.0 - position.w, position.w);");
        out.Text += copies;
        out.Line("}");
    }

    const ParsedShader& S;
    const CgVariant& V;
    CgResult R;
    std::vector<Cf> Clauses;
    std::set<uint32_t> Temps, Bools, LiteralsUsed;
    bool PixelInputs[SemanticSlots] = {};
    uint32_t Textures = 0;
    uint32_t ColorOutputs = 0;
    bool WritesDepth = false;
    bool HasFlow = false;
    bool HasEnd = false;
    bool UsesLod = false;
};

}

uint64_t TranslatorStamp()
{
    uint64_t hash = 0xcbf29ce484222325ull;
    for (const char* at = TRANSLATOR_HASH; *at; at++)
        hash = (hash ^ static_cast<uint8_t>(*at)) * 0x100000001b3ull;
    return hash;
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

uint32_t TexturesRead(const ParsedShader& shader)
{
    const std::vector<uint32_t>& code = shader.Code;
    uint32_t read = 0, first = ~0u;
    for (uint32_t index = 0; index / 2 < first && index / 2 * 3 + 2 < code.size(); index++) {
        const uint32_t a = code[index / 2 * 3], b = code[index / 2 * 3 + 1], c = code[index / 2 * 3 + 2];
        const uint32_t w0 = index & 1 ? b >> 16 | c << 16 : a, w1 = index & 1 ? c >> 16 : b & 0xffff;
        const uint32_t op = w1 >> 12;
        if (!(op >= 1 && op <= 6) && op != 13 && op != 14)
            continue;
        const uint32_t address = w0 & 0xfff, count = w0 >> 12 & 7, sequence = w0 >> 16 & 0xfff;
        if (!count)
            continue;
        first = std::min(first, address);
        for (uint32_t k = 0; k < count; k++) {
            const size_t at = size_t(address + k) * 3;
            if (!(sequence >> (k * 2) & 1) || at >= code.size())
                continue;
            // the fetches that name a texture: tfetch, the border colour, the level, and the weights
            const uint32_t fetch = code[at] & 0x1f;
            if (fetch == 1 || fetch == 16 || fetch == 17 || fetch == 19)
                read |= 1u << (code[at] >> 20 & 0x1f);
        }
    }
    return read;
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
        // (the table can name more than the shader writes: the count of its parameters says how many)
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

// a vertex program that branches on a vertex's own values around reads of constants by a number (the skinned meshes: "if this
// bone's weight is not 0, add its matrix") is compiled to run one vertex at a time. a bone with a weight of 0 adds nothing
// whether it is skipped or not, so those tests are taken as passed: the branches left test constants only, and the program
// runs as every other. a register counts as the weights when nothing but a vertex attribute is ever written to it.
// EDAY_BRANCHY_BONES: left as it was
void TakeWeightsAsSet(std::string& source)
{
    std::vector<std::string> lines;
    for (size_t at = 0; at < source.size();) {
        size_t end = source.find('\n', at);
        if (end == std::string::npos)
            end = source.size();
        lines.push_back(source.substr(at, end - at));
        at = end + 1;
    }
    // a register's name at the start of a line of the form "        rN.mask = value;", empty for any other line
    const auto written = [](const std::string& line) -> std::string {
        const size_t first = line.find_first_not_of(' ');
        if (first == std::string::npos || line[first] != 'r')
            return {};
        size_t at = first + 1;
        while (at < line.size() && std::isdigit(static_cast<unsigned char>(line[at])))
            at++;
        if (at == first + 1 || at >= line.size() || line[at] != '.' || line.find(" = ", at) == std::string::npos)
            return {};
        return line.substr(first, at - first);
    };
    // (up to the line in hand: the register is used for other things once the bones are done)
    std::map<std::string, std::pair<unsigned, unsigned>> counts; // writes so far, and those of them from an attribute
    bool fromAttribute = false, changed = false;
    for (std::string& line : lines) {
        const size_t first = line.find_first_not_of(' ');
        if (first == std::string::npos)
            continue;
        if (line.compare(first, 11, "float4 f = ") == 0) {
            fromAttribute = line.compare(first + 11, 1, "a") == 0 || line.compare(first + 11, 8, "float4(a") == 0;
            continue;
        }
        if (line[first] == '}' || line[first] == '{')
            fromAttribute = false;
        const std::string name = written(line);
        if (!name.empty()) {
            counts[name].first++;
            counts[name].second += fromAttribute && line.find(" = f.") != std::string::npos;
            continue;
        }
        const bool test = line.compare(first, 15, "p0 = saturate((") == 0;
        const bool step = line.compare(first, 28, "float s = (0.0) * saturate((") == 0;
        if (!test && !step)
            continue;
        const size_t from = first + (test ? 15 : 28), dot = line.find('.', from);
        if (dot == std::string::npos)
            continue;
        const auto found = counts.find(line.substr(from, dot - from));
        if (found == counts.end() || !found->second.first || found->second.first != found->second.second)
            continue;
        // (the test's other form, with abs, is of a constant)
        if (line.compare(dot + 2, 8, ") * BIG)") != 0)
            continue;
        line = line.substr(0, first) + (test ? "p0 = 1.0;" : "float s = 0.0;");
        changed = true;
    }
    if (!changed)
        return;
    const bool ended = !source.empty() && source.back() == '\n';
    source.clear();
    for (const std::string& line : lines)
        source += line + "\n";
    if (!ended && !source.empty())
        source.pop_back();
}

// with the bones gone every register left is read by its own number: they become one dense array (Translator::PackConstants came
// before that, and the registers behind the bones kept over 200 unread ones in every draw). not when one is still read by a count.
// EDAY_LONG_BONES=1: as many as the console has, a shader pack is made with it or without
void PackAfterBones(CgResult& result)
{
    static const bool keepsAll = std::getenv("EDAY_LONG_BONES") != nullptr;
    const std::string declared = "uniform float4 c[" + std::to_string(result.Constants) + "];";
    std::string& source = result.Source;
    const size_t line = source.find(declared);
    if (keepsAll || line == std::string::npos || !result.ConstantMap.empty())
        return;
    const size_t body = line + declared.size();
    const auto next = [&source](size_t from) {
        size_t at = source.find("c[", from);
        while (at != std::string::npos && (std::isalnum(static_cast<unsigned char>(source[at - 1])) || source[at - 1] == '_' || source[at - 1] == '.'))
            at = source.find("c[", at + 2);
        return at;
    };
    std::map<uint32_t, uint32_t> slots;
    for (size_t at = next(body); at != std::string::npos; at = next(at + 2)) {
        char* end = nullptr;
        const uint32_t reg = uint32_t(std::strtoul(source.c_str() + at + 2, &end, 10));
        if (end == source.c_str() + at + 2 || *end != ']')
            return;
        slots[reg] = 0;
    }
    if (slots.empty() || slots.size() >= result.Constants)
        return;
    for (auto& [reg, slot] : slots) {
        slot = uint32_t(result.ConstantMap.size());
        result.ConstantMap.push_back(uint16_t(reg));
    }
    result.Constants = uint32_t(slots.size());
    std::string out = source.substr(0, line) + "uniform float4 c[" + std::to_string(result.Constants) + "];";
    size_t from = body;
    for (size_t at = next(body); at != std::string::npos; at = next(at + 2)) {
        out.append(source, from, at - from);
        out += "c[" + std::to_string(slots[uint32_t(std::strtoul(source.c_str() + at + 2, nullptr, 10))]) + "]";
        from = source.find(']', at) + 1;
    }
    out.append(source, from, std::string::npos);
    source.swap(out);
}

// a skinned vertex shader for vertices the cpu has skinned already: each bone's three registers read as the rows of a matrix that
// moves nothing (1 0 0 0, 0 1 0 0, 0 0 1 0). the sums over the bones then come to the vertex itself whatever its weights are (they
// add up to one), the compiler takes the matrix work out, and the constants end before the bones. the registers of a bone follow
// each other from the lowest one read by a bone's number
void TakeBonesAsDone(CgResult& result)
{
    static const char* const rows[3] = {"float4(1.0, 0.0, 0.0, 0.0)", "float4(0.0, 1.0, 0.0, 0.0)", "float4(0.0, 0.0, 1.0, 0.0)"};
    static const std::string read = "c[address + ";
    std::string& source = result.Source;
    uint32_t first = UINT32_MAX;
    for (size_t at = source.find(read); at != std::string::npos; at = source.find(read, at + 1))
        first = std::min(first, uint32_t(std::strtoul(source.c_str() + at + read.size(), nullptr, 10)));
    if (first == UINT32_MAX)
        return;
    std::string out;
    out.reserve(source.size());
    size_t from = 0;
    for (size_t at = source.find(read); at != std::string::npos; at = source.find(read, from)) {
        const size_t close = source.find(']', at);
        if (close == std::string::npos)
            break;
        out.append(source, from, at - from);
        out += rows[(uint32_t(std::strtoul(source.c_str() + at + read.size(), nullptr, 10)) - first) % 3];
        from = close + 1;
    }
    out.append(source, from, std::string::npos);
    source.swap(out);
    PackAfterBones(result);
}

CgResult TranslateToCg(const ParsedShader& shader, const CgVariant& variant)
{
    CgResult result = Translator(shader, variant).Run();
    static const bool branchy = std::getenv("EDAY_BRANCHY_BONES") != nullptr;
    if (!branchy && !result.Unsupported && result.Source.find("c[address") != std::string::npos && result.Source.find("vertexConstants") != std::string::npos)
        TakeWeightsAsSet(result.Source);
    if (variant.PreSkinned && !result.Unsupported)
        TakeBonesAsDone(result);
    return result;
}

ConstantBlend ResolveConstantBlend(uint32_t src, uint32_t dest, uint32_t srcAlpha, uint32_t destAlpha, uint32_t op, uint32_t opAlpha,
                                   const float* factor)
{
    ConstantBlend out;
    out.Src = src;
    out.Dest = dest;
    out.SrcAlpha = srcAlpha;
    out.DestAlpha = destAlpha;
    // a constant factor's value for channel c (3 for alpha): 14 and 15 and the alpha channel take the factor's alpha
    const auto value = [factor](uint32_t blend, uint32_t c) {
        const float k = blend >= 14 ? factor[3] : factor[c];
        return blend & 1 ? 1.f - k : k;
    };
    // a constant factor that is 0 or 1 in all its channels is left to the gpu's zero or one, so most programs keep their text
    const auto constant = [&value](uint32_t blend, bool forAlpha) {
        if (blend < 12 || blend > 15)
            return false;
        const float k = value(blend, forAlpha ? 3 : 0);
        if (k != 0.f && k != 1.f)
            return true;
        return !forAlpha && (value(blend, 1) != k || value(blend, 2) != k);
    };
    const auto minMax = [](uint32_t blendOp) { return blendOp == 2 || blendOp == 3; };
    // which source channels the factors left read: colour factors 4 and 5 read its rgb, 6, 7 and 16 its alpha; alpha factors
    // 4 to 7 read its alpha
    const auto readsRgb = [](uint32_t blend) { return blend == 4 || blend == 5; };
    const auto readsAlpha = [](uint32_t blend) { return blend >= 6 && blend <= 7; };

    bool rgb = false, alpha = false;
    if (!minMax(op)) {
        if (constant(src, false) && !readsRgb(dest)) {
            for (uint32_t c = 0; c < 3; c++)
                out.Scale[c] = value(src, c);
            out.Src = 1;
            rgb = true;
        } else if (constant(dest, false) && src == 0) {
            for (uint32_t c = 0; c < 3; c++) {
                out.Scale[c] = 0.f;
                out.Add[c] = value(dest, c);
            }
            out.Dest = 4;
            rgb = true;
        }
    }
    if (!minMax(opAlpha)) {
        // the source alpha must stay as it is for the colour factors that read it
        const bool colorReads = !minMax(op) && (readsAlpha(out.Src) || readsAlpha(out.Dest) || out.Src == 16 || out.Dest == 16);
        if (constant(srcAlpha, true) && !colorReads && !readsRgb(destAlpha) && !readsAlpha(destAlpha)) {
            out.Scale[3] = value(srcAlpha, 3);
            out.SrcAlpha = 1;
            alpha = true;
        } else if (constant(destAlpha, true) && srcAlpha == 0 && !colorReads) {
            out.Scale[3] = 0.f;
            out.Add[3] = value(destAlpha, 3);
            out.DestAlpha = 6;
            alpha = true;
        }
    }
    out.Shader = rgb || alpha;
    return out;
}

}
