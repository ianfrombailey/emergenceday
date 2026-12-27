// draws: the state of the context as the backend takes it, and the kinds of primitives the host does not have made into triangles.
#include "GfxPrivate.h"
#include "UnSceneRenderTargets.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace gfx = port::gfx;

namespace {

enum EDevicePrimitive : DWORD { Prim_LineList = 2, Prim_TriangleList = 4, Prim_TriangleFan = 5, Prim_TriangleStrip = 6, Prim_RectList = 8, Prim_QuadList = 13 };

constexpr char TextShaderMark[] = {'H', 'L', 'S', 'L'};
constexpr uint32_t BackendStreams = 4; // the streams a vertex shader of the backend reads

// the layout of a declaration, with the streams it uses numbered without gaps
struct FLayout {
    std::vector<gfx::VertexElement> Elements;
    gfx::VertexLayout Layout{};
    std::vector<DWORD> Streams; // the stream of the context for each of the backend
};

const FLayout& GetLayout(const FRHIVertexDeclaration* declaration)
{
    static std::unordered_map<const FRHIVertexDeclaration*, FLayout> layouts; // a declaration is never freed
    static const FRHIVertexDeclaration* lastOf = nullptr;
    static const FLayout* last = nullptr;
    if (declaration == lastOf && last)
        return *last;
    const auto [found, isNew] = layouts.try_emplace(declaration);
    FLayout& layout = found->second;
    lastOf = declaration;
    last = &layout;
    if (!isNew)
        return layout;
    // the elements are sorted by stream, the last one is the end mark
    for (INT i = 0; i < declaration->Layout.Num - 1; i++) {
        const FDeviceVertexElement& element = declaration->Layout.Elements[i];
        if (layout.Streams.empty() || layout.Streams.back() != element.Stream)
            layout.Streams.push_back(element.Stream);
        // the bytes of an array come out of a big endian word in reverse, those of a packed normal were put in as a word
        constexpr DWORD formatBytes = 6, usageNormal = 3, usageTangent = 6, usageBinormal = 7;
        constexpr DWORD swizzleShift = 10, swizzleMask = 0xfff, inOrder = 0x688, reversed = 0x53;
        DWORD type = element.Type;
        const bool packed = element.Usage == usageNormal || element.Usage == usageTangent || element.Usage == usageBinormal;
        if ((type & 0x3f) == formatBytes && (type >> swizzleShift & swizzleMask) == inOrder && !packed)
            type = (type & ~(swizzleMask << swizzleShift)) | reversed << swizzleShift;
        layout.Elements.push_back({static_cast<uint32_t>(layout.Streams.size() - 1), element.Offset, type, element.Usage, element.UsageIndex});
    }
    if (layout.Streams.size() > BackendStreams)
        std::fprintf(stderr, "gfx: a vertex layout of %zu streams\n", layout.Streams.size());
    layout.Layout = {layout.Elements.data(), static_cast<uint32_t>(layout.Elements.size())};
    return layout;
}

// the same code comes in many materials, they share one shader of the backend
struct FSharedShader {
    gfx::Shader Shader = nullptr;
    QWORD Key = 0;
    INT Users = 0;
};
std::mutex SharedShaderLock;
std::unordered_map<QWORD, FSharedShader> SharedShaders;

// the shaders the levels of the game draw with. scratch runs with EDAY_SHADER_KEYS=file collect them
constexpr QWORD UsedShaderKeys[] = {
#include "ShaderKeys.inc"
};
// those among them that the first frames of a level need
constexpr QWORD FirstShaderKeys[] = {
#include "ShaderKeysFirst.inc"
};
// frames shown since a shader was last loaded
std::atomic<int> FramesSinceLoad{0};
constexpr int NumFirstFrames = 30;

QWORD GetShaderKey(const std::vector<BYTE>& code)
{
    QWORD hash = 0xcbf29ce484222325;
    for (const BYTE byte : code)
        hash = (hash ^ byte) * 0x100000001b3;
    return hash;
}

FSharedShader* FindOrMakeShader(const std::vector<BYTE>& code, bool pixel)
{
    const QWORD key = GetShaderKey(code);
    const std::lock_guard<std::mutex> guard(SharedShaderLock);
    FSharedShader& shared = SharedShaders[key];
    if (!shared.Shader) {
        shared.Shader = gfx::CreateShader(pixel, code.data());
        shared.Key = key;
    }
    shared.Users++;
    return &shared;
}

// development aid: the keys of the shaders that are drawn with, a line each at the end of the file
void LogShaderKey(QWORD key)
{
    static FILE* const file = std::getenv("EDAY_SHADER_KEYS") ? std::fopen(std::getenv("EDAY_SHADER_KEYS"), "a") : nullptr;
    if (!file)
        return;
    std::fprintf(file, "0x%016llx,%s\n", static_cast<unsigned long long>(key), FramesSinceLoad < NumFirstFrames ? " // first" : "");
    std::fflush(file);
}

gfx::Shader GetDeviceShader(const FRHIShader* shader, bool pixel)
{
    if (!shader)
        return nullptr;
    if (!shader->DeviceShader) {
        const auto* const header = shader->Header.GetData();
        const auto* const microcode = shader->Microcode.GetData();
        std::vector<BYTE> code;
        // a shader made from text has only its mark in front of the text
        const bool isText = !std::memcmp(header, TextShaderMark, sizeof(TextShaderMark));
        code.assign(header, header + (isText ? sizeof(TextShaderMark) : shader->Header.Num()));
        code.insert(code.end(), microcode, microcode + shader->Microcode.Num());
        FSharedShader* const shared = FindOrMakeShader(code, pixel);
        shader->DeviceShader = shared;
        if (!isText)
            LogShaderKey(shared->Key);
    }
    return static_cast<const FSharedShader*>(shader->DeviceShader)->Shader;
}

void SetRenderState(const FCommandContextRHI& context, gfx::RenderState& to)
{
    const FRHIDepthState& depth = context.DepthState;
    to.ZEnable = depth.ZEnable;
    to.ZWrite = depth.ZWriteEnable;
    to.ZFunc = depth.ZFunc;

    constexpr DWORD stencilBits = 0xff;
    const FRHIStencilState& stencil = context.StencilState;
    to.StencilEnable = stencil.StencilEnable;
    to.StencilTwoSided = stencil.TwoSidedEnable;
    to.StencilFunc = stencil.StencilFunc;
    to.StencilFail = stencil.StencilFail;
    to.StencilZFail = stencil.StencilZFail;
    to.StencilPass = stencil.StencilPass;
    to.BackStencilFunc = stencil.BackStencilFunc;
    to.BackStencilFail = stencil.BackStencilFail;
    to.BackStencilZFail = stencil.BackStencilZFail;
    to.BackStencilPass = stencil.BackStencilPass;
    to.StencilRef = to.BackStencilRef = stencil.StencilRef & stencilBits;
    to.StencilMask = to.BackStencilMask = stencil.StencilReadMask & stencilBits;
    to.StencilWriteMask = to.BackStencilWriteMask = stencil.StencilWriteMask & stencilBits;

    to.CullMode = context.RasterizerState.CullMode;
    to.FillMode = context.RasterizerState.FillMode;
    to.DepthBias = context.RasterizerState.DepthBias;
    to.SlopeBias = context.RasterizerState.SlopeScaleDepthBias;

    const FRHIBlendState& blend = context.BlendState;
    to.AlphaTest = blend.AlphaTestEnable;
    to.AlphaFunc = blend.AlphaFunc;
    to.AlphaRef = static_cast<float>(blend.AlphaRef) / 255.f;
    // the parts of the alpha count on their own, the colour of such a state is one and zero
    to.AlphaBlend = blend.AlphaBlendEnable || blend.SeparateAlphaBlendEnable;
    to.SeparateAlpha = blend.SeparateAlphaBlendEnable;
    to.BlendOp = blend.BlendOp;
    to.SrcBlend = blend.SrcBlend;
    to.DestBlend = blend.DestBlend;
    to.BlendOpAlpha = blend.BlendOpAlpha;
    to.SrcBlendAlpha = blend.SrcBlendAlpha;
    to.DestBlendAlpha = blend.DestBlendAlpha;
    to.ColorWrite[0] = context.ColorWriteMask;

    // the range of the formats that the host keeps in wider ones
    constexpr DWORD format16_16Edram = 13, format16_16_16_16Edram = 14, format10Float = 63;
    const FRHISurface* const target = GRenderTargets.RenderTarget;
    const DWORD format = target ? target->DeviceFormat & 0x3f : 0;
    to.ColorMin[0] = -65504.f;
    to.ColorMax[0] = 65504.f;
    if (format == format10Float) {
        to.ColorMin[0] = 0.f;
        to.ColorMax[0] = 31.875f;
    }
    else if (format == format16_16Edram || format == format16_16_16_16Edram) {
        to.ColorMin[0] = -32.f;
        to.ColorMax[0] = 32.f;
    }

    const FViewportRHI& viewport = GRenderTargets.Viewport;
    const float values[6] = {static_cast<float>(viewport.X) + GRenderTargets.ViewportOffsetX, static_cast<float>(viewport.Y) + GRenderTargets.ViewportOffsetY, static_cast<float>(viewport.Width),
                             static_cast<float>(viewport.Height), viewport.MinZ, viewport.MaxZ};
    std::copy_n(values, 6, to.Viewport);
    to.Scissor = GRenderTargets.bScissorEnabled;
    std::copy_n(GRenderTargets.ScissorRect, 4, to.ScissorRect);
}

void SetSampler(const FRHISamplerState& from, gfx::SamplerState& to)
{
    constexpr uint32_t lastLevel = 13;
    constexpr DWORD filterLinear = 1;
    to = {};
    to.AddressU = from.AddressU;
    to.AddressV = from.AddressV;
    to.AddressW = from.AddressW;
    to.MagFilter = from.MagFilter;
    // the most anisotropy is left at the device's 1, so the anisotropic filter is a linear one
    to.MinFilter = std::min(from.MinFilter, filterLinear);
    to.MipFilter = from.MipFilter;
    to.MaxAnisotropy = 1;
    to.MipMax = lastLevel;
}

// the state of the draw under way. it stays from draw to draw, so only what changed is made again: just its streams start empty
gfx::DrawState& NewDraw()
{
    static gfx::DrawState state = {};
    std::fill(std::begin(state.Streams), std::end(state.Streams), gfx::Stream{});
    return state;
}

// whether what SetRenderState reads differs from the last draw's
bool HasOtherState(const FCommandContextRHI& context)
{
    static DWORD state, targets;
    if (state == context.StateStamp && targets == GRenderTargets.Stamp)
        return false;
    state = context.StateStamp;
    targets = GRenderTargets.Stamp;
    return true;
}

// everything but the streams. false when there is nothing to draw with or to.
bool SetDrawState(const FCommandContextRHI& context, gfx::DrawState& state)
{
    static const uint32_t noBools[8] = {};
    state.Targets[0] = GetDeviceTexture(GRenderTargets.RenderTarget);
    state.DepthTarget = GetDeviceTexture(GRenderTargets.DepthStencil);
    state.VertexShader = GetDeviceShader(context.VertexShader, false);
    state.PixelShader = GetDeviceShader(context.PixelShader, true);
    if (!state.VertexShader || !context.Declaration || (!state.Targets[0] && !state.DepthTarget) || (context.PixelShader && !state.PixelShader))
        return false;
    // a slot the shader does not read may name a texture that is gone
    const uint32_t textures = state.PixelShader ? gfx::ShaderTextures(state.PixelShader) : 0;
    for (uint32_t i = 0; i < std::size(context.Samplers); i++) {
        const FCommandContextRHI::FSampler& sampler = context.Samplers[i];
        const gfx::Texture texture = textures >> i & 1 ? GetDeviceTexture(sampler.Texture) : nullptr;
#if defined(__vita__)
        // (marks stay until a draw is written: the backend takes them then)
        state.TexturesSet |= static_cast<uint32_t>(texture != state.Textures[i]) << i;
#else
        SetSampler(sampler.State, state.Samplers[i]);
#endif
        state.Textures[i] = texture;
    }
    state.VertexConstants = context.VertexShaderConstants[0];
    state.PixelConstants = context.PixelShaderConstants[0];
    state.BoolConstants = noBools;
#if defined(__vita__)
    if (HasOtherState(context)) {
        SetRenderState(context, state.State);
        // (0 means not counted)
        static uint32_t counted = 0;
        state.StateAt = ++counted ? counted : ++counted;
    }
    static_assert(sizeof(uint64_t) == sizeof(QWORD));
    state.VertexChanged = reinterpret_cast<uint64_t*>(context.ChangedVertexConstants);
    state.PixelChanged = reinterpret_cast<uint64_t*>(context.ChangedPixelConstants);
    // (the samplers of slots the shader does not read are nobody's: theirs stay marked until one does)
    const DWORD samplers = textures & context.ChangedSamplers;
    for (DWORD left = samplers; left; left &= left - 1) {
        const INT i = __builtin_ctz(left);
        SetSampler(context.Samplers[i].State, state.Samplers[i]);
    }
    context.ChangedSamplers &= ~samplers;
    state.SamplersSet |= samplers;
    // dev aid: EDAY_CHECK_STAMPS=1 makes everything anew and says what the marks missed
    static const bool checks = std::getenv("EDAY_CHECK_STAMPS") != nullptr;
    if (checks) {
        static gfx::DrawState fresh;
        static DWORD told;
        SetRenderState(context, fresh.State);
        bool same = !std::memcmp(&fresh.State, &state.State, sizeof(state.State));
        for (DWORD left = textures & 0xffff; left; left &= left - 1) {
            const INT i = __builtin_ctz(left);
            SetSampler(context.Samplers[i].State, fresh.Samplers[i]);
            same = same && !std::memcmp(&fresh.Samplers[i], &state.Samplers[i], sizeof(gfx::SamplerState));
        }
        static DWORD draws;
        draws++;
        if (!same ? ++told <= 24 : draws % 100000 == 0)
            std::fprintf(stderr, "state marks: %s after %u draws, %u missed\n", same ? "good" : "MISSED", static_cast<unsigned>(draws), static_cast<unsigned>(told));
    }
#else
    SetRenderState(context, state.State);
#endif
    return true;
}

bool SetStreams(const FCommandContextRHI& context, const FLayout& layout, gfx::DrawState& state)
{
    state.Layout = &layout.Layout;
    for (size_t i = 0; i < std::min<size_t>(layout.Streams.size(), BackendStreams); i++) {
        const FCommandContextRHI::FStream& from = context.Streams[layout.Streams[i]];
        if (!from.Buffer)
            return false;
        gfx::Stream& to = state.Streams[i];
        to.Data = from.Buffer->Data;
        to.Size = from.Buffer->Size;
        to.Stride = from.Stride * 4;
        to.BigEndian = false;
        to.Id = from.Buffer->Id;
        to.Generation = from.Buffer->Generation;
        to.Turns = from.Buffer->bPreSkinned;
        to.Offset = 0;
    }
    return true;
}
// vertices the cpu has skinned are drawn with the short form of their vertex shader (the backend goes back to the shader itself
// where it has no program of the form)
void UsePreSkinnedForm([[maybe_unused]] const FCommandContextRHI& context, [[maybe_unused]] const FLayout& layout, [[maybe_unused]] gfx::DrawState& state)
{
#if defined(__vita__)
    for (size_t i = 0; i < std::min<size_t>(layout.Streams.size(), BackendStreams); i++)
        if (context.Streams[layout.Streams[i]].Buffer->bPreSkinned) {
            if (const gfx::Shader form = gfx::PreSkinnedForm(state.VertexShader))
                state.VertexShader = form;
            return;
        }
#endif
}
void SetImmediateStream(const FLayout& layout, const void* vertices, INT count, INT stride, gfx::DrawState& state)
{
    state.Layout = &layout.Layout;
    gfx::Stream& to = state.Streams[0];
    to = {};
    to.Data = vertices;
    to.Size = static_cast<size_t>(count) * static_cast<size_t>(stride);
    to.Stride = static_cast<uint32_t>(stride);
}

// the corners of fans and quads as triangles
template <class GetCorner>
void MakeTriangles(DWORD type, INT count, std::vector<uint32_t>& indices, GetCorner corner)
{
    indices.clear();
    if (type == Prim_TriangleFan) {
        for (INT i = 2; i < count; i++)
            for (const INT at : {0, i - 1, i})
                indices.push_back(corner(at));
        return;
    }
    for (INT i = 0; i + 3 < count; i += 4)
        for (const INT at : {i, i + 1, i + 2, i, i + 2, i + 3})
            indices.push_back(corner(at));
}
bool NeedsTriangles(DWORD type) { return type == Prim_TriangleFan || type == Prim_QuadList; }
std::vector<uint32_t> TriangleIndices; // only the rendering thread draws

// three corners of each rectangle are given. the one across the longest side has the right angle, the fourth lies opposite of it.
void MakeRectangles(const BYTE* vertices, INT count, INT stride, const FLayout& layout, std::vector<BYTE>& triangles)
{
    const auto readFloat = [](const BYTE* at) {
        float value;
        std::memcpy(&value, at, sizeof(value));
        return value;
    };
    const size_t size = static_cast<size_t>(stride);
    size_t positionAt = 0;
    for (const gfx::VertexElement& element : layout.Elements)
        if (element.Usage == 0)
            positionAt = element.Offset;
    triangles.resize(static_cast<size_t>(count / 3) * 6 * size);
    BYTE* to = triangles.data();
    for (INT rectangle = 0; rectangle < count / 3; rectangle++, vertices += 3 * size) {
        const auto getLength = [&](INT a, INT b) {
            const float x = readFloat(vertices + a * size + positionAt) - readFloat(vertices + b * size + positionAt);
            const float y = readFloat(vertices + a * size + positionAt + 4) - readFloat(vertices + b * size + positionAt + 4);
            return x * x + y * y;
        };
        const float lengths[3] = {getLength(1, 2), getLength(2, 0), getLength(0, 1)};
        const size_t right = static_cast<size_t>(std::max_element(lengths, lengths + 3) - lengths);
        const BYTE* const corner = vertices + right * size;
        const BYTE* const next = vertices + (right + 1) % 3 * size;
        const BYTE* const last = vertices + (right + 2) % 3 * size;
        for (const BYTE* from : {corner, next, last, last, next, last}) {
            std::memcpy(to, from, size);
            to += size;
        }
        for (const gfx::VertexElement& element : layout.Elements) {
            const DWORD format = element.Type & 0x3f;
            const DWORD floats = format == 0x24 ? 1 : format == 0x25 ? 2 : format == 0x39 ? 3 : format == 0x26 ? 4 : 0;
            for (DWORD i = 0; i < floats; i++) {
                const size_t at = element.Offset + i * 4;
                const float value = readFloat(next + at) + readFloat(last + at) - readFloat(corner + at);
                std::memcpy(to - size + at, &value, sizeof(value));
            }
        }
    }
}
void DrawRectangles(gfx::DrawState& state, const FLayout& layout, const void* vertices, INT count, INT stride)
{
    static std::vector<BYTE> triangles;
    MakeRectangles(static_cast<const BYTE*>(vertices), count, stride, layout, triangles);
    const INT numVertices = count / 3 * 6;
    SetImmediateStream(layout, triangles.data(), numVertices, stride, state);
    gfx::Draw(state, Prim_TriangleList, 0, static_cast<uint32_t>(numVertices));
}
void ReportPrimitive(const char* what)
{
    static int told = 0;
    if (told++ < 4)
        std::fprintf(stderr, "gfx: %s are not drawn\n", what);
}

uint32_t ReadIndex(const void* indices, INT indexStride, INT at)
{
    return indexStride == 2 ? static_cast<const WORD*>(indices)[at] : static_cast<const DWORD*>(indices)[at];
}


// ---- a light in the first draw of what it lights (UnSceneRenderTargets.h LightInFirstDraw) ----
#if defined(__vita__)
// a light's draw of a primitive, kept: its shaders and what they were given
struct FLightDraw {
    const void* Primitive;
    const void* Light;
    const FRHIBuffer* Indices;
    INT First, Count, Base;
    const FRHIVertexShader* VertexShader;
    const FRHIPixelShader* PixelShader;
    FCommandContextRHI::FSampler Samplers[16];
    FLOAT Vertex[gfx::SecondRegister][4], Pixel[gfx::SecondRegister][4];
    bool bTaken;
};
struct FJoinedDraw {
    const void* Primitive;
    const void* Light;
    const FRHIBuffer* Indices;
    INT First, Count;
};
enum class ELightMode { None, Capturing, Taking, LightPass };
ELightMode LightMode = ELightMode::None;
const void* LightPrimitive;
const void* LightOfDraws;
std::vector<FLightDraw> LightDraws;
size_t NumLightDraws;
// (a kept draw is 8.6 KB: the registers of both stages. the most a frame keeps is 0.8 MB of main memory, taken once)
constexpr size_t MostLightDraws = 96;
// a bit for each kept draw's primitive or element, by its address: most first draws have no kept draw and are done at once
QWORD KeptMarks[16];
size_t MarkOf(const void* primitive) { return (reinterpret_cast<size_t>(primitive) >> 4) * 2654435761u >> 22 & 1023; }
std::vector<FJoinedDraw> JoinedDraws;
struct {
    DWORD Frames, Kept, Joined, Apart, Skipped;
} LightCounts;

bool IsCapturingLight() { return LightMode == ELightMode::Capturing; }

// a light's draw while they are kept (true: not drawn), or one of its pass that was joined before (true: left out)
bool TakeLightDraw(const FCommandContextRHI* context, const FRHIBuffer* indices, DWORD type, INT firstIndex, INT count, INT baseVertex)
{
    if (LightMode == ELightMode::LightPass) {
        for (const FJoinedDraw& joined : JoinedDraws)
            if (joined.Primitive == LightPrimitive && joined.Light == LightOfDraws && joined.Indices == indices && joined.First == firstIndex && joined.Count == count) {
                LightCounts.Skipped++;
                return true;
            }
        return false;
    }
    if (LightMode != ELightMode::Capturing)
        return false;
    if (count <= 0 || !indices || NeedsTriangles(type) || type == Prim_RectList || !context->VertexShader || !context->PixelShader)
        return true;
    if (NumLightDraws >= MostLightDraws)
        return true;
    if (LightDraws.empty())
        LightDraws.resize(MostLightDraws);
    KeptMarks[MarkOf(LightPrimitive) >> 6] |= 1ull << (MarkOf(LightPrimitive) & 63);
    FLightDraw& kept = LightDraws[NumLightDraws++];
    kept.Primitive = LightPrimitive;
    kept.Light = LightOfDraws;
    kept.Indices = indices;
    kept.First = firstIndex;
    kept.Count = count;
    kept.Base = baseVertex;
    kept.VertexShader = context->VertexShader;
    kept.PixelShader = context->PixelShader;
    std::copy(std::begin(context->Samplers), std::end(context->Samplers), kept.Samplers);
    std::memcpy(kept.Vertex, context->VertexShaderConstants, sizeof(kept.Vertex));
    std::memcpy(kept.Pixel, context->PixelShaderConstants, sizeof(kept.Pixel));
    kept.bTaken = false;
    LightCounts.Kept++;
    return true;
}

// a primitive's own draw: with a kept light's draw of the same triangles it becomes one draw of both pairs of shaders
void JoinLightDraw(FCommandContextRHI* context, gfx::DrawState& state, const FRHIBuffer* indices, INT firstIndex, INT count, INT baseVertex)
{
    if (LightMode != ELightMode::Taking || !(KeptMarks[MarkOf(LightPrimitive) >> 6] >> (MarkOf(LightPrimitive) & 63) & 1))
        return;
    for (size_t i = 0; i < NumLightDraws; i++) {
        FLightDraw& kept = LightDraws[i];
        if (kept.bTaken || kept.Primitive != LightPrimitive || kept.Indices != indices || kept.First != firstIndex || kept.Count != count || kept.Base != baseVertex)
            continue;
        kept.bTaken = true;
        const gfx::Shader vertex = GetDeviceShader(kept.VertexShader, false), pixel = GetDeviceShader(kept.PixelShader, true);
        if (!vertex || !pixel)
            break;
        gfx::Texture textures[gfx::PixelSamplers] = {};
        const uint32_t read = gfx::ShaderTextures(pixel);
        for (uint32_t s = 0; s < gfx::PixelSamplers; s++)
            if (read >> s & 1)
                textures[s] = GetDeviceTexture(kept.Samplers[s].Texture);
        const gfx::MergedShaders* const merged = gfx::MergeShaders(state, vertex, pixel, textures);
        if (!merged) {
            LightCounts.Apart++;
            break;
        }
        const uint32_t own = gfx::ShaderTextures(state.PixelShader);
        state.VertexShader = merged->Vertex;
        state.PixelShader = merged->Pixel;
        for (uint32_t s = 0; s < gfx::PixelSamplers; s++) {
            const uint32_t slot = merged->Slots[s];
            if (slot == 0xff)
                continue;
            // (a texture both pairs read is read through the first pair's sampler as it is set)
            if ((own >> slot & 1) && state.Textures[slot] == textures[s])
                continue;
            state.Textures[slot] = textures[s];
            SetSampler(kept.Samplers[s].State, state.Samplers[slot]);
            context->ChangedSamplers |= 1u << slot;
            state.SamplersSet |= 1u << slot;
            state.TexturesSet |= 1u << slot;
        }
        // the light's constants behind the console's registers (only those that differ are marked for the backend)
        for (const uint16_t reg : merged->VertexRegisters)
            FCommandContextRHI::WriteRegisters(context->VertexShaderConstants, context->ChangedVertexConstants, static_cast<INT>(gfx::SecondRegister + reg), kept.Vertex[reg], 1);
        for (const uint16_t reg : merged->PixelRegisters)
            FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, static_cast<INT>(gfx::SecondRegister + reg), kept.Pixel[reg], 1);
        JoinedDraws.push_back({LightPrimitive, kept.Light, indices, firstIndex, count});
        LightCounts.Joined++;
        break;
    }
}
#else
bool IsCapturingLight() { return false; }
bool TakeLightDraw(const FCommandContextRHI*, const FRHIBuffer*, DWORD, INT, INT, INT) { return false; }
void JoinLightDraw(FCommandContextRHI*, gfx::DrawState&, const FRHIBuffer*, INT, INT, INT) {}
#endif

}

