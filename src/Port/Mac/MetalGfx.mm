// port: the metal backend behind port::gfx.
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>

#include "HlslToMsl.h"
#include "MacWindow.h"
#include "PortGfx.h"
#include "XenosShader.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace port::gfx {
void PutDepthBack(const DrawState& state);

extern "C" void* objc_autoreleasePoolPush(void);
extern "C" void objc_autoreleasePoolPop(void* pool);

namespace {

// the command buffer and encoder are shared: the boot video thread presents while the loader and render threads draw
std::recursive_mutex GfxLock;

struct AttributeInfo {
    uint32_t Stream, Offset, Stride, Type;
};

struct VertexContext {
    AttributeInfo Attributes[24];
    uint32_t Swap;
    // set when the viewport transform is off; the scale takes a window position to clip space
    uint32_t ScreenSpace;
    alignas(8) float WindowScale[2];
    // half a pixel right and down in clip space, 0 when the draw's pixel centres are at .5 already
    float PixelShift[2];
    float PointSize;
    alignas(16) float ClipPlanes[6][4];
};
static_assert(sizeof(VertexContext) == 512);

struct PixelContext {
    uint32_t AlphaTest;
    uint32_t AlphaFunc;
    float AlphaRef;
    // a float4 in the shader, so 16 byte aligned
    alignas(16) float ColorScale[4];
    float ColorMin[4];
    float ColorMax[4];
};
static_assert(sizeof(PixelContext) == 64);

struct HostTexture {
    id<MTLTexture> Texture;
    MTLTextureType Type = MTLTextureType2D; // kept so draws do not ask the texture each time
    MTLPixelFormat Format = MTLPixelFormatInvalid;
    bool Depth = false;
    id<MTLTexture> DepthCopy; // the depth last resolved into this colour texture
    // views from a first level on, for fetches whose sampler starts past level 0 (first level << 8 | count)
    std::unordered_map<uint32_t, id<MTLTexture>> Views;
    int64_t UsedFrame = -1; // the last frame (FrameNumber) whose commands read or wrote it
    // the textures a target the early queue clears takes turns with, as the last frames may still be drawing to it
    id<MTLTexture> Spares[2];
    int64_t TurnFrame = -1;
};

struct HostShader {
    id<MTLFunction> Function;
    id<MTLFunction> FunctionNoAlphaTest; // a translated pixel shader without its alpha test (nil otherwise)
    id<MTLFunction> FunctionClip;        // a vertex shader that gives clip distances, made when first needed
    bool Pixel = false;
    uint64_t Id = 0;
    // the float constants it reads: one past the highest register, all of them when it indexes them relatively
    uint32_t ConstantCount = ConstantRegisters;
    bool MemExport = false; // writes memory exports to fragment buffer 3
    uint32_t TextureMask = 0xfffff; // the texture slots it reads (all for the hlsl ones)
    std::string Source;             // compiled at the first pipeline that needs it, the game creates thousands
    bool Translated = false;        // from microcode
    bool Compiled = false;
};
void CompileShader(HostShader* host);

// one past the highest float constant register the generated source reads (c[n]); a relative read (c[(a0 + n)])
// needs every register
uint32_t ConstantsRead(const std::string& source)
{
    uint32_t count = 0;
    for (size_t at = source.find("c["); at != std::string::npos; at = source.find("c[", at + 2)) {
        if (at > 0 && (std::isalnum(static_cast<unsigned char>(source[at - 1])) || source[at - 1] == '_'))
            continue;
        size_t end = at + 2;
        uint32_t index = 0;
        while (end < source.size() && std::isdigit(static_cast<unsigned char>(source[end])))
            index = index * 10 + uint32_t(source[end++] - '0');
        if (end == at + 2 || end >= source.size() || source[end] != ']')
            return ConstantRegisters;
        count = std::max(count, index + 1);
    }
    return std::min(count, ConstantRegisters);
}

constexpr uint32_t FramesInFlight = 3;
constexpr size_t RingBytes = 192 * 1024 * 1024;

struct PipelineKey {
    uint64_t Vertex, Pixel;
    uint32_t Formats[MaxTargets];
    uint32_t DepthFormat;
    uint32_t WriteMasks;
    uint32_t Blend[6];
    uint32_t BlendOn;
    uint32_t AlphaTest;
    uint32_t Clip;
    bool operator==(const PipelineKey& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }
};

struct KeyHash {
    size_t operator()(const PipelineKey& key) const
    {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&key);
        size_t hash = 1469598103934665603ull;
        for (size_t i = 0; i < sizeof(key); i++)
            hash = (hash ^ p[i]) * 1099511628211ull;
        return hash;
    }
};

id<MTLDevice> Device;
id<MTLCommandQueue> Queue;
id<MTLCommandQueue> EarlyQueue; // see EarlyNow
id<MTLCommandBuffer> Commands;
id<MTLRenderCommandEncoder> Encoder;
id<MTLBuffer> Ring[FramesInFlight];
size_t RingOffset = 0;
uint32_t RingIndex = 0;
uint32_t RingGeneration = 1; // bumped whenever the ring starts again, so old constant uploads are not reused
dispatch_semaphore_t InFlight;
// the last frame whose command buffer the gpu has finished (textures used only by older frames are free to rewrite)
std::atomic<int64_t> CompletedFrame{-1};
id<MTLTexture> White2D, WhiteCube, White3D;
id<MTLRenderPipelineState> PresentPipeline;
float GammaRamp[256][4];
id<MTLSamplerState> PresentSampler;
std::mutex CacheLock;
std::unordered_map<PipelineKey, id<MTLRenderPipelineState>, KeyHash> Pipelines;
std::unordered_map<uint64_t, id<MTLDepthStencilState>> DepthStates;
std::unordered_map<uint64_t, id<MTLSamplerState>> Samplers;
struct CachedBuffer {
    id<MTLBuffer> Buffer;
    uint32_t Generation;
    size_t Size;
};
std::unordered_map<uint64_t, CachedBuffer> Buffers;
uint64_t NextShaderId = 1;

// what the encoder targets now, and clears to apply when it next begins
struct PassTargets {
    id<MTLTexture> Color[MaxTargets];
    id<MTLTexture> Depth;
};
PassTargets Current;
std::unordered_map<uint64_t, id<MTLRenderPipelineState>> ClearPipelineCache;
id<MTLDepthStencilState> ClearDepthStates[4];
id<MTLLibrary> ClearLibrary;

// development aid: EDAY_GPU_LOG=n logs every call of the nth presented frame; =dk logs the frame after the
// first one with at least k draws (an in-game frame, whatever the load took)
const char* const DebugSetting = std::getenv("EDAY_GPU_LOG");
int DebugFrame = DebugSetting && DebugSetting[0] != 'd' && DebugSetting[0] != 't' ? std::atoi(DebugSetting) : -1;
// =tS logs the first frame presented S seconds after start
const int DebugSeconds = DebugSetting && DebugSetting[0] == 't' ? std::atoi(DebugSetting + 1) : 0;
const auto DebugStart = std::chrono::steady_clock::now();
const int DebugDraws = DebugSetting && DebugSetting[0] == 'd' ? std::atoi(DebugSetting + 1) : 0;
int FrameDraws = 0;
int FrameNumber = 0;
// development aid: EDAY_GPU_LOG_RUN=first,count logs every frame of that run of presents
int LogRunFirst = [] { int f = -1, c = 0; if (const char* v = std::getenv("EDAY_GPU_LOG_RUN")) std::sscanf(v, "%d,%d", &f, &c); return f; }();
int LogRunCount = [] { int f = -1, c = 0; if (const char* v = std::getenv("EDAY_GPU_LOG_RUN")) std::sscanf(v, "%d,%d", &f, &c); return c; }();
#define DebugGpu (FrameNumber == DebugFrame || (LogRunFirst >= 0 && FrameNumber >= LogRunFirst && FrameNumber < LogRunFirst + LogRunCount))
// development aid: on the logged frame with EDAY_DUMP_DIR, every copy destination is read back raw at present
std::vector<id<MTLTexture>> DebugCopies;
bool IsCompressedPixelFormat(MTLPixelFormat format) { return format >= MTLPixelFormatBC1_RGBA && format <= MTLPixelFormatBC7_RGBAUnorm_sRGB; }
// development aid: live textures, stream buffers made and conversion copies, against a gpu memory leak
long GLiveTextures, GLiveTextureBytes, GStreamBuffersMade, GConvertCopies, GBlits;

void Initialize()
{
    static std::once_flag once;
    std::call_once(once, [] {
        Device = MTLCreateSystemDefaultDevice();
        if (!Device) {
            std::fprintf(stderr, "metal: no device\n");
            std::abort();
        }
        Queue = [Device newCommandQueue];
        EarlyQueue = [Device newCommandQueue];
        for (auto& ring : Ring)
            ring = [Device newBufferWithLength:RingBytes options:MTLResourceStorageModeShared | MTLResourceCPUCacheModeWriteCombined];
        // the wait comes after a frame is committed, before the next ring is written: one permit fewer than rings, so
        // the ring taken next has been released by the frame that used it last
        InFlight = dispatch_semaphore_create(FramesInFlight - 1);
        CAMetalLayer* layer = (__bridge CAMetalLayer*)port::MacMetalLayer();
        layer.device = Device;

        MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO];
        const uint32_t white = 0xffffffff;
        White2D = [Device newTextureWithDescriptor:d];
        [White2D replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:&white bytesPerRow:4];
        d = [MTLTextureDescriptor textureCubeDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm size:1 mipmapped:NO];
        WhiteCube = [Device newTextureWithDescriptor:d];
        for (NSUInteger face = 0; face < 6; face++)
            [WhiteCube replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 slice:face withBytes:&white bytesPerRow:4 bytesPerImage:4];
        d = [MTLTextureDescriptor new];
        d.textureType = MTLTextureType3D;
        d.pixelFormat = MTLPixelFormatRGBA8Unorm;
        d.width = d.height = d.depth = 1;
        White3D = [Device newTextureWithDescriptor:d];
        [White3D replaceRegion:MTLRegionMake3D(0, 0, 0, 1, 1, 1) mipmapLevel:0 slice:0 withBytes:&white bytesPerRow:4 bytesPerImage:4];

        NSString* source = @"#include <metal_stdlib>\nusing namespace metal;\n"
                            "struct V { float4 p [[position]]; float2 t; };\n"
                            "vertex V present_vs(uint i [[vertex_id]]) { V o; o.t = float2((i << 1) & 2, i & 2); o.p = float4(o.t * float2(2, -2) + float2(-1, 1), 0, 1); return o; }\n"
                            "fragment float4 present_ps(V i [[stage_in]], texture2d<float> t [[texture(0)]], sampler s [[sampler(0)]], constant float4* ramp [[buffer(0)]]) {\n"
                            "  const float3 c = saturate(t.sample(s, i.t).rgb) * 255; const uint3 a = uint3(c); const uint3 b = min(a + 1, 255u); const float3 f = c - float3(a);\n"
                            "  return float4(mix(ramp[a.r].r, ramp[b.r].r, f.r), mix(ramp[a.g].g, ramp[b.g].g, f.g), mix(ramp[a.b].b, ramp[b.b].b, f.b), 1); }\n";
        for (int i = 0; i < 256; i++)
            GammaRamp[i][0] = GammaRamp[i][1] = GammaRamp[i][2] = float(i) / 255.0f;
        NSError* error = nil;
        id<MTLLibrary> library = [Device newLibraryWithSource:source options:nil error:&error];
        MTLRenderPipelineDescriptor* p = [MTLRenderPipelineDescriptor new];
        p.vertexFunction = [library newFunctionWithName:@"present_vs"];
        p.fragmentFunction = [library newFunctionWithName:@"present_ps"];
        p.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
        PresentPipeline = [Device newRenderPipelineStateWithDescriptor:p error:&error];
        MTLSamplerDescriptor* sampler = [MTLSamplerDescriptor new];
        sampler.minFilter = sampler.magFilter = MTLSamplerMinMagFilterLinear;
        PresentSampler = [Device newSamplerStateWithDescriptor:sampler];
    });
}

MTLPixelFormat PixelFormat(uint32_t format, bool renderTarget, bool isSigned = false)
{
    // signed formats read -1 to 1. 16_16_16_16 is left out: its signed textures are resolve targets, whose
    // conversion already carries the sign (and the exponent bias)
    if (isSigned) {
        switch (format) {
        case 2: return MTLPixelFormatR8Snorm;
        case 6: return MTLPixelFormatRGBA8Snorm;
        case 10: return MTLPixelFormatRG8Snorm;
        case 24: return MTLPixelFormatR16Snorm;
        case 25: return MTLPixelFormatRG16Snorm;
        case 49: return MTLPixelFormatBC5_RGSnorm;
        case 58: case 59: return MTLPixelFormatBC4_RSnorm;
        default: break;
        }
    }
    switch (format) {
    case 2: case 8: case 9: return MTLPixelFormatR8Unorm;
    case 3: return MTLPixelFormatA1BGR5Unorm;
    case 4: return MTLPixelFormatB5G6R5Unorm;
    case 6: case 14: case 50: return MTLPixelFormatRGBA8Unorm;
    case 62: return MTLPixelFormatRGBA8Unorm_sRGB;
    case 7: case 54: return MTLPixelFormatRGB10A2Unorm;
    // k_2_10_10_10_FLOAT_EDRAM: the 7e3 hdr target (0 to 31.875, fine steps near 0) needs halves
    case 63: return MTLPixelFormatRGBA16Float;
    case 10: return MTLPixelFormatRG8Unorm;
    case 13: return MTLPixelFormatRG16Float;
    case 15: return MTLPixelFormatABGR4Unorm;
    case 16: case 17: case 55: case 56: return MTLPixelFormatRG11B10Float;
    case 18: case 51: return MTLPixelFormatBC1_RGBA;
    case 19: case 52: return MTLPixelFormatBC2_RGBA;
    case 20: case 53: return MTLPixelFormatBC3_RGBA;
    // the _EXPAND formats (27 to 29) hold half floats
    case 21: case 29: case 32: return MTLPixelFormatRGBA16Float;
    case 22: case 23: return MTLPixelFormatDepth32Float_Stencil8;
    case 24: return MTLPixelFormatR16Unorm;
    case 25: return MTLPixelFormatRG16Unorm;
    case 26: return MTLPixelFormatRGBA16Unorm;
    case 27: case 30: return MTLPixelFormatR16Float;
    case 28: case 31: return MTLPixelFormatRG16Float;
    case 33: case 36: return MTLPixelFormatR32Float;
    case 34: case 37: return MTLPixelFormatRG32Float;
    case 35: case 38: return MTLPixelFormatRGBA32Float;
    case 49: return MTLPixelFormatBC5_RGUnorm;
    case 58: return MTLPixelFormatBC4_RUnorm;
    case 59: return MTLPixelFormatBC4_RUnorm;
    default:
        std::fprintf(stderr, "metal: texture format %u has no mapping\n", format);
        return MTLPixelFormatRGBA8Unorm;
    }
}

