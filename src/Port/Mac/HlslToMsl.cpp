#include "HlslToMsl.h"

#include "XenosShader.h"

#include <cstdio>
#include <regex>
#include <vector>

namespace port {

namespace {

struct Parameter {
    bool Output;
    std::string Type, Name, Semantic;
};

uint32_t UsageOf(const std::string& semantic, uint32_t* index)
{
    std::string name = semantic;
    *index = 0;
    if (!name.empty() && std::isdigit(static_cast<unsigned char>(name.back()))) {
        *index = uint32_t(name.back() - '0');
        name.pop_back();
    }
    if (name == "POSITION")
        return 0;
    if (name == "COLOR")
        return 10;
    if (name == "TEXCOORD")
        return 5;
    return 0xffffffff;
}

// float2 to a float4 and back: what's written to an interpolator is widened
std::string Widen(const std::string& type, const std::string& value)
{
    if (type == "float4")
        return value;
    if (type == "float3")
        return "float4(" + value + ", 0.0)";
    if (type == "float2")
        return "float4(" + value + ", 0.0, 0.0)";
    return "float4(" + value + ", 0.0, 0.0, 0.0)";
}

std::string Narrow(const std::string& type, const std::string& value)
{
    if (type == "float4")
        return value;
    if (type == "float3")
        return value + ".xyz";
    if (type == "float2")
        return value + ".xy";
    return value + ".x";
}

const char* const Helpers = R"(#include <metal_stdlib>
using namespace metal;
struct Tex2 { texture2d<float> T; sampler S; };
inline float4 tex2D(Tex2 t, float2 uv) { return t.T.sample(t.S, uv); }
inline float4 tex2Dlod(Tex2 t, float4 uv) { return t.T.sample(t.S, uv.xy, level(uv.w)); }
inline float4 mul(float4 v, float4x4 m) { return v * m; }
inline float4 pow(float4 v, float e) { return metal::pow(v, float4(e)); }
inline float lerp(float a, float b, float t) { return mix(a, b, t); }
inline float2 lerp(float2 a, float2 b, float t) { return mix(a, b, t); }
inline float3 lerp(float3 a, float3 b, float t) { return mix(a, b, t); }
inline float4 lerp(float4 a, float4 b, float t) { return mix(a, b, t); }
inline float4 lerp(float a, float4 b, float t) { return mix(float4(a), b, t); }
inline float4 lerp(float4 a, float b, float t) { return mix(a, float4(b), t); }
)";

struct Global {
    std::string Type, Name;
    int Count;
    int Register;
    bool Sampler;
};

// the globals a shader declares (samplers and constant registers)
std::vector<Global> ParseGlobals(const std::string& header)
{
    std::vector<Global> globals;
    static const std::regex Re(R"((float[0-9x]*|sampler)\s+(\w+)(\[(\d+)\])?\s*:\s*register\(\s*([cs])(\d+)\s*\)\s*;)");
    for (std::sregex_iterator it(header.begin(), header.end(), Re), end; it != end; ++it)
        globals.push_back({(*it)[1], (*it)[2], (*it)[4].matched ? std::stoi((*it)[4]) : 1, std::stoi((*it)[6]), (*it)[5] == "s"});
    return globals;
}

// a global as a local of the entry point, filled from its register
std::string GlobalLocal(const Global& g, std::string* arguments)
{
    const std::string reg = std::to_string(g.Register);
    if (g.Sampler) {
        *arguments += ", texture2d<float> t" + reg + " [[texture(" + reg + ")]], sampler s" + reg + " [[sampler(" + reg + ")]]";
        return "    Tex2 " + g.Name + " = {t" + reg + ", s" + reg + "};\n";
    }
    if (g.Type == "float4x4")
        return "    float4x4 " + g.Name + " = float4x4(constants[" + reg + "], constants[" + std::to_string(g.Register + 1) +
               "], constants[" + std::to_string(g.Register + 2) + "], constants[" + std::to_string(g.Register + 3) + "]);\n";
    if (g.Count > 1) {
        std::string local = "    float4 " + g.Name + "[" + std::to_string(g.Count) + "] = {";
        for (int i = 0; i < g.Count; i++)
            local += "constants[" + std::to_string(g.Register + i) + "], ";
        return local + "};\n";
    }
    return "    " + g.Type + " " + g.Name + " = " + Narrow(g.Type, "constants[" + reg + "]") + ";\n";
}

struct Field {
    std::string Type, Name, Semantic;
};

// the form with structs: "RET main(STRUCT In) : SEMANTIC" or "STRUCT main(STRUCT In)"; the body becomes a function
// given the globals, called by the entry point
bool StructMainToMsl(const std::string& text, bool pixel, std::string* out, std::string* error)
{
    static const std::regex MainRe(R"((\w+)\s+main\s*\(\s*(\w+)\s+(\w+)\s*\)\s*(:\s*(\w+))?\s*\{)");
    std::smatch main;
    if (!std::regex_search(text, main, MainRe)) {
        *error = "no main that takes a struct";
        return false;
    }
    const std::string returnType = main[1], inputType = main[2], inputName = main[3];
    const std::string returnSemantic = main[5].matched ? std::string(main[5]) : std::string();
    const size_t mainAt = size_t(main.position(0));
    const std::string header = text.substr(0, mainAt);
    const size_t bodyStart = mainAt + size_t(main.length(0));
    const size_t bodyEnd = text.rfind('}');
    if (bodyEnd == std::string::npos || bodyEnd < bodyStart) {
        *error = "no main body";
        return false;
    }
    // the structs and their fields
    std::vector<std::pair<std::string, std::vector<Field>>> structs;
    static const std::regex StructRe(R"(struct\s+(\w+)\s*\{([^}]*)\}\s*;)");
    static const std::regex FieldRe(R"((float[0-9]*)\s+(\w+)\s*:\s*(\w+)\s*;)");
    for (std::sregex_iterator it(header.begin(), header.end(), StructRe), end; it != end; ++it) {
        std::vector<Field> fields;
        const std::string body = (*it)[2];
        for (std::sregex_iterator f(body.begin(), body.end(), FieldRe); f != end; ++f)
            fields.push_back({(*f)[1], (*f)[2], (*f)[3]});
        structs.push_back({(*it)[1], fields});
    }
    auto fieldsOf = [&](const std::string& name) -> const std::vector<Field>* {
        for (const auto& s : structs)
            if (s.first == name)
                return &s.second;
        return nullptr;
    };
    const std::vector<Field>* input = fieldsOf(inputType);
    const std::vector<Field>* output = pixel ? nullptr : fieldsOf(returnType);
    if (!input || (!pixel && !output) || (pixel && returnType != "float4")) {
        *error = "main's form";
        return false;
    }
    const std::vector<Global> globals = ParseGlobals(header);

    std::string msl = Helpers;
    if (!pixel)
        msl += xenos::VertexFetchMsl();
    for (const auto& s : structs) {
        msl += "struct " + s.first + " {";
        for (const Field& f : s.second)
            msl += " " + f.Type + " " + f.Name + ";";
        msl += " };\n";
    }
    msl += "struct Interpolated {\n";
    if (!pixel)
        msl += "    float4 Position [[position, invariant]];\n    float PointSize [[point_size]];\n" + std::string(xenos::ClipOutputMsl);
    for (uint32_t i = 0; i < xenos::SemanticSlots; i++) {
        bool used = !pixel;
        for (const Field& f : *input) {
            uint32_t index;
            const uint32_t usage = UsageOf(f.Semantic, &index);
            if (pixel && usage != 0xffffffff && xenos::SemanticSlot(usage, index) == i)
                used = true;
        }
        if (used)
            msl += "    float4 V" + std::to_string(i) + " [[user(s" + std::to_string(i) + ")]];\n";
    }
    msl += "};\n";
    // the body as its own function
    std::string params = inputType + " " + inputName;
    std::string args = "input";
    for (const Global& g : globals) {
        const std::string type = g.Sampler ? "Tex2" : g.Type;
        params += ", " + type + " " + g.Name + (g.Count > 1 ? "[" + std::to_string(g.Count) + "]" : "");
        args += ", " + g.Name;
    }
    msl += "static " + returnType + " hlsl_main(" + params + ")\n{" + text.substr(bodyStart, bodyEnd - bodyStart) + "}\n";

    std::string arguments, locals;
    for (const Global& g : globals)
        locals += GlobalLocal(g, &arguments);
    std::string body = locals + "    " + inputType + " input;\n";
    for (const Field& f : *input) {
        uint32_t index;
        const uint32_t usage = UsageOf(f.Semantic, &index);
        if (usage == 0xffffffff) {
            *error = "semantic " + f.Semantic;
            return false;
        }
        const std::string slot = std::to_string(xenos::SemanticSlot(usage, index));
        const std::string value = pixel ? "in.V" + slot
                                        : "FetchAttribute(vertexId, context, " + slot + ", stream0, stream1, stream2, stream3)";
        body += "    input." + f.Name + " = " + Narrow(f.Type, value) + ";\n";
    }
    if (pixel) {
        msl += "struct PixelOut { float4 C0 [[color(0)]]; };\n";
        msl += "struct PixelContext { uint AlphaTest; uint AlphaFunc; float AlphaRef; float4 ColorScale; float4 ColorMin; float4 ColorMax; };\n";
        msl += "fragment PixelOut xenos_main(Interpolated in [[stage_in]], constant float4* constants [[buffer(0)]], constant uint* b [[buffer(1)]], constant PixelContext& pixelContext [[buffer(2)]]" + arguments + ")\n{\n";
        body += "    PixelOut o;\n    o.C0 = hlsl_main(" + args + ");\n";
        body += "    if (pixelContext.AlphaTest != 0) {\n";
        body += "        const float alpha = o.C0.a; const float ref = pixelContext.AlphaRef; bool pass;\n";
        body += "        switch (pixelContext.AlphaFunc) { case 0: pass = false; break; case 1: pass = alpha < ref; break; case 2: pass = alpha == ref; break; case 3: pass = alpha <= ref; break; case 4: pass = alpha > ref; break; case 5: pass = alpha != ref; break; case 6: pass = alpha >= ref; break; default: pass = true; break; }\n";
        body += "        if (!pass) discard_fragment();\n    }\n    return o;\n";
    } else {
        msl += "vertex Interpolated xenos_main(uint vertexId [[vertex_id]], const device uint* stream0 [[buffer(0)]], const device uint* stream1 [[buffer(1)]], const device uint* stream2 [[buffer(2)]], const device uint* stream3 [[buffer(3)]], constant float4* constants [[buffer(16)]], constant uint* b [[buffer(17)]], constant VertexContext& context [[buffer(18)]]" + arguments + ")\n{\n";
        body += "    " + returnType + " output = hlsl_main(" + args + ");\n    Interpolated result = {};\n";
        for (const Field& f : *output) {
            uint32_t index;
            const uint32_t usage = UsageOf(f.Semantic, &index);
            if (usage == 0) {
                body += "    float4 position = " + Widen(f.Type, "output." + f.Name) + ";\n";
                body += "    if (context.ScreenSpace != 0) position.xy = float2(position.x * context.WindowScale.x - position.w, position.w - position.y * context.WindowScale.y);\n";
                body += "    position.xy += context.PixelShift * position.w;\n";
                body += "    result.Position = position;\n    result.PointSize = context.PointSize;\n" + xenos::ClipDistancesMsl("result");
            } else if (usage != 0xffffffff) {
                body += "    result.V" + std::to_string(xenos::SemanticSlot(usage, index)) + " = " + Widen(f.Type, "output." + f.Name) + ";\n";
            }
        }
        body += "    return result;\n";
    }
    (void)returnSemantic;
    *out = msl + body + "}\n";
    return true;
}

}