#if defined(__vita__)
UBOOL LightInFirstDraw::IsOn()
{
    static const UBOOL bOff = std::getenv("EDAY_LIGHT_PASSES") != nullptr;
    return !bOff;
}
void LightInFirstDraw::BeginFrame()
{
    JoinedDraws.clear();
    NumLightDraws = 0;
    LightMode = ELightMode::None;
    if (++LightCounts.Frames >= 600) {
        if (LightCounts.Kept)
            std::fprintf(stderr, "light in the first draw, a frame of %u: %u draws of lights kept, %u joined with the first draw, %u left apart, %u left out of the light passes\n",
                         static_cast<unsigned>(LightCounts.Frames), static_cast<unsigned>(LightCounts.Kept / LightCounts.Frames), static_cast<unsigned>(LightCounts.Joined / LightCounts.Frames),
                         static_cast<unsigned>(LightCounts.Apart / LightCounts.Frames), static_cast<unsigned>(LightCounts.Skipped / LightCounts.Frames));
        LightCounts = {};
    }
}
void LightInFirstDraw::BeginCapture(const void* primitive, const void* light, UBOOL bMore)
{
    LightMode = ELightMode::Capturing;
    LightPrimitive = primitive;
    LightOfDraws = light;
    if (!bMore) {
        NumLightDraws = 0;
        std::memset(KeptMarks, 0, sizeof(KeptMarks));
    }
}
void LightInFirstDraw::SetElement(const void* element) { LightPrimitive = element; }
void LightInFirstDraw::BeginElements() { LightMode = ELightMode::Taking; }
void LightInFirstDraw::EndElements()
{
    LightMode = ELightMode::None;
    NumLightDraws = 0;
}
void LightInFirstDraw::BeginLightElements(const void* light)
{
    LightMode = light ? ELightMode::LightPass : ELightMode::None;
    LightOfDraws = light;
}
void LightInFirstDraw::EndCapture() { LightMode = ELightMode::None; }
void LightInFirstDraw::SetPrimitive(const void* primitive)
{
    LightMode = primitive ? ELightMode::Taking : ELightMode::None;
    LightPrimitive = primitive;
    if (!primitive)
        NumLightDraws = 0;
}
void LightInFirstDraw::SetLightPass(const void* light, const void* primitive)
{
    LightMode = light && primitive ? ELightMode::LightPass : ELightMode::None;
    LightPrimitive = primitive;
    LightOfDraws = light;
}
#else
UBOOL LightInFirstDraw::IsOn() { return 0; }
void LightInFirstDraw::BeginFrame() {}
void LightInFirstDraw::BeginCapture(const void*, const void*, UBOOL) {}
void LightInFirstDraw::SetElement(const void*) {}
void LightInFirstDraw::BeginElements() {}
void LightInFirstDraw::EndElements() {}
void LightInFirstDraw::BeginLightElements(const void*) {}
void LightInFirstDraw::EndCapture() {}
void LightInFirstDraw::SetPrimitive(const void*) {}
void LightInFirstDraw::SetLightPass(const void*, const void*) {}
#endif

