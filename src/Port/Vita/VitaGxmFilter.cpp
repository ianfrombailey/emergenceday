// vitaGL gives the gxm every texture and vertex stream again for each draw (tens of thousands of gxm calls a frame, each an
// import in vita3k). these wraps (-Wl,--wrap) pass on only what differs from what the context was last given in the same
// scene; a scene's begin and end forget it all.
#include "PortCensus.h"

#include "PortLock.h"
#include "VitaPort.h"

#include <map>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <set>
#include <utility>
#include <vector>

#include <psp2/gxm.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>

extern "C" uint32_t vgl_framecount;

namespace port::gfx::gpu {
void TellPair(const SceGxmProgram* vertex, const SceGxmProgram* pixel);
// scenes begun anew because a draw read the depth the scene was writing, since the last call
uint32_t TakeDepthReadBreaks();
// the part of its target the scene about to begin can touch, null for all of it
const SceGxmValidRegion* RegionOf(const SceGxmColorSurface* surface);
}

namespace {

constexpr unsigned Streams = 16, Textures = 16;

struct Given {
    const void* Vertex = nullptr;
    const void* Fragment = nullptr;
    const void* Stream[Streams] = {};
    bool StreamSet[Streams] = {};
    SceGxmTexture Texture[Textures] = {};
    bool TextureSet[Textures] = {};
} GGiven;

// a texture set between two scenes waits for the next one: vita3k 4652 has nowhere to put it and crashes
bool GInScene;
uint32_t GColourFormat; // of the scene's target, 0 for none
SceGxmTexture GWaiting[Textures];
bool GWaits[Textures];
uint32_t GOutside;

#ifdef EDAY_GXM_STATES
// the state the context holds. it lives on from scene to scene but for the viewport and the clip
struct Held {
    bool Known = false;
    uint32_t Value[6] = {};
};
enum { FrontDepthFunc, BackDepthFunc, FrontDepthWrite, BackDepthWrite, FrontStencil, BackStencil, FrontStencilRef, BackStencilRef, FrontBias, BackBias,
       FrontPolygon, BackPolygon, Cull, Viewport, Clip, HeldCount };
Held GHeld[HeldCount];
#endif

void Forget()
{
    GGiven = Given();
#ifdef EDAY_GXM_STATES
    GHeld[Viewport].Known = GHeld[Clip].Known = false;
#endif
}

// the fragment programs made, by all that tells one from another: vitaGL asks for one again each time a program's blending, mask or
// target format is not the last one's, and never gives one back (some 4 a frame before this)
struct MadeFragment {
    SceGxmShaderPatcherId Id;
    const SceGxmProgram* Vertex;
    SceGxmOutputRegisterFormat Format;
    SceGxmMultisampleMode Samples;
    bool Blends;
    uint32_t Blend;
    SceGxmFragmentProgram* Program;
};
std::vector<MadeFragment>* GMade;
// the vertex programs made and not given back, each with its shader
std::vector<std::pair<const SceGxmProgram*, SceGxmVertexProgram*>>* GMadeVertices;

// what the patcher refused, by a hash of the request: it is not asked again while the area is as full as it was then and no
// shader went. vitaGL asks at every draw, and a refused request searches the whole area and keeps a block of the c allocator
struct Refusal {
    uint32_t Key, Epoch, Used;
    int Error;
};
constexpr unsigned RefusalSlots = 1024;
Refusal GVertexRefusals[RefusalSlots], GFragmentRefusals[RefusalSlots];
uint32_t GRefusalEpoch = 1;
bool GAnyVertexRefusal, GAnyFragmentRefusal, GRefusedSince;
struct RefusalCount {
    unsigned Asked, Spared; // refused by the patcher itself, and answered from the table
};
RefusalCount GVertexRefused, GFragmentRefused;
// requests to the c allocator less frees inside the refused calls
int GRefusalBlocks;
unsigned GRefusalBytes;

uint32_t HashBytes(uint32_t hash, const void* data, size_t size)
{
    for (size_t i = 0; i < size; i++)
        hash = (hash ^ static_cast<const uint8_t*>(data)[i]) * 16777619u;
    return hash;
}

// the refusal remembered for a request, null when it is to be asked
const Refusal* Refused(const Refusal* table, uint32_t key, uint32_t used)
{
    const Refusal& slot = table[key % RefusalSlots];
    return slot.Key == key && slot.Epoch == GRefusalEpoch && used >= slot.Used ? &slot : nullptr;
}

// counts the watched thread's allocator calls for the length of one patcher call
struct WatchedCall {
    WatchedCall()
    {
        port::vita::GWatchedBlocks.store(0, std::memory_order_relaxed);
        port::vita::GWatchedBytes.store(0, std::memory_order_relaxed);
        port::vita::GWatchedThread.store(port::ThreadRegister(), std::memory_order_relaxed);
    }
    ~WatchedCall() { port::vita::GWatchedThread.store(0, std::memory_order_relaxed); }
};

void NoteRefusal(Refusal* table, uint32_t key, uint32_t used, int error, RefusalCount& count, const char* what)
{
    table[key % RefusalSlots] = {key, GRefusalEpoch, used, error};
    GRefusedSince = true;
    const int blocks = port::vita::GWatchedBlocks.load(std::memory_order_relaxed);
    if (blocks > 0) {
        GRefusalBlocks += blocks;
        GRefusalBytes += port::vita::GWatchedBytes.load(std::memory_order_relaxed);
    }
    const unsigned times = ++count.Asked;
    if ((times & (times - 1)) == 0)
        port::vita::Log("shader patcher: no %s program, 0x%08x (time %u, %u more not asked again); its area holds %u KB; the refused calls kept %d blocks, %u bytes",
                        what, static_cast<unsigned>(error), times, count.Spared, used / 1024, GRefusalBlocks, GRefusalBytes);
}

}

