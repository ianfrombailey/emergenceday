// draws: the state of the context as the backend takes it, and the kinds of primitives the host does not have made into triangles.
#include "GfxPrivate.h"
#include "UnSceneRenderTargets.h"
#if defined(__vita__)
#include "../Vita/VitaPort.h"
#include "PortSplit.h"
#endif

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
#if defined(__vita__)
const char* (*GDescribeDrawn)(); // set by the scene
#endif

namespace {

enum EDevicePrimitive : DWORD { Prim_LineList = 2, Prim_TriangleList = 4, Prim_TriangleFan = 5, Prim_TriangleStrip = 6, Prim_RectList = 8, Prim_QuadList = 13 };

constexpr char TextShaderMark[] = {'H', 'L', 'S', 'L'};
constexpr uint32_t BackendStreams = 4; // the streams a vertex shader of the backend reads

// who draws (FCommandContextRHI::Recorder)
#if defined(__vita__)
constexpr INT NumRecorders = 3;
#else
constexpr INT NumRecorders = 1;
#endif

// the layout of a declaration, with the streams it uses numbered without gaps
struct FLayout {
    std::vector<gfx::VertexElement> Elements;
    gfx::VertexLayout Layout{};
    std::vector<DWORD> Streams; // the stream of the context for each of the backend
};

const FLayout& GetLayout(const FRHIVertexDeclaration* declaration, INT recorder)
{
    // (each recorder has its own place to look first)
    static struct {
        const FRHIVertexDeclaration* Of;
        const FLayout* Layout;
    } held[NumRecorders][64];
    auto& mine = held[recorder][reinterpret_cast<size_t>(declaration) / 16 % 64];
    if (mine.Of == declaration && mine.Layout)
        return *mine.Layout;
    static std::mutex lock;
    const std::lock_guard<std::mutex> guard(lock);
    static std::unordered_map<const FRHIVertexDeclaration*, FLayout> layouts; // a declaration is never freed
    const auto [found, isNew] = layouts.try_emplace(declaration);
    FLayout& layout = found->second;
    mine = {declaration, &layout};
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
        // (the second recording thread looks whether it is there)
        __atomic_store_n(&shader->DeviceShader, static_cast<void*>(shared), __ATOMIC_RELEASE);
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

// what each recorder has of its own
struct FRecorder {
    gfx::DrawState State = {};
    std::vector<uint32_t> TriangleIndices;
    // the stamps State was made with
    DWORD StateStamp = 0, TargetStamp = 0;
    bool bStateKnown = false;
    uint32_t StatesCounted = 0;
};
FRecorder Recorders[NumRecorders];

// the state of the draw under way. it stays from draw to draw, so only what changed is made again: just its streams start empty
gfx::DrawState& NewDraw(const FCommandContextRHI& context)
{
    gfx::DrawState& state = Recorders[context.Recorder].State;
    std::fill(std::begin(state.Streams), std::end(state.Streams), gfx::Stream{});
    return state;
}

#if defined(__vita__)
// whether what SetRenderState reads differs from the last draw's
bool HasOtherState(const FCommandContextRHI& context)
{
    FRecorder& recorder = Recorders[context.Recorder];
    if (recorder.bStateKnown && recorder.StateStamp == context.StateStamp && recorder.TargetStamp == GRenderTargets.Stamp)
        return false;
    recorder.bStateKnown = true;
    recorder.StateStamp = context.StateStamp;
    recorder.TargetStamp = GRenderTargets.Stamp;
    return true;
}
// a list of shared draws takes only what is ready: what needs something made is given back, and the chunk is drawn again by the
// thread that may make it
bool TakesOnlyReady(const gfx::DrawState& state) { return state.List && state.List->OnlyReady; }
bool IsGivenBack(const gfx::DrawState& state) { return TakesOnlyReady(state) && state.List->Refused; }
bool GiveBack(const gfx::DrawState& state)
{
    if (!TakesOnlyReady(state))
        return false;
    state.List->Refused = true;
    return true;
}
bool IsOnDevice(const FRHIShader* shader) { return !shader || __atomic_load_n(&shader->DeviceShader, __ATOMIC_ACQUIRE); }
#else
bool IsGivenBack(const gfx::DrawState&) { return false; }
#endif

// a draw that is lost here, or one before it with the same pixel shader on the gpu thread: whose it is, in the log
#if defined(__vita__)
using port::vita::LeftOut;
void NameLoss(const gfx::DrawState& state, INT triangles)
{
    const uint32_t pixel = state.PixelShader ? gfx::ShaderId(state.PixelShader) : 0;
    // (only the rendering thread knows whose draw it is)
    if (__builtin_expect(port::vita::WantsName(pixel), 0) && !GiveBack(state))
        port::vita::NameLeftOut(pixel, static_cast<uint32_t>(triangles), GDescribeDrawn ? GDescribeDrawn() : "a thing without a name");
}
void Lose(const gfx::DrawState& state, LeftOut why, INT triangles)
{
    if (GiveBack(state))
        return;
    port::vita::LeaveOut(why, state.PixelShader ? gfx::ShaderId(state.PixelShader) : 0);
    NameLoss(state, triangles);
}
#else
enum class LeftOut { NoState, NoVertices, WrongKind };
void NameLoss(const gfx::DrawState&, INT) {}
void Lose(const gfx::DrawState&, LeftOut, INT) {}
#endif

// everything but the streams. false when there is nothing to draw with or to.
bool SetDrawState(const FCommandContextRHI& context, gfx::DrawState& state)
{
    static const uint32_t noBools[8] = {};
#if defined(__vita__)
    const bool onlyReady = TakesOnlyReady(state);
    if (onlyReady && (state.List->Refused || !IsOnDevice(context.VertexShader) || !IsOnDevice(context.PixelShader)))
        return !GiveBack(state);
#endif
    state.Targets[0] = GetDeviceTexture(GRenderTargets.RenderTarget);
    state.DepthTarget = GetDeviceTexture(GRenderTargets.DepthStencil);
    state.VertexShader = GetDeviceShader(context.VertexShader, false);
    state.PixelShader = GetDeviceShader(context.PixelShader, true);
    if (!state.VertexShader || !context.Declaration || (!state.Targets[0] && !state.DepthTarget) || (context.PixelShader && !state.PixelShader)) {
        Lose(state, LeftOut::NoState, 0);
        return false;
    }
    // a slot the shader does not read may name a texture that is gone
    const uint32_t textures = state.PixelShader ? gfx::ShaderTextures(state.PixelShader) : 0;
    for (uint32_t i = 0; i < std::size(context.Samplers); i++) {
        const FCommandContextRHI::FSampler& sampler = context.Samplers[i];
#if defined(__vita__)
        const gfx::Texture texture = !(textures >> i & 1) || !sampler.Texture ? nullptr : onlyReady ? GetReadyTexture(sampler.Texture) : GetDeviceTexture(sampler.Texture);
        if (onlyReady && !texture && textures >> i & 1 && sampler.Texture)
            return !GiveBack(state);
        // (marks stay until a draw is written: the backend takes them then)
        state.TexturesSet |= static_cast<uint32_t>(texture != state.Textures[i]) << i;
#else
        const gfx::Texture texture = textures >> i & 1 ? GetDeviceTexture(sampler.Texture) : nullptr;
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
        uint32_t& counted = Recorders[context.Recorder].StatesCounted;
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
        if (!from.Buffer) {
            Lose(state, LeftOut::NoVertices, 0);
            return false;
        }
        gfx::Stream& to = state.Streams[i];
        to.Data = from.Buffer->Data;
        to.Size = from.Buffer->Size;
        to.Stride = from.Stride * 4;
        to.BigEndian = false;
        to.Id = from.Buffer->bCopiedToDraw ? 0 : from.Buffer->Id;
        to.Generation = from.Buffer->Generation;
        to.Turns = from.Buffer->bPreSkinned && !from.Buffer->bCopiedToDraw;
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
            if (GiveBack(state))
                return;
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
    const FRHIVertexDeclaration* Declaration;
    const FRHIVertexShader* VertexShader;
    const FRHIPixelShader* PixelShader;
    FCommandContextRHI::FSampler Samplers[16];
    FLOAT Vertex[gfx::SecondRegister][4], Pixel[gfx::SecondRegister][4];
};
// what a kept draw is looked up by, apart from its registers: every draw that a light reaches goes through all of them
struct FLightKey {
    const void* Primitive;
    const void* Light;
    const FRHIBuffer* Indices;
    INT First, Count, Base;
    bool bTaken;
};
struct FJoinedDraw {
    const void* Primitive;
    const void* Light;
    const FRHIBuffer* Indices;
    INT First, Count, Base;
};
enum class ELightMode { None, Capturing, Taking, LightPass };
// (a kept draw is 8.6 KB: the registers of both stages. the most the placed meshes of a frame keep is 1.2 MB of main memory, taken once)
constexpr size_t MostLightDraws = 144;
// the kept draws of the placed meshes, or of the moving thing under way
struct FKeptLights {
    const size_t Step; // so many more are made room for at a time
    std::vector<FLightDraw> Draws{};
    size_t Num = 0;
    FLightKey Keys[MostLightDraws]{};
    // a bit for each kept draw's primitive or element, by its address: most first draws have no kept draw and are done at once
    QWORD Marks[16]{};

    static size_t MarkOf(const void* primitive) { return (reinterpret_cast<size_t>(primitive) >> 4) * 2654435761u >> 22 & 1023; }
    void Mark(const void* primitive) { Marks[MarkOf(primitive) >> 6] |= 1ull << (MarkOf(primitive) & 63); }
    bool IsMarked(const void* primitive) const { return Marks[MarkOf(primitive) >> 6] >> (MarkOf(primitive) & 63) & 1; }
};
FKeptLights PlacedLights{MostLightDraws}, MovingLights{16};
struct FLightCounts {
    DWORD Kept, Joined, Apart, Skipped, ByLights[gfx::MostJoinedLights + 1], Pairs, Full, OwnStream;
};
// where a recorder is with the lights
struct FLightRecorder {
    ELightMode Mode = ELightMode::None;
    const void* Primitive = nullptr;
    const void* Light = nullptr;
    FKeptLights* Kept = &PlacedLights;
    std::vector<FJoinedDraw> Joined;
    FLightCounts Counts{};
    // what the chunk under way took, for when it is given back
    std::vector<FLightKey*> Taken;
    size_t JoinedBefore = 0;
    FLightCounts CountsBefore{};
};
FLightRecorder LightRecorders[NumRecorders];
DWORD LightFrames;

bool IsCapturingLight(const FCommandContextRHI* context) { return LightRecorders[context->Recorder].Mode == ELightMode::Capturing; }

// whether the first draw's vertices have all that a light's shader is given: a baked shadow that is a number a vertex comes from a
// stream of its own, which only the light's pass sets
bool HasElementsOf(const FRHIVertexDeclaration* first, const FRHIVertexDeclaration* light, INT recorder)
{
    if (first == light)
        return true;
    const std::vector<gfx::VertexElement>&has = GetLayout(first, recorder).Elements, &needs = GetLayout(light, recorder).Elements;
    return std::all_of(needs.begin(), needs.end(), [&](const gfx::VertexElement& need) {
        return std::any_of(has.begin(), has.end(), [&](const gfx::VertexElement& one) { return one.Usage == need.Usage && one.UsageIndex == need.UsageIndex; });
    });
}

// a light's draw while they are kept (true: not drawn), or one of its pass that was joined before (true: left out)
bool TakeLightDraw(const FCommandContextRHI* context, const FRHIBuffer* indices, DWORD type, INT firstIndex, INT count, INT baseVertex)
{
    FLightRecorder& at = LightRecorders[context->Recorder];
    if (at.Mode == ELightMode::LightPass) {
        for (const FLightRecorder& recorder : LightRecorders)
            for (const FJoinedDraw& joined : recorder.Joined)
                if (joined.Primitive == at.Primitive && joined.Light == at.Light && joined.Indices == indices && joined.First == firstIndex && joined.Count == count &&
                    joined.Base == baseVertex) {
                    at.Counts.Skipped++;
                    return true;
                }
        return false;
    }
    if (at.Mode != ELightMode::Capturing)
        return false;
    if (count <= 0 || !indices || NeedsTriangles(type) || type == Prim_RectList || !context->VertexShader || !context->PixelShader)
        return true;
    FKeptLights& lights = *at.Kept;
    if (lights.Num >= MostLightDraws) {
        at.Counts.Full++;
        return true;
    }
    if (lights.Num >= lights.Draws.size())
        lights.Draws.resize(std::min(lights.Num + lights.Step, MostLightDraws));
    lights.Mark(at.Primitive);
    lights.Keys[lights.Num] = {at.Primitive, at.Light, indices, firstIndex, count, baseVertex, false};
    FLightDraw& kept = lights.Draws[lights.Num++];
    kept.Declaration = context->Declaration;
    kept.VertexShader = context->VertexShader;
    kept.PixelShader = context->PixelShader;
    std::copy(std::begin(context->Samplers), std::end(context->Samplers), kept.Samplers);
    std::memcpy(kept.Vertex, context->VertexShaderConstants, sizeof(kept.Vertex));
    std::memcpy(kept.Pixel, context->PixelShaderConstants, sizeof(kept.Pixel));
    at.Counts.Kept++;
    return true;
}

// a light's register given to the draw. one the light's own draw was not given either is 0
void GiveVertexRegister(FCommandContextRHI* context, INT to, const FLOAT* value)
{
    static constexpr FLOAT zero[4] = {};
    DWORD first;
    std::memcpy(&first, value, sizeof(first));
    context->TouchVertexRegisters(to, 1);
    FCommandContextRHI::WriteRegisters(context->VertexShaderConstants, context->ChangedVertexConstants, to, first == FCommandContextRHI::UntouchedRegister ? zero : value, 1);
}
void GivePixelRegister(FCommandContextRHI* context, INT to, const FLOAT* value)
{
    static constexpr FLOAT zero[4] = {};
    DWORD first;
    std::memcpy(&first, value, sizeof(first));
    FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, to, first == FCommandContextRHI::UntouchedRegister ? zero : value, 1);
}

// what a joined shader reads of a light's own textures and registers, given to the draw
void GiveLightTextures(FCommandContextRHI* context, gfx::DrawState& state, const FLightDraw& kept, const gfx::Texture* textures, const uint8_t* slots, uint32_t own)
{
    for (uint32_t s = 0; s < gfx::PixelSamplers; s++) {
        const uint32_t slot = slots[s];
        // (a texture both pairs read is read through the first pair's sampler as it is set)
        if (slot == 0xff || ((own >> slot & 1) && state.Textures[slot] == textures[s]))
            continue;
        state.Textures[slot] = textures[s];
        SetSampler(kept.Samplers[s].State, state.Samplers[slot]);
        context->ChangedSamplers |= 1u << slot;
        state.SamplersSet |= 1u << slot;
        state.TexturesSet |= 1u << slot;
    }
}
// one light by the older way, whose texts older packages have
bool JoinOneLight(FCommandContextRHI* context, gfx::DrawState& state, const FLightDraw& kept, const gfx::LightPair& light, bool* waits)
{
    const gfx::MergedShaders* const merged = gfx::MergeShaders(state, light.Vertex, light.Pixel, light.Textures, waits);
    if (!merged)
        return false;
    const uint32_t own = gfx::ShaderTextures(state.PixelShader);
    state.VertexShader = merged->Vertex;
    state.PixelShader = merged->Pixel;
    GiveLightTextures(context, state, kept, light.Textures, merged->Slots, own);
    // the light's constants behind the console's registers (only those that differ are marked for the backend)
    for (const uint16_t reg : merged->VertexRegisters)
        GiveVertexRegister(context, static_cast<INT>(gfx::SecondRegister + reg), kept.Vertex[reg]);
    for (const uint16_t reg : merged->PixelRegisters)
        GivePixelRegister(context, static_cast<INT>(gfx::SecondRegister + reg), kept.Pixel[reg]);
    return true;
}

// a primitive's own draw: with the kept draws of its lights over the same triangles it becomes one draw of all their shaders.
// EDAY_JOIN_ONE_LIGHT=1: of the first light only, the older way
void JoinLightDraw(FCommandContextRHI* context, gfx::DrawState& state, const FRHIBuffer* indices, INT firstIndex, INT count, INT baseVertex)
{
    FLightRecorder& at = LightRecorders[context->Recorder];
    if (at.Mode != ELightMode::Taking || !at.Kept->IsMarked(at.Primitive))
        return;
    FKeptLights& all = *at.Kept;
    static const bool oneLight = std::getenv("EDAY_JOIN_ONE_LIGHT") != nullptr;
    const FLightDraw* found[gfx::MostJoinedLights];
    const void* foundLights[gfx::MostJoinedLights];
    gfx::LightPair lights[gfx::MostJoinedLights];
    gfx::Texture textures[gfx::MostJoinedLights][gfx::PixelSamplers] = {};
    uint32_t num = 0;
    for (size_t i = 0; i < all.Num && num < (oneLight ? 1 : gfx::MostJoinedLights); i++) {
        FLightKey& key = all.Keys[i];
        // (the primitive first: bTaken of another one's is written by the thread that draws it)
        if (key.Primitive != at.Primitive || key.bTaken || key.Indices != indices || key.First != firstIndex || key.Count != count || key.Base != baseVertex)
            continue;
        // (a two sided thing has a second draw of the same triangles: that one takes the light's second)
        if (std::find(foundLights, foundLights + num, key.Light) != foundLights + num)
            continue;
        key.bTaken = true;
        if (TakesOnlyReady(state))
            at.Taken.push_back(&key);
        const FLightDraw& kept = all.Draws[i];
        if (!HasElementsOf(context->Declaration, kept.Declaration, context->Recorder)) {
            at.Counts.OwnStream++;
            continue;
        }
        if (TakesOnlyReady(state) && (!IsOnDevice(kept.VertexShader) || !IsOnDevice(kept.PixelShader)))
            return void(GiveBack(state));
        gfx::LightPair& light = lights[num];
        light.Vertex = GetDeviceShader(kept.VertexShader, false);
        light.Pixel = GetDeviceShader(kept.PixelShader, true);
        if (!light.Vertex || !light.Pixel)
            continue;
        const uint32_t read = gfx::ShaderTextures(light.Pixel);
        for (uint32_t s = 0; s < gfx::PixelSamplers; s++)
            if (const FRHITexture* const texture = read >> s & 1 ? kept.Samplers[s].Texture : nullptr) {
                textures[num][s] = TakesOnlyReady(state) ? GetReadyTexture(texture) : GetDeviceTexture(texture);
                if (!textures[num][s] && GiveBack(state))
                    return;
            }
        light.Textures = textures[num];
        light.VertexConstants = kept.Vertex[0];
        light.PixelConstants = kept.Pixel[0];
        foundLights[num] = key.Light;
        found[num++] = &kept;
    }
    if (!num)
        return;
    // the order of the lights goes by their shaders, so that the same kinds of light always give the same joined text
    const auto after = [&](uint32_t a, uint32_t b) {
        const uint64_t pixelA = gfx::ShaderContent(lights[a].Pixel), pixelB = gfx::ShaderContent(lights[b].Pixel);
        return pixelA != pixelB ? pixelA > pixelB : gfx::ShaderContent(lights[a].Vertex) > gfx::ShaderContent(lights[b].Vertex);
    };
    for (uint32_t i = 1; i < num; i++)
        for (uint32_t k = i; k && after(k - 1, k); k--) {
            std::swap(found[k - 1], found[k]);
            std::swap(foundLights[k - 1], foundLights[k]);
            std::swap(lights[k - 1], lights[k]);
            std::swap(textures[k - 1], textures[k]);
            lights[k - 1].Textures = textures[k - 1];
            lights[k].Textures = textures[k];
        }
    uint32_t joined = oneLight ? 0 : num;
    const gfx::JoinedLights* made = nullptr;
    bool waits = false;
    while (joined && !IsGivenBack(state) && !(made = gfx::JoinLights(state, lights, joined, &waits)))
        joined--;
    if (IsGivenBack(state))
        return;
    if (made) {
        const uint32_t own = gfx::ShaderTextures(state.PixelShader);
        state.VertexShader = made->Vertex;
        state.PixelShader = made->Pixel;
        for (uint32_t i = 0; i < joined; i++)
            GiveLightTextures(context, state, *found[i], textures[i], made->Slots[i], own);
        for (const gfx::JoinedLights::Register& reg : made->VertexRegisters)
            GiveVertexRegister(context, reg.To, found[reg.Light]->Vertex[reg.From]);
        for (const gfx::JoinedLights::Register& reg : made->PixelRegisters)
            GivePixelRegister(context, reg.To, found[reg.Light]->Pixel[reg.From]);
        at.Counts.ByLights[joined]++;
    } else if (JoinOneLight(context, state, *found[0], lights[0], &waits)) {
        joined = 1;
        at.Counts.Pairs++;
    }
    for (uint32_t i = 0; i < joined; i++)
        at.Joined.push_back({at.Primitive, foundLights[i], indices, firstIndex, count, baseVertex});
    at.Counts.Joined += joined;
    at.Counts.Apart += num - joined;
}
#else
bool IsCapturingLight(const FCommandContextRHI*) { return false; }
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
    static FLightCounts LightCounts;
    for (FLightRecorder& recorder : LightRecorders) {
        recorder.Joined.clear();
        recorder.Mode = ELightMode::None;
        static_assert(sizeof(FLightCounts) % sizeof(DWORD) == 0);
        DWORD* const sum = reinterpret_cast<DWORD*>(&LightCounts);
        const DWORD* const more = reinterpret_cast<const DWORD*>(&recorder.Counts);
        for (size_t i = 0; i < sizeof(FLightCounts) / sizeof(DWORD); i++)
            sum[i] += more[i];
        recorder.Counts = {};
    }
    PlacedLights.Num = MovingLights.Num = 0;
    if (++LightFrames >= 600) {
        if (LightCounts.Kept)
            std::fprintf(stderr, "light in the first draw, a frame of %u: %u draws of lights kept, %u joined with the first draw, %u left apart, %u left out of the light passes\n",
                         static_cast<unsigned>(LightFrames), static_cast<unsigned>(LightCounts.Kept / LightFrames), static_cast<unsigned>(LightCounts.Joined / LightFrames),
                         static_cast<unsigned>(LightCounts.Apart / LightFrames), static_cast<unsigned>(LightCounts.Skipped / LightFrames));
        if (LightCounts.Kept)
            std::fprintf(stderr, "lights in the first draw, draws a frame: %.1f with one light, %.1f with two, %.1f with three, %.1f with one the older way; %.1f lights not kept for want of room, %.1f left to their pass for a baked shadow of their own\n",
                         static_cast<double>(LightCounts.ByLights[1]) / LightFrames, static_cast<double>(LightCounts.ByLights[2]) / LightFrames,
                         static_cast<double>(LightCounts.ByLights[3]) / LightFrames, static_cast<double>(LightCounts.Pairs) / LightFrames,
                         static_cast<double>(LightCounts.Full) / LightFrames, static_cast<double>(LightCounts.OwnStream) / LightFrames);
        LightCounts = {};
        LightFrames = 0;
    }
}
void LightInFirstDraw::BeginCapture(const void* primitive, const void* light, UBOOL bMore)
{
    FLightRecorder& at = LightRecorders[0];
    at.Mode = ELightMode::Capturing;
    at.Primitive = primitive;
    at.Light = light;
    // (the elements of the lists name themselves. theirs stay while a moving thing's come and go)
    at.Kept = primitive ? &MovingLights : &PlacedLights;
    if (!bMore) {
        at.Kept->Num = 0;
        std::memset(at.Kept->Marks, 0, sizeof(at.Kept->Marks));
    }
}
void LightInFirstDraw::SetElement(const FCommandContextRHI* context, const void* element) { LightRecorders[context->Recorder].Primitive = element; }
void LightInFirstDraw::BeginElements()
{
    for (FLightRecorder& recorder : LightRecorders) {
        recorder.Mode = ELightMode::Taking;
        recorder.Kept = &PlacedLights;
    }
}
void LightInFirstDraw::EndElements()
{
    for (FLightRecorder& recorder : LightRecorders)
        recorder.Mode = ELightMode::None;
    PlacedLights.Num = 0;
}
void LightInFirstDraw::BeginLightElements(const void* light)
{
    LightRecorders[0].Mode = light ? ELightMode::LightPass : ELightMode::None;
    LightRecorders[0].Light = light;
}
void LightInFirstDraw::EndCapture() { LightRecorders[0].Mode = ELightMode::None; }
void LightInFirstDraw::SetPrimitive(const void* primitive)
{
    FLightRecorder& at = LightRecorders[0];
    at.Mode = primitive ? ELightMode::Taking : ELightMode::None;
    at.Primitive = primitive;
    at.Kept = &MovingLights;
    if (!primitive)
        MovingLights.Num = 0;
}
void LightInFirstDraw::SetLightPass(const void* light, const void* primitive)
{
    FLightRecorder& at = LightRecorders[0];
    at.Mode = light && primitive ? ELightMode::LightPass : ELightMode::None;
    at.Primitive = primitive;
    at.Light = light;
}

// ---- draws shared with a second recording thread (UnSceneRenderTargets.h TwoRecorders) ----
namespace {
constexpr DWORD ContextSamplers = 0xffff;

struct {
    TwoRecorders::FDrawChunk Draw;
    void* Of;
    // the states of the pass as they were when the chunks were given out: the rendering thread changes its own meanwhile
    FRHIBlendState BlendState;
    FRHIDepthState DepthState;
    FRHIRasterizerState RasterizerState;
    FRHIStencilState StencilState;
    DWORD ColorWriteMask;
    FCommandContextRHI::EHiStencil HiStencil;
    FCommandContextRHI::FSampler Samplers[16];
} SharedDraws;

// the registers hold no value anymore, so whatever is written into one is sent: other draws come between. those that wait to be
// sent stay
void ForgetRegisters(FCommandContextRHI& context)
{
    DWORD untouched[4];
    std::fill(std::begin(untouched), std::end(untouched), FCommandContextRHI::UntouchedRegister);
    const auto forget = [&](FLOAT (*registers)[4], const FCommandContextRHI::FChangedRegisters& waiting) {
        for (INT i = 0; i < FCommandContextRHI::NumShaderConstants; i++)
            if (!(waiting[i / 64] >> i % 64 & 1))
                std::memcpy(registers[i], untouched, sizeof(untouched));
    };
    context.StillBonesAt = -1;
    forget(context.VertexShaderConstants, context.ChangedVertexConstants);
    forget(context.PixelShaderConstants, context.ChangedPixelConstants);
}
// the recorder goes on in another list (null: the ring) and gives all that its next draw reads
void RestartRecorder(const FCommandContextRHI& context, gfx::DrawList* list)
{
    FRecorder& recorder = Recorders[context.Recorder];
    recorder.State.List = list;
    recorder.bStateKnown = false;
    std::fill_n(recorder.State.Textures, std::size(context.Samplers), reinterpret_cast<gfx::Texture>(~size_t(0)));
    recorder.State.TexturesSet = recorder.State.SamplersSet = ContextSamplers;
    context.ChangedSamplers = ~0u;
}
void DrawSharedChunk(void*, uint32_t chunk, int recorder, gfx::DrawList* list)
{
    static FCommandContextRHI* const contexts[NumRecorders] = {nullptr, new FCommandContextRHI, new FCommandContextRHI};
    FCommandContextRHI& context = *contexts[recorder];
    context.Recorder = recorder;
    std::memset(context.ChangedVertexConstants, 0, sizeof(context.ChangedVertexConstants));
    std::memset(context.ChangedPixelConstants, 0, sizeof(context.ChangedPixelConstants));
    ForgetRegisters(context);
    context.BlendState = SharedDraws.BlendState;
    context.DepthState = SharedDraws.DepthState;
    context.RasterizerState = SharedDraws.RasterizerState;
    context.StencilState = SharedDraws.StencilState;
    context.ColorWriteMask = SharedDraws.ColorWriteMask;
    context.HiStencil = SharedDraws.HiStencil;
    std::copy(std::begin(SharedDraws.Samplers), std::end(SharedDraws.Samplers), context.Samplers);
    context.StateStamp++;
    RestartRecorder(context, list);
    FLightRecorder& lights = LightRecorders[recorder];
    lights.Taken.clear();
    lights.JoinedBefore = lights.Joined.size();
    lights.CountsBefore = lights.Counts;
    SharedDraws.Draw(SharedDraws.Of, static_cast<INT>(chunk), &context);
    if (list && list->Refused) {
        // (as if it had not been drawn: the next one that draws it finds its lights again)
        for (FLightKey* const key : lights.Taken)
            key->bTaken = false;
        lights.Joined.resize(lights.JoinedBefore);
        lights.Counts = lights.CountsBefore;
    }
    Recorders[recorder].State.List = nullptr;
}
}
UBOOL TwoRecorders::Begin(FCommandContextRHI* context, INT numChunks, FDrawChunk draw, void* of)
{
    if (GRenderTargets.RenderTarget)
        GetDeviceTexture(GRenderTargets.RenderTarget);
    if (GRenderTargets.DepthStencil)
        GetDeviceTexture(GRenderTargets.DepthStencil);
    SharedDraws.Draw = draw;
    SharedDraws.Of = of;
    SharedDraws.BlendState = context->BlendState;
    SharedDraws.DepthState = context->DepthState;
    SharedDraws.RasterizerState = context->RasterizerState;
    SharedDraws.StencilState = context->StencilState;
    SharedDraws.ColorWriteMask = context->ColorWriteMask;
    SharedDraws.HiStencil = context->HiStencil;
    std::copy(std::begin(context->Samplers), std::end(context->Samplers), SharedDraws.Samplers);
    gfx::DrawList* const own = port::split::Begin({DrawSharedChunk, nullptr, static_cast<uint32_t>(numChunks)});
    if (!own)
        return 0;
    ForgetRegisters(*context);
    RestartRecorder(*context, own);
    LightRecorders[0].Mode = ELightMode::None;
    return 1;
}
void TwoRecorders::Poll() { port::split::Poll(); }
void TwoRecorders::End()
{
    port::split::End();
    Recorders[0].State.List = nullptr;
}
UBOOL TwoRecorders::IsGivenBack(const FCommandContextRHI* context) { return ::IsGivenBack(Recorders[context->Recorder].State); }
UBOOL TwoRecorders::GiveBackUnready(const FCommandContextRHI* context, const FShader* vertexShader, const FShader* pixelShader)
{
    const gfx::DrawState& state = Recorders[context->Recorder].State;
    if (!TakesOnlyReady(state))
        return 0;
    const bool ready = vertexShader && pixelShader && vertexShader->bInitialized && pixelShader->bInitialized && vertexShader->VertexShaderRHI.Reference &&
                       pixelShader->PixelShaderRHI.Reference && IsOnDevice(vertexShader->VertexShaderRHI.Reference) && IsOnDevice(pixelShader->PixelShaderRHI.Reference);
    return !ready && GiveBack(state);
}
#else
UBOOL LightInFirstDraw::IsOn() { return 0; }
void LightInFirstDraw::BeginFrame() {}
void LightInFirstDraw::BeginCapture(const void*, const void*, UBOOL) {}
void LightInFirstDraw::SetElement(const FCommandContextRHI*, const void*) {}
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
        // the map keeps it: a bound shader state that is purged gives its reference back
        kept->AddRef();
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

const char* GetOwnPixelShaderFault([[maybe_unused]] const char* cgText, DWORD* leftOut)
{
    *leftOut = 0;
#if defined(__vita__)
    uint32_t count = 0;
    const char* const why = gfx::OwnPixelShaderFault(cgText, &count);
    *leftOut = count;
    return why;
#else
    return nullptr;
#endif
}

#if defined(__vita__)
// the renderer's object for a form the backend made of one of the game's shaders
static FRHIPixelShader* GetFormShader(gfx::Shader shader)
{
    static std::mutex lock;
    static std::unordered_map<gfx::Shader, FRHIPixelShader*> made;
    const std::lock_guard<std::mutex> guard(lock);
    FRHIPixelShader*& kept = made[shader];
    if (!kept) {
        // (as for the port's own texts: the device shader is there already)
        TArray<BYTE> code;
        CompileShader("own", nullptr, code);
        kept = new FRHIPixelShader(code);
        // the map keeps it: a bound shader state that is purged gives its reference back
        kept->AddRef();
        FSharedShader* const shared = new FSharedShader;
        shared->Shader = shader;
        shared->Users = 1;
        kept->DeviceShader = shared;
    }
    return kept;
}
#endif
FRHIPixelShader* GetBentPixelShader([[maybe_unused]] const FRHIPixelShader* original, [[maybe_unused]] DWORD pixelRegister, [[maybe_unused]] DWORD* sampler)
{
#if defined(__vita__)
    uint32_t slot = 0;
    const gfx::Shader shader = gfx::BentPixelShader(GetDeviceShader(original, true), pixelRegister, &slot);
    *sampler = slot;
    return shader ? GetFormShader(shader) : nullptr;
#else
    return nullptr;
#endif
}
FRHIPixelShader* GetSceneFreePixelShader([[maybe_unused]] const FRHIPixelShader* original, [[maybe_unused]] DWORD scene, [[maybe_unused]] DWORD depth)
{
#if defined(__vita__)
    const gfx::Shader shader = gfx::SceneFreePixelShader(GetDeviceShader(original, true), scene, depth);
    return shader ? GetFormShader(shader) : nullptr;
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
#if !defined(__vita__)
    // (on the vita the device shader and its programs stay: without the record the next level's copy would be a new shader with
    // programs of its own)
    if (shared->Shader)
        gfx::DestroyShader(shared->Shader);
    SharedShaders.erase(QWORD(shared->Key));
#endif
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
void ReleaseBuffer(FRHIBuffer& buffer)
{
#if defined(__vita__)
    if (buffer.bExternalData)
        return gfx::ForgetPlacedBuffer(buffer.Id, buffer.Data, buffer.Size);
#endif
    gfx::ForgetBuffer(buffer.Id);
}
bool FreeBufferLater([[maybe_unused]] FRHIBuffer& buffer, [[maybe_unused]] void (*release)(void*))
{
#if defined(__vita__)
    return gfx::GWaits.FreeLater && gfx::GWaits.FreeLater(buffer.Id, buffer.Data, buffer.Size, release, true);
#else
    return false;
#endif
}
void PrepareBufferWrite([[maybe_unused]] FRHIBuffer& buffer)
{
#if defined(__vita__)
    // a small one the gpu still reads goes on in new memory with what it holds, the old goes back when the gpu is past it
    if (gfx::GWaits.FreeLater && !buffer.bExternalData && !buffer.bPreSkinned && buffer.Size && buffer.Size <= 256 * 1024 && !gfx::IsBufferPast(buffer.Id))
        if (BYTE* const memory = static_cast<BYTE*>(GMalloc->PhysicalAlloc((buffer.Size + 3) & ~3u, 1))) {
            BYTE* const old = buffer.Data;
            std::memcpy(memory, old, buffer.Size);
            if (gfx::GWaits.FreeLater(buffer.Id, old, buffer.Size, [](void* freed) { GMalloc->PhysicalFree(freed); }, false)) {
                buffer.Data = memory;
                return;
            }
            GMalloc->PhysicalFree(memory);
        }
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
void BeginPackageLoad([[maybe_unused]] const TCHAR* package)
{
#if defined(__vita__)
    std::string name;
    for (; *package; package++)
        name += static_cast<char>(*package);
    gfx::WarmPackage(name.c_str());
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
    if (IsCapturingLight(context))
        return;
    gfx::DrawState& state = NewDraw(*context);
    std::vector<uint32_t>& triangles = Recorders[context->Recorder].TriangleIndices;
    if (count <= 0 || !SetDrawState(*context, state))
        return;
    const FLayout& layout = GetLayout(context->Declaration, context->Recorder);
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
        MakeTriangles(type, count, triangles, [&](INT at) { return static_cast<uint32_t>(firstVertex + at); });
        return gfx::DrawIndexed(state, Prim_TriangleList, triangles.data(), sizeof(uint32_t), static_cast<uint32_t>(triangles.size()));
    }
    gfx::Draw(state, type, static_cast<uint32_t>(firstVertex), static_cast<uint32_t>(count));
}

#if defined(__vita__) && defined(EDAY_CENSUS)
// census only: a draw of skinned vertices that would come out torn, by its shader's form, its bones and its vertices
static void CheckSkinnedDraw(const FCommandContextRHI& context, const gfx::DrawState& state, const FRHIBuffer* indices, INT firstIndex, INT count, INT baseVertex)
{
    const FLayout& layout = GetLayout(context.Declaration, context.Recorder);
    const FRHIBuffer* skinned = nullptr;
    DWORD stride = 0;
    for (size_t i = 0; i < std::min<size_t>(layout.Streams.size(), BackendStreams); i++)
        if (const FCommandContextRHI::FStream& stream = context.Streams[layout.Streams[i]]; stream.Buffer && stream.Buffer->bPreSkinned) {
            skinned = stream.Buffer;
            stride = stream.Stride * 4;
        }
    if (!skinned || !stride)
        return;
    static std::atomic<DWORD> longs{0}, bones{0}, places{0};
    const auto tell = [&](std::atomic<DWORD>& told, const char* what, double value) {
        if (const DWORD n = ++told; n <= 40 || !(n & (n - 1)))
            std::fprintf(stderr, "torn draw: %s (%g), time %u, recorder %d, %d indices from %d, buffer %llu, %s\n", what, value, static_cast<unsigned>(n), static_cast<int>(context.Recorder),
                         static_cast<int>(count), static_cast<int>(firstIndex), static_cast<unsigned long long>(skinned->Id), GDescribeDrawn ? GDescribeDrawn() : "?");
    };
    if (gfx::PreSkinnedForm(state.VertexShader) != state.VertexShader && gfx::PreSkinnedForm(state.VertexShader)) {
        tell(longs, "the long shader", context.StillBonesAt);
        if (context.StillBonesAt < 0)
            tell(bones, "bones written over", 0);
        else
            for (INT b = 0; b < FCommandContextRHI::NumStillBones; b++)
                for (INT c = 0; c < 4; c++)
                    if (const FLOAT is = context.VertexShaderConstants[context.StillBonesAt + b][c]; is != (c == b % 3 ? 1.f : 0.f))
                        return tell(bones, "a bone that moves", b);
    }
    FLOAT low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
    for (INT i = 0; i < count; i += 5) {
        const size_t at = (static_cast<size_t>(ReadIndex(indices->Data + static_cast<size_t>(firstIndex) * indices->Stride, static_cast<INT>(indices->Stride), i)) + static_cast<size_t>(baseVertex)) * stride;
        if (at + 12 > skinned->Size)
            return tell(places, "a vertex past the end", static_cast<double>(at));
        FLOAT place[3];
        std::memcpy(place, skinned->Data + at, sizeof(place));
        for (INT c = 0; c < 3; c++) {
            if (!(std::fabs(place[c]) < 1.e6f))
                return tell(places, "a vertex that is no number", i);
            low[c] = std::min(low[c], place[c]);
            high[c] = std::max(high[c], place[c]);
        }
    }
    const FLOAT size = std::max({high[0] - low[0], high[1] - low[1], high[2] - low[2]});
    // (each part against what it was the last time)
    static struct {
        const FRHIBuffer* Indices;
        INT First, Count;
        FLOAT Size;
    } known[1024];
    auto& was = known[(reinterpret_cast<size_t>(indices) / 16 + static_cast<size_t>(firstIndex) * 7) % 1024];
    if (was.Indices == indices && was.First == firstIndex && was.Count == count && (size > was.Size * 1.4f || size < was.Size * 0.6f))
        tell(places, was.Size < size ? "grew" : "shrank", size);
    was = {indices, firstIndex, count, size};
}
#endif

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
#if defined(__vita__)
        port::vita::LeaveOut(LeftOut::PastIndices, 0);
        // (only the rendering thread knows whose draw it is, the second recorder would read its mesh as it changes)
        if (told <= 24 && GDescribeDrawn && context->Recorder != 1)
            std::fprintf(stderr, "  it is of %s\n", GDescribeDrawn());
#endif
        return;
    }
    if (TakeLightDraw(context, indices, type, firstIndex, count, baseVertex))
        return;
    gfx::DrawState& state = NewDraw(*context);
    std::vector<uint32_t>& triangles = Recorders[context->Recorder].TriangleIndices;
    if (!SetDrawState(*context, state) || !SetStreams(*context, GetLayout(context->Declaration, context->Recorder), state))
        return;
    if (type == Prim_RectList) {
        Lose(state, LeftOut::WrongKind, count / 3);
        return ReportPrimitive("rectangles with indices");
    }
    UsePreSkinnedForm(*context, GetLayout(context->Declaration, context->Recorder), state);
    JoinLightDraw(context, state, indices, firstIndex, count, baseVertex);
    NameLoss(state, count / 3);
    if (IsGivenBack(state))
        return;
#if defined(__vita__) && defined(EDAY_CENSUS)
    CheckSkinnedDraw(*context, state, indices, firstIndex, count, baseVertex);
#endif
    const INT stride = static_cast<INT>(indices->Stride);
    const BYTE* const first = indices->Data + static_cast<size_t>(firstIndex) * indices->Stride;
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, triangles, [&](INT at) { return ReadIndex(first, stride, at) + static_cast<uint32_t>(baseVertex); });
        return gfx::DrawIndexed(state, Prim_TriangleList, triangles.data(), sizeof(uint32_t), static_cast<uint32_t>(triangles.size()));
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
    triangles.resize(static_cast<size_t>(count));
    for (INT i = 0; i < count; i++)
        triangles[static_cast<size_t>(i)] = ReadIndex(first, stride, i) + static_cast<uint32_t>(baseVertex);
    gfx::DrawIndexed(state, type, triangles.data(), sizeof(uint32_t), static_cast<uint32_t>(count));
}