MTLTextureSwizzle SwizzleOf(uint8_t channel)
{
    switch (channel) {
    case 0: return MTLTextureSwizzleRed;
    case 1: return MTLTextureSwizzleGreen;
    case 2: return MTLTextureSwizzleBlue;
    case 3: return MTLTextureSwizzleAlpha;
    case 4: return MTLTextureSwizzleZero;
    default: return MTLTextureSwizzleOne;
    }
}

MTLCompareFunction CompareOf(uint32_t func)
{
    switch (func) {
    case 0: return MTLCompareFunctionNever;
    case 1: return MTLCompareFunctionLess;
    case 2: return MTLCompareFunctionEqual;
    case 3: return MTLCompareFunctionLessEqual;
    case 4: return MTLCompareFunctionGreater;
    case 5: return MTLCompareFunctionNotEqual;
    case 6: return MTLCompareFunctionGreaterEqual;
    default: return MTLCompareFunctionAlways;
    }
}

MTLStencilOperation StencilOf(uint32_t op)
{
    switch (op) {
    case 1: return MTLStencilOperationZero;
    case 2: return MTLStencilOperationReplace;
    case 3: return MTLStencilOperationIncrementClamp;
    case 4: return MTLStencilOperationDecrementClamp;
    case 5: return MTLStencilOperationInvert;
    case 6: return MTLStencilOperationIncrementWrap;
    case 7: return MTLStencilOperationDecrementWrap;
    default: return MTLStencilOperationKeep;
    }
}

MTLBlendFactor BlendOf(uint32_t blend)
{
    switch (blend) {
    case 0: return MTLBlendFactorZero;
    case 1: return MTLBlendFactorOne;
    case 4: return MTLBlendFactorSourceColor;
    case 5: return MTLBlendFactorOneMinusSourceColor;
    case 6: return MTLBlendFactorSourceAlpha;
    case 7: return MTLBlendFactorOneMinusSourceAlpha;
    case 8: return MTLBlendFactorDestinationColor;
    case 9: return MTLBlendFactorOneMinusDestinationColor;
    case 10: return MTLBlendFactorDestinationAlpha;
    case 11: return MTLBlendFactorOneMinusDestinationAlpha;
    case 12: return MTLBlendFactorBlendColor;
    case 13: return MTLBlendFactorOneMinusBlendColor;
    case 14: return MTLBlendFactorBlendAlpha;
    case 15: return MTLBlendFactorOneMinusBlendAlpha;
    case 16: return MTLBlendFactorSourceAlphaSaturated;
    default: return MTLBlendFactorOne;
    }
}

MTLBlendOperation BlendOpOf(uint32_t op)
{
    switch (op) {
    case 1: return MTLBlendOperationSubtract;
    case 2: return MTLBlendOperationMin;
    case 3: return MTLBlendOperationMax;
    case 4: return MTLBlendOperationReverseSubtract;
    default: return MTLBlendOperationAdd;
    }
}

MTLPrimitiveType PrimitiveOf(uint32_t primitive)
{
    switch (primitive) {
    case 1: return MTLPrimitiveTypePoint;
    case 2: return MTLPrimitiveTypeLine;
    case 3: return MTLPrimitiveTypeLineStrip;
    case 6: return MTLPrimitiveTypeTriangleStrip;
    default: return MTLPrimitiveTypeTriangle;
    }
}

id<MTLTexture> AsTexture(Texture texture)
{
    return texture ? static_cast<HostTexture*>(texture)->Texture : nil;
}

// development aid: gpu time of the committed command buffers, in microseconds
std::atomic<uint64_t> GGpuMicros{0};
void CommitCommands()
{
    [Commands addCompletedHandler:^(id<MTLCommandBuffer> done) {
        GGpuMicros += uint64_t((done.GPUEndTime - done.GPUStartTime) * 1e6);
    }];
    [Commands commit];
}

// a frame's work up to its last memory export goes on a queue of its own, so the wait for the exports is not a wait
// for the last frames' drawing. how many exports to expect is taken from the last frame.
bool EarlyNow = false;
int FrameExports = 0;
int ExpectedExports = 0;

void EnsureCommands()
{
    Initialize();
    if (!Commands)
        Commands = [(EarlyNow ? EarlyQueue : Queue) commandBuffer];
}

// a target fully cleared on the early queue gets a texture no frame in flight draws to
void TakeTurn(Texture target)
{
    HostTexture* host = static_cast<HostTexture*>(target);
    if (!EarlyNow || !host || host->TurnFrame == FrameNumber)
        return;
    host->TurnFrame = FrameNumber;
    id<MTLTexture> next = host->Spares[0];
    if (!next) {
        MTLTextureDescriptor* d = [MTLTextureDescriptor new];
        d.textureType = host->Texture.textureType;
        d.pixelFormat = host->Texture.pixelFormat;
        d.width = host->Texture.width;
        d.height = host->Texture.height;
        d.depth = host->Texture.depth;
        d.mipmapLevelCount = host->Texture.mipmapLevelCount;
        d.sampleCount = host->Texture.sampleCount;
        d.arrayLength = host->Texture.arrayLength;
        d.storageMode = host->Texture.storageMode;
        d.usage = host->Texture.usage;
        next = [Device newTextureWithDescriptor:d];
    }
    host->Spares[0] = host->Spares[1];
    host->Spares[1] = host->Texture;
    host->Texture = next;
    host->Views.clear();
}

void EndEncoder()
{
    if (Encoder) {
        [Encoder endEncoding];
        Encoder = nil;
    }
}

// 16 byte aligned room in this frame's ring
size_t Upload(const void* data, size_t size)
{
    size_t at = (RingOffset + 255) & ~size_t(255);
    if (at + size > RingBytes) {
        std::fprintf(stderr, "metal: the frame's upload ring is full\n");
        return 0;
    }
    if (data)
        std::memcpy(static_cast<uint8_t*>(Ring[RingIndex].contents) + at, data, size);
    RingOffset = at + size;
    return at;
}

// a frame that outgrows its ring is sent and waited for mid-frame, then the ring starts again (every pass loads
// its targets, so the next encoder carries on)
void FlushIfRingLow()
{
    constexpr size_t Margin = 32 * 1024 * 1024;
    if (RingOffset + Margin <= RingBytes || !Commands)
        return;
    static unsigned flushes = 0;
    if ((flushes++ & 0xff) == 0)
        std::fprintf(stderr, "metal: the frame's upload ring filled (%u times), flushed mid-frame\n", flushes);
    EndEncoder();
    id<MTLCommandBuffer> sent = Commands;
    CommitCommands();
    Commands = nil;
    [sent waitUntilCompleted];
    RingOffset = 0;
    RingGeneration++;
}

// memory exports between BeginExport and EndExport land here, then go to the game's memory
id<MTLBuffer> ExportBuffer;
void* ExportTarget = nullptr;
size_t ExportBytes = 0;

// a stage's constants: most draws keep the last ones, so their upload is reused while the ring has not restarted
struct ConstantUpload {
    float Last[ConstantRegisters * 4]; // a cpu copy: reading the shared ring back is slow
    size_t Offset;
    uint32_t Count;
    uint32_t Generation;
};
ConstantUpload VertexUpload, PixelUpload;

// only the registers the shader reads go up (at least one, as metal wants a buffer bound); the last upload is
// reused when it holds the same values
size_t UploadConstants(ConstantUpload& cache, const float* constants, uint32_t count)
{
    count = std::max(count, 1u);
    const size_t size = size_t(count) * 16;
    if (cache.Generation == RingGeneration && cache.Count >= count && std::memcmp(cache.Last, constants, size) == 0)
        return cache.Offset;
    std::memcpy(cache.Last, constants, size);
    cache.Offset = Upload(constants, size);
    cache.Count = count;
    cache.Generation = RingGeneration;
    return cache.Offset;
}

// what the current encoder has bound in each texture and sampler slot, so a draw sets only what changed (the encoder
// keeps what it binds alive, so a pointer here cannot be reused while the encoder lives)
struct BoundSlots {
    const void* Fragment[MaxSamplers * 3] = {};
    const void* Vertex[MaxSamplers * 3] = {};
    uint64_t FragmentSampler[16] = {};
    uint64_t VertexSampler[16] = {};
    bool FragmentSamplerSet[16] = {};
    bool VertexSamplerSet[16] = {};
    // the fixed state, set again only when it differs
    bool StateSet = false;
    const void* Pipeline = nullptr;
    const void* Depth = nullptr;
    uint32_t StencilRef = 0, BackStencilRef = 0;
    MTLCullMode Cull = MTLCullModeNone;
    MTLTriangleFillMode Fill = MTLTriangleFillModeFill;
    float Bias[2] = {};
    float BlendColor[4] = {};
    MTLViewport Viewport = {};
    MTLScissorRect Scissor = {};
    const void* Streams[4] = {};
    NSUInteger StreamOffsets[4] = {};
    bool StreamsSet[4] = {};
    size_t VertexConstants = SIZE_MAX, PixelConstants = SIZE_MAX;
    bool ContextSet = false;
    uint8_t Context[sizeof(VertexContext)] = {};
    uint8_t Pixel[sizeof(PixelContext)] = {};
    uint32_t Bools[8] = {};
};
BoundSlots Bound;

// occlusion counters: each encoder a query is open in gets a slot of its own, and their sum is the result
struct HostQuery {
    struct Part {
        uint32_t Slot;
        int64_t Frame;
    };
    std::vector<Part> Parts;
};
constexpr uint32_t QuerySlots = 8192;
id<MTLBuffer> QueryCounts;
uint32_t NextQuerySlot = 0;
HostQuery* OpenQuery = nullptr;
bool EncoderCounts = false; // the encoder was made with the buffer

void StartQueryPart()
{
    const uint32_t slot = NextQuerySlot++ % QuerySlots;
    static_cast<uint64_t*>(QueryCounts.contents)[slot] = 0;
    [Encoder setVisibilityResultMode:MTLVisibilityResultModeCounting offset:slot * sizeof(uint64_t)];
    OpenQuery->Parts.push_back({slot, FrameNumber});
}

void BeginEncoder(const DrawState& state)
{
    FlushIfRingLow();
    EnsureCommands();
    PassTargets wanted = {};
    for (uint32_t i = 0; i < MaxTargets; i++) {
        wanted.Color[i] = AsTexture(state.Targets[i]);
        if (state.Targets[i])
            static_cast<HostTexture*>(state.Targets[i])->UsedFrame = FrameNumber;
    }
    wanted.Depth = AsTexture(state.DepthTarget);
    if (state.DepthTarget)
        static_cast<HostTexture*>(state.DepthTarget)->UsedFrame = FrameNumber;
    bool same = Encoder != nil;
    for (uint32_t i = 0; same && i < MaxTargets; i++)
        same = wanted.Color[i] == Current.Color[i];
    same = same && wanted.Depth == Current.Depth;
    if (same)
        return;
    EndEncoder();
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    for (uint32_t i = 0; i < MaxTargets; i++) {
        if (!wanted.Color[i])
            continue;
        pass.colorAttachments[i].texture = wanted.Color[i];
        pass.colorAttachments[i].storeAction = MTLStoreActionStore;
        pass.colorAttachments[i].loadAction = MTLLoadActionLoad;
    }
    if (wanted.Depth) {
        pass.depthAttachment.texture = wanted.Depth;
        pass.depthAttachment.storeAction = MTLStoreActionStore;
        pass.depthAttachment.loadAction = MTLLoadActionLoad;
        pass.stencilAttachment.texture = wanted.Depth;
        pass.stencilAttachment.storeAction = MTLStoreActionStore;
        pass.stencilAttachment.loadAction = MTLLoadActionLoad;
    }
    pass.visibilityResultBuffer = QueryCounts;
    Encoder = [Commands renderCommandEncoderWithDescriptor:pass];
    EncoderCounts = QueryCounts != nil;
    Current = wanted;
    Bound = BoundSlots();
    if (OpenQuery)
        StartQueryPart();
}

id<MTLFunction> ClipFunction(HostShader* host);

id<MTLRenderPipelineState> PipelineFor(const DrawState& state)
{
    PipelineKey key = {};
    key.Vertex = state.VertexShader ? static_cast<HostShader*>(state.VertexShader)->Id : 0;
    key.Pixel = state.PixelShader ? static_cast<HostShader*>(state.PixelShader)->Id : 0;
    for (uint32_t i = 0; i < MaxTargets; i++) {
        const HostTexture* target = static_cast<const HostTexture*>(state.Targets[i]);
        key.Formats[i] = target ? uint32_t(target->Format) : 0;
        key.WriteMasks |= (state.State.ColorWrite[i] & 0xf) << (i * 4);
    }
    const HostTexture* depth = static_cast<const HostTexture*>(state.DepthTarget);
    key.DepthFormat = depth ? uint32_t(depth->Format) : 0;
    const RenderState& r = state.State;
    key.BlendOn = r.AlphaBlend;
    key.AlphaTest = r.AlphaTest ? 1 : 0;
    key.Clip = r.ClipEnable != 0 ? 1 : 0;
    if (r.AlphaBlend) {
        key.Blend[0] = r.BlendOp;
        key.Blend[1] = r.SrcBlend;
        key.Blend[2] = r.DestBlend;
        key.Blend[3] = r.SeparateAlpha ? r.BlendOpAlpha : r.BlendOp;
        key.Blend[4] = r.SeparateAlpha ? r.SrcBlendAlpha : r.SrcBlend;
        key.Blend[5] = r.SeparateAlpha ? r.DestBlendAlpha : r.DestBlend;
    }
    // most draws repeat the last pipeline (the key is zero filled, so its padding compares too)
    static PipelineKey lastKey = {};
    static __unsafe_unretained id<MTLRenderPipelineState> lastPipeline = nil;
    if (lastPipeline && std::memcmp(&lastKey, &key, sizeof(key)) == 0)
        return lastPipeline;
    auto it = Pipelines.find(key);
    if (it != Pipelines.end()) {
        lastKey = key;
        lastPipeline = it->second;
        return it->second;
    }

    MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
    if (HostShader* vertex = static_cast<HostShader*>(state.VertexShader)) {
        CompileShader(vertex);
        d.vertexFunction = key.Clip ? ClipFunction(vertex) : vertex->Function;
    }
    HostShader* pixel = static_cast<HostShader*>(state.PixelShader);
    if (pixel)
        CompileShader(pixel);
    if (pixel)
        d.fragmentFunction = !r.AlphaTest && pixel->FunctionNoAlphaTest ? pixel->FunctionNoAlphaTest : pixel->Function;
    for (uint32_t i = 0; i < MaxTargets; i++) {
        id<MTLTexture> target = AsTexture(state.Targets[i]);
        if (!target)
            continue;
        MTLRenderPipelineColorAttachmentDescriptor* c = d.colorAttachments[i];
        c.pixelFormat = target.pixelFormat;
        const uint32_t mask = state.State.ColorWrite[i];
        MTLColorWriteMask write = MTLColorWriteMaskNone;
        // xenos rb_color_mask: bit 0 is the output's x (red) up to bit 3 its w (alpha); the renderer's material
        // passes use 7 (rgb, alpha kept)
        if (mask & 1) write |= MTLColorWriteMaskRed;
        if (mask & 2) write |= MTLColorWriteMaskGreen;
        if (mask & 4) write |= MTLColorWriteMaskBlue;
        if (mask & 8) write |= MTLColorWriteMaskAlpha;
        c.writeMask = write;
        if (i == 0 && r.AlphaBlend) {
            c.blendingEnabled = YES;
            c.rgbBlendOperation = BlendOpOf(key.Blend[0]);
            c.sourceRGBBlendFactor = BlendOf(key.Blend[1]);
            c.destinationRGBBlendFactor = BlendOf(key.Blend[2]);
            c.alphaBlendOperation = BlendOpOf(key.Blend[3]);
            c.sourceAlphaBlendFactor = BlendOf(key.Blend[4]);
            c.destinationAlphaBlendFactor = BlendOf(key.Blend[5]);
        }
    }
    if (depth) {
        d.depthAttachmentPixelFormat = depth->Format;
        d.stencilAttachmentPixelFormat = depth->Format;
    }
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [Device newRenderPipelineStateWithDescriptor:d error:&error];
    if (!pipeline)
        std::fprintf(stderr, "metal: pipeline failed: %s\n", error.localizedDescription.UTF8String);
    Pipelines[key] = pipeline;
    return pipeline;
}