void CountShownFrame() { FramesSinceLoad++; }

namespace Xdk {

// 82618278: the backend translates the text, so the code is the text behind a header like that of the compiled ones
void CompileShader(const char* source, const char*, TArray<BYTE>& code)
{
    const DWORD textSize = static_cast<DWORD>(std::strlen(source)) + 1;
    constexpr DWORD headerSize = 3 * sizeof(DWORD);
    code.Empty();
    code.AddZeroed(static_cast<INT>(headerSize + textSize));
    std::memcpy(&code(0), TextShaderMark, sizeof(TextShaderMark));
    const DWORD sizes[2] = {__builtin_bswap32(headerSize), __builtin_bswap32(textSize)};
    std::memcpy(&code(4), sizes, sizeof(sizes));
    std::memcpy(&code(headerSize), source, textSize);
}

bool ReadsTexture([[maybe_unused]] const FRHIPixelShader* shader, [[maybe_unused]] DWORD sampler)
{
#if defined(__vita__)
    return !shader || (gfx::TexturesOf(GetDeviceShader(shader, true)) >> sampler & 1);
#else
    return true;
#endif
}

FRHIPixelShader* GetOwnPixelShader([[maybe_unused]] const char* cgText, [[maybe_unused]] DWORD constants, [[maybe_unused]] DWORD textures,
                                   [[maybe_unused]] DWORD interpolators)
{
#if defined(__vita__)
    const gfx::Shader shader = gfx::OwnPixelShader(cgText, constants, textures, interpolators);
    if (!shader)
        return nullptr;
    static std::unordered_map<const char*, FRHIPixelShader*> made;
    FRHIPixelShader*& kept = made[cgText];
    if (!kept) {
        // (the object the renderer binds; its device shader is there already, so nothing is made from the stand-in code)
        TArray<BYTE> code;
        CompileShader("own", nullptr, code);
        kept = new FRHIPixelShader(code);
        FSharedShader* const shared = new FSharedShader;
        shared->Shader = shader;
        shared->Users = 1;
        kept->DeviceShader = shared;
    }
    return kept;
#else
    return nullptr;
#endif
}

void ReleaseShader(FRHIShader& shader)
{
    if (!shader.DeviceShader)
        return;
    const std::lock_guard<std::mutex> guard(SharedShaderLock);
    FSharedShader* const shared = static_cast<FSharedShader*>(shader.DeviceShader);
    shader.DeviceShader = nullptr;
    if (--shared->Users)
        return;
    if (shared->Shader)
        gfx::DestroyShader(shared->Shader);
    SharedShaders.erase(QWORD(shared->Key));
}
void PrepareShader(const TArray<BYTE>& code, UBOOL isPixel)
{
    // the size of the part that describes it and of the microcode behind that part, big endian
    DWORD sizes[2];
    if (code.Num() < static_cast<INT>(sizeof(DWORD) + sizeof(sizes)) || !std::memcmp(code.GetData(), TextShaderMark, sizeof(TextShaderMark)))
        return;
    std::memcpy(sizes, code.GetData() + sizeof(DWORD), sizeof(sizes));
    const DWORD size = __builtin_bswap32(sizes[0]) + __builtin_bswap32(sizes[1]);
    if (size > static_cast<DWORD>(code.Num()))
        return;
    const std::vector<BYTE> bytes(code.GetData(), code.GetData() + size);
    const QWORD key = GetShaderKey(bytes);
    FramesSinceLoad = 0;
    static const bool isOff = std::getenv("EDAY_NO_COMPILE_AHEAD") != nullptr; // development aid
    if (isOff)
        return;
    if (!std::binary_search(std::begin(UsedShaderKeys), std::end(UsedShaderKeys), key))
        return;
    {
        const std::lock_guard<std::mutex> guard(SharedShaderLock);
        if (SharedShaders.count(key))
            return;
    }
    // it stays for the next level that has it
    if (const FSharedShader* const shared = FindOrMakeShader(bytes, isPixel); shared->Shader)
        gfx::CompileAhead(shared->Shader, std::binary_search(std::begin(FirstShaderKeys), std::end(FirstShaderKeys), key));
}
void ReleaseBuffer(FRHIBuffer& buffer) { gfx::ForgetBuffer(buffer.Id); }
void PrepareBufferWrite([[maybe_unused]] FRHIBuffer& buffer)
{
#if defined(__vita__)
    // the gpu reads the buffers where they are
    if (gfx::GWaits.ForBuffer)
        gfx::GWaits.ForBuffer(buffer.Id);
#endif
}
void BeginLevelLoad([[maybe_unused]] const TCHAR* map)
{
#if defined(__vita__)
    std::string name;
    for (; *map; map++)
        name += static_cast<char>(*map);
    gfx::WarmLevel(name.c_str());
#endif
}
void EndLevelLoad()
{
#if defined(__vita__)
    gfx::LevelShown();
#endif
}

// 8222da48
void DrawVertices(FCommandContextRHI* context, DWORD type, INT firstVertex, INT count)
{
    if (IsCapturingLight())
        return;
    gfx::DrawState& state = NewDraw();
    if (count <= 0 || !SetDrawState(*context, state))
        return;
    const FLayout& layout = GetLayout(context->Declaration);
    if (!SetStreams(*context, layout, state))
        return;
    if (type == Prim_RectList) {
        if (layout.Streams.size() != 1)
            return ReportPrimitive("rectangles from more than one stream");
        const FCommandContextRHI::FStream& stream = context->Streams[layout.Streams[0]];
        const INT stride = static_cast<INT>(stream.Stride * 4);
        return DrawRectangles(state, layout, stream.Buffer->Data + static_cast<size_t>(firstVertex) * static_cast<size_t>(stride), count, stride);
    }
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, TriangleIndices, [&](INT at) { return static_cast<uint32_t>(firstVertex + at); });
        return gfx::DrawIndexed(state, Prim_TriangleList, TriangleIndices.data(), sizeof(uint32_t), static_cast<uint32_t>(TriangleIndices.size()));
    }
    gfx::Draw(state, type, static_cast<uint32_t>(firstVertex), static_cast<uint32_t>(count));
}