bool GxmInScene()
{
    return GInScene;
}

void GxmPrograms(const SceGxmVertexProgram** vertex, const SceGxmFragmentProgram** fragment)
{
    *vertex = static_cast<const SceGxmVertexProgram*>(GGiven.Vertex);
    *fragment = static_cast<const SceGxmFragmentProgram*>(GGiven.Fragment);
}

// gives back a vertex program made by the patcher
void GxmReleaseVertexProgram(SceGxmShaderPatcher* patcher, SceGxmVertexProgram* program)
{
    if (GMadeVertices)
        for (size_t i = 0; i < GMadeVertices->size(); i++)
            if ((*GMadeVertices)[i].second == program) {
                (*GMadeVertices)[i] = GMadeVertices->back();
                GMadeVertices->pop_back();
                sceGxmShaderPatcherReleaseVertexProgram(patcher, program);
                return;
            }
}

// whether the fragment program was made for this vertex shader (the patcher gives one fragment program to several vertex shaders)
bool GxmMadeFor(const SceGxmFragmentProgram* fragment, const SceGxmProgram* vertex)
{
    if (GMade)
        for (const MadeFragment& made : *GMade)
            if (made.Program == fragment && (!made.Vertex || made.Vertex == vertex))
                return true;
    return false;
}

// dev aid (EDAY_GXM_COUNT): the calls passed on and the ones left out, for the gxm count's report
extern "C" uint32_t GGxmFiltered[4][2];
uint32_t GGxmFiltered[4][2];