// 8222cff8
void DrawImmediateVertices(FCommandContextRHI* context, DWORD type, INT count, const void* vertices, INT stride)
{
    if (IsCapturingLight(context))
        return;
    gfx::DrawState& state = NewDraw(*context);
    std::vector<uint32_t>& triangles = Recorders[context->Recorder].TriangleIndices;
    if (count <= 0 || !SetDrawState(*context, state))
        return;
    const FLayout& layout = GetLayout(context->Declaration, context->Recorder);
    if (type == Prim_RectList)
        return DrawRectangles(state, layout, vertices, count, stride);
    SetImmediateStream(layout, vertices, count, stride, state);
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, triangles, [](INT at) { return static_cast<uint32_t>(at); });
        return gfx::DrawIndexed(state, Prim_TriangleList, triangles.data(), sizeof(uint32_t), static_cast<uint32_t>(triangles.size()));
    }
    gfx::Draw(state, type, 0, static_cast<uint32_t>(count));
}

// 8222d4f8
void DrawImmediateIndexedVertices(FCommandContextRHI* context, DWORD type, INT minVertex, INT numVertices, INT count, const void* indices,
                                  INT indexStride, const void* vertices, INT vertexStride)
{
    if (IsCapturingLight(context))
        return;
    gfx::DrawState& state = NewDraw(*context);
    std::vector<uint32_t>& triangles = Recorders[context->Recorder].TriangleIndices;
    if (count <= 0 || !SetDrawState(*context, state))
        return;
    if (type == Prim_RectList)
        return ReportPrimitive("rectangles with indices");
    SetImmediateStream(GetLayout(context->Declaration, context->Recorder), vertices, numVertices, vertexStride, state);
    const auto corner = [&](INT at) { return ReadIndex(indices, indexStride, at) - static_cast<uint32_t>(minVertex); };
    if (NeedsTriangles(type)) {
        MakeTriangles(type, count, triangles, corner);
        type = Prim_TriangleList;
    }
    else {
        triangles.resize(static_cast<size_t>(count));
        for (INT i = 0; i < count; i++)
            triangles[static_cast<size_t>(i)] = corner(i);
    }
    gfx::DrawIndexed(state, type, triangles.data(), sizeof(uint32_t), static_cast<uint32_t>(triangles.size()));
}

}