id<MTLDepthStencilState> DepthStateFor(const RenderState& r)
{
    uint64_t key = (r.ZEnable ? 1 : 0) | (r.ZWrite ? 2 : 0) | uint64_t(r.ZFunc & 7) << 2 | (r.StencilEnable ? 32 : 0);
    if (r.StencilEnable) {
        key |= uint64_t(r.StencilFunc & 7) << 6 | uint64_t(r.StencilFail & 7) << 9 | uint64_t(r.StencilZFail & 7) << 12 |
               uint64_t(r.StencilPass & 7) << 15 | uint64_t(r.StencilMask & 0xff) << 18 | uint64_t(r.StencilWriteMask & 0xff) << 26;
        if (r.StencilTwoSided)
            key |= 1ull << 34 | uint64_t(r.BackStencilFunc & 7) << 35 | uint64_t(r.BackStencilFail & 7) << 38 | uint64_t(r.BackStencilZFail & 7) << 41 |
                   uint64_t(r.BackStencilPass & 7) << 44 | uint64_t(r.BackStencilMask & 0xff) << 47 | uint64_t(r.BackStencilWriteMask & 0xff) << 55;
    }
    auto it = DepthStates.find(key);
    if (it != DepthStates.end())
        return it->second;
    MTLDepthStencilDescriptor* d = [MTLDepthStencilDescriptor new];
    static const bool noDepth = std::getenv("EDAY_NO_DEPTH") != nullptr;
    d.depthCompareFunction = r.ZEnable && !noDepth ? CompareOf(r.ZFunc) : MTLCompareFunctionAlways;
    d.depthWriteEnabled = r.ZEnable && r.ZWrite;
    if (r.StencilEnable) {
        MTLStencilDescriptor* s = [MTLStencilDescriptor new];
        s.stencilCompareFunction = CompareOf(r.StencilFunc);
        s.stencilFailureOperation = StencilOf(r.StencilFail);
        s.depthFailureOperation = StencilOf(r.StencilZFail);
        s.depthStencilPassOperation = StencilOf(r.StencilPass);
        s.readMask = r.StencilMask;
        s.writeMask = r.StencilWriteMask;
        d.frontFaceStencil = s;
        d.backFaceStencil = s;
        if (r.StencilTwoSided) {
            MTLStencilDescriptor* back = [MTLStencilDescriptor new];
            back.stencilCompareFunction = CompareOf(r.BackStencilFunc);
            back.stencilFailureOperation = StencilOf(r.BackStencilFail);
            back.depthFailureOperation = StencilOf(r.BackStencilZFail);
            back.depthStencilPassOperation = StencilOf(r.BackStencilPass);
            back.readMask = r.BackStencilMask;
            back.writeMask = r.BackStencilWriteMask;
            d.backFaceStencil = back;
        }
    }
    id<MTLDepthStencilState> state = [Device newDepthStencilStateWithDescriptor:d];
    DepthStates[key] = state;
    return state;
}

MTLSamplerAddressMode AddressOf(uint32_t mode)
{
    switch (mode) {
    case 1: return MTLSamplerAddressModeMirrorRepeat;
    case 2: return MTLSamplerAddressModeClampToEdge;
    case 3: return MTLSamplerAddressModeMirrorClampToEdge;
    case 4: case 5: return MTLSamplerAddressModeClampToZero;
    case 6: case 7: return MTLSamplerAddressModeClampToBorderColor;
    default: return MTLSamplerAddressModeRepeat;
    }
}

uint64_t SamplerKey(const SamplerState& s)
{
    const uint32_t bias = uint32_t(int32_t(s.LodBias * 16.0f) + 512);
    return uint64_t(s.AddressU & 7) | uint64_t(s.AddressV & 7) << 3 | uint64_t(s.AddressW & 7) << 6 | uint64_t(s.MagFilter & 3) << 9 |
           uint64_t(s.MinFilter & 3) << 11 | uint64_t(s.MipFilter & 3) << 13 | uint64_t(s.MaxAnisotropy & 0xf) << 16 | uint64_t(bias) << 24;
}

id<MTLSamplerState> SamplerFor(const SamplerState& s)
{
    const uint64_t key = SamplerKey(s);
    auto it = Samplers.find(key);
    if (it != Samplers.end())
        return it->second;
    MTLSamplerDescriptor* d = [MTLSamplerDescriptor new];
    d.sAddressMode = AddressOf(s.AddressU);
    d.tAddressMode = AddressOf(s.AddressV);
    d.rAddressMode = AddressOf(s.AddressW);
    d.borderColor = MTLSamplerBorderColorTransparentBlack;
    d.magFilter = s.MagFilter == 0 ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear;
    d.minFilter = s.MinFilter == 0 ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear;
    d.mipFilter = s.MipFilter == 0 ? MTLSamplerMipFilterNearest : MTLSamplerMipFilterLinear;
    d.maxAnisotropy = s.MaxAnisotropy > 1 ? (s.MaxAnisotropy > 16 ? 16 : s.MaxAnisotropy) : 1;
    id<MTLSamplerState> state = [Device newSamplerStateWithDescriptor:d];
    Samplers[key] = state;
    return state;
}

id<MTLBuffer> StreamBuffer(const Stream& stream, NSUInteger* offset)
{
    *offset = 0;
    if (!stream.Data)
        return nil;
    static const bool noCache = std::getenv("EDAY_NO_VB_CACHE") != nullptr;
    // the whole buffer is kept once and bound at the stream's offset (metal wants offsets of 4)
    if (stream.Id != 0 && !noCache && (stream.Offset & 3) == 0) {
        const uint8_t* base = static_cast<const uint8_t*>(stream.Data) - stream.Offset;
        const size_t whole = stream.Size + stream.Offset;
        auto it = Buffers.find(stream.Id);
        if (it == Buffers.end() || it->second.Generation != stream.Generation || it->second.Size != whole) {
            CachedBuffer cached;
            cached.Buffer = [Device newBufferWithBytes:base length:whole options:MTLResourceStorageModeShared];
            GStreamBuffersMade++;
            cached.Generation = stream.Generation;
            cached.Size = whole;
            Buffers[stream.Id] = cached;
            *offset = stream.Offset;
            return cached.Buffer;
        }
        if (DebugGpu && std::memcmp(static_cast<const uint8_t*>(it->second.Buffer.contents) + stream.Offset, stream.Data, stream.Size) != 0)
            std::fprintf(stderr, "  stale stream id %llx gen %u size %zu data %p\n", (unsigned long long)stream.Id, stream.Generation, stream.Size, stream.Data);
        *offset = stream.Offset;
        return it->second.Buffer;
    }
    *offset = Upload(stream.Data, stream.Size);
    return Ring[RingIndex];
}