extern "C" {

// (a program set again is passed on: with repeats left out vita3k pairs a pixel program with an older vertex program)
void __real_sceGxmSetVertexProgram(SceGxmContext* context, const SceGxmVertexProgram* program);
void __wrap_sceGxmSetVertexProgram(SceGxmContext* context, const SceGxmVertexProgram* program)
{
    GGiven.Vertex = program;
    GGxmFiltered[0][0]++;
    __real_sceGxmSetVertexProgram(context, program);
}

void __real_sceGxmSetFragmentProgram(SceGxmContext* context, const SceGxmFragmentProgram* program);
void __wrap_sceGxmSetFragmentProgram(SceGxmContext* context, const SceGxmFragmentProgram* program)
{
    GGiven.Fragment = program;
    GGxmFiltered[1][0]++;
    __real_sceGxmSetFragmentProgram(context, program);
}

int __real_sceGxmSetVertexStream(SceGxmContext* context, unsigned int index, const void* data);
int __wrap_sceGxmSetVertexStream(SceGxmContext* context, unsigned int index, const void* data)
{
    if (index < Streams) {
        if (GGiven.StreamSet[index] && GGiven.Stream[index] == data) {
            GGxmFiltered[2][1]++;
            return 0;
        }
        GGiven.StreamSet[index] = true;
        GGiven.Stream[index] = data;
    }
    GGxmFiltered[2][0]++;
    return __real_sceGxmSetVertexStream(context, index, data);
}

// (the gxm takes a texture's control words when it is set, and vitaGL changes them in place: compared whole)
int __real_sceGxmSetFragmentTexture(SceGxmContext* context, unsigned int index, const SceGxmTexture* texture);
int __wrap_sceGxmSetFragmentTexture(SceGxmContext* context, unsigned int index, const SceGxmTexture* texture)
{
    if (!GInScene && index < Textures && texture) {
        GWaiting[index] = *texture;
        GWaits[index] = true;
        if (GOutside++ < 4)
            sceClibPrintf("gxm: texture %u set outside a scene, from %p\n", index, __builtin_return_address(0));
        return 0;
    }
    if (index < Textures && texture) {
        if (GGiven.TextureSet[index] && std::memcmp(&GGiven.Texture[index], texture, sizeof(SceGxmTexture)) == 0) {
            GGxmFiltered[3][1]++;
            return 0;
        }
        const int result = __real_sceGxmSetFragmentTexture(context, index, texture);
        GGiven.TextureSet[index] = result >= 0;
        GGiven.Texture[index] = *texture;
        GGxmFiltered[3][0]++;
        return result;
    }
    GGxmFiltered[3][0]++;
    return __real_sceGxmSetFragmentTexture(context, index, texture);
}

// the scenes of a small render target spread over more of them. a render target holds a few scenes at once (vitaGL makes those up
// to 128x128 with 2) and the next one waits in BeginScene until the gpu has finished one: the light pictures are 8 to 12 scenes a
// frame on one 16x16 target, so the gpu ran dry there each frame. EDAY_NO_SCENE_SPREAD: off
namespace {
struct Spread {
    const SceGxmRenderTarget* Of = nullptr; // vitaGL's, which the others stand in for
    unsigned Width = 0, Height = 0;
    std::vector<std::pair<const SceGxmRenderTarget*, unsigned>> Targets; // with their scene slots, vitaGL's first
    unsigned Slots = 0, At = 0, Count = 0;
    uint32_t Frame = 0, Tried = 0;
};
std::vector<Spread> GSpreads;
size_t GSpreadBytes;
// what the scenes waited in BeginScene, for the log: over 1 ms, and of those on small targets
struct BeginWaits {
    uint32_t Waits = 0, SmallWaits = 0, Frame = 0;
    unsigned long long Time = 0, SmallTime = 0;
} GBeginWaits;
// the scenes begun, by the size and format of their picture (0 for depth alone), for the log
struct SceneKind {
    uint32_t Width, Height, Format, Count;
};
SceneKind GSceneKinds[12];
uint32_t GSceneKindsFrom;
void CountScene(const SceGxmColorSurface* colour)
{
    const bool drawn = colour && sceGxmColorSurfaceGetData(colour);
    const SceneKind kind = {drawn ? sceGxmColorSurfaceGetStrideInPixels(colour) : 0u, 0u, drawn ? uint32_t(sceGxmColorSurfaceGetFormat(colour)) : 0u, 1u};
    for (SceneKind& known : GSceneKinds) {
        if (known.Count && (known.Width != kind.Width || known.Format != kind.Format))
            continue;
        const uint32_t before = known.Count;
        known = kind;
        known.Count = before + 1;
        break;
    }
    const uint32_t frames = vgl_framecount - GSceneKindsFrom;
    if (frames < 600)
        return;
    char line[512];
    int at = 0;
    for (const SceneKind& known : GSceneKinds)
        if (known.Count && at < int(sizeof(line)) - 48)
            at += std::snprintf(line + at, sizeof(line) - size_t(at), " | %u wide %08x: %.1f", unsigned(known.Width), unsigned(known.Format), double(known.Count) / frames);
    port::vita::Log("scenes a frame in %u frames%s; begun again to read their depth %.1f", unsigned(frames), at ? line : "", double(port::gfx::gpu::TakeDepthReadBreaks()) / frames);
    std::fill(std::begin(GSceneKinds), std::end(GSceneKinds), SceneKind{});
    GSceneKindsFrom = vgl_framecount;
}

bool Spreads()
{
    static const bool off = std::getenv("EDAY_NO_SCENE_SPREAD") != nullptr;
    return !off;
}

// one more render target of the size with 8 slots, while main memory has room beside it
void Widen(Spread& spread)
{
    constexpr size_t MainLeft = 2560 * 1024, MostBytes = 1024 * 1024;
    if (spread.Targets.size() >= 3 || GSpreadBytes >= MostBytes || (spread.Tried && vgl_framecount - spread.Tried < 600))
        return;
    spread.Tried = vgl_framecount;
    SceGxmRenderTargetParams params;
    std::memset(&params, 0, sizeof(params));
    params.width = static_cast<uint16_t>(spread.Width);
    params.height = static_cast<uint16_t>(spread.Height);
    params.scenesPerFrame = 8;
    params.multisampleMode = SCE_GXM_MULTISAMPLE_NONE;
    params.driverMemBlock = -1;
    unsigned bytes = 0;
    SceKernelFreeMemorySizeInfo info;
    std::memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    SceGxmRenderTarget* made = nullptr;
    if (sceGxmGetRenderTargetMemSize(&params, &bytes) < 0 || GSpreadBytes + bytes > MostBytes || sceKernelGetFreeMemorySize(&info) < 0 ||
        static_cast<size_t>(info.size_user) < bytes + MainLeft || sceGxmCreateRenderTarget(&params, &made) < 0 || !made) {
        port::vita::Log("render target %ux%u for its %u scenes a frame: not made (%u KB, main memory free %u KB)", spread.Width, spread.Height, spread.Count,
                  bytes / 1024, static_cast<unsigned>(info.size_user / 1024));
        return;
    }
    spread.Targets.push_back({made, 8});
    spread.Slots += 8;
    GSpreadBytes += bytes;
    port::vita::Log("render target %ux%u for its %u scenes a frame: one more with 8, %u KB (%u slots now)", spread.Width, spread.Height, spread.Count, bytes / 1024,
              spread.Slots);
}

// the render target a scene begins with: in turn over the slots of all of the size, so that a scene waits only for one a whole
// turn back
const SceGxmRenderTarget* SpreadTarget(const SceGxmRenderTarget* target, bool* small)
{
    static size_t last;
    Spread* spread = last < GSpreads.size() && GSpreads[last].Of == target ? &GSpreads[last] : nullptr;
    for (size_t i = 0; !spread && i < GSpreads.size(); i++)
        if (GSpreads[i].Of == target)
            spread = &GSpreads[last = i];
    *small = spread != nullptr;
    if (!spread || !Spreads())
        return target;
    if (spread->Frame != vgl_framecount) {
        // (more scenes in the last frame than slots: one of the same frame was waited for)
        if (spread->Count > spread->Slots)
            Widen(*spread);
        spread->Frame = vgl_framecount;
        spread->Count = 0;
    }
    spread->Count++;
    unsigned at = spread->At++ % spread->Slots;
    for (const auto& one : spread->Targets) {
        if (at < one.second)
            return one.first;
        at -= one.second;
    }
    return target;
}
}

// a small render target vitaGL made (scenes: its slots), whose scenes may be spread
void SpreadScenes(const SceGxmRenderTarget* target, unsigned width, unsigned height, unsigned scenes)
{
    if (!target || !scenes)
        return;
    for (const Spread& spread : GSpreads)
        if (spread.Of == target)
            return;
    Spread spread;
    spread.Of = target;
    spread.Width = width;
    spread.Height = height;
    spread.Targets.push_back({target, scenes});
    spread.Slots = scenes;
    GSpreads.push_back(spread);
}

#ifdef EDAY_CENSUS
// (EDAY_RING_WATCH, VitaGfx.cpp: the ring stays where it is, but is told as too small)
int __real_sceGxmCreateContext(const SceGxmContextParams* params, SceGxmContext** context);
int __wrap_sceGxmCreateContext(const SceGxmContextParams* params, SceGxmContext** context)
{
    SceGxmContextParams given = *params;
    if (std::getenv("EDAY_RING_WATCH"))
        given.vdmRingBufferMemSize = 16;
    return __real_sceGxmCreateContext(&given, context);
}
#endif

int __real_sceGxmBeginScene(SceGxmContext* context, unsigned int flags, const SceGxmRenderTarget* target, const SceGxmValidRegion* region,
                            SceGxmSyncObject* vertexSync, SceGxmSyncObject* fragmentSync, const SceGxmColorSurface* colour,
                            const SceGxmDepthStencilSurface* depth);
int __wrap_sceGxmBeginScene(SceGxmContext* context, unsigned int flags, const SceGxmRenderTarget* target, const SceGxmValidRegion* region,
                            SceGxmSyncObject* vertexSync, SceGxmSyncObject* fragmentSync, const SceGxmColorSurface* colour,
                            const SceGxmDepthStencilSurface* depth)
{
    Forget();
    GColourFormat = colour ? uint32_t(sceGxmColorSurfaceGetFormat(colour)) : 0;
#ifdef EDAY_CENSUS
    // (video memory is mapped from 0x60000000 on, contiguous main memory from 0x70000000, the rest from 0x80000000)
    const auto main = [](const void* at) { return reinterpret_cast<uintptr_t>(at) >= 0x70000000u; };
    const bool loads = depth && depth->depthData && sceGxmDepthStencilSurfaceGetForceLoadMode(depth) == SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_ENABLED;
    const bool stores = depth && depth->depthData && sceGxmDepthStencilSurfaceGetForceStoreMode(depth) == SCE_GXM_DEPTH_STENCIL_FORCE_STORE_ENABLED;
    CENSUS_ADD("gpu/scene", "depth loaded", loads);
    CENSUS_ADD("gpu/scene", "depth stored", stores);
    CENSUS_ADD("gpu/scene", "depth loaded or stored in main memory", (loads || stores) && main(depth->depthData));
    const void* const picture = colour ? sceGxmColorSurfaceGetData(colour) : nullptr;
    CENSUS_ADD("gpu/scene", "scenes with a colour picture", picture != nullptr);
    CENSUS_ADD("gpu/scene", "scenes whose colour is in main memory", picture && main(picture));
    static const void* lastPicture;
    CENSUS_ADD("gpu/scene", "scenes into the picture of the scene before", picture && picture == lastPicture);
    lastPicture = picture;
    CENSUS_SCOPE("gpu/scene", "scenes begun");
#endif
    CountScene(colour);
    bool small = false;
    target = SpreadTarget(target, &small);
    const SceUInt64 begun = sceKernelGetProcessTimeWide();
    if (!region)
        region = port::gfx::gpu::RegionOf(colour);
    const int result = __real_sceGxmBeginScene(context, flags, target, region, vertexSync, fragmentSync, colour, depth);
    // (scenes that waited for a slot of their render target, logged every 300 frames)
    if (const SceUInt64 waited = sceKernelGetProcessTimeWide() - begun; waited > 1000) {
        GBeginWaits.Waits++;
        GBeginWaits.Time += waited;
        GBeginWaits.SmallWaits += small;
        GBeginWaits.SmallTime += small ? waited : 0;
    }
    if (vgl_framecount - GBeginWaits.Frame >= 300) {
        if (GBeginWaits.Waits)
            port::vita::Log("scene begins that waited over 1 ms in %u frames: %u, %llu ms; on small targets %u, %llu ms", unsigned(vgl_framecount - GBeginWaits.Frame),
                            GBeginWaits.Waits, GBeginWaits.Time / 1000, GBeginWaits.SmallWaits, GBeginWaits.SmallTime / 1000);
        GBeginWaits = BeginWaits{};
        GBeginWaits.Frame = vgl_framecount;
    }
    GInScene = result >= 0;
    for (unsigned i = 0; GInScene && i < Textures; i++)
        if (GWaits[i]) {
            GWaits[i] = false;
            __wrap_sceGxmSetFragmentTexture(context, i, &GWaiting[i]);
        }
    if (result < 0) {
        // (everything drawn until the next scene is lost)
        static unsigned refused;
        if (const unsigned times = ++refused; (times & (times - 1)) == 0)
            port::vita::Log("gxm: NO SCENE begun: 0x%08x (time %u)", static_cast<unsigned>(result), times);
    }
    return result;
}

#ifdef EDAY_CENSUS
// whether the vertex program writes every coordinate the fragment program reads. the console draws a pair that does not fit
// wrongly and says nothing, vita3k ends on it. the block after a program's header has a vertex program's outputs in three bits a
// coordinate, and a fragment program's inputs as a list: a coordinate handed to the program in bits 12 to 15, one that a texture is
// read by before the program starts in bits 0 to 3
static bool Fits(const SceGxmProgram* vertex, const SceGxmProgram* fragment)
{
    const auto word = [](const SceGxmProgram* program, uint32_t at) {
        uint32_t value;
        std::memcpy(&value, reinterpret_cast<const uint8_t*>(program) + at, 4);
        return value;
    };
    const uint32_t outputs = 0x2c + word(vertex, 0x2c), inputs = 0x2c + word(fragment, 0x2c);
    const uint32_t written = word(vertex, outputs + 20), count = word(fragment, inputs + 12) & 0xffff;
    const auto missing = [written](uint32_t which) { return which < 10 && !(written >> (3 * which) & 7); };
    for (uint32_t i = 0; i < std::min(count, 32u); i++) {
        const uint32_t input = word(fragment, inputs + 20 + 16 * i);
        if ((!(input & 0x40000000) && missing(input >> 12 & 15)) || (!(input & 0x400) && missing(input & 15)))
            return false;
    }
    return true;
}
static std::map<std::pair<const void*, const void*>, bool>* GFits;
static bool FitsNow()
{
    static const void* last[2];
    static bool lastFits = true;
    if (GFits && last[0] == GGiven.Vertex && last[1] == GGiven.Fragment)
        return lastFits;
    if (!GGiven.Vertex || !GGiven.Fragment)
        return true;
    if (!GFits)
        GFits = new std::map<std::pair<const void*, const void*>, bool>;
    last[0] = GGiven.Vertex;
    last[1] = GGiven.Fragment;
    // (by the shaders: a vertex program let go of by a trim leaves its address to another)
    const SceGxmProgram* const vertex = sceGxmVertexProgramGetProgram(static_cast<const SceGxmVertexProgram*>(GGiven.Vertex));
    const SceGxmProgram* const fragment = sceGxmFragmentProgramGetProgram(static_cast<const SceGxmFragmentProgram*>(GGiven.Fragment));
    const auto found = GFits->try_emplace({vertex, fragment}, true);
    if (found.second) {
        found.first->second = !vertex || !fragment || Fits(vertex, fragment);
        if (!found.first->second) {
            port::vita::Log("PAIR THAT DOES NOT FIT: the vertex program does not write what the fragment program reads, its draws are left out");
            port::gfx::gpu::TellPair(vertex, fragment);
        }
    }
    return lastFits = found.first->second;
}
#endif

// dev aid (EDAY_PAIR_LOG): programs drawn together with a state for the first time, which is when vita3k makes a pipeline
int __real_sceGxmDraw(SceGxmContext* context, SceGxmPrimitiveType type, SceGxmIndexFormat format, const void* indices, unsigned int count);
int __wrap_sceGxmDraw(SceGxmContext* context, SceGxmPrimitiveType type, SceGxmIndexFormat format, const void* indices, unsigned int count)
{
    static const bool tells = std::getenv("EDAY_PAIR_LOG") != nullptr;
    if (__builtin_expect(tells, 0)) {
        const auto vertex = static_cast<const SceGxmVertexProgram*>(GGiven.Vertex);
        const auto fragment = static_cast<const SceGxmFragmentProgram*>(GGiven.Fragment);
        std::vector<uintptr_t> key = {reinterpret_cast<uintptr_t>(vertex), reinterpret_cast<uintptr_t>(fragment), uintptr_t(type), uintptr_t(GColourFormat)};
#ifdef EDAY_GXM_STATES
        for (int which : {FrontDepthFunc, FrontDepthWrite, FrontStencil, BackStencil, FrontPolygon, Cull})
            key.insert(key.end(), GHeld[which].Value, GHeld[which].Value + 6);
#endif
        static std::set<std::vector<uintptr_t>> seen;
        if (seen.insert(key).second) {
            // (told by their contents: compared with the compiled files afterwards)
            const auto hash = [](const SceGxmProgram* program) {
                uint32_t value = 2166136261u;
                for (unsigned i = 0, size = program ? sceGxmProgramGetSize(program) : 0; i < size; i++)
                    value = (value ^ reinterpret_cast<const uint8_t*>(program)[i]) * 16777619u;
                return value;
            };
            port::vita::Log("pipeline %u: vertex %p %08x, fragment %p %08x, primitive %x, colour format %x, count %u", unsigned(seen.size()), static_cast<const void*>(vertex),
                            unsigned(hash(vertex ? sceGxmVertexProgramGetProgram(vertex) : nullptr)), static_cast<const void*>(fragment),
                            unsigned(hash(fragment ? sceGxmFragmentProgramGetProgram(fragment) : nullptr)), unsigned(type), unsigned(GColourFormat), count);
            port::gfx::gpu::TellPair(vertex ? sceGxmVertexProgramGetProgram(vertex) : nullptr, fragment ? sceGxmFragmentProgramGetProgram(fragment) : nullptr);
        }
    }
#ifdef EDAY_CENSUS
    if (!FitsNow())
        return 0;
#endif
    return __real_sceGxmDraw(context, type, format, indices, count);
}

int __real_sceGxmEndScene(SceGxmContext* context, const SceGxmNotification* vertexNotification, const SceGxmNotification* fragmentNotification);
// how far the gpu has got, for memory it reads in place. vitaGL ends every scene with a notification of its own, whose value goes up
// by one a scene: the number of the last one ended, and the word the gpu writes when that scene's fragments are done.
// EDAY_NO_SCENE_FENCE=1: told nothing, a frame then counts as done once the gpu's thread has handed it on
std::atomic<uint32_t> GScenesEnded{0};

int __wrap_sceGxmEndScene(SceGxmContext* context, const SceGxmNotification* vertexNotification, const SceGxmNotification* fragmentNotification)
{
    Forget();
    GInScene = false;
    CENSUS_SCOPE("gpu/scene", "scenes ended");
    const int result = __real_sceGxmEndScene(context, vertexNotification, fragmentNotification);
    static const bool off = std::getenv("EDAY_NO_SCENE_FENCE") != nullptr;
    if (result >= 0 && fragmentNotification && fragmentNotification->address == sceGxmGetNotificationRegion() && !off)
        GScenesEnded.store(fragmentNotification->value, std::memory_order_release);
    return result;
}

// no blending and a whole mask given as no blend info at all: the gpu then skips what such a surface hides
int __real_sceGxmShaderPatcherCreateFragmentProgram(SceGxmShaderPatcher* patcher, SceGxmShaderPatcherId id, SceGxmOutputRegisterFormat format,
                                                    SceGxmMultisampleMode samples, const SceGxmBlendInfo* blend, const SceGxmProgram* vertex,
                                                    SceGxmFragmentProgram** program);
int __wrap_sceGxmShaderPatcherCreateFragmentProgram(SceGxmShaderPatcher* patcher, SceGxmShaderPatcherId id, SceGxmOutputRegisterFormat format,
                                                    SceGxmMultisampleMode samples, const SceGxmBlendInfo* blend, const SceGxmProgram* vertex,
                                                    SceGxmFragmentProgram** program)
{
    if (blend && blend->colorMask == SCE_GXM_COLOR_MASK_ALL && blend->colorFunc == SCE_GXM_BLEND_FUNC_NONE && blend->alphaFunc == SCE_GXM_BLEND_FUNC_NONE)
        blend = nullptr;
    MadeFragment made = {id, vertex, format, samples, blend != nullptr, 0, nullptr};
    static_assert(sizeof(*blend) == 4);
    if (blend)
        std::memcpy(&made.Blend, blend, 4);
    if (!GMade)
        GMade = new std::vector<MadeFragment>;
    for (MadeFragment& known : *GMade)
        if (known.Id == id && known.Vertex == vertex && known.Blend == made.Blend && known.Blends == made.Blends && known.Format == format && known.Samples == samples) {
            *program = known.Program;
            std::swap(known, GMade->front()); // the few that alternate are found at once
            return 0;
        }
    const auto keyOf = [&] {
        const uintptr_t words[6] = {reinterpret_cast<uintptr_t>(id), reinterpret_cast<uintptr_t>(vertex), uintptr_t(format), uintptr_t(samples), uintptr_t(made.Blends), made.Blend};
        return HashBytes(2166136261u, words, sizeof(words)) | 1;
    };
    uint32_t key = 0, used = 0;
    if (__builtin_expect(GAnyFragmentRefusal, 0)) {
        key = keyOf();
        used = sceGxmShaderPatcherGetFragmentUsseMemAllocated(patcher);
        if (const Refusal* const refused = Refused(GFragmentRefusals, key, used)) {
            GFragmentRefused.Spared++;
            GRefusedSince = true;
            return refused->Error;
        }
    }
    CENSUS_SCOPE("gpu/scene", "fragment programs made by the patcher");
    int result;
    {
        const WatchedCall watched;
        result = __real_sceGxmShaderPatcherCreateFragmentProgram(patcher, id, format, samples, blend, vertex, program);
    }
    if (result < 0) {
        if (!GAnyFragmentRefusal) {
            GAnyFragmentRefusal = true;
            key = keyOf();
            used = sceGxmShaderPatcherGetFragmentUsseMemAllocated(patcher);
        }
        NoteRefusal(GFragmentRefusals, key, used, result, GFragmentRefused, "fragment");
        return result;
    }
    CENSUS_HOLD("gpu/scene", "fragment programs", 1);
    CENSUS_HOLD("gpu/scene", "fragment programs that blend or mask (no hidden surface removal)", blend != nullptr);
    made.Program = *program;
    GMade->push_back(made);
    return result;
}

int __real_sceGxmShaderPatcherCreateVertexProgram(SceGxmShaderPatcher* patcher, SceGxmShaderPatcherId id, const SceGxmVertexAttribute* attributes,
                                                  unsigned int attributeCount, const SceGxmVertexStream* streams, unsigned int streamCount,
                                                  SceGxmVertexProgram** program);
int __wrap_sceGxmShaderPatcherCreateVertexProgram(SceGxmShaderPatcher* patcher, SceGxmShaderPatcherId id, const SceGxmVertexAttribute* attributes,
                                                  unsigned int attributeCount, const SceGxmVertexStream* streams, unsigned int streamCount,
                                                  SceGxmVertexProgram** program)
{
    const auto keyOf = [&] {
        uint32_t hash = HashBytes(2166136261u, &id, sizeof(id));
        hash = HashBytes(hash, attributes, attributeCount * sizeof(*attributes));
        return HashBytes(hash, streams, streamCount * sizeof(*streams)) | 1;
    };
    uint32_t key = 0, used = 0;
    if (__builtin_expect(GAnyVertexRefusal, 0)) {
        key = keyOf();
        used = sceGxmShaderPatcherGetVertexUsseMemAllocated(patcher);
        if (const Refusal* const refused = Refused(GVertexRefusals, key, used)) {
            GVertexRefused.Spared++;
            GRefusedSince = true;
            return refused->Error;
        }
    }
    int result;
    {
        const WatchedCall watched;
        result = __real_sceGxmShaderPatcherCreateVertexProgram(patcher, id, attributes, attributeCount, streams, streamCount, program);
    }
    if (result < 0) {
        if (!GAnyVertexRefusal) {
            GAnyVertexRefusal = true;
            key = keyOf();
            used = sceGxmShaderPatcherGetVertexUsseMemAllocated(patcher);
        }
        NoteRefusal(GVertexRefusals, key, used, result, GVertexRefused, "vertex");
    } else {
        if (!GMadeVertices)
            GMadeVertices = new std::vector<std::pair<const SceGxmProgram*, SceGxmVertexProgram*>>;
        GMadeVertices->push_back({sceGxmShaderPatcherGetProgramFromId(id), *program});
    }
    return result;
}

// a shader's programs are given back before it goes, those made of it and the fragment programs made for it as the vertex shader.
// the patcher knows them by the shaders' addresses: the next shader to lie there would be given a program of the old one
int __real_sceGxmShaderPatcherForceUnregisterProgram(SceGxmShaderPatcher* patcher, SceGxmShaderPatcherId id);
int __wrap_sceGxmShaderPatcherForceUnregisterProgram(SceGxmShaderPatcher* patcher, SceGxmShaderPatcherId id)
{
    const SceGxmProgram* const shader = sceGxmShaderPatcherGetProgramFromId(id);
    if (GMade) {
        const auto goes = [&](const MadeFragment& made) {
            if (made.Id != id && (!shader || made.Vertex != shader))
                return false;
            sceGxmShaderPatcherReleaseFragmentProgram(patcher, made.Program);
            return true;
        };
        GMade->erase(std::remove_if(GMade->begin(), GMade->end(), goes), GMade->end());
    }
    if (GMadeVertices && shader) {
        const auto goes = [&](const std::pair<const SceGxmProgram*, SceGxmVertexProgram*>& made) {
            if (made.first != shader)
                return false;
            sceGxmShaderPatcherReleaseVertexProgram(patcher, made.second);
            return true;
        };
        GMadeVertices->erase(std::remove_if(GMadeVertices->begin(), GMadeVertices->end(), goes), GMadeVertices->end());
    }
    GGiven.Vertex = GGiven.Fragment = nullptr;
#ifdef EDAY_CENSUS
    if (GFits) {
        delete GFits;
        GFits = nullptr;
    }
#endif
    // (another shader may get this id)
    GRefusalEpoch++;
    return __real_sceGxmShaderPatcherForceUnregisterProgram(patcher, id);
}

#ifdef EDAY_GXM_STATES
// (a stencil change alone is twelve calls from vitaGL, most of them with what was set)
uint32_t GGxmStates[2];

static bool Holds(int which, uint32_t a, uint32_t b = 0, uint32_t c = 0, uint32_t d = 0, uint32_t e = 0, uint32_t f = 0)
{
    Held& held = GHeld[which];
    const uint32_t now[6] = {a, b, c, d, e, f};
    if (held.Known && std::memcmp(held.Value, now, sizeof(now)) == 0) {
        GGxmStates[1]++;
        return true;
    }
    held.Known = true;
    std::memcpy(held.Value, now, sizeof(now));
    GGxmStates[0]++;
    return false;
}

#define WRAP_ONE(name, type, which) \
    void __real_##name(SceGxmContext* context, type value); \
    void __wrap_##name(SceGxmContext* context, type value) \
    { \
        if (!Holds(which, static_cast<uint32_t>(value))) \
            __real_##name(context, value); \
    }
WRAP_ONE(sceGxmSetFrontDepthFunc, SceGxmDepthFunc, FrontDepthFunc)
WRAP_ONE(sceGxmSetBackDepthFunc, SceGxmDepthFunc, BackDepthFunc)
WRAP_ONE(sceGxmSetFrontDepthWriteEnable, SceGxmDepthWriteMode, FrontDepthWrite)
WRAP_ONE(sceGxmSetBackDepthWriteEnable, SceGxmDepthWriteMode, BackDepthWrite)
WRAP_ONE(sceGxmSetFrontStencilRef, unsigned int, FrontStencilRef)
WRAP_ONE(sceGxmSetBackStencilRef, unsigned int, BackStencilRef)
WRAP_ONE(sceGxmSetFrontPolygonMode, SceGxmPolygonMode, FrontPolygon)
WRAP_ONE(sceGxmSetBackPolygonMode, SceGxmPolygonMode, BackPolygon)
WRAP_ONE(sceGxmSetCullMode, SceGxmCullMode, Cull)

#define WRAP_STENCIL(name, which) \
    void __real_##name(SceGxmContext* context, SceGxmStencilFunc func, SceGxmStencilOp fail, SceGxmStencilOp depthFail, SceGxmStencilOp pass, \
                       unsigned char compare, unsigned char write); \
    void __wrap_##name(SceGxmContext* context, SceGxmStencilFunc func, SceGxmStencilOp fail, SceGxmStencilOp depthFail, SceGxmStencilOp pass, \
                       unsigned char compare, unsigned char write) \
    { \
        if (!Holds(which, static_cast<uint32_t>(func), static_cast<uint32_t>(fail), static_cast<uint32_t>(depthFail), static_cast<uint32_t>(pass), compare, write)) \
            __real_##name(context, func, fail, depthFail, pass, compare, write); \
    }
