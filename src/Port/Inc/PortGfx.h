// port: the graphics backend behind the device layer in src/Port/Gfx. formats, compare functions and blend values are the xenos
// numbers the game passes, so a backend maps them to its own api. every port implements this.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "PortCensus.h"

// a CENSUS_SCOPE for places passed hundreds of times a frame: one time in 16 is timed and counts for 16 (two looks at the clock
// cost more than much of what they time)
#ifdef EDAY_CENSUS
namespace port::census {
struct ScopeOfFew {
    Node* To;
    uint64_t Start;
    ScopeOfFew(Node& node, uint32_t& passed) : To(passed++ & 15 ? nullptr : &node), Start(To ? Now() : 0) {}
    ~ScopeOfFew()
    {
        if (!To)
            return;
        Time(*To, (Now() - Start) * 16);
        To->Calls = To->Calls + 15;
    }
};
}
#define CENSUS_SCOPE_FEW(area, name) \
    static port::census::Node CENSUS_JOIN(censusNode, __LINE__)(area, name " (one in 16 timed)"); \
    static uint32_t CENSUS_JOIN(censusPassed, __LINE__); \
    port::census::ScopeOfFew CENSUS_JOIN(censusScope, __LINE__)(CENSUS_JOIN(censusNode, __LINE__), CENSUS_JOIN(censusPassed, __LINE__))
#else
#define CENSUS_SCOPE_FEW(area, name) static_assert(true, "")
#endif