bool PrepareDraw(const DrawState& state)
{
    if (state.DepthAsColor)
        PutDepthBack(state);
    FrameDraws++;
    // no pixel shader is a depth only draw
    if (!state.VertexShader) {
        if (DebugGpu)
            std::fprintf(stderr, "draw with no shader %p %p\n", state.VertexShader, state.PixelShader);
        return false;
    }
    BeginEncoder(state);
    id<MTLRenderPipelineState> pipeline = PipelineFor(state);
    if (!pipeline)
        return false;
    const RenderState& r = state.State;
    // development aid: EDAY_SKIP_PS=n drops every draw of pixel shader n (the shadow mask test)
    // development aid: EDAY_ONLY_VS=n drops every other vertex shader's draws with a pixel shader below 600
    static const int onlyVertex = std::getenv("EDAY_ONLY_VS") ? std::atoi(std::getenv("EDAY_ONLY_VS")) : -1;
    if (onlyVertex >= 0 && state.PixelShader && state.VertexShader && static_cast<HostShader*>(state.PixelShader)->Id < 600 &&
        static_cast<HostShader*>(state.PixelShader)->Id > 500 && int(static_cast<HostShader*>(state.VertexShader)->Id) != onlyVertex)
        return false;
    static const int skipPixel = std::getenv("EDAY_SKIP_PS") ? std::atoi(std::getenv("EDAY_SKIP_PS")) : -1;
    if (state.PixelShader && int(static_cast<HostShader*>(state.PixelShader)->Id) == skipPixel)
        return false;
    if (DebugGpu) {
        id<MTLTexture> t0 = AsTexture(state.Targets[0]);
        id<MTLTexture> d0 = AsTexture(state.DepthTarget);
        std::fprintf(stderr, "draw vs%llu ps%llu rt %p %lux%lu fmt%lu depth %p vp %.0f %.0f %.0f %.0f z %g %g vt %d blend %d %u %u zen %d zf %u zw %d cull %u write %x st %d f%u p%u ref%u m%x/%x layout %u str0 %u size %zu tex:",
                     (unsigned long long)static_cast<HostShader*>(state.VertexShader)->Id, (unsigned long long)(state.PixelShader ? static_cast<HostShader*>(state.PixelShader)->Id : 0),
                     (__bridge void*)t0, (unsigned long)t0.width, (unsigned long)t0.height, (unsigned long)t0.pixelFormat, (__bridge void*)d0,
                     r.Viewport[0], r.Viewport[1], r.Viewport[2], r.Viewport[3], r.Viewport[4], r.Viewport[5], int(r.ViewportTransform), r.AlphaBlend, r.SrcBlend, r.DestBlend, r.ZEnable, r.ZFunc, r.ZWrite, r.CullMode, r.ColorWrite[0], int(r.StencilEnable), r.StencilFunc, r.StencilPass, r.StencilRef, r.StencilMask, r.StencilWriteMask,
                     state.Layout ? state.Layout->Count : 0, state.Streams[0].Stride, state.Streams[0].Size);
        { // development aid: hashes of the constants, bools and first two streams, for frame to frame diffs (scratch/drawdiff.py)
            auto fnv = [](const void* data, size_t bytes) {
                uint32_t h = 2166136261u;
                for (size_t i = 0; i < bytes; i++)
                    h = (h ^ static_cast<const uint8_t*>(data)[i]) * 16777619u;
                return h;
            };
            std::fprintf(stderr, " hv %08x hp %08x hs %08x", fnv(state.VertexConstants, sizeof(state.VertexConstants)), fnv(state.PixelConstants, sizeof(state.PixelConstants)),
                         state.Streams[0].Data ? fnv(state.Streams[0].Data, std::min<size_t>(state.Streams[0].Size, 1u << 20)) : 0u);
            std::fprintf(stderr, " hb %08x hs1 %08x", fnv(state.BoolConstants, sizeof(state.BoolConstants)),
                         state.Streams[1].Data ? fnv(state.Streams[1].Data, std::min<size_t>(state.Streams[1].Size, 1u << 20)) : 0u);
        }
        for (uint32_t i = 0; i < 16; i++) {
            id<MTLTexture> t = AsTexture(state.Textures[i]);
            if (t)
                std::fprintf(stderr, " %u=%p:%lux%lu/%lu", i, (__bridge void*)t, (unsigned long)t.width, (unsigned long)t.height, (unsigned long)t.pixelFormat);
        }
        std::fprintf(stderr, " c0 %.3f %.3f %.3f %.3f | %.3f %.3f %.3f %.3f\n", state.VertexConstants[0], state.VertexConstants[1], state.VertexConstants[2], state.VertexConstants[3], state.PixelConstants[0], state.PixelConstants[1], state.PixelConstants[2], state.PixelConstants[3]);
        // EDAY_DUMP_PS=n[,n...]: the first draw of each listed pixel shader has its textures read back and its
        // constants written
        static const std::vector<int> dumpPixels = [] {
            std::vector<int> list;
            if (const char* text = std::getenv("EDAY_DUMP_PS"))
                for (const char* at = text; *at; at = std::strchr(at, ',') ? std::strchr(at, ',') + 1 : at + std::strlen(at))
                    list.push_back(std::atoi(at));
            return list;
        }();
        static std::vector<int> dumped;
        const int dumpPixel = state.PixelShader ? int(static_cast<HostShader*>(state.PixelShader)->Id) : -1;
        if (std::find(dumpPixels.begin(), dumpPixels.end(), dumpPixel) != dumpPixels.end() && std::getenv("EDAY_DUMP_DIR")) {
            if (std::find(dumped.begin(), dumped.end(), dumpPixel) == dumped.end()) {
                dumped.push_back(dumpPixel);
                std::fprintf(stderr, "  dump ps%d\n", dumpPixel);
                // each input copied now, as later passes reuse these textures before the frame ends
                EndEncoder();
                id<MTLBlitCommandEncoder> snap = [Commands blitCommandEncoder];
                for (uint32_t i = 0; i < MaxSamplers; i++) {
                    id<MTLTexture> t = AsTexture(state.Textures[i]);
                    if (t && t.textureType == MTLTextureType2D && !IsCompressedPixelFormat(t.pixelFormat) && t.storageMode != MTLStorageModeMemoryless) {
                        MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:t.pixelFormat width:t.width height:t.height mipmapped:NO];
                        d.storageMode = MTLStorageModePrivate;
                        id<MTLTexture> copy = [Device newTextureWithDescriptor:d];
                        [snap copyFromTexture:t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(t.width, t.height, 1)
                                    toTexture:copy destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
                        DebugCopies.push_back(copy);
                    }
                    if (t)
                        std::fprintf(stderr, "  ps texture %u %p %lux%lu fmt %lu\n", i, (__bridge void*)t, (unsigned long)t.width, (unsigned long)t.height, (unsigned long)t.pixelFormat);
                }
                char path[512];
                [snap endEncoding];
                BeginEncoder(state);
                std::snprintf(path, sizeof(path), "%s/ps%d_constants.txt", std::getenv("EDAY_DUMP_DIR"), dumpPixel);
                if (FILE* file = std::fopen(path, "w")) {
                    for (int c = 0; c < 256; c++)
                        std::fprintf(file, "c%d %g %g %g %g\n", c, state.PixelConstants[c * 4], state.PixelConstants[c * 4 + 1], state.PixelConstants[c * 4 + 2], state.PixelConstants[c * 4 + 3]);
                    for (int c = 0; c < 8; c++)
                        std::fprintf(file, "b%d %08x\n", c, state.BoolConstants[c]);
                    std::fclose(file);
                }
            }
        }
        // the first draw of each vertex shader: its constants and first vertex words
        static std::unordered_map<uint64_t, int> shown;
        if (!shown[static_cast<HostShader*>(state.VertexShader)->Id]++ || static_cast<HostShader*>(state.VertexShader)->Id == 472 || static_cast<HostShader*>(state.VertexShader)->Id == 473) {
            for (int c = 0; c < 256; c++)
                if (c < 16 || (static_cast<HostShader*>(state.VertexShader)->Id == 472 && c >= 16 && c < 220))
                std::fprintf(stderr, "  vc%d %g %g %g %g\n", c, state.VertexConstants[c * 4], state.VertexConstants[c * 4 + 1], state.VertexConstants[c * 4 + 2], state.VertexConstants[c * 4 + 3]);
            if (state.Streams[0].Data && state.Streams[0].Size >= 16) {
                const uint32_t* words = static_cast<const uint32_t*>(state.Streams[0].Data);
                std::fprintf(stderr, "  v0 be%d", state.Streams[0].BigEndian);
                for (int w = 0; w < 36 && (w + 1) * 4 <= int(state.Streams[0].Size); w++) {
                    uint32_t v = state.Streams[0].BigEndian ? __builtin_bswap32(words[w]) : words[w];
                    float f;
                    std::memcpy(&f, &v, 4);
                    std::fprintf(stderr, " %08x(%g)", v, f);
                }
                std::fprintf(stderr, "\n");
            }
        }
    }
    // fixed state set only when it differs from what this encoder has (pipelines and depth states live in caches)
    const bool fresh = !Bound.StateSet;
    if (fresh) {
        [Encoder setFrontFacingWinding:MTLWindingClockwise];
        Bound.StateSet = true;
    }
    if (fresh || Bound.Pipeline != (__bridge const void*)pipeline) {
        [Encoder setRenderPipelineState:pipeline];
        Bound.Pipeline = (__bridge const void*)pipeline;
    }
    __unsafe_unretained id<MTLDepthStencilState> depthState = DepthStateFor(r);
    if (fresh || Bound.Depth != (__bridge const void*)depthState) {
        [Encoder setDepthStencilState:depthState];
        Bound.Depth = (__bridge const void*)depthState;
    }
    const uint32_t backRef = r.StencilTwoSided ? r.BackStencilRef : r.StencilRef;
    if (fresh || Bound.StencilRef != r.StencilRef || Bound.BackStencilRef != backRef) {
        [Encoder setStencilFrontReferenceValue:r.StencilRef backReferenceValue:backRef];
        Bound.StencilRef = r.StencilRef;
        Bound.BackStencilRef = backRef;
    }
    static const bool noCull = std::getenv("EDAY_NO_CULL") != nullptr;
    // d3d cull 2 (clockwise) and 6 (counter clockwise) against the clockwise front set below
    const MTLCullMode cull = noCull ? MTLCullModeNone : r.CullMode == 2 ? MTLCullModeFront : r.CullMode == 6 ? MTLCullModeBack : MTLCullModeNone;
    if (fresh || Bound.Cull != cull) {
        [Encoder setCullMode:cull];
        Bound.Cull = cull;
    }
    const MTLTriangleFillMode fill = r.FillMode == 0x25 ? MTLTriangleFillModeLines : MTLTriangleFillModeFill;
    if (fresh || Bound.Fill != fill) {
        [Encoder setTriangleFillMode:fill];
        Bound.Fill = fill;
    }
    if (fresh || Bound.Bias[0] != r.DepthBias || Bound.Bias[1] != r.SlopeBias) {
        // metal counts in steps of the float depth near 1
        [Encoder setDepthBias:r.DepthBias * 0x1p24f slopeScale:r.SlopeBias clamp:0.0f];
        Bound.Bias[0] = r.DepthBias;
        Bound.Bias[1] = r.SlopeBias;
    }
    if (fresh || std::memcmp(Bound.BlendColor, r.BlendFactor, sizeof(Bound.BlendColor)) != 0) {
        [Encoder setBlendColorRed:r.BlendFactor[0] green:r.BlendFactor[1] blue:r.BlendFactor[2] alpha:r.BlendFactor[3]];
        std::memcpy(Bound.BlendColor, r.BlendFactor, sizeof(Bound.BlendColor));
    }

    const HostTexture* firstHost = static_cast<const HostTexture*>(state.Targets[0] ? state.Targets[0] : state.DepthTarget);
    __unsafe_unretained id<MTLTexture> first = firstHost ? firstHost->Texture : nil;
    const float targetWidth = first ? float(first.width) : 1.0f;
    const float targetHeight = first ? float(first.height) : 1.0f;
    MTLViewport viewport;
    viewport.originX = r.Viewport[0];
    viewport.originY = r.Viewport[1];
    // a size of nothing is the whole target
    viewport.width = r.Viewport[2] != 0.0f ? r.Viewport[2] : targetWidth;
    viewport.height = r.Viewport[3] != 0.0f ? r.Viewport[3] : targetHeight;
    viewport.znear = r.Viewport[4];
    // 1 to 0 is an inverted depth range; 0 to 0 was never set
    viewport.zfar = r.Viewport[4] == 0.0f && r.Viewport[5] == 0.0f ? 1.0f : r.Viewport[5];
    if (fresh || std::memcmp(&Bound.Viewport, &viewport, sizeof(viewport)) != 0) {
        [Encoder setViewport:viewport];
        Bound.Viewport = viewport;
    }
    MTLScissorRect scissor = MTLScissorRect{0, 0, NSUInteger(targetWidth), NSUInteger(targetHeight)};
    if (r.Scissor) {
        const int32_t left = r.ScissorRect[0] < 0 ? 0 : r.ScissorRect[0];
        const int32_t top = r.ScissorRect[1] < 0 ? 0 : r.ScissorRect[1];
        int32_t right = r.ScissorRect[2] > int32_t(targetWidth) ? int32_t(targetWidth) : r.ScissorRect[2];
        int32_t bottom = r.ScissorRect[3] > int32_t(targetHeight) ? int32_t(targetHeight) : r.ScissorRect[3];
        if (right <= left || bottom <= top) {
            right = left;
            bottom = top;
        }
        if (right > left && bottom > top)
            scissor = MTLScissorRect{NSUInteger(left), NSUInteger(top), NSUInteger(right - left), NSUInteger(bottom - top)};
        else
            return false;
    }
    if (fresh || std::memcmp(&Bound.Scissor, &scissor, sizeof(scissor)) != 0) {
        [Encoder setScissorRect:scissor];
        Bound.Scissor = scissor;
    }

    for (uint32_t i = 0; i < 4; i++) {
        NSUInteger offset;
        __unsafe_unretained id<MTLBuffer> buffer = StreamBuffer(state.Streams[i], &offset);
        if (!buffer)
            buffer = Ring[RingIndex];
        if (!Bound.StreamsSet[i] || Bound.Streams[i] != (__bridge const void*)buffer) {
            [Encoder setVertexBuffer:buffer offset:offset atIndex:i];
            Bound.Streams[i] = (__bridge const void*)buffer;
            Bound.StreamsSet[i] = true;
        } else if (Bound.StreamOffsets[i] != offset) {
            [Encoder setVertexBufferOffset:offset atIndex:i];
        }
        Bound.StreamOffsets[i] = offset;
    }
    VertexContext context = {};
    if (state.Layout) {
        for (uint32_t i = 0; i < state.Layout->Count; i++) {
            const VertexElement& e = state.Layout->Elements[i];
            const uint32_t slot = xenos::SemanticSlot(e.Usage, e.UsageIndex);
            if (slot < 24 && e.Stream < MaxStreams) {
                context.Attributes[slot] = {e.Stream, e.Offset, state.Streams[e.Stream].Stride, e.Type};
                if (DebugGpu)
                    std::fprintf(stderr, "  element usage %u/%u slot %u stream %u offset %u type %08x stride %u\n", e.Usage, e.UsageIndex, slot, e.Stream, e.Offset, e.Type, state.Streams[e.Stream].Stride);
                if (state.Streams[e.Stream].BigEndian)
                    context.Swap |= 1u << e.Stream;
            }
        }
    }
    context.ScreenSpace = r.ViewportTransform ? 0 : 1;
    context.WindowScale[0] = 2.0f / float(viewport.width);
    context.WindowScale[1] = 2.0f / float(viewport.height);
    if (!r.HalfPixelOffset) {
        context.PixelShift[0] = 1.0f / float(viewport.width);
        context.PixelShift[1] = -1.0f / float(viewport.height);
    }
    context.PointSize = r.PointSize;
    for (uint32_t i = 0; r.ClipEnable != 0 && i < 6; i++)
        if (r.ClipEnable >> i & 1)
            std::memcpy(context.ClipPlanes[i], r.ClipPlanes[i], sizeof(context.ClipPlanes[i]));
    const uint32_t vertexCount = static_cast<HostShader*>(state.VertexShader)->ConstantCount;
    const uint32_t pixelCount = state.PixelShader ? static_cast<HostShader*>(state.PixelShader)->ConstantCount : 1;
    PixelContext pixel = {r.AlphaTest ? 1u : 0u, r.AlphaFunc, r.AlphaRef, {r.ColorScale[0], r.ColorScale[1], r.ColorScale[2], r.ColorScale[3]},
                          {r.ColorMin[0], r.ColorMin[1], r.ColorMin[2], r.ColorMin[3]}, {r.ColorMax[0], r.ColorMax[1], r.ColorMax[2], r.ColorMax[3]}};
    const bool contextSame = Bound.ContextSet && std::memcmp(Bound.Context, &context, sizeof(context)) == 0 &&
                             std::memcmp(Bound.Pixel, &pixel, sizeof(pixel)) == 0 && std::memcmp(Bound.Bools, state.BoolConstants, 32) == 0;
    if (!contextSame) {
        [Encoder setVertexBytes:&context length:sizeof(context) atIndex:18];
        [Encoder setVertexBytes:state.BoolConstants length:32 atIndex:17];
        [Encoder setFragmentBytes:state.BoolConstants length:32 atIndex:1];
        [Encoder setFragmentBytes:&pixel length:sizeof(pixel) atIndex:2];
        std::memcpy(Bound.Context, &context, sizeof(context));
        std::memcpy(Bound.Pixel, &pixel, sizeof(pixel));
        std::memcpy(Bound.Bools, state.BoolConstants, 32);
        Bound.ContextSet = true;
    }
    const size_t vertexOffset = UploadConstants(VertexUpload, state.VertexConstants, vertexCount);
    if (Bound.VertexConstants == SIZE_MAX) {
        [Encoder setVertexBuffer:Ring[RingIndex] offset:vertexOffset atIndex:16];
    } else if (Bound.VertexConstants != vertexOffset) {
        [Encoder setVertexBufferOffset:vertexOffset atIndex:16];
    }
    Bound.VertexConstants = vertexOffset;
    if (state.PixelShader && static_cast<HostShader*>(state.PixelShader)->MemExport) {
        if (!ExportBuffer)
            ExportBuffer = [Device newBufferWithLength:64 * 1024 options:MTLResourceStorageModeShared];
        [Encoder setFragmentBuffer:ExportBuffer offset:0 atIndex:3];
    }
    const size_t pixelOffset = UploadConstants(PixelUpload, state.PixelConstants, pixelCount);
    if (Bound.PixelConstants == SIZE_MAX) {
        [Encoder setFragmentBuffer:Ring[RingIndex] offset:pixelOffset atIndex:0];
    } else if (Bound.PixelConstants != pixelOffset) {
        [Encoder setFragmentBufferOffset:pixelOffset atIndex:0];
    }
    Bound.PixelConstants = pixelOffset;

    // unretained: every texture here lives in its host texture or the white defaults for the whole draw. only the
    // slots the shaders read are bound (the others keep whatever they had)
    const uint32_t pixelMask = state.PixelShader ? static_cast<HostShader*>(state.PixelShader)->TextureMask : 0;
    const uint32_t vertexMask = static_cast<HostShader*>(state.VertexShader)->TextureMask;
    for (uint32_t i = 0; i < MaxSamplers; i++) {
        if (!((pixelMask | vertexMask) >> i & 1))
            continue;
        HostTexture* host = static_cast<HostTexture*>(state.Textures[i]);
        if (host)
            host->UsedFrame = FrameNumber;
        __unsafe_unretained id<MTLTexture> texture = host ? host->Texture : nil;
        // a sampler limited to a range of levels reads a view of just those, so its sizes are the first one's
        const SamplerState& limits = state.Samplers[i];
        const uint32_t levels = texture ? uint32_t(texture.mipmapLevelCount) : 0;
        if (texture && host->Type == MTLTextureType2D && levels > 1 && limits.MipMin < levels &&
            (limits.MipMin > 0 || limits.MipMax + 1 < levels)) {
            const uint32_t first = limits.MipMin;
            const uint32_t left = levels - first;
            const uint32_t count = limits.MipMax >= first ? std::min(limits.MipMax - first + 1, left) : 1;
            auto found = host->Views.find(first << 8 | count);
            if (found == host->Views.end())
                found = host->Views.emplace(first << 8 | count, [texture newTextureViewWithPixelFormat:texture.pixelFormat textureType:MTLTextureType2D
                                                                                                levels:NSMakeRange(first, count) slices:NSMakeRange(0, 1)]).first;
            texture = found->second;
        }
        __unsafe_unretained id<MTLTexture> flat = White2D, cube = WhiteCube, volume = White3D;
        if (texture) {
            if (host->Type == MTLTextureTypeCube)
                cube = texture;
            else if (host->Type == MTLTextureType3D)
                volume = texture;
            else
                flat = texture;
        }
        // the texture slots are i, i + 20 and i + 40; metal has 16 samplers, so vertex sampler n sits at n & 15
        __unsafe_unretained id<MTLTexture> const kinds[3] = {flat, cube, volume};
        const uint64_t key = SamplerKey(state.Samplers[i]);
        if (i < PixelSamplers && (pixelMask >> i & 1)) {
            for (uint32_t k = 0; k < 3; k++) {
                const uint32_t slot = i + MaxSamplers * k;
                if (Bound.Fragment[slot] != (__bridge const void*)kinds[k]) {
                    [Encoder setFragmentTexture:kinds[k] atIndex:slot];
                    Bound.Fragment[slot] = (__bridge const void*)kinds[k];
                }
            }
            if (!Bound.FragmentSamplerSet[i] || Bound.FragmentSampler[i] != key) {
                [Encoder setFragmentSamplerState:SamplerFor(state.Samplers[i]) atIndex:i];
                Bound.FragmentSampler[i] = key;
                Bound.FragmentSamplerSet[i] = true;
            }
        }
        if (!(vertexMask >> i & 1))
            continue;
        for (uint32_t k = 0; k < 3; k++) {
            const uint32_t slot = i + MaxSamplers * k;
            if (Bound.Vertex[slot] != (__bridge const void*)kinds[k]) {
                [Encoder setVertexTexture:kinds[k] atIndex:slot];
                Bound.Vertex[slot] = (__bridge const void*)kinds[k];
            }
        }
        {
            const uint32_t slot = i & 15;
            if (!Bound.VertexSamplerSet[slot] || Bound.VertexSampler[slot] != key) {
                [Encoder setVertexSamplerState:SamplerFor(state.Samplers[i]) atIndex:slot];
                Bound.VertexSampler[slot] = key;
                Bound.VertexSamplerSet[slot] = true;
            }
        }
    }
    return true;
}

}

