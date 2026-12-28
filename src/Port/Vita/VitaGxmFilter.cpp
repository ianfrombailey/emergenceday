// vitaGL gives the gxm every texture and vertex stream again for each draw (tens of thousands of gxm calls a frame, each an
// import in vita3k). these wraps (-Wl,--wrap) pass on only what differs from what the context was last given in the same
// scene; a scene's begin and end forget it all.
#include "PortCensus.h"

#include "VitaPort.h"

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
    if (result < 0)
        sceClibPrintf("gxm: no scene: 0x%08x\n", static_cast<unsigned>(result));
    return result;
}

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
    return __real_sceGxmDraw(context, type, format, indices, count);
}

int __real_sceGxmEndScene(SceGxmContext* context, const SceGxmNotification* vertexNotification, const SceGxmNotification* fragmentNotification);
// port: a fence the gpu writes when a scene's fragments are done (scenes that bring their own notification are passed by):
// how far the gpu has got, for memory the gpu reads in place (the movies' planes, VitaGfx.cpp ReadInPlace)
constexpr unsigned kFenceSlot = 400; // (vitaGL uses the first word of the region for its query fence)
std::atomic<uint32_t> GScenesEnded{0};

int __wrap_sceGxmEndScene(SceGxmContext* context, const SceGxmNotification* vertexNotification, const SceGxmNotification* fragmentNotification)
{
    Forget();
    GInScene = false;
    CENSUS_SCOPE("gpu/scene", "scenes ended");
    SceGxmNotification fence;
    if (!fragmentNotification) {
        static bool started;
        if (!started) {
            started = true;
            sceGxmGetNotificationRegion()[kFenceSlot] = 0;
        }
        fence.address = sceGxmGetNotificationRegion() + kFenceSlot;
        fence.value = GScenesEnded.load(std::memory_order_relaxed) + 1;
        fragmentNotification = &fence;
        const int result = __real_sceGxmEndScene(context, vertexNotification, fragmentNotification);
        if (result >= 0)
            GScenesEnded.store(fence.value, std::memory_order_release);
        return result;
    }
    return __real_sceGxmEndScene(context, vertexNotification, fragmentNotification);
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
    for (const MadeFragment& known : *GMade)
        if (known.Id == id && known.Vertex == vertex && known.Blend == made.Blend && known.Blends == made.Blends && known.Format == format && known.Samples == samples) {
            *program = known.Program;
            return 0;
        }
    CENSUS_SCOPE("gpu/scene", "fragment programs made by the patcher");
    const int result = __real_sceGxmShaderPatcherCreateFragmentProgram(patcher, id, format, samples, blend, vertex, program);
    if (result < 0) {
        sceClibPrintf("gxm: no fragment program: 0x%08x, %u made\n", static_cast<unsigned>(result), static_cast<unsigned>(GMade->size()));
        return result;
    }
    CENSUS_HOLD("gpu/scene", "fragment programs", 1);
    CENSUS_HOLD("gpu/scene", "fragment programs that blend or mask (no hidden surface removal)", blend != nullptr);
    made.Program = *program;
    GMade->push_back(made);
    return result;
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

namespace port::gfx::gpu {
uint32_t ScenesEnded() { return GScenesEnded.load(std::memory_order_acquire); }
uint32_t ScenesDone() { return sceGxmGetNotificationRegion()[kFenceSlot]; }
}