namespace port::gfx {

using Texture = void*;
using Shader = void*;

constexpr uint32_t MaxStreams = 8;
// the 16 pixel samplers, then the 4 vertex samplers (16 to 19)
constexpr uint32_t MaxSamplers = 20;
constexpr uint32_t PixelSamplers = 16;
constexpr uint32_t MaxTargets = 4;
#if defined(__vita__)
// the console's 256 a stage, then as many for the second pair of a joined draw (MergeShaders)
constexpr uint32_t ConstantRegisters = 512;
constexpr uint32_t SecondRegister = 256;
#else
constexpr uint32_t ConstantRegisters = 256;
#endif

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
// the same for a buffer in memory of the game's own, which goes back to the game's allocator after this. it does not wait for the gpu:
// the allocator keeps what the gpu still reads (the vita's)
void ForgetPlacedBuffer(uint64_t id, const void* data, size_t bytes);
// rows of blocks, already untiled and in host byte order
void UploadTexture(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes,
                   uint32_t width, uint32_t height);
#if defined(__vita__)
// a level uploaded from memory the caller leaves unchanged until UploadTaken says so (no copy on the way: the movies' planes,
// written each frame); the place UploadTaken waits for
uint64_t UploadTextureBorrowed(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width,
                               uint32_t height);
// waits until the borrowed upload at place is taken in (its memory may then change)
void UploadTaken(uint64_t place);
// the same without waiting
bool UploadIsTaken(uint64_t place);
// whether the gpu can read such a texture from the caller's memory (mips one after the other, blocks in morton order)
bool ReadsPlaced(const TextureDesc& desc);
// all levels of a new texture, read where they lie. the memory stays until the gpu is past the texture's end.
void PlaceTexture(Texture texture, const void* data);
// how far the commands go, whether the gpu itself is done with those before a place, and a wait for all of them
uint64_t GetPlace();
bool IsGpuPast(uint64_t place);
// the frame being written, and whether the gpu is done with one. asking does not hand in the lists that are open, as GetPlace does:
// a frame's present comes after all of them
uint32_t GetFrame();
bool IsFrameDone(uint32_t frame);
void FinishGpu();
#endif
// the first level and slice in host byte order, once the gpu is done with it
void ReadTexture(Texture texture, void* data, uint32_t rowBytes);

// microcode (magic 102a1100, 102a1101) or the source text from D3DXCompileShader, which starts with "HLSL"
Shader CreateShader(bool pixel, const void* code);
void DestroyShader(Shader shader);
// compiles it on another thread, for one that will be drawn with soon
void CompileAhead(Shader shader, bool isFirst);
// a bit for each texture slot the shader reads
uint32_t ShaderTextures(Shader shader);
// a hash of the shader, the same in every run (vita)
uint64_t ShaderContent(Shader shader);
// the number a shader has in the log (vita)
uint32_t ShaderId(Shader shader);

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
    // one of a few buffers that take turns, each written whole before it is drawn from again (vertices the cpu skins): new
    // contents every few frames are its way of life and no reason to copy it
    bool Turns = false;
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

#if defined(__vita__)
// draws recorded apart from the ring, so that two threads can record at once (VitaSubmit.cpp). a list starts from nothing: its first
// draw carries all the state it reads. handed in, its draws stand where the ring is then
struct DrawList {
    // takes only what was drawn with before: a draw that needs something made refuses the list, and it is drawn again
    bool OnlyReady = false;
    bool Refused = false;
    uint32_t Draws = 0;
};
// thread: 0 the one that writes the ring, 1 the second
DrawList* MakeDrawList(int thread);
// called once by the thread that records beside the one that opens the lists
void SetListsHelper();
void StartDrawList(DrawList* list, bool onlyReady);
// no more draws for now: the rest of its memory is free for the next list
void EndDrawList(DrawList* list);
// on the ring's thread. draws given to the list after this go into the ring themselves
void SubmitDrawList(DrawList* list);
// between these two a list may be open, and what cannot wait for its draws calls settle first (it hands all of them in)
void OpenDrawLists(void (*settle)());
void CloseDrawLists();
#endif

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
#if defined(__vita__)
    // a bit for each register written since the backend last took the constants; the backend clears them
    uint64_t *VertexChanged, *PixelChanged;
    // a bit for each sampler and texture slot that may differ from the last draw's
    uint32_t SamplersSet, TexturesSet;
    // another number whenever something of State was written; 0 for not counted (State is compared whole then)
    uint32_t StateAt;
    // where the draw goes, null for the ring
    DrawList* List;
#endif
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
#if defined(__vita__)
// dynamic resolution: the size a 3d view of width by height is drawn at this frame, from the load the presents measured (the
// same size when it is off). the view's targets keep their size; it is drawn in their top left.
void ViewScaleSize(int32_t width, int32_t height, int32_t* drawnWidth, int32_t* drawnHeight);
// around a level's load: the programs its draws need are made ready, a few a frame once it is on screen
void WarmLevel(const char* map);
// a package of a level begins to stream in: what its materials were seen drawn with is made ready a little each frame
void WarmPackage(const char* package);
void LevelShown();
// a movie frame was decoded: presents in the next 100 ms wait for the next refresh only
void MovieFrame();
// a pause's picture: all of the target goes into kept, a texture of its size that holds a whole picture at any view scale from
// then on. with no room for it a screen sized picture that stood idle gives its memory up first
void KeepPicture(Texture from, Texture kept);
// a frame was drawn over a kept picture: such frames say nothing about the world's load, the view scale stays
void KeptPictureFrame();
// a pixel shader written for this port, given as cg text that stays (the pointer names it): it reads c[0] to c[constants - 1]
// from the registers of those numbers, the samplers of the textures mask, and the interpolator slots of that mask. null when its
// compiled form is not there (not in the pack on the console, or the compiler did not take it): the caller draws the old way
Shader OwnPixelShader(const char* text, uint32_t constants, uint32_t textures, uint32_t interpolators);
// why OwnPixelShader gives null for that text now (a line of words that stays), null when it gives the shader; and how many
// draws with the shader the gpu thread has left out so far because its program was not there
const char* OwnPixelShaderFault(const char* text, uint32_t* leftOut);
// a distortion pixel shader of the game in a form that draws what it bends: its offsets move the read of the texture in the
// sampler it names, by the pixel register's numbers (1 / drawn target size, offset scale). null: nothing can be drawn
Shader BentPixelShader(Shader original, uint32_t pixelRegister, uint32_t* sampler);
// a translucent pixel shader of the game that mixes the scene behind it into its colour (from the sampler scene; its depth picture is
// in the sampler depth, 16 for none) in a form that reads no scene and leaves that share to the blend by its alpha: drawn with the
// console's own blend it gives the same colours. null: this one has to read the scene as it is now
Shader SceneFreePixelShader(Shader original, uint32_t scene, uint32_t depth);
// two pairs of shaders as one, for a mesh drawn once where the console draws it twice (its own colour, then a light added). the
// second pair's pixel samplers take other slots of the draw, and its constants the registers from SecondRegister on
struct MergedShaders {
    Shader Vertex = nullptr, Pixel = nullptr;
    // the slot each pixel sampler of the second pair takes in the draw, 0xff for one it does not read
    uint8_t Slots[PixelSamplers];
    // the registers the second pair reads, of each stage
    std::vector<uint16_t> VertexRegisters, PixelRegisters;
};
// first is the draw of the first pair, complete. null when the two cannot be joined, when the compiled shaders are not there, or while
// they are being put together beside the game: waits is set then, and a call that finds it set only takes what is ready
const MergedShaders* MergeShaders(const DrawState& first, Shader secondVertex, Shader secondPixel, const Texture* secondTextures, bool* waits);
// the same for up to three lights over a mesh's own draw, each number the pairs have in common sent and worked out once
constexpr uint32_t MostJoinedLights = 3;
struct LightPair {
    Shader Vertex, Pixel;
    const Texture* Textures;
    // the registers its draw was given, all of each stage
    const float *VertexConstants, *PixelConstants;
};
struct JoinedLights {
    Shader Vertex = nullptr, Pixel = nullptr;
    // the slot each light's pixel samplers take in the draw, 0xff for one it does not read
    uint8_t Slots[MostJoinedLights][PixelSamplers];
    // a light's register and the one of the draw it is given in
    struct Register {
        uint8_t Light;
        uint16_t From, To;
    };
    std::vector<Register> VertexRegisters, PixelRegisters;
};
// null when they cannot be joined, or when the compiled shaders are not there: fewer lights may do then, or MergeShaders. waits as there
const JoinedLights* JoinLights(const DrawState& first, const LightPair* lights, uint32_t count, bool* waits);
// whether the scene's colour is kept as it is shown, with no final pass (VitaGfx.cpp)
bool IsOneScene();
// a vertex shader with bones in the form for vertices the cpu has skinned already (its bones taken as done: a far shorter
// program). null for a shader without bones. a draw with the form falls back to the shader itself where no program of the form
// can be made, which is right as long as the bones it is given move nothing
Shader PreSkinnedForm(Shader vertex);
// the samplers a pixel shader reads, a bit each (its parameters may name more)
uint32_t TexturesOf(Shader pixel);
// the target is drawn from edge to edge next: what it held need not be kept
void Forget(Texture target);
// what the gpu thread sets, null until it runs: waits until it has read the buffer an id names, before the cpu writes or frees
// it, and until it has done all it was given
struct Waits {
    void (*ForBuffer)(uint64_t id);
    void (*ForAll)();
    // gives memory back once the gpu is past the buffer's draws, in place of a wait for it. forget: the buffer is gone too. false:
    // nothing reads it, or too much waits already: the caller does it at once
    bool (*FreeLater)(uint64_t id, void* memory, uint32_t bytes, void (*release)(void*), bool forget);
};
inline Waits GWaits = {};
// the gpu has done every draw of the buffer an id names
bool IsBufferPast(uint64_t id);
#endif

}