Texture CreateTexture(const TextureDesc& desc)
{
    Initialize();
    MTLTextureDescriptor* d = [MTLTextureDescriptor new];
    d.pixelFormat = PixelFormat(desc.Format, desc.RenderTarget, desc.Signed);
    d.width = desc.Width;
    d.height = desc.Height;
    d.mipmapLevelCount = desc.Levels ? desc.Levels : 1;
    // a 1d texture past metal's width is kept as rows of the widest one (shaders read it through Fetch1D)
    constexpr uint32_t MaxWidth = 16384;
    if (desc.Height <= 1 && !desc.Cube && !desc.Volume && desc.Width > MaxWidth) {
        if (desc.Width % MaxWidth != 0 || d.mipmapLevelCount > 1) {
            std::fprintf(stderr, "metal: 1d texture of %u texels and %u levels\n", desc.Width, desc.Levels);
            std::abort();
        }
        d.width = MaxWidth;
        d.height = desc.Width / MaxWidth;
    }
    if (desc.Cube) {
        d.textureType = MTLTextureTypeCube;
    } else if (desc.Volume) {
        d.textureType = MTLTextureType3D;
        d.depth = desc.Depth;
    }
    d.usage = MTLTextureUsageShaderRead | MTLTextureUsagePixelFormatView;
    if (desc.RenderTarget || desc.DepthStencil) {
        d.usage |= MTLTextureUsageRenderTarget;
        d.storageMode = MTLStorageModePrivate;
    }
    // a target holds the colour the shaders write, so it is read back unswizzled (metal allows no swizzle on it)
    if (!(desc.RenderTarget || desc.DepthStencil))
        d.swizzle = MTLTextureSwizzleChannelsMake(SwizzleOf(desc.Swizzle[0]), SwizzleOf(desc.Swizzle[1]), SwizzleOf(desc.Swizzle[2]), SwizzleOf(desc.Swizzle[3]));
    HostTexture* host = new HostTexture();
    host->Texture = [Device newTextureWithDescriptor:d];
    host->Type = d.textureType;
    host->Format = d.pixelFormat;
    host->Depth = desc.DepthStencil;
    GLiveTextures++;
    GLiveTextureBytes += long(host->Texture.allocatedSize);
    if (!host->Texture)
        std::fprintf(stderr, "metal: texture %ux%u format %u failed\n", desc.Width, desc.Height, desc.Format);
    return host;
}

void DestroyTexture(Texture texture)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    if (texture && AsTexture(texture)) {
        GLiveTextures--;
        GLiveTextureBytes -= long(AsTexture(texture).allocatedSize);
    }
    delete static_cast<HostTexture*>(texture);
}

void UploadTexture(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    id<MTLTexture> t = AsTexture(texture);
    if (!t || t.storageMode == MTLStorageModeMemoryless)
        return;
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    HostTexture* host = static_cast<HostTexture*>(texture);
    // a texture no recorded or running frame uses is written now, on the cpu (a shared one) or by its own blit
    const bool free = host->UsedFrame < 0 || (host->UsedFrame != FrameNumber && host->UsedFrame <= CompletedFrame.load());
    if (free && t.storageMode != MTLStorageModePrivate) {
        if (height == 1 && width > t.width) {
            const NSUInteger rows = width / t.width;
            [t replaceRegion:MTLRegionMake2D(0, 0, t.width, rows) mipmapLevel:level slice:slice withBytes:data bytesPerRow:rowBytes / rows bytesPerImage:0];
        } else if (t.textureType == MTLTextureType3D) {
            [t replaceRegion:MTLRegionMake3D(0, 0, slice, width, height, 1) mipmapLevel:level slice:0 withBytes:data bytesPerRow:rowBytes bytesPerImage:rowBytes * height];
        } else {
            [t replaceRegion:MTLRegionMake2D(0, 0, width, height) mipmapLevel:level slice:slice withBytes:data bytesPerRow:rowBytes bytesPerImage:0];
        }
        return;
    }
    // the game's values go in at this point of the frame being recorded, as a blit in the command buffer: draws
    // recorded before read what the texture held, later ones the new values, and frames still on the gpu are left
    // alone (a texture rewritten between draws of one frame, as the console allows, keeps each draw's values)
    NSUInteger columns = width, rows = height, rowSize = rowBytes;
    // a wide 1d texture's one row goes into its rows
    if (height == 1 && width > t.width) {
        rows = width / t.width;
        rowSize = rowBytes / rows;
        columns = t.width;
    }
    const bool compressed = IsCompressedPixelFormat(t.pixelFormat);
    const NSUInteger dataRows = compressed ? (rows + 3) / 4 : rows;
    const NSUInteger levelWidth = std::max<NSUInteger>(t.width >> level, 1);
    const NSUInteger levelHeight = std::max<NSUInteger>(t.height >> level, 1);
    columns = std::min(columns, levelWidth);
    rows = std::min(rows, levelHeight);
    id<MTLBuffer> staging = [Device newBufferWithBytes:data length:rowSize * dataRows options:MTLResourceStorageModeShared];
    id<MTLCommandBuffer> upload = nil;
    if (free) {
        // nothing recorded or running reads it: its own command buffer, sent now, ahead of the frame being recorded
        upload = [Queue commandBuffer];
    } else {
        EnsureCommands();
        EndEncoder();
    }
    id<MTLBlitCommandEncoder> blit = [upload ? upload : Commands blitCommandEncoder];
    const bool volume = t.textureType == MTLTextureType3D;
    [blit copyFromBuffer:staging sourceOffset:0 sourceBytesPerRow:rowSize sourceBytesPerImage:rowSize * dataRows
              sourceSize:MTLSizeMake(columns, rows, 1) toTexture:t destinationSlice:volume ? 0 : slice
        destinationLevel:level destinationOrigin:MTLOriginMake(0, 0, volume ? slice : 0)];
    [blit endEncoding];
    if (upload)
        [upload commit];
}

// a shader's functions from its library: translated pixel shaders come with and without their alpha test
void SetFunctions(HostShader* host, id<MTLLibrary> library, bool translatedPixel)
{
    if (!translatedPixel) {
        host->Function = [library newFunctionWithName:@"xenos_main"];
        return;
    }
    for (int on = 0; on < 2; on++) {
        MTLFunctionConstantValues* values = [MTLFunctionConstantValues new];
        const bool value = on != 0;
        [values setConstantValue:&value type:MTLDataTypeBool atIndex:0];
        NSError* error = nil;
        id<MTLFunction> function = [library newFunctionWithName:@"xenos_main" constantValues:values error:&error];
        if (on)
            host->Function = function;
        else
            host->FunctionNoAlphaTest = function;
    }
}

void BeginExport(void* target, size_t bytes)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    Initialize();
    const size_t room = std::getenv("EDAY_EXPORT_FLOAT") ? bytes * 16 : bytes;
    if (!ExportBuffer || ExportBuffer.length < room)
        ExportBuffer = [Device newBufferWithLength:std::max<size_t>(room, 64 * 1024) options:MTLResourceStorageModeShared];
    std::memset(ExportBuffer.contents, 0, room);
    ExportTarget = target;
    ExportBytes = bytes;
}

void EndExport()
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    if (!ExportTarget)
        return;
    FrameExports++;
    // the game reads the exports this frame: the work so far is sent and waited for
    if (Commands) {
        EndEncoder();
        id<MTLCommandBuffer> sent = Commands;
        CommitCommands();
        Commands = nil;
        [sent waitUntilCompleted];
        RingOffset = 0;
        RingGeneration++;
    }
    if (FrameExports >= ExpectedExports)
        EarlyNow = false;
    // development aid: EDAY_EXPORT_ALL marks every record in view and visible in every tile (culling off)
    static const bool exportAll = std::getenv("EDAY_EXPORT_ALL") != nullptr;
    static const int exportAllAfter = std::getenv("EDAY_EXPORT_ALL_AFTER") ? std::atoi(std::getenv("EDAY_EXPORT_ALL_AFTER")) : -1;
    if (exportAll || (exportAllAfter >= 0 && FrameNumber >= exportAllAfter))
        std::memset(ExportTarget, 0xe3, ExportBytes);
    else
        std::memcpy(ExportTarget, ExportBuffer.contents, ExportBytes);
    ExportTarget = nullptr;
    // development aid: EDAY_EXPORT_FLOAT=path writes the 600th export's float4s there
    static int floatExports = 0;
    if (const char* path = std::getenv("EDAY_EXPORT_FLOAT"))
        if (++floatExports == 600 || floatExports == 601)
            if (FILE* file = std::fopen((std::string(path) + std::to_string(floatExports)).c_str(), "wb")) {
                std::fwrite(ExportBuffer.contents, 1, ExportBytes * 16, file);
                std::fclose(file);
            }
}

namespace {
void CompileShader(HostShader* host)
{
    if (host->Compiled || host->Source.empty())
        return;
    host->Compiled = true;
    NSError* error = nil;
    MTLCompileOptions* options = [MTLCompileOptions new];
    // the 360 computes a position the same way in every shader: passes that redraw a shape at equal depth need it
    options.preserveInvariance = YES;
    // development aid: EDAY_SAFE_MATH compiles shaders without fast math (infinities and nans kept as the gpu makes them)
    if (std::getenv("EDAY_SAFE_MATH"))
        options.fastMathEnabled = NO;
    id<MTLLibrary> library = [Device newLibraryWithSource:[NSString stringWithUTF8String:host->Source.c_str()] options:options error:&error];
    if (!library) {
        std::fprintf(stderr, "metal: shader %llu failed:\n%s\n%s\n", (unsigned long long)host->Id, host->Source.c_str(), error.localizedDescription.UTF8String);
        return;
    }
    SetFunctions(host, library, host->Translated);
    // a vertex shader's source stays for ClipFunction
    if (host->Pixel)
        host->Source = std::string();
}

id<MTLFunction> ClipFunction(HostShader* host)
{
    if (host->FunctionClip || host->Source.empty())
        return host->FunctionClip ? host->FunctionClip : host->Function;
    NSError* error = nil;
    MTLCompileOptions* options = [MTLCompileOptions new];
    options.preserveInvariance = YES;
    options.preprocessorMacros = @{@"CLIP_PLANES" : @1};
    id<MTLLibrary> library = [Device newLibraryWithSource:[NSString stringWithUTF8String:host->Source.c_str()] options:options error:&error];
    if (!library)
        std::fprintf(stderr, "metal: shader %llu with clip planes failed: %s\n", (unsigned long long)host->Id, error.localizedDescription.UTF8String);
    host->Source = std::string();
    if (library)
        host->FunctionClip = [library newFunctionWithName:@"xenos_main"];
    return host->FunctionClip ? host->FunctionClip : host->Function;
}
}

