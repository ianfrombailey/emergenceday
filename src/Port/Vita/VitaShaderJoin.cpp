// port: several pairs of shaders as one (VitaShaderJoin.h). what the vertex shaders write is worked out number by number in a
// ring of whole numbers, with a random one for each attribute and each constant: two outputs that come out the same are the
// same sum of products, whatever order the compiler put them in, and are sent to the pixel shader once.
#include "VitaShaderJoin.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>

namespace shaderjoin {
namespace {

using Registers = std::bitset<256>;
struct Value {
    uint64_t Number = 0;
    std::shared_ptr<const Registers> Reads; // the constants it comes from, null for none
};
using Vector = std::vector<Value>;

uint64_t Scramble(uint64_t x)
{
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ x >> 30) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ x >> 27) * 0x94d049bb133111ebull;
    return x ^ x >> 31;
}
uint64_t Hash(const std::string& text)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (const char c : text)
        h = (h ^ static_cast<unsigned char>(c)) * 0x100000001b3ull;
    return Scramble(h);
}
std::shared_ptr<const Registers> Both(const std::shared_ptr<const Registers>& a, const std::shared_ptr<const Registers>& b)
{
    if (!b || a == b)
        return a;
    if (!a)
        return b;
    return std::make_shared<const Registers>(*a | *b);
}
bool IsWord(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
int Letter(char c)
{
    const size_t at = std::string("xyzw").find(c);
    return at == std::string::npos ? -1 : static_cast<int>(at);
}
bool IsMask(const std::string& word)
{
    return !word.empty() && word.size() <= 4 && std::all_of(word.begin(), word.end(), [](char c) { return Letter(c) >= 0; });
}

struct Param {
    std::string Type, Name, Array, Semantic;
    bool Out = false;
};
struct Text {
    std::vector<std::string> Prelude;
    std::vector<Param> Params;
    std::string Body;
    bool Good = false;
};
Text Split(const std::string& text)
{
    Text parts;
    const size_t main = text.find("void main(\n");
    if (main == std::string::npos)
        return parts;
    for (size_t at = 0; at < main;) {
        const size_t end = text.find('\n', at);
        parts.Prelude.push_back(text.substr(at, end - at));
        at = end + 1;
    }
    size_t at = main + 11;
    for (bool last = false; !last;) {
        const size_t end = text.find('\n', at);
        if (end == std::string::npos)
            return parts;
        std::string line = text.substr(at, end - at);
        at = end + 1;
        line.erase(0, std::min(line.find_first_not_of(' '), line.size()));
        if (line.empty() || (line.back() != ',' && line.back() != ')'))
            return parts;
        last = line.back() == ')';
        line.pop_back();
        Param param;
        if (const size_t colon = line.find(" : "); colon != std::string::npos) {
            param.Semantic = line.substr(colon + 3);
            line.resize(colon);
        }
        if (const size_t bracket = line.find('['); bracket != std::string::npos) {
            param.Array = line.substr(bracket);
            line.resize(bracket);
        }
        const size_t space = line.rfind(' ');
        if (space == std::string::npos)
            return parts;
        param.Name = line.substr(space + 1);
        line.resize(space);
        if (line.size() > 4 && line.compare(line.size() - 4, 4, " out") == 0) {
            param.Out = true;
            line.resize(line.size() - 4);
        }
        param.Type = line;
        if (param.Type.empty() || param.Name.empty() || param.Type.find(' ') != std::string::npos)
            return parts;
        parts.Params.push_back(param);
    }
    parts.Body = text.substr(at);
    parts.Good = parts.Body.compare(0, 2, "{\n") == 0;
    return parts;
}
// an interpolator's semantic as a slot of the ten, -1 for another kind of parameter
// (the colour has a number of its own: a coordinate read straight may be the tenth)
constexpr int ColourSlot = 10;
int SlotOf(const std::string& semantic)
{
    if (semantic == "COLOR0")
        return ColourSlot;
    if (semantic.size() == 9 && semantic.compare(0, 8, "TEXCOORD") == 0 && std::isdigit(static_cast<unsigned char>(semantic[8])))
        return semantic[8] - '0';
    return -1;
}

// ---- the numbers a vertex text gives ----
class Reader {
public:
    using Variables = std::map<std::string, Vector>;
    // constants: the random number of each c[n]'s vector; registers: its console register
    Reader(const Text& text, const std::vector<uint64_t>& constants) : Body(text.Body), Constants(constants)
    {
        for (const Param& p : text.Params)
            if (!p.Out)
                Known[p.Name] = Named(p.Name);
    }
    bool Run()
    {
        Expect('{');
        Block();
        return !Failed;
    }
    Vector Output(const std::string& name) const
    {
        const auto found = Known.find(name);
        return found == Known.end() ? Vector() : found->second;
    }

private:
    const std::string& Body;
    const std::vector<uint64_t>& Constants;
    Variables Known;
    size_t At = 0;
    bool Failed = false;
    uint64_t Unknowns = 0;

    static Vector Named(const std::string& name)
    {
        Vector all(4);
        for (size_t i = 0; i < 4; i++)
            all[i].Number = Hash(name + "." + std::to_string(i));
        return all;
    }
    // a number equal to no other one, in this text or another
    Value Unknown() { return {Scramble(reinterpret_cast<uintptr_t>(this) * 31 + ++Unknowns), nullptr}; }

    void Skip()
    {
        for (; At < Body.size(); At++) {
            if (Body.compare(At, 2, "//") == 0)
                At = std::min(Body.find('\n', At), Body.size() - 1);
            else if (!std::isspace(static_cast<unsigned char>(Body[At])))
                break;
        }
    }
    bool Take(const char* what)
    {
        Skip();
        const size_t size = std::strlen(what);
        if (Body.compare(At, size, what) != 0)
            return false;
        if (IsWord(what[0]) && At + size < Body.size() && IsWord(Body[At + size]))
            return false;
        At += size;
        return true;
    }
    void Expect(char c)
    {
        Skip();
        if (At < Body.size() && Body[At] == c)
            At++;
        else
            Failed = true;
    }
    std::string Word()
    {
        Skip();
        const size_t start = At;
        while (At < Body.size() && IsWord(Body[At]))
            At++;
        return Body.substr(start, At - start);
    }

    static Value Call(const std::string& name, const std::vector<Value>& given)
    {
        Value out;
        out.Number = Hash(name);
        for (const Value& v : given) {
            out.Number = Scramble(out.Number ^ v.Number);
            out.Reads = Both(out.Reads, v.Reads);
        }
        return out;
    }
    template <class Make>
    Vector Each(const Vector& a, const Vector& b, Make make)
    {
        if (a.empty() || b.empty()) {
            Failed = true;
            return Vector(1);
        }
        Vector out(a.size() == 1 ? b.size() : b.size() == 1 ? a.size() : std::min(a.size(), b.size()));
        for (size_t i = 0; i < out.size(); i++)
            out[i] = make(a[a.size() == 1 ? 0 : i], b[b.size() == 1 ? 0 : i]);
        return out;
    }
    static Value Add(const Value& a, const Value& b) { return {a.Number + b.Number, Both(a.Reads, b.Reads)}; }
    static Value Multiply(const Value& a, const Value& b)
    {
        if (!a.Number || !b.Number)
            return {};
        return {a.Number * b.Number, Both(a.Reads, b.Reads)};
    }
    static Value Negative(const Value& a) { return {0 - a.Number, a.Reads}; }

    Vector Expression() { return Choice(); }
    Vector Choice()
    {
        Vector first = Compare();
        if (!Take("?"))
            return first;
        const Vector yes = Choice();
        Expect(':');
        const Vector no = Choice();
        return Each(Each(first, yes, [](const Value& a, const Value& b) { return Call("?", {a, b}); }), no, [](const Value& a, const Value& b) { return Call(":", {a, b}); });
    }
    Vector Compare()
    {
        Vector left = Sum();
        for (;;) {
            const char* op = nullptr;
            for (const char* one : {"<=", ">=", "==", "!=", "&&", "||", "<", ">"})
                if (Take(one)) {
                    op = one;
                    break;
                }
            if (!op)
                return left;
            left = Each(left, Sum(), [op](const Value& a, const Value& b) { return Call(op, {a, b}); });
        }
    }
    Vector Sum()
    {
        Vector left = Product();
        for (;;) {
            Skip();
            if (Body.compare(At, 2, "+=") == 0 || Body.compare(At, 2, "-=") == 0)
                return left;
            if (Take("+"))
                left = Each(left, Product(), Add);
            else if (Take("-"))
                left = Each(left, Product(), [](const Value& a, const Value& b) { return Add(a, Negative(b)); });
            else
                return left;
        }
    }
    Vector Product()
    {
        Vector left = Unary();
        for (;;) {
            if (Take("*"))
                left = Each(left, Unary(), Multiply);
            else if (Take("/"))
                left = Each(left, Unary(), [](const Value& a, const Value& b) { return Multiply(a, Call("1/", {b})); });
            else
                return left;
        }
    }
    Vector Unary()
    {
        if (Take("-")) {
            Vector all = Unary();
            for (Value& v : all)
                v = Negative(v);
            return all;
        }
        if (Take("!")) {
            Vector all = Unary();
            for (Value& v : all)
                v = Call("!", {v});
            return all;
        }
        return Swizzled(Primary());
    }
    Vector Swizzled(Vector from)
    {
        while (!Failed) {
            Skip();
            if (At >= Body.size() || Body[At] != '.')
                break;
            At++;
            const std::string mask = Word();
            if (!IsMask(mask)) {
                Failed = true;
                break;
            }
            Vector out;
            for (const char c : mask) {
                const size_t i = static_cast<size_t>(Letter(c));
                if (i >= from.size()) {
                    Failed = true;
                    return Vector(1);
                }
                out.push_back(from[i]);
            }
            from = out;
        }
        return from;
    }
    Vector Primary()
    {
        Skip();
        if (Failed || At >= Body.size()) {
            Failed = true;
            return Vector(1);
        }
        if (Take("(")) {
            Vector in = Expression();
            Expect(')');
            return in;
        }
        const char here = Body[At];
        if (std::isdigit(static_cast<unsigned char>(here))) {
            char* end = nullptr;
            const double number = std::strtod(Body.c_str() + At, &end);
            At = static_cast<size_t>(end - Body.c_str());
            const double whole = static_cast<double>(static_cast<int64_t>(number < 1e9 ? number : 0.));
            char text[40];
            std::snprintf(text, sizeof(text), "%.9g", number);
            return {{number == whole ? static_cast<uint64_t>(static_cast<int64_t>(number)) : Hash(text) | 1, nullptr}};
        }
        if (!IsWord(here)) {
            Failed = true;
            return Vector(1);
        }
        const std::string word = Word();
        if (word == "false")
            return {{0, nullptr}};
        if (word == "true")
            return {{1, nullptr}};
        if (Take("("))
            return Function(word);
        if (word == "c" && Take("[")) {
            Skip();
            const size_t start = At;
            while (At < Body.size() && std::isdigit(static_cast<unsigned char>(Body[At])))
                At++;
            Skip();
            const size_t index = At > start ? static_cast<size_t>(std::atoi(Body.c_str() + start)) : Constants.size();
            if (At >= Body.size() || Body[At] != ']' || index >= Constants.size()) {
                // (an index that is worked out: nothing is known of what it reads)
                for (int depth = 1; At < Body.size() && depth; At++)
                    depth += Body[At] == '[' ? 1 : Body[At] == ']' ? -1 : 0;
                return {Unknown(), Unknown(), Unknown(), Unknown()};
            }
            At++;
            Vector all(4);
            Registers reads;
            reads.set(index & 255);
            const auto shared = std::make_shared<const Registers>(reads);
            for (size_t i = 0; i < 4; i++)
                all[i] = {Scramble(Constants[index] + i), shared};
            return all;
        }
        if (const auto found = Known.find(word); found != Known.end())
            return found->second;
        // a uniform or a macro: the same for all pairs
        return Known[word] = word.compare(0, 2, "u_") == 0 ? Named(word) : Vector(1, {Hash(word), nullptr});
    }
    Vector Function(const std::string& name)
    {
        std::vector<Vector> given;
        if (!Take(")")) {
            do
                given.push_back(Expression());
            while (Take(","));
            Expect(')');
        }
        if (Failed || given.empty())
            return Vector(1);
        if (name == "dot" && given.size() == 2) {
            const Vector parts = Each(given[0], given[1], Multiply);
            Value sum;
            for (const Value& v : parts)
                sum = Add(sum, v);
            return {sum};
        }
        if (name.compare(0, 5, "float") == 0 && name.size() <= 6) {
            Vector all;
            for (const Vector& v : given)
                all.insert(all.end(), v.begin(), v.end());
            const size_t size = name.size() == 6 ? static_cast<size_t>(name[5] - '0') : 1;
            if (all.size() == 1)
                all.resize(size, all[0]);
            if (all.size() < size)
                Failed = true;
            all.resize(size);
            return all;
        }
        if ((name == "max" || name == "min") && given.size() == 2)
            return Each(given[0], given[1], [&](const Value& a, const Value& b) { return a.Number == b.Number ? a : Call(name, {a, b}); });
        static const char* const byNumber[] = {"saturate", "abs", "clamp", "floor", "frac", "sqrt", "log2", "exp2", "sin", "cos", "int", "ceil", "sign", "step", "lerp", "rsqrt",
                                               "RecipClamp", "RecipFlush", "MulPrev2", "LogClamp", "fmod", "pow", "any", "round", "trunc"};
        const bool known = std::any_of(std::begin(byNumber), std::end(byNumber), [&](const char* one) { return name == one; });
        size_t size = 1;
        for (const Vector& v : given)
            size = std::max(size, v.size());
        Vector out(known ? size : 4);
        for (size_t i = 0; i < out.size(); i++) {
            std::vector<Value> numbers;
            for (const Vector& v : given)
                if (known)
                    numbers.push_back(v[v.size() == 1 ? 0 : std::min(i, v.size() - 1)]);
                else
                    numbers.insert(numbers.end(), v.begin(), v.end());
            out[i] = Call(known ? name : name + std::to_string(i), numbers);
        }
        return out;
    }

    void Assign(const std::string& name, const std::string& mask, const Vector& value)
    {
        Vector& to = Known[name];
        if (value.empty())
            Failed = true;
        if (Failed)
            return;
        if (mask.empty()) {
            const size_t size = to.empty() ? value.size() : to.size();
            if (value.size() == 1)
                to.assign(size, value[0]);
            else
                to = value;
            return;
        }
        for (size_t i = 0; i < mask.size(); i++) {
            const size_t at = static_cast<size_t>(Letter(mask[i]));
            if (to.size() <= at)
                to.resize(at + 1);
            to[at] = value[value.size() == 1 ? 0 : std::min(i, value.size() - 1)];
        }
    }
    // statements up to the brace that ends the block
    void Block()
    {
        while (!Failed) {
            if (Take("}"))
                return;
            Statement();
        }
    }
    void Statement()
    {
        Skip();
        if (At >= Body.size()) {
            Failed = true;
            return;
        }
        if (Take(";"))
            return;
        if (Take("{")) {
            Block();
            return;
        }
        if (Take("if")) {
            Expect('(');
            const Vector condition = Expression();
            Expect(')');
            if (Failed || condition.empty())
                return;
            const Variables before = Known;
            Statement();
            Variables yes = std::move(Known);
            Known = before;
            if (Take("else"))
                Statement();
            // what the two ways leave different is a third thing
            for (auto& [name, value] : yes) {
                Vector& other = Known[name];
                if (other.size() < value.size())
                    other.resize(value.size());
                for (size_t i = 0; i < value.size(); i++)
                    if (value[i].Number != other[i].Number)
                        other[i] = Call("if", {condition[0], value[i], other[i]});
            }
            return;
        }
        for (const char* word : {"for", "while", "do", "return", "discard", "break", "continue"})
            if (Take(word)) {
                Failed = true;
                return;
            }
        std::string word = Word();
        if (word == "const")
            word = Word();
        static const char* const types[] = {"float", "float2", "float3", "float4", "int", "bool", "half", "half4"};
        if (std::any_of(std::begin(types), std::end(types), [&](const char* one) { return word == one; })) {
            do {
                const std::string name = Word();
                if (name.empty())
                    Failed = true;
                Vector value(4);
                if (Take("="))
                    value = Expression();
                if (word.back() >= '2' && word.back() <= '4' && value.size() == 1)
                    value.resize(static_cast<size_t>(word.back() - '0'), value[0]);
                Known[name] = value;
            } while (!Failed && Take(","));
            Expect(';');
            return;
        }
        if (word.empty()) {
            Failed = true;
            return;
        }
        if (Take("[")) {
            // (an array: the clip distances, which no pixel shader reads)
            Expression();
            Expect(']');
            word += "[]";
        }
        std::string mask;
        Skip();
        if (At < Body.size() && Body[At] == '.') {
            At++;
            mask = Word();
            if (!IsMask(mask))
                Failed = true;
        }
        const bool adds = Take("+="), takes = !adds && Take("-="), times = !adds && !takes && Take("*=");
        if (!adds && !takes && !times && !Take("="))
            Failed = true;
        Vector value = Failed ? Vector(1) : Expression();
        if (!Failed && (adds || takes || times)) {
            Vector old = Known[word];
            if (!mask.empty()) {
                Vector part;
                for (const char c : mask)
                    part.push_back(static_cast<size_t>(Letter(c)) < old.size() ? old[static_cast<size_t>(Letter(c))] : Value());
                old = part;
            }
            value = times ? Each(old, value, Multiply)
                          : Each(old, value, [adds](const Value& a, const Value& b) { return Add(a, adds ? b : Negative(b)); });
        }
        Expect(';');
        Assign(word, mask, value);
    }
};

// ---- the joined text ----
// a text with its samplers at their slots and its constants at their places in the joined shader; fails on an index that is
// worked out
bool Placed(const std::string& text, const uint8_t* slots, const std::map<int, int>* constants, std::string* out)
{
    out->clear();
    out->reserve(text.size() + text.size() / 8);
    for (size_t at = 0; at < text.size();) {
        if (!IsWord(text[at]) || (at && IsWord(text[at - 1]))) {
            *out += text[at++];
            continue;
        }
        size_t end = at;
        while (end < text.size() && IsWord(text[end]))
            end++;
        const std::string word = text.substr(at, end - at);
        if (word == "c" && end < text.size() && text[end] == '[' && constants) {
            size_t close = end + 1;
            while (close < text.size() && std::isdigit(static_cast<unsigned char>(text[close])))
                close++;
            if (close == end + 1 || close >= text.size() || text[close] != ']')
                return false;
            const auto found = constants->find(std::atoi(text.c_str() + end + 1));
            if (found == constants->end())
                return false;
            *out += "c[" + std::to_string(found->second) + "]";
            at = close + 1;
            continue;
        }
        const size_t digits = word.compare(0, 7, "TEXUNIT") == 0 ? 7 : word.compare(0, 2, "ts") == 0 || word.compare(0, 2, "tv") == 0 ? 2 : word[0] == 't' ? 1 : 0;
        if (slots && digits && digits < word.size() && std::all_of(word.begin() + static_cast<std::ptrdiff_t>(digits), word.end(), [](unsigned char c) { return std::isdigit(c); })) {
            const int sampler = std::atoi(word.c_str() + digits);
            if (sampler < 16 && slots[sampler] != 0xff) {
                *out += word.substr(0, digits) + std::to_string(static_cast<unsigned>(slots[sampler]));
                at = end;
                continue;
            }
        }
        *out += word;
        at = end;
    }
    return true;
}
std::vector<int> ConstantsRead(const std::string& body)
{
    std::vector<int> all;
    for (size_t at = body.find("c["); at != std::string::npos; at = body.find("c[", at + 1))
        if ((!at || !IsWord(body[at - 1])) && std::isdigit(static_cast<unsigned char>(body[at + 2])))
            all.push_back(std::atoi(body.c_str() + at + 2));
    std::sort(all.begin(), all.end());
    all.erase(std::unique(all.begin(), all.end()), all.end());
    return all;
}
// the lines before main of all texts as one. a line only a later one has must be a whole function or macro of another name
bool JoinPreludes(const std::vector<Text>& texts, const std::vector<Half>* halves, const char* constantsName, size_t constants, std::string* out)
{
    const auto nameOf = [](const std::string& line) {
        const bool macro = line.compare(0, 8, "#define ") == 0;
        size_t end = macro ? 8 : line.find('(');
        if (end == std::string::npos)
            return std::string();
        if (!macro)
            return line.substr(line.rfind(' ', end) + 1, end - line.rfind(' ', end) - 1);
        while (end < line.size() && IsWord(line[end]))
            end++;
        return line.substr(8, end - 8);
    };
    std::vector<std::string> lines, uniforms;
    for (size_t t = 0; t < texts.size(); t++)
        for (const std::string& line : texts[t].Prelude) {
            if (line.compare(0, 17, "uniform float4 c[") == 0 || line.compare(0, 10, "#define c ") == 0)
                continue;
            if (line.compare(0, 8, "uniform ") == 0) {
                std::string placed;
                if (!Placed(line, halves ? (*halves)[t].Slots : nullptr, nullptr, &placed))
                    return false;
                if (std::find(uniforms.begin(), uniforms.end(), placed) == uniforms.end())
                    uniforms.push_back(placed);
                continue;
            }
            if (std::find(lines.begin(), lines.end(), line) != lines.end())
                continue;
            if (t) {
                const std::string name = nameOf(line);
                const bool whole = line.compare(0, 8, "#define ") == 0 || std::count(line.begin(), line.end(), '{') == std::count(line.begin(), line.end(), '}');
                if (name.empty() || !whole || std::any_of(lines.begin(), lines.end(), [&](const std::string& other) { return nameOf(other) == name; }))
                    return false;
            }
            lines.push_back(line);
        }
    // (one uniform under two types, a picture read as a cube and as a flat one, cannot be)
    for (size_t i = 0; i < uniforms.size(); i++)
        for (size_t k = 0; k < i; k++)
            if (uniforms[i].substr(uniforms[i].find(' ', 8)) == uniforms[k].substr(uniforms[k].find(' ', 8)))
                return false;
    for (const std::string& line : lines)
        *out += line + "\n";
    if (constants)
        *out += std::string("#define c ") + constantsName + "\nuniform float4 c[" + std::to_string(constants) + "];\n";
    for (const std::string& line : uniforms)
        *out += line + "\n";
    return true;
}
std::string FunctionText(const std::string& name, const Text& text, const std::string& body)
{
    std::string out = "void " + name + "(\n";
    for (size_t i = 0; i < text.Params.size(); i++) {
        const Param& p = text.Params[i];
        out += "    " + p.Type + (p.Out ? " out " : " ") + p.Name + p.Array + (p.Semantic.empty() ? "" : " : " + p.Semantic) + (i + 1 < text.Params.size() ? ",\n" : ")\n");
    }
    return out + body;
}
std::string List(const std::vector<std::string>& all)
{
    std::string joined;
    for (size_t i = 0; i < all.size(); i++)
        joined += (i ? ", " : "") + all[i];
    return joined;
}
// four numbers named one by one ("J1.x") as one vector, neighbours put together
std::string Gather(const std::array<std::string, 4>& numbers)
{
    std::vector<std::pair<std::string, std::string>> runs;
    for (const std::string& one : numbers) {
        const size_t dot = one.rfind('.');
        const bool number = dot == std::string::npos || Letter(one[dot + 1]) < 0;
        const std::string name = number ? one : one.substr(0, dot), letter = number ? std::string() : one.substr(dot + 1);
        if (!number && !runs.empty() && runs.back().first == name && !runs.back().second.empty())
            runs.back().second += letter;
        else
            runs.push_back({name, letter});
    }
    if (runs.size() == 1)
        return runs[0].second == "xyzw" ? runs[0].first : runs[0].first + "." + runs[0].second;
    std::string out = "float4(";
    for (size_t i = 0; i < runs.size(); i++)
        out += (i ? ", " : "") + runs[i].first + (runs[i].second.empty() ? "" : "." + runs[i].second);
    return out + ")";
}

constexpr const char* CurveBegin = "    // curve\n";
constexpr const char* CurveEnd = "    // curve done\n";
// the lines between the marks out of a body, for the sum's name in place of the one half's
std::string TakeCurve(std::string* body)
{
    const size_t begin = body->find(CurveBegin), end = begin == std::string::npos ? begin : body->find(CurveEnd, begin);
    if (end == std::string::npos)
        return {};
    const size_t after = end + std::strlen(CurveEnd);
    const std::string lines = body->substr(begin, after - begin);
    body->erase(begin, after - begin);
    std::string out;
    for (size_t at = 0; at < lines.size();) {
        if (lines.compare(at, 5, "color") == 0 && (at == 0 || !IsWord(lines[at - 1])) && (at + 5 >= lines.size() || !IsWord(lines[at + 5]))) {
            out += "outColor";
            at += 5;
        } else {
            out += lines[at++];
        }
    }
    return out;
}

}