// 8222de50
void DrawIndexedVertices(FCommandContextRHI* context, const FRHIBuffer* indices, DWORD type, INT firstIndex, INT count, INT baseVertex)
{
    if (count <= 0 || !indices)
        return;
    // (past the end of the list lies other memory, whose numbers would send the gpu far outside the vertices)
    if (firstIndex < 0 || (static_cast<QWORD>(firstIndex) + static_cast<QWORD>(count)) * indices->Stride > indices->Size) {
        static DWORD told;
        if (++told <= 24 || !(told & (told - 1)))
            std::fprintf(stderr, "draw past its indices, left out (time %u): %d from %d, buffer %llu has %u bytes, %u an index\n", static_cast<unsigned>(told),
                         static_cast<int>(count), static_cast<int>(firstIndex), static_cast<unsigned long long>(indices->Id), static_cast<unsigned>(indices->Size),
                         static_cast<unsigned>(indices->Stride));
        return;
    }
    if (TakeLightDraw(context, indices, type, firstIndex, count, baseVertex))
        return;
    gfx::DrawState& state = NewDraw();
    if (!SetDrawState(*context, state) || !SetStreams(*context, GetLayout(context->Declaration), state))
        return;
    if (type == Prim_RectList)
        return ReportPrimitive("rectangles with indices");
    UsePreSkinnedForm(*context, GetLayout(context->Declaration), state);
    JoinLightDraw(context, state, indices, firstIndex, count, baseVertex);
    const INT stride = static_cast<INT>(indices->Stride);
    const BYTE* const first = indices->Data + static_cast<size_t>(firstIndex) * indices->Stride;
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, TriangleIndices, [&](INT at) { return ReadIndex(first, stride, at) + static_cast<uint32_t>(baseVertex); });
        return gfx::DrawIndexed(state, Prim_TriangleList, TriangleIndices.data(), sizeof(uint32_t), static_cast<uint32_t>(TriangleIndices.size()));
    }
    const gfx::IndexSource source = {indices->Data, indices->Size, indices->Stride, false, indices->Id, indices->Generation};