Shader CreateShader(bool pixel, const void* code)
{
    Initialize();
    std::string source;
    bool memExport = false;
    uint32_t textureMask = 0xfffff;
    const char* text = static_cast<const char*>(code);
    if (std::memcmp(text, "HLSL", 4) == 0) {
        std::string error;
        if (!port::HlslToMsl(text + 4, pixel, &source, &error)) {
            if (!error.empty())
                std::fprintf(stderr, "metal: hlsl: %s\n", error.c_str());
            // the renderer's empty slots
            static HostShader empty;
            return &empty;
        }
    } else {
        xenos::ParsedShader parsed;
        if (!xenos::ParseShader(code, &parsed)) {
            std::fprintf(stderr, "metal: not a xenos shader\n");
            return nullptr;
        }
        const xenos::MslResult translated = xenos::TranslateToMsl(parsed);
        source = translated.Source;
        textureMask = translated.TextureMask;
        memExport = parsed.MemExport;
        // development aid: EDAY_EXPORT_PROBE="expr" exports float4(expr) in place of the shader's data
        if (const char* probe = std::getenv("EDAY_EXPORT_PROBE")) {
            const size_t at = memExport ? source.find("exportAddress, exportData[0]);") : std::string::npos;
            if (at != std::string::npos)
            {
                source.replace(at, std::strlen("exportAddress, exportData[0]);"), std::string("exportAddress, float4(") + probe + "));");
                if (std::getenv("EDAY_EXPORT_FLOAT")) {
                    const size_t call = source.rfind("MemExportWrite(", at);
                    if (call != std::string::npos)
                        source.replace(call, std::strlen("MemExportWrite("), "MemExportWriteF(");
                }
            }
        }
    }
    HostShader* host = new HostShader();
    const bool translatedPixel = pixel && std::memcmp(text, "HLSL", 4) != 0;
    host->Pixel = pixel;
    host->MemExport = memExport;
    host->TextureMask = textureMask;
    if (std::memcmp(text, "HLSL", 4) != 0)
        host->ConstantCount = ConstantsRead(source);
    const std::lock_guard<std::mutex> guard(CacheLock);
    host->Id = NextShaderId++;
    // development aid: EDAY_DUMP_MSL=dir writes each shader's translated source as <dir>/<vs|ps><id>.metal
    if (const char* dir = std::getenv("EDAY_DUMP_MSL"))
        if (FILE* file = std::fopen((std::string(dir) + (pixel ? "/ps" : "/vs") + std::to_string(host->Id) + ".metal").c_str(), "w")) {
            std::fwrite(source.data(), 1, source.size(), file);
            std::fclose(file);
        }
    // development aid: EDAY_SRC_SUB="n|old|new" replaces text in shader n's source (either kind)
    if (const char* sub = std::getenv("EDAY_SRC_SUB")) {
        const std::string all(sub);
        const size_t a = all.find('|'), b = all.find('|', a + 1);
        if (a != std::string::npos && b != std::string::npos && std::atoi(sub) == int(host->Id)) {
            // several edits: "n|old|new##old|new"
            bool any = false;
            std::string rest = all.substr(a + 1);
            while (!rest.empty()) {
                const size_t end = rest.find("##");
                const std::string one = rest.substr(0, end);
                rest = end == std::string::npos ? std::string() : rest.substr(end + 2);
                const size_t bar = one.find('|');
                if (bar == std::string::npos)
                    continue;
                const std::string from = one.substr(0, bar), to = one.substr(bar + 1);
                const size_t at = source.find(from);
                if (at != std::string::npos) {
                    source.replace(at, from.size(), to);
                    any = true;
                }
            }
            if (any) {
                std::fprintf(stderr, "shader %llu text replaced\n", (unsigned long long)host->Id);
            }
        }
    }
    // development aid: EDAY_PS_OUT="n:expr" makes pixel shader n output expr (registers r[k]) instead of its colour ("*:expr"
    // every pixel shader that compiles with it)
    if (const char* probe = std::getenv("EDAY_PS_OUT")) {
        const char* colon = std::strchr(probe, ':');
        const std::string marker = "    if (AlphaTestOn && pixelContext.AlphaTest != 0) {";
        const size_t at = source.find(marker);
        // "n:expr@case k" outputs expr when the shader reaches case k instead
        const char* atCase = std::strchr(probe, '@');
        const std::string expr = atCase ? std::string(colon ? colon + 1 : probe, atCase) : std::string(colon ? colon + 1 : "");
        size_t caseAt = atCase ? source.find(std::string("    ") + (atCase + 1) + ":\n") : std::string::npos;
        // a forward only shader guards its clauses with "if (pc == k) {" instead
        const bool forward = atCase && caseAt == std::string::npos;
        if (forward && std::strncmp(atCase + 1, "case ", 5) == 0)
            caseAt = source.find(std::string("    if (pc == ") + (atCase + 6) + ") {\n");
        if (pixel && colon && std::atoi(probe) == int(host->Id) && atCase && caseAt != std::string::npos) {
            source.insert(caseAt, forward ? "    if (pc >= 0) { o.C0 = " + expr + "; pc = -1; }\n" : "    { o.C0 = " + expr + "; pc = -1; continue; }\n");
            std::fprintf(stderr, "ps%llu output replaced\n", (unsigned long long)host->Id);
        } else if (pixel && colon && !atCase && (std::atoi(probe) == int(host->Id) || probe[0] == '*') && at != std::string::npos) {
            source.insert(at, std::string("    o.C0 = ") + (colon + 1) + ";\n");
            std::fprintf(stderr, "ps%llu output replaced\n", (unsigned long long)host->Id);
        }
    }
    // development aid: the generated source of each shader by id
    if (const char* dumpDir = std::getenv("EDAY_DUMP_DIR")) {
        char path[512];
        std::snprintf(path, sizeof(path), "%s/%s%llu.metal", dumpDir, pixel ? "ps" : "vs", (unsigned long long)host->Id);
        if (FILE* file = std::fopen(path, "w")) {
            std::fputs(source.c_str(), file);
            std::fclose(file);
        }
        if (std::memcmp(text, "HLSL", 4) != 0) {
            std::snprintf(path, sizeof(path), "%s/%s%llu.bin", dumpDir, pixel ? "ps" : "vs", (unsigned long long)host->Id);
            if (FILE* file = std::fopen(path, "wb")) {
                const uint8_t* bytes = static_cast<const uint8_t*>(code);
                const uint32_t section = uint32_t(bytes[0x18]) << 24 | uint32_t(bytes[0x19]) << 16 | uint32_t(bytes[0x1a]) << 8 | bytes[0x1b];
                std::fwrite(code, 1, section + 0x100, file);
                std::fclose(file);
            }
        }
    }
    host->Translated = translatedPixel;
    host->Source = std::move(source);
    return host;
}

void DestroyShader(Shader shader)
{
    if (shader && static_cast<HostShader*>(shader)->Id != 0)
        delete static_cast<HostShader*>(shader);
}

void Draw(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    if (!PrepareDraw(state))
        return;
    if (DebugGpu)
        std::fprintf(stderr, "  plain prim %u start %u count %u\n", primitive, start, count);
    [Encoder drawPrimitives:PrimitiveOf(primitive) vertexStart:start vertexCount:count];
}

// index buffers in host order by id; one that keeps changing is dropped to the per draw path
struct CachedIndices {
    id<MTLBuffer> Buffer;
    uint32_t Generation;
    size_t Size;
    uint32_t Changes;
};
std::unordered_map<uint64_t, CachedIndices> IndexBuffers;

bool DrawIndexedBuffer(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex,
                       uint32_t count, int32_t baseVertex)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    // dev aid: EDAY_NO_IB_CACHE draws every buffer's indices from the caller's copy (the cache trusts Generation)
    static const bool noCache = std::getenv("EDAY_NO_IB_CACHE") != nullptr;
    if (noCache || !source.Id || !source.Data || size_t(startIndex + count) * source.Bytes > source.Size)
        return false;
    CachedIndices& cached = IndexBuffers[source.Id];
    if (!cached.Buffer || cached.Generation != source.Generation || cached.Size != source.Size) {
        if (cached.Buffer && ++cached.Changes > 8)
            return false;
        cached.Buffer = [Device newBufferWithLength:source.Size ? source.Size : 4 options:MTLResourceStorageModeShared];
        uint8_t* to = static_cast<uint8_t*>(cached.Buffer.contents);
        const uint8_t* from = static_cast<const uint8_t*>(source.Data);
        if (!source.BigEndian) {
            std::memcpy(to, from, source.Size);
        } else if (source.Bytes == 2) {
            for (size_t i = 0; i + 1 < source.Size; i += 2) {
                to[i] = from[i + 1];
                to[i + 1] = from[i];
            }
        } else {
            for (size_t i = 0; i + 3 < source.Size; i += 4) {
                to[i] = from[i + 3];
                to[i + 1] = from[i + 2];
                to[i + 2] = from[i + 1];
                to[i + 3] = from[i];
            }
        }
        cached.Generation = source.Generation;
        cached.Size = source.Size;
    }
    if (!PrepareDraw(state))
        return true;
    if (DebugGpu)
        std::fprintf(stderr, "  buffer indexed prim %u count %u bytes %u start %u base %d\n", primitive, count, source.Bytes, startIndex, baseVertex);
    if (DebugGpu && source.Bytes == 2) {
        const uint16_t* at = static_cast<const uint16_t*>([cached.Buffer contents]) + startIndex; uint32_t most = 0, cut = 0;
        for (uint32_t i = 0; i < count; i++) { if (at[i] == 0xffff) cut++; else most = std::max<uint32_t>(most, at[i]); }
        std::fprintf(stderr, "  indices max %u cuts %u:", most, cut); for (uint32_t i = 0; i < 14 && i < count; i++) std::fprintf(stderr, " %u", at[i]); std::fprintf(stderr, "\n"); }
    [Encoder drawIndexedPrimitives:PrimitiveOf(primitive) indexCount:count indexType:source.Bytes == 2 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
                       indexBuffer:cached.Buffer indexBufferOffset:size_t(startIndex) * source.Bytes instanceCount:1 baseVertex:baseVertex baseInstance:0];
    return true;
}

void DrawIndexed(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    if (!PrepareDraw(state))
        return;
    if (DebugGpu) {
        uint32_t most = 0, first[6] = {};
        for (uint32_t i = 0; i < count; i++) {
            const uint32_t v = indexBytes == 2 ? static_cast<const uint16_t*>(indices)[i] : static_cast<const uint32_t*>(indices)[i];
            most = v > most ? v : most;
            if (i < 6)
                first[i] = v;
        }
        std::fprintf(stderr, "  indexed prim %u count %u bytes %u first %u %u %u %u %u %u max %u vertices %u\n", primitive, count, indexBytes, first[0], first[1], first[2],
                     first[3], first[4], first[5], most, state.Streams[0].Stride ? uint32_t(state.Streams[0].Size / state.Streams[0].Stride) : 0);
    }
    const size_t offset = Upload(indices, size_t(count) * indexBytes);
    [Encoder drawIndexedPrimitives:PrimitiveOf(primitive) indexCount:count indexType:indexBytes == 2 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32 indexBuffer:Ring[RingIndex] indexBufferOffset:offset];
}

// a pipeline that writes the color to the masked targets and the depth through the vertex z
static id<MTLRenderPipelineState> ClearPipeline(const DrawState& state, uint32_t flags)
{
    uint64_t key = 0;
    key = (key * 131) ^ flags;
    for (uint32_t i = 0; i < MaxTargets; i++) {
        id<MTLTexture> t = AsTexture(state.Targets[i]);
        key = key * 1000003 + (t ? uint64_t(t.pixelFormat) : 0);
    }
    id<MTLTexture> depth = AsTexture(state.DepthTarget);
    key = key * 1000003 + (depth ? uint64_t(depth.pixelFormat) : 0);
    auto it = ClearPipelineCache.find(key);
    if (it != ClearPipelineCache.end())
        return it->second;
    if (!ClearLibrary) {
        NSString* source = @"#include <metal_stdlib>\nusing namespace metal;\n"
                            "struct V { float4 p [[position]]; };\n"
                            "struct C { float4 color; float depth; };\n"
                            "vertex V clear_vs(uint i [[vertex_id]], constant C& c [[buffer(0)]]) { V o; float2 t = float2((i << 1) & 2, i & 2); o.p = float4(t * 2.0 - 1.0, c.depth, 1.0); return o; }\n"
                            "struct O { float4 c0 [[color(0)]]; float4 c1 [[color(1)]]; float4 c2 [[color(2)]]; float4 c3 [[color(3)]]; };\n"
                            "fragment O clear_ps(constant C& c [[buffer(0)]]) { O o; o.c0 = o.c1 = o.c2 = o.c3 = c.color; return o; }\n";
        NSError* error = nil;
        ClearLibrary = [Device newLibraryWithSource:source options:nil error:&error];
    }
    MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
    d.vertexFunction = [ClearLibrary newFunctionWithName:@"clear_vs"];
    d.fragmentFunction = [ClearLibrary newFunctionWithName:@"clear_ps"];
    for (uint32_t i = 0; i < MaxTargets; i++) {
        id<MTLTexture> t = AsTexture(state.Targets[i]);
        if (!t)
            continue;
        d.colorAttachments[i].pixelFormat = t.pixelFormat;
        d.colorAttachments[i].writeMask = (flags >> (2 + i)) & 1 ? MTLColorWriteMaskAll : MTLColorWriteMaskNone;
    }
    if (depth) {
        d.depthAttachmentPixelFormat = depth.pixelFormat;
        d.stencilAttachmentPixelFormat = depth.pixelFormat;
    }
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [Device newRenderPipelineStateWithDescriptor:d error:&error];
    if (!pipeline)
        std::fprintf(stderr, "metal: clear pipeline failed: %s\n", error.localizedDescription.UTF8String);
    ClearPipelineCache[key] = pipeline;
    return pipeline;
}

void Clear(const DrawState& state, uint32_t flags, const int32_t* rect, const float* color, float depth, uint32_t stencil)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    EnsureCommands();
    if (DebugGpu)
        std::fprintf(stderr, "clear flags %x rect %d %d %d %d color %.2f %.2f %.2f %.2f depth %g stencil %u rt %p ds %p\n", flags, rect ? rect[0] : -1, rect ? rect[1] : -1, rect ? rect[2] : -1, rect ? rect[3] : -1, color ? color[0] : 0, color ? color[1] : 0, color ? color[2] : 0, color ? color[3] : 0, depth, stencil, (__bridge void*)AsTexture(state.Targets[0]), (__bridge void*)AsTexture(state.DepthTarget));
    if (!rect) {
        if ((flags & 0x3c) == 0x3c)
            for (Texture target : state.Targets)
                TakeTurn(target);
        if ((flags & 3) == 3)
            TakeTurn(state.DepthTarget);
    }
    BeginEncoder(state);
    id<MTLRenderPipelineState> pipeline = ClearPipeline(state, flags);
    if (!pipeline)
        return;
    id<MTLTexture> first = AsTexture(state.Targets[0]);
    if (!first)
        first = AsTexture(state.DepthTarget);
    if (!first)
        return;
    const int32_t width = int32_t(first.width), height = int32_t(first.height);
    int32_t left = rect ? rect[0] : 0, top = rect ? rect[1] : 0;
    int32_t right = rect ? rect[2] : width, bottom = rect ? rect[3] : height;
    left = left < 0 ? 0 : left;
    top = top < 0 ? 0 : top;
    right = right > width ? width : right;
    bottom = bottom > height ? height : bottom;
    if (right <= left || bottom <= top)
        return;
    const uint32_t depthIndex = (flags & 1) | (flags & 2);
    if (!ClearDepthStates[depthIndex]) {
        MTLDepthStencilDescriptor* d = [MTLDepthStencilDescriptor new];
        d.depthCompareFunction = MTLCompareFunctionAlways;
        d.depthWriteEnabled = (flags & 1) != 0;
        if (flags & 2) {
            MTLStencilDescriptor* s = [MTLStencilDescriptor new];
            s.stencilCompareFunction = MTLCompareFunctionAlways;
            s.depthStencilPassOperation = MTLStencilOperationReplace;
            d.frontFaceStencil = s;
            d.backFaceStencil = s;
        }
        ClearDepthStates[depthIndex] = [Device newDepthStencilStateWithDescriptor:d];
    }
    // padded to the shader's 32 bytes
    struct {
        float Color[4];
        float Depth;
        float Pad[3];
    } values = {{color[0], color[1], color[2], color[3]}, depth, {}};
    [Encoder setRenderPipelineState:pipeline];
    [Encoder setDepthStencilState:ClearDepthStates[depthIndex]];
    [Encoder setStencilReferenceValue:stencil];
    [Encoder setCullMode:MTLCullModeNone];
    [Encoder setTriangleFillMode:MTLTriangleFillModeFill];
    [Encoder setDepthBias:0.0f slopeScale:0.0f clamp:0.0f];
    MTLViewport viewport = {0.0, 0.0, double(width), double(height), 0.0, 1.0};
    [Encoder setViewport:viewport];
    [Encoder setScissorRect:MTLScissorRect{NSUInteger(left), NSUInteger(top), NSUInteger(right - left), NSUInteger(bottom - top)}];
    [Encoder setVertexBytes:&values length:sizeof(values) atIndex:0];
    [Encoder setFragmentBytes:&values length:sizeof(values) atIndex:0];
    [Encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    // the clear set its own state on the shared encoder
    Bound = BoundSlots();
}