bool Join(const std::vector<Half>& halves, Joined* out)
{
    *out = Joined();
    const size_t count = halves.size();
    const auto refuse = [&](const char* why) {
        out->Why = why;
        return false;
    };
    std::vector<Text> vertices, pixels;
    for (const Half& half : halves) {
        vertices.push_back(Split(half.Vertex));
        pixels.push_back(Split(half.Pixel));
        if (!vertices.back().Good || !pixels.back().Good)
            return refuse("a text of another form");
    }

    // a number for each vector of constants the vertex shaders read: the same for registers of two pairs with one name
    const auto isShared = [](const Names* names, uint16_t reg) { return names && reg < 256 && names->Registers[reg] && !names->LightsRegister[reg]; };
    const auto nameOf = [&](size_t h, uint16_t reg) -> std::array<uint32_t, 3> {
        const Names* const names = halves[h].VertexNames;
        return isShared(names, reg) ? std::array<uint32_t, 3>{names->Registers[reg], 0, 0} : std::array<uint32_t, 3>{0, static_cast<uint32_t>(h) + 1, reg};
    };
    std::vector<std::vector<uint64_t>> numbers(count);
    std::vector<std::map<uint64_t, uint16_t>> registerOf(count); // by that number
    std::map<std::array<uint32_t, 3>, uint64_t> byName;
    for (size_t h = 0; h < count; h++) {
        const std::vector<int> reads = ConstantsRead(vertices[h].Body);
        numbers[h].resize(halves[h].VertexMap.size());
        for (const int c : reads) {
            if (static_cast<size_t>(c) >= halves[h].VertexMap.size())
                return refuse("a constant past the text's own");
            const uint16_t reg = halves[h].VertexMap[static_cast<size_t>(c)];
            const uint64_t number = byName.insert({nameOf(h, reg), Scramble(0x5000 + byName.size())}).first->second;
            numbers[h][static_cast<size_t>(c)] = number;
            registerOf[h][number] = static_cast<uint16_t>(c);
        }
    }

    // each interpolator number a pixel shader is given, by its value, and the place it gets among the forty
    struct Sent {
        size_t Half;
        int Slot, Letter;
        Value Number;
    };
    std::vector<Sent> sent;
    std::vector<std::map<int, std::array<int, 4>>> places(count); // by slot: the index in sent, -1 for zero, -2 for one
    // texture coordinates read as they come (the translator's StraightReads): two numbers that begin an interpolator, or the
    // gpu cannot fetch the texture ahead of the shader. by slot, which of the pairs
    std::vector<std::array<int, 2>> pairs;
    std::vector<std::map<int, size_t>> pairOf(count);
    std::vector<std::vector<std::pair<uint16_t, From>>> takenFrom(count); // a vertex constant of this pair that is another's
    for (size_t h = 0; h < count; h++) {
        Reader reader(vertices[h], numbers[h]);
        if (!reader.Run())
            return refuse("a vertex text that cannot be followed");
        for (const Param& p : pixels[h].Params) {
            const int slot = p.Out ? -1 : SlotOf(p.Semantic);
            if (slot < 0) {
                if (!p.Out && p.Semantic.compare(0, 8, "TEXCOORD") == 0)
                    return refuse("an interpolator past the ten");
                continue;
            }
            const bool isPair = p.Type == "float2" && p.Name.compare(0, 2, "sl") == 0;
            if ((p.Type != "float4" && !isPair) || !p.Array.empty())
                return refuse("an interpolator of another type");
            const auto writes = std::find_if(vertices[h].Params.begin(), vertices[h].Params.end(), [&](const Param& v) { return v.Out && v.Semantic == p.Semantic; });
            if (writes == vertices[h].Params.end())
                return refuse("an interpolator nobody writes");
            Vector value = reader.Output(writes->Name);
            value.resize(4);
            std::array<int, 4> at = {-1, -1, -1, -1};
            for (size_t i = 0; i < (isPair ? 2u : 4u); i++) {
                if (value[i].Number <= 1) {
                    at[i] = value[i].Number ? -2 : -1;
                    continue;
                }
                size_t k = 0;
                while (k < sent.size() && sent[k].Number.Number != value[i].Number)
                    k++;
                if (k == sent.size()) {
                    sent.push_back({h, slot, static_cast<int>(i), value[i]});
                } else if (sent[k].Half != h && value[i].Reads) {
                    // one of an earlier pair: the constants behind it have to go on being the same
                    for (size_t c = 0; c < 256; c++) {
                        if (!value[i].Reads->test(c))
                            continue;
                        const auto other = registerOf[sent[k].Half].find(numbers[h][c]);
                        if (other == registerOf[sent[k].Half].end())
                            continue; // (it fell out of the sum on the other side)
                        const From from{static_cast<uint8_t>(sent[k].Half), other->second};
                        const uint16_t mine = static_cast<uint16_t>(c);
                        if (std::none_of(takenFrom[h].begin(), takenFrom[h].end(), [&](const auto& one) { return one.first == mine && one.second.Half == from.Half && one.second.Register == from.Register; }))
                            takenFrom[h].push_back({mine, from});
                    }
                }
                at[i] = static_cast<int>(k);
            }
            if (!isPair) {
                places[h][slot] = at;
                continue;
            }
            const std::array<int, 2> pair = {at[0], at[1]};
            const auto known = std::find(pairs.begin(), pairs.end(), pair);
            pairOf[h][slot] = static_cast<size_t>(known - pairs.begin());
            if (known == pairs.end())
                pairs.push_back(pair);
        }
    }
    // the forty places: the pairs begin the first interpolators, the other numbers fill those behind and then the pairs' rests
    constexpr int Empty = -3;
    if (pairs.size() > 10)
        return refuse("more than ten coordinates read straight");
    std::array<int, 40> cells;
    cells.fill(Empty);
    std::vector<int> cellOf(sent.size(), Empty);
    for (size_t i = 0; i < pairs.size(); i++)
        for (size_t k = 0; k < 2; k++) {
            cells[i * 4 + k] = pairs[i][k];
            if (pairs[i][k] >= 0)
                cellOf[static_cast<size_t>(pairs[i][k])] = static_cast<int>(i * 4 + k);
        }
    size_t next = pairs.size() * 4, rest = 0;
    for (size_t k = 0; k < sent.size(); k++) {
        if (cellOf[k] != Empty)
            continue;
        size_t cell = next;
        if (next < cells.size()) {
            next++;
        } else {
            while (rest < cells.size() && cells[rest] != Empty)
                rest++;
            cell = rest;
        }
        if (cell >= cells.size())
            return refuse("more than forty interpolated numbers");
        cells[cell] = static_cast<int>(k);
        cellOf[k] = static_cast<int>(cell);
    }
    out->Numbers = static_cast<int>(std::count_if(cells.begin(), cells.end(), [](int k) { return k != Empty; }));
    out->Straight = static_cast<int>(pairs.size());

    // the vertex shader's constants: one place for each register, the registers taken for one in one place
    std::vector<std::map<int, int>> vertexPlaces(count), pixelPlaces(count);
    for (size_t h = 0; h < count; h++) {
        for (const int c : ConstantsRead(vertices[h].Body)) {
            const auto taken = std::find_if(takenFrom[h].begin(), takenFrom[h].end(), [&](const auto& one) { return one.first == c; });
            if (taken != takenFrom[h].end()) {
                vertexPlaces[h][c] = vertexPlaces[taken->second.Half][taken->second.Register];
                continue;
            }
            vertexPlaces[h][c] = static_cast<int>(out->VertexConstants.size());
            out->VertexConstants.push_back({static_cast<uint8_t>(h), halves[h].VertexMap[static_cast<size_t>(c)]});
        }
        for (const auto& [mine, from] : takenFrom[h])
            out->Sames.push_back({{from.Half, halves[from.Half].VertexMap[from.Register]}, {static_cast<uint8_t>(h), halves[h].VertexMap[mine]}, false});
        // (two lights of one kind over one material: the material's numbers stand in the same registers of both)
        size_t twin = h;
        for (size_t k = 0; k < h && twin == h; k++)
            if (halves[k].Pixel == halves[h].Pixel && halves[k].PixelMap == halves[h].PixelMap)
                twin = k;
        for (const int c : ConstantsRead(pixels[h].Body)) {
            if (static_cast<size_t>(c) >= halves[h].PixelMap.size())
                return refuse("a constant past the text's own");
            const uint16_t reg = halves[h].PixelMap[static_cast<size_t>(c)];
            if (twin != h && isShared(halves[h].PixelNames, reg) && halves[twin].PixelNames && halves[twin].PixelNames->Registers[reg] == halves[h].PixelNames->Registers[reg]) {
                pixelPlaces[h][c] = pixelPlaces[twin][c];
                out->Sames.push_back({{static_cast<uint8_t>(twin), reg}, {static_cast<uint8_t>(h), reg}, true});
                continue;
            }
            pixelPlaces[h][c] = static_cast<int>(out->PixelConstants.size());
            out->PixelConstants.push_back({static_cast<uint8_t>(h), reg});
        }
    }

    const auto letterOf = [](int k) { return std::string("J") + std::to_string(k / 4) + "." + "xyzw"[k % 4]; };
    const int vectors = static_cast<int>((next + 3) / 4);
    const auto isShort = [&](int i) { return static_cast<size_t>(i) < pairs.size() && cells[static_cast<size_t>(i) * 4 + 2] == Empty && cells[static_cast<size_t>(i) * 4 + 3] == Empty; };

    // the pixel shader
    std::string text;
    if (!JoinPreludes(pixels, &halves, "pixelConstants", out->PixelConstants.size(), &text))
        return refuse("lines before a pixel text's main that do not go together");
    std::vector<std::string> params, calls;
    std::string locals, sum, last, curve;
    std::map<std::string, std::string> bySemantic;
    for (int i = 0; i < vectors; i++)
        params.push_back(std::string("    ") + (isShort(i) ? "float2" : "float4") + " J" + std::to_string(i) + " : TEXCOORD" + std::to_string(i));
    for (size_t h = 0; h < count; h++) {
        std::string body;
        if (!Placed(pixels[h].Body, halves[h].Slots, &pixelPlaces[h], &body))
            return refuse("a pixel text with a constant's number worked out");
        if (const std::string own = TakeCurve(&body); !own.empty())
            curve = own;
        const std::string name = "part" + std::to_string(h);
        text += FunctionText(name, pixels[h], body);
        std::vector<std::string> given;
        for (const Param& p : pixels[h].Params) {
            const std::string own = "P" + std::to_string(h) + "_" + p.Name;
            if (p.Out) {
                locals += "    " + p.Type + " " + own + p.Array + (p.Semantic == "COLOR" ? " = float4(0.0, 0.0, 0.0, 0.0)" : "") + ";\n";
                given.push_back(own);
                if (p.Semantic == "COLOR") {
                    sum += (sum.empty() ? "" : " + ") + own + ".xyz";
                    last = own + ".w";
                }
                continue;
            }
            if (const int slot = SlotOf(p.Semantic); slot >= 0) {
                if (const auto pair = pairOf[h].find(slot); pair != pairOf[h].end()) {
                    given.push_back("J" + std::to_string(pair->second) + ".xy");
                    continue;
                }
                std::array<std::string, 4> pieces;
                for (size_t i = 0; i < 4; i++) {
                    const int k = places[h][slot][i];
                    pieces[i] = k == -1 ? "0.0" : k == -2 ? "1.0" : letterOf(cellOf[static_cast<size_t>(k)]);
                }
                given.push_back(Gather(pieces));
                continue;
            }
            // (the window position, the face: one thing for all)
            const auto [found, isNew] = bySemantic.insert({p.Semantic, own});
            if (isNew)
                params.push_back("    " + p.Type + " " + own + p.Array + (p.Semantic.empty() ? "" : " : " + p.Semantic));
            given.push_back(found->second);
        }
        if (sum.empty() || last.compare(0, 2 + std::to_string(h).size(), "P" + std::to_string(h) + "_") != 0)
            return refuse("a pixel text without a colour");
        calls.push_back("    " + name + "(" + List(given) + ");\n");
    }
    text += "void main(\n";
    for (const std::string& param : params)
        text += param + ",\n";
    text += "    float4 out outColor : COLOR)\n{\n" + locals;
    for (const std::string& call : calls)
        text += call;
    // (each light's draw writes its own alpha: the last one's stays)
    text += "    outColor = float4(" + sum + ", " + last + ");\n" + curve + "}\n";
    out->Pixel = text;

    // the vertex shader: the first pair's position and clip distances, and the numbers above
    text.clear();
    if (!JoinPreludes(vertices, nullptr, "vertexConstants", out->VertexConstants.size(), &text))
        return refuse("lines before a vertex text's main that do not go together");
    params.clear();
    calls.clear();
    locals.clear();
    std::vector<std::string> attributes;
    for (size_t h = 0; h < count; h++) {
        std::string body;
        if (!Placed(vertices[h].Body, nullptr, &vertexPlaces[h], &body))
            return refuse("a vertex text with a constant's number worked out");
        const std::string name = "part" + std::to_string(h);
        text += FunctionText(name, vertices[h], body);
        std::vector<std::string> given;
        for (const Param& p : vertices[h].Params) {
            if (!p.Out) {
                if (std::find(attributes.begin(), attributes.end(), p.Name) == attributes.end()) {
                    attributes.push_back(p.Name);
                    params.push_back("    " + p.Type + " " + p.Name + p.Array + (p.Semantic.empty() ? "" : " : " + p.Semantic));
                }
                given.push_back(p.Name);
                continue;
            }
            const std::string own = "P" + std::to_string(h) + "_" + p.Name;
            if (!h && SlotOf(p.Semantic) < 0) {
                given.push_back(p.Name);
                continue;
            }
            locals += "    " + p.Type + " " + own + p.Array + ";\n";
            given.push_back(own);
        }
        calls.push_back("    " + name + "(" + List(given) + ");\n");
    }
    std::string copies;
    for (int i = 0; i < vectors; i++) {
        std::array<std::string, 4> pieces;
        for (int k = 0; k < 4; k++) {
            const int index = cells[static_cast<size_t>(i * 4 + k)];
            if (index < 0) {
                pieces[static_cast<size_t>(k)] = index == -2 ? "1.0" : "0.0";
                continue;
            }
            const Sent& one = sent[static_cast<size_t>(index)];
            const std::string semantic = one.Slot == ColourSlot ? "COLOR0" : "TEXCOORD" + std::to_string(one.Slot);
            const auto& all = vertices[one.Half].Params;
            const auto writes = std::find_if(all.begin(), all.end(), [&](const Param& p) { return p.Out && p.Semantic == semantic; });
            pieces[static_cast<size_t>(k)] = "P" + std::to_string(one.Half) + "_" + writes->Name + "." + "xyzw"[one.Letter];
        }
        params.push_back(std::string("    ") + (isShort(i) ? "float2" : "float4") + " out J" + std::to_string(i) + " : TEXCOORD" + std::to_string(i));
        copies += "    J" + std::to_string(i) + " = " + (isShort(i) ? "float2(" + pieces[0] + ", " + pieces[1] + ")" : Gather(pieces)) + ";\n";
    }
    for (const Param& p : vertices[0].Params)
        if (p.Out && SlotOf(p.Semantic) < 0)
            params.push_back("    " + p.Type + " out " + p.Name + p.Array + (p.Semantic.empty() ? "" : " : " + p.Semantic));
    text += "void main(\n";
    for (size_t i = 0; i < params.size(); i++)
        text += params[i] + (i + 1 < params.size() ? ",\n" : ")\n");
    text += "{\n" + locals;
    for (const std::string& call : calls)
        text += call;
    out->Vertex = text + copies + "}\n";
    return true;
}

}