WRAP_STENCIL(sceGxmSetFrontStencilFunc, FrontStencil)
WRAP_STENCIL(sceGxmSetBackStencilFunc, BackStencil)

#define WRAP_BIAS(name, which) \
    void __real_##name(SceGxmContext* context, int factor, int units); \
    void __wrap_##name(SceGxmContext* context, int factor, int units) \
    { \
        if (!Holds(which, static_cast<uint32_t>(factor), static_cast<uint32_t>(units))) \
            __real_##name(context, factor, units); \
    }
WRAP_BIAS(sceGxmSetFrontDepthBias, FrontBias)
WRAP_BIAS(sceGxmSetBackDepthBias, BackBias)

void __real_sceGxmSetViewport(SceGxmContext* context, float x, float xScale, float y, float yScale, float z, float zScale);
void __wrap_sceGxmSetViewport(SceGxmContext* context, float x, float xScale, float y, float yScale, float z, float zScale)
{
    const auto bits = [](float value) { return __builtin_bit_cast(uint32_t, value); };
    if (!Holds(Viewport, bits(x), bits(xScale), bits(y), bits(yScale), bits(z), bits(zScale)))
        __real_sceGxmSetViewport(context, x, xScale, y, yScale, z, zScale);
}

void __real_sceGxmSetRegionClip(SceGxmContext* context, SceGxmRegionClipMode mode, unsigned int xMin, unsigned int yMin, unsigned int xMax, unsigned int yMax);
void __wrap_sceGxmSetRegionClip(SceGxmContext* context, SceGxmRegionClipMode mode, unsigned int xMin, unsigned int yMin, unsigned int xMax, unsigned int yMax)
{
    if (!Holds(Clip, static_cast<uint32_t>(mode), xMin, yMin, xMax, yMax))
        __real_sceGxmSetRegionClip(context, mode, xMin, yMin, xMax, yMax);
}
#endif

}

namespace port::vita {

bool TakePatcherRefusals()
{
    const bool refused = GRefusedSince;
    GRefusedSince = false;
    return refused;
}

void ReportPatcher(const char* when)
{
    if (!GVertexRefused.Asked && !GFragmentRefused.Asked)
        return;
    Log("shader patcher refusals (%s): vertex programs %u refused and %u more not asked again, fragment programs %u and %u; the refused calls kept %d blocks, "
        "%u bytes of the c allocator",
        when, GVertexRefused.Asked, GVertexRefused.Spared, GFragmentRefused.Asked, GFragmentRefused.Spared, GRefusalBlocks, GRefusalBytes);
}

}

namespace port::gfx::gpu {
uint32_t ScenesEnded() { return GScenesEnded.load(std::memory_order_acquire); }
uint32_t ScenesDone() { return *sceGxmGetNotificationRegion(); }
}