void DrawDepth(const DrawState& state, Texture distances, float slope, float offset)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    id<MTLTexture> depth = AsTexture(state.DepthTarget);
    id<MTLTexture> source = AsTexture(distances);
    if (!depth || !source)
        return;
    EnsureCommands();
    EndEncoder();
    static id<MTLRenderPipelineState> pipeline = nil;
    static id<MTLDepthStencilState> depthState = nil;
    static MTLPixelFormat pipelineFormat = MTLPixelFormatInvalid;
    if (pipelineFormat != depth.pixelFormat) {
        NSString* text = @"#include <metal_stdlib>\nusing namespace metal;\n"
                          "vertex float4 depth_vs(uint i [[vertex_id]]) { float2 t = float2((i << 1) & 2, i & 2); return float4(t * 2.0 - 1.0, 0.0, 1.0); }\n"
                          "struct O { float d [[depth(any)]]; };\n"
                          "fragment O depth_ps(float4 p [[position]], texture2d<float> t [[texture(0)]], constant float2& c [[buffer(0)]]) {\n"
                          "  O o; uint2 at = min(uint2(p.xy), uint2(t.get_width() - 1, t.get_height() - 1)); o.d = saturate(c.x / t.read(at).x + c.y); return o; }\n";
        NSError* error = nil;
        id<MTLLibrary> library = [Device newLibraryWithSource:text options:nil error:&error];
        MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
        d.vertexFunction = [library newFunctionWithName:@"depth_vs"];
        d.fragmentFunction = [library newFunctionWithName:@"depth_ps"];
        d.depthAttachmentPixelFormat = depth.pixelFormat;
        d.stencilAttachmentPixelFormat = depth.pixelFormat;
        pipeline = [Device newRenderPipelineStateWithDescriptor:d error:&error];
        if (!pipeline)
            std::fprintf(stderr, "metal: depth pipeline failed: %s\n", error.localizedDescription.UTF8String);
        pipelineFormat = depth.pixelFormat;
        MTLDepthStencilDescriptor* s = [MTLDepthStencilDescriptor new];
        s.depthCompareFunction = MTLCompareFunctionAlways;
        s.depthWriteEnabled = YES;
        depthState = [Device newDepthStencilStateWithDescriptor:s];
    }
    if (!pipeline)
        return;
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.depthAttachment.texture = depth;
    pass.depthAttachment.loadAction = MTLLoadActionLoad;
    pass.depthAttachment.storeAction = MTLStoreActionStore;
    pass.stencilAttachment.texture = depth;
    pass.stencilAttachment.loadAction = MTLLoadActionLoad;
    pass.stencilAttachment.storeAction = MTLStoreActionStore;
    const float values[2] = {slope, offset};
    id<MTLRenderCommandEncoder> encoder = [Commands renderCommandEncoderWithDescriptor:pass];
    [encoder setRenderPipelineState:pipeline];
    [encoder setDepthStencilState:depthState];
    [encoder setFragmentTexture:source atIndex:0];
    [encoder setFragmentBytes:values length:sizeof(values) atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [encoder endEncoding];
}

// the blit shader's parameters: the channel each output takes and a factor (a resolve's exponent bias)
struct BlitParams {
    uint32_t Order[4];
    float Scale;
    float Pad[3];
};

id<MTLRenderPipelineState> BlitPipeline(MTLPixelFormat format);
uint32_t SwizzleIndex(MTLTextureSwizzle swizzle);

// the conversion copies' in-between textures, kept by format, size and use (the gpu runs their uses in order)
std::unordered_map<uint64_t, id<MTLTexture>> ScratchTextures;

id<MTLTexture> ScratchTexture(MTLPixelFormat format, NSUInteger width, NSUInteger height, MTLTextureUsage usage)
{
    const uint64_t key = uint64_t(format) | uint64_t(width) << 16 | uint64_t(height) << 32 | uint64_t(usage) << 48;
    auto it = ScratchTextures.find(key);
    if (it != ScratchTextures.end())
        return it->second;
    MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
    d.usage = usage;
    d.storageMode = MTLStorageModePrivate;
    id<MTLTexture> texture = [Device newTextureWithDescriptor:d];
    ScratchTextures[key] = texture;
    return texture;
}

bool IsDepthPixelFormat(MTLPixelFormat format)
{
    return format == MTLPixelFormatDepth32Float || format == MTLPixelFormatDepth32Float_Stencil8 ||
           format == MTLPixelFormatDepth16Unorm || format == MTLPixelFormatStencil8 ||
           format == MTLPixelFormatX32_Stencil8;
}

// depth resolved into a colour texture: kept as it is for PutDepthBack, and written as the d24s8 word shaders take apart or,
// into a float texture, as the depth alone
void CopyDepthToColor(id<MTLTexture> source, HostTexture* to, NSInteger x, NSInteger y, NSInteger width, NSInteger height, NSInteger toX, NSInteger toY)
{
    id<MTLTexture> destination = to->Texture;
    if (!to->DepthCopy || to->DepthCopy.pixelFormat != source.pixelFormat) {
        MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:source.pixelFormat width:destination.width height:destination.height mipmapped:NO];
        d.usage = MTLTextureUsageShaderRead;
        d.storageMode = MTLStorageModePrivate;
        to->DepthCopy = [Device newTextureWithDescriptor:d];
    }
    const bool alone = destination.pixelFormat == MTLPixelFormatR32Float;
    static id<MTLRenderPipelineState> pipelines[2] = {};
    __strong id<MTLRenderPipelineState>& pipeline = pipelines[alone];
    if (!pipeline) {
        NSString* text = @"#include <metal_stdlib>\nusing namespace metal;\n"
                          "fragment float4 depth_alone_ps(float4 p [[position]], depth2d<float> t [[texture(0)]], constant uint2& from [[buffer(0)]]) { return float4(t.read(uint2(p.xy) + from)); }\n"
                          "vertex float4 depth_vs(uint i [[vertex_id]]) { return float4(float2((i << 1) & 2, i & 2) * float2(2, -2) + float2(-1, 1), 0, 1); }\n"
                          "fragment float4 depth_ps(float4 p [[position]], depth2d<float> t [[texture(0)]], constant uint2& from [[buffer(0)]]) {\n"
                          "  uint d = uint(saturate(t.read(uint2(p.xy) + from)) * 16777215.0 + 0.5); return float4(0.0, float(d & 255), float(d >> 8 & 255), float(d >> 16)) / 255.0; }\n";
        NSError* error = nil;
        id<MTLLibrary> library = [Device newLibraryWithSource:text options:nil error:&error];
        MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
        d.vertexFunction = [library newFunctionWithName:@"depth_vs"];
        d.fragmentFunction = [library newFunctionWithName:alone ? @"depth_alone_ps" : @"depth_ps"];
        d.colorAttachments[0].pixelFormat = destination.pixelFormat;
        pipeline = [Device newRenderPipelineStateWithDescriptor:d error:&error];
        if (!pipeline) {
            std::fprintf(stderr, "metal: depth copy pipeline: %s\n", error.localizedDescription.UTF8String);
            return;
        }
    }
    @autoreleasepool {
        id<MTLBlitCommandEncoder> take = [Commands blitCommandEncoder];
        [take copyFromTexture:source sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(x, y, 0) sourceSize:MTLSizeMake(width, height, 1)
                    toTexture:to->DepthCopy destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(toX, toY, 0)];
        [take endEncoding];
        id<MTLTexture> target = ScratchTexture(destination.pixelFormat, NSUInteger(width), NSUInteger(height), MTLTextureUsageRenderTarget);
        MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = target;
        pass.colorAttachments[0].loadAction = MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        id<MTLRenderCommandEncoder> encoder = [Commands renderCommandEncoderWithDescriptor:pass];
        const uint32_t origin[2] = {uint32_t(toX), uint32_t(toY)};
        [encoder setRenderPipelineState:pipeline];
        [encoder setFragmentTexture:to->DepthCopy atIndex:0];
        [encoder setFragmentBytes:origin length:sizeof(origin) atIndex:0];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
        id<MTLBlitCommandEncoder> put = [Commands blitCommandEncoder];
        [put copyFromTexture:target sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(width, height, 1)
                   toTexture:destination destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(toX, toY, 0)];
        [put endEncoding];
    }
}

// a draw with a depth target bound as a colour one: the depth resolved into one of its textures goes into that target
void PutDepthBack(const DrawState& state)
{
    HostTexture* depth = static_cast<HostTexture*>(state.DepthAsColor);
    for (Texture texture : state.Textures) {
        const HostTexture* host = static_cast<const HostTexture*>(texture);
        if (!host || !host->DepthCopy || host->DepthCopy.pixelFormat != depth->Format)
            continue;
        EnsureCommands();
        EndEncoder();
        id<MTLBlitCommandEncoder> blit = [Commands blitCommandEncoder];
        [blit copyFromTexture:host->DepthCopy sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                   sourceSize:MTLSizeMake(std::min(host->DepthCopy.width, depth->Texture.width), std::min(host->DepthCopy.height, depth->Texture.height), 1)
                    toTexture:depth->Texture destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
        [blit endEncoding];
        return;
    }
}

void Copy(Texture from, const int32_t* rect, Texture to, uint32_t level, uint32_t slice, int32_t toX, int32_t toY, float scale)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    id<MTLTexture> source = AsTexture(from);
    id<MTLTexture> destination = AsTexture(to);
    if (from)
        static_cast<HostTexture*>(from)->UsedFrame = FrameNumber;
    if (to)
        static_cast<HostTexture*>(to)->UsedFrame = FrameNumber;
    if (DebugGpu)
        std::fprintf(stderr, "copy %p %lu -> %p %lu rect %d %d %d %d\n", (__bridge void*)source, (unsigned long)source.pixelFormat, (__bridge void*)destination, (unsigned long)destination.pixelFormat, rect ? rect[0] : -1, rect ? rect[1] : -1, rect ? rect[2] : -1, rect ? rect[3] : -1);
    if (!source || !destination || source == destination)
        return;
    if (DebugGpu && std::getenv("EDAY_DUMP_DIR") && destination.textureType == MTLTextureType2D)
        DebugCopies.push_back(destination);
    EnsureCommands();
    EndEncoder();
    // the destination keeps its own channel order, which a raw copy would not follow
    const MTLTextureSwizzleChannels order = destination.swizzle;
    const bool reordered = order.red != MTLTextureSwizzleRed || order.green != MTLTextureSwizzleGreen || order.blue != MTLTextureSwizzleBlue;
    const bool convert = source.pixelFormat != destination.pixelFormat || scale != 1.f || (reordered && !IsDepthPixelFormat(source.pixelFormat));
    NSInteger x = rect ? rect[0] : 0, y = rect ? rect[1] : 0;
    NSInteger width = rect ? rect[2] - rect[0] : NSInteger(source.width);
    NSInteger height = rect ? rect[3] - rect[1] : NSInteger(source.height);
    const NSInteger levelWidth = NSInteger(destination.width) >> level ? NSInteger(destination.width) >> level : 1;
    const NSInteger levelHeight = NSInteger(destination.height) >> level ? NSInteger(destination.height) >> level : 1;
    if (x + width > NSInteger(source.width))
        width = NSInteger(source.width) - x;
    if (y + height > NSInteger(source.height))
        height = NSInteger(source.height) - y;
    if (toX + width > levelWidth)
        width = levelWidth - toX;
    if (toY + height > levelHeight)
        height = levelHeight - toY;
    if (width <= 0 || height <= 0)
        return;
    if (convert) {
        if (IsDepthPixelFormat(source.pixelFormat) && (destination.pixelFormat == MTLPixelFormatRGBA8Unorm || destination.pixelFormat == MTLPixelFormatR32Float) && level == 0 && slice == 0) {
            CopyDepthToColor(source, static_cast<HostTexture*>(to), x, y, width, height, toX, toY);
            return;
        }
        // a resolve into another format (the edram converts on the 360): the region drawn through the blit pipeline
        if (IsDepthPixelFormat(source.pixelFormat) || IsDepthPixelFormat(destination.pixelFormat)) {
            static int told = 0;
            if (told++ < 4)
                std::fprintf(stderr, "metal: depth resolve between formats %lu and %lu is skipped\n", (unsigned long)source.pixelFormat, (unsigned long)destination.pixelFormat);
            return;
        }
        @autoreleasepool {
        id<MTLTexture> region = ScratchTexture(source.pixelFormat, NSUInteger(width), NSUInteger(height), MTLTextureUsageShaderRead);
        GConvertCopies++;
        id<MTLBlitCommandEncoder> take = [Commands blitCommandEncoder];
        [take copyFromTexture:source sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(x, y, 0) sourceSize:MTLSizeMake(width, height, 1)
                    toTexture:region destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
        [take endEncoding];
        const MTLTextureSwizzleChannels swizzle = destination.swizzle;
        const MTLTextureSwizzle reads[4] = {swizzle.red, swizzle.green, swizzle.blue, swizzle.alpha};
        BlitParams params = {{4, 4, 4, 5}, scale, {}};
        for (uint32_t channel = 0; channel < 4; channel++) {
            const uint32_t stored = SwizzleIndex(reads[channel]);
            if (stored < 4)
                params.Order[stored] = channel;
        }
        id<MTLTexture> target = ScratchTexture(destination.pixelFormat, NSUInteger(width), NSUInteger(height), MTLTextureUsageRenderTarget);
        MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = target;
        pass.colorAttachments[0].loadAction = MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        id<MTLRenderCommandEncoder> encoder = [Commands renderCommandEncoderWithDescriptor:pass];
        [encoder setRenderPipelineState:BlitPipeline(destination.pixelFormat)];
        static id<MTLSamplerState> nearest = nil;
        if (!nearest) {
            MTLSamplerDescriptor* d = [MTLSamplerDescriptor new];
            d.minFilter = d.magFilter = MTLSamplerMinMagFilterNearest;
            d.sAddressMode = d.tAddressMode = MTLSamplerAddressModeClampToEdge;
            nearest = [Device newSamplerStateWithDescriptor:d];
        }
        [encoder setFragmentSamplerState:nearest atIndex:0];
        [encoder setFragmentTexture:region atIndex:0];
        [encoder setFragmentBytes:&params length:sizeof(params) atIndex:0];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
        id<MTLBlitCommandEncoder> put = [Commands blitCommandEncoder];
        [put copyFromTexture:target sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(width, height, 1)
                   toTexture:destination destinationSlice:slice destinationLevel:level destinationOrigin:MTLOriginMake(toX, toY, 0)];
        [put endEncoding];
        }
        return;
    }
    id<MTLBlitCommandEncoder> blit = [Commands blitCommandEncoder];
    [blit copyFromTexture:source sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(x, y, 0) sourceSize:MTLSizeMake(width, height, 1)
                toTexture:destination destinationSlice:slice destinationLevel:level destinationOrigin:MTLOriginMake(toX, toY, 0)];
    [blit endEncoding];
}


// the blit pipelines by destination pixel format
std::unordered_map<NSUInteger, id<MTLRenderPipelineState>> BlitPipelines;
id<MTLLibrary> BlitLibrary;

id<MTLRenderPipelineState> BlitPipeline(MTLPixelFormat format)
{
    auto it = BlitPipelines.find(format);
    if (it != BlitPipelines.end())
        return it->second;
    if (!BlitLibrary) {
        NSString* source = @"#include <metal_stdlib>\nusing namespace metal;\n"
                            "struct V { float4 p [[position]]; float2 t; };\n"
                            "vertex V blit_vs(uint i [[vertex_id]]) { V o; o.t = float2((i << 1) & 2, i & 2); o.p = float4(o.t * float2(2, -2) + float2(-1, 1), 0, 1); return o; }\n"
                            "struct BlitParams { uint4 order; float scale; };\n"
                            "fragment float4 blit_ps(V i [[stage_in]], texture2d<float> t [[texture(0)]], sampler s [[sampler(0)]], constant BlitParams& p [[buffer(0)]]) {\n"
                            "  float4 c = t.sample(s, i.t) * p.scale; float v[6] = {c.r, c.g, c.b, c.a, 0.0, 1.0};\n"
                            "  return float4(v[p.order.x], v[p.order.y], v[p.order.z], v[p.order.w]); }\n";
        NSError* error = nil;
        BlitLibrary = [Device newLibraryWithSource:source options:nil error:&error];
    }
    MTLRenderPipelineDescriptor* p = [MTLRenderPipelineDescriptor new];
    p.vertexFunction = [BlitLibrary newFunctionWithName:@"blit_vs"];
    p.fragmentFunction = [BlitLibrary newFunctionWithName:@"blit_ps"];
    p.colorAttachments[0].pixelFormat = format;
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [Device newRenderPipelineStateWithDescriptor:p error:&error];
    BlitPipelines[format] = pipeline;
    return pipeline;
}

// the swizzle's source for each channel, as an index into r, g, b, a, 0, 1
uint32_t SwizzleIndex(MTLTextureSwizzle swizzle)
{
    switch (swizzle) {
    case MTLTextureSwizzleRed: return 0;
    case MTLTextureSwizzleGreen: return 1;
    case MTLTextureSwizzleBlue: return 2;
    case MTLTextureSwizzleAlpha: return 3;
    case MTLTextureSwizzleZero: return 4;
    default: return 5;
    }
}

void Blit(Texture from, uint32_t fromLevel, uint32_t fromSlice, Texture to, uint32_t toLevel, uint32_t toSlice, bool linear,
          float scale)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    GBlits++;
    id<MTLTexture> source = AsTexture(from);
    id<MTLTexture> destination = AsTexture(to);
    if (!source || !destination)
        return;
    EnsureCommands();
    EndEncoder();
    id<MTLTexture> view = [source newTextureViewWithPixelFormat:source.pixelFormat textureType:MTLTextureType2D
                                                         levels:NSMakeRange(fromLevel, 1) slices:NSMakeRange(source.textureType == MTLTextureType3D ? 0 : fromSlice, 1)
                                                        swizzle:source.swizzle];
    // what the destination stores in each memory channel so that its swizzle reads the colour back
    const MTLTextureSwizzleChannels swizzle = destination.swizzle;
    const MTLTextureSwizzle reads[4] = {swizzle.red, swizzle.green, swizzle.blue, swizzle.alpha};
    BlitParams params = {{4, 4, 4, 5}, scale, {}};
    for (uint32_t channel = 0; channel < 4; channel++) {
        const uint32_t stored = SwizzleIndex(reads[channel]);
        if (stored < 4)
            params.Order[stored] = channel;
    }
    // drawn into a plain texture of the level's size (a swizzled texture cannot be a target), then copied over raw
    const NSUInteger width = destination.width >> toLevel ? destination.width >> toLevel : 1;
    const NSUInteger height = destination.height >> toLevel ? destination.height >> toLevel : 1;
    MTLTextureDescriptor* td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:destination.pixelFormat width:width height:height mipmapped:NO];
    td.usage = MTLTextureUsageRenderTarget;
    td.storageMode = MTLStorageModePrivate;
    id<MTLTexture> target = [Device newTextureWithDescriptor:td];
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = target;
    pass.colorAttachments[0].loadAction = MTLLoadActionDontCare;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    id<MTLRenderCommandEncoder> encoder = [Commands renderCommandEncoderWithDescriptor:pass];
    [encoder setRenderPipelineState:BlitPipeline(destination.pixelFormat)];
    MTLSamplerDescriptor* d = [MTLSamplerDescriptor new];
    d.minFilter = d.magFilter = linear ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    d.sAddressMode = d.tAddressMode = MTLSamplerAddressModeClampToEdge;
    [encoder setFragmentSamplerState:[Device newSamplerStateWithDescriptor:d] atIndex:0];
    [encoder setFragmentTexture:view atIndex:0];
    [encoder setFragmentBytes:&params length:sizeof(params) atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [encoder endEncoding];
    id<MTLBlitCommandEncoder> blit = [Commands blitCommandEncoder];
    [blit copyFromTexture:target sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(width, height, 1)
                toTexture:destination destinationSlice:destination.textureType == MTLTextureType3D ? 0 : toSlice destinationLevel:toLevel
        destinationOrigin:MTLOriginMake(0, 0, destination.textureType == MTLTextureType3D ? toSlice : 0)];
    [blit endEncoding];
}

