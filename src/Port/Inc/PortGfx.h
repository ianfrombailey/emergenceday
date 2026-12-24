// port: the graphics backend behind the device layer in src/Port/Gfx. formats, compare functions and blend values are the xenos
// numbers the game passes, so a backend maps them to its own api. every port implements this.
#pragma once

#include <cstddef>
#include <cstdint>

namespace port::gfx {

using Texture = void*;
using Shader = void*;

constexpr uint32_t MaxStreams = 8;
// the 16 pixel samplers, then the 4 vertex samplers (16 to 19)
constexpr uint32_t MaxSamplers = 20;
constexpr uint32_t PixelSamplers = 16;
constexpr uint32_t MaxTargets = 4;
constexpr uint32_t ConstantRegisters = 256;

struct TextureDesc {
    uint32_t Width;
    uint32_t Height;
    uint32_t Depth;
    uint32_t Levels;
    // GPUTEXTUREFORMAT
    uint32_t Format;
    bool Signed; // channels read -1 to 1
    bool Gamma;  // red, green and blue are kept in gamma and read linear
    // channel of each of x, y, z, w: 0 to 3, 4 is 0, 5 is 1
    uint8_t Swizzle[4];
    bool Cube;
    bool Volume;
    bool RenderTarget;
    bool DepthStencil;
    bool ResolveTarget; // what Resolve writes. its swizzle is that of its reads only.
    uint32_t Samples;   // for each pixel of a target
};

Texture CreateTexture(const TextureDesc& desc);
void DestroyTexture(Texture texture);
// the backend's copies of a buffer (by its Id) let go of: the game freed it.
void ForgetBuffer(uint64_t id);
// rows of blocks, already untiled and in host byte order
void UploadTexture(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes,
                   uint32_t width, uint32_t height);
// the first level and slice in host byte order, once the gpu is done with it
void ReadTexture(Texture texture, void* data, uint32_t rowBytes);

// microcode (magic 102a1100, 102a1101) or the source text from D3DXCompileShader, which starts with "HLSL"
Shader CreateShader(bool pixel, const void* code);
void DestroyShader(Shader shader);
// compiles it on another thread, for one that will be drawn with soon
void CompileAhead(Shader shader, bool isFirst);
// a bit for each texture slot the shader reads
uint32_t ShaderTextures(Shader shader);

struct VertexElement {
    uint32_t Stream;
    uint32_t Offset;
    // the xenos D3DDECLTYPE number
    uint32_t Type;
    uint32_t Usage;
    uint32_t UsageIndex;
};

// a declaration; pointer identity is the cache key
struct VertexLayout {
    const VertexElement* Elements;
    uint32_t Count;
};

struct Stream {
    const void* Data;
    size_t Size;
    uint32_t Stride;
    bool BigEndian;
    // nonzero for a buffer that keeps its contents until Generation changes
    uint64_t Id;
    uint32_t Generation;
    // Data's distance into the buffer Id names: the backend keeps one copy of the whole buffer and binds it here
    size_t Offset = 0;
};

struct SamplerState {
    uint32_t AddressU, AddressV, AddressW;
    uint32_t MagFilter, MinFilter, MipFilter;
    uint32_t MaxAnisotropy;
    // the most and least detailed levels a fetch may use (0x20 and 0x34; 0 and 13 by default)
    uint32_t MipMin, MipMax;
    float LodBias;
    float BorderColor[4];
};

struct RenderState {
    bool ZEnable, ZWrite;
    uint32_t ZFunc;
    bool StencilEnable;
    uint32_t StencilFunc, StencilFail, StencilZFail, StencilPass, StencilRef, StencilMask, StencilWriteMask;
    // counter clockwise faces use these when set
    bool StencilTwoSided = false;
    uint32_t BackStencilFunc, BackStencilFail, BackStencilZFail, BackStencilPass, BackStencilRef, BackStencilMask, BackStencilWriteMask;
    uint32_t CullMode;
    uint32_t FillMode;
    bool AlphaTest;
    uint32_t AlphaFunc;
    float AlphaRef;
    bool AlphaBlend, SeparateAlpha;
    uint32_t BlendOp, SrcBlend, DestBlend;
    uint32_t BlendOpAlpha, SrcBlendAlpha, DestBlendAlpha;
    uint32_t ColorWrite[MaxTargets];
    // each target's colour exp bias as a factor (2^bias) the colour output is written with
    float ColorScale[MaxTargets] = {1.f, 1.f, 1.f, 1.f};
    // the range each target's format holds on the 360 (7e3 0..31.875, 16 bit edram fixed point -32..32), the colour
    // clamped to it when the host format is wider
    float ColorMin[MaxTargets] = {-65504.f, -65504.f, -65504.f, -65504.f};
    float ColorMax[MaxTargets] = {65504.f, 65504.f, 65504.f, 65504.f};
    float PointSize = 1.f;
    float BlendFactor[4];
    float DepthBias, SlopeBias;
    bool Scissor;
    int32_t ScissorRect[4];
    float Viewport[6];
    // off, the vertex shaders give window positions (in pixels) instead of clip space
    bool ViewportTransform = true;
    // pixel centres at .5; off, they are on whole coordinates as in d3d9
    bool HalfPixelOffset = false;
    // a bit for each clip plane in use; a vertex below one (its clip space position dot the plane) is cut off
    uint32_t ClipEnable = 0;
    float ClipPlanes[6][4] = {};
};

struct DrawState {
    Shader VertexShader;
    Shader PixelShader;
    const VertexLayout* Layout;
    Stream Streams[MaxStreams];
    Texture Textures[MaxSamplers];
    SamplerState Samplers[MaxSamplers];
    const float* VertexConstants;
    const float* PixelConstants;
    const uint32_t* BoolConstants;
    RenderState State;
    Texture Targets[MaxTargets];
    Texture DepthTarget;
};

// types are xenos D3DPRIMITIVETYPE after the device layer turned fans, quads and rects into lists
void Draw(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count);
// 16 or 32 bit host order indices
void DrawIndexed(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count);
// a game index buffer the backend keeps a host order copy of (until Generation changes)
struct IndexSource {
    const void* Data;
    size_t Size;
    uint32_t Bytes;
    bool BigEndian;
    uint64_t Id;
    uint32_t Generation;
};
// count indices from startIndex of the buffer, each with baseVertex added by the gpu; false when the buffer changes
// too often to keep (the caller draws from its own copy then)
bool DrawIndexedBuffer(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex,
                       uint32_t count, int32_t baseVertex);

// flags: 1 depth, 2 stencil, and 4 << n for color target n. a null rect is the whole target.
void Clear(const DrawState& state, uint32_t flags, const int32_t* rect, const float* color, float depth, uint32_t stencil);
// a part of a target (all of it for a null rect) into a level of a resolve target. the samples of a pixel are averaged,
// of depth the first one is taken. scale is the copy's exponent bias.
void Resolve(Texture from, const int32_t* rect, Texture to, uint32_t slice, int32_t toX, int32_t toY, float scale);
// all of a depth target from the depth in a texture with the offset added, and its stencil to 0
void WriteDepth(Texture depthTarget, Texture from, float offset);
// counts the pixels that pass the depth and stencil tests between begin and end. one query is open at a time.
using Query = void*;
Query CreateQuery();
void DestroyQuery(Query query);
void BeginQuery(Query query);
void EndQuery(Query query);
// false while the gpu is not done with it. wait sends what is recorded and waits.
bool QueryResult(Query query, uint32_t* pixels, bool wait);
// shows the texture
void Present(Texture frontBuffer, uint32_t width, uint32_t height);

}