#if defined(__vita__)
    // the 32 bit ones made new each frame are copied: letting go of one that the gpu reads would wait for it
    const bool stays = indices->Stride == sizeof(WORD) || indices->bExternalData;
#else
    constexpr bool stays = true;
#endif
    if (stays && gfx::DrawIndexedBuffer(state, type, source, static_cast<uint32_t>(firstIndex), static_cast<uint32_t>(count), baseVertex))
        return;
    if (!baseVertex)
        return gfx::DrawIndexed(state, type, first, indices->Stride, static_cast<uint32_t>(count));
    TriangleIndices.resize(static_cast<size_t>(count));
    for (INT i = 0; i < count; i++)
        TriangleIndices[static_cast<size_t>(i)] = ReadIndex(first, stride, i) + static_cast<uint32_t>(baseVertex);
    gfx::DrawIndexed(state, type, TriangleIndices.data(), sizeof(uint32_t), static_cast<uint32_t>(count));
}

// 8222cff8
void DrawImmediateVertices(FCommandContextRHI* context, DWORD type, INT count, const void* vertices, INT stride)
{
    if (IsCapturingLight())
        return;
    gfx::DrawState& state = NewDraw();
    if (count <= 0 || !SetDrawState(*context, state))
        return;
    const FLayout& layout = GetLayout(context->Declaration);
    if (type == Prim_RectList)
        return DrawRectangles(state, layout, vertices, count, stride);
    SetImmediateStream(layout, vertices, count, stride, state);
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, TriangleIndices, [](INT at) { return static_cast<uint32_t>(at); });
        return gfx::DrawIndexed(state, Prim_TriangleList, TriangleIndices.data(), sizeof(uint32_t), static_cast<uint32_t>(TriangleIndices.size()));
    }
    gfx::Draw(state, type, 0, static_cast<uint32_t>(count));
}

// 8222d4f8
void DrawImmediateIndexedVertices(FCommandContextRHI* context, DWORD type, INT minVertex, INT numVertices, INT count, const void* indices,
                                  INT indexStride, const void* vertices, INT vertexStride)
{
    if (IsCapturingLight())
        return;
    gfx::DrawState& state = NewDraw();
    if (count <= 0 || !SetDrawState(*context, state))
        return;
    if (type == Prim_RectList)
        return ReportPrimitive("rectangles with indices");
    SetImmediateStream(GetLayout(context->Declaration), vertices, numVertices, vertexStride, state);
    const auto corner = [&](INT at) { return ReadIndex(indices, indexStride, at) - static_cast<uint32_t>(minVertex); };
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, TriangleIndices, corner);
        type = Prim_TriangleList;
    }
    else {
        TriangleIndices.resize(static_cast<size_t>(count));
        for (INT i = 0; i < count; i++)
            TriangleIndices[static_cast<size_t>(i)] = corner(i);
    }
    gfx::DrawIndexed(state, type, TriangleIndices.data(), sizeof(uint32_t), static_cast<uint32_t>(TriangleIndices.size()));
}

}