Query CreateQuery()
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    Initialize();
    if (!QueryCounts)
        QueryCounts = [Device newBufferWithLength:QuerySlots * sizeof(uint64_t) options:MTLResourceStorageModeShared];
    return new HostQuery();
}

void DestroyQuery(Query query)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    EndQuery(query);
    delete static_cast<HostQuery*>(query);
}

void BeginQuery(Query query)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    OpenQuery = static_cast<HostQuery*>(query);
    OpenQuery->Parts.clear();
    if (Encoder && EncoderCounts)
        StartQueryPart();
    else
        EndEncoder();
}

void EndQuery(Query query)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    if (OpenQuery != query)
        return;
    OpenQuery = nullptr;
    if (Encoder && EncoderCounts)
        [Encoder setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
}

bool QueryResult(Query query, uint32_t* pixels)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    uint64_t sum = 0;
    for (const HostQuery::Part& part : static_cast<HostQuery*>(query)->Parts) {
        if (part.Frame > CompletedFrame.load())
            return false;
        sum += static_cast<const uint64_t*>(QueryCounts.contents)[part.Slot];
    }
    *pixels = uint32_t(std::min<uint64_t>(sum, 0xffffffffu));
    return true;
}

// the console's present interval: the mac paces its own frames
void SetPresentInterval(uint32_t) {}

void SetGammaRamp(const uint16_t (*ramp)[256])
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    Initialize();
    for (int i = 0; i < 256; i++)
        for (int channel = 0; channel < 3; channel++)
            GammaRamp[i][channel] = float(ramp[channel][i]) / 65535.0f;
}

void Present(Texture frontBuffer, uint32_t width, uint32_t height)
{
    const std::lock_guard<std::recursive_mutex> gfxGuard(GfxLock);
    if (DebugGpu)
        std::fprintf(stderr, "present %p\n", AsTexture(frontBuffer) ? (__bridge void*)AsTexture(frontBuffer) : nullptr);
    FrameNumber++;
    if (DebugDraws && DebugFrame < 0 && FrameDraws >= DebugDraws) {
        DebugFrame = FrameNumber;
        std::fprintf(stderr, "gpu: logging frame %d (the last had %d draws)\n", FrameNumber, FrameDraws);
    }
    if (DebugSeconds && DebugFrame < 0 && std::chrono::steady_clock::now() - DebugStart >= std::chrono::seconds(DebugSeconds)) {
        DebugFrame = FrameNumber;
        std::fprintf(stderr, "gpu: logging frame %d (at %d s)\n", FrameNumber, DebugSeconds);
    }
    FrameDraws = 0;
    // dev aid: EDAY_FPS_LOG prints the frame rate over the last 60 frames (scratch/fpsavg.sh reads it)
    static const bool fpsLog = std::getenv("EDAY_FPS_LOG") != nullptr;
    if (fpsLog && FrameNumber % 60 == 0) {
        static auto last = std::chrono::steady_clock::now();
        const auto now = std::chrono::steady_clock::now();
        std::fprintf(stderr, "fps: %.2f at frame %d (gpu %.1f ms a frame)\n", 60.0 / std::chrono::duration<double>(now - last).count(), FrameNumber,
                     double(GGpuMicros.exchange(0)) / 60000.0);
        last = now;
    }
    EnsureCommands();
    EndEncoder();
    @autoreleasepool {
        CAMetalLayer* layer = (__bridge CAMetalLayer*)port::MacMetalLayer();
        id<CAMetalDrawable> drawable = [layer nextDrawable];
        id<MTLTexture> front = AsTexture(frontBuffer);
        if (drawable && front) {
            MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
            pass.colorAttachments[0].texture = drawable.texture;
            pass.colorAttachments[0].loadAction = MTLLoadActionDontCare;
            pass.colorAttachments[0].storeAction = MTLStoreActionStore;
            id<MTLRenderCommandEncoder> encoder = [Commands renderCommandEncoderWithDescriptor:pass];
            [encoder setRenderPipelineState:PresentPipeline];
            [encoder setFragmentTexture:front atIndex:0];
            [encoder setFragmentSamplerState:PresentSampler atIndex:0];
            [encoder setFragmentBytes:GammaRamp length:sizeof(GammaRamp) atIndex:0];
            [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [encoder endEncoding];
            [Commands presentDrawable:drawable];
        }
        // development aid: EDAY_DUMP_DIR writes every 30th presented frame as a ppm; EDAY_DUMP_RUN=first,count
        // writes every frame of that run of presents instead
        // EDAY_SHOT_DIR with EDAY_SHOT_SECONDS: a frame every so many seconds, without the shaders
        static const char* shotDir = std::getenv("EDAY_SHOT_DIR");
        static const double shotSeconds = std::getenv("EDAY_SHOT_SECONDS") ? std::atof(std::getenv("EDAY_SHOT_SECONDS")) : 5.0;
        static double lastShot = 0.0;
        const double shotTime = CACurrentMediaTime();
        const bool shot = shotDir && shotTime - lastShot >= shotSeconds;
        static const char* dumpDir = shotDir ? shotDir : std::getenv("EDAY_DUMP_DIR");
        static uint32_t presentCount = 0;
        static uint32_t runFirst = 0, runCount = 0;
        static const bool runParsed = [] {
            if (const char* run = std::getenv("EDAY_DUMP_RUN"))
                std::sscanf(run, "%u,%u", &runFirst, &runCount);
            return true;
        }();
        (void)runParsed;
        id<MTLBuffer> dump = nil;
        const bool dumping = dumpDir && front && drawable &&
                             (shotDir ? shot : runCount ? presentCount - runFirst < runCount : presentCount % 30 == 0);
        if (dumping)
            lastShot = shotTime;
        uint32_t dumpIndex = presentCount++;
        if (dumping) {
            // the window's own picture, so a capture shows what the player sees
            id<MTLTexture> shown = drawable.texture;
            dump = [Device newBufferWithLength:shown.width * shown.height * 4 options:MTLResourceStorageModeShared];
            id<MTLBlitCommandEncoder> blit = [Commands blitCommandEncoder];
            [blit copyFromTexture:shown sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(shown.width, shown.height, 1)
                         toBuffer:dump destinationOffset:0 destinationBytesPerRow:shown.width * 4 destinationBytesPerImage:shown.width * shown.height * 4];
            [blit endEncoding];
        }
        std::vector<id<MTLBuffer>> copyDumps;
        for (id<MTLTexture> texture : DebugCopies) {
            if (texture.storageMode == MTLStorageModeMemoryless)
                continue;
            const NSUInteger bpp = texture.pixelFormat == MTLPixelFormatRGBA16Float || texture.pixelFormat == MTLPixelFormatRGBA16Unorm ? 8 :
                                   texture.pixelFormat == MTLPixelFormatRGBA32Float ? 16 : 4;
            id<MTLBuffer> buffer = [Device newBufferWithLength:texture.width * texture.height * bpp options:MTLResourceStorageModeShared];
            id<MTLBlitCommandEncoder> blit = [Commands blitCommandEncoder];
            [blit copyFromTexture:texture sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(texture.width, texture.height, 1)
                         toBuffer:buffer destinationOffset:0 destinationBytesPerRow:texture.width * bpp destinationBytesPerImage:texture.width * texture.height * bpp
                          options:texture.pixelFormat == MTLPixelFormatDepth32Float_Stencil8 ? MTLBlitOptionDepthFromDepthStencil : MTLBlitOptionNone];
            [blit endEncoding];
            copyDumps.push_back(buffer);
        }
        id<MTLCommandBuffer> finished = Commands;
        dispatch_semaphore_t semaphore = InFlight;
        const int64_t finishedFrame = FrameNumber - 1;
        [Commands addCompletedHandler:^(id<MTLCommandBuffer>) {
            int64_t seen = CompletedFrame.load();
            while (seen < finishedFrame && !CompletedFrame.compare_exchange_weak(seen, finishedFrame)) {
            }
            dispatch_semaphore_signal(semaphore);
        }];
        CommitCommands();
        Commands = nil;
        if (!copyDumps.empty()) {
            [finished waitUntilCompleted];
            for (size_t i = 0; i < copyDumps.size(); i++) {
                id<MTLTexture> texture = DebugCopies[i];
                char path[512];
                std::snprintf(path, sizeof(path), "%s/f%05d_copy%03zu_%p_%lux%lu_f%lu.raw", dumpDir, FrameNumber, i, (__bridge void*)texture,
                              (unsigned long)texture.width, (unsigned long)texture.height, (unsigned long)texture.pixelFormat);
                if (FILE* file = std::fopen(path, "wb")) {
                    std::fwrite(copyDumps[i].contents, 1, copyDumps[i].length, file);
                    std::fclose(file);
                }
            }
        }
        DebugCopies.clear();
        if (dump) {
            [finished waitUntilCompleted];
            char path[512];
            std::snprintf(path, sizeof(path), "%s/frame%06u.ppm", dumpDir, dumpIndex);
            if (FILE* file = std::fopen(path, "wb")) {
                std::fprintf(file, "P6 %lu %lu 255\n", (unsigned long)drawable.texture.width, (unsigned long)drawable.texture.height);
                const uint8_t* pixels = static_cast<const uint8_t*>(dump.contents);
                for (size_t i = 0; i < size_t(drawable.texture.width) * drawable.texture.height; i++) {
                    const uint8_t rgb[3] = {pixels[i * 4 + 2], pixels[i * 4 + 1], pixels[i * 4]};
                    std::fwrite(rgb, 1, 3, file);
                }
                std::fclose(file);
            }
        }
        ExpectedExports = FrameExports;
        FrameExports = 0;
        EarlyNow = ExpectedExports > 0;
        dispatch_semaphore_wait(InFlight, DISPATCH_TIME_FOREVER);
        RingIndex = (RingIndex + 1) % FramesInFlight;
        RingOffset = 0;
        RingGeneration++;
    }
    // the render thread has no pool of its own: what a frame's calls autoreleased (encoders, pass descriptors, views)
    // goes here
    static thread_local void* framePool = nullptr;
    if (framePool)
        objc_autoreleasePoolPop(framePool);
    framePool = objc_autoreleasePoolPush();
}

void GetVideoSize(uint32_t* width, uint32_t* height)
{
    *width = 1280;
    *height = 720;
}

}