bool HlslToMsl(const char* source, bool pixel, std::string* out, std::string* error)
{
    const std::string text = source;
    const size_t mainAt = text.find("void main(");
    if (mainAt == std::string::npos)
        return StructMainToMsl(text, pixel, out, error);
    const size_t parametersEnd = text.find(')', mainAt);
    const size_t bodyStart = text.find('{', parametersEnd);
    const size_t bodyEnd = text.rfind('}');
    if (parametersEnd == std::string::npos || bodyStart == std::string::npos || bodyEnd == std::string::npos) {
        *error = "no main body";
        return false;
    }

    std::string locals, arguments;
    static const std::regex Global(R"((float[0-9x]*|sampler)\s+(\w+)(\[(\d+)\])?\s*:\s*register\(([cs])(\d+)\)\s*;)");
    const std::string header = text.substr(0, mainAt);
    for (std::sregex_iterator it(header.begin(), header.end(), Global), end; it != end; ++it) {
        const std::string type = (*it)[1], name = (*it)[2], kind = (*it)[5];
        const int count = (*it)[4].matched ? std::stoi((*it)[4]) : 1;
        const int reg = std::stoi((*it)[6]);
        if (kind == "s") {
            arguments += ", texture2d<float> t" + std::to_string(reg) + " [[texture(" + std::to_string(reg) + ")]]";
            arguments += ", sampler s" + std::to_string(reg) + " [[sampler(" + std::to_string(reg) + ")]]";
            locals += "    Tex2 " + name + " = {t" + std::to_string(reg) + ", s" + std::to_string(reg) + "};\n";
        } else if (type == "float4x4") {
            locals += "    float4x4 " + name + " = float4x4(constants[" + std::to_string(reg) + "], constants[" + std::to_string(reg + 1) +
                      "], constants[" + std::to_string(reg + 2) + "], constants[" + std::to_string(reg + 3) + "]);\n";
        } else if ((*it)[4].matched) {
            locals += "    float4 " + name + "[" + std::to_string(count) + "] = {";
            for (int i = 0; i < count; i++)
                locals += "constants[" + std::to_string(reg + i) + "], ";
            locals += "};\n";
        } else {
            locals += "    " + type + " " + name + " = " + Narrow(type, "constants[" + std::to_string(reg) + "]") + ";\n";
        }
    }

    std::vector<Parameter> parameters;
    static const std::regex ParameterRe(R"((out\s+)?(float[0-9]*)\s+(\w+)\s*:\s*(\w+))");
    const std::string list = text.substr(mainAt, parametersEnd - mainAt);
    for (std::sregex_iterator it(list.begin(), list.end(), ParameterRe), end; it != end; ++it)
        parameters.push_back({(*it)[1].matched, (*it)[2], (*it)[3], (*it)[4]});

    std::string msl = Helpers;
    if (!pixel)
        msl += xenos::VertexFetchMsl();
    msl += "struct Interpolated {\n";
    if (!pixel)
        msl += "    float4 Position [[position, invariant]];\n    float PointSize [[point_size]];\n" + std::string(xenos::ClipOutputMsl);
    for (uint32_t i = 0; i < xenos::SemanticSlots; i++) {
        bool used = !pixel;
        for (const Parameter& p : parameters) {
            uint32_t index;
            const uint32_t usage = UsageOf(p.Semantic, &index);
            if (!p.Output && usage != 0xffffffff && xenos::SemanticSlot(usage, index) == i)
                used = true;
        }
        if (used)
            msl += "    float4 V" + std::to_string(i) + " [[user(s" + std::to_string(i) + ")]];\n";
    }
    msl += "};\n";

    std::string body = locals;
    std::string finish;
    if (pixel) {
        msl += "struct PixelOut { float4 C0 [[color(0)]]; };\n";
        msl += "struct PixelContext { uint AlphaTest; uint AlphaFunc; float AlphaRef; float4 ColorScale; float4 ColorMin; float4 ColorMax; };\n";
        msl += "fragment PixelOut xenos_main(Interpolated in [[stage_in]], constant float4* constants [[buffer(0)]], constant uint* b [[buffer(1)]], constant PixelContext& pixelContext [[buffer(2)]]" + arguments + ")\n{\n";
        for (const Parameter& p : parameters) {
            uint32_t index;
            const uint32_t usage = UsageOf(p.Semantic, &index);
            if (usage == 0xffffffff) {
                *error = "semantic " + p.Semantic;
                return false;
            }
            if (p.Output) {
                body += "    float4 " + p.Name + ";\n";
                finish += "    o.C0 = " + p.Name + ";\n";
            } else {
                body += "    " + p.Type + " " + p.Name + " = " + Narrow(p.Type, "in.V" + std::to_string(xenos::SemanticSlot(usage, index))) + ";\n";
            }
        }
        finish += "    if (pixelContext.AlphaTest != 0) {\n";
        finish += "        const float alpha = o.C0.a; const float ref = pixelContext.AlphaRef; bool pass;\n";
        finish += "        switch (pixelContext.AlphaFunc) { case 0: pass = false; break; case 1: pass = alpha < ref; break; case 2: pass = alpha == ref; break; case 3: pass = alpha <= ref; break; case 4: pass = alpha > ref; break; case 5: pass = alpha != ref; break; case 6: pass = alpha >= ref; break; default: pass = true; break; }\n";
        finish += "        if (!pass) discard_fragment();\n    }\n    return o;\n";
        body += "    PixelOut o;\n";
    } else {
        msl += "vertex Interpolated xenos_main(uint vertexId [[vertex_id]], const device uint* stream0 [[buffer(0)]], const device uint* stream1 [[buffer(1)]], const device uint* stream2 [[buffer(2)]], const device uint* stream3 [[buffer(3)]], constant float4* constants [[buffer(16)]], constant uint* b [[buffer(17)]], constant VertexContext& context [[buffer(18)]]" + arguments + ")\n{\n";
        body += "    Interpolated result = {};\n";
        for (const Parameter& p : parameters) {
            uint32_t index;
            const uint32_t usage = UsageOf(p.Semantic, &index);
            if (usage == 0xffffffff) {
                *error = "semantic " + p.Semantic;
                return false;
            }
            const uint32_t slot = xenos::SemanticSlot(usage, index);
            if (p.Output) {
                body += "    " + p.Type + " " + p.Name + ";\n";
                if (usage == 0)
                    finish += "    result.Position = " + p.Name + ";\n    result.PointSize = context.PointSize;\n" + xenos::ClipDistancesMsl("result");
                else
                    finish += "    result.V" + std::to_string(slot) + " = " + Widen(p.Type, p.Name) + ";\n";
            } else {
                body += "    " + p.Type + " " + p.Name + " = " + Narrow(p.Type, "FetchAttribute(vertexId, context, " + std::to_string(slot) + ", stream0, stream1, stream2, stream3)") + ";\n";
            }
        }
        finish += "    return result;\n";
    }
    msl += body;
    msl += text.substr(bodyStart + 1, bodyEnd - bodyStart - 1);
    msl += "\n" + finish + "}\n";
    *out = msl;
    return true;
}

}
