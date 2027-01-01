#include <malloc.h>
// the vita's graphics backend on vitaGL, run by the gpu thread (VitaGpu.h). shaders are the console's microcode translated to cg (XenosCg)
// and compiled per pair of shaders; vertex streams are converted to what the gpu reads; targets are drawn top row
// first, as d3d keeps them.
#include "PortStages.h"
#include "VitaGpu.h"
#include "HostVita.h"
#include "PortCensus.h"
#include "PortThread.h"
#include "PlainShaders.h"
#include "VitaPort.h"
#include "VitaShaderCompiler.h"
#include "VitaJoinRecord.h"
#include "VitaShaderJoin.h"
#include "XenosCg.h"

#include <vitaGL.h>

#include <arm_neon.h>

#include <psp2/gxm.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/dmac.h>
#include <psp2/io/stat.h>

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <array>
#include <atomic>
#include <cctype>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <mutex>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

// the vitaGL clone's memory map hooks (vitaGL.h, emergenceday patch)
extern "C" {
extern void* (*vgl_overflow_alloc)(size_t alignment, size_t size);
extern int (*vgl_foreign_free)(void* ptr);
extern size_t (*vgl_foreign_size)(void* ptr);
}

// vitaGL's own
// vitaGL's swap interval (its display callback waits this many refreshes); the present interval below
extern "C" uint32_t vsync_interval;
extern "C" void* vglCreateDisplaySync(void);
extern "C" void vglSetFramebufferSync(void* sync);
extern "C" void vglSwapBuffersFrom(void* addr, void* sync);
extern "C" int vgl_display_result;
// (this project's vitaGL: the next colour attachment is a surface written through the gamma curve)
extern std::atomic<uint32_t> GPresentInterval;
extern std::atomic<uint64_t> GMovieFrameAt;
extern "C" {
extern SceGxmContext* gxm_context;
extern GLboolean dirty_scissor_state, is_rendering_display;
extern GLuint cur_program;
uint64_t VITAGL_XXH3_64bits(const void* data, size_t size); // the cache name of a cg text
extern GLboolean dirty_shader_frag_unifs, dirty_shader_vert_unifs;
extern float x_port, x_scale, y_port, y_scale, z_port, z_scale;
extern GLuint cur_program;
extern void *active_write_fb, *in_use_framebuffer;
extern GLboolean dirty_query, dirty_framebuffer;
extern SceGxmShaderPatcher* gxm_shader_patcher;
extern uint32_t blend_info; // (a union around one word)
extern GLboolean is_fbo_float;
extern uint32_t vgl_framecount;
void* vglReserveUniformCircularPoolBuffer(uint32_t size); // from the frame's part of vitaGL's pool
void* get_free_render_target(int w, int h);
void SpreadScenes(const SceGxmRenderTarget* target, unsigned width, unsigned height, unsigned scenes);
extern uint64_t vgl_last_shader_hash; // (patched in: the cache name of the last shader compiled)
extern GLboolean vgl_gpu_is_idle; // (patched in: glDeleteProgram does not wait for the gpu itself)
extern const void* (*vgl_find_shader)(int vertex, uint64_t hash, size_t* size); // (patched in: compiled shaders of our own)
extern void *vdm_ring_buffer_addr[], *vertex_ring_buffer_addr[], *fragment_ring_buffer_addr[];
void __real_glViewport(GLint x, GLint y, GLsizei width, GLsizei height);
}

// the scissor as the backend last set it, in the target's own rows (top first); width 0 for none
static int GClip[4];

// in place of vitaGL's update_scissor_test (linked with --wrap): that one draws the scissor into the depth surface's mask,
// and everything drawn after it is lost. the gpu's region clip does instead, in steps of a 32 pixel tile.
extern "C" void __wrap_update_scissor_test()
{
    if (GClip[2] > GClip[0] && GClip[3] > GClip[1])
        sceGxmSetRegionClip(gxm_context, SCE_GXM_REGION_CLIP_OUTSIDE, GClip[0], GClip[1], GClip[2] - 1, GClip[3] - 1);
    else
        sceGxmSetRegionClip(gxm_context, SCE_GXM_REGION_CLIP_NONE, 0, 0, 0, 0);
    dirty_scissor_state = GL_FALSE;
}

// vitaGL halves the size in whole numbers, so a target one pixel high gets nothing (linked with --wrap)
extern "C" void __wrap_glViewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    __real_glViewport(x, y, width, height);
    if (!((width | height) & 1))
        return;
    const float right = width & 1 ? 0.5f : 0.f, down = height & 1 ? (is_rendering_display ? -0.5f : 0.5f) : 0.f;
    x_scale += right;
    x_port += right;
    y_scale += down;
    y_port += down;
    sceGxmSetViewport(gxm_context, x_port, x_scale, y_port, y_scale, z_port, z_scale);
}

#ifdef EDAY_TLS_COUNT
extern "C" unsigned GTlsLookups;
extern "C" void LogTlsHot();
#endif

// VitaGxmFilter.cpp: whether a scene is open, and the programs the context holds
bool GxmInScene();
void GxmPrograms(const SceGxmVertexProgram** vertex, const SceGxmFragmentProgram** fragment);
bool GxmMadeFor(const SceGxmFragmentProgram* fragment, const SceGxmProgram* vertex);
void GxmReleaseVertexProgram(SceGxmShaderPatcher* patcher, SceGxmVertexProgram* program);

namespace port::gfx::gpu {

// the gpu's scene fence (VitaGxmFilter.cpp): scenes ended so far, and those whose fragments are done
uint32_t ScenesEnded();
const SceGxmValidRegion* RegionOf(const SceGxmColorSurface* surface);
uint32_t ScenesDone();
// lines whose questions are answered are only written with EDAY_FULL_LOG=1: each costs a write to the card
static bool FullLog()
{
    static const bool on = std::getenv("EDAY_FULL_LOG") && std::atoi(std::getenv("EDAY_FULL_LOG")) != 0;
    return on;
}
#define LOG_SETTLED(...)            \
    do {                            \
        if (FullLog())              \
            vita::Log(__VA_ARGS__); \
    } while (0)
// the scenes ended up to the last present (the writer's UploadTaken waits for the gpu to be done with them)
std::atomic<uint32_t> GPresentFence{0};
// dev aid: EDAY_COPY_PLANES=1 copies the movies' planes into vitaGL's memory (ReadInPlace off)
bool InPlaceOn()
{
    static const bool off = std::getenv("EDAY_COPY_PLANES") != nullptr;
    return !off;
}

// four bytes the game holds last first: the vertex shader turns them round, so the vertices are read where they are
bool IsReversed(const VertexElement& element)
{
    constexpr uint32_t bytes = 6, reversed = 0x53;
    return (element.Type & 0x3f) == bytes && (element.Type >> 10 & 0xfff) == reversed;
}
// a colour held blue first, turned by the vertex shader too: the light of each vertex of a placed mesh is made of these.
// EDAY_NO_COLOUR_TURN=1 converts them into a kept copy instead
bool IsSwapped(const VertexElement& element)
{
    static const bool off = std::getenv("EDAY_NO_COLOUR_TURN") != nullptr;
    constexpr uint32_t bytes = 6, swapped = 0x60a;
    return (element.Type & 0x3f) == bytes && (element.Type >> 10 & 0xfff) == swapped && !off;
}

// all the gpu was given done, before memory it may still use is let go of: vitaGL's copies are a queue of their own, which
// glFinish does not wait for (a late one would read freed memory)
void FinishAll()
{
    CENSUS_SCOPE("gpu", "whole gpu waited for (FinishAll)");
    glFinish();
    sceGxmTransferFinish();
}

// whether vitaGL knows what is free in its heaps. vita3k's count of them is wrong: more than there is, or next to nothing
bool CountsMemory()
{
    static const bool counts = vglMemFree(VGL_MEM_VRAM) <= vglMemTotal(VGL_MEM_VRAM) && vglMemFree(VGL_MEM_RAM) <= vglMemTotal(VGL_MEM_RAM);
    return counts;
}
// what was given to vitaGL to free is free at once (it waits four frames). vita3k's older builds crashed on it: dev aid EDAY_COLLECT=1
extern "C" int garbage_collector(unsigned int args, void* arg);
uint32_t GCollections; // what was cut from the frame's memory before one may be gone
void Collect()
{
    static const bool forced = std::getenv("EDAY_COLLECT") != nullptr;
    GCollections++;
    if (CountsMemory() || forced)
        for (int i = 0; i < 4; i++)
            garbage_collector(0, nullptr);
}
size_t VideoFree(); // of the video and main memory vitaGL has

// the memory vitaGL can give right now, found by taking blocks: how much in all in pieces of at least piece bytes (up to most), and
// the largest one. vita3k's free counts are nonsense, and a sum says nothing of the pieces it is in
size_t Probe(size_t piece, size_t most, size_t* largest = nullptr)
{
    CENSUS_SCOPE("gpu/memory", "free memory measured by taking it (Probe)");
    std::vector<void*> taken;
    size_t all = 0, top = 0;
    for (vglMemType type : {VGL_MEM_VRAM, VGL_MEM_RAM, VGL_MEM_PHYCONT})
        for (size_t size = size_t(16) << 20; size >= piece && all < most;) {
            void* block = vglAlloc(static_cast<uint32_t>(size), type);
            if (!block) {
                size = size > piece && size / 2 < piece ? piece : size / 2;
                continue;
            }
            taken.push_back(block);
            all += size;
            top = std::max(top, size);
        }
    for (void* block : taken)
        vglFree(block);
    CENSUS_ADD("gpu/memory", "blocks taken and freed for that", taken.size());
    if (largest)
        *largest = top;
    return all;
}

DrawShares GShares;
uint32_t GStateAt = 1;
ConstantStamps GConstants[2];
uint32_t GConstantStamp;

namespace {

constexpr int ScreenWidth = 960;
constexpr int ScreenHeight = 544;

// dev aid: EDAY_TIME_LOG gives where a frame's time in here goes, in the present line's company
bool GTimeLog, GTimeParts;
// EDAY_TIME_LOG given: every draw is timed. else one in 32, counted 32 times (a look at the clock is an import, six a draw before)
bool GTimeEach;
uint32_t GDrawWeight; // what the draw now sent counts for in the log's times, 0 when it is not timed
unsigned long long GTimes[12]; // draws, of them programs, state, constants and textures, then the swap, clears and copies, visibility
#ifdef EDAY_CENSUS
// the same parts for the census. those inside a draw are timed in one draw of 32 and counted 32 times
struct CensusTimed {
    int Which;
    uint64_t Start = 0;
    explicit CensusTimed(int which) : Which(which)
    {
        static uint32_t draws;
        if (!which)
            Sampled = !(draws++ & 31);
        if (Whole(which) || Sampled)
            Start = port::census::Now();
    }
    static bool Whole(int which) { return which >= 5 && which <= 7; }
    static inline bool Sampled = false; // the draw now sent is the one in 32 that is timed
    void To(int next)
    {
        static port::census::Node nodes[12] = {
            {"gpu/draw", "draws sent (one in 32 timed)"}, {"gpu/draw", "in them: program looked up"}, {"gpu/draw", "in them: targets and state set"},
            {"gpu/draw", "in them: program made current, constants sent"}, {"gpu/draw", "in them: textures bound"}, {"gpu", "swap (vglSwapBuffers)"},
            {"gpu/copy", "clears, copies and depth draws"}, {"gpu/cpu", "visibility export ended"}, {"gpu/draw", "-"},
            {"gpu/draw", "in them: vertex form looked up"}, {"gpu/draw", "in them: vertices and indices bound"}, {"gpu/draw", "in them: glDrawElements"}};
        if (!Start || Which < 0)
            return;
        const uint64_t now = port::census::Now();
        port::census::Time(nodes[Which], (now - Start) * (Whole(Which) ? 1 : 32));
        Which = next;
        Start = now;
    }
};
#endif
uint32_t GOthers; // clears and copies so far
struct Timed {
    uint32_t Weight = 1; // (before Which, whose making sets it)
    int Which;
    unsigned long long Start;
#ifdef EDAY_CENSUS
    CensusTimed Census;
    explicit Timed(int which) : Which(Taken(which)), Start(Which >= 0 ? sceKernelGetProcessTimeWide() : 0), Census(which) {}
#else
    explicit Timed(int which) : Which(Taken(which)), Start(Which >= 0 ? sceKernelGetProcessTimeWide() : 0) {}
#endif
    int Taken(int which)
    {
        if (which == 0) {
            static uint32_t draws;
            GDrawWeight = !GTimeLog ? 0 : GTimeEach ? 1 : (draws++ & 31) ? 0 : 32;
            Weight = GDrawWeight;
            return Weight ? 0 : -1;
        }
        if (which == 6)
            GOthers++;
        return GTimeLog && (GTimeParts || (which >= 5 && which <= 7)) ? which : -1;
    }
    ~Timed() { To(-1); }
    void To(int next)
    {
#ifdef EDAY_CENSUS
        Census.To(next);
#endif
        if (Which < 0)
            return;
        const unsigned long long now = sceKernelGetProcessTimeWide();
        GTimes[Which] += (now - Start) * Weight;
        Which = next;
        Start = now;
    }
};

// one frame every thirty seconds (EDAY_GAUGE_MS) is drawn a pass at a time, each waited for, and logged: what a pass costs the cpu and the gpu (always on:
// the emulator cannot tell)
struct GaugedPass {
    uint32_t Width, Height, Format, Draws;
    bool Depth;
    uint32_t Cpu, Gpu;
    uint32_t Others; // clears and copies in it
    uint32_t Indices;
    uint32_t Skinned; // those of its indices drawn with bone weights
};
std::vector<GaugedPass> GGauged;
bool GGauging;
unsigned long long GGaugeStart;
uint32_t GGaugeDraws, GGaugeOthers;
unsigned long long GGaugeIndices, GGaugeSkinned;

#ifdef EDAY_CENSUS
// a census line whose name is made while running (a pass, a texture's size)
port::census::Node& NamedNode(const char* area, const std::string& name)
{
    static std::map<std::pair<std::string, std::string>, port::census::Node*> nodes;
    port::census::Node*& node = nodes[{area, name}];
    if (!node)
        node = new port::census::Node(strdup(area), strdup(name.c_str()));
    return *node;
}
// the pass that is drawn now: its target's size and format, with depth or without, and who asked for it
struct CensusPass {
    port::census::Node *Draws = nullptr, *Indices = nullptr, *Binds = nullptr;
};
CensusPass GNoPass;
CensusPass* GPassNow = &GNoPass;
#endif
// the vertices or indices of the draw in Prepare
uint32_t GDrawCount;
unsigned long long GIndicesDrawn; // vertices or indices of every draw so far: what the gpu's vertex stage is given
unsigned long long GSkinnedIndices; // those of draws whose vertices carry bone weights: skinned by the vertex program
// whether a layout has bone weights or bone numbers (the console's usages 1 and 2)
bool IsSkinned(const VertexLayout* layout)
{
    for (uint32_t i = 0; layout && i < layout->Count; i++)
        if (layout->Elements[i].Usage == 1 || layout->Elements[i].Usage == 2)
            return true;
    return false;
}
// whether lent memory is main memory (the level geometry's pool is video memory: 0x60000000 to 0x70000000)
bool InMain(const void* at) { return reinterpret_cast<uintptr_t>(at) >= 0x70000000u; }

// dynamic resolution: the game draws its screen at the vita's own 960x544 (RendererInit.cpp). each picture of that size is
// drawn and read only in its top left part this frame: GViewX and GViewY of it, 1 to 0.5, less when frames are over budget
// (VitaSubmit.cpp ViewScaleSize). draws into one get a smaller viewport, fetches from one are scaled into it
float GViewX = 1.f, GViewY = 1.f;
// port dev aid: EDAY_NO_VIEW draws screen sized targets whole (no view scaling)
bool NoView()
{
    static const bool off = std::getenv("EDAY_NO_VIEW") != nullptr;
    return off;
}
bool IsViewSize(uint32_t width, uint32_t height) { return !NoView() && width == 960 && height == 544; }
int32_t ViewPixels(int32_t value, float scale) { return int32_t(std::lround(float(value) * scale)); }

struct HostTexture {
    TextureDesc Desc;
    bool View = false; // a screen sized picture (dynamic resolution, above)
    bool InPlace = false; // its gxm texture reads the game's memory where it lies (ReadInPlace), not vitaGL's copy
    // the part its picture was last drawn at (GViewX and GViewY then): reads take this part, not this frame's
    float DrawnX = 1.f, DrawnY = 1.f;
    bool Screen = false; // shown on the screen, or resolved to what is: drawn whole (MakeScreen)
    uint32_t GameW = 0, GameH = 0; // the game's size (a screen sized target's stored size is the same)
    GLuint Id = 0;
    GLenum Target = GL_TEXTURE_2D;
    bool Compressed = false;
    bool Filled = false;  // has storage
    uint32_t Levels = 0;  // levels uploaded
    bool Stacked = false; // a volume's whole picture is coming up
    uint32_t StackDown = 1, StackDeep = 1; // a slice's rows and the slices in it
    GLint WrapS = -1, WrapT = -1, Mag = -1, Min = -1;
    size_t Bytes = 0; // of gpu memory
    // a depth target: its surface, and the colour target of passes that have none
    SceGxmDepthStencilSurface Surface;
    void* DepthData = nullptr;
    void* DepthBlocks[2] = {}; // its depth and stencil as they were taken (one block when Lent)
    bool Unkept = false; // a depth target with no memory: the gpu has its own for as long as a pass lasts
    HostTexture* Colour = nullptr;
    // a texture depth was resolved into reads the depth target itself
    HostTexture* Alias = nullptr;
    // a copy that swapped storage (SwapCopy): this target's picture lives in Owes's storage until either is written;
    // Owed lists the targets whose pictures this one holds
    HostTexture* Owes = nullptr;
    float OwesScale = 1.f; // what the picture there has to be multiplied by to be this target's again (ScaleInPlace)
    std::vector<HostTexture*> Owed;
    uint32_t Held = 0; // what of it a whole clear covered that no scene has done yet (gl's clear bits), and with what
    float HeldColour[4] = {}, HeldDepth = 1.f;
    GLint HeldStencil = 0;
    bool Sampled = false; // read by a draw (never swapped away)
    uint32_t RenewedAt = 0; // the frame its written memory was last changed for new (RenewStorage)
    // what a direct draw gave for it last: good while GTexturesAt is QuickAt and the draw's sampler is the same
    uint32_t QuickAt = 0, QuickSampler = 0;
    SceGxmTexture* QuickTexture = nullptr;
    bool NoColour = false;   // stands for the colour of passes that have none: no memory, its surface is off
    bool TargetMade = false; // its storage was made by MakeTargetStorage (only such storage is swapped)
    uint32_t GivenBack = 0;  // the frame its memory was given back as idle, 0 once it is drawn into again
    void* Lent = nullptr;    // its levels are in the level geometry's memory or the game heap's (LendTexture)
    uint32_t TopWidth = 0, TopHeight = 0; // the largest level it has
    uint32_t UploadFrame = 0;
    uint32_t Uploads = 0;
    uint32_t NoRoom = 0; // the frame its storage last found no memory: tried again some frames later, not at every draw
    struct RimCopy* Rim = nullptr; // its stand-in with a black rim (RimId)
    bool Restless = false; // written again after it was lent: stays in vitaGL's memory
    size_t LentBytes = 0;  // what it counts for in GLentBytes
    bool LentTarget = false; // what is lent is a target's storage
    uint32_t TargetUsed = 0; // the frame a target was last drawn to or read in
    uint32_t DrawnWindow = 0; // the log window (GDrawnWindow) a draw last read it in, 0 for never
};
// the game's size of a texture (level and face views have only Desc)
uint32_t GameWidth(const HostTexture* texture) { return texture->GameW ? texture->GameW : texture->Desc.Width; }
uint32_t GameHeight(const HostTexture* texture) { return texture->GameH ? texture->GameH : texture->Desc.Height; }

// the part of a screen sized texture drawn this frame, in the storage it is read from (its own, or its alias's)
float ViewU(const HostTexture* texture)
{
    const HostTexture* stored = texture->Alias ? texture->Alias : texture;
    return stored->DrawnX * float(GameWidth(texture)) / float(stored->Desc.Width);
}
float ViewV(const HostTexture* texture)
{
    const HostTexture* stored = texture->Alias ? texture->Alias : texture;
    return stored->DrawnY * float(GameHeight(texture)) / float(stored->Desc.Height);
}
// the picture that is shown and the one resolved to it are drawn whole at any view scale: the scene comes into them scaled up, and
// the interface drawn over it keeps the screen's own pixels. EDAY_SCREEN_SCALED: they are scaled as every screen sized picture
void MakeScreen(HostTexture* texture)
{
    static const bool scaled = std::getenv("EDAY_SCREEN_SCALED") != nullptr;
    if (scaled || !texture || texture->Screen || texture->DepthData || texture->Desc.DepthStencil)
        return;
    // (a scene open on it was begun for a part)
    if (texture->View && in_use_framebuffer == active_write_fb)
        dirty_framebuffer = GL_TRUE;
    texture->Screen = true;
    texture->View = false;
    texture->DrawnX = texture->DrawnY = 1.f;
}
// a screen sized picture drawn to now holds this frame's part
void StampView(HostTexture* texture)
{
    if (texture && texture->View) {
        texture->DrawnX = GViewX;
        texture->DrawnY = GViewY;
    }
}
// reads of a picture drawn at another part than this frame's, logged each 120 frames
uint32_t GStaleViewReads;


// counted up by Prepare when anything but a draw may have touched textures since the last one (GSet says so), and by those that
// change one without telling GSet
uint32_t GTexturesAt = 1;

// texture memory that draws read: in the current log window, and since each texture was made
uint32_t GDrawnWindow = 1;
size_t GDrawnBytes, GEverDrawnBytes;
void NoteTextureDrawn(HostTexture* texture)
{
    if (texture->DrawnWindow == GDrawnWindow || texture->Desc.RenderTarget || !texture->Levels)
        return;
    if (!texture->DrawnWindow)
        GEverDrawnBytes += texture->Bytes;
    texture->DrawnWindow = GDrawnWindow;
    GDrawnBytes += texture->Bytes;
}

// vitaGL's own record of a framebuffer, which is what a framebuffer's name points to. its depth surface can only be
// shared between framebuffers from here.
struct VglFramebuffer {
    GLboolean Active;
    GLboolean IsFloat;
    uint8_t DepthState;
    SceGxmRenderTarget* Target;
    SceGxmColorSurface ColourSurface;
    SceGxmDepthStencilSurface DepthSurface;
    SceGxmDepthStencilSurface* Depth;
    SceGxmTextureFormat Format;
    int Width, Height, Stride;
    void* Data;
    void* Texture;
};
constexpr uint8_t VglDepthReady = 2;

struct HostShader {
    bool Pixel = false;
    bool Hlsl = false;
    bool Valid = false;
    uint32_t Id = 0;
    std::string Text;      // hlsl as cg
    xenos::ParsedShader Parsed;
    uint32_t Textures = 0; // a bit for each sampler it reads
    uint64_t Content = 0; // a hash of it, the same in every run (ProgramIndex)
    std::unique_ptr<shaderjoin::Names> Names; // what its registers and samplers stand for, null for hlsl
    xenos::CgResult Facts; // a pixel shader's, for any variant
    // two pairs joined (MergeShaders): Text is the whole cg, and these are what a program needs to know of it
    bool Merged = false;
    std::atomic<bool> Broken{false}; // it did not compile: the pairs are drawn apart again
    // one of the port's own texts (OwnPixelShader, BentPixelShader). Waits: its compile was refused for memory, it is handed
    // out again when there is room. LeftOut: draws left out for want of its program
    bool Own = false;
    std::atomic<bool> Waits{false};
    mutable std::atomic<uint32_t> LeftOut{0};
    uint32_t MergedConstants = 0, MergedAttributes = 0, MergedSizes = 0;
    uint64_t TextName = 0; // joined by a record (joinrecords): there is no Text, this is its compiled shader's name
    uint32_t MergedInterpolators = 0; // a pixel shader's: the slots its vertex shader must fill (0: as ProgramForFull finds)
    std::vector<uint16_t> MergedMap;
    // a skinned vertex shader's other form, for vertices the cpu has skinned (PreSkinnedForm): the same microcode translated with
    // the bones taken as done. Original is the shader it was made of, Twin the form made of this one (null with TwinTried: none)
    bool PreSkinned = false, TwinTried = false;
    const HostShader* Original = nullptr;
    HostShader* Twin = nullptr;
    // the bool constants it reads (known once it was drawn with)
    bool BoolsKnown = false;
    uint32_t BoolsRead[8] = {};
};

// the unit a sampler takes. the vertex shaders' (16 on) go down from the last one, which no pixel shader next to them uses.
uint32_t UnitOf(uint32_t sampler)
{
    return sampler < 16 ? sampler : 31 - sampler;
}

struct GxmProgram;
struct Program {
    GLuint Id = 0;
    GxmProgram* Gxm = nullptr; // what direct draws need of it (GxmOf), null until vitaGL drew with it once
    bool GxmTried = false;     // looked at: null stays null
    GLuint VertexObject = 0, PixelObject = 0; // its two shader objects
    uint32_t Used = 0;                        // the frame a draw last took it (TrimPrograms)
    GLint VertexConstants = -1, PixelConstants = -1, Place = -1, Alpha = -1, Scale = -1, Clip = -1;
    GLint Bias = -1, BlendScale = -1, BlendAdd = -1; // a constant blend factor done in the shader
    uint32_t VertexCount = 0, PixelCount = 0;
    uint32_t Sent[3] = {}; // GConstantStamp when it was last given the draws' vertex and pixel constants (and the lent ones); 0 for others' or none
    // packed constants (XenosCg ConstantMap): the console register each slot takes; empty for c[0] on
    std::vector<uint16_t> VertexMap, PixelMap;
    // pixel constants the vertex shader reads (CgResult::Borrowed) and where they go
    std::vector<uint16_t> LentMap;
    GLint LentConstants = -1;
    std::vector<uint32_t> Attributes; // the slot at each location
    uint32_t Textures = 0;
    std::vector<std::pair<uint32_t, GLint>> Bools, Sizes;
    std::vector<std::pair<uint32_t, GLint>> ViewSizes; // tv<sampler> (dynamic resolution)
    GLint ViewInv = -1;
    // whether Prepare writes its uniforms into vitaGL's memory itself (all 32 bit floats); -1 not checked yet
    int8_t Direct = -1;
    // the vertex form it was last drawn with (FormFor)
    mutable const struct VertexForm* Form = nullptr;
    mutable const void* FormLayout = nullptr;
    mutable uint32_t FormGiven = 0;
};

struct ProgramKey {
    const HostShader* Vertex;
    const HostShader* Pixel;
    uint32_t Flags;
    uint64_t Components;
    uint32_t Reversed, Swapped;
    uint64_t Bools; // a hash of those it reads
    uint32_t Views; // dynamic resolution: the samplers reading screen sized pictures, bit 31 drawing into one
    bool operator==(const ProgramKey& o) const
    {
        return std::tie(Vertex, Pixel, Flags, Components, Reversed, Swapped, Bools, Views) == std::tie(o.Vertex, o.Pixel, o.Flags, o.Components, o.Reversed, o.Swapped, o.Bools, o.Views);
    }
};
struct ProgramHash {
    size_t operator()(const ProgramKey& key) const
    {
        // (shaders come from the heap, so the lowest bits of their addresses say nothing)
        uint32_t hash = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(key.Vertex) >> 3) * 0x9e3779b1u;
        const uint32_t parts[] = {static_cast<uint32_t>(reinterpret_cast<uintptr_t>(key.Pixel) >> 3), key.Flags, static_cast<uint32_t>(key.Components),
                                  static_cast<uint32_t>(key.Components >> 32), key.Reversed, key.Swapped, static_cast<uint32_t>(key.Bools), static_cast<uint32_t>(key.Bools >> 32), key.Views};
        for (const uint32_t part : parts)
            hash = ((hash << 5 | hash >> 27) ^ part) * 0x9e3779b1u;
        return hash ^ hash >> 15;
    }
};

// (asked for at each change of shaders while drawing; a program's address stays the same while others come and go)
std::unordered_map<ProgramKey, Program, ProgramHash> GPrograms;
// counted up when programs are let go of: whoever remembers one looks it up again
uint32_t GProgramEpoch = 1;
// the program Prepare last made current, while nothing else drew or changed targets since (0 when unknown). vitaGL's
// default uniform buffers are then still that program's, so glUseProgram (which makes vitaGL copy them all again) is skipped.
GLuint GUsedProgram;
std::vector<HostShader*> GShaders;
std::mutex GShadersLock; // made on the game's threads
GLuint GBlitProgram;
GLint GBlitRect, GBlitScale;
// the same shaders once more for ScaleInPlace: its blending would have the other program's shader patched anew twice a frame
GLuint GScaleProgram;
GLint GScaleRect, GScaleScale;
// the blit that maps channels: a copy into another format, read back through that format's swizzle
GLuint GMapProgram;
GLint GMapRect, GMapRows[4], GMapAdd;
uint32_t GDraws, GSkipped;
// gpu memory by what it is for: textures, targets, vertices and indices
size_t GLentBytes; // of the textures, in the level geometry's memory
size_t GTextureBytes, GTargetBytes, GBufferBytes;
// texture memory by the console's format, and whether a block format went up decoded to 8_8_8_8 (the log's breakdown)
size_t GFormatBytes[64][2];

const char* const BlitVertex = R"(uniform float4 u_rect;
void main(float2 a_at, float2 out v_at : TEXCOORD0, float4 out position : POSITION)
{
    v_at = u_rect.xy + a_at * u_rect.zw;
    position = float4(a_at.x * 2.0 - 1.0, a_at.y * 2.0 - 1.0, 0.0, 1.0);
}
)";
const char* const BlitPixel = R"(uniform sampler2D t0 : TEXUNIT0;
uniform float4 u_scale;
float4 main(float2 v_at : TEXCOORD0) : COLOR { return tex2D(t0, v_at) * u_scale; }
)";
const char* const MapPixel = R"(uniform sampler2D t0 : TEXUNIT0;
uniform float4 u_r, u_g, u_b, u_a, u_add;
float4 main(float2 v_at : TEXCOORD0) : COLOR
{
    float4 c = tex2D(t0, v_at);
    return float4(dot(c, u_r), dot(c, u_g), dot(c, u_b), dot(c, u_a)) + u_add;
}
)";

// null for none
// scissors the gpu's region clip widens on the console (it clips whole 32 pixel tiles; vita3k clips to the pixel), counted
// for the present's log line, with the last one (class 52: a gpu feature vita3k does not emulate as the console does)
uint32_t GScissorsOffTiles;
int GScissorOffTile[4];
void SetScissor(const int32_t* rect)
{
    int clip[4] = {0, 0, 0, 0};
    if (rect)
        std::copy(rect, rect + 4, clip);
    if (std::memcmp(clip, GClip, sizeof(clip)) == 0)
        return;
    if (rect && ((clip[0] | clip[1]) & 31 || (clip[2] & 31 && clip[2] != 960 && clip[2] != 480) || (clip[3] & 31 && clip[3] != 544 && clip[3] != 272))) {
        GScissorsOffTiles++;
        std::memcpy(GScissorOffTile, clip, sizeof(clip));
    }
    std::memcpy(GClip, clip, sizeof(clip));
    dirty_scissor_state = GL_TRUE;
}

// dev aid: EDAY_SHADER_LIST fills the shader cache without the game in memory. a shader met while the game runs
// is written to ux0:data/emergenceday/shaders (and not drawn with); the next boot compiles them all at its first frame.
const char* const ShaderList = "ux0:data/emergenceday/shaders2";
bool GCompileNow;

bool ListShader(GLenum kind, const std::string& text, bool& isCompiled)
{
    static int listingState = -1;
    if (__builtin_expect(listingState < 0, 0))
        listingState = (std::getenv("EDAY_SHADER_LIST") != nullptr) ? 1 : 0;
    const bool listing = listingState != 0;
    if (!listing || GCompileNow)
        return false;
    uint64_t hash = 0xcbf29ce484222325ull;
    for (char c : text)
        hash = (hash ^ static_cast<uint8_t>(c)) * 0x100000001b3ull;
    char path[96];
    std::snprintf(path, sizeof(path), "%s/%c%08x%08x.cg", ShaderList, kind == GL_CG_VERTEX_SHADER_EXT ? 'v' : 'f',
                  static_cast<unsigned>(hash >> 32), static_cast<unsigned>(hash));
    SceIoStat stat;
    const std::string done = std::string(path) + ".done";
    if (sceIoGetstat(done.c_str(), &stat) >= 0) {
        isCompiled = true;
        return false;
    }
    // one that took the compiler down
    const std::string tried = std::string(path) + ".try";
    if (sceIoGetstat(tried.c_str(), &stat) >= 0)
        return true;
    sceIoMkdir(ShaderList, 0777);
    if (FILE* file = std::fopen(path, "wb")) {
        std::fwrite(text.data(), 1, text.size(), file);
        std::fclose(file);
    }
    return true;
}

// dev aid: EDAY_STEPS=n goes through these from frame n on, 8 seconds each: 0 as it is, 1 no depth test, 2 no tests
// or blending, 3 magenta, 4 magenta without tests, 5 the first interpolator, 6 the first texture's middle, 7 the first
// texture at the first interpolator (5 to 7 without tests), 8 green clears and no draws
uint32_t GFrame;
// the patcher's areas for the gpu's copies of the vertex and fragment programs
constexpr uint32_t PatcherVertexBytes = 3072 * 1024, PatcherFragmentBytes = 3584 * 1024;
std::vector<HostTexture*> GDepths;
HostTexture* GShown;
int Step()
{
    static int fromValue;
    static bool fromRead;
    if (__builtin_expect(!fromRead, 0)) {
        fromValue = std::getenv("EDAY_STEPS") ? std::atoi(std::getenv("EDAY_STEPS")) : -1;
        fromRead = true;
    }
    // EDAY_STEPS_AT=s: from the first frame at s seconds
    static const int seconds = std::getenv("EDAY_STEPS_AT") ? std::atoi(std::getenv("EDAY_STEPS_AT")) : -1;
    if (seconds >= 0 && fromValue < 0 && sceKernelGetProcessTimeWide() >= uint64_t(seconds) * 1000000)
        fromValue = int(GFrame);
    const int from = fromValue;
    static unsigned long long start;
    static int frameStep;
    static uint32_t frame = ~0u;
    if (from < 0 || GFrame < uint32_t(from))
        return 0;
    if (frame != GFrame) {
        frame = GFrame;
        const unsigned long long now = sceKernelGetProcessTimeWide();
        if (!start)
            start = now;
        int step = int(std::min<unsigned long long>((now - start) / 8000000, 8));
        // EDAY_STEP_INPUTS: instead, with the game's own state, 9 as it is, then scene pixels showing 10 v6, 11 the first
        // texture, 12 v0, 13 v4, 14 the first texture's alpha
        static int inputsState = -1;
        if (__builtin_expect(inputsState < 0, 0))
            inputsState = (std::getenv("EDAY_STEP_INPUTS") != nullptr) ? 1 : 0;
        const bool inputs = inputsState != 0;
        if (inputs)
            step = 9 + int(std::min<unsigned long long>((now - start) / 14000000, 5));
        if (step != frameStep)
            vita::Log("step %d", step);
        frameStep = step;
    }
    return frameStep;
}

// dev aid: EDAY_BOOLS_OFF=n, from frame n on, turns shader bools off, four seconds each: none, the lights (128 to 135)
// together, then one by one, 140, 141, 142, the vertex shaders' 0 and 1
uint32_t BoolsOff(uint32_t word)
{
    static int fromValue;
    static bool fromRead;
    if (__builtin_expect(!fromRead, 0)) {
        fromValue = std::getenv("EDAY_BOOLS_OFF") ? std::atoi(std::getenv("EDAY_BOOLS_OFF")) : -1;
        fromRead = true;
    }
    const int from = fromValue;
    if (from < 0 || GFrame < uint32_t(from))
        return 0;
    static unsigned long long begin;
    if (!begin)
        begin = sceKernelGetProcessTimeWide();
    const uint32_t what = uint32_t((sceKernelGetProcessTimeWide() - begin) / 4000000) % 15;
    static uint32_t told = ~0u;
    if (what != told)
        vita::Log("bools off %u", unsigned(told = what));
    static const uint32_t pixel[13] = {0, 0xff, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 1u << 12, 1u << 13, 1u << 14};
    if (word == 4)
        return what < 13 ? pixel[what] : 0;
    return word == 0 && what >= 13 ? 1u << (what - 13) : 0;
}

// dev aid: EDAY_TRACE=n logs what frame n does
bool Tracing()
{
    static int atValue;
    static bool atRead;
    if (__builtin_expect(!atRead, 0)) {
        atValue = std::getenv("EDAY_TRACE") ? std::atoi(std::getenv("EDAY_TRACE")) : -1;
        atRead = true;
    }
    // EDAY_TRACE_AT=s: the first frame from s seconds on
    static const int seconds = std::getenv("EDAY_TRACE_AT") ? std::atoi(std::getenv("EDAY_TRACE_AT")) : -1;
    if (seconds >= 0 && atValue < 0 && sceKernelGetProcessTimeWide() >= uint64_t(seconds) * 1000000)
        atValue = int(GFrame) + 1;
    const int at = atValue;
    return at >= 0 && GFrame == uint32_t(at);
}

constexpr char ShaderCache[] = "ux0:data/shader_cache/EDAY00001s";
constexpr char CompilingMark[] = "ux0:data/emergenceday/compiling";
bool GCompileRefused; // the last shader waits for the memory the compiler takes
uint32_t GCompileAgainAt; // the frame from which it is asked for again
bool GCompileMarked;

std::map<GLuint, uint64_t> GCacheNames; // of the shaders compiled in this run (ProgramRecord::Texts)

GLuint LoadCompiled(GLenum kind, uint64_t name);

GLuint Compile(GLenum kind, const std::string& textIn, const char* name)
{
    CENSUS_SCOPE("gpu/program", "shaders compiled from cg (on the gpu thread)");
    // port dev aid: EDAY_CG_SUB="name|old|new##old|new" replaces text in that shader's cg before it is compiled
    std::string text = textIn;
    if (const char* sub = std::getenv("EDAY_CG_SUB")) {
        // "@file": the text of ux0:data/emergenceday/<file> (commas and semicolons do not go through dev.txt)
        static const std::string all = [sub] {
            if (sub[0] != '@')
                return std::string(sub);
            std::string read;
            if (FILE* f = std::fopen((std::string("ux0:data/emergenceday/") + (sub + 1)).c_str(), "rb")) {
                char buffer[4096];
                read.assign(buffer, std::fread(buffer, 1, sizeof(buffer), f));
                std::fclose(f);
            }
            while (!read.empty() && (read.back() == '\n' || read.back() == '\r'))
                read.pop_back();
            return read;
        }();
        const size_t bar = all.find('|');
        if (bar != std::string::npos && all.compare(0, bar, name) == 0) {
            std::string rest = all.substr(bar + 1);
            while (!rest.empty()) {
                const size_t end = rest.find("##");
                const std::string one = rest.substr(0, end);
                rest = end == std::string::npos ? std::string() : rest.substr(end + 2);
                const size_t mid = one.find('|');
                if (mid == std::string::npos)
                    continue;
                const size_t at = text.find(one.substr(0, mid));
                if (at != std::string::npos) {
                    text.replace(at, mid, one.substr(mid + 1));
                    vita::Log("shader %s text replaced", name);
                }
            }
        }
    }
    // dev aid: EDAY_DUMP_CG writes every program's text to data/emergenceday/cg (with programs.idx away, or the known ones have none)
    static const bool dump = std::getenv("EDAY_DUMP_CG") != nullptr;
    if (dump) {
        sceIoMkdir("ux0:data/emergenceday/cg", 0777);
        char path[96];
        // by the shader's name, once each (a run calls this for every program it makes)
        std::snprintf(path, sizeof(path), "ux0:data/emergenceday/cg/%s_%08x.cg", name, unsigned(std::hash<std::string>()(text)));
        SceIoStat seen;
        if (sceIoGetstat(path, &seen) < 0)
        if (FILE* file = std::fopen(path, "wb")) {
            std::fwrite(text.data(), 1, text.size(), file);
            std::fclose(file);
        }
    }
    bool isCompiled = false;
    if (!Step() && ListShader(kind, text, isCompiled))
        return 0;
    // programs that differ in their other shader share this one
    static std::map<std::pair<GLenum, uint64_t>, GLuint> made;
    GLuint& kept = made[{kind, VITAGL_XXH3_64bits(text.data(), text.size())}];
    if (kept && !GCompileNow)
        return kept;
    // with the compiler shut the text only names its compiled shader. vitaGL is not asked: it would load the compiler's module first,
    // which a console need not have, and the shader wants none of the compiler's memory
    if (!vita::IsCompilerOpen()) {
        const uint64_t cacheName = VITAGL_XXH3_64bits(text.data(), text.size());
        const GLuint shader = LoadCompiled(kind, cacheName);
        if (shader)
            GCacheNames[shader] = cacheName;
        else
            vita::KeepMissingShader(text.data(), text.size(), kind == GL_CG_VERTEX_SHADER_EXT);
        return shader;
    }
    // (after an internal error it refuses every shader until the next start)
    if (vita::GCompilerBroken)
        return 0;
    // (the compiler takes it from newlib's heap, and crashes without. what the list has compiled is only read)
    if (!isCompiled && host::NewlibWanted(14 * 1024 * 1024)) {
        GCompileRefused = true;
        static unsigned waits;
        if (waits++ % 600 == 0)
            vita::Log("shader %s waits for the compiler's memory (time %u)", name, waits);
        return 0;
    }
    const GLuint shader = glCreateShader(kind);
    if (!shader)
        return 0;
    if (std::getenv("EDAY_SHADER_TEXT")) { // dev aid: the text about to be compiled, so that one the compiler dies on is kept
        vita::Log("compiling %s, %u bytes", name, unsigned(text.size()));
        if (FILE* f = std::fopen("ux0:data/emergenceday/compiling.cg", "wb")) {
            std::fwrite(text.data(), 1, text.size(), f);
            std::fclose(f);
        }
    }
    const char* source = text.c_str();
    const GLint length = static_cast<GLint>(text.size());
    glShaderSource(shader, 1, &source, &length);
    // a crash while vitaGL writes the compiled program into its cache leaves an empty file that breaks every later boot. the mark
    // says a compile was under way (DropEmptyShaders): set at a frame's first compile, gone at its present
    if (!GCompileMarked) {
        const SceUID mark = sceIoOpen(CompilingMark, SCE_O_WRONLY | SCE_O_CREAT, 0777);
        if (mark >= 0)
            sceIoClose(mark);
        GCompileMarked = true;
    }
    glCompileShader(shader);
    GCacheNames[shader] = vgl_last_shader_hash;
    GLint good = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &good);
    if (!good) {
        // (the compiler's own lines come through vgl_port_log)
        vita::Log("shader %s does not compile", name);
        // the text, for a look at it
        static int written;
        if (written++ < 12) {
            char path[96];
            std::snprintf(path, sizeof(path), "ux0:data/emergenceday/bad_%s.cg", name);
            if (FILE* file = std::fopen(path, "wb")) {
                std::fwrite(text.data(), 1, text.size(), file);
                std::fclose(file);
            }
        }
        glDeleteShader(shader);
        return 0;
    }
    if (!GCompileNow)
        kept = shader;
    return shader;
}

// --- what programs were made of, kept from run to run ---
// a program's cg text is only needed to find its compiled shaders in vitaGL's cache, and making it takes tens of milliseconds, in
// play whenever something new comes into view. the index says for a program's inputs which cache files it has and how it is
// fed. it lies with the cache and goes into the shipped pack.

uint64_t Mix(uint64_t hash, const void* data, size_t bytes)
{
    const uint8_t* at = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < bytes; i++)
        hash = (hash ^ at[i]) * 0x100000001b3ull;
    return hash;
}

// the same a word at a time, for keys that live in memory only. bytes: a multiple of four
uint64_t MixWords(uint64_t hash, const void* data, size_t bytes)
{
    const uint8_t* const at = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < bytes; i += 4) {
        uint32_t word;
        std::memcpy(&word, at + i, 4);
        hash = (hash ^ word) * 0x100000001b3ull;
        hash ^= hash >> 32;
    }
    return hash;
}

uint64_t ContentOf(const HostShader& shader)
{
    uint64_t hash = Mix(0xcbf29ce484222325ull, shader.Text.data(), shader.Text.size());
    const xenos::ParsedShader& p = shader.Parsed;
    const uint8_t flags[4] = {shader.Pixel, shader.Hlsl, p.ParamGen, p.MemExport};
    hash = Mix(hash, flags, sizeof(flags));
    hash = Mix(hash, p.Code.data(), p.Code.size() * 4);
    hash = Mix(hash, p.IntLiterals.data(), p.IntLiterals.size() * 4);
    for (const auto& l : p.Literals) {
        hash = Mix(hash, &l.Start, sizeof(l.Start));
        hash = Mix(hash, l.Values.data(), l.Values.size() * sizeof(l.Values[0]));
    }
    for (const auto& f : p.Fetches)
        hash = Mix(hash, &f, sizeof(f));
    for (const auto& m : p.Semantics)
        hash = Mix(hash, &m, sizeof(m));
    return hash;
}

struct ProgramRecord {
    uint64_t Texts[2] = {}; // the cache names of its vertex and pixel shader
    uint32_t VertexCount = 0, PixelCount = 0, Textures = 0, Attributes = 0, Sizes = 0, Interpolators = 0;
    std::vector<uint16_t> VertexMap, PixelMap;
};

// the index of the chapters shipped holds tens of thousands of programs, of which a level draws some hundreds: main memory has the keys
// and where each record is in the file, a record is read when its program is first drawn
struct ProgramIndex {
    struct Place {
        uint32_t Low, High, At; // the key and the record's first word in the file
        uint64_t Key() const { return Low | uint64_t(High) << 32; }
    };
    std::vector<Place> Places;                                   // by key
    std::unordered_map<uint64_t, ProgramRecord> Programs;        // those made since the start
    std::vector<uint64_t> NoBools;                               // the shaders that read no bool constant, by content, in order
    std::unordered_map<uint64_t, std::array<uint32_t, 8>> Bools; // the bool constants the others read, and all shaders first drawn in this run
    std::string Path;
    SceUID File = -1, Reader = -1;
} GIndex;

constexpr uint32_t IndexProgram = 0x47505250, IndexBools = 0x4c4f4f42;

// a program's record out of its words in the file
bool ReadRecord(const uint32_t* words, uint32_t count, ProgramRecord& r)
{
    if (count < 15)
        return false;
    const uint32_t* from = words + 4;
    const uint32_t maps = from[10], vertex = maps & 0xffff, pixel = maps >> 16;
    if (count != 15 + (vertex + pixel + 1) / 2)
        return false;
    std::memcpy(r.Texts, from, 16);
    r.VertexCount = from[4], r.PixelCount = from[5], r.Textures = from[6], r.Attributes = from[7], r.Sizes = from[8], r.Interpolators = from[9];
    const uint16_t* registers = reinterpret_cast<const uint16_t*>(from + 11);
    r.VertexMap.assign(registers, registers + vertex);
    r.PixelMap.assign(registers + vertex, registers + vertex + pixel);
    return true;
}

bool FindProgram(uint64_t key, ProgramRecord& r)
{
    if (const auto made = GIndex.Programs.find(key); made != GIndex.Programs.end()) {
        r = made->second;
        return true;
    }
    const auto at = std::lower_bound(GIndex.Places.begin(), GIndex.Places.end(), key, [](const ProgramIndex::Place& place, uint64_t k) { return place.Key() < k; });
    if (at == GIndex.Places.end() || at->Key() != key)
        return false;
    // (two shaders of 256 registers each at the most)
    uint32_t words[15 + 256];
    int got = GIndex.Reader < 0 ? -1 : sceIoPread(GIndex.Reader, words, sizeof(words), SceOff(at->At) * 4);
    if (got < 0) {
        // a suspend takes the handle
        if (GIndex.Reader >= 0)
            sceIoClose(GIndex.Reader);
        GIndex.Reader = sceIoOpen(GIndex.Path.c_str(), SCE_O_RDONLY, 0);
        got = GIndex.Reader < 0 ? -1 : sceIoPread(GIndex.Reader, words, sizeof(words), SceOff(at->At) * 4);
    }
    return got >= 60 && words[0] == IndexProgram && std::memcmp(&words[2], &key, 8) == 0 && words[1] * 4 <= uint32_t(got) && ReadRecord(words, words[1], r);
}

// what a walk through the pack's index finds, made with the pack: the walk itself is some seconds of the start. returns how many
// words of the index it stands for, 0 when it is of another one. EDAY_WALK_INDEX=1: the walk
struct IndexSummary {
    uint64_t Stamp;
    uint32_t Words, Places, NoBools, Bools;
};
size_t ReadIndexSummary(const std::string& path, uint64_t stamp, size_t words)
{
    static const bool off = std::getenv("EDAY_WALK_INDEX") != nullptr;
    const SceUID file = off ? -1 : sceIoOpen(path.c_str(), SCE_O_RDONLY, 0);
    if (file < 0)
        return 0;
    IndexSummary head;
    const auto read = [file](void* to, size_t bytes) { return sceIoRead(file, to, SceSize(bytes)) == int(bytes); };
    std::vector<std::pair<uint64_t, std::array<uint32_t, 8>>> bools;
    bool good = read(&head, sizeof(head)) && head.Stamp == stamp && head.Words >= 2 && head.Words <= words && head.Places < 1000000 && head.NoBools < 1000000 && head.Bools < 1000000;
    if (good) {
        GIndex.Places.reserve(head.Places + 1024);
        GIndex.Places.resize(head.Places);
        GIndex.NoBools.resize(head.NoBools);
        bools.resize(head.Bools);
        static_assert(sizeof(bools[0]) == 40);
        good = read(GIndex.Places.data(), head.Places * sizeof(ProgramIndex::Place)) && read(GIndex.NoBools.data(), head.NoBools * 8) &&
               read(static_cast<void*>(bools.data()), head.Bools * sizeof(bools[0]));
    }
    sceIoClose(file);
    if (!good) {
        GIndex.Places.clear();
        GIndex.NoBools.clear();
        return 0;
    }
    GIndex.Bools.insert(bools.begin(), bools.end());
    return head.Words;
}

void OpenIndex(const std::string& folder, bool isFromPack)
{
    const std::string& path = GIndex.Path = folder + "/programs.idx";
    const uint64_t stamp = xenos::TranslatorStamp();
    // a record: its kind, its words, what it is for, and the rest. one cut off at the end is left out, and the file goes on from there
    size_t at = 2;
    bool good = false;
    if (FILE* file = std::fopen(path.c_str(), "rb")) {
        std::setvbuf(file, nullptr, _IONBF, 0);
        uint64_t written = 0;
        good = std::fread(&written, 1, 8, file) == 8 && written == stamp;
        if (good) {
            std::fseek(file, 0, SEEK_END);
            if (const size_t known = ReadIndexSummary(folder + "/programs.sum", stamp, size_t(std::ftell(file)) / 4))
                at = known;
            std::fseek(file, long(at * 4), SEEK_SET);
        }
        std::vector<uint32_t> words(good ? 16 * 1024 : 0);
        size_t held = 0;
        for (bool more = good; more;) {
            const size_t got = std::fread(words.data() + held, 4, words.size() - held, file);
            held += got;
            size_t used = 0;
            while (used + 4 <= held) {
                const uint32_t kind = words[used], count = words[used + 1];
                if ((kind != IndexProgram && kind != IndexBools) || count < 4 || count > words.size()) {
                    more = false;
                    break;
                }
                if (used + count > held)
                    break;
                uint64_t key;
                std::memcpy(&key, &words[used + 2], 8);
                if (kind == IndexBools && count == 12) {
                    std::array<uint32_t, 8> bools;
                    std::copy_n(&words[used + 4], 8, bools.begin());
                    if (std::all_of(bools.begin(), bools.end(), [](uint32_t word) { return word == 0; }))
                        GIndex.NoBools.push_back(key);
                    else
                        GIndex.Bools[key] = bools;
                } else if (kind == IndexProgram) {
                    GIndex.Places.push_back({uint32_t(key), uint32_t(key >> 32), uint32_t(at)});
                }
                used += count;
                at += count;
            }
            std::copy(words.begin() + used, words.begin() + held, words.begin());
            held -= used;
            more = more && got != 0;
        }
        std::fclose(file);
    }
    // of two records of one program the later one holds, as the file is written to at its end
    std::stable_sort(GIndex.Places.begin(), GIndex.Places.end(), [](const ProgramIndex::Place& a, const ProgramIndex::Place& b) { return a.Key() < b.Key(); });
    size_t kept = 0;
    for (size_t i = 0; i < GIndex.Places.size(); i++)
        if (i + 1 == GIndex.Places.size() || GIndex.Places[i + 1].Key() != GIndex.Places[i].Key())
            GIndex.Places[kept++] = GIndex.Places[i];
    GIndex.Places.resize(kept);
    GIndex.Places.shrink_to_fit();
    std::sort(GIndex.NoBools.begin(), GIndex.NoBools.end());
    GIndex.NoBools.erase(std::unique(GIndex.NoBools.begin(), GIndex.NoBools.end()), GIndex.NoBools.end());
    GIndex.NoBools.shrink_to_fit();
    sceIoMkdir("ux0:data/shader_cache", 0777);
    sceIoMkdir(folder.c_str(), 0777);
    GIndex.File = sceIoOpen(path.c_str(), SCE_O_WRONLY | SCE_O_CREAT | (good ? 0 : SCE_O_TRUNC), 0777);
    if (GIndex.File >= 0) {
        if (good)
            sceIoLseek(GIndex.File, SceOff(at) * 4, SCE_SEEK_SET);
        else
            sceIoWrite(GIndex.File, &stamp, 8);
    }
    vita::Log("program index: %u programs, %u shaders%s", unsigned(GIndex.Places.size()), unsigned(GIndex.Bools.size() + GIndex.NoBools.size()),
              good                ? ""
              : isFromPack        ? " (THE PACK'S INDEX IS OF ANOTHER TRANSLATOR: every program is made from its text)"
                                   : " (new)");
}

// what play learns of programs is written while a loading movie runs: the smallest write holds the card, and the thread that makes it,
// for a tenth of a second and more. with the compiler open (the emulator's lists) it is written at once, a run may end at any time
namespace latewrites {
struct Late {
    SceUID* File;
    std::string Path;
    std::vector<uint8_t> Data;
};
std::mutex Lock;
std::vector<Late> Waiting;

void Write(const Late& late)
{
    if (*late.File < 0 || sceIoWrite(*late.File, late.Data.data(), SceSize(late.Data.size())) == int(late.Data.size()))
        return;
    // a suspend takes the handle. a record that is half there ends its file at the next start, which goes on from its place
    sceIoClose(*late.File);
    *late.File = sceIoOpen(late.Path.c_str(), SCE_O_WRONLY | SCE_O_APPEND, 0777);
    if (*late.File >= 0)
        sceIoWrite(*late.File, late.Data.data(), SceSize(late.Data.size()));
}
void Add(SceUID& file, const std::string& path, const void* data, size_t bytes)
{
    const uint8_t* const from = static_cast<const uint8_t*>(data);
    const std::lock_guard<std::mutex> guard(Lock);
    if (vita::IsCompilerOpen()) {
        Write({&file, path, std::vector<uint8_t>(from, from + bytes)});
        return;
    }
    for (Late& late : Waiting)
        if (late.File == &file) {
            late.Data.insert(late.Data.end(), from, from + bytes);
            return;
        }
    Waiting.push_back({&file, path, std::vector<uint8_t>(from, from + bytes)});
}
void Flush()
{
    const std::lock_guard<std::mutex> guard(Lock);
    size_t bytes = 0;
    for (const Late& late : Waiting) {
        bytes += late.Data.size();
        Write(late);
    }
    if (bytes)
        vita::Log("programs met in play: %u bytes of records written", unsigned(bytes));
    Waiting.clear();
}
}

void AppendIndex(uint32_t kind, uint64_t key, const std::vector<uint32_t>& rest)
{
    if (GIndex.File < 0)
        return;
    std::vector<uint32_t> words = {kind, uint32_t(rest.size() + 4), uint32_t(key), uint32_t(key >> 32)};
    words.insert(words.end(), rest.begin(), rest.end());
    latewrites::Add(GIndex.File, GIndex.Path, words.data(), words.size() * 4);
}

void KeepProgram(uint64_t key, const ProgramRecord& r)
{
    std::vector<uint32_t> words(11 + (r.VertexMap.size() + r.PixelMap.size() + 1) / 2);
    std::memcpy(words.data(), r.Texts, 16);
    const uint32_t values[7] = {r.VertexCount, r.PixelCount, r.Textures, r.Attributes, r.Sizes, r.Interpolators, uint32_t(r.VertexMap.size() | r.PixelMap.size() << 16)};
    std::copy_n(values, 7, &words[4]);
    uint16_t* registers = reinterpret_cast<uint16_t*>(words.data() + 11);
    std::copy(r.PixelMap.begin(), r.PixelMap.end(), std::copy(r.VertexMap.begin(), r.VertexMap.end(), registers));
    AppendIndex(IndexProgram, key, words);
    GIndex.Programs[key] = r;
}

// the shaders that come with the game, read from the vpk's shaders.pack where they are (writing them out as files took the first boot
// three and a half minutes, and a file's opening tens of milliseconds in play). the pack: RGS2, a checksum, how many shaders and how many
// files; then for each shader its cache name, its kind (1 a vertex shader), its place and size; for each file its path (48), place and size
struct ShaderPack {
    struct Entry {
        uint64_t Name;
        uint32_t Vertex, Place, Size, Unused;
    };
    struct File {
        char Path[48];
        uint32_t Place, Size;
    };
    SceUID Handle = -1;
    uint32_t Check = 0;
    std::vector<Entry> Entries; // by name
    std::vector<File> Files;
} GPack;

struct ProgramTimes {
    uint32_t FromPack = 0, FromFiles = 0, Warmed = 0;
    unsigned long long Read = 0, Make = 0, Link = 0;
} GProgramTimes;

void OpenPack()
{
    GPack.Handle = sceIoOpen("app0:shaders.pack", SCE_O_RDONLY, 0);
    uint32_t header[4] = {};
    if (GPack.Handle < 0)
        return;
    if (sceIoRead(GPack.Handle, header, sizeof(header)) != int(sizeof(header)) || header[0] != 0x32534752 || header[2] > 100000 || header[3] > 1000) {
        sceIoClose(GPack.Handle);
        GPack.Handle = -1;
        return;
    }
    GPack.Check = header[1];
    GPack.Entries.resize(header[2]);
    GPack.Files.resize(header[3]);
    const SceSize entries = SceSize(GPack.Entries.size() * sizeof(ShaderPack::Entry)), files = SceSize(GPack.Files.size() * sizeof(ShaderPack::File));
    if (sceIoRead(GPack.Handle, GPack.Entries.data(), entries) != int(entries) || sceIoRead(GPack.Handle, GPack.Files.data(), files) != int(files)) {
        GPack.Entries.clear();
        GPack.Files.clear();
    }
    vita::Log("shader pack: %u shaders, %u files", unsigned(GPack.Entries.size()), unsigned(GPack.Files.size()));
}

// the card can refuse for a moment after a suspend, which also takes the handle: the pack is opened again, for two seconds at most
bool ReadPack(void* data, uint32_t size, uint32_t place)
{
    for (int attempt = 0;; attempt++) {
        if (GPack.Handle >= 0 && sceIoPread(GPack.Handle, data, size, place) == int(size))
            return true;
        if (attempt == 20)
            break;
        if (attempt)
            sceKernelDelayThread(100 * 1000);
        if (GPack.Handle >= 0)
            sceIoClose(GPack.Handle);
        GPack.Handle = sceIoOpen("app0:shaders.pack", SCE_O_RDONLY, 0);
        vita::Log("shader pack: opened again (0x%08x)", unsigned(GPack.Handle));
    }
    vita::Log("shader pack: %u bytes at %u cannot be read", unsigned(size), unsigned(place));
    return false;
}

bool ReadPackFile(const std::string& path, std::vector<uint8_t>& data)
{
    for (const ShaderPack::File& file : GPack.Files)
        if (path == file.Path) {
            data.resize(file.Size);
            return ReadPack(data.data(), file.Size, file.Place);
        }
    return false;
}

// a shader of the pack (the memory is the next one's too), null when it has none of that name. vitaGL asks as well (vgl_find_shader)
const void* FindPacked(int vertex, uint64_t name, size_t* size)
{
    const auto found = std::lower_bound(GPack.Entries.begin(), GPack.Entries.end(), name, [](const ShaderPack::Entry& e, uint64_t n) { return e.Name < n; });
    for (auto at = found; at != GPack.Entries.end() && at->Name == name; ++at) {
        if (bool(at->Vertex) != bool(vertex))
            continue;
        static std::vector<uint8_t> data;
        data.resize(at->Size);
        if (!ReadPack(data.data(), at->Size, at->Place))
            return nullptr;
        *size = at->Size;
        return data.data();
    }
    return nullptr;
}

// the compiled shader of a cache name, from the pack or the cache's files; 0 when neither has it
// the shader objects made of the package's compiled shaders (TrimPrograms lets go of those no program holds)
std::map<std::pair<GLenum, uint64_t>, GLuint> GCompiledObjects;
std::map<GLuint, uint32_t> GCompiledFrame; // the frame each was made in

#ifdef EDAY_CENSUS
// dev aid: data/emergenceday/instead.txt, lines of two names: the second compiled shader is drawn with where the first is asked for
uint64_t InsteadOf(uint64_t name)
{
    static const std::map<uint64_t, uint64_t> all = [] {
        std::map<uint64_t, uint64_t> read;
        if (FILE* file = std::fopen("ux0:data/emergenceday/instead.txt", "r")) {
            unsigned long long from = 0, to = 0;
            while (std::fscanf(file, "%llx %llx", &from, &to) == 2)
                read[from] = to;
            std::fclose(file);
        }
        return read;
    }();
    const auto found = all.find(name);
    if (found == all.end())
        return name;
    vita::Log("shader %016llX drawn instead of %016llX", static_cast<unsigned long long>(found->second), static_cast<unsigned long long>(name));
    return found->second;
}
#endif

GLuint LoadCompiled(GLenum kind, uint64_t name)
{
#ifdef EDAY_CENSUS
    name = InsteadOf(name);
#endif
    GLuint& kept = GCompiledObjects[{kind, name}];
    if (kept)
        return kept;
    CENSUS_SCOPE("gpu/program", "compiled shaders read from the pack or files and made");
    CENSUS_HOLD("gpu/program", "compiled shader objects", 1);
    const unsigned long long start = sceKernelGetProcessTimeWide();
    size_t size = 0;
    const void* code = FindPacked(kind == GL_CG_VERTEX_SHADER_EXT, name, &size);
    static std::vector<uint8_t> data;
    if (code) {
        GProgramTimes.FromPack++;
    } else {
        char path[128];
        std::snprintf(path, sizeof(path), "%s/v2/%s/%02X/%llX.gxp", ShaderCache, kind == GL_CG_VERTEX_SHADER_EXT ? "v" : "f", unsigned(name >> 56), static_cast<unsigned long long>(name));
        const SceUID file = sceIoOpen(path, SCE_O_RDONLY, 0);
        if (file < 0)
            return 0;
        data.resize(size_t(std::max<SceOff>(sceIoLseek(file, 0, SCE_SEEK_END), 0)));
        sceIoLseek(file, 0, SCE_SEEK_SET);
        const bool whole = data.size() > 16 && sceIoRead(file, data.data(), SceSize(data.size())) == int(data.size());
        sceIoClose(file);
        if (!whole)
            return 0;
        code = data.data();
        size = data.size();
        GProgramTimes.FromFiles++;
    }
    const unsigned long long read = sceKernelGetProcessTimeWide();
    const GLuint shader = glCreateShader(kind);
    if (!shader)
        return 0;
    glShaderBinary(1, &shader, 0, code, GLsizei(size));
    GLint good = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &good);
    GProgramTimes.Read += read - start;
    GProgramTimes.Make += sceKernelGetProcessTimeWide() - read;
    if (!good)
        glDeleteShader(shader);
    else
        GCompiledFrame[shader] = GFrame;
    return kept = good ? shader : 0;
}

// --- the shaders a level draws with, made while it loads ---
// the list of each level (the pack's, and what this console found besides, in the cache's folder warm): the names of a vertex and a pixel
// shader for each program
struct WarmList {
    std::mutex Lock;
    std::string Wanted; // by the game thread, as a level's load nears its end
    std::vector<std::string> Packages; // by the game thread, as each begins to stream in
    bool InPlay = false; // what is left was asked for with the world on screen: a little a frame
    std::string Level;
    std::set<std::pair<uint64_t, uint64_t>> Known;
    std::vector<std::pair<uint64_t, uint64_t>> Todo;
    size_t Next = 0;
    SceUID File = -1;
} GWarm;

// the level's list by the packages whose materials it draws (cgtool/warmsplit.sh): all of the game's chapters are one level's packages, and
// the whole list was made at every start, more objects than vitaGL's table may hold, of which the first trim let go again
struct PackageList {
    char Name[48];
    uint32_t At, Count;
};
std::vector<PackageList> GPackageLists;
uint32_t GPackageListsAt;
bool GTrimAhead; // a package begins to come in: old programs make room for its own before they are needed (TrimPrograms)
bool OpenPackageLists()
{
    static bool tried;
    if (std::exchange(tried, true) || std::getenv("EDAY_WARM_WHOLE"))
        return !GPackageLists.empty();
    for (const ShaderPack::File& file : GPack.Files) {
        uint32_t count = 0;
        if (std::strcmp(file.Path, "packages.warm") != 0 || !ReadPack(&count, 4, file.Place) || count > 4096)
            continue;
        GPackageLists.resize(count);
        if (!ReadPack(GPackageLists.data(), uint32_t(count * sizeof(PackageList)), file.Place + 4))
            GPackageLists.clear();
        GPackageListsAt = file.Place;
    }
    return !GPackageLists.empty();
}
void WantPackage(const std::string& name)
{
    for (const PackageList& list : GPackageLists) {
        if (name != list.Name)
            continue;
        const size_t before = GWarm.Todo.size();
        GWarm.Todo.resize(before + list.Count);
        if (!ReadPack(GWarm.Todo.data() + before, list.Count * 16, GPackageListsAt + list.At))
            GWarm.Todo.resize(before);
        // (a program two packages share is made once, and what is there counts as new for the trim)
        const auto isMade = [](const std::pair<uint64_t, uint64_t>& names) {
            const auto has = [](GLenum kind, uint64_t shader) {
                const auto at = GCompiledObjects.find({kind, shader});
                if (at == GCompiledObjects.end() || !at->second)
                    return false;
                GCompiledFrame[at->second] = GFrame;
                return true;
            };
            const bool vertex = has(GL_CG_VERTEX_SHADER_EXT, names.first), fragment = has(GL_CG_FRAGMENT_SHADER_EXT, names.second);
            return vertex && fragment;
        };
        GWarm.Todo.erase(std::remove_if(GWarm.Todo.begin() + before, GWarm.Todo.end(), isMade), GWarm.Todo.end());
        vita::Log("programs of package %s: %u, %u of them to make ready, %u shader objects there", name.c_str(), unsigned(list.Count), unsigned(GWarm.Todo.size() - before),
                  unsigned(GCompiledObjects.size()));
    }
}

void BeginWarm()
{
    std::string level;
    std::vector<std::string> packages;
    {
        const std::lock_guard<std::mutex> guard(GWarm.Lock);
        level.swap(GWarm.Wanted);
        packages.swap(GWarm.Packages);
    }
    const auto wantPackages = [&] {
        if (!packages.empty() && OpenPackageLists())
            for (const std::string& package : packages) {
                WantPackage(package);
                GTrimAhead = true;
            }
    };
    if (level.empty()) {
        if (!packages.empty() && GWarm.Next == GWarm.Todo.size()) {
            GWarm.Todo.clear();
            GWarm.Next = 0;
            GWarm.InPlay = true;
        }
        return wantPackages();
    }
    GWarm.InPlay = false;
    latewrites::Flush();
    if (GWarm.File >= 0)
        sceIoClose(GWarm.File);
    GWarm.Level = level;
    GWarm.Known.clear();
    GWarm.Todo.clear();
    GWarm.Next = 0;
    const auto take = [](const std::vector<uint8_t>& data) {
        for (size_t at = 0; at + 16 <= data.size(); at += 16) {
            std::pair<uint64_t, uint64_t> names;
            std::memcpy(&names.first, &data[at], 8);
            std::memcpy(&names.second, &data[at + 8], 8);
            if (GWarm.Known.insert(names).second)
                GWarm.Todo.push_back(names);
        }
    };
    std::vector<uint8_t> data;
    if (ReadPackFile("warm/" + level, data))
        take(data);
    if (GWarm.Todo.size() > 512 && OpenPackageLists()) {
        GWarm.Todo.clear();
        WantPackage("always");
        wantPackages();
    }
    const std::string folder = std::string(ShaderCache) + "/warm";
    sceIoMkdir(folder.c_str(), 0777);
    GWarm.File = sceIoOpen((folder + "/" + level).c_str(), SCE_O_RDWR | SCE_O_CREAT, 0777);
    if (GWarm.File >= 0) {
        data.resize(size_t(std::max<SceOff>(sceIoLseek(GWarm.File, 0, SCE_SEEK_END), 0)));
        if (sceIoPread(GWarm.File, data.data(), SceSize(data.size()), 0) == int(data.size()))
            take(data);
        sceIoLseek(GWarm.File, SceOff(data.size() / 16 * 16), SCE_SEEK_SET);
    }
    vita::Log("programs of %s: %u to make ready", level.c_str(), unsigned(GWarm.Todo.size()));
}

// for as long as given; all of them once the loading screen is gone. while a movie is on screen (the level's own map is ready long
// before what streams in behind it) a present has room for this much. EDAY_WARM_AT_ONCE=1: as long as given there too
void StepWarm(unsigned microseconds)
{
    BeginWarm();
    const unsigned long long start = sceKernelGetProcessTimeWide();
    static const bool atOnce = std::getenv("EDAY_WARM_AT_ONCE") != nullptr;
    const bool movie = !atOnce && ::GMovieFrameAt.load(std::memory_order_relaxed) + 1000000 > start;
    if (movie) {
        microseconds = 20000;
        latewrites::Flush();
    }
    if (!movie && GWarm.InPlay)
        microseconds = std::min(microseconds, 3000u);
    static bool wasMovie;
    if (std::exchange(wasMovie, movie) && !movie && GWarm.Next < GWarm.Todo.size())
        vita::Log("programs of %s: %u not ready when the movie ended", GWarm.Level.c_str(), unsigned(GWarm.Todo.size() - GWarm.Next));
    // (past this the trim would let go of them before they are drawn)
    if (GWarm.Next < GWarm.Todo.size() && GCompiledObjects.size() > 2800) {
        vita::Log("programs of %s: %u left out, %u shader objects are there", GWarm.Level.c_str(), unsigned(GWarm.Todo.size() - GWarm.Next), unsigned(GCompiledObjects.size()));
        GWarm.Next = GWarm.Todo.size();
    }
    while (GWarm.Next < GWarm.Todo.size() && sceKernelGetProcessTimeWide() - start < microseconds) {
        CENSUS_SCOPE("gpu", "programs made ready ahead");
        const auto& names = GWarm.Todo[GWarm.Next++];
        LoadCompiled(GL_CG_VERTEX_SHADER_EXT, names.first);
        LoadCompiled(GL_CG_FRAGMENT_SHADER_EXT, names.second);
        if (++GProgramTimes.Warmed, GWarm.Next == GWarm.Todo.size())
            vita::Log("programs of %s: ready", GWarm.Level.c_str());
    }
}

void NoteWarm(uint64_t vertex, uint64_t pixel)
{
    if (GWarm.File < 0 || !vertex || !pixel || !GWarm.Known.insert({vertex, pixel}).second)
        return;
    const uint64_t names[2] = {vertex, pixel};
    latewrites::Add(GWarm.File, std::string(ShaderCache) + "/warm/" + GWarm.Level, names, sizeof(names));
}

// the game's memory once the gpu has it mapped
struct Pool {
    const uint8_t* Base = nullptr;
    size_t Size = 0;
} GGameBlock, GSkinBlock; // (the second: host::TakeSkinBlock)

// a text goes through the compiler's levels until one takes it. the ending of its file says which were tried, so that one the emulator
// dies on goes on with the next level at the next start: none, .try, .try1, .try2, then .dead or .done. after an internal error the
// compiler is put back to how it was before its first text (VitaShaderCompiler.h). EDAY_LIST_SECONDS: how long a start may take
void CompileList()
{
    const SceUID folder = sceIoDopen(ShaderList);
    if (folder < 0)
        return;
    static const char* const endings[] = {"", ".try", ".try1", ".try2", ".dead"};
    const char* const level = std::getenv("EDAY_SHARK_OPT");
    const int first = level ? std::atoi(level) : 3;
    const int levels[] = {first, 1, 2, 0};
    constexpr size_t numLevels = std::size(levels);
    std::vector<std::pair<std::string, size_t>> texts;
    SceIoDirent entry = {};
    while (sceIoDread(folder, &entry) > 0) {
        const std::string name = entry.d_name;
        if (const size_t end = name.find(".cg"); end != std::string::npos)
            for (size_t i = 0; i < numLevels; i++)
                if (name.compare(end + 3, std::string::npos, endings[i]) == 0)
                    texts.push_back({name.substr(0, end + 3), i});
        entry = {};
    }
    sceIoDclose(folder);
    if (texts.empty())
        return;
    const char* const seconds = std::getenv("EDAY_LIST_SECONDS");
    const unsigned long long begin = sceKernelGetProcessTimeWide(), most = seconds ? std::strtoull(seconds, nullptr, 10) * 1000000ull : ~0ull;
    const bool held = vita::HoldCompiler();
    GCompileNow = true;
    unsigned done = 0, byLevel[numLevels] = {}, dead = 0, errors = 0;
    bool isRefused = false;
    const char* why = "the list is done";
    for (const auto& [name, tried] : texts) {
        if (sceKernelGetProcessTimeWide() - begin > most) {
            why = "the time is up, the rest of the list is for the next start";
            break;
        }
        // (it keeps the memory a long shader took)
        if (held && vita::CompilerTook() > 4 * 1024 * 1024)
            vita::ResetCompiler();
        if (vita::GCompilerBroken || host::NewlibWanted(15 * 1024 * 1024)) {
            why = vita::GCompilerBroken ? "the compiler is broken, the rest of the list is for the next start" : "no memory for the compiler, the rest of the list is for the next start";
            break;
        }
        const std::string path = std::string(ShaderList) + "/" + name;
        std::string text;
        if (FILE* file = std::fopen((path + endings[tried]).c_str(), "rb")) {
            char part[4096];
            for (size_t got; (got = std::fread(part, 1, sizeof(part), file)) > 0;)
                text.append(part, got);
            std::fclose(file);
        }
        const unsigned long long start = sceKernelGetProcessTimeWide();
        bool good = false;
        size_t at = tried;
        GCompileRefused = false;
        while (at < numLevels && !good) {
            sceIoRename((path + endings[at]).c_str(), (path + endings[at + 1]).c_str());
            vglSetupRuntimeShaderCompiler(static_cast<shark_opt>(levels[at]), GL_FALSE, GL_FALSE, GL_FALSE);
            at++;
            if (const GLuint shader = Compile(name[0] == 'v' ? GL_CG_VERTEX_SHADER_EXT : GL_CG_FRAGMENT_SHADER_EXT, text, name.c_str())) {
                glDeleteShader(shader);
                good = true;
            } else if (std::exchange(GCompileRefused, false)) {
                // (no level has seen it: it stays as it was)
                sceIoRename((path + endings[at]).c_str(), (path + endings[at - 1]).c_str());
                why = "the compiler was refused memory, the rest of the list is for the next start";
                isRefused = true;
                break;
            } else if (vita::GCompilerBroken) {
                errors++;
                if (held)
                    vita::ResetCompiler();
                if (!held || !vita::IsCompilerWell()) {
                    vita::GCompilerBroken = true;
                    break;
                }
            }
        }
        if (isRefused)
            break;
        if (good) {
            byLevel[at - 1]++;
            sceIoRename((path + endings[at]).c_str(), (path + ".done").c_str());
        } else if (at == numLevels) {
            dead++;
        }
        const unsigned long long now = sceKernelGetProcessTimeWide();
        done++;
        vita::Log("listed shader %u of %u: %s %s at level %d in %u ms, newlib %u KB used, %.1f texts a minute", done, unsigned(texts.size()), name.c_str(), good ? "good" : "bad",
                  levels[at - 1], unsigned((now - start) / 1000), unsigned(mallinfo().uordblks) / 1024, double(done) * 60e6 / double(now - begin));
    }
    GCompileNow = false;
    vita::Log("list: %u texts, %u at level %d, %u at 1, %u at 2, %u at 0, %u at none; %u internal errors; %s", done, byLevel[0], first, byLevel[1], byLevel[2], byLevel[3], dead, errors, why);
    // (nothing died: the next start has no empty programs to look for)
    sceIoRemove(CompilingMark);
    sceKernelExitProcess(0);
}


// a boot after a compile that did not finish: the empty programs it left in the cache go (vitaGL would load them)
void DropEmptyShaders()
{
    SceIoStat info;
    if (sceIoGetstat(CompilingMark, &info) < 0)
        return;
    unsigned dropped = 0;
    for (const char* kind : {"/v2/v", "/v2/f"}) {
        const std::string top = std::string(ShaderCache) + kind;
        const SceUID folders = sceIoDopen(top.c_str());
        if (folders < 0)
            continue;
        SceIoDirent folder;
        while (std::memset(&folder, 0, sizeof(folder)), sceIoDread(folders, &folder) > 0) {
            if (!SCE_S_ISDIR(folder.d_stat.st_mode) || folder.d_name[0] == '.')
                continue;
            const std::string inside = top + "/" + folder.d_name;
            const SceUID files = sceIoDopen(inside.c_str());
            if (files < 0)
                continue;
            SceIoDirent entry;
            while (std::memset(&entry, 0, sizeof(entry)), sceIoDread(files, &entry) > 0)
                if (!SCE_S_ISDIR(entry.d_stat.st_mode) && entry.d_stat.st_size == 0 && sceIoRemove((inside + "/" + entry.d_name).c_str()) >= 0)
                    dropped++;
            sceIoDclose(files);
        }
        sceIoDclose(folders);
    }
    sceIoRemove(CompilingMark);
    vita::Log("a compile did not finish last time: %u empty programs dropped from the cache", dropped);
}

// the pack's program index into the cache's folder, once for each pack (it is written to; the shaders stay in the pack)
void TakePackIndex()
{
    OpenPack();
    if (GPack.Handle < 0)
        return;
    vgl_find_shader = FindPacked;
    const std::string root = ShaderCache, marker = root + "/pack";
    uint32_t known = 0;
    if (FILE* file = std::fopen(marker.c_str(), "rb")) {
        std::fread(&known, sizeof(known), 1, file);
        std::fclose(file);
    }
    std::vector<uint8_t> index;
    if (known == GPack.Check || !ReadPackFile("programs.idx", index))
        return;
    sceIoMkdir("ux0:data/shader_cache", 0777);
    sceIoMkdir(ShaderCache, 0777);
    const auto write = [](const std::string& path, const void* data, size_t size) {
        FILE* file = std::fopen(path.c_str(), "wb");
        const bool good = file && std::fwrite(data, 1, size, file) == size;
        return file && std::fclose(file) == 0 && good;
    };
    std::vector<uint8_t> summary;
    if (!ReadPackFile("programs.sum", summary))
        summary.clear();
    write(root + "/programs.sum", summary.data(), summary.size());
    if (write(root + "/programs.idx", index.data(), index.size()))
        write(marker, &GPack.Check, sizeof(GPack.Check));
}

// a program of the port's own, drawn with DrawCorners; 0 when one of its shaders is missing (DrawCorners then draws nothing)
GLuint LinkCorners(GLuint vertex, GLuint pixel)
{
    const GLuint program = vertex && pixel ? glCreateProgram() : 0;
    if (!program) {
        vita::Log("a program of the port itself is missing (vertex shader %u, pixel shader %u): what it draws is left out", unsigned(vertex), unsigned(pixel));
        return 0;
    }
    glAttachShader(program, vertex);
    glAttachShader(program, pixel);
    glBindAttribLocation(program, 0, "a_at");
    glLinkProgram(program);
    return program;
}
GLint PlaceIn(GLuint program, const char* uniform) { return program ? glGetUniformLocation(program, uniform) : -1; }

// (below DrawCorners)
void SelfTest();
void ReserveTargetBlocks();

// whether the gpu sees what the cpu has just written to the game's cached memory: a pattern is written there and the gpu copies it
// out. when words are missing they are looked for again after the kernel's copy engine has read the memory, for which it cleans the
// cache: if that helps, written buffers go through it from then on (host::WriteBack). EDAY_WRITE_BACK=0 or 1: as if found so
void TestCache()
{
    constexpr uint32_t Side = 128, Bytes = Side * Side * 4, Words = Side * Side;
    uint32_t* const from = static_cast<uint32_t*>(host::LendBlock(Bytes));
    uint32_t* const to = static_cast<uint32_t*>(vglAlloc(Bytes, VGL_MEM_VRAM));
    if (from && to && GGameBlock.Base) {
        const auto missing = [&](uint32_t pattern, bool cleaned) {
            std::memset(to, 0, Bytes);
            for (uint32_t i = 0; i < Words; i++)
                from[i] = pattern ^ i;
            if (cleaned)
                host::CopyByEngine(from, Bytes);
            const int result = sceGxmTransferCopy(Side, Side, 0, 0, SCE_GXM_TRANSFER_COLORKEY_NONE, SCE_GXM_TRANSFER_FORMAT_U8U8U8U8_ABGR, SCE_GXM_TRANSFER_LINEAR, from, 0, 0,
                                                  Side * 4, SCE_GXM_TRANSFER_FORMAT_U8U8U8U8_ABGR, SCE_GXM_TRANSFER_LINEAR, to, 0, 0, Side * 4, nullptr, 0, nullptr);
            sceGxmTransferFinish();
            uint32_t wrong = 0;
            for (uint32_t i = 0; i < Words; i++)
                wrong += to[i] != (pattern ^ i);
            return result < 0 ? -1 : static_cast<int>(wrong);
        };
        const int plain = missing(0x5a5a0000u, false), cleaned = missing(0xa5a50000u, true);
        host::GWritesBack = plain > 0 && cleaned >= 0 && cleaned < plain;
        vita::Log("cpu cache test: the gpu missed %d of %u words just written to cached memory, %d after a write back; written buffers are %s", plain, unsigned(Words), cleaned,
                  host::GWritesBack ? "written back" : "left as they are");
    }
    if (const char* const asked = std::getenv("EDAY_WRITE_BACK"))
        host::GWritesBack = std::atoi(asked) != 0;
    if (from)
        host::FreeLentBlock(from);
    if (to)
        vglFree(to);
}

void Open()
{
    static bool open;
    if (open)
        return;
    open = true;
    GTimeLog = !std::getenv("EDAY_TIME_LOG") || std::atoi(std::getenv("EDAY_TIME_LOG")) > 0;
    GTimeParts = std::getenv("EDAY_TIME_LOG") && std::atoi(std::getenv("EDAY_TIME_LOG")) > 1;
    GTimeEach = GTimeLog && std::getenv("EDAY_TIME_LOG");
    vglSetupRenderTargetScenesNum(8, 8);
    // the gpu's copies of the programs: market's pixel programs alone are over 2 MB, a copy for each blend more, and vitaGL
    // has 1 MB of each kind (the vertex programs take 150 KB). what does not fit draws with the wrong program.
    // (vertex programs: one for each program and vertex form of the direct draws; when the area is full every later one fails with
    // 0x805b0023 and its draws are left out)
    // TrimPrograms keeps both under three quarters
    vglSetupShaderPatcher(1536 * 1024, PatcherVertexBytes, PatcherFragmentBytes);
    // no fast math: the game's shaders count on infinities and zeros
    // the compiler's level: at 2, its default, it crashes on a few shaders. dev aid: EDAY_SHARK_OPT=0..4
    const char* const level = std::getenv("EDAY_SHARK_OPT");
    vglSetupRuntimeShaderCompiler(level ? static_cast<shark_opt>(std::atoi(level)) : static_cast<shark_opt>(3), GL_FALSE, GL_FALSE, GL_FALSE);
    DropEmptyShaders();
    TakePackIndex();
    vglSetShaderCachePath(ShaderCache);
    OpenIndex(ShaderCache, !GPack.Files.empty());
    // a frame's uniforms and copied vertices, a third for each display buffer
    vglSetCircularPoolSize(11 * 1024 * 1024);
    // the main memory vitaGL leaves for render targets and thread stacks (with 12 MB a vita ran out at the title's 35th target); the
    // rest is vitaGL's RAM heap. dev aid:
    // EDAY_VGL_RAM=megabytes left
    SceKernelFreeMemorySizeInfo freeInfo = {};
    freeInfo.size = sizeof(freeInfo);
    sceKernelGetFreeMemorySize(&freeInfo);
    const int freeMain = freeInfo.size_user;
    const char* ramText = std::getenv("EDAY_VGL_RAM");
    const int leave = ramText ? std::atoi(ramText) * 1024 * 1024 : 20 * 1024 * 1024;
    vita::Log("vitaGL: %d KB of main memory free, %d KB left out of its heap", freeMain / 1024, leave / 1024);
    // what overflows vitaGL's own heaps goes to video memory, not newlib's heap (by default it falls back to malloc, and
    // newlib's 70 MB ran out in vita3k with the smaller heap)
    vglUseExtraMem(GL_FALSE);
    // and no forced collection when a heap is full: it frees memory the gpu may still read; a failed
    // allocation is logged instead
    vglSetUnsafeAllocations(GL_FALSE);
    // (the texture pool is taken first: vitaGL takes all that is left)
    {
        void* pool;
        size_t poolSize;
        host::TextureBlock(&pool, &poolSize);
    }
    // the tiler's memory for a scene's triangles is the sdk's 16 MB unless asked for more: a scene that overflows it is drawn in
    // parts, each a load and store of its own. EDAY_PARAM_BUFFER_MB=n asks for n MB
    if (const char* const asked = std::getenv("EDAY_PARAM_BUFFER_MB"); asked && std::atoi(asked) >= 4 && std::atoi(asked) <= 64)
        vglSetParamBufferSize(static_cast<uint32_t>(std::atoi(asked)) << 20);
    vita::Log("parameter buffer: %s MB (EDAY_PARAM_BUFFER_MB)", std::getenv("EDAY_PARAM_BUFFER_MB") ? std::getenv("EDAY_PARAM_BUFFER_MB") : "16, the sdk's");
    const SceUInt64 initStart = sceKernelGetProcessTimeWide();
    vglInitExtended(0, ScreenWidth, ScreenHeight, leave, SCE_GXM_MULTISAMPLE_NONE);
    vita::Log("vitaGL: started in %llu ms", (unsigned long long)((sceKernelGetProcessTimeWide() - initStart) / 1000));
    // dev aid: EDAY_NO_VSYNC shows a frame's real time, which the wait rounds up to whole 60ths
    vglWaitVblankStart(std::getenv("EDAY_NO_VSYNC") ? GL_FALSE : GL_TRUE);
    // packed vertex data goes through one gxm stream instead of one per attribute (patched vitaGL);
    // EDAY_MANY_STREAMS keeps the old way
    vglSetSingleVertexStream(std::getenv("EDAY_MANY_STREAMS") ? GL_FALSE : GL_TRUE);
    vita::Log("vitaGL: command ring at %p, vertex ring at %p, fragment ring at %p", vdm_ring_buffer_addr[0], vertex_ring_buffer_addr[0], fragment_ring_buffer_addr[0]);
    void* block;
    size_t blockSize;
    host::GameBlock(&block, &blockSize);
    void* textures;
    size_t texturesSize;
    host::TextureBlock(&textures, &texturesSize);
    if (textures) {
        const int result = sceGxmMapMemory(textures, texturesSize, SCE_GXM_MEMORY_ATTRIB_READ);
        vita::Log("texture pool: %u KB of video memory at %p, mapped %x", static_cast<unsigned>(texturesSize / 1024), textures, static_cast<unsigned>(result));
        // (the gpu would stop at the first texture, with nothing in the log)
        if (result < 0)
            std::abort();
    }
    const int mapped = block ? sceGxmMapMemory(block, blockSize, SCE_GXM_MEMORY_ATTRIB_RW) : -1;
    vita::Log("game memory: %u KB at %p, mapped %x", static_cast<unsigned>(blockSize / 1024), block, static_cast<unsigned>(mapped));
    if (mapped >= 0)
        GGameBlock = {static_cast<const uint8_t*>(block), blockSize};
    else
        vita::Log("GAME MEMORY NOT MAPPED: every vertex is copied for the gpu");
    if (!std::getenv("EDAY_SMALL_IN_NEWLIB"))
        host::StartSmallBlocks();
    host::TakeSkinBlock(&block, &blockSize);
    const int skinMapped = block ? sceGxmMapMemory(block, blockSize, SCE_GXM_MEMORY_ATTRIB_READ) : -1;
    vita::Log("skinned vertices: %u KB of memory of their own at %p, mapped %x", static_cast<unsigned>(blockSize / 1024), block, static_cast<unsigned>(skinMapped));
    if (skinMapped >= 0) {
        GSkinBlock = {static_cast<const uint8_t*>(block), blockSize};
        host::SkinBlockReady();
    }
    TestCache();
    // (asked now, while the heaps are empty: later vita3k's count can look right)
    CountsMemory();
    vita::Log("vitaGL: free cdram %u KB, main %u KB, phycont %u KB", static_cast<unsigned>(vglMemFree(VGL_MEM_VRAM) / 1024),
              static_cast<unsigned>(vglMemFree(VGL_MEM_RAM) / 1024), static_cast<unsigned>(vglMemFree(VGL_MEM_PHYCONT) / 1024));
    GCompileNow = true;
    const GLuint vertex = Compile(GL_CG_VERTEX_SHADER_EXT, BlitVertex, "blit_v");
    const GLuint pixel = Compile(GL_CG_FRAGMENT_SHADER_EXT, BlitPixel, "blit_f");
    const GLuint map = Compile(GL_CG_FRAGMENT_SHADER_EXT, MapPixel, "blitmap_f");
    GCompileNow = false;
    // (=2 only lists: a boot for each level, then one to compile)
    if (const char* list = std::getenv("EDAY_SHADER_LIST"); list && std::atoi(list) != 2)
        CompileList();
    GBlitProgram = LinkCorners(vertex, pixel);
    GBlitRect = PlaceIn(GBlitProgram, "u_rect");
    GBlitScale = PlaceIn(GBlitProgram, "u_scale");
    GScaleProgram = LinkCorners(vertex, pixel);
    GScaleRect = PlaceIn(GScaleProgram, "u_rect");
    GScaleScale = PlaceIn(GScaleProgram, "u_scale");
    GMapProgram = LinkCorners(vertex, map);
    GMapRect = PlaceIn(GMapProgram, "u_rect");
    const char* const rows[4] = {"u_r", "u_g", "u_b", "u_a"};
    for (int i = 0; i < 4; i++)
        GMapRows[i] = PlaceIn(GMapProgram, rows[i]);
    GMapAdd = PlaceIn(GMapProgram, "u_add");
    // (before the self test: its blocks would lie in the middle of what the budget needs in one piece)
    ReserveTargetBlocks();
    SelfTest();
}

GLenum CompressedFormat(uint32_t format)
{
    switch (format) {
    case 18: case 51: return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
    case 19: case 52: return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
    case 20: case 53: return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
    case 49: return GL_COMPRESSED_RG_RGTC2;
    case 58: case 59: return GL_COMPRESSED_RED_RGTC1;
    default: return 0;
    }
}

// a form of the frame whose shaders are texts of their own: on when the package has them, which its pack says by a file "forms"
// with the forms' names in it, a line each. the switch (1 or 0) has the last word. the pack's list is read here on its own, for
// the engine asks before the first draw
bool FrameForm(const char* form, const char* env)
{
    if (const char* const asked = std::getenv(env))
        return std::atoi(asked) != 0;
    static const std::string forms = [] {
        std::string text;
        const SceUID file = sceIoOpen("app0:shaders.pack", SCE_O_RDONLY, 0);
        uint32_t header[4] = {};
        if (file >= 0 && sceIoRead(file, header, sizeof(header)) == int(sizeof(header)) && header[0] == 0x32534752 && header[2] <= 100000 && header[3] <= 1000) {
            std::vector<ShaderPack::File> files(header[3]);
            const SceSize bytes = SceSize(files.size() * sizeof(ShaderPack::File));
            if (sceIoPread(file, files.data(), bytes, SceOff(sizeof(header) + header[2] * sizeof(ShaderPack::Entry))) == int(bytes))
                for (const ShaderPack::File& one : files)
                    if (!std::strncmp(one.Path, "forms", sizeof(one.Path)) && one.Size < 4096) {
                        text.resize(one.Size);
                        if (sceIoPread(file, text.data(), one.Size, one.Place) != int(one.Size))
                            text.clear();
                    }
        }
        if (file >= 0)
            sceIoClose(file);
        text = "\n" + text + "\n";
        vita::Log("frame forms the package has shaders for:%s", text.size() > 2 ? text.c_str() : " none beside the usual");
        return text;
    }();
    return forms.find("\n" + std::string(form) + "\n") != std::string::npos;
}

// the one scene frame: the scene colour (format 63) kept in 8 bits as they are shown. every pixel shader drawn into it ends with
// what the final pass did to the wide picture (xenos::CurveTail, CurveFor), so that pass is a copy and the pictures it blurred
// are not made. a scene into 8 bits costs less than half of one into half floats (1.9 against 4.4 ms cleared) and is 2 MB where
// they are 4. what blends into it adds up as shown values do, not as light does, and values past white are lost: no bloom, and
// glows add up brighter. on when the package has its shaders (form "onescene"), EDAY_ONE_SCENE=0 or 1 decides (the engine asks here)
}
bool IsOneScene()
{
    // (asked at the first use: the dev switches are set after the program's own start)
    static const bool on = FrameForm("onescene", "EDAY_ONE_SCENE") && !std::getenv("EDAY_CONSOLE_SCENES");
    return on;
}
namespace {
bool IsScene8(uint32_t format) { return format == 63 && IsOneScene(); }

// the one scene frame: the form of the curve a draw's pixel shader ends with (xenos::CurveNone for none). only draws into the
// scene's picture have one, and by their blend: what stands in the picture or is laid over it by its alpha takes all of the
// curve, what multiplies the picture the powers alone, what is added to it the curve from a level taken to lie under it. a draw that reads the
// scene's picture itself (a copy, a distortion) moves values that are through the curve already
uint32_t CurveFor(const DrawState& state, uint32_t samplersRead)
{
    if (!IsOneScene() || !state.PixelShader || !state.Targets[0] || !IsScene8(static_cast<const HostTexture*>(state.Targets[0])->Desc.Format))
        return xenos::CurveNone;
    for (uint32_t left = samplersRead & 0xffff; left; left &= left - 1)
        if (const HostTexture* const bound = static_cast<const HostTexture*>(state.Textures[__builtin_ctz(left)]); bound && IsScene8(bound->Desc.Format))
            return xenos::CurveNone;
    const auto& r = state.State;
    if (!r.AlphaBlend)
        return xenos::CurveWhole;
    // the console's factors: 0 zero, 1 one, 4 and 5 the source's colour and its rest, 6 and 7 its alpha, 8 and 9 the picture's
    if (r.SrcBlend == 8 || r.SrcBlend == 9 || (r.SrcBlend == 0 && (r.DestBlend == 4 || r.DestBlend == 5)))
        return xenos::CurveAlone;
    if (r.SrcBlend == 6 && r.DestBlend == 1)
        return xenos::CurveAddedByAlpha;
    if (r.DestBlend == 1 || r.DestBlend == 5 || (r.SrcBlend == 1 && r.DestBlend == 7))
        return xenos::CurveAdded;
    return xenos::CurveWhole;
}

// a target whose values go past 1
bool IsFloatTarget(uint32_t format)
{
    if (IsScene8(format))
        return false;
    switch (format) {
    case 13: case 21: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 36: case 37: case 63: return true;
    default: return false;
    }
}

#ifndef GL_R32F
#define GL_R32F 0x822E
#endif

// format 36 (the 360's 32_FLOAT: the actor shadow maps) is stored as four half floats: the vita refuses a one 32-bit float
// surface (vita3k accepts it). dev aid:
// EDAY_SHADOW_F32=1 makes them one 32-bit float (the clone of vitaGL's F32 surfaces)
bool SingleFloatTarget(uint32_t format)
{
    static const bool single = std::getenv("EDAY_SHADOW_F32") != nullptr;
    return format == 36 && single;
}

#ifndef GL_RGB10F_A2_VGL
#define GL_RGB10F_A2_VGL 0x9F10
#endif
// the scene colour (format 63, the console's 2_10_10_10 floats) as three 10-bit floats in four bytes and not as four half floats in
// eight: half the memory moved by every scene that has it. a 10-bit float has 5 bits of mantissa where the console's has 7, so
// smooth dark gradients may show steps. off: the console's speed test gave a cleared scene 5.4 ms into one and 4.4 ms into half
// floats in the same memory, so it only saves the 2 MB. EDAY_HDR10=1 turns it on
bool GTenBit;
bool IsTenBit(uint32_t format) { return format == 63 && GTenBit; }

// a target's storage: 0 four bytes, 1 four half floats, 2 one 32-bit float, 3 10-bit floats (storage is swapped only within a kind)
int TargetKind(uint32_t format)
{
    return SingleFloatTarget(format) ? 2 : IsTenBit(format) ? 3 : IsFloatTarget(format) ? 1 : 0;
}

// bytes a texel of a target's storage
uint32_t TargetTexel(uint32_t format)
{
    return TargetKind(format) == 1 ? 8 : 4;
}

// gl's internal format, layout and type for a target's storage
void TargetGlFormat(uint32_t format, GLint* internal, GLenum* layout, GLenum* type)
{
    const int kind = TargetKind(format);
    *internal = kind == 2 ? GL_R32F : kind == 3 ? GL_RGB10F_A2_VGL : kind == 1 ? GL_RGBA16F : GL_RGBA;
    *layout = kind == 2 ? GL_RED : GL_RGBA;
    // (the 10-bit floats are given as four bytes a texel)
    *type = kind == 2 ? GL_FLOAT : kind == 1 ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;
}

float HalfToFloat(uint16_t h)
{
    const uint32_t sign = uint32_t(h & 0x8000) << 16;
    uint32_t exponent = h >> 10 & 0x1f, mantissa = h & 0x3ff;
    uint32_t bits;
    if (exponent == 0) {
        if (!mantissa) {
            bits = sign;
        } else {
            exponent = 113;
            while (!(mantissa & 0x400)) {
                mantissa <<= 1;
                exponent--;
            }
            bits = sign | exponent << 23 | (mantissa & 0x3ff) << 13;
        }
    } else {
        bits = exponent == 31 ? sign | 0x7f800000 : sign | (exponent + 112) << 23 | mantissa << 13;
    }
    float value;
    std::memcpy(&value, &bits, 4);
    return value;
}

uint8_t ToByte(float value)
{
    return static_cast<uint8_t>(std::clamp(value, 0.f, 1.f) * 255.f + 0.5f);
}

uint16_t FloatToHalf(float value)
{
    value = std::clamp(value, -65504.f, 65504.f);
    uint32_t bits;
    std::memcpy(&bits, &value, 4);
    const uint32_t sign = bits >> 16 & 0x8000;
    const int32_t exponent = int32_t(bits >> 23 & 0xff) - 112;
    const uint32_t mantissa = (bits & 0x7fffff) | 0x800000;
    if (exponent <= 0)
        return static_cast<uint16_t>(exponent < -10 ? sign : sign | mantissa >> (14 - exponent));
    return static_cast<uint16_t>(sign | uint32_t(exponent) << 10 | (mantissa >> 13 & 0x3ff));
}

// a texture whose values bytes do not hold: signed ones, 16 bit ones and floats
bool IsWide(const TextureDesc& desc)
{
    switch (desc.Format) {
    case 2: case 6: case 10: return desc.Signed;
    case 13: case 21: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 36: case 37: case 38: return true;
    default: return false;
    }
}

// a texel of one of those, before the fetch swizzle
void ReadWideTexel(uint32_t format, bool isSigned, const uint8_t* p, float* out)
{
    out[0] = out[1] = out[2] = 0.f;
    out[3] = 1.f;
    const uint32_t count = format == 2 || format == 24 || format == 27 || format == 30 || format == 36 ? 1
                         : format == 10 || format == 13 || format == 25 || format == 28 || format == 31 || format == 37 ? 2 : 4;
    for (uint32_t i = 0; i < count; i++) {
        if (format == 2 || format == 6 || format == 10) {
            out[i] = std::max(float(static_cast<int8_t>(p[i])) / 127.f, -1.f);
        } else if (format >= 36) {
            std::memcpy(&out[i], p + i * 4, 4);
        } else {
            uint16_t value;
            std::memcpy(&value, p + i * 2, 2);
            if (format < 24 || format > 26)
                out[i] = HalfToFloat(value);
            else
                // (the signed 16_16_16_16 are resolve targets: see the mac's PixelFormat)
                out[i] = isSigned && format != 26 ? std::max(float(static_cast<int16_t>(value)) / 32767.f, -1.f) : float(value) / 65535.f;
        }
    }
}

// a texel of an uncompressed format as rgba bytes, before the fetch swizzle
void ReadTexel(uint32_t format, const uint8_t* p, uint8_t* out)
{
    const auto half = [p](int i) {
        uint16_t value;
        std::memcpy(&value, p + i * 2, 2);
        return value;
    };
    out[0] = out[1] = out[2] = 0;
    out[3] = 255;
    switch (format) {
    case 2: case 8: case 9:
        out[0] = out[1] = out[2] = out[3] = p[0];
        break;
    case 10:
        out[0] = p[0];
        out[1] = p[1];
        break;
    case 3: {
        const uint16_t v = half(0);
        out[0] = static_cast<uint8_t>((v & 31) * 255 / 31);
        out[1] = static_cast<uint8_t>((v >> 5 & 31) * 255 / 31);
        out[2] = static_cast<uint8_t>((v >> 10 & 31) * 255 / 31);
        out[3] = v >> 15 ? 255 : 0;
        break;
    }
    case 4: {
        const uint16_t v = half(0);
        out[0] = static_cast<uint8_t>((v & 31) * 255 / 31);
        out[1] = static_cast<uint8_t>((v >> 5 & 63) * 255 / 63);
        out[2] = static_cast<uint8_t>((v >> 11) * 255 / 31);
        break;
    }
    case 15: {
        const uint16_t v = half(0);
        for (int i = 0; i < 4; i++)
            out[i] = static_cast<uint8_t>((v >> i * 4 & 15) * 17);
        break;
    }
    case 7: case 54: {
        uint32_t v;
        std::memcpy(&v, p, 4);
        for (int i = 0; i < 3; i++)
            out[i] = static_cast<uint8_t>(v >> (i * 10 + 2) & 255);
        out[3] = static_cast<uint8_t>((v >> 30) * 85);
        break;
    }
    case 24: case 25: case 26:
        for (int i = 0; i < (format == 24 ? 1 : format == 25 ? 2 : 4); i++)
            out[i] = static_cast<uint8_t>(half(i) >> 8);
        break;
    case 27: case 30: case 28: case 31: case 13: case 29: case 32: case 21:
        for (int i = 0; i < (format == 27 || format == 30 ? 1 : format == 28 || format == 31 || format == 13 ? 2 : 4); i++)
            out[i] = ToByte(HalfToFloat(half(i)));
        break;
    case 36: case 37: case 38:
        for (int i = 0; i < (format == 36 ? 1 : format == 37 ? 2 : 4); i++) {
            float value;
            std::memcpy(&value, p + i * 4, 4);
            out[i] = ToByte(value);
        }
        break;
    default:
        std::memcpy(out, p, 4);
        break;
    }
}

uint32_t TexelBytes(uint32_t format)
{
    switch (format) {
    case 2: case 8: case 9: return 1;
    case 3: case 4: case 5: case 10: case 11: case 12: case 15: case 24: case 27: case 30: return 2;
    case 21: case 26: case 29: case 32: case 34: case 37: return 8;
    case 35: case 38: return 16;
    default: return 4;
    }
}

void MakeRoom(size_t bytes);
void WorkAtPresent();

// the targets with memory of their own, for the log (GTargets)
std::set<HostTexture*> GTargets;
std::set<const HostTexture*> GTextures; // all there are, for the log

} // namespace
void* SpareTarget(size_t bytes);
bool MustFit(size_t bytes);
void DropDepth(HostTexture* depth, bool keep);
void DropIdleTarget(size_t bytes);
std::set<HostTexture*> GUnlent; // textures in vitaGL's memory that LendTextures may move
bool ReturnTexture(HostTexture* texture, bool restless);
void LendTextures(size_t most, uint32_t age);
bool DropTarget(HostTexture* target);
uint32_t GTargetWaits; // the frame a target last found no room
extern "C" int garbage_collector(unsigned int args, void* arg);
inline size_t& FormatBucket(const HostTexture* texture);
namespace {

// vitaGL's record of a texture around its gxm texture (vglGetGxmTexture gives the middle of it)
struct VglTextureHead {
    uint8_t Status, MipCount, RefCounter, FacesCounter;
    uint8_t UseMips, Dirty, Overridden;
    SceGxmTexture Gxm;
    void* Data;
};
static_assert(offsetof(VglTextureHead, Gxm) == 8, "vitaGL's texture record");

VglTextureHead* HeadOf(SceGxmTexture* gxm)
{
    return reinterpret_cast<VglTextureHead*>(reinterpret_cast<uint8_t*>(gxm) - offsetof(VglTextureHead, Gxm));
}

// the picture that is shown goes to the display from its own memory: the present drew it into one of vitaGL's display buffers,
// a scene and a screen of pixels for a copy. the memory has a sync object, which the scenes drawn into it are begun with, so
// that the flip waits for them and they for the flip. EDAY_SHOW_DIRECT=1 turns it on: single frames then show memory that holds
// something else, white with streaks
bool ShowsDirect()
{
    static const bool on = std::getenv("EDAY_SHOW_DIRECT") && std::atoi(std::getenv("EDAY_SHOW_DIRECT")) != 0;
    return on;
}
// the display reads video memory and contiguous main memory only
bool DisplayReads(void* memory)
{
    static auto& known = *new std::map<void*, bool>;
    if (const auto found = known.find(memory); found != known.end())
        return found->second;
    SceKernelMemBlockInfo info = {};
    info.size = sizeof(info);
    const int result = sceKernelGetMemBlockInfoByAddr(memory, &info);
    const bool reads = result >= 0 && (info.type == SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW || info.type == SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW ||
                                       info.type == SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW);
    vita::Log("shown from its own memory: picture at %p, block type %x (%x): %s", memory, unsigned(info.type), unsigned(result), reads ? "the display can read it" : "copied, the display cannot read it");
    return known[memory] = reads;
}
std::map<void*, void*>& DisplaySyncs()
{
    static auto& syncs = *new std::map<void*, void*>;
    return syncs;
}
void* DisplaySyncOf(void* memory)
{
    void*& sync = DisplaySyncs()[memory];
    if (!sync)
        sync = vglCreateDisplaySync();
    return sync;
}
// for the framebuffer just bound: the sync object of its colour's memory when that is a picture the display may show. pictures change
// their memory with each other, so memory that was shown once keeps its object whichever picture it is of now
void SetDisplaySync(GLuint framebuffer, const HostTexture* colour)
{
    const VglFramebuffer* const record = reinterpret_cast<const VglFramebuffer*>(framebuffer);
    void* const memory = record->Texture ? static_cast<const VglTextureHead*>(record->Texture)->Data : nullptr;
    vglSetFramebufferSync(memory && (colour->Screen || DisplaySyncs().count(memory)) ? DisplaySyncOf(memory) : nullptr);
}

// the storage of large targets that are gone, for the next ones, when it came from vitaGL's memory: a level's reload asks
// for the same sizes again. what nobody wants goes after a while, or when room is short
struct KeptBlock {
    void* Data;
    size_t Bytes;
    uint32_t Frame;
};
std::vector<KeptBlock> GKeptBlocks;
constexpr size_t KeptLeast = 512 * 1024;

// the memory map. video memory: a target
// budget taken at the start while it is in one piece, from which every large target's storage comes, and the rest for
// textures; what vitaGL cannot place in its own pools goes to the game block (gpu mapped, OverflowBlock). the budget has to
// hold the most targets of a frame. dev aids: EDAY_TARGET_BUDGET_MB=n, EDAY_NO_OVERFLOW=1
struct TargetBudget {
    uint8_t* Base = nullptr;
    size_t Size = 0;
    std::map<size_t, size_t> Free, Used; // by offset
    uint32_t FreedFrame = 0;             // a run given back this recently may still be drawn into by frames under way
    size_t InUse = 0, Peak = 0;
    uint32_t Misses = 0;                 // large targets it had no run for (they go to vitaGL's memory or the game block)
} GBudget;
constexpr size_t BudgetPage = 4096;

bool InBudget(const void* at) { return GBudget.Base && at >= GBudget.Base && at < GBudget.Base + GBudget.Size; }

// (a question whether a block and room beside it would fit is no target that went without)
bool GBudgetAsked;

void* BudgetTake(size_t bytes)
{
    if (!GBudget.Base)
        return nullptr;
    bytes = (bytes + BudgetPage - 1) & ~(BudgetPage - 1);
    for (auto it = GBudget.Free.begin(); it != GBudget.Free.end(); ++it) {
        if (it->second < bytes)
            continue;
        const size_t at = it->first, run = it->second;
        GBudget.Free.erase(it);
        if (run > bytes)
            GBudget.Free[at + bytes] = run - bytes;
        GBudget.Used[at] = bytes;
        GBudget.InUse += bytes;
        GBudget.Peak = std::max(GBudget.Peak, GBudget.InUse);
        if (GFrame - GBudget.FreedFrame < 4) {
            CENSUS_SCOPE("gpu/memory", "whole gpu waited for to take target budget memory back");
            glFinish();
        }
        return GBudget.Base + at;
    }
    if (!GBudgetAsked)
        GBudget.Misses++;
    return nullptr;
}

// whether the budget has runs for two blocks, taken one after the other
bool BudgetHolds(size_t first, size_t second)
{
    if (!GBudget.Base)
        return false;
    auto free = GBudget.Free;
    for (size_t bytes : {first, second}) {
        bytes = (bytes + BudgetPage - 1) & ~(BudgetPage - 1);
        auto it = free.begin();
        while (it != free.end() && it->second < bytes)
            ++it;
        if (it == free.end())
            return false;
        const size_t at = it->first, run = it->second;
        free.erase(it);
        if (run > bytes)
            free[at + bytes] = run - bytes;
    }
    return true;
}

void BudgetGive(const void* data)
{
    const auto it = GBudget.Used.find(size_t(static_cast<const uint8_t*>(data) - GBudget.Base));
    if (it == GBudget.Used.end())
        return;
    GBudget.InUse -= it->second;
    auto at = GBudget.Free.emplace(it->first, it->second).first;
    GBudget.Used.erase(it);
    if (auto next = std::next(at); next != GBudget.Free.end() && at->first + at->second == next->first) {
        at->second += next->second;
        GBudget.Free.erase(next);
    }
    if (at != GBudget.Free.begin()) {
        if (auto before = std::prev(at); before->first + before->second == at->first) {
            before->second += at->second;
            GBudget.Free.erase(at);
        }
    }
    GBudget.FreedFrame = GFrame;
}

// vitaGL's memory taken from the game block, by block (vitaGL's frees and reallocs ask for it: the hooks below)
std::mutex GOverflowLock;
std::unordered_map<const void*, size_t> GOverflow;
size_t GOverflowBytes, GOverflowPeak;
uint32_t GOverflowRefused;

void* OverflowAlloc(size_t alignment, size_t size)
{
    void* block = host::OverflowBlock(size, alignment);
    const std::lock_guard<std::mutex> guard(GOverflowLock);
    if (!block) {
        GOverflowRefused++;
        return nullptr;
    }
    GOverflow[block] = size;
    GOverflowBytes += size;
    GOverflowPeak = std::max(GOverflowPeak, GOverflowBytes);
    return block;
}

// vitaGL's free of memory that is the map's: the target budget's runs and the overflow blocks (1), else vitaGL's own (0)
int ForeignFree(void* data)
{
    if (InBudget(data)) {
        BudgetGive(data);
        return 1;
    }
    {
        const std::lock_guard<std::mutex> guard(GOverflowLock);
        const auto it = GOverflow.find(data);
        if (it == GOverflow.end())
            return 0;
        GOverflowBytes -= it->second;
        GOverflow.erase(it);
    }
    host::FreeLentBlock(data);
    return 1;
}

size_t ForeignSize(void* data)
{
    if (InBudget(data)) {
        const auto it = GBudget.Used.find(size_t(static_cast<const uint8_t*>(data) - GBudget.Base));
        return it != GBudget.Used.end() ? it->second : 0;
    }
    const std::lock_guard<std::mutex> guard(GOverflowLock);
    const auto it = GOverflow.find(data);
    return it != GOverflow.end() ? it->second : 0;
}

void LogMemoryMap()
{
    size_t largest = 0;
    for (const auto& run : GBudget.Free)
        largest = std::max(largest, run.second);
    size_t overflow, peak;
    uint32_t refused;
    {
        const std::lock_guard<std::mutex> guard(GOverflowLock);
        overflow = GOverflowBytes;
        peak = GOverflowPeak;
        refused = GOverflowRefused;
    }
    vita::Log("memory map: target budget %u of %u KB used (peak %u, largest free %u, %u targets it had no room for); vitaGL in the game block %u KB (peak %u, "
              "%u refused); vitaGL free: cdram %u KB, main %u KB, phycont %u KB",
              unsigned(GBudget.InUse / 1024), unsigned(GBudget.Size / 1024), unsigned(GBudget.Peak / 1024), unsigned(largest / 1024), unsigned(GBudget.Misses),
              unsigned(overflow / 1024), unsigned(peak / 1024), unsigned(refused), unsigned(vglMemFree(VGL_MEM_VRAM) / 1024), unsigned(vglMemFree(VGL_MEM_RAM) / 1024),
              unsigned(vglMemFree(VGL_MEM_PHYCONT) / 1024));
}

void KeepBlock(void* data, size_t bytes)
{
    if (!data)
        return;
    if (InBudget(data)) {
        BudgetGive(data);
        return;
    }
    GKeptBlocks.push_back({data, bytes, GFrame});
}

// storage for a large target: a kept block of its size, else the target budget's
void* TakeKeptBlock(size_t bytes)
{
    for (size_t i = 0; i < GKeptBlocks.size(); i++)
        if (GKeptBlocks[i].Bytes == bytes) {
            void* const data = GKeptBlocks[i].Data;
            // (frames under way may still draw into it)
            if (GFrame - GKeptBlocks[i].Frame < 4) {
                CENSUS_SCOPE("gpu/memory", "whole gpu waited for to take a kept target block back");
                glFinish();
            }
            GKeptBlocks.erase(GKeptBlocks.begin() + long(i));
            return data;
        }
    return BudgetTake(bytes);
}

// the smallest that has bytes, else the largest, given back to vitaGL. false when there is none
bool FreeKeptBlock(size_t bytes)
{
    size_t best = GKeptBlocks.size();
    for (size_t i = 0; i < GKeptBlocks.size(); i++) {
        const size_t here = GKeptBlocks[i].Bytes, there = best < GKeptBlocks.size() ? GKeptBlocks[best].Bytes : 0;
        if (best == GKeptBlocks.size() || (here >= bytes ? there < bytes || here < there : there < bytes && here > there))
            best = i;
    }
    if (best == GKeptBlocks.size())
        return false;
    vglLazyFree(GKeptBlocks[best].Data);
    GKeptBlocks.erase(GKeptBlocks.begin() + long(best));
    return true;
}

// the map set up once while video memory is still in one piece (Open): the target budget and vitaGL's hooks
void ReserveTargetBlocks()
{
    vgl_foreign_free = ForeignFree;
    vgl_foreign_size = ForeignSize;
    if (!std::getenv("EDAY_NO_OVERFLOW"))
        vgl_overflow_alloc = OverflowAlloc;
    // (the texture pool was made smaller by as much)
    const size_t size = host::TargetBytes();
    if (size)
        GBudget.Base = static_cast<uint8_t*>(vglAlloc(static_cast<uint32_t>(size + BudgetPage), VGL_MEM_VRAM));
    if (GBudget.Base) {
        // (never freed, so its start may move up to a page's: the display takes no picture off a 256 byte boundary)
        GBudget.Base = reinterpret_cast<uint8_t*>((reinterpret_cast<uintptr_t>(GBudget.Base) + BudgetPage - 1) & ~uintptr_t(BudgetPage - 1));
        GBudget.Size = size;
        GBudget.Free[0] = size;
    }
    vita::Log("memory map: target budget %u KB of video memory%s; vitaGL's overflow to the game block %s", unsigned(GBudget.Size / 1024), GBudget.Base ? "" : " (NONE)",
              vgl_overflow_alloc ? "on" : "off");
}

// a target that found no memory: draws into it are left out, and it is tried again some frames later
void NoTargetRoom(HostTexture* texture)
{
    static int told;
    if (told++ < 20)
        vita::Log("no memory for a %ux%u target: not drawn into (textures %u KB of them %u KB lent, targets %u KB, buffers %u KB)", static_cast<unsigned>(texture->Desc.Width),
                  static_cast<unsigned>(texture->Desc.Height), unsigned(GTextureBytes / 1024), unsigned(GLentBytes / 1024), unsigned(GTargetBytes / 1024),
                  unsigned(GBufferBytes / 1024));
    static uint32_t probed;
    if (GFrame - probed > 120) {
        probed = GFrame;
        size_t largest = 0;
        const size_t large = Probe(0x100000, ~size_t(0), &largest), small = Probe(0x4000, ~size_t(0));
        vita::Log("no target: vitaGL has %u KB in pieces of 1 MB and up (largest %u KB), %u KB in all of 16 KB and up; it counts %u KB", unsigned(large / 1024), unsigned(largest / 1024),
                  unsigned(small / 1024), unsigned(VideoFree() / 1024));
    }
    // what holds the memory, once: the textures by size and format
    static bool listed;
    if (!listed) {
        listed = true;
        std::map<std::array<uint32_t, 5>, std::array<size_t, 2>> kinds;
        for (const HostTexture* t : GTextures) {
            if (!t->Bytes || t->TargetMade || t->DepthData)
                continue;
            auto& kind = kinds[{t->Desc.Width, t->Desc.Height, t->Desc.Format, t->Levels, t->Desc.RenderTarget ? 1u : 0u}];
            kind[0]++;
            kind[1] += t->Bytes;
        }
        std::vector<std::pair<size_t, std::string>> lines;
        for (const auto& kind : kinds)
            lines.push_back({kind.second[1], std::to_string(kind.first[0]) + "x" + std::to_string(kind.first[1]) + "f" + std::to_string(kind.first[2]) + "l" + std::to_string(kind.first[3]) +
                                                 (kind.first[4] ? "t" : "") + ":" + std::to_string(kind.second[0]) + "=" + std::to_string(kind.second[1] / 1024)});
        std::sort(lines.rbegin(), lines.rend());
        std::string text;
        for (size_t i = 0; i < lines.size() && i < 40; i++)
            text += " " + lines[i].second;
        vita::Log("the textures, size f format l levels: count=KB:");
        vita::Log(" %s", text.c_str());
    }
    texture->NoRoom = GTargetWaits = GFrame;
}

// whether video memory has room for a block and some more beside it, for shaders and vertices
bool VideoHolds(size_t bytes)
{
    GBudgetAsked = true;
    void* const block = vglAlloc(static_cast<uint32_t>(bytes + 3 * 1024 * 1024), VGL_MEM_VRAM);
    GBudgetAsked = false;
    if (block)
        vglFree(block);
    return block != nullptr;
}

// the same for vitaGL's contiguous main memory. the gpu draws there as fast as into the game's block, which the game needs itself
// (EDAY_NO_CONTIGUOUS: never)
bool ContiguousHolds(size_t bytes)
{
    static const bool off = std::getenv("EDAY_NO_CONTIGUOUS") != nullptr;
    void* const block = off ? nullptr : vglAlloc(static_cast<uint32_t>(bytes + 2 * 1024 * 1024), VGL_MEM_PHYCONT);
    if (block)
        vglFree(block);
    return block != nullptr;
}
void TellContiguous(const HostTexture* texture, size_t bytes)
{
    static int told;
    if (told++ < 24)
        vita::Log("target %ux%u in contiguous memory, %u KB", unsigned(texture->Desc.Width), unsigned(texture->Desc.Height), unsigned(bytes / 1024));
}

// video memory made free for a large target: textures move out of it
bool EmptyVideo(size_t bytes)
{
    LendTextures(bytes + 8 * 1024 * 1024, 0);
    FinishAll();
    Collect();
    if (VideoHolds(bytes))
        return true;
    vita::Log("no video memory for a target of %u KB", unsigned(bytes / 1024));
    return false;
}

// the storage of a texture the gpu draws into
void MakeTargetStorage(HostTexture* texture)
{
    texture->TargetUsed = GFrame;
    if (texture->Filled || (texture->NoRoom && GFrame - texture->NoRoom < 8))
        return;
    CENSUS_SCOPE("gpu/memory", "target storage made");
    GLint internal;
    GLenum layout, type;
    TargetGlFormat(texture->Desc.Format, &internal, &layout, &type);
    // (before the bind: the textures it drops are bound on the way out)
    // a large one in the game heap's idle memory, as the depth targets: a vita's video memory does not hold them all
    const size_t room = size_t((texture->Desc.Width + 7) & ~7u) * texture->Desc.Height * TargetTexel(texture->Desc.Format);
    void* kept = !texture->NoColour && room >= KeptLeast ? TakeKeptBlock(room) : nullptr;
    // video memory first while it has room: a vita draws into the main memory lent several times slower, and what the cpu's cache still
    // held of that came out over the picture (the menus' text)
    if (!kept && !texture->NoColour && room >= KeptLeast && (VideoHolds(room) || (room >= 2 * 1024 * 1024 && EmptyVideo(room))))
        kept = vglAlloc(static_cast<uint32_t>(room), VGL_MEM_VRAM);
    if (!kept && !texture->NoColour && room >= KeptLeast && ContiguousHolds(room)) {
        kept = vglAlloc(static_cast<uint32_t>(room), VGL_MEM_PHYCONT);
        TellContiguous(texture, room);
    }
    void* idle = kept ? kept : !texture->NoColour && room >= 1024 * 1024 ? host::LendBlock(room) : nullptr;
    if (!texture->NoColour && !idle) {
        MakeRoom(room);
        idle = SpareTarget(room);
        // the last of vitaGL's memory is for what cannot do without: shaders, vertices (a null one crashed)
        if (!idle && room >= 512 * 1024 && Probe(0x10000, room + 1024 * 1024) < room + 1024 * 1024) {
            LendTextures(~size_t(0), 0);
            FinishAll();
            Collect();
            if (Probe(0x10000, room + 1024 * 1024) < room + 1024 * 1024)
                return NoTargetRoom(texture);
        }
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    if (texture->NoColour) {
        // a texture without data, as its surface has none (vitaGL holds the two against each other)
        const uint8_t none[4] = {};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
        VglTextureHead* head = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
        vglFree(head->Data);
        head->Data = nullptr;
        texture->Filled = texture->TargetMade = true;
        texture->GivenBack = 0;
        texture->TargetUsed = GFrame;
        return;
    }
    if (idle) {
        glTexImage2D(GL_TEXTURE_2D, 0, internal, 8, 8, 0, layout, type, nullptr);
        SceGxmTexture* gxm = vglGetGxmTexture(GL_TEXTURE_2D);
        VglTextureHead* head = HeadOf(gxm);
        if (head->Data)
            vglFree(head->Data);
        sceDmacMemset(idle, 0, room);
        head->Data = idle;
        sceGxmTextureInitLinear(gxm, idle, sceGxmTextureGetFormat(gxm), texture->Desc.Width, texture->Desc.Height, 1);
        texture->WrapS = texture->WrapT = -1; // (it starts with the gxm's own)
        if (!kept) {
            texture->Lent = idle;
            texture->LentTarget = true;
        }
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, internal, static_cast<GLsizei>(texture->Desc.Width), static_cast<GLsizei>(texture->Desc.Height), 0, layout, type, nullptr);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    texture->Min = texture->Mag = GL_LINEAR;
    if (!HeadOf(vglGetGxmTexture(GL_TEXTURE_2D))->Data) {
        // enough may be free in all and not in one piece: what can leave does, and once more
        LendTextures(~size_t(0), 0);
        FinishAll();
        Collect();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture->Id);
        glTexImage2D(GL_TEXTURE_2D, 0, internal, static_cast<GLsizei>(texture->Desc.Width), static_cast<GLsizei>(texture->Desc.Height), 0, layout, type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    if (!HeadOf(vglGetGxmTexture(GL_TEXTURE_2D))->Data)
        return NoTargetRoom(texture);
    // vitaGL hands out recycled memory: a new target starts at zero, as on the mac (a target blended with its last
    // frame would keep a nan of old memory for good)
    if (!idle && !texture->NoColour)
        sceDmacMemset(HeadOf(vglGetGxmTexture(GL_TEXTURE_2D))->Data, 0, room);
    texture->Filled = true;
    texture->TargetMade = true;
    texture->GivenBack = 0;
    // (made anew counts as a use: one given back and made again by a clear alone was given back again two seconds later)
    texture->TargetUsed = GFrame;
    texture->Bytes = size_t(texture->Desc.Width) * texture->Desc.Height * TargetTexel(texture->Desc.Format);
    GTargetBytes += texture->Bytes;
    GTargets.insert(texture);
}

// the surface of a depth target that is not kept past a pass
void MakeUnkeptDepth(HostTexture* depth)
{
    sceGxmDepthStencilSurfaceInitDisabled(&depth->Surface);
    depth->Surface.backgroundDepth = 1.f;
    depth->Surface.backgroundControl = 0x300;
    depth->Unkept = true;
}

bool LendDepth()
{
    static const bool off = std::getenv("EDAY_NO_LEND") != nullptr;
    return !off;
}

// 1 with the mask bit set, and no stencil. by the dma: some of it is memory the cpu caches, whose late writes would land on the gpu's
void FillDepth(void* depth, void* stencil, size_t texels)
{
    CENSUS_SCOPE("gpu/memory", "depth memory filled by the dma");
    constexpr size_t RowBytes = 64 * 1024;
    alignas(64) static uint32_t row[RowBytes / 4];
    if (!row[0])
        std::fill_n(row, RowBytes / 4, 0xbf800000u);
    for (size_t at = 0; at < texels * 4; at += RowBytes)
        sceDmacMemcpy(static_cast<uint8_t*>(depth) + at, row, std::min(RowBytes, texels * 4 - at));
    sceDmacMemset(stencil, 0, texels);
}

// the memory and surface of a depth target
bool MakeDepth(HostTexture* depth)
{
    depth->TargetUsed = GFrame;
    // (one that found no memory is looked at again every few seconds: its passes have no depth to read until there is room)
    if (depth->Unkept && depth->NoRoom && GFrame - depth->NoRoom >= 300) {
        const size_t texels = size_t((depth->Desc.Width + 31) & ~31u) * ((depth->Desc.Height + 31) & ~31u);
        const bool room = VideoHolds(texels * 5 + 30) || ContiguousHolds(texels * 5 + 30) || BudgetHolds(texels * 4 + 15, texels + 15);
        depth->Unkept = !room;
        depth->NoRoom = room ? 0 : GFrame;
    }
    if (depth->DepthData || depth->Unkept)
        return true;
    const uint32_t width = (depth->Desc.Width + 31) & ~31u, height = (depth->Desc.Height + 31) & ~31u;
    CENSUS_SCOPE("gpu/memory", "depth targets made");
    // memory the gpu sees (vglMemalign's is not)
    const size_t whole = size_t(width) * height * 5 + 30;
    const bool video = VideoHolds(whole), contiguous = !video && ContiguousHolds(whole);
    if (contiguous)
        TellContiguous(depth, whole);
    const auto take = [contiguous](size_t bytes) {
        void* memory = TakeKeptBlock(bytes + 15);
        if (!memory && contiguous)
            memory = vglAlloc(bytes + 15, VGL_MEM_PHYCONT);
        if (!memory)
            memory = vglAlloc(bytes + 15, VGL_MEM_VRAM);
        if (!memory)
            memory = vglAlloc(bytes + 15, VGL_MEM_RAM);
        if (!memory)
            memory = vglAlloc(bytes + 15, VGL_MEM_PHYCONT);
        return memory;
    };
    const auto align = [](void* memory) { return reinterpret_cast<void*>((reinterpret_cast<uintptr_t>(memory) + 15) & ~uintptr_t(15)); };
    // (what the level geometry's memory has free, else vitaGL's)
    const bool fast = video || contiguous || BudgetHolds(size_t(width) * height * 4 + 15, size_t(width) * height + 15);
    depth->Lent = LendDepth() && !fast ? host::LendBlock(size_t(width) * height * 5 + 15) : nullptr;
    if (!depth->Lent && !fast) {
        MakeRoom(size_t(width) * height * 5);
        if (LendDepth())
            depth->Lent = SpareTarget(size_t(width) * height * 5 + 15);
    }
    void* dataBlock = depth->Lent ? depth->Lent : take(width * height * 4);
    void* stencilBlock = depth->Lent ? static_cast<uint8_t*>(depth->Lent) + width * height * 4 : dataBlock ? take(width * height) : nullptr;
    if (dataBlock && !stencilBlock) {
        vglFree(dataBlock);
        dataBlock = nullptr;
    }
    // without room, textures give way once and it is tried again (else a depth not kept past a pass)
    if (!dataBlock) {
        LendTextures(~size_t(0), 2);
        FinishAll();
        Collect();
        dataBlock = take(width * height * 4);
        stencilBlock = dataBlock ? take(width * height) : nullptr;
        if (dataBlock && !stencilBlock) {
            vglFree(dataBlock);
            dataBlock = nullptr;
        }
    }
    uint32_t* data = stencilBlock ? static_cast<uint32_t*>(align(dataBlock)) : nullptr;
    void* stencil = stencilBlock ? align(stencilBlock) : nullptr;
    depth->DepthBlocks[0] = dataBlock;
    depth->DepthBlocks[1] = stencilBlock;
    if (!data || !stencil) {
        vita::Log("no memory for a %ux%u depth target", static_cast<unsigned>(width), static_cast<unsigned>(height));
        MakeUnkeptDepth(depth);
        depth->NoRoom = GFrame ? GFrame : 1;
        return true;
    }
    // 1, with the mask bit set
    FillDepth(data, stencil, size_t(width) * height);
    sceGxmDepthStencilSurfaceInit(&depth->Surface, SCE_GXM_DEPTH_STENCIL_FORMAT_DF32M_S8, SCE_GXM_DEPTH_STENCIL_SURFACE_LINEAR, width, data, stencil);
    sceGxmDepthStencilSurfaceSetForceLoadMode(&depth->Surface, SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_ENABLED);
    sceGxmDepthStencilSurfaceSetForceStoreMode(&depth->Surface, SCE_GXM_DEPTH_STENCIL_FORCE_STORE_ENABLED);
    // as vitaGL sets its own up: depth 1, stencil 0 and the mask open
    depth->Surface.backgroundDepth = 1.f;
    depth->Surface.backgroundControl = 0x300;
    depth->DepthData = data;
    GTargetBytes += width * height * 5;
    depth->Bytes = size_t(width) * height * 5;
    GTargets.insert(depth);
    // the same memory as a texture
    const uint8_t white[4] = {255, 255, 255, 255};
    glGenTextures(1, &depth->Id);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depth->Id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    SceGxmTexture* texture = vglGetGxmTexture(GL_TEXTURE_2D);
    sceGxmTextureInitLinearStrided(texture, data, SCE_GXM_TEXTURE_FORMAT_F32M_R, depth->Desc.Width, depth->Desc.Height, width * 4);
    sceGxmTextureSetMinFilter(texture, SCE_GXM_TEXTURE_FILTER_POINT);
    sceGxmTextureSetMagFilter(texture, SCE_GXM_TEXTURE_FILTER_POINT);
    sceGxmTextureSetUAddrMode(texture, SCE_GXM_TEXTURE_ADDR_CLAMP);
    sceGxmTextureSetVAddrMode(texture, SCE_GXM_TEXTURE_ADDR_CLAMP);
    depth->Filled = true;
    GDepths.push_back(depth);
    vita::Log("depth target %ux%u", static_cast<unsigned>(depth->Desc.Width), static_cast<unsigned>(depth->Desc.Height));
    return true;
}

std::map<std::pair<const HostTexture*, const HostTexture*>, GLuint> GFramebuffers;
std::map<std::pair<uint32_t, uint32_t>, std::vector<SceGxmRenderTarget*>> GRenderTargets;

// the targets and state the last draw set, for as long as nothing else has touched them
struct SetState {
    bool Known = false, Coloured = false;
    const void *Colour = nullptr, *Depth = nullptr;
    RenderState State;
    uint32_t Look = 0; // LookOf(State), 0 for not asked
    uint32_t At = 0; // GStateAt when State was last found the draw's
} GSet;

// the projected lights' textures are read with a black border past their edges, which the gxm has only for textures that carry
// one. clamped, a lit edge would spread as far as the light goes: such a texture is read through a copy whose outermost texels are
// black, and a target (the menu's title) gets its outermost pixels cleared before it is copied (BlackenEdge)
std::set<std::pair<uint32_t, uint32_t>> GBordered; // the sizes of those targets

struct RimCopy {
    GLuint Id = 0;
    SceGxmTexture* Gxm = nullptr;
    GLuint Of = 0; // what it was made from
    uint32_t Uploads = 0, Levels = 0;
    bool Used = false; // false for one whose edge is dark already
};

// the brightest channel of a 5:6:5 colour, 0 to 63
int Brightest(uint16_t c) { return std::max({(c >> 11) * 2, c >> 5 & 63, (c & 31) * 2}); }

// the texels of mask in a block's colours made black; false when they were
bool BlackenBlock(uint8_t* block, uint32_t mask, bool fourOnly)
{
    uint16_t colours[2];
    uint32_t bits;
    std::memcpy(colours, block, 4);
    std::memcpy(&bits, block + 4, 4);
    const bool four = fourOnly || colours[0] > colours[1];
    const int a = Brightest(colours[0]), b = Brightest(colours[1]);
    const int shades[4] = {a, b, four ? (2 * a + b) / 3 : (a + b) / 2, four ? (a + 2 * b) / 3 : 0};
    bool lit = false;
    for (int t = 0; t < 16; t++)
        lit |= (mask >> t & 1) && shades[bits >> (2 * t) & 3] > 3;
    if (!lit)
        return false;
    uint32_t made = 0;
    if (!fourOnly) {
        // the kind with a middle colour and black
        static const uint32_t turned[4] = {1, 0, 2, 2};
        for (int t = 0; t < 16; t++) {
            const uint32_t k = bits >> (2 * t) & 3;
            made |= (mask >> t & 1 ? 3 : four ? turned[k] : k) << (2 * t);
        }
        if (four)
            std::swap(colours[0], colours[1]);
    } else {
        // from the brighter colour down to black
        const int top = std::max(a, b);
        if (b > a)
            colours[0] = colours[1];
        colours[1] = 0;
        for (int t = 0; t < 16; t++) {
            const int shade = mask >> t & 1 ? 0 : shades[bits >> (2 * t) & 3] * 6;
            made |= (shade >= top * 5 ? 0u : shade >= top * 3 ? 2u : shade >= top ? 3u : 1u) << (2 * t);
        }
    }
    std::memcpy(block, colours, 4);
    std::memcpy(block + 4, &made, 4);
    return true;
}

void DropRim(HostTexture* texture)
{
    if (!texture->Rim)
        return;
    if (texture->Rim->Id)
        glDeleteTextures(1, &texture->Rim->Id);
    delete texture->Rim;
    texture->Rim = nullptr;
}

// the copy to read a light's texture through, 0 when it can be read as it is
GLuint RimId(HostTexture* texture)
{
    if (!texture->Rim)
        texture->Rim = new RimCopy;
    RimCopy& rim = *texture->Rim;
    if (rim.Of == texture->Id && rim.Uploads == texture->Uploads && rim.Levels == texture->Levels)
        return rim.Used ? rim.Id : 0;
    CENSUS_SCOPE("gpu/texture", "copies with a black rim made (lights' pictures)");
    rim.Of = texture->Id;
    rim.Uploads = texture->Uploads;
    rim.Levels = texture->Levels;
    rim.Used = false;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    const SceGxmTexture from = *vglGetGxmTexture(GL_TEXTURE_2D);
    GSet.Known = false;
    const uint8_t* const data = static_cast<const uint8_t*>(sceGxmTextureGetData(&from));
    const uint32_t size = sceGxmTextureGetWidth(&from);
    const bool blocks = texture->Compressed;
    const uint32_t unit = !blocks ? 4 : texture->Desc.Format == 18 || texture->Desc.Format == 51 || texture->Desc.Format == 58 || texture->Desc.Format == 59 ? 8 : 16;
    if (!data || sceGxmTextureGetHeight(&from) != size || (size & (size - 1)) || size < 8 || (!blocks && texture->Bytes < size_t(size) * size * 4))
        return 0;
    sceGxmTransferFinish();
    std::vector<uint8_t> pixels;
    uint32_t across = size;
    if (blocks) {
        size_t bytes = 0;
        for (uint32_t i = 0; i < texture->Levels; i++)
            bytes += size_t(std::max(size >> i >> 2, 1u)) * std::max(size >> i >> 2, 1u) * unit;
        pixels.assign(data, data + bytes);
        uint8_t* level = pixels.data();
        for (uint32_t i = 0; i < texture->Levels && size >> i >= 8; i++) {
            const uint32_t n = size >> i >> 2;
            for (uint32_t y = 0; y < n; y++)
                for (uint32_t x = 0; x < n; x += y && y != n - 1 ? n - 1 : 1) {
                    uint32_t place = 0;
                    for (int b = 0; b < 10; b++)
                        place |= (y >> b & 1) << (2 * b) | (x >> b & 1) << (2 * b + 1);
                    const uint32_t mask = (x ? 0 : 0x1111u) | (y ? 0 : 0x000fu) | (x == n - 1 ? 0x8888u : 0) | (y == n - 1 ? 0xf000u : 0);
                    rim.Used |= BlackenBlock(level + size_t(place) * unit + unit - 8, mask, unit == 16);
                }
            level += size_t(n) * n * unit;
        }
    } else {
        // plain ones are one colour over a few texels (a light without a pattern): more of them, so the rim stays thin
        uint32_t colour;
        std::memcpy(&colour, data, 4);
        if (!(colour & 0x00ffffff) || texture->Levels > 1)
            return 0;
        for (uint32_t i = 0; i < size * size; i++)
            if (std::memcmp(data + i * 4, &colour, 4))
                return 0;
        across = 64;
        pixels.assign(size_t(across) * across * 4, 0);
        for (uint32_t y = 1; y < across - 1; y++)
            for (uint32_t x = 1; x < across - 1; x++)
                std::memcpy(&pixels[(size_t(y) * across + x) * 4], &colour, 4);
        rim.Used = true;
    }
    if (!rim.Used)
        return 0;
    void* block = nullptr;
    for (vglMemType type : {VGL_MEM_VRAM, VGL_MEM_RAM})
        if (!block)
            block = vglAlloc(static_cast<uint32_t>(pixels.size()), type);
    if (!block) {
        rim.Used = false;
        return 0;
    }
    std::memcpy(block, pixels.data(), pixels.size());
    if (!rim.Id) {
        static const uint8_t none[8 * 8 * 4] = {};
        glGenTextures(1, &rim.Id);
        glBindTexture(GL_TEXTURE_2D, rim.Id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
        rim.Gxm = vglGetGxmTexture(GL_TEXTURE_2D);
    }
    VglTextureHead* const head = HeadOf(rim.Gxm);
    vglLazyFree(head->Data);
    head->Data = block;
    if (blocks) {
        *rim.Gxm = from;
        sceGxmTextureSetData(rim.Gxm, block);
    } else {
        sceGxmTextureInitLinear(rim.Gxm, block, sceGxmTextureGetFormat(&from), across, across, 0);
    }
    sceGxmTextureSetUAddrMode(rim.Gxm, SCE_GXM_TEXTURE_ADDR_CLAMP);
    sceGxmTextureSetVAddrMode(rim.Gxm, SCE_GXM_TEXTURE_ADDR_CLAMP);
    sceGxmTextureSetMinFilter(rim.Gxm, SCE_GXM_TEXTURE_FILTER_LINEAR);
    sceGxmTextureSetMagFilter(rim.Gxm, SCE_GXM_TEXTURE_FILTER_LINEAR);
    static int told;
    if (told++ < 20)
        vita::Log("light texture %ux%u format %u: read with a black rim", unsigned(size), unsigned(size), unsigned(texture->Desc.Format));
    return rim.Id;
}

uint32_t GSameState;

// the gl state Prepare last gave, group by group; it holds while GSet.Known does
struct AppliedState {
    GLint View[4];
    float Range[2];
    bool Depth, DepthWrite;
    GLenum DepthFunc;
    bool Stencil;
    GLenum StencilFunc, StencilOps[3];
    GLint StencilRef;
    GLuint StencilMask, StencilWrite;
    // the console's counter clockwise faces' own stencil (gl's back faces: targets are drawn upside down)
    bool TwoSided;
    GLenum BackFunc, BackOps[3];
    GLint BackRef;
    GLuint BackMask, BackWrite;
    bool Cull;
    GLenum CullFace;
    bool Blend;
    GLenum Blends[4], Equations[2];
    uint32_t Mask;
    bool Offset;
    float OffsetFactor, OffsetUnits;
} GApplied;

// vitaGL's record of a uniform (custom_shaders.c, built without HAVE_GLSL_TEXTURE_SIZE); a location is minus its address
struct VglUniform {
    const SceGxmProgramParameter* Parameter;
    void* Fragment;
    void* Vertex;
    int Type;
    uint8_t Unit;
};

VglUniform* UniformOf(GLint location)
{
    return reinterpret_cast<VglUniform*>(uintptr_t(0u - uint32_t(location)));
}

// copies the floats of from that differ from to, bit for bit; true when any did
bool CopyChanged(void* to, const float* from, uint32_t floats)
{
    typedef uint32_t __attribute__((may_alias)) Word;
    const Word* a = reinterpret_cast<const Word*>(from);
    Word* b = static_cast<Word*>(to);
    // the first and last words that differ, four at a time
    const auto same4 = [&](uint32_t at) {
        const uint32x4_t eq = vceqq_u32(vld1q_u32(a + at), vld1q_u32(b + at));
        const uint32x2_t both = vand_u32(vget_low_u32(eq), vget_high_u32(eq));
        return (vget_lane_u32(both, 0) & vget_lane_u32(both, 1)) == 0xffffffffu;
    };
    GPU_TALLY("gpu/constants", "bytes compared with the program's", floats * 4);
    uint32_t first = 0;
    while (first + 4 <= floats && same4(first))
        first += 4;
    while (first < floats && a[first] == b[first])
        first++;
    if (first == floats)
        return false;
    uint32_t end = floats;
    while (end >= first + 4 && same4(end - 4))
        end -= 4;
    while (a[end - 1] == b[end - 1])
        end--;
    std::memcpy(b + first, a + first, (end - first) * 4);
    GPU_TALLY("gpu/constants", "bytes written to the program's", (end - first) * 4);
    return true;
}

// floats written straight into the program's own uniform memory where they differ (glUniform*fv copies all and checks
// nothing): a run of float4 registers, or one to four floats of a single uniform. location must not be -1.
void SendFloats(GLint location, const float* from, uint32_t floats)
{
    VglUniform* u = UniformOf(location);
    if (u->Vertex && CopyChanged(u->Vertex, from, floats))
        dirty_shader_vert_unifs = GL_TRUE;
    if (u->Fragment && CopyChanged(u->Fragment, from, floats))
        dirty_shader_frag_unifs = GL_TRUE;
}

// the same for float4 registers picked out of all by a map
bool CopyPicked(void* to, const float* all, const std::vector<uint16_t>& map, const ConstantStamps* stamps, uint32_t sent)
{
    uint32_t* out = static_cast<uint32_t*>(to);
    bool any = false;
    GPU_TALLY("gpu/constants", "registers of packed programs gone through", map.size());
    for (const uint16_t reg : map) {
        if (stamps && stamps->Blocks[reg / 16] <= sent) {
            out += 4;
            continue;
        }
        const uint32x4_t value = vreinterpretq_u32_f32(vld1q_f32(all + reg * 4));
        const uint32x4_t other = veorq_u32(value, vld1q_u32(out));
        const uint32x2_t bits = vorr_u32(vget_low_u32(other), vget_high_u32(other));
        if (vget_lane_u32(bits, 0) | vget_lane_u32(bits, 1)) {
            vst1q_u32(out, value);
            GPU_TALLY("gpu/constants", "bytes written to the program's", 16);
            any = true;
        }
        out += 4;
    }
    return any;
}

// the constants a program wants of a stage's registers: count from the first, or those of the map
bool CopyStage(void* to, const float* all, uint32_t count, const std::vector<uint16_t>& map, const ConstantStamps* stamps, uint32_t sent)
{
    if (!map.empty())
        return CopyPicked(to, all, map, stamps, sent);
    if (!stamps)
        return CopyChanged(to, all, count * 4);
    bool any = false;
    for (uint32_t at = 0; at < count; at += 16)
        if (stamps->Blocks[at / 16] > sent)
            any |= CopyChanged(static_cast<float*>(to) + at * 4, all + at * 4, std::min(count - at, 16u) * 4);
    return any;
}

void SendStage(GLint location, const float* all, uint32_t count, const std::vector<uint16_t>& map, int stage, uint32_t* sent)
{
    // (constants from elsewhere are compared whole, and the next of the draws' too)
    // port dev aid: EDAY_NO_STAMPS compares every register a program reads with every draw
    static const bool unstamped = std::getenv("EDAY_NO_STAMPS") != nullptr;
    const ConstantStamps* const stamps = !unstamped && GConstants[stage].Of == all ? &GConstants[stage] : nullptr;
    const uint32_t since = *sent;
    *sent = stamps ? GConstantStamp : 0;
    if (stamps && since && stamps->Last <= since)
        return;
    VglUniform* u = UniformOf(location);
    const ConstantStamps* const used = since ? stamps : nullptr;
    if (u->Vertex && CopyStage(u->Vertex, all, count, map, used, since))
        dirty_shader_vert_unifs = GL_TRUE;
    if (u->Fragment && CopyStage(u->Fragment, all, count, map, used, since))
        dirty_shader_frag_unifs = GL_TRUE;
}

// whether a location's values are 32 bit floats (what SendFloats writes); -1 counts as yes
bool IsF32(GLint location)
{
    return location == -1 || sceGxmProgramParameterGetType(UniformOf(location)->Parameter) == SCE_GXM_PARAMETER_TYPE_F32;
}

// the texture each unit holds as Prepare bound it ({2D, cube}), ~0 for not known. unit 0 is not kept: other code binds there.
GLuint GUnits[16][2] = {{~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u},
                        {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}, {~0u, ~0u}};

// a texture name deleted: vitaGL unbinds it from every unit
void ForgetUnits(GLuint id)
{
    for (auto& unit : GUnits)
        for (GLuint& held : unit)
            if (held == id)
                held = 0;
}

// binds a texture to a unit (made active) unless the unit holds it already
void BindUnit(uint32_t unit, GLenum target, GLuint id)
{
    GLuint* held = unit && unit < 16 ? &GUnits[unit][target == GL_TEXTURE_CUBE_MAP] : nullptr;
    if (held && *held == id) {
        GPU_TALLY("gpu/texture", "textures bound that were bound already", 1);
        return;
    }
    GPU_TALLY("gpu/texture", "textures bound", 1);
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(target, id);
    if (held)
        *held = id;
}

// a colour target and a depth target, either of which may be null. false when they cannot be drawn into.
// dev aid (EDAY_THREAD_TIME): the targets bound in a frame, in order, logged every 300 frames
std::string GTargetTrace;
bool GTraceTargets;

// a target about to be written: the targets that owe it get their pictures back, and it gets its own back unless the
// write covers it all (SwapCopy)
void Settle(HostTexture* texture, bool overwritten);

// a target pair bound and nothing drawn or cleared in it yet (Clear may then skip loading depth)
bool GJustBound;

void DrawTexture(HostTexture* from, const float* rect, float scale);
bool BindTargets(HostTexture* colour, HostTexture* depth);
bool NoDepthModes();
void Restore(HostTexture* texture);

// whole clears that wait for their target's next use (HostTexture::Held), so that they are the first thing of that scene and not a
// scene of their own
uint32_t GHeldCount;

// swaps, pictures given back by a copy, debts dropped by a whole clear (logged with the copies)
uint32_t GSwapCounts[3];
// what was copied back in the last 600 frames, and the target drawn before it
std::map<std::string, uint32_t> GCopiedBack;

// dev aid: EDAY_NO_HOLD clears at once, loads and stores the depth of every scene that has one
bool HoldsClears()
{
    static const bool off = std::getenv("EDAY_NO_HOLD") != nullptr;
    return !off;
}

void DropHeld(HostTexture* texture, uint32_t bits = ~0u)
{
    if (texture->Held && !(texture->Held &= ~bits))
        GHeldCount--;
}

// a target about to be read or written by other means than a draw: its waiting clear is done
void ShowHeld(HostTexture* texture)
{
    if (!texture || !texture->Held)
        return;
    GPU_TALLY("gpu/copy", "held clears that became a scene after all", 1);
    GUsedProgram = 0;
    GSet.Known = false;
    if (texture->Desc.DepthStencil)
        BindTargets(nullptr, texture);
    else
        BindTargets(texture, nullptr);
    DropHeld(texture);
}

// the same for a target about to be read as a texture. a depth is only read after a resolve, which did the clears before it: one that
// waits now came later (the foreground group's), and what the texture shows is the depth from before it. true when a scene was made
bool ShowHeldToRead(HostTexture* texture)
{
    if (!texture || !texture->Held || texture->Desc.DepthStencil)
        return false;
    ShowHeld(texture);
    return true;
}

// what the scene in hand does with the depth of its own that its targets have: not loaded until something tests it, not stored until
// something writes it. a draw that needs more begins the scene again, and those targets load and store from the start for a while
struct DepthUse {
    uint32_t LoadUntil = 0, StoreUntil = 0;
};
std::map<const void*, DepthUse> GDepthUses;
bool GOwnDepth, GDepthLoaded, GDepthStored;
// the depth last resolved in place: until a scene is begun after that, its memory is behind
const HostTexture* GDepthOwed;
uint32_t GDepthReadBreaks;

const void* GDepthScene; // the framebuffer whose scene began with the two above, null for one begun in another way

// the targets bound last, and the framebuffer they were bound with
const HostTexture *GBoundColour, *GBoundDepth;
const void* GBoundScene;

// how much of its target the scene about to begin can touch. a screen sized picture is only ever drawn, cleared, copied and read in
// the part of this frame, and the gpu loads and stores every tile of a scene's valid region whether something is drawn there or not:
// at half size three of four tiles were moved for nothing. EDAY_WHOLE_SCENES=1: whole targets. the boot's self test has the last word
SceGxmValidRegion GRegionTested = {};
bool GRegionsBad;
uint32_t GRegionScenes, GRegionWhole;
bool GBoundOwnDepth;
}
const SceGxmValidRegion* RegionOf(const SceGxmColorSurface* surface)
{
    if (GRegionTested.xMax)
        return &GRegionTested;
    static const bool off = std::getenv("EDAY_WHOLE_SCENES") != nullptr;
    if (off || GRegionsBad || !active_write_fb || active_write_fb != GBoundScene || !GBoundColour || !surface)
        return nullptr;
    const auto isPart = [](const HostTexture* t) { return t->View && t->Desc.Width == 960 && t->Desc.Height == 544; };
    if (!isPart(GBoundColour) || (GBoundOwnDepth && !isPart(GBoundDepth)) || (GViewX >= 1.f && GViewY >= 1.f)) {
        GRegionWhole++;
        return nullptr;
    }
    // (whole tiles, and the last pixel's number: the same tiles whether the end counts or not)
    static SceGxmValidRegion region;
    region.xMax = std::min((uint32_t(ViewPixels(960, GViewX)) + 31) & ~31u, 960u) - 1;
    region.yMax = std::min((uint32_t(ViewPixels(544, GViewY)) + 31) & ~31u, 544u) - 1;
    if (GRegionScenes++ % 20000 == 0)
        vita::Log("scenes kept to the part drawn: %u so far, now %ux%u of 960x544; %u others whole", unsigned(GRegionScenes), unsigned(region.xMax + 1), unsigned(region.yMax + 1), unsigned(GRegionWhole));
    return &region;
}
namespace {

void SceneDepth(bool tests, bool writes)
{
    if (!GOwnDepth)
        return;
    if (in_use_framebuffer != active_write_fb) {
        const DepthUse& use = GDepthUses[active_write_fb];
        GDepthStored = writes || GFrame < use.StoreUntil;
        GDepthLoaded = tests || GDepthStored || GFrame < use.LoadUntil;
        vglSetNextSceneDepthMode(GDepthLoaded ? GL_TRUE : GL_FALSE, GDepthStored ? GL_TRUE : GL_FALSE);
        GDepthScene = active_write_fb;
        GPU_TALLY("gpu/scene", "scenes that load their depth", GDepthLoaded);
        GPU_TALLY("gpu/scene", "scenes that load their depth and whose first draw does not test", GDepthLoaded && !tests);
        GPU_TALLY("gpu/scene", "scenes that store their depth", GDepthStored);
        GPU_TALLY("gpu/scene", "scenes that store their depth and whose first draw does not write it", GDepthStored && !writes);
#ifdef EDAY_CENSUS
        if (GDepthLoaded && GDepthStored && GBoundColour)
            port::census::Add(NamedNode("gpu/scene", "depth loaded and stored: " + std::to_string(GBoundColour->Desc.Width) + "x" +
                                  std::to_string(GBoundColour->Desc.Height) + " f" + std::to_string(GBoundColour->Desc.Format) +
                                  (writes ? ", first draw writes it" : tests ? ", first draw only tests it" : ", first draw does neither")), 1);
#endif
    } else if (GDepthScene == active_write_fb && ((tests && !GDepthLoaded) || (writes && !GDepthStored))) {
        // (its memory is as it was: a scene that does not store it has not written it)
        DepthUse& use = GDepthUses[active_write_fb];
        use.LoadUntil = GFrame + 600;
        if (writes)
            use.StoreUntil = GFrame + 600;
        dirty_framebuffer = GL_TRUE;
        GDepthScene = nullptr;
        GPU_TALLY("gpu/scene", "scenes begun again for their depth", 1);
    }
}

// the first things of a scene: the clears that waited for it, and the picture its target is owed

void BeginTargets(HostTexture* colour, HostTexture* depth, bool ownDepth)
{
    const HostTexture* const before = GBoundColour;
    GBoundColour = colour;
    GBoundDepth = depth;
    GBoundScene = active_write_fb;
    GBoundOwnDepth = ownDepth;
    GOwnDepth = ownDepth && depth->DepthData && HoldsClears() && !NoDepthModes();
    if (in_use_framebuffer != active_write_fb)
        GDepthScene = nullptr;
    const uint32_t depthBits = ownDepth ? depth->Held : 0, bits = colour->Held | depthBits;
    if (bits) {
        constexpr uint32_t Both = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
        if ((depthBits & Both) == Both && !NoDepthModes())
            vglSetNextSceneDepthMode(GL_FALSE, depth->DepthData ? GL_TRUE : GL_FALSE);
        else if (depthBits)
            SceneDepth(true, true);
        else
            SceneDepth(false, false);
        SetScissor(nullptr);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glStencilMask(0xff);
        if (colour->Held)
            glClearColor(colour->HeldColour[0], colour->HeldColour[1], colour->HeldColour[2], colour->HeldColour[3]);
        if (depthBits) {
            glClearDepthf(depth->HeldDepth);
            glClearStencil(depth->HeldStencil);
        }
        DropHeld(colour);
        if (ownDepth)
            DropHeld(depth);
        GPU_TALLY("gpu/copy", "held clears done as the first thing of a scene", 1);
        glClear(bits);
        GJustBound = false;
    }
    if (HostTexture* const from = colour->Owes) {
        from->Owed.erase(std::remove(from->Owed.begin(), from->Owed.end(), colour), from->Owed.end());
        colour->Owes = nullptr;
        GSwapCounts[1]++;
        {
            char name[96];
            std::snprintf(name, sizeof(name), "%ux%u f%u%s after %ux%u f%u%s", unsigned(colour->Desc.Width), unsigned(colour->Desc.Height), unsigned(colour->Desc.Format), colour->Screen ? " shown" : "",
                          before ? unsigned(before->Desc.Width) : 0u, before ? unsigned(before->Desc.Height) : 0u, before ? unsigned(before->Desc.Format) : 0u, before == colour ? " (itself)" : "");
            GCopiedBack[name]++;
        }
        CENSUS_SCOPE("gpu/copy", "pictures copied back after a swapped resolve");
        GPU_TALLY("gpu/copy", "pixels copied back so", size_t(colour->Desc.Width) * colour->Desc.Height);
#ifdef EDAY_CENSUS
        port::census::Add(NamedNode("gpu/copy", std::string(colour->Screen ? "copied back, the shown one: " : from->Screen ? "copied back, from the shown one: " : "copied back: ") + std::to_string(colour->Desc.Width) + "x" + std::to_string(colour->Desc.Height) + " f" + std::to_string(colour->Desc.Format)), 1);
#endif
        SceneDepth(false, false);
        glViewport(0, 0, static_cast<GLsizei>(colour->Desc.Width), static_cast<GLsizei>(colour->Desc.Height));
        const float place[4] = {0.f, 0.f, 1.f, 1.f};
        DrawTexture(from, place, colour->OwesScale);
    }
}

// dev aid: EDAY_DEPTH_KEEP loads and stores depth for every scene (vitaGL's own way), to tell a depth mode fault apart
bool NoDepthModes()
{
    static int keepState = -1;
    if (__builtin_expect(keepState < 0, 0))
        keepState = (std::getenv("EDAY_DEPTH_KEEP") != nullptr) ? 1 : 0;
    const bool keep = keepState != 0;
    return keep;
}

// (the draw gauge is in every build and runs with EDAY_GAUGE_DRAWS=1: the hardware log then names the costly draws; EDAY_CENSUS adds
// the callers and the pixels)
// every fourth gauged frame goes a few draws at a time (those of one pixel shader, eight at most), GroupsAFrame such groups a frame: what
// each costs the gpu, and the pixels that pass their depth test (a gxm visibility test). each group's gpu time holds ~0.8-1.3 ms of
// the wait itself (scene ended, stored and loaded again)
struct GaugedGroup {
    uint32_t Index = 0, Width = 0, Height = 0, Format = 0, Draws = 0, Indices = 0, Cpu = 0, Gpu = 0;
    int Pixels = -1;
    std::string What;
};
std::vector<GaugedGroup> GGroups;
bool GGaugingDraws, GGroupOpen, GGroupFresh;
uint32_t GGroupFirst, GGroupIndex, GGroupDraws;
// (a menu frame is ~160 groups: one gauged frame shows all of it)
constexpr uint32_t GroupsAFrame = 160;
const void *GGroupColour, *GGroupDepth, *GGroupPixel;
unsigned long long GGroupStart;
GLuint GGroupQuery;

void CloseGroup()
{
    if (!GGroupOpen)
        return;
    GGroupOpen = false;
    GaugedGroup& group = GGroups.back();
    if (GGroupQuery)
        glEndQuery(GL_SAMPLES_PASSED);
    const unsigned long long sent = sceKernelGetProcessTimeWide();
    glFinish();
    group.Gpu = uint32_t(sceKernelGetProcessTimeWide() - sent);
    group.Cpu = uint32_t(sent - GGroupStart);
    if (GGroupQuery)
        glGetQueryObjectiv(GGroupQuery, GL_QUERY_RESULT_NO_WAIT, &group.Pixels);
}

// before a draw: true when it begins another group, and what was drawn so far has been waited for (the state is to be set anew)
bool NextGroup(const DrawState& state)
{
    if (GGroupDraws && GGroupDraws < 8 && GGroupColour == state.Targets[0] && GGroupDepth == state.DepthTarget && GGroupPixel == state.PixelShader)
        return false;
    const bool first = !GGroupDraws && !GGroupIndex;
    GGroupIndex += first ? 0 : 1;
    GGroupDraws = 0;
    GGroupColour = state.Targets[0];
    GGroupDepth = state.DepthTarget;
    GGroupPixel = state.PixelShader;
    const bool closed = GGroupOpen;
    CloseGroup();
    const HostTexture* const depth = static_cast<const HostTexture*>(state.DepthTarget);
    // (a depth without memory does not live past a wait)
    GGroupFresh = GGroupIndex >= GGroupFirst && GGroupIndex < GGroupFirst + GroupsAFrame && !(depth && depth->Unkept);
    if (GGroupFresh && !closed)
        glFinish();
    return GGroupFresh || closed;
}

// the targets are bound: the group's line begins, or the draw is one more of it
void NoteGroup(const DrawState& state, uint32_t textures)
{
    GGroupDraws++;
    if (GGroupFresh) {
        GGroupFresh = false;
        const RenderState& r = state.State;
        const HostShader *const pixel = static_cast<const HostShader*>(state.PixelShader), *const vertex = static_cast<const HostShader*>(state.VertexShader);
        const HostTexture* const of = static_cast<const HostTexture*>(state.Targets[0] ? state.Targets[0] : state.DepthTarget);
        GaugedGroup group;
        group.Index = GGroupIndex;
        group.Width = of->Desc.Width;
        group.Height = of->Desc.Height;
        group.Format = state.Targets[0] ? of->Desc.Format : 1000;
        char text[384];
        std::snprintf(text, sizeof(text), "v%u f%u hash %016llx %016llx blend %d %u/%u z %d func %u write %d test %d mask %x stencil %d scissor %d %d,%d,%d,%d cull %u textures",
                      vertex ? unsigned(vertex->Id) : 0u, pixel ? unsigned(pixel->Id) : 0u, vertex ? (unsigned long long)vertex->Content : 0ull,
                      pixel ? (unsigned long long)pixel->Content : 0ull, int(r.AlphaBlend), unsigned(r.SrcBlend), unsigned(r.DestBlend), int(r.ZEnable), unsigned(r.ZFunc), int(r.ZWrite),
                      int(r.AlphaTest), unsigned(r.ColorWrite[0]), int(r.StencilEnable), int(r.Scissor), int(r.ScissorRect[0]), int(r.ScissorRect[1]), int(r.ScissorRect[2]),
                      int(r.ScissorRect[3]), unsigned(r.CullMode));
        group.What = text;
        for (uint32_t i = 0; i < MaxSamplers; i++)
            if (textures >> i & 1) {
                const HostTexture* texture = static_cast<const HostTexture*>(state.Textures[i]);
                texture = texture && texture->Owes ? texture->Owes : texture && texture->Alias ? texture->Alias : texture;
                std::snprintf(text, sizeof(text), " %u:%ux%u/%u%s%s", unsigned(i), texture ? unsigned(texture->Desc.Width) : 0u, texture ? unsigned(texture->Desc.Height) : 0u,
                              texture ? unsigned(texture->Desc.Format) : 0u, texture && texture->Levels < 2 ? "" : "m", texture && InMain(texture->Lent) ? " main" : "");
                group.What += text;
            }
        GGroups.push_back(group);
        GGroupOpen = true;
        // pixels each group drew, for overdraw (EDAY_GAUGE_NO_PIXELS: none)
#ifdef EDAY_CENSUS
        static const bool pixels = std::getenv("EDAY_GAUGE_NO_PIXELS") == nullptr;
#else
        // (a hardware build asks the visibility test only with EDAY_GAUGE_PIXELS: a gpu feature not proven there)
        static const bool pixels = std::getenv("EDAY_GAUGE_PIXELS") != nullptr;
#endif
        if (pixels && !GGroupQuery)
            glGenQueries(1, &GGroupQuery);
        if (GGroupQuery)
            glBeginQuery(GL_SAMPLES_PASSED, GGroupQuery);
        GGroupStart = sceKernelGetProcessTimeWide();
    }
    if (GGroupOpen) {
        GGroups.back().Draws++;
        GGroups.back().Indices += GDrawCount;
    }
}

// the gauged frame is over: its lines, and what is bound where
void EndGroups()
{
    CloseGroup();
#ifndef EDAY_CENSUS
    // a hardware build: the 20 slowest groups, slowest first, and the frame's sum
    uint64_t sum = 0;
    for (const GaugedGroup& g : GGroups)
        sum += g.Gpu;
    std::sort(GGroups.begin(), GGroups.end(), [](const GaugedGroup& a, const GaugedGroup& b) { return a.Gpu > b.Gpu; });
    vita::Log("gauged draws: %u groups, gpu %.1f ms in all; the slowest:", unsigned(GGroups.size()), sum / 1000.);
    if (GGroups.size() > 20)
        GGroups.resize(20);
#endif
    for (const GaugedGroup& g : GGroups)
        vita::Log("gauged draws %u: %ux%u f%u: %u draws %u indices, cpu %.2f gpu %.2f ms, pixels %d; %s", unsigned(g.Index), unsigned(g.Width), unsigned(g.Height), unsigned(g.Format),
                  unsigned(g.Draws), unsigned(g.Indices), g.Cpu / 1000., g.Gpu / 1000., g.Pixels, g.What.c_str());
    vita::Log("gauged draws: groups %u to %u of %u in the frame", unsigned(GGroupFirst), unsigned(GGroupFirst + GGroups.size()), unsigned(GGroupIndex + 1));
    GGroupFirst = GGroupIndex + 1 > GGroupFirst + GroupsAFrame ? GGroupFirst + GroupsAFrame : 0;
    GGroups.clear();
    GGroupIndex = GGroupDraws = 0;
}

#ifdef EDAY_CENSUS
// what comes next is another pass: counted by its target
void NotePass(const HostTexture* colour, const HostTexture* depth)
{
    const HostTexture* const of = colour ? colour : depth;
    if (!of)
        return;
    static const void *lastColour, *lastDepth;
    static std::map<std::tuple<uint32_t, uint32_t, uint32_t, bool>, CensusPass> passes;
    CensusPass& pass = passes[{of->Desc.Width, of->Desc.Height, colour ? colour->Desc.Format : 1000, depth != nullptr}];
    if (!pass.Draws) {
        char name[96];
        std::snprintf(name, sizeof(name), "%ux%u f%u%s", unsigned(of->Desc.Width), unsigned(of->Desc.Height), colour ? unsigned(colour->Desc.Format) : 1000u, depth ? "+depth" : "");
        pass.Draws = &NamedNode("gpu/pass", std::string(name) + ": draws");
        pass.Indices = &NamedNode("gpu/pass", std::string(name) + ": indices");
        pass.Binds = &NamedNode("gpu/pass", std::string(name) + ": bound");
    }
    GPassNow = &pass;
    port::census::Add(*pass.Binds, 1);
    if (colour == lastColour && depth == lastDepth)
        GPU_TALLY("gpu/target", "targets bound again with nothing between", 1);
    else
        GPU_TALLY("gpu/target", "targets bound", 1);
    lastColour = colour;
    lastDepth = depth;
}
#endif

// the pass that ends here waited for, and the next begun
void GaugePass(const HostTexture* colour, const HostTexture* depth)
{
    if (GGaugingDraws)
        return CloseGroup();
    const HostTexture* of = colour ? colour : depth;
    // (a target without memory is asked for at every draw: one line for all of them)
    if (of && !GGauged.empty() && GDraws == GGaugeDraws && GGauged.back().Width == of->Desc.Width && GGauged.back().Height == of->Desc.Height &&
        GGauged.back().Format == (colour ? colour->Desc.Format : 1000) && GGauged.back().Depth == (depth != nullptr))
        return;
    const unsigned long long sent = sceKernelGetProcessTimeWide();
    glFinish();
    const unsigned long long done = sceKernelGetProcessTimeWide();
    if (!GGauged.empty()) {
        GaugedPass& last = GGauged.back();
        last.Cpu = uint32_t(sent - GGaugeStart);
        last.Gpu = uint32_t(done - sent);
        last.Draws = GDraws - GGaugeDraws;
        last.Others = GOthers - GGaugeOthers;
        last.Indices = uint32_t(GIndicesDrawn - GGaugeIndices);
        last.Skinned = uint32_t(GSkinnedIndices - GGaugeSkinned);
    }
    GGauged.push_back({of ? of->Desc.Width : 0, of ? of->Desc.Height : 0, colour ? colour->Desc.Format : 1000, 0, depth != nullptr, 0, 0});
    GGaugeDraws = GDraws;
    GGaugeOthers = GOthers;
    GGaugeIndices = GIndicesDrawn;
    GGaugeSkinned = GSkinnedIndices;
    GGaugeStart = sceKernelGetProcessTimeWide();
}

#ifdef EDAY_CENSUS
// dev aid: EDAY_RING_WATCH=1. vita3k is told that the command ring is too small for any command, so nothing should ever write to it:
// it is filled with a pattern, and what changes it is logged
void WatchRing(const char* when)
{
    static const bool watches = std::getenv("EDAY_RING_WATCH") != nullptr;
    constexpr uint32_t Pattern = 0xc5a55a3c, Words = 128 * 1024 / 4;
    auto* const ring = static_cast<uint32_t*>(vdm_ring_buffer_addr[0]);
    if (!watches || !ring)
        return;
    static bool filled;
    static uint32_t frame, told;
    frame++;
    for (uint32_t i = 0; filled && i < Words; i++)
        if (ring[i] != Pattern && told < 64) {
            told++;
            vita::Log("RING WRITTEN %s: at +%05x: %08x %08x %08x %08x (frame %u)", when, unsigned(i * 4), unsigned(ring[i]), unsigned(ring[(i + 1) % Words]),
                      unsigned(ring[(i + 2) % Words]), unsigned(ring[(i + 3) % Words]), unsigned(frame));
            i |= 3;
        }
    std::fill(ring, ring + Words, Pattern);
    if (!filled)
        vita::Log("ring watched from %p on", static_cast<void*>(ring));
    filled = true;
}
#endif

// at a present: the gauged frame's passes logged, or the next one begun when it is time (EDAY_GAUGE_MS: the time between two, 30000,
// 0 for none: each is a frame that waits for every pass)
void GaugeFrame()
{
    static const unsigned long long pause = [] {
        const char* const text = std::getenv("EDAY_GAUGE_MS");
        return text ? std::strtoull(text, nullptr, 10) * 1000 : 30000000ull;
    }();
    if (!pause)
        return;
    static unsigned long long next = 10000000;
    {
    static uint32_t gauged;
    // (a frame gauged draw by draw is a stop of a fifth of a second that a player sees: only when asked for)
#ifdef EDAY_CENSUS
    static const bool draws = true;
#else
    static const bool draws = std::getenv("EDAY_GAUGE_DRAWS") != nullptr;
#endif
    if (GGauging && GGaugingDraws) {
        EndGroups();
        GGauging = GGaugingDraws = false;
        next = sceKernelGetProcessTimeWide() + pause;
        return;
    }
    GGaugingDraws = draws && !GGauging && sceKernelGetProcessTimeWide() > next && ++gauged % 4 == 0;
    }
    if (GGauging) {
        GaugePass(nullptr, nullptr);
        GGauging = false;
        GGauged.pop_back();
        uint32_t cpu = 0, gpu = 0, draws = 0;
        std::string line;
        for (const GaugedPass& p : GGauged) {
            cpu += p.Cpu;
            gpu += p.Gpu;
            draws += p.Draws;
            char text[160];
            std::snprintf(text, sizeof(text), " | %ux%u f%u%s %u draws %u indices (%u skinned) %u clears or copies %.1f+%.1f", unsigned(p.Width), unsigned(p.Height), unsigned(p.Format),
                          p.Depth ? "d" : "", unsigned(p.Draws), unsigned(p.Indices), unsigned(p.Skinned), unsigned(p.Others), p.Cpu / 1000., p.Gpu / 1000.);
            line += text;
            if (line.size() > 800) {
                vita::Log("gauged passes (cpu+gpu ms)%s", line.c_str());
                line.clear();
            }
        }
        if (!line.empty())
            vita::Log("gauged passes (cpu+gpu ms)%s", line.c_str());
        vita::Log("gauged frame: %u passes, %u draws, cpu %.1f ms, gpu %.1f ms waited for", unsigned(GGauged.size()), unsigned(draws), cpu / 1000., gpu / 1000.);
        GGauged.clear();
        next = sceKernelGetProcessTimeWide() + pause;
    } else if (sceKernelGetProcessTimeWide() > next) {
        CENSUS_ADD("gpu", "frames gauged: each pass waited for (always on, every 10 s)", 1);
        glFinish();
        GGauging = true;
        GGaugeDraws = GDraws;
        GGaugeOthers = GOthers;
        GGaugeIndices = GIndicesDrawn;
        GGaugeSkinned = GSkinnedIndices;
        GGaugeStart = sceKernelGetProcessTimeWide();
    }
}

bool BindTargets(HostTexture* colour, HostTexture* depth)
{
    // (the same targets once more with their scene still open is no new pass)
    if (GGauging && !(colour && depth && colour == GBoundColour && depth == GBoundDepth && in_use_framebuffer == GBoundScene && active_write_fb == GBoundScene && !dirty_framebuffer &&
                      !GGaugingDraws && GxmInScene()))
        GaugePass(colour, depth);
#ifdef EDAY_CENSUS
    NotePass(colour, depth);
#endif
    // (what it is owed itself comes when it is bound, in the same scene: BeginTargets)
    while (colour && !colour->Owed.empty())
        Restore(colour->Owed.back());
    // a pass with no depth of its own gets a spare one (often a game depth target of its size): its scenes neither load nor
    // store it (vitaGL would move a whole depth buffer each way for every colour pass)
    const bool ownDepth = depth != nullptr;
    GJustBound = true;
    if (GTraceTargets) {
        const HostTexture* of = colour ? colour : depth;
        char item[48];
        std::snprintf(item, sizeof(item), " %ux%u/%u%s", of ? unsigned(of->Desc.Width) : 0u, of ? unsigned(of->Desc.Height) : 0u, of ? unsigned(of->Desc.Format) : 0u,
                      colour ? (depth ? "" : "c") : "d");
        GTargetTrace += item;
    }
    GUsedProgram = 0;
    GSet.Known = false;
    if (depth && !MakeDepth(depth))
        return false;
    if (!colour && depth) {
        // a pass of depth alone still needs a colour surface
        // (none at all: another target of its size would be loaded and stored with it, and could not swap its storage)
        if (!depth->Colour) {
            depth->Colour = new HostTexture;
            depth->Colour->Desc = depth->Desc;
            depth->Colour->Desc.DepthStencil = false;
            depth->Colour->Desc.Format = 6;
            static const bool keep = std::getenv("EDAY_KEEP_NO_COLOUR") != nullptr;
            depth->Colour->NoColour = !keep;
            glGenTextures(1, &depth->Colour->Id);
        }
        colour = depth->Colour;
    }
    if (!colour || colour->Compressed || colour->Desc.DepthStencil || colour->Target != GL_TEXTURE_2D)
        return false;
    if (!depth) {
        // a target without depth: vitaGL would make it a depth buffer of its own, so those of one size share one
        static std::map<std::pair<uint32_t, uint32_t>, HostTexture*> spares;
        HostTexture*& spare = spares[{colour->Desc.Width, colour->Desc.Height}];
        // (one whose memory went to others, DropIdleTargets)
        if (spare && !spare->DepthData && !spare->Unkept)
            spare = nullptr;
        // a depth target of the game's does as well: without tests its contents stay
        for (auto entry = GFramebuffers.begin(); !spare && entry != GFramebuffers.end(); ++entry) {
            const HostTexture* other = entry->first.second;
            if (other && other->DepthData && other->Desc.Width == colour->Desc.Width && other->Desc.Height == colour->Desc.Height)
                spare = const_cast<HostTexture*>(other);
        }
        if (!spare) {
            spare = new HostTexture;
            spare->Desc = colour->Desc;
            spare->Desc.DepthStencil = true;
            MakeUnkeptDepth(spare);
        }
        depth = spare;
    }
    colour->TargetUsed = depth->TargetUsed = GFrame;
    GLuint& framebuffer = GFramebuffers[{colour, depth}];
    if (framebuffer) {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        if (ShowsDirect())
            SetDisplaySync(framebuffer, colour);
        GPU_TALLY("gpu/target", "bound targets in main memory", InMain(colour->Lent));
        GPU_TALLY("gpu/target", "bound depth in main memory", ownDepth && InMain(depth->Lent));
        if ((!ownDepth || depth->Unkept) && !NoDepthModes())
            vglSetNextSceneDepthMode(GL_FALSE, GL_FALSE);
        BeginTargets(colour, depth, ownDepth);
        return true;
    }
    if (colour->Filled && !colour->TargetMade && IsFloatTarget(colour->Desc.Format)) {
        // half floats the cpu filled are in an order vitaGL makes no surface for: what was drawn never arrived (the adapted
        // exposure). their storage is made again, as a target's is cleared below anyway.
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, colour->Id);
        if (sceGxmTextureGetFormat(vglGetGxmTexture(GL_TEXTURE_2D)) == SCE_GXM_TEXTURE_FORMAT_F16F16F16F16_ABGR) {
            GTextureBytes -= colour->Bytes;
            FormatBucket(colour) -= colour->Bytes;
            colour->Filled = false;
        }
    }
    // (one that was filled by the cpu first may have been lent)
    if (colour->Lent && !colour->DepthData && !colour->LentTarget)
        ReturnTexture(colour, true);
    GUnlent.erase(colour);
    MakeTargetStorage(colour);
    if (!colour->Filled) {
        GFramebuffers.erase({colour, depth});
        return false;
    }
    CENSUS_SCOPE("gpu/target", "framebuffers made");
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    if ((!ownDepth || depth->Unkept) && !NoDepthModes())
        vglSetNextSceneDepthMode(GL_FALSE, GL_FALSE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour->Id, 0);
    if (ShowsDirect())
        SetDisplaySync(framebuffer, colour);
    SetScissor(nullptr);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    VglFramebuffer* record = reinterpret_cast<VglFramebuffer*>(framebuffer);
    record->Depth = &depth->Surface;
    record->DepthState = VglDepthReady;
    if (colour->NoColour) {
        sceGxmColorSurfaceInitDisabled(&record->ColourSurface);
        record->Width = static_cast<int>(colour->Desc.Width);
        record->Height = static_cast<int>(colour->Desc.Height);
    }
    // vitaGL gives every large framebuffer a render target of its own and has 47. one only says a size, so those of a size
    // take turns with three.
    std::vector<SceGxmRenderTarget*>& shared = GRenderTargets[{colour->Desc.Width, colour->Desc.Height}];
    // dev aid: EDAY_SMALL_TARGET_TURNS=n gives small targets n render targets to take turns with (1 by default)
    static const unsigned smallTurns = std::getenv("EDAY_SMALL_TARGET_TURNS") ? unsigned(std::atoi(std::getenv("EDAY_SMALL_TARGET_TURNS"))) : 1u;
    const bool takeTurns = shared.size() >= (colour->Desc.Width * colour->Desc.Height <= 256 * 256 ? std::max(1u, smallTurns) : 3u);
    if (takeTurns) {
        static uint32_t turn;
        record->Target = shared[turn++ % shared.size()];
    } else {
        // made here, not by vitaGL at the first draw: drawn into without one, the gpu's library crashes
        record->Target = static_cast<SceGxmRenderTarget*>(get_free_render_target(static_cast<int>(colour->Desc.Width), static_cast<int>(colour->Desc.Height)));
        // (vitaGL makes those up to 128x128 with 2 scene slots: their scenes are spread over more at BeginScene)
        if (colour->Desc.Width * colour->Desc.Height <= 128 * 128)
            SpreadScenes(record->Target, colour->Desc.Width, colour->Desc.Height, 2);
    }
    if (!record->Target) {
        static int told;
        if (told++ < 20)
            vita::Log("no render target for %ux%u: not drawn into", static_cast<unsigned>(colour->Desc.Width), static_cast<unsigned>(colour->Desc.Height));
        record->Depth = nullptr;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteFramebuffers(1, &framebuffer);
        GFramebuffers.erase({colour, depth});
        return false;
    }
    // without a first clear nothing drawn into it shows
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glClearDepthf(1.f);
    glStencilMask(0xff);
    glClear(GL_COLOR_BUFFER_BIT);
    if (!takeTurns && record->Target)
        shared.push_back(record->Target);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colour->Id);
    vita::Log("target id %u: texture at %p, surface at %p, depth %u at %p, handle %p%s", static_cast<unsigned>(colour->Id), vglGetTexDataPointer(GL_TEXTURE_2D),
              sceGxmColorSurfaceGetData(&record->ColourSurface), static_cast<unsigned>(depth->Id), depth->DepthData, static_cast<void*>(record->Target), takeTurns ? " shared" : "");
    vita::Log("target %ux%u format %u, depth %d (%u)", static_cast<unsigned>(colour->Desc.Width), static_cast<unsigned>(colour->Desc.Height),
              static_cast<unsigned>(colour->Desc.Format), int(depth != nullptr), static_cast<unsigned>(GFramebuffers.size()));
    BeginTargets(colour, depth, ownDepth);
    return true;
}

bool BindTarget(HostTexture* colour)
{
    return BindTargets(colour, nullptr);
}

void SetGamma(HostTexture* texture, bool gamma);

// what a draw reads for a texture
// the frame's own pictures that stand idle give their memory back (DropLongIdleTargets). EDAY_KEEP_IDLE_TARGETS=1: they stay
bool DropsIdleTargets()
{
    static const bool on = std::getenv("EDAY_KEEP_IDLE_TARGETS") == nullptr;
    return on;
}
// a draw read a picture whose memory was given back as idle and that nothing has drawn since: what it shows is not that picture
uint32_t GReadsOfGivenBack;
void NoteReadOfGivenBack(const HostTexture* texture, const DrawState& state, uint32_t sampler)
{
    if (__builtin_expect(!texture->GivenBack, 1))
        return;
    if (GReadsOfGivenBack++ < 16)
        vita::Log("READ OF A TARGET GIVEN BACK: %ux%u f%u, given back at frame %u, read at %u by sampler %u of v%u f%u", unsigned(texture->Desc.Width), unsigned(texture->Desc.Height),
                  unsigned(texture->Desc.Format), unsigned(texture->GivenBack), unsigned(GFrame), unsigned(sampler), unsigned(uintptr_t(state.VertexShader)), unsigned(uintptr_t(state.PixelShader)));
}

// a screen sized picture read while it has no memory: given back and not drawn since, or none was found for it
void NoteReadOfNothing(const HostTexture* texture, const DrawState& state, uint32_t sampler)
{
    static uint32_t reads, toldAt;
    reads++;
    if (toldAt && GFrame - toldAt < 60)
        return;
    toldAt = GFrame ? GFrame : 1;
    vita::Log("read of a picture without memory: %ux%u f%u, given back at frame %u, no room at %u, read at %u by sampler %u of f%u, %u reads so far: white instead", unsigned(texture->Desc.Width),
              unsigned(texture->Desc.Height), unsigned(texture->Desc.Format), unsigned(texture->GivenBack), unsigned(texture->NoRoom), unsigned(GFrame), unsigned(sampler),
              unsigned(uintptr_t(state.PixelShader)), unsigned(reads));
}
GLuint WhitePicture(uint32_t unit)
{
    static GLuint white;
    if (!white) {
        const std::vector<uint8_t> ones(8 * 8 * 4, 255);
        glActiveTexture(GL_TEXTURE0 + unit);
        if (unit < 16)
            GUnits[unit][0] = GUnits[unit][1] = ~0u;
        glGenTextures(1, &white);
        glBindTexture(GL_TEXTURE_2D, white);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, ones.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    return white;
}

HostTexture* Read(HostTexture* texture)
{
    // (one whose picture was scaled as it went has to have it back first)
    if (texture && texture->Owes && texture->OwesScale != 1.f)
        Restore(texture);
    if (texture && texture->Owes)
        return texture->Owes;
    return texture && texture->Alias ? texture->Alias : texture;
}

GLenum CompareOf(uint32_t func)
{
    static const GLenum table[] = {GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS};
    return table[func & 7];
}

GLenum StencilOf(uint32_t op)
{
    static const GLenum table[] = {GL_KEEP, GL_ZERO, GL_REPLACE, GL_INCR, GL_DECR, GL_INVERT, GL_INCR_WRAP, GL_DECR_WRAP};
    return table[op & 7];
}

// a blend value. the gpu has no constant factors: xenos::ResolveConstantBlend moves those it can into the pixel shader, and
// one left here (its rgb for the colour, its a for the alpha and for 14 and 15) becomes zero or one, rounded unless 0 or 1
GLenum BlendOf(uint32_t blend, const float* factor, bool alpha)
{
    switch (blend) {
    case 12: case 13: case 14: case 15: {
        float constant = blend >= 14 || alpha ? factor[3] : (factor[0] + factor[1] + factor[2]) / 3.f;
        if (blend & 1)
            constant = 1.f - constant;
        static int told;
        if (constant > 0.002f && constant < 0.998f && told++ < 8)
            vita::Log("blend factor %g %g %g %g rounded (blend %u)", double(factor[0]), double(factor[1]), double(factor[2]), double(factor[3]), unsigned(blend));
        return constant >= 0.5f ? GL_ONE : GL_ZERO;
    }
    case 0: return GL_ZERO;
    case 4: return GL_SRC_COLOR;
    case 5: return GL_ONE_MINUS_SRC_COLOR;
    case 6: return GL_SRC_ALPHA;
    case 7: return GL_ONE_MINUS_SRC_ALPHA;
    case 8: return GL_DST_COLOR;
    case 9: return GL_ONE_MINUS_DST_COLOR;
    case 10: return GL_DST_ALPHA;
    case 11: return GL_ONE_MINUS_DST_ALPHA;
    case 16: return GL_SRC_ALPHA_SATURATE;
    default: return GL_ONE;
    }
}

GLenum BlendOpOf(uint32_t op)
{
    switch (op) {
    case 1: return GL_FUNC_SUBTRACT;
    case 2: return GL_MIN;
    case 3: return GL_MAX;
    case 4: return GL_FUNC_REVERSE_SUBTRACT;
    default: return GL_FUNC_ADD;
    }
}

GLenum PrimitiveOf(uint32_t primitive)
{
    switch (primitive) {
    case 1: return GL_POINTS;
    case 2: return GL_LINES;
    case 3: return GL_LINE_STRIP;
    case 6: return GL_TRIANGLE_STRIP;
    default: return GL_TRIANGLES;
    }
}

// the shaders the game brings as text, those of its movies and of its splash screen, in this backend's terms
std::string TextCg(bool pixel, const char* text)
{
    if (!pixel) {
        const std::string offset = std::strstr(text, "HalfPixel") ? " + vertexConstants[0].xy" : "";
        return "uniform float4 u_place;\n" + std::string(offset.empty() ? "" : "uniform float4 vertexConstants[1];\n") +
               "void main(float4 a0, float4 a13, float4 out o0 : TEXCOORD0, float4 out position : POSITION)\n"
               "{ o0 = a0; float2 at = a13.xy" + offset + " + float2(u_place.z, -u_place.w) * (0.5 * u_place.x); position = float4(at.x, at.y * u_place.y, 0.0, 1.0); }\n";
    }
    if (!std::strstr(text, "PlaneY"))
        return "uniform sampler2D t0 : TEXUNIT0;\nfloat4 main(float4 v0 : TEXCOORD0) : COLOR { return pow(tex2D(t0, v0.xy), 2.2); }\n";
    return "#define c pixelConstants\nuniform float4 c[4];\nuniform sampler2D t0 : TEXUNIT0;\nuniform sampler2D t1 : TEXUNIT1;\n"
           "uniform sampler2D t2 : TEXUNIT2;\nfloat4 main(float4 v0 : TEXCOORD0) : COLOR\n{\n"
           "    float4 k = float4(tex2D(t0, v0.xy).x, tex2D(t1, v0.xy).x, tex2D(t2, v0.xy).x, c[3].x);\n"
           "    return float4(dot(c[0], k), dot(c[1], k), dot(c[2], k), c[3].w);\n}\n";
}

// the bits of bool word i that the two shaders read (hlsl ones read none)
uint32_t ReadMask(const HostShader* vertex, const HostShader* pixel, uint32_t i)
{
    return (vertex->Hlsl ? 0u : vertex->BoolsRead[i]) | (pixel->Hlsl ? 0u : pixel->BoolsRead[i]);
}

// a draw's constant blend factors, moved into the shader where that is exact
xenos::ConstantBlend BlendFor(const DrawState& state)
{
    const auto& r = state.State;
    return xenos::ResolveConstantBlend(r.SrcBlend, r.DestBlend, r.SeparateAlpha ? r.SrcBlendAlpha : r.SrcBlend, r.SeparateAlpha ? r.DestBlendAlpha : r.DestBlend,
                                       r.BlendOp, r.SeparateAlpha ? r.BlendOpAlpha : r.BlendOp, r.BlendFactor);
}

// ---- two pairs of shaders as one (PortGfx.h MergeShaders) ----
// a mesh a light reaches is drawn twice on the console: once with its own colour, once more with the light added on top. the
// gpu here pays for every triangle it is given, so the two draws are made one: the cg texts of the two vertex shaders become two
// functions of one vertex shader, those of the two pixel shaders two functions of one pixel shader that adds their colours.
// the second pair's constants lie behind the first's (registers from SecondRegister on), its samplers take the slots the first
// leaves free, counted down from the last. each pair keeps its own interpolators: a slot of one number holds another thing in a
// light's shaders than in the mesh's own (slot 7: a tangent row there, the screen position here), so nothing is shared, and the
// second pair's move to the semantics the first leaves free. a pair that needs more than the gpu's ten stays two draws.

// whether the pack has a compiled shader of that name (no read: for the threads that record draws)
bool IsPacked(bool vertex, uint64_t name)
{
    const auto found = std::lower_bound(GPack.Entries.begin(), GPack.Entries.end(), name, [](const ShaderPack::Entry& e, uint64_t n) { return e.Name < n; });
    for (auto at = found; at != GPack.Entries.end() && at->Name == name; ++at)
        if (bool(at->Vertex) == vertex)
            return true;
    // (or in the cache's files: where the compile list puts a shader before the next pack is made)
    char path[128];
    std::snprintf(path, sizeof(path), "%s/v2/%s/%02X/%llX.gxp", ShaderCache, vertex ? "v" : "f", unsigned(name >> 56), static_cast<unsigned long long>(name));
    SceIoStat seen;
    return sceIoGetstat(path, &seen) >= 0 && seen.st_size > 16;
}

// joined shaders are put together beside the game. translating three or four pairs takes 20 to 400 ms, packed or not, which stopped
// the thread that records the frame at every light and material that met for the first time. until a set is there its lights are drawn
// in passes of their own. with the compiler open they are made on the spot, so that a run finds every text.
// EDAY_JOIN_AT_ONCE=1: on the spot here too
namespace joinwork {
std::mutex Lock;
std::deque<std::function<void()>> Jobs;
SceUID Wake = -1;
uint32_t Made, Longest;
unsigned long long Total;

bool IsBehind()
{
    static const bool behind = !vita::IsCompilerOpen() && !std::getenv("EDAY_JOIN_AT_ONCE");
    return behind;
}
int Thread(SceSize, void*)
{
    port::SetThread("joiner", port::WorkPriority + 4);
    for (;;) {
        // (a wait the kernel refuses is a look twenty times a second)
        if (sceKernelWaitSema(Wake, 1, nullptr) < 0)
            sceKernelDelayThread(50000);
        std::function<void()> job;
        size_t left;
        {
            const std::lock_guard<std::mutex> guard(Lock);
            if (Jobs.empty())
                continue;
            job = std::move(Jobs.front());
            Jobs.pop_front();
            left = Jobs.size();
        }
        const unsigned long long start = sceKernelGetProcessTimeWide();
        {
            STAGE_SCOPE("beside: joined shaders put together");
            job();
        }
        const uint32_t took = uint32_t(sceKernelGetProcessTimeWide() - start);
        Total += took;
        Longest = std::max(Longest, took);
        if (++Made % 16 == 0 || !left)
            vita::Log("joined shaders beside the game: %u sets so far, %u ms in all, the longest %u ms, %u wait", unsigned(Made), unsigned(Total / 1000), unsigned(Longest / 1000), unsigned(left));
    }
    return 0;
}
// false when there is no thread for it: the caller does it itself
bool Give(std::function<void()> job)
{
    const std::lock_guard<std::mutex> guard(Lock);
    static bool tried;
    if (!std::exchange(tried, true)) {
        Wake = sceKernelCreateSema("joiner", 0, 0, 0x7fffffff, nullptr);
        const SceUID thread = Wake >= 0 ? sceKernelCreateThread("joiner", Thread, 0x10000100, 512 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr) : -1;
        if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0) {
            vita::Log("joined shaders beside the game: no thread for it (0x%08x)", unsigned(thread));
            Wake = -1;
        }
    }
    if (Wake < 0)
        return false;
    Jobs.push_back(std::move(job));
    sceKernelSignalSema(Wake, 1);
    return true;
}
}

namespace merge {

struct Param {
    std::string Type, Name, Array, Semantic;
    bool Out = false;
};
// a translated text in its parts: the lines before main, main's parameters, and its body from the brace on
struct Parts {
    std::vector<std::string> Prelude;
    std::vector<Param> Params;
    std::string Body;
    uint32_t Constants = 0; // of "uniform float4 c[n];"
    bool Good = false;
};

bool IsWord(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

Parts Split(const std::string& text)
{
    Parts parts;
    const size_t main = text.find("void main(\n");
    if (main == std::string::npos)
        return parts;
    for (size_t at = 0; at < main;) {
        const size_t end = text.find('\n', at);
        parts.Prelude.push_back(text.substr(at, end - at));
        at = end + 1;
    }
    for (const std::string& line : parts.Prelude)
        if (line.compare(0, 17, "uniform float4 c[") == 0)
            parts.Constants = uint32_t(std::atoi(line.c_str() + 17));
    size_t at = main + 11;
    for (bool last = false; !last;) {
        const size_t end = text.find('\n', at);
        if (end == std::string::npos)
            return parts;
        std::string line = text.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && line.front() == ' ')
            line.erase(line.begin());
        if (line.empty())
            return parts;
        last = line.back() == ')';
        if (line.back() != ',' && !last)
            return parts;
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

// the interpolator slot of a semantic (XenosCg InterpolatorSemantic), -1 for another kind
int SlotOf(const std::string& semantic)
{
    if (semantic == "COLOR0")
        return 9;
    if (semantic == "TEXCOORD9")
        return 19;
    if (semantic.size() == 9 && semantic.compare(0, 8, "TEXCOORD") == 0 && semantic[8] >= '0' && semantic[8] <= '8')
        return semantic[8] - '0';
    return -1;
}

// the second pair's text with its samplers at their new slots and its constants behind the first's
std::string Moved(const std::string& text, const uint8_t* slots, uint32_t constantsBefore)
{
    std::string out;
    out.reserve(text.size() + text.size() / 8);
    for (size_t at = 0; at < text.size();) {
        const char here = text[at];
        const bool starts = IsWord(here) && (at == 0 || !IsWord(text[at - 1]));
        if (!starts) {
            out += here;
            at++;
            continue;
        }
        size_t end = at;
        while (end < text.size() && IsWord(text[end]))
            end++;
        const std::string word = text.substr(at, end - at);
        // t3, ts3, tv3 and TEXUNIT3
        size_t digits = word == "c" ? 0 : word.compare(0, 7, "TEXUNIT") == 0 ? 7 : word.compare(0, 2, "ts") == 0 || word.compare(0, 2, "tv") == 0 ? 2 : word[0] == 't' ? 1 : 0;
        bool number = digits && digits < word.size();
        for (size_t i = digits; number && i < word.size(); i++)
            number = word[i] >= '0' && word[i] <= '9';
        if (number && slots) {
            const int sampler = std::atoi(word.c_str() + digits);
            if (sampler < int(PixelSamplers) && slots[sampler] != 0xff) {
                out += word.substr(0, digits) + std::to_string(unsigned(slots[sampler]));
                at = end;
                continue;
            }
        }
        if (word == "c" && end < text.size() && text[end] == '[' && constantsBefore) {
            // c[n] is c[before + (n)]
            size_t close = end + 1;
            for (int depth = 1; close < text.size() && depth; close++)
                depth += text[close] == '[' ? 1 : text[close] == ']' ? -1 : 0;
            out += "c[" + std::to_string(constantsBefore) + " + (" + Moved(text.substr(end + 1, close - end - 2), slots, constantsBefore) + ")]";
            at = close;
            continue;
        }
        out += word;
        at = end;
    }
    return out;
}

std::string Declared(const Param& p, const std::string& name, const std::string& semantic)
{
    return "    " + p.Type + (p.Out ? " out " : " ") + name + p.Array + (semantic.empty() ? "" : " : " + semantic);
}

// the lines before main of the two texts as one: the first's, its constants made room for the second's, then what the second has more
bool JoinPreludes(const Parts& a, const Parts& b, const uint8_t* slots, const char* constantsName, std::string* out)
{
    bool declared = false;
    for (const std::string& line : a.Prelude) {
        if (line.compare(0, 17, "uniform float4 c[") == 0) {
            *out += "uniform float4 c[" + std::to_string(a.Constants + b.Constants) + "];\n";
            declared = true;
        } else {
            *out += line + "\n";
        }
    }
    if (!declared && b.Constants) {
        const std::string define = std::string("#define c ") + constantsName;
        if (std::find(a.Prelude.begin(), a.Prelude.end(), define) == a.Prelude.end())
            *out += define + "\n";
        *out += "uniform float4 c[" + std::to_string(b.Constants) + "];\n";
    }
    for (const std::string& line : b.Prelude) {
        if (line.compare(0, 17, "uniform float4 c[") == 0 || line.compare(0, 10, "#define c ") == 0)
            continue;
        const std::string moved = Moved(line, slots, 0);
        if (std::find(a.Prelude.begin(), a.Prelude.end(), moved) != a.Prelude.end())
            continue;
        // (a function or a macro the first one lacks cannot be told from one it has under another text: not joined)
        if (moved.compare(0, 8, "uniform ") != 0)
            return false;
        *out += moved + "\n";
    }
    return true;
}

// the one scene frame's curve of a pixel text (between xenos::CurveBegin and CurveEnd), taken out of its body and written for
// the joined shader's colour: there it is done once, to the sum of both halves
std::string TakeCurve(std::string* body)
{
    const size_t begin = body->find(xenos::CurveBegin);
    const size_t end = begin == std::string::npos ? begin : body->find(xenos::CurveEnd, begin);
    if (end == std::string::npos)
        return {};
    const size_t after = end + std::strlen(xenos::CurveEnd);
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

std::string Function(const char* name, const Parts& parts, const std::string& body)
{
    std::string text = std::string("void ") + name + "(\n";
    for (size_t i = 0; i < parts.Params.size(); i++)
        text += Declared(parts.Params[i], parts.Params[i].Name, parts.Params[i].Semantic) + (i + 1 < parts.Params.size() ? ",\n" : ")\n");
    return text + body;
}

// where an interpolator of the second pair lies in the joined shaders: a semantic, the first of its four numbers it takes there
// and how many. two that the vertex shader writes two numbers of each share one semantic
struct Place {
    std::string Semantic;
    int First = 0, Size = 4;
    // when it does not fit in what the semantic has left: its last Rest numbers lie at the start of this one
    std::string Next;
    int Rest = 0;
    // the first pair's vertex shader fills it for both (the same numbers of the same vertex attribute)
    bool Shared = false;
    // its first Skip numbers are read from an interpolator of the first pair and not sent again
    int Skip = 0;
};

// how many numbers of each interpolator slot a translated vertex shader writes (up to the last one written; four when it cannot
// be told). an output is copied from an export register at the end ("o5 = e2;"), which is written by parts before
std::map<int, int> WrittenSizes(const Parts& vertex)
{
    std::map<int, int> sizes;
    const std::string& body = vertex.Body;
    for (const Param& p : vertex.Params) {
        const int slot = SlotOf(p.Semantic);
        if (!p.Out || slot < 0)
            continue;
        sizes[slot] = 4;
        if (p.Type != "float4" || !p.Array.empty())
            continue;
        const std::string copy = "    " + p.Name + " = e";
        const size_t at = body.find(copy);
        if (at == std::string::npos || body.find(copy, at + 1) != std::string::npos)
            continue;
        size_t end = at + copy.size();
        while (end < body.size() && std::isdigit(static_cast<unsigned char>(body[end])))
            end++;
        if (end == at + copy.size() || end >= body.size() || body[end] != ';')
            continue;
        const std::string reg = body.substr(at + copy.size() - 1, end - (at + copy.size() - 1));
        int size = 0;
        bool known = true;
        for (size_t use = body.find(reg); use != std::string::npos && known; use = body.find(reg, use + 1)) {
            const size_t after = use + reg.size();
            if ((use && IsWord(body[use - 1])) || (after < body.size() && IsWord(body[after])))
                continue;
            // a write is the register at the start of a line, with or without a mask
            size_t start = use;
            while (start && body[start - 1] == ' ')
                start--;
            if (start && body[start - 1] != '\n')
                continue;
            if (body.compare(after, 3, " = ") == 0) {
                // (its first line gives it zeros)
                if (body.compare(after, 30, " = float4(0.0, 0.0, 0.0, 0.0);") != 0)
                    size = 4;
            } else if (after < body.size() && body[after] == '.') {
                size_t mask = after + 1;
                for (; mask < body.size() && body[mask] != ' '; mask++) {
                    const size_t which = std::string("xyzw").find(body[mask]);
                    if (which == std::string::npos)
                        known = false;
                    else
                        size = std::max(size, int(which) + 1);
                }
            } else {
                known = false;
            }
        }
        if (known && size > 0)
            sizes[slot] = size;
    }
    return sizes;
}

// the pixel shader of both, and where the second pair's interpolators went (by slot). sizes: what the second vertex shader writes
// of each slot (WrittenSizes); with more interpolators than the gpu's ten, those of fewer than four numbers are put together
const char* Why = ""; // the last refusal's reason
bool JoinPixels(const Parts& a, const Parts& b, const uint8_t* slots, const std::map<int, int>& sizes, std::string* out, std::map<int, Place>* moved)
{
    std::string text;
    Why = "lines of the second pixel text the first lacks";
    if (!JoinPreludes(a, b, slots, "pixelConstants", &text))
        return false;
    Why = "no room for the interpolators, put together or not";
    std::string bodyB = Moved(b.Body, slots, a.Constants);
    const std::string curve = TakeCurve(&bodyB);
    text += Function("mainA", a, a.Body) + Function("mainB", b, bodyB);
    std::vector<std::string> params, callA, callB;
    std::string locals;
    std::map<std::string, std::string> bySemantic;
    bool colorA = false, colorB = false;
    for (const Param& p : a.Params) {
        if (p.Out && p.Semantic == "COLOR") {
            callA.push_back("colorA");
            colorA = true;
            continue;
        }
        const std::string name = "A_" + p.Name;
        params.push_back(Declared(p, name, p.Semantic));
        callA.push_back(name);
        if (!p.Out && !p.Semantic.empty())
            bySemantic[p.Semantic] = name;
    }
    // the second pair's interpolators whose semantic the first pair has too need another place
    struct Needed {
        size_t Call, At; // its place among mainB's arguments and among main's parameters
        const Param* From;
        int Slot, Size;
    };
    std::vector<Needed> needed;
    for (const Param& p : b.Params) {
        if (p.Out) {
            if (p.Semantic == "COLOR") {
                callB.push_back("colorB");
                colorB = true;
            } else {
                locals += "    " + p.Type + " B_" + p.Name + p.Array + ";\n";
                callB.push_back("B_" + p.Name);
            }
            continue;
        }
        const int slot = SlotOf(p.Semantic);
        const auto shared = bySemantic.find(p.Semantic);
        // (only what is no interpolator is one thing for both: the window position, the face)
        if (shared != bySemantic.end() && slot < 0) {
            callB.push_back(shared->second);
            continue;
        }
        if (slot >= 0 && bySemantic.count(p.Semantic)) {
            const auto size = sizes.find(slot);
            needed.push_back({callB.size(), params.size(), &p, slot, p.Type == "float4" && p.Array.empty() && size != sizes.end() ? size->second : 4});
            callB.push_back(std::string());
            params.push_back(std::string());
            continue;
        }
        const std::string name = "B_" + p.Name;
        params.push_back(Declared(p, name, p.Semantic));
        callB.push_back(name);
        if (!p.Semantic.empty())
            bySemantic[p.Semantic] = name;
        if (slot >= 0)
            (*moved)[slot] = {p.Semantic, 0, 4, std::string(), 0, false, 0};
    }
    std::vector<std::string> open;
    for (int n = 0; n <= 9; n++)
        if (const std::string semantic = "TEXCOORD" + std::to_string(n); !bySemantic.count(semantic))
            open.push_back(semantic);
    if (needed.size() <= open.size()) {
        // room for each one whole
        for (size_t i = 0; i < needed.size(); i++) {
            const Param& p = *needed[i].From;
            const std::string name = "B_" + p.Name;
            params[needed[i].At] = Declared(p, name, open[i]);
            callB[needed[i].Call] = name;
            (*moved)[needed[i].Slot] = {open[i], 0, 4, std::string(), 0, false, 0};
        }
    } else {
        // one after the other through the open semantics, an interpolator's numbers going on into the next semantic where one
        // is full: three vectors of three numbers take nine of twelve, not three semantics
        int total = 0;
        for (const Needed& one : needed)
            total += one.Size;
        if (total > int(open.size()) * 4)
            return false;
        std::vector<bool> declared(open.size(), false);
        const auto nameOf = [](size_t bin) { return "B_p" + std::to_string(bin); };
        const auto declare = [&](size_t bin, size_t at) {
            if (declared[bin])
                return;
            declared[bin] = true;
            // (the first one to use a semantic gives it its place among the parameters; one more goes behind them)
            if (params[at].empty())
                params[at] = "    float4 " + nameOf(bin) + " : " + open[bin];
            else
                params.push_back("    float4 " + nameOf(bin) + " : " + open[bin]);
        };
        int at = 0; // numbers given out so far
        for (const Needed& one : needed) {
            const size_t bin = size_t(at / 4);
            const int first = at % 4, here = std::min(one.Size, 4 - first), rest = one.Size - here;
            declare(bin, one.At);
            std::string value = "float4(" + nameOf(bin) + "." + std::string("xyzw").substr(size_t(first), size_t(here));
            Place place = {open[bin], first, here, std::string(), 0, false, 0};
            if (rest) {
                declare(bin + 1, one.At);
                value += ", " + nameOf(bin + 1) + "." + std::string("xyzw").substr(0, size_t(rest));
                place.Next = open[bin + 1];
                place.Rest = rest;
            }
            for (int k = one.Size; k < 4; k++)
                value += ", 0.0";
            value += ")";
            callB[one.Call] = one.Size == 4 && !rest ? nameOf(bin) : value;
            (*moved)[one.Slot] = place;
            at += one.Size;
        }
        params.erase(std::remove(params.begin(), params.end(), std::string()), params.end());
    }
    if (!colorA || !colorB)
        return false;
    const auto list = [](const std::vector<std::string>& names) {
        std::string joined;
        for (size_t i = 0; i < names.size(); i++)
            joined += (i ? ", " : "") + names[i];
        return joined;
    };
    text += "void main(\n";
    for (const std::string& param : params)
        text += param + ",\n";
    text += "    float4 out outColor : COLOR)\n{\n    float4 colorA = float4(0.0, 0.0, 0.0, 0.0);\n    float4 colorB = float4(0.0, 0.0, 0.0, 0.0);\n" + locals;
    text += "    mainA(" + list(callA) + ");\n    mainB(" + list(callB) + ");\n";
    // (the light's draw wrote its own alpha over the first one's)
    text += "    outColor = float4(colorA.xyz + colorB.xyz, colorB.w);\n" + curve + "}\n";
    *out = text;
    return true;
}

// what each number of an interpolator is when a vertex text copies it straight from a vertex attribute ("a8.x"), empty for a
// number that is worked out. the form looked for: the export register written by parts, each part from a register moved as it
// is ("float4 v = max(r0.xwww, r0.xwww); e0.xy = v.xy;"), whose numbers were last set one by one from an attribute ("float4 f =
// a8; r0.x = f.x;"). numbers with the same answer are the same number, whatever interpolator they are in
std::vector<std::string> StraightFrom(const Parts& vertex, const Param& output, int size)
{
    std::vector<std::string> answer(size_t(std::max(size, 0)));
    const std::string& body = vertex.Body;
    const std::string copy = "    " + output.Name + " = e";
    const size_t at = body.find(copy);
    if (at == std::string::npos || size < 1 || size > 4)
        return answer;
    size_t end = at + copy.size();
    while (end < body.size() && std::isdigit(static_cast<unsigned char>(body[end])))
        end++;
    const std::string reg = body.substr(at + copy.size() - 1, end - (at + copy.size() - 1));
    const auto lineStart = [&](size_t in) { return in ? body.rfind('\n', in - 1) + 1 : 0; };
    const auto lineOf = [&](size_t start) { return body.substr(start, body.find('\n', start) - start); };
    std::vector<int> writes(answer.size(), 0);
    for (size_t use = body.find("        " + reg + "."); use != std::string::npos; use = body.find("        " + reg + ".", use + 1)) {
        if (lineStart(use) != use)
            continue;
        const std::string line = lineOf(use);
        const size_t maskAt = 8 + reg.size() + 1, equals = line.find(" = ");
        if (equals == std::string::npos || equals <= maskAt)
            return std::vector<std::string>(answer.size());
        const std::string mask = line.substr(maskAt, equals - maskAt);
        for (const char c : mask)
            if (const size_t which = std::string("xyzw").find(c); which < writes.size())
                writes[which]++;
        // a part written from "v" with its own mask, after a plain move
        if (line.substr(equals) != " = v." + mask + ";" || use < 2)
            continue;
        const size_t before = lineStart(use - 1);
        const std::string move = lineOf(before);
        const size_t open = move.find("float4 v = max(r"), comma = move.find(", r");
        if (open == std::string::npos || comma == std::string::npos || move.back() != ';')
            continue;
        const std::string left = move.substr(open + 15, comma - (open + 15)), right = move.substr(comma + 2, move.size() - 2 - (comma + 2));
        const size_t dot = left.find('.');
        if (left != right || dot == std::string::npos || left.size() != dot + 5)
            continue;
        const std::string from = left.substr(0, dot);
        for (const char c : mask) {
            const size_t which = std::string("xyzw").find(c);
            if (which >= answer.size())
                continue;
            // (the move's swizzle has a letter for each of v's four numbers)
            const char source = left[dot + 1 + which];
            const std::string target = "        " + from + "." + source + " = f.";
            const size_t set = body.rfind(target, before);
            if (set == std::string::npos || lineStart(set) != set)
                continue;
            // (nothing else wrote that number of the register in between)
            bool clean = true;
            for (size_t other = body.find("        " + from, set + 1); other != std::string::npos && other < before && clean; other = body.find("        " + from, other + 1)) {
                const size_t after = other + 8 + from.size();
                if (lineStart(other) != other || after >= body.size())
                    continue;
                if (body.compare(after, 3, " = ") == 0)
                    clean = false;
                else if (body[after] == '.') {
                    const size_t space = body.find(' ', after);
                    clean = body.substr(after + 1, space - after - 1).find(source) == std::string::npos;
                }
            }
            const std::string setLine = lineOf(set);
            if (!clean || setLine.size() != target.size() + 2 || setLine.back() != ';')
                continue;
            // the block's first line names the attribute
            size_t block = set;
            std::string loaded;
            for (int back = 0; back < 6 && block; back++) {
                block = lineStart(block - 1);
                const std::string head = lineOf(block);
                if (head.compare(0, 19, "        float4 f = ") == 0) {
                    loaded = head.substr(19);
                    break;
                }
                if (head == "    {")
                    break;
            }
            if (!loaded.empty() && (loaded[0] == 'a' || loaded.compare(0, 8, "float4(a") == 0))
                answer[which] = loaded + "." + setLine[target.size()];
        }
    }
    // (a number written more than once may depend on which write ran)
    for (size_t i = 0; i < answer.size(); i++)
        if (writes[i] != 1)
            answer[i].clear();
    return answer;
}

// the pixel shader of both when the second pair's interpolators do not fit beside the first's as they are: every interpolator
// of both pairs is laid out anew, their numbers one after the other from TEXCOORD0 on. Numbers: how many that takes of the
// gpu's forty (for the log of a pair that still does not fit)
int Numbers;
bool JoinPixelsAll(const Parts& a, const Parts& b, const uint8_t* slots, const std::map<int, int>& sizesA, const std::map<int, int>& sizesB,
                   const std::map<int, std::vector<std::string>>& straightA, const std::map<int, std::vector<std::string>>& straightB, std::string* out,
                   std::map<int, Place>* movedA,
                   std::map<int, Place>* movedB)
{
    std::string text;
    Why = "lines of the second pixel text the first lacks";
    if (!JoinPreludes(a, b, slots, "pixelConstants", &text))
        return false;
    Why = "no room for the interpolators, put together or not";
    std::string bodyB = Moved(b.Body, slots, a.Constants);
    const std::string curve = TakeCurve(&bodyB);
    text += Function("mainA", a, a.Body) + Function("mainB", b, bodyB);
    struct Item {
        bool Second;
        size_t Call;
        int Slot, Size;
    };
    std::vector<Item> items;
    std::vector<std::string> params, callA, callB;
    std::string locals;
    std::map<std::string, std::string> bySemantic;
    bool colorA = false, colorB = false;
    const auto sizeOf = [](const Param& p, int slot, const std::map<int, int>& sizes) {
        const auto found = sizes.find(slot);
        return p.Type == "float4" && p.Array.empty() && found != sizes.end() ? found->second : 4;
    };
    for (const Param& p : a.Params) {
        if (p.Out && p.Semantic == "COLOR") {
            callA.push_back("colorA");
            colorA = true;
            continue;
        }
        const int slot = SlotOf(p.Semantic);
        if (!p.Out && slot >= 0) {
            items.push_back({false, callA.size(), slot, sizeOf(p, slot, sizesA)});
            callA.push_back(std::string());
            continue;
        }
        const std::string name = "A_" + p.Name;
        params.push_back(Declared(p, name, p.Semantic));
        callA.push_back(name);
        if (!p.Out && !p.Semantic.empty())
            bySemantic[p.Semantic] = name;
    }
    for (const Param& p : b.Params) {
        if (p.Out) {
            if (p.Semantic == "COLOR") {
                callB.push_back("colorB");
                colorB = true;
            } else {
                locals += "    " + p.Type + " B_" + p.Name + p.Array + ";\n";
                callB.push_back("B_" + p.Name);
            }
            continue;
        }
        const int slot = SlotOf(p.Semantic);
        if (slot >= 0) {
            items.push_back({true, callB.size(), slot, sizeOf(p, slot, sizesB)});
            callB.push_back(std::string());
            continue;
        }
        if (const auto shared = bySemantic.find(p.Semantic); shared != bySemantic.end()) {
            callB.push_back(shared->second);
            continue;
        }
        const std::string name = "B_" + p.Name;
        params.push_back(Declared(p, name, p.Semantic));
        callB.push_back(name);
        if (!p.Semantic.empty())
            bySemantic[p.Semantic] = name;
    }
    if (!colorA || !colorB)
        return false;
    // the first numbers of an interpolator of the second pair that are attributes, found in that order among the numbers of one
    // of the first pair, are read from there: all of them (the interpolator is that part of the other) or only some
    std::vector<int> sameAs(items.size(), -1), sameFrom(items.size(), 0), sameCount(items.size(), 0);
    for (size_t i = 0; i < items.size(); i++) {
        const auto mine = straightB.find(items[i].Slot);
        if (!items[i].Second || mine == straightB.end() || int(mine->second.size()) != items[i].Size)
            continue;
        int known = 0;
        while (known < items[i].Size && !mine->second[size_t(known)].empty())
            known++;
        for (size_t k = 0; k < items.size() && known; k++) {
            const auto other = straightA.find(items[k].Slot);
            if (items[k].Second || other == straightA.end() || int(other->second.size()) != items[k].Size)
                continue;
            for (int from = 0; from < items[k].Size; from++) {
                int count = 0;
                while (count < known && from + count < items[k].Size && other->second[size_t(from + count)] == mine->second[size_t(count)])
                    count++;
                if (count > sameCount[i]) {
                    sameAs[i] = int(k);
                    sameFrom[i] = from;
                    sameCount[i] = count;
                }
            }
        }
    }
    Numbers = 0;
    for (size_t i = 0; i < items.size(); i++)
        Numbers += items[i].Size - sameCount[i];
    constexpr int Semantics = 10;
    if (Numbers > Semantics * 4)
        return false;
    const auto nameOf = [](int bin) { return "J_p" + std::to_string(bin); };
    for (int bin = 0; bin * 4 < Numbers; bin++)
        params.push_back("    float4 " + nameOf(bin) + " : TEXCOORD" + std::to_string(bin));
    int at = 0;
    std::vector<std::string> values(items.size());
    for (size_t index = 0; index < items.size(); index++) {
        const Item& item = items[index];
        const int skip = sameCount[index], size = item.Size - skip;
        // (the first pair's come first: the value its numbers are read from is known)
        const std::string taken = skip ? "(" + values[size_t(sameAs[index])] + ")." + std::string("xyzw").substr(size_t(sameFrom[index]), size_t(skip)) : std::string();
        if (!size) {
            std::string value = "float4(" + taken;
            for (int k = item.Size; k < 4; k++)
                value += ", 0.0";
            callB[item.Call] = value + ")";
            Place place = (*movedA)[items[size_t(sameAs[index])].Slot];
            place.Shared = true;
            (*movedB)[item.Slot] = place;
            continue;
        }
        const int bin = at / 4, first = at % 4, here = std::min(size, 4 - first), rest = size - here;
        std::string value = "float4(" + (skip ? taken + ", " : std::string()) + nameOf(bin) + "." + std::string("xyzw").substr(size_t(first), size_t(here));
        Place place = {"TEXCOORD" + std::to_string(bin), first, here, std::string(), 0, false, skip};
        if (rest) {
            value += ", " + nameOf(bin + 1) + "." + std::string("xyzw").substr(0, size_t(rest));
            place.Next = "TEXCOORD" + std::to_string(bin + 1);
            place.Rest = rest;
        }
        for (int k = item.Size; k < 4; k++)
            value += ", 0.0";
        value += ")";
        values[index] = item.Size == 4 && !rest && !skip ? nameOf(bin) : value;
        (item.Second ? callB : callA)[item.Call] = values[index];
        (*(item.Second ? movedB : movedA))[item.Slot] = place;
        at += size;
    }
    const auto list = [](const std::vector<std::string>& names) {
        std::string joined;
        for (size_t i = 0; i < names.size(); i++)
            joined += (i ? ", " : "") + names[i];
        return joined;
    };
    text += "void main(\n";
    for (const std::string& param : params)
        text += param + ",\n";
    text += "    float4 out outColor : COLOR)\n{\n    float4 colorA = float4(0.0, 0.0, 0.0, 0.0);\n    float4 colorB = float4(0.0, 0.0, 0.0, 0.0);\n" + locals;
    text += "    mainA(" + list(callA) + ");\n    mainB(" + list(callB) + ");\n";
    text += "    outColor = float4(colorA.xyz + colorB.xyz, colorB.w);\n" + curve + "}\n";
    *out = text;
    return true;
}

// straight reads (xenos StraightReads) in joined shaders: the halves are joined without their links' parameters, and these are
// put into the finished texts: half 'A' or 'B', out for the vertex shader's
void AddLinks(std::string* text, char half, const std::vector<xenos::CgLink>& links, bool out)
{
    std::string own, given, call;
    for (size_t i = 0; i < links.size(); i++) {
        const std::string name = (out ? "ol" : "sl") + std::to_string(i), outer = half + name;
        own += std::string("    float2 ") + (out ? "out " : "") + name + ",\n";
        given += std::string("    float2 ") + (out ? "out " : "") + outer + " : " + links[i].Type + ",\n";
        call += outer + ", ";
    }
    const auto after = [text](const std::string& what, const std::string& add) {
        if (const size_t at = text->find(what); at != std::string::npos)
            text->insert(at + what.size(), add);
    };
    after(std::string("void main") + half + "(\n", own);
    after("void main(\n", given);
    after(std::string("\n    main") + half + "(", call);
}
// a half without its links' parameters
Parts WithoutLinks(Parts parts)
{
    parts.Params.erase(std::remove_if(parts.Params.begin(), parts.Params.end(),
                                      [](const Param& p) { return p.Name.compare(0, 2, "sl") == 0 || p.Name.compare(0, 2, "ol") == 0; }),
                       parts.Params.end());
    return parts;
}
// the interpolators a joined pixel text leaves free
std::vector<std::string> FreeSemantics(const std::string& pixelText)
{
    const size_t main = pixelText.find("void main(\n"), end = pixelText.find('{', main);
    std::vector<std::string> free;
    for (int i = 9; i >= 0 && main != std::string::npos && end != std::string::npos; i--)
        if (const std::string name = "TEXCOORD" + std::to_string(i); pixelText.substr(main, end - main).find(": " + name) == std::string::npos)
            free.push_back(name);
    return free;
}
uint32_t Straightened, StraightLinks; // joined pairs with straight reads, and their links

// movedA: empty when the first pair's interpolators stay where they are, else where each went (JoinPixelsAll)
bool JoinVertices(const Parts& a, const Parts& b, const std::map<int, Place>& moved, std::string* out, const std::map<int, Place>& movedA = {})
{
    std::string text;
    if (!JoinPreludes(a, b, nullptr, "vertexConstants", &text))
        return false;
    text += Function("mainA", a, a.Body) + Function("mainB", b, Moved(b.Body, nullptr, a.Constants));
    std::vector<std::string> params, callA, callB, names;
    std::string locals, copies;
    struct Piece {
        int First, Size, Slot, FromFirst; // FromFirst: the first of the source's numbers it carries
        std::string From;
    };
    std::map<std::string, std::vector<Piece>> pieces;
    size_t placed = 0, placedA = 0;
    for (const Param& p : a.Params) {
        const int slot = SlotOf(p.Semantic);
        if (!movedA.empty() && p.Out && slot >= 0) {
            // (laid out anew: the first pair's interpolators are locals too, copied into the shared outputs below)
            locals += "    " + p.Type + " A_" + p.Name + p.Array + ";\n";
            callA.push_back("A_" + p.Name);
            if (const auto to = movedA.find(slot); to != movedA.end()) {
                pieces[to->second.Semantic].push_back({to->second.First, to->second.Size, slot, 0, "A_" + p.Name});
                if (to->second.Rest)
                    pieces[to->second.Next].push_back({0, to->second.Rest, slot, to->second.Size, "A_" + p.Name});
                placedA++;
            }
            continue;
        }
        params.push_back(Declared(p, p.Name, p.Semantic));
        callA.push_back(p.Name);
        names.push_back(p.Name);
    }
    if (placedA != movedA.size())
        return false;
    for (const Param& p : b.Params) {
        if (!p.Out) {
            // (attributes go by their names)
            if (std::find(names.begin(), names.end(), p.Name) == names.end()) {
                params.insert(params.begin(), Declared(p, p.Name, p.Semantic));
                names.push_back(p.Name);
            }
            callB.push_back(p.Name);
            continue;
        }
        locals += "    " + p.Type + " B_" + p.Name + p.Array + ";\n";
        callB.push_back("B_" + p.Name);
        const int slot = SlotOf(p.Semantic);
        if (slot < 0)
            continue;
        const auto to = moved.find(slot);
        // (one the second pixel shader does not read)
        if (to == moved.end())
            continue;
        placed++;
        if (to->second.Shared)
            continue;
        pieces[to->second.Semantic].push_back({to->second.First, to->second.Size, slot, to->second.Skip, "B_" + p.Name});
        if (to->second.Rest)
            pieces[to->second.Next].push_back({0, to->second.Rest, slot, to->second.Skip + to->second.Size, "B_" + p.Name});
    }
    // (every interpolator the second pixel shader was given a place for must come from here)
    if (placed != moved.size())
        return false;
    // an output for each semantic: one interpolator whole, or the parts of several one after the other
    for (auto& [semantic, parts] : pieces) {
        std::sort(parts.begin(), parts.end(), [](const Piece& x, const Piece& y) { return x.First < y.First; });
        if (movedA.empty() && parts.size() == 1 && parts[0].Size == 4 && !parts[0].FromFirst) {
            const std::string whole = "bo" + std::to_string(parts[0].Slot);
            params.push_back("    float4 out " + whole + " : " + semantic);
            copies += "    " + whole + " = " + parts[0].From + ";\n";
            continue;
        }
        const std::string name = "bo_" + semantic;
        params.push_back("    float4 out " + name + " : " + semantic);
        std::string value;
        int at = 0;
        for (const Piece& part : parts) {
            if (part.First != at)
                return false;
            value += (value.empty() ? "" : ", ") + part.From + "." + std::string("xyzw").substr(size_t(part.FromFirst), size_t(part.Size));
            at += part.Size;
        }
        for (; at < 4; at++)
            value += ", 0.0";
        copies += "    " + name + " = float4(" + value + ");\n";
    }
    const auto list = [](const std::vector<std::string>& all) {
        std::string joined;
        for (size_t i = 0; i < all.size(); i++)
            joined += (i ? ", " : "") + all[i];
        return joined;
    };
    text += "void main(\n";
    for (size_t i = 0; i < params.size(); i++)
        text += params[i] + (i + 1 < params.size() ? ",\n" : ")\n");
    text += "{\n" + locals + "    mainA(" + list(callA) + ");\n    mainB(" + list(callB) + ");\n" + copies + "}\n";
    *out = text;
    return true;
}

struct Made {
    MergedShaders Shaders;
    bool Good = false;
    // (what is above is read from then on)
    std::atomic<bool> Done{false};
};
struct Job {
    const HostShader *VertexA, *PixelA, *VertexB, *PixelB;
    xenos::CgVariant VariantA, VariantB;
    uint8_t Same[PixelSamplers];
};
std::mutex Lock;
std::unordered_map<uint64_t, Made> All;
uint32_t Joined, Refused, Missing, Packed;

}

} // namespace

// ---- a skinned vertex shader's form for vertices the cpu has skinned (PortGfx.h PreSkinnedForm) ----
Shader PreSkinnedForm(Shader vertex)
{
    static const bool off = std::getenv("EDAY_SKIN_LONG_PROGRAMS") != nullptr;
    HostShader* const from = const_cast<HostShader*>(static_cast<const HostShader*>(vertex));
    if (!from || off)
        return nullptr;
    if (from->PreSkinned)
        return vertex;
    static std::mutex lock;
    const std::lock_guard<std::mutex> guard(lock);
    if (from->TwinTried)
        return from->Twin;
    from->TwinTried = true;
    if (from->Pixel || from->Hlsl || from->Merged || !from->Valid)
        return nullptr;
    // (only a shader that reads constants by a bone's number has bones)
    if (xenos::TranslateToCg(from->Parsed, xenos::CgVariant()).Source.find("c[address + ") == std::string::npos)
        return nullptr;
    static uint32_t ids = 0x20000;
    HostShader* const form = new HostShader;
    form->Valid = true;
    form->Id = ++ids;
    form->Parsed = from->Parsed;
    form->Textures = from->Textures;
    form->Content = from->Content ^ 0x9e3779b97f4a7c15ull;
    if (from->Names)
        form->Names = std::make_unique<shaderjoin::Names>(*from->Names);
    form->PreSkinned = form->TwinTried = true;
    form->Original = from;
    {
        const std::lock_guard<std::mutex> shaders(GShadersLock);
        GShaders.push_back(form);
    }
    from->Twin = form;
    return form;
}

namespace {
xenos::CgVariant JoinVariant(const DrawState& first, const HostShader* pixel)
{
    // what a program is made for besides its shaders, as ProgramForFull takes it of a draw
    xenos::CgVariant variant;
    variant.AlphaFunc = first.State.AlphaTest ? first.State.AlphaFunc & 7 : 7;
    variant.ColorScale = first.State.ColorScale[0] != 1.f;
    if (first.State.ColorMax[0] < 65504.f) {
        variant.ColorMin = first.State.ColorMin[0];
        variant.ColorMax = first.State.ColorMax[0];
    }
    variant.ScreenSpace = !first.State.ViewportTransform;
    variant.DepthBias = first.State.DepthBias != 0.f;
    variant.ClipPlanes = variant.ScreenSpace ? 0u : first.State.ClipEnable & 0x3f;
    for (uint32_t left = pixel->Textures & 0xffff; left; left &= left - 1) {
        const int i = __builtin_ctz(left);
        if (const HostTexture* bound = static_cast<const HostTexture*>(first.Textures[i]); bound && bound->View)
            variant.ViewSamplers |= 1u << i;
    }
    if (const HostTexture* drawn = static_cast<const HostTexture*>(first.Targets[0]); drawn && drawn->View)
        variant.ViewTarget = true;
    for (uint32_t i = 0; first.Layout && i < first.Layout->Count; i++) {
        const VertexElement& element = first.Layout->Elements[i];
        const uint32_t format = element.Type & 0x3f;
        const uint64_t given = format == 0x24 ? 1 : format == 0x25 || format == 0x19 || format == 0x1f ? 2 : format == 0x39 ? 3 : 0;
        const uint32_t slot = xenos::SemanticSlot(element.Usage, element.UsageIndex);
        if (slot < xenos::SemanticSlots && !(variant.Components >> (slot * 2) & 3))
            variant.Components |= given << (slot * 2);
        if (slot < xenos::SemanticSlots && IsReversed(element))
            variant.Reversed |= 1u << slot;
        if (slot < xenos::SemanticSlots && IsSwapped(element))
            variant.Swapped |= 1u << slot;
    }
    return variant;
}
}

static void MakeMerged(const merge::Job& job, merge::Made& made);
const MergedShaders* MergeShaders(const DrawState& first, Shader secondVertex, Shader secondPixel, const Texture* secondTextures, bool* waits)
{
    const HostShader* const vertexA = static_cast<const HostShader*>(first.VertexShader);
    const HostShader* const pixelA = static_cast<const HostShader*>(first.PixelShader);
    const HostShader* const vertexB = static_cast<const HostShader*>(secondVertex);
    const HostShader* const pixelB = static_cast<const HostShader*>(secondPixel);
    if (!vertexA || !pixelA || !vertexB || !pixelB || !first.Targets[0] || first.State.AlphaBlend)
        return nullptr;
    for (const HostShader* shader : {vertexA, pixelA, vertexB, pixelB})
        if (!shader->Valid || shader->Hlsl)
            return nullptr;
    // (the same vertices: skinned by the cpu for one pair is skinned for both)
    if (vertexA->PreSkinned && !vertexB->PreSkinned)
        if (const Shader form = gpu::PreSkinnedForm(secondVertex))
            return gpu::MergeShaders(first, form, secondPixel, secondTextures, waits);
    if (vertexA->PreSkinned != vertexB->PreSkinned)
        return nullptr;
    xenos::CgVariant variantA = JoinVariant(first, pixelA);
    static const uint32_t noBools[8] = {};
    variantA.BoolValues = noBools;
    // the second pair draws the same vertices into the same target; of its own it has only what its samplers read
    xenos::CgVariant variantB = variantA;
    variantB.AlphaFunc = 7;
    variantB.ViewSamplers = 0;
    // (the one scene frame's curve is done to the sum of both, with the second text's registers: merge::TakeCurve)
    variantB.Curve = CurveFor(first, (pixelA->Textures | pixelB->Textures) & 0xffff) != xenos::CurveNone ? xenos::CurveWhole : xenos::CurveNone;
    for (uint32_t left = pixelB->Textures & 0xffff; left; left &= left - 1) {
        const int i = __builtin_ctz(left);
        if (const HostTexture* bound = static_cast<const HostTexture*>(secondTextures[i]); bound && bound->View)
            variantB.ViewSamplers |= 1u << i;
    }
    for (uint32_t i = 0; i < 8; i++)
        if (first.BoolConstants[i])
            return nullptr;

    uint64_t key = Mix(0xcbf29ce484222325ull, &vertexA, sizeof(vertexA));
    key = Mix(key, &pixelA, sizeof(pixelA));
    key = Mix(key, &vertexB, sizeof(vertexB));
    key = Mix(key, &pixelB, sizeof(pixelB));
    const uint32_t looks[] = {variantA.AlphaFunc, variantA.ColorScale, variantA.ScreenSpace, variantA.DepthBias, variantA.ClipPlanes, variantA.ViewSamplers,
                              variantA.ViewTarget, variantA.Reversed, variantA.Swapped, variantB.ViewSamplers, variantB.Curve};
    key = Mix(key, looks, sizeof(looks));
    key = Mix(key, &variantA.Components, sizeof(variantA.Components));
    key = Mix(key, &variantA.ColorMin, sizeof(float));
    key = Mix(key, &variantA.ColorMax, sizeof(float));
    // two pairs that read more than sixteen textures between them fit when some are the same texture in both: the second pair
    // then reads the first one's sampler. which ones are the same is part of what the joined shaders are made for
    uint8_t same[PixelSamplers];
    std::fill(std::begin(same), std::end(same), uint8_t(0xff));
    const uint32_t readA = pixelA->Textures & 0xffff, readB = pixelB->Textures & 0xffff;
    const bool tooMany = __builtin_popcount(readA) + __builtin_popcount(readB) > int(PixelSamplers);
    if (tooMany) {
        for (uint32_t left = readB; left; left &= left - 1) {
            const int b = __builtin_ctz(left);
            for (uint32_t own = readA; own && same[b] == 0xff; own &= own - 1)
                if (const int a = __builtin_ctz(own); secondTextures[b] && first.Textures[a] == secondTextures[b])
                    same[b] = uint8_t(a);
        }
        key = Mix(key, same, sizeof(same));
    }

    const std::lock_guard<std::mutex> guard(merge::Lock);
    const auto given = [](const merge::Made& made) {
        return made.Good && !static_cast<const HostShader*>(made.Shaders.Pixel)->Broken && !static_cast<const HostShader*>(made.Shaders.Vertex)->Broken ? &made.Shaders : nullptr;
    };
    if (const auto found = merge::All.find(key); found != merge::All.end()) {
        if (found->second.Done.load(std::memory_order_acquire))
            return given(found->second);
        *waits = true;
        return nullptr;
    }
    // (one set at a time for a draw: what it falls back to is asked for when that one cannot be made)
    if (joinwork::IsBehind() && *waits)
        return nullptr;
    // (a list that takes only what is ready is given back: the thread that writes the ring makes them)
    if (!joinwork::IsBehind() && first.List && first.List->OnlyReady) {
        first.List->Refused = true;
        return nullptr;
    }
    merge::Job job = {vertexA, pixelA, vertexB, pixelB, variantA, variantB, {}};
    std::copy(std::begin(same), std::end(same), job.Same);
    merge::Made& made = merge::All[key];
    if (joinwork::IsBehind() && joinwork::Give([job, &made] { MakeMerged(job, made); })) {
        *waits = true;
        return nullptr;
    }
    MakeMerged(job, made);
    return given(made);
}

static void MakeMergedTexts(const merge::Job& job, merge::Made& made)
{
    const HostShader *const vertexA = job.VertexA, *const pixelA = job.PixelA, *const vertexB = job.VertexB, *const pixelB = job.PixelB;
    const xenos::CgVariant &variantA = job.VariantA, &variantB = job.VariantB;
    const uint8_t* const same = job.Same;
    std::fill(std::begin(made.Shaders.Slots), std::end(made.Shaders.Slots), uint8_t(0xff));

    const xenos::CgResult pixelTextA = xenos::TranslateToCg(pixelA->Parsed, variantA);
    const xenos::CgResult pixelTextB = xenos::TranslateToCg(pixelB->Parsed, variantB);
    const auto refuse = [&](const char* why) {
        if (merge::Refused++ < 24)
            vita::Log("light in the first draw: v%u f%u with v%u f%u not joined: %s", unsigned(vertexA->Id), unsigned(pixelA->Id), unsigned(vertexB->Id), unsigned(pixelB->Id), why);
    };
    if (pixelTextA.Unsupported || pixelTextB.Unsupported || !pixelTextA.Links.empty() || !pixelTextB.Links.empty() || !pixelTextA.Borrowed.empty() ||
        !pixelTextB.Borrowed.empty())
        return refuse("a pixel shader of another kind");
    // the second pair's samplers go into the slots the first leaves free, from the last one down
    uint32_t taken = pixelTextA.Textures & 0xffff;
    uint32_t sizes = pixelTextA.Sizes;
    for (uint32_t left = pixelTextB.Textures & 0xffff; left; left &= left - 1) {
        const uint32_t sampler = uint32_t(__builtin_ctz(left));
        int slot = int(PixelSamplers) - 1;
        if (same[sampler] != 0xff && (pixelTextA.Textures >> same[sampler] & 1)) {
            slot = same[sampler];
        } else {
            while (slot >= 0 && (taken >> slot & 1))
                slot--;
        }
        if (slot < 0)
            return refuse("more than sixteen samplers");
        taken |= 1u << slot;
        made.Shaders.Slots[sampler] = uint8_t(slot);
        if (pixelTextB.Sizes >> sampler & 1)
            sizes |= 1u << slot;
    }
    xenos::CgVariant vertexVariantA = variantA, vertexVariantB = variantB;
    vertexVariantA.Interpolators = pixelTextA.Interpolators;
    vertexVariantB.Interpolators = pixelTextB.Interpolators;
    static const std::vector<xenos::CgLink> noLinks;
    static const std::vector<uint16_t> noneBorrowed;
    vertexVariantA.Links = vertexVariantB.Links = &noLinks;
    vertexVariantA.Borrowed = vertexVariantB.Borrowed = &noneBorrowed;
    vertexVariantA.PreSkinned = vertexA->PreSkinned;
    vertexVariantB.PreSkinned = vertexB->PreSkinned;
    const xenos::CgResult vertexTextA = xenos::TranslateToCg(vertexA->Parsed, vertexVariantA);
    const xenos::CgResult vertexTextB = xenos::TranslateToCg(vertexB->Parsed, vertexVariantB);
    if (vertexTextA.Unsupported || vertexTextB.Unsupported || (vertexTextA.Textures | vertexTextB.Textures))
        return refuse("a vertex shader of another kind");
    const merge::Parts pa = merge::Split(pixelTextA.Source), pb = merge::Split(pixelTextB.Source);
    const merge::Parts va = merge::Split(vertexTextA.Source), vb = merge::Split(vertexTextB.Source);
    if (!pa.Good || !pb.Good || !va.Good || !vb.Good)
        return refuse("a text of another form");
    if (pa.Constants != pixelTextA.Constants || pb.Constants != pixelTextB.Constants || va.Constants != vertexTextA.Constants || vb.Constants != vertexTextB.Constants)
        return refuse("constants counted otherwise");
    std::string pixelText, vertexText;
    std::map<int, merge::Place> moved, movedA;
    if (!merge::JoinPixels(pa, pb, made.Shaders.Slots, merge::WrittenSizes(vb), &pixelText, &moved)) {
        // (no room beside the first pair's as they are: both pairs' laid out anew)
        moved.clear();
        const std::map<int, int> sizesA = merge::WrittenSizes(va), sizesB = merge::WrittenSizes(vb);
        const auto straight = [](const merge::Parts& vertex, const std::map<int, int>& sizes) {
            std::map<int, std::vector<std::string>> all;
            for (const merge::Param& p : vertex.Params)
                if (const int slot = merge::SlotOf(p.Semantic); p.Out && slot >= 0 && p.Type == "float4" && p.Array.empty())
                    if (const auto size = sizes.find(slot); size != sizes.end())
                        all[slot] = merge::StraightFrom(vertex, p, size->second);
            return all;
        };
        static const bool noRepack = std::getenv("EDAY_JOIN_NO_REPACK") != nullptr;
        if (noRepack || std::strcmp(merge::Why, "no room for the interpolators, put together or not") != 0 ||
            !merge::JoinPixelsAll(pa, pb, made.Shaders.Slots, sizesA, sizesB, straight(va, sizesA), straight(vb, sizesB), &pixelText, &movedA, &moved)) {
            if (merge::Refused < 24)
                vita::Log("light in the first draw: the pair below needs %d numbers of the interpolators' 40", merge::Numbers);
            // (what each half's interpolators are, for the first pairs: slot, numbers written, and the attribute a number is)
            if (merge::Refused < 4)
                for (const auto* half : {&va, &vb}) {
                    const std::map<int, int>& sizes = half == &va ? sizesA : sizesB;
                    const auto all = straight(*half, sizes);
                    std::string line;
                    for (const auto& [slot, size] : sizes) {
                        line += " o" + std::to_string(slot) + ":" + std::to_string(size);
                        if (const auto found = all.find(slot); found != all.end())
                            for (const std::string& from : found->second)
                                line += from.empty() ? " -" : " " + from;
                        line += ";";
                    }
                    vita::Log("light in the first draw:   the %s half writes%s", half == &va ? "first" : "second", line.c_str());
                }
            return refuse(merge::Why);
        }
    }
    for (const auto& [slot, place] : moved)
        if (place.Size < 4 || place.First || place.Rest || !movedA.empty()) {
            if (merge::Packed++ < 24)
                vita::Log("light in the first draw: v%u f%u with v%u f%u fits with its interpolators laid out anew", unsigned(vertexA->Id), unsigned(pixelA->Id),
                          unsigned(vertexB->Id), unsigned(pixelB->Id));
            break;
        }
    if (!merge::JoinVertices(va, vb, moved, &vertexText, movedA))
        return refuse("the vertex shaders do not fit");
    // interpolators left over go to texture coordinates the pixel shaders only scale (EDAY_STRAIGHT_READS, see ProgramForOne):
    // the same halves translated with them, joined with the same layout, and the links put into the texts
    static const bool straightReads = FrameForm("straight", "EDAY_STRAIGHT_READS");
    if (const std::vector<std::string> free = straightReads ? merge::FreeSemantics(pixelText) : std::vector<std::string>(); !free.empty()) {
        xenos::CgVariant straightA = variantA, straightB = variantB;
        straightA.StraightReads = straightB.StraightReads = true;
        straightA.LendsRegisters = straightB.LendsRegisters = false;
        straightA.MostLinks = uint32_t(free.size());
        const xenos::CgResult pixA = xenos::TranslateToCg(pixelA->Parsed, straightA);
        straightB.MostLinks = uint32_t(free.size() - pixA.Links.size());
        const xenos::CgResult pixB = xenos::TranslateToCg(pixelB->Parsed, straightB);
        std::vector<xenos::CgLink> linksA = pixA.Links, linksB = pixB.Links;
        size_t next = 0;
        for (std::vector<xenos::CgLink>* links : {&linksA, &linksB})
            for (xenos::CgLink& link : *links)
                link.Type = free[next++];
        if (next && pixA.Constants == pixelTextA.Constants && pixB.Constants == pixelTextB.Constants && pixA.ConstantMap == pixelTextA.ConstantMap &&
            pixB.ConstantMap == pixelTextB.ConstantMap) {
            xenos::CgVariant withA = vertexVariantA, withB = vertexVariantB;
            withA.Links = &linksA;
            withB.Links = &linksB;
            const xenos::CgResult verA = xenos::TranslateToCg(vertexA->Parsed, withA), verB = xenos::TranslateToCg(vertexB->Parsed, withB);
            const merge::Parts pa2 = merge::WithoutLinks(merge::Split(pixA.Source)), pb2 = merge::WithoutLinks(merge::Split(pixB.Source));
            const merge::Parts va2 = merge::WithoutLinks(merge::Split(verA.Source)), vb2 = merge::WithoutLinks(merge::Split(verB.Source));
            std::string pixel2, vertex2;
            std::map<int, merge::Place> moved2;
            // (only for pairs that keep the first one's interpolators where they are)
            if (movedA.empty() && pa2.Good && pb2.Good && va2.Good && vb2.Good && merge::JoinPixels(pa2, pb2, made.Shaders.Slots, merge::WrittenSizes(vb2), &pixel2, &moved2) &&
                merge::JoinVertices(va2, vb2, moved2, &vertex2) && merge::FreeSemantics(pixel2) == free) {
                merge::AddLinks(&pixel2, 'A', linksA, false);
                merge::AddLinks(&pixel2, 'B', linksB, false);
                merge::AddLinks(&vertex2, 'A', linksA, true);
                merge::AddLinks(&vertex2, 'B', linksB, true);
                pixelText = pixel2;
                vertexText = vertex2;
                merge::Straightened++;
                merge::StraightLinks += uint32_t(next);
                if (merge::Straightened % 16 == 1)
                    vita::Log("light in the first draw: %u joined pairs read %u texture coordinates straight", unsigned(merge::Straightened), unsigned(merge::StraightLinks));
            }
        }
    }

    // on the console the compiled shaders are in the pack or the draw stays two draws; the texts are kept for the next pack
    const uint64_t vertexName = VITAGL_XXH3_64bits(vertexText.data(), vertexText.size()), pixelName = VITAGL_XXH3_64bits(pixelText.data(), pixelText.size());
    if (!vita::IsCompilerOpen() && (!IsPacked(true, vertexName) || !IsPacked(false, pixelName))) {
        if (!IsPacked(true, vertexName))
            vita::KeepMissingShader(vertexText.data(), vertexText.size(), true, true);
        if (!IsPacked(false, pixelName))
            vita::KeepMissingShader(pixelText.data(), pixelText.size(), false, true);
        if (merge::Missing++ < 200)
            vita::Log("light in the first draw: the joined shaders of v%u f%u with v%u f%u are not in the package: drawn twice", unsigned(vertexA->Id), unsigned(pixelA->Id),
                      unsigned(vertexB->Id), unsigned(pixelB->Id));
        return;
    }
    const auto mapOf = [](const xenos::CgResult& result, uint32_t add) {
        std::vector<uint16_t> map;
        for (uint32_t i = 0; i < result.Constants; i++)
            map.push_back(uint16_t((result.ConstantMap.empty() ? i : result.ConstantMap[i]) + add));
        return map;
    };
    static uint32_t ids = 0x10000;
    const auto make = [&](bool pixel, const std::string& text, const xenos::CgResult& a, const xenos::CgResult& b) {
        HostShader* const shader = new HostShader;
        shader->Pixel = pixel;
        shader->Hlsl = shader->Merged = shader->Valid = true;
        shader->Id = ++ids;
        shader->Text = text;
        shader->MergedConstants = a.Constants + b.Constants;
        shader->MergedMap = mapOf(a, 0);
        const std::vector<uint16_t> second = mapOf(b, SecondRegister);
        shader->MergedMap.insert(shader->MergedMap.end(), second.begin(), second.end());
        shader->MergedAttributes = a.Attributes | b.Attributes;
        shader->Content = ContentOf(*shader);
        const std::lock_guard<std::mutex> shaders(GShadersLock);
        GShaders.push_back(shader);
        return shader;
    };
    HostShader* const vertex = make(false, vertexText, vertexTextA, vertexTextB);
    HostShader* const pixel = make(true, pixelText, pixelTextA, pixelTextB);
    pixel->Textures = taken;
    pixel->MergedSizes = sizes;
    made.Shaders.Vertex = vertex;
    made.Shaders.Pixel = pixel;
    made.Shaders.VertexRegisters = mapOf(vertexTextB, 0);
    made.Shaders.PixelRegisters = mapOf(pixelTextB, 0);
    made.Good = true;
    merge::Joined++;
    vita::Log("light in the first draw: v%u f%u with v%u f%u joined as v%u f%u (%u pairs; %u and %u registers, samplers %04x)", unsigned(vertexA->Id), unsigned(pixelA->Id),
              unsigned(vertexB->Id), unsigned(pixelB->Id), unsigned(vertex->Id), unsigned(pixel->Id), unsigned(merge::Joined), unsigned(vertex->MergedConstants),
              unsigned(pixel->MergedConstants), unsigned(taken));
}
static void MakeMerged(const merge::Job& job, merge::Made& made)
{
    MakeMergedTexts(job, made);
    made.Done.store(true, std::memory_order_release);
}

// several lights in the first draw (PortGfx.h JoinLights): the texts are put together by VitaShaderJoin
namespace manyjoin {
struct Same {
    uint8_t HalfA, HalfB;
    uint16_t A, B;
};
struct Made {
    JoinedLights Shaders;
    bool Good = false;
    // (the rest is read from then on)
    std::atomic<bool> Done{false};
    // registers that were the same when it was made and are read once: it is only right while they are
    std::vector<Same> VertexSames, PixelSames;
};
std::mutex Lock;
std::unordered_map<uint64_t, std::unique_ptr<Made>> All;
uint32_t Joined[MostJoinedLights + 1], Refused, Missing, Others;
struct Job {
    uint32_t Count, Taken;
    const HostShader *Vertices[MostJoinedLights + 1], *Pixels[MostJoinedLights + 1];
    xenos::CgVariant Variants[MostJoinedLights + 1];
    uint8_t Slots[MostJoinedLights + 1][PixelSamplers];
    // each half's registers as they were when it was asked for: vertex, then pixel, 256 each
    std::vector<float> Values;
};
}
static void MakeJoined(const manyjoin::Job& job, manyjoin::Made& made);

// what earlier joins came to: the package's records (made from the disc's shaders ahead) and those this console found besides. a
// record takes the place of translating and joining up to four pairs, hundreds of milliseconds for texts that only name two compiled
// shaders. one thread at a time is in here: the joiner, or whoever holds manyjoin::Lock. EDAY_NO_JOIN_RECORDS=1: every set from its texts
namespace joinrecords {
struct Place {
    uint32_t Key, At; // the key's low half, the record's first word
};
bool Opened;
std::vector<Place> Places;
SceUID Pack = -1, File = -1;
uint32_t Base = 0, Taken = 0, Kept = 0;
std::unordered_map<uint64_t, std::vector<uint32_t>> Own;

bool IsOff()
{
    static const bool off = std::getenv("EDAY_NO_JOIN_RECORDS") != nullptr;
    return off;
}
void Open()
{
    if (std::exchange(Opened, true))
        return;
    const uint64_t stamp = joinrecord::StampOf(xenos::TranslatorStamp());
    // the package's: the stamp, how many, their places by key, then the records
    for (const ShaderPack::File& file : GPack.Files) {
        if (std::strcmp(file.Path, "joins.rec") != 0)
            continue;
        Pack = sceIoOpen("app0:shaders.pack", SCE_O_RDONLY, 0);
        struct {
            uint64_t Stamp;
            uint32_t Count, Unused;
        } head = {};
        if (Pack < 0 || sceIoPread(Pack, &head, sizeof(head), file.Place) != int(sizeof(head)) || head.Stamp != stamp || sizeof(head) + head.Count * sizeof(Place) > file.Size) {
            vita::Log("joined shaders: THE PACK'S RECORDS ARE OF ANOTHER TRANSLATOR or cannot be read: every set is made from its texts");
            break;
        }
        Places.resize(head.Count);
        const SceSize bytes = SceSize(head.Count * sizeof(Place));
        if (sceIoPread(Pack, Places.data(), bytes, file.Place + sizeof(head)) != int(bytes))
            Places.clear();
        Base = file.Place + uint32_t(sizeof(head)) + bytes;
    }
    const std::string path = std::string(ShaderCache) + "/joins.rec";
    File = sceIoOpen(path.c_str(), SCE_O_RDWR | SCE_O_CREAT, 0777);
    size_t whole = 0;
    if (File >= 0) {
        std::vector<uint32_t> words(size_t(std::clamp<SceOff>(sceIoLseek(File, 0, SCE_SEEK_END), 0, 4 * 1024 * 1024)) / 4);
        if (words.size() >= 2 && sceIoPread(File, words.data(), SceSize(words.size() * 4), 0) == int(words.size() * 4) && std::memcmp(words.data(), &stamp, 8) == 0)
            for (whole = 2; whole + 5 <= words.size() && words[whole] == joinrecord::Mark && words[whole + 1] >= 5 && whole + words[whole + 1] <= words.size(); whole += words[whole + 1])
                Own[words[whole + 2] | uint64_t(words[whole + 3]) << 32].assign(words.begin() + whole, words.begin() + whole + words[whole + 1]);
        if (!whole) {
            sceIoClose(File);
            File = sceIoOpen(path.c_str(), SCE_O_RDWR | SCE_O_CREAT | SCE_O_TRUNC, 0777);
            if (File >= 0)
                sceIoWrite(File, &stamp, 8);
        } else {
            sceIoLseek(File, SceOff(whole) * 4, SCE_SEEK_SET);
        }
    }
    vita::Log("joined shaders: %u records in the package, %u found on this console", unsigned(Places.size()), unsigned(Own.size()));
}
bool Find(uint64_t key, joinrecord::Record& record)
{
    Open();
    if (const auto own = Own.find(key); own != Own.end())
        return joinrecord::Read(own->second.data(), own->second.size(), key, record);
    for (auto at = std::lower_bound(Places.begin(), Places.end(), uint32_t(key), [](const Place& place, uint32_t k) { return place.Key < k; }); at != Places.end() && at->Key == uint32_t(key); ++at) {
        uint32_t words[512];
        int got = sceIoPread(Pack, words, sizeof(words), SceOff(Base) + SceOff(at->At) * 4);
        if (got < 0) {
            // (a suspend takes the handle)
            sceIoClose(Pack);
            Pack = sceIoOpen("app0:shaders.pack", SCE_O_RDONLY, 0);
            got = sceIoPread(Pack, words, sizeof(words), SceOff(Base) + SceOff(at->At) * 4);
        }
        if (got > 0 && joinrecord::Read(words, size_t(got) / 4, key, record))
            return true;
    }
    return false;
}
void Keep(uint64_t key, const joinrecord::Record& record)
{
    Open();
    std::vector<uint32_t>& words = Own[key];
    if (!words.empty())
        return;
    words = joinrecord::Write(key, record);
    Kept++;
    if (File >= 0)
        latewrites::Add(File, std::string(ShaderCache) + "/joins.rec", words.data(), words.size() * 4);
}
}

const JoinedLights* JoinLights(const DrawState& first, const LightPair* lights, uint32_t count, bool* waits)
{
    const HostShader* const vertexA = static_cast<const HostShader*>(first.VertexShader);
    const HostShader* const pixelA = static_cast<const HostShader*>(first.PixelShader);
    if (!vertexA || !pixelA || !count || count > MostJoinedLights || !first.Targets[0] || first.State.AlphaBlend || !vertexA->Valid || vertexA->Hlsl || !pixelA->Valid || pixelA->Hlsl)
        return nullptr;
    const HostShader *vertices[MostJoinedLights + 1] = {vertexA}, *pixels[MostJoinedLights + 1] = {pixelA};
    for (uint32_t h = 1; h <= count; h++) {
        vertices[h] = static_cast<const HostShader*>(lights[h - 1].Vertex);
        pixels[h] = static_cast<const HostShader*>(lights[h - 1].Pixel);
        if (!vertices[h] || !pixels[h] || !vertices[h]->Valid || vertices[h]->Hlsl || !pixels[h]->Valid || pixels[h]->Hlsl)
            return nullptr;
        // (the same vertices: skinned by the cpu for one pair is skinned for all)
        if (vertexA->PreSkinned && !vertices[h]->PreSkinned)
            vertices[h] = static_cast<const HostShader*>(gpu::PreSkinnedForm(lights[h - 1].Vertex));
        if (!vertices[h] || vertices[h]->PreSkinned != vertexA->PreSkinned)
            return nullptr;
    }
    for (uint32_t i = 0; i < 8; i++)
        if (first.BoolConstants[i])
            return nullptr;
    static const uint32_t noBools[8] = {};
    xenos::CgVariant variants[MostJoinedLights + 1];
    variants[0] = JoinVariant(first, pixelA);
    variants[0].BoolValues = noBools;
    uint32_t read = pixelA->Textures;
    // each sampler's slot: the one that has its texture already, or a free one from the last down
    uint8_t slots[MostJoinedLights + 1][PixelSamplers];
    std::memset(slots, 0xff, sizeof(slots));
    uint32_t taken = pixelA->Textures & 0xffff;
    Texture inSlot[PixelSamplers] = {};
    uint32_t nameInSlot[PixelSamplers] = {};
    const auto nameOf = [](const HostShader* pixel, int sampler) { return pixel->Names ? pixel->Names->Samplers[sampler] : 0u; };
    for (uint32_t left = taken; left; left &= left - 1) {
        const int i = __builtin_ctz(left);
        slots[0][i] = uint8_t(i);
        inSlot[i] = first.Textures[i];
        nameInSlot[i] = nameOf(pixelA, i);
    }
    uint64_t key = MixWords(0xcbf29ce484222325ull, &count, sizeof(count));
    for (uint32_t h = 1; h <= count; h++) {
        xenos::CgVariant& variant = variants[h];
        variant = variants[0];
        variant.AlphaFunc = 7;
        variant.ViewSamplers = 0;
        read |= pixels[h]->Textures;
        for (uint32_t left = pixels[h]->Textures & 0xffff; left; left &= left - 1) {
            const int i = __builtin_ctz(left);
            const Texture texture = lights[h - 1].Textures[i];
            if (const HostTexture* bound = static_cast<const HostTexture*>(texture); bound && bound->View)
                variant.ViewSamplers |= 1u << i;
            int slot = -1;
            const uint32_t name = nameOf(pixels[h], i);
            // (by the name too: a texture a material has under two names must not change the text)
            for (uint32_t own = texture && name ? taken : 0; own && slot < 0; own &= own - 1)
                if (inSlot[__builtin_ctz(own)] == texture && nameInSlot[__builtin_ctz(own)] == name)
                    slot = __builtin_ctz(own);
            if (slot < 0) {
                const uint32_t open = ~taken & 0xffff;
                if (!open)
                    return nullptr;
                slot = 31 - __builtin_clz(open);
                taken |= 1u << slot;
                inSlot[slot] = texture;
                nameInSlot[slot] = name;
            }
            slots[h][i] = uint8_t(slot);
        }
    }
    // (the one scene frame's curve is done to the sum, with the last text's registers)
    if (CurveFor(first, read & 0xffff) != xenos::CurveNone)
        variants[count].Curve = xenos::CurveWhole;
    for (uint32_t h = 0; h <= count; h++) {
        const xenos::CgVariant& v = variants[h];
        key = MixWords(key, &vertices[h], sizeof(vertices[h]));
        key = MixWords(key, &pixels[h], sizeof(pixels[h]));
        const uint32_t looks[] = {v.AlphaFunc, v.ColorScale, v.ScreenSpace, v.DepthBias, v.ClipPlanes, v.ViewSamplers, v.ViewTarget, v.Reversed, v.Swapped, v.Curve};
        key = MixWords(key, looks, sizeof(looks));
    }
    key = MixWords(key, &variants[0].Components, sizeof(variants[0].Components));
    key = MixWords(key, &variants[0].ColorMin, sizeof(float));
    key = MixWords(key, &variants[0].ColorMax, sizeof(float));
    key = MixWords(key, slots, sizeof(slots));

    const auto valuesOf = [&](uint32_t half, bool pixel) {
        const float* const all = half ? (pixel ? lights[half - 1].PixelConstants : lights[half - 1].VertexConstants) : pixel ? first.PixelConstants : first.VertexConstants;
        return reinterpret_cast<const float(*)[4]>(all);
    };
    const std::lock_guard<std::mutex> guard(manyjoin::Lock);
    // (they were made for registers of one name being one. where two of those differ now the lights are drawn apart)
    const auto holds = [&](const manyjoin::Made& made) {
        const auto agree = [&](const std::vector<manyjoin::Same>& sames, bool pixel) {
            return std::all_of(sames.begin(), sames.end(), [&](const manyjoin::Same& s) { return !std::memcmp(valuesOf(s.HalfA, pixel)[s.A], valuesOf(s.HalfB, pixel)[s.B], 16); });
        };
        const bool good = agree(made.VertexSames, false) && agree(made.PixelSames, true);
        if (!good && manyjoin::Others++ < 24)
            vita::Log("lights in the first draw: v%u f%u with %u lights drawn apart, registers of one name are not the same", unsigned(vertexA->Id), unsigned(pixelA->Id), unsigned(count));
        return good;
    };
    const auto given = [&](const manyjoin::Made& made) -> const JoinedLights* {
        if (!made.Good || static_cast<const HostShader*>(made.Shaders.Pixel)->Broken || static_cast<const HostShader*>(made.Shaders.Vertex)->Broken)
            return nullptr;
        return holds(made) ? &made.Shaders : nullptr;
    };
    if (const auto found = manyjoin::All.find(key); found != manyjoin::All.end()) {
        if (found->second->Done.load(std::memory_order_acquire))
            return given(*found->second);
        *waits = true;
        return nullptr;
    }
    // (one set at a time for a draw: fewer lights are asked for when that one cannot be made)
    if (joinwork::IsBehind() && *waits)
        return nullptr;
    // (a list that takes only what is ready is given back: the thread that writes the ring makes them)
    if (!joinwork::IsBehind() && first.List && first.List->OnlyReady) {
        first.List->Refused = true;
        return nullptr;
    }
    const std::shared_ptr<manyjoin::Job> job = std::make_shared<manyjoin::Job>();
    job->Count = count;
    job->Taken = taken;
    std::copy(std::begin(vertices), std::end(vertices), job->Vertices);
    std::copy(std::begin(pixels), std::end(pixels), job->Pixels);
    std::copy(std::begin(variants), std::end(variants), job->Variants);
    std::memcpy(job->Slots, slots, sizeof(slots));
    job->Values.reserve((count + 1) * 2 * SecondRegister * 4);
    for (uint32_t h = 0; h <= count; h++)
        for (const bool pixel : {false, true})
            job->Values.insert(job->Values.end(), valuesOf(h, pixel)[0], valuesOf(h, pixel)[0] + SecondRegister * 4);
    std::unique_ptr<manyjoin::Made>& entry = manyjoin::All[key];
    entry = std::make_unique<manyjoin::Made>();
    manyjoin::Made& made = *entry;
    if (joinwork::IsBehind() && joinwork::Give([job, &made] { MakeJoined(*job, made); })) {
        *waits = true;
        return nullptr;
    }
    MakeJoined(*job, made);
    return given(made);
}

static uint64_t KeyOf(const manyjoin::Job& job)
{
    static const bool straightReads = FrameForm("straight", "EDAY_STRAIGHT_READS");
    joinrecord::Half halves[MostJoinedLights + 1];
    static_assert(MostJoinedLights + 1 <= joinrecord::MostHalves);
    for (uint32_t h = 0; h <= job.Count; h++)
        halves[h] = {job.Vertices[h]->Content, job.Pixels[h]->Content, job.Vertices[h]->Names.get(), job.Pixels[h]->Names.get(), &job.Variants[h], job.Vertices[h]->PreSkinned, job.Slots[h], joinrecord::ReadsOf(job.Vertices[h]->Parsed)};
    return joinrecord::KeyOf(halves, job.Count + 1, straightReads);
}
// the two joined shaders as a draw takes them. texts: null for a record's, which has their names only
static bool TakeJoined(const manyjoin::Job& job, manyjoin::Made& made, const joinrecord::Record& record, const std::string* const* texts)
{
    static uint32_t ids = 0x18000;
    static_assert(SecondRegister == 256 && ConstantRegisters == 512);
    HostShader* shaders[2] = {};
    std::vector<JoinedLights::Register> registers[2];
    std::vector<uint16_t> maps[2];
    for (int pixel = 0; pixel < 2; pixel++) {
        if (!joinrecord::MapOf(record.Constants[pixel], maps[pixel]))
            return false;
        for (size_t i = 0; i < maps[pixel].size(); i++)
            if (const shaderjoin::From& one = record.Constants[pixel][i]; one.Half)
                registers[pixel].push_back({uint8_t(one.Half - 1), one.Register, maps[pixel][i]});
    }
    for (int pixel = 0; pixel < 2; pixel++) {
        HostShader* const shader = shaders[pixel] = new HostShader;
        shader->Pixel = pixel != 0;
        shader->Hlsl = shader->Merged = shader->Valid = true;
        shader->Id = ++ids;
        shader->MergedConstants = uint32_t(maps[pixel].size());
        shader->MergedMap = std::move(maps[pixel]);
        shader->MergedAttributes = record.Attributes;
        if (texts)
            shader->Text = *texts[pixel];
        else
            shader->TextName = record.Texts[pixel];
        shader->Content = record.Contents[pixel];
        const std::lock_guard<std::mutex> guard(GShadersLock);
        GShaders.push_back(shader);
    }
    shaders[1]->Textures = job.Taken;
    shaders[1]->MergedSizes = record.Sizes;
    made.Shaders.Vertex = shaders[0];
    made.Shaders.Pixel = shaders[1];
    made.Shaders.VertexRegisters = std::move(registers[0]);
    made.Shaders.PixelRegisters = std::move(registers[1]);
    for (uint32_t h = 1; h <= job.Count; h++)
        std::copy_n(job.Slots[h], 16, made.Shaders.Slots[h - 1]);
    for (const shaderjoin::Same& s : record.Sames)
        (s.Pixel ? made.PixelSames : made.VertexSames).push_back({s.A.Half, s.B.Half, s.A.Register, s.B.Register});
    made.Good = true;
    return true;
}

static void MakeJoinedTexts(const manyjoin::Job& job, manyjoin::Made& made)
{
    const uint32_t count = job.Count, taken = job.Taken;
    const HostShader *const *const vertices = job.Vertices, *const *const pixels = job.Pixels;
    const HostShader *const vertexA = vertices[0], *const pixelA = pixels[0];
    const xenos::CgVariant* const variants = job.Variants;
    const auto& slots = job.Slots;
    const auto valuesOf = [&](uint32_t half, bool pixel) { return reinterpret_cast<const float(*)[4]>(job.Values.data() + (half * 2 + pixel) * SecondRegister * 4); };
    const auto refuse = [&](const char* why) {
        if (manyjoin::Refused++ < 40)
            vita::Log("lights in the first draw: v%u f%u with %u lights (v%u f%u first) not joined: %s", unsigned(vertexA->Id), unsigned(pixelA->Id), unsigned(count),
                      unsigned(vertices[1]->Id), unsigned(pixels[1]->Id), why);
        if (!joinrecords::IsOff())
            joinrecords::Keep(KeyOf(job), joinrecord::Record());
    };

    static const std::vector<xenos::CgLink> noLinks;
    static const std::vector<uint16_t> noneBorrowed;
    std::vector<shaderjoin::Half> halves(count + 1);
    uint32_t attributes = 0, sizes = 0;
    shaderjoin::Joined joined;
    // the texts with as many straight reads a pair as given (ProgramForOne), joined. what stood in the way, or nothing
    const auto build = [&](uint32_t straight) -> std::string {
        attributes = sizes = 0;
        for (uint32_t h = 0; h <= count; h++) {
            shaderjoin::Half& half = halves[h];
            xenos::CgVariant pixelVariant = variants[h];
            pixelVariant.StraightReads = straight != 0;
            pixelVariant.LendsRegisters = false;
            pixelVariant.MostLinks = straight;
            const xenos::CgResult pixel = xenos::TranslateToCg(pixels[h]->Parsed, pixelVariant);
            if (pixel.Unsupported || (!straight && !pixel.Links.empty()) || !pixel.Borrowed.empty())
                return "a pixel shader of another kind";
            xenos::CgVariant vertexVariant = variants[h];
            vertexVariant.Interpolators = pixel.Interpolators;
            vertexVariant.Links = straight ? &pixel.Links : &noLinks;
            vertexVariant.Borrowed = &noneBorrowed;
            vertexVariant.PreSkinned = vertices[h]->PreSkinned;
            const xenos::CgResult vertex = xenos::TranslateToCg(vertices[h]->Parsed, vertexVariant);
            if (vertex.Unsupported || vertex.Textures)
                return "a vertex shader of another kind";
            const auto mapOf = [](const xenos::CgResult& result) {
                std::vector<uint16_t> map;
                for (uint32_t i = 0; i < result.Constants; i++)
                    map.push_back(uint16_t(result.ConstantMap.empty() ? i : result.ConstantMap[i]));
                return map;
            };
            half.Vertex = vertex.Source;
            half.Pixel = pixel.Source;
            half.VertexMap = mapOf(vertex);
            half.PixelMap = mapOf(pixel);
            half.VertexValues = valuesOf(h, false);
            half.PixelValues = valuesOf(h, true);
            half.VertexNames = vertices[h]->Names.get();
            half.PixelNames = pixels[h]->Names.get();
            std::copy_n(slots[h], 16, half.Slots);
            attributes |= vertex.Attributes;
            for (uint32_t left = pixel.Sizes; left; left &= left - 1)
                if (const int i = __builtin_ctz(left); i < int(PixelSamplers) && slots[h][i] != 0xff)
                    sizes |= 1u << slots[h][i];
        }
        return shaderjoin::Join(halves, &joined) ? std::string() : joined.Why.empty() ? std::string("unknown") : joined.Why;
    };
    // (straight reads take interpolators of their own: as many as there is room for)
    static const bool straightReads = FrameForm("straight", "EDAY_STRAIGHT_READS");
    std::string why = "none";
    for (const uint32_t straight : {16u, 4u, 2u, 1u})
        if (straightReads && !why.empty())
            why = build(straight);
    if (!why.empty())
        why = build(0);
    if (!why.empty())
        return refuse(why.c_str());

    // on the console the compiled shaders are in the pack, or the lights are drawn the way without it
    const std::string *const texts[2] = {&joined.Vertex, &joined.Pixel};
    joinrecord::Record record;
    record.Attributes = attributes;
    record.Sizes = sizes;
    if (!joinrecord::Take(record, joined, VITAGL_XXH3_64bits(joined.Vertex.data(), joined.Vertex.size()), VITAGL_XXH3_64bits(joined.Pixel.data(), joined.Pixel.size())))
        return refuse("more constants than there are registers");
    // (one whose compiled shaders are missing too: the next run need not make the texts to know it)
    if (!joinrecords::IsOff())
        joinrecords::Keep(KeyOf(job), record);
    if (!vita::IsCompilerOpen()) {
        bool missing = false;
        for (int pixel = 0; pixel < 2; pixel++)
            if (!IsPacked(!pixel, record.Texts[pixel])) {
                vita::KeepMissingShader(texts[pixel]->data(), texts[pixel]->size(), !pixel);
                missing = true;
            }
        if (missing) {
            if (manyjoin::Missing++ < 40)
                vita::Log("lights in the first draw: the joined shaders of v%u f%u with %u lights (v%u f%u first) are not in the package", unsigned(vertexA->Id), unsigned(pixelA->Id),
                          unsigned(count), unsigned(vertices[1]->Id), unsigned(pixels[1]->Id));
            return;
        }
    }
    TakeJoined(job, made, record, texts);
    if (uint32_t told = ++manyjoin::Joined[count]; told <= 8 || told % 32 == 0)
        vita::Log("lights in the first draw: v%u f%u with %u lights as v%u f%u (%u of this many lights; %d of 40 numbers, %d straight reads, %u and %u registers, samplers %04x)", unsigned(vertexA->Id),
                  unsigned(pixelA->Id), unsigned(count), unsigned(static_cast<const HostShader*>(made.Shaders.Vertex)->Id), unsigned(static_cast<const HostShader*>(made.Shaders.Pixel)->Id), unsigned(told),
                  joined.Numbers, joined.Straight, unsigned(joined.VertexConstants.size()), unsigned(joined.PixelConstants.size()), unsigned(taken));
}
static void MakeJoined(const manyjoin::Job& job, manyjoin::Made& made)
{
    // (with the compiler open the texts are wanted, so that a run finds those still to compile)
    joinrecord::Record record;
    const bool found = !vita::IsCompilerOpen() && !joinrecords::IsOff() && joinrecords::Find(KeyOf(job), record);
    if (!found && !vita::IsCompilerOpen() && !joinrecords::IsOff()) {
        // (what its key was made of, to set beside the package's)
        static std::atomic<int> told{0};
        for (uint32_t h = 0; h <= job.Count && told < 48; h++, told++) {
            const xenos::CgVariant& v = job.Variants[h];
            vita::Log("joined set without a record, %u of %u: v%016llx p%016llx form %llx %x %x reads %x, alpha %u scale %u screen %u bias %u clip %x views %x target %u curve %u colours %g %g skinned %u", unsigned(h), unsigned(job.Count),
                      static_cast<unsigned long long>(job.Vertices[h]->Content), static_cast<unsigned long long>(job.Pixels[h]->Content), static_cast<unsigned long long>(v.Components), unsigned(v.Reversed),
                      unsigned(v.Swapped), unsigned(joinrecord::ReadsOf(job.Vertices[h]->Parsed)), unsigned(v.AlphaFunc), unsigned(v.ColorScale), unsigned(v.ScreenSpace), unsigned(v.DepthBias), unsigned(v.ClipPlanes),
                      unsigned(v.ViewSamplers), unsigned(v.ViewTarget), unsigned(v.Curve), double(v.ColorMin), double(v.ColorMax), unsigned(job.Vertices[h]->PreSkinned));
        }
    }
    if (!found)
        MakeJoinedTexts(job, made);
    else if (record.Good && (!IsPacked(true, record.Texts[0]) || !IsPacked(false, record.Texts[1])))
        manyjoin::Missing++;
    else if (record.Good)
        TakeJoined(job, made, record, nullptr);
    if (found && joinrecords::Taken++ % 32 == 0)
        vita::Log("joined shaders: %u sets taken from their records, %u made from their texts", unsigned(joinrecords::Taken), unsigned(joinrecords::Kept));
    made.Done.store(true, std::memory_order_release);
}

// a target that is about to be drawn from edge to edge: what is owed to it (a swapped resolve gave its picture away) is not
// copied back. EDAY_KEEP_CONTENTS=1: it is
void Forget(Texture texture)
{
    static const bool off = std::getenv("EDAY_KEEP_CONTENTS") != nullptr;
    HostTexture* const target = static_cast<HostTexture*>(texture);
    if (target && !target->Owes)
        GPU_TALLY("gpu/copy", "targets drawn anew that were owed nothing", 1);
    if (off || !target || !target->Owes)
        return;
    HostTexture* const from = target->Owes;
    from->Owed.erase(std::remove(from->Owed.begin(), from->Owed.end(), target), from->Owed.end());
    target->Owes = nullptr;
    target->OwesScale = 1.f;
    GPU_TALLY("gpu/copy", "targets drawn anew: nothing copied back", 1);
}

uint32_t ShaderId(Shader shader) { return shader ? static_cast<const HostShader*>(shader)->Id : 0; }
uint32_t TexturesOf(Shader pixel) { return pixel ? static_cast<const HostShader*>(pixel)->Textures : 0xffffu; }

// whether an own shader made earlier can be drawn with now. one that waits for the compiler's memory is given out again
// when the room is there and no other refusal holds new programs back
static bool OwnUsable(HostShader* shader)
{
    if (!shader || shader->Broken)
        return false;
    if (shader->Waits) {
        if (int32_t(GFrame - GCompileAgainAt) < 0 || host::NewlibWanted(14 * 1024 * 1024))
            return false;
        shader->Waits = false;
    }
    return true;
}

static std::mutex GOwnLock;
static std::unordered_map<const char*, HostShader*> GOwnMade; // by the text's pointer; null: not in the package

// a pixel shader written for this port, as cg (PortGfx.h OwnPixelShader)
Shader OwnPixelShader(const char* text, uint32_t constants, uint32_t textures, uint32_t interpolators)
{
    std::unordered_map<const char*, HostShader*>& made = GOwnMade;
    const std::lock_guard<std::mutex> guard(GOwnLock);
    if (const auto found = made.find(text); found != made.end())
        return OwnUsable(found->second) ? found->second : nullptr;
    HostShader*& shader = made[text];
    const size_t size = std::strlen(text);
    if (!vita::IsCompilerOpen() && !IsPacked(false, VITAGL_XXH3_64bits(text, size))) {
        vita::KeepMissingShader(text, size, false);
        vita::Log("a pixel shader of the port itself is not in the package: the disc's own is drawn in its place");
        return nullptr;
    }
    static uint32_t ids = 0x20000;
    shader = new HostShader;
    shader->Pixel = shader->Hlsl = shader->Merged = shader->Valid = shader->Own = true;
    shader->Id = ++ids;
    shader->Text = text;
    shader->Textures = textures;
    shader->MergedConstants = constants;
    for (uint32_t i = 0; i < constants; i++)
        shader->MergedMap.push_back(uint16_t(i));
    shader->MergedInterpolators = interpolators;
    shader->Content = ContentOf(*shader);
    const std::lock_guard<std::mutex> shaders(GShadersLock);
    GShaders.push_back(shader);
    return shader;
}

// why an own text cannot be drawn with now, null when it can (PortGfx.h OwnPixelShaderFault)
const char* OwnPixelShaderFault(const char* text, uint32_t* leftOut)
{
    const std::lock_guard<std::mutex> guard(GOwnLock);
    const auto found = GOwnMade.find(text);
    const HostShader* const shader = found != GOwnMade.end() ? found->second : nullptr;
    *leftOut = shader ? shader->LeftOut.load() : 0;
    if (found == GOwnMade.end())
        return "it was not asked for yet";
    if (!shader)
        return "it is not in the package";
    if (shader->Broken)
        return vita::IsCompilerOpen() ? "it or its vertex shader does not compile" : "it or its vertex shader is not in the package";
    return shader->Waits ? "it waits for the compiler's memory" : nullptr;
}

// another form of a pixel shader of the game, with the registers its own text reads; whoever makes it adds what is new in it
HostShader* MakeForm(const xenos::CgResult& result, const std::string& text, uint32_t textures)
{
    static std::atomic<uint32_t> ids{0x30000};
    HostShader* const shader = new HostShader;
    shader->Pixel = shader->Hlsl = shader->Merged = shader->Valid = true;
    shader->Id = ++ids;
    shader->Text = text;
    shader->Textures = textures;
    shader->MergedConstants = result.Constants;
    for (uint32_t i = 0; i < result.Constants; i++)
        shader->MergedMap.push_back(result.ConstantMap.empty() ? uint16_t(i) : result.ConstantMap[i]);
    shader->MergedSizes = result.Sizes;
    shader->MergedInterpolators = result.Interpolators;
    return shader;
}
void KeepForm(HostShader* shader)
{
    shader->Content = ContentOf(*shader);
    const std::lock_guard<std::mutex> shaders(GShadersLock);
    GShaders.push_back(shader);
}

// a distortion shader's other form (PortGfx.h BentPixelShader), made once for each of the game's and kept
Shader BentPixelShader(Shader original, uint32_t pixelRegister, uint32_t* sampler)
{
    static std::mutex lock;
    static std::unordered_map<const HostShader*, std::pair<HostShader*, uint32_t>> made;
    const HostShader* const from = static_cast<const HostShader*>(original);
    if (!from || !from->Pixel || !from->Valid || from->Hlsl || from->Merged)
        return nullptr;
    const std::lock_guard<std::mutex> guard(lock);
    if (const auto found = made.find(from); found != made.end()) {
        *sampler = found->second.second;
        return OwnUsable(found->second.first) ? found->second.first : nullptr;
    }
    std::pair<HostShader*, uint32_t>& kept = made[from];
    kept = {nullptr, 0};
    const xenos::CgResult result = xenos::TranslateToCg(from->Parsed, xenos::CgVariant());
    uint32_t slot = 0;
    std::string text;
    if (!vita::BentPixelText(result, &slot, &text)) {
        vita::Log("moment fx: a distortion shader has no bent form (bools %u, unsupported %d): it is not drawn", unsigned(result.Bools.size()), int(result.Unsupported));
        return nullptr;
    }
    if (!vita::IsCompilerOpen() && !IsPacked(false, VITAGL_XXH3_64bits(text.data(), text.size()))) {
        vita::KeepMissingShader(text.data(), text.size(), false);
        vita::Log("moment fx: a distortion shader's bent form is not in the package: it is not drawn");
        return nullptr;
    }
    HostShader* const shader = MakeForm(result, text, result.Textures | 1u << slot);
    shader->MergedConstants++;
    shader->MergedMap.push_back(uint16_t(pixelRegister));
    KeepForm(shader);
    kept = {shader, slot};
    *sampler = slot;
    return shader;
}

// a translucent shader's form that leaves the scene behind it to the blend (PortGfx.h SceneFreePixelShader), made once and kept
Shader SceneFreePixelShader(Shader original, uint32_t scene, uint32_t depth)
{
    static std::mutex lock;
    static std::unordered_map<const HostShader*, HostShader*> made;
    const HostShader* const from = static_cast<const HostShader*>(original);
    if (!from || !from->Pixel || !from->Valid || from->Hlsl || from->Merged || scene >= 16)
        return nullptr;
    const std::lock_guard<std::mutex> guard(lock);
    if (const auto found = made.find(from); found != made.end())
        return OwnUsable(found->second) ? found->second : nullptr;
    HostShader*& kept = made[from];
    kept = nullptr;
    if (vita::MixesSceneByColor(from->Content))
        return nullptr;
    // (the depth picture is only drawn in part when the view is smaller)
    xenos::CgVariant variant;
    variant.ViewSamplers = depth < 16 ? 1u << depth : 0u;
    const xenos::CgResult result = xenos::TranslateToCg(from->Parsed, variant);
    std::string text;
    if (!vita::SceneFreePixelText(result, scene, &text)) {
        vita::Log("scene free smoke: f%u has no such form", unsigned(from->Id));
        return nullptr;
    }
    if (!vita::IsCompilerOpen() && !IsPacked(false, VITAGL_XXH3_64bits(text.data(), text.size()))) {
        vita::KeepMissingShader(text.data(), text.size(), false);
        vita::Log("scene free smoke: the form of f%u is not in the package", unsigned(from->Id));
        return nullptr;
    }
    HostShader* const shader = MakeForm(result, text, result.Textures & ~(1u << scene));
    KeepForm(shader);
    vita::Log("scene free smoke: f%u stands for f%u", unsigned(shader->Id), unsigned(from->Id));
    return kept = shader;
}

namespace {

// a shader that is missing in the package must not leave a hole in the world: what is drawn solid gets its first texture in a plain
// pixel shader, or grey where the vertex shader is missing too. what is laid over the picture (lights, decals, glass) stays away:
// without it the picture is whole. EDAY_NO_STAND_IN=1: nothing stands in
bool StandIn(const DrawState& state, Program& program, xenos::CgVariant variant, uint32_t& interpolators, uint32_t& sizes, uint32_t& attributes, GLuint& vertexObject,
             GLuint& pixelObject)
{
    static const bool off = std::getenv("EDAY_NO_STAND_IN") != nullptr;
    const HostShader* const vertex = static_cast<const HostShader*>(state.VertexShader);
    const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader);
    // (skinned forms and straight reads have a program of their own to go back to)
    if (off || vita::IsCompilerOpen() || !pixel || pixel->Hlsl || pixel->Merged || vertex->Hlsl || vertex->Merged || vertex->PreSkinned || variant.StraightReads ||
        !state.Targets[0] || state.State.AlphaBlend || !(state.State.ColorWrite[0] & 7))
        return false;
    int sampler = -1;
    if (vertexObject && (interpolators & 1)) {
        const uint32_t flat = program.Textures & 0xffff & ~variant.ViewSamplers;
        for (uint32_t left = flat; left && sampler < 0; left &= left - 1) {
            const HostTexture* const bound = static_cast<const HostTexture*>(state.Textures[__builtin_ctz(left)]);
            if (bound && !bound->View && bound->Desc.Width >= 32 && !(xenos::TranslateToCg(pixel->Parsed, xenos::CgVariant()).Cubes >> __builtin_ctz(left) & 1))
                sampler = __builtin_ctz(left);
        }
    }
    if (!vertexObject) {
        // the form of the pass that writes depth alone
        static const std::vector<xenos::CgLink> noLinks;
        static const std::vector<uint16_t> noneBorrowed;
        variant.Interpolators = 0;
        variant.Links = &noLinks;
        variant.Borrowed = &noneBorrowed;
        const xenos::CgResult result = xenos::TranslateToCg(vertex->Parsed, variant);
        vertexObject = Compile(GL_CG_VERTEX_SHADER_EXT, result.Source, "stand in");
        program.VertexCount = result.Constants;
        program.VertexMap = result.ConstantMap;
        program.LentMap.clear();
        attributes = result.Attributes;
        interpolators = 0;
    }
    // (the shader's own object stays: other programs share it)
    pixelObject = Compile(GL_CG_FRAGMENT_SHADER_EXT, vita::PlainPixelText(sampler), "stand in");
    program.PixelCount = 0;
    program.PixelMap.clear();
    program.Textures = sampler < 0 ? 0u : 1u << sampler;
    sizes = 0;
    if (!vertexObject || !pixelObject)
        return false;
    vita::Log("a plain shader stands in for v%u f%u (texture %d, %ux%u target)", unsigned(vertex->Id), unsigned(pixel->Id), sampler,
              unsigned(static_cast<const HostTexture*>(state.Targets[0])->Desc.Width), unsigned(static_cast<const HostTexture*>(state.Targets[0])->Desc.Height));
    return true;
}

// a program with straight reads that cannot be had (the compiler dies on its text, or it is not in the package) is asked for again
// without them: nothing is left undrawn
bool GPlainReads, GAskedStraight;
Program* ProgramForReads(const DrawState& state)
{
    const HostShader* vertex = static_cast<const HostShader*>(state.VertexShader);
    const HostShader* pixel = static_cast<const HostShader*>(state.PixelShader);
    if (!pixel) {
        // depth alone
        static HostShader* none = [] {
            HostShader* shader = new HostShader;
            shader->Pixel = shader->Hlsl = shader->Valid = true;
            shader->Text = "float4 main() : COLOR { return float4(0.0, 0.0, 0.0, 0.0); }\n";
            shader->Content = ContentOf(*shader);
            return shader;
        }();
        pixel = none;
    }
    if (!vertex || !vertex->Valid || !pixel->Valid || Step() == 8)
        return nullptr;
    xenos::CgVariant variant;
    variant.AlphaFunc = state.State.AlphaTest ? state.State.AlphaFunc & 7 : 7;
    variant.ColorScale = state.State.ColorScale[0] != 1.f;
    if (state.Targets[0] && state.PixelShader && state.State.ColorMax[0] < 65504.f) {
        variant.ColorMin = state.State.ColorMin[0];
        variant.ColorMax = state.State.ColorMax[0];
    }
    variant.ScreenSpace = !state.State.ViewportTransform;
    variant.DepthBias = state.State.DepthBias != 0.f;
    variant.ClipPlanes = variant.ScreenSpace ? 0u : state.State.ClipEnable & 0x3f;
    // (a slot the shader does not read may name a texture that is gone)
    for (uint32_t left = pixel->Textures & 0xffff; left; left &= left - 1) {
        const int i = __builtin_ctz(left);
        if (const HostTexture* bound = static_cast<const HostTexture*>(state.Textures[i]); bound && bound->View)
            variant.ViewSamplers |= 1u << i;
    }
    if (const HostTexture* drawn = static_cast<const HostTexture*>(state.Targets[0] ? state.Targets[0] : state.DepthTarget); drawn && drawn->View)
        variant.ViewTarget = true;
    const uint32_t views = variant.ViewSamplers | (variant.ViewTarget ? 1u << 31 : 0u);
    variant.BlendConstant = state.State.AlphaBlend && state.PixelShader && BlendFor(state).Shader;
    variant.Curve = pixel->Hlsl ? xenos::CurveNone : CurveFor(state, pixel->Textures);
    // texture coordinates worked out by the vertex shader where the pixel shader only scaled or picked an interpolator's
    // numbers (xenos StraightReads): both shaders are the game's own then. on when the package has the texts (form "straight"), EDAY_STRAIGHT_READS=0 or 1 decides
    static const bool straightReads = FrameForm("straight", "EDAY_STRAIGHT_READS");
    variant.StraightReads = straightReads && !GPlainReads && state.PixelShader && !pixel->Hlsl && !vertex->Hlsl && !vertex->Merged;
    GAskedStraight = variant.StraightReads;
    for (uint32_t i = 0; !vertex->Hlsl && state.Layout && i < state.Layout->Count; i++) {
        const VertexElement& element = state.Layout->Elements[i];
        const uint32_t format = element.Type & 0x3f;
        const uint64_t given = format == 0x24 ? 1 : format == 0x25 || format == 0x19 || format == 0x1f ? 2 : format == 0x39 ? 3 : 0;
        const uint32_t slot = xenos::SemanticSlot(element.Usage, element.UsageIndex);
        if (slot < xenos::SemanticSlots && !(variant.Components >> (slot * 2) & 3))
            variant.Components |= given << (slot * 2);
        if (slot < xenos::SemanticSlots && IsReversed(element))
            variant.Reversed |= 1u << slot;
        if (slot < xenos::SemanticSlots && IsSwapped(element))
            variant.Swapped |= 1u << slot;
    }
    // (the clip planes in the bits left: 6, 7, 12, 13, 22, 23)
    const uint32_t clipBits = (variant.ClipPlanes & 3u) << 6 | (variant.ClipPlanes >> 2 & 3u) << 12 | (variant.ClipPlanes >> 4 & 3u) << 22;
    const uint32_t flags = clipBits | (variant.DepthBias ? 32u : 0u) | (variant.BlendConstant ? 1u << 14 : 0u) | variant.AlphaFunc | (variant.ColorScale ? 8u : 0u) | (variant.ScreenSpace ? 16u : 0u) | (uint32_t(variant.ColorMax) & 0x3f) << 16 | variant.Curve << 24 | (variant.StraightReads ? 1u << 27 : 0u) | (Step() >= 3 && Step() < 9 ? uint32_t(std::max(Step(), 4)) << 8 : 0u);
    uint32_t boolValues[8];
    for (uint32_t i = 0; i < 8; i++)
        boolValues[i] = state.BoolConstants[i] & ~BoolsOff(i);
    // the last draw's program when its key would be the same (the shaders' BoolsRead are known once they were drawn with)
    static struct {
        const HostShader* Vertex = nullptr;
        const HostShader* Pixel = nullptr;
        uint32_t Flags = 0;
        uint64_t Components = 0;
        uint32_t Reversed = 0, Swapped = 0, Views = 0;
        uint32_t Bools[8] = {};
        Program* Found = nullptr;
    } last;
    static uint32_t lastEpoch;
    if (lastEpoch != GProgramEpoch) {
        lastEpoch = GProgramEpoch;
        last.Found = nullptr;
    }
    if (last.Found && vertex == last.Vertex && pixel == last.Pixel && flags == last.Flags && variant.Components == last.Components && variant.Reversed == last.Reversed && variant.Swapped == last.Swapped && views == last.Views) {
        bool same = true;
        for (uint32_t i = 0; i < 8 && same; i++)
            same = (boolValues[i] & ReadMask(vertex, pixel, i)) == last.Bools[i];
        if (same)
            return last.Found->Id ? last.Found : nullptr;
    }
    // the bool constants are part of the program: what they turn off is left out of it, and that is most of a lit surface's
    uint64_t boolHash = 0xcbf29ce484222325ull;
    for (const HostShader* shader : {vertex, pixel}) {
        if (shader->Hlsl)
            continue;
        HostShader* known = const_cast<HostShader*>(shader);
        if (!known->BoolsKnown) {
            known->BoolsKnown = true;
            if (const auto kept = GIndex.Bools.find(shader->Content); kept != GIndex.Bools.end()) {
                std::copy(kept->second.begin(), kept->second.end(), known->BoolsRead);
            } else if (std::binary_search(GIndex.NoBools.begin(), GIndex.NoBools.end(), shader->Content)) {
                std::fill_n(known->BoolsRead, 8, 0u);
            } else {
                for (uint32_t bit : xenos::TranslateToCg(known->Parsed, xenos::CgVariant()).Bools)
                    known->BoolsRead[bit >> 5 & 7] |= 1u << (bit & 31);
                std::copy_n(known->BoolsRead, 8, GIndex.Bools[shader->Content].begin());
                AppendIndex(IndexBools, shader->Content, std::vector<uint32_t>(known->BoolsRead, known->BoolsRead + 8));
            }
        }
        for (uint32_t i = 0; i < 8; i++)
            boolHash = (boolHash ^ (state.BoolConstants[i] & ~BoolsOff(i) & known->BoolsRead[i])) * 0x100000001b3ull;
    }
    variant.BoolValues = boolValues;
    const ProgramKey key = {vertex, pixel, flags, variant.Components, variant.Reversed, variant.Swapped, boolHash, views};
    auto found = GPrograms.find(key);
    if (found != GPrograms.end()) {
        last.Vertex = vertex;
        last.Pixel = pixel;
        last.Flags = flags;
        last.Components = variant.Components;
        last.Reversed = variant.Reversed;
        last.Swapped = variant.Swapped;
        last.Views = views;
        for (uint32_t i = 0; i < 8; i++)
            last.Bools[i] = boolValues[i] & ReadMask(vertex, pixel, i);
        last.Found = &found->second;
        return found->second.Id ? &found->second : nullptr;
    }
    Program& program = GPrograms[key];
    STAGE_SCOPE("gpu thread: programs made");
    const unsigned long long start = sceKernelGetProcessTimeWide();

    uint32_t attributes = 0, interpolators = 1;
    std::vector<uint32_t> bools;
    uint32_t sizes = 0;
    GLuint vertexObject = 0, pixelObject = 0;
    // what an earlier run found out of the same inputs
    uint64_t inputs = Mix(0xcbf29ce484222325ull, &vertex->Content, 8);
    inputs = Mix(inputs, &pixel->Content, 8);
    inputs = Mix(inputs, &flags, 4);
    inputs = Mix(inputs, &variant.Components, 8);
    inputs = Mix(inputs, &variant.Reversed, 4);
    if (variant.Swapped)
        inputs = Mix(inputs, &variant.Swapped, 4);
    inputs = Mix(inputs, &boolHash, 8);
    inputs = Mix(inputs, &views, 4);
    const uint8_t drawn = state.PixelShader != nullptr;
    inputs = Mix(inputs, &drawn, 1);
    static const bool indexed = !std::getenv("EDAY_SHADER_LIST") && !std::getenv("EDAY_STEPS") && !std::getenv("EDAY_NO_INDEX");
    if (ProgramRecord record; indexed && FindProgram(inputs, record)) {
        vertexObject = LoadCompiled(GL_CG_VERTEX_SHADER_EXT, record.Texts[0]);
        pixelObject = vertexObject ? LoadCompiled(GL_CG_FRAGMENT_SHADER_EXT, record.Texts[1]) : 0;
        if (pixelObject) {
            GCacheNames[vertexObject] = record.Texts[0];
            GCacheNames[pixelObject] = record.Texts[1];
            program.VertexCount = record.VertexCount;
            program.PixelCount = record.PixelCount;
            program.VertexMap = record.VertexMap;
            program.PixelMap = record.PixelMap;
            // (kept after the vertex shader's own, from 0x8000 on)
            const auto lent = std::find_if(program.VertexMap.begin(), program.VertexMap.end(), [](uint16_t reg) { return reg >= 0x8000; });
            for (auto at = lent; at != program.VertexMap.end(); ++at)
                program.LentMap.push_back(uint16_t(*at & 0x7fff));
            program.VertexMap.erase(lent, program.VertexMap.end());
            // (two joined sets may have one text and stand at other registers: the places are the shader's own)
            if (vertex->Merged)
                program.VertexMap = vertex->MergedMap;
            if (pixel->Merged)
                program.PixelMap = pixel->MergedMap;
            program.Textures = record.Textures;
            attributes = record.Attributes;
            sizes = record.Sizes;
            interpolators = record.Interpolators;
            NoteWarm(record.Texts[0], record.Texts[1]);
        }
    }
    const bool known = pixelObject != 0;
    if (!known && int32_t(GFrame - GCompileAgainAt) < 0) {
        GPrograms.erase(key);
        return nullptr;
    }
    if (!known) {
        std::string vertexText, pixelText;
        std::vector<xenos::CgLink> links;
        if (pixel->Merged) {
            pixelText = pixel->Text;
            program.PixelCount = pixel->MergedConstants;
            program.PixelMap = pixel->MergedMap;
            program.Textures = pixel->Textures;
            sizes = pixel->MergedSizes;
            if (pixel->MergedInterpolators)
                interpolators = pixel->MergedInterpolators;
        } else if (pixel->Hlsl) {
            pixelText = pixel->Text;
            // (four rows of constants turn a movie's planes into colours)
            program.PixelCount = pixel->Textures == 7 ? 4 : 0;
            program.Textures = pixel->Textures;
            interpolators = state.PixelShader ? 1 : 0;
        } else {
            CENSUS_SCOPE("gpu/program", "pixel shaders translated to cg text");
            xenos::CgResult result = xenos::TranslateToCg(pixel->Parsed, variant);
            pixelText = result.Source;
            if (const int step = Step(); step >= 3 && step <= 7) {
                uint32_t first = 0;
                while (first < 16 && !((result.Textures & ~result.Cubes) >> first & 1))
                    first++;
                const std::string t = "t" + std::to_string(first), sampler = "uniform sampler2D " + t + " : TEXUNIT" + std::to_string(first) + ";\n";
                if (step <= 4)
                    pixelText = "float4 main() : COLOR { return float4(1.0, 0.0, 1.0, 1.0); }\n";
                else if (step == 5)
                    pixelText = result.Interpolators & 1 ? "float4 main(float4 v0 : TEXCOORD0) : COLOR { return float4(frac(v0.xy), 0.5, 1.0); }\n"
                                                         : "float4 main() : COLOR { return float4(0.5, 0.0, 0.0, 1.0); }\n";
                else if (first == 16)
                    pixelText = "float4 main() : COLOR { return float4(0.0, 0.5, 0.0, 1.0); }\n";
                else if (step == 6 || !(result.Interpolators & 1))
                    pixelText = sampler + "float4 main() : COLOR { return float4(tex2D(" + t + ", float2(0.5, 0.5)).xyz + float3(0.0, 0.0, 0.2), 1.0); }\n";
                else
                    pixelText = sampler + "float4 main(float4 v0 : TEXCOORD0) : COLOR { return float4(tex2D(" + t + ", v0.xy).xyz + float3(0.0, 0.0, 0.2), 1.0); }\n";
            }
            program.PixelCount = result.Constants;
            program.PixelMap = result.ConstantMap;
            program.Textures = result.Textures;
            interpolators = result.Interpolators;
            links = result.Links;
            program.LentMap = result.Borrowed;
            sizes = result.Sizes;
        }
        if (vertex->Merged) {
            vertexText = vertex->Text;
            attributes = vertex->MergedAttributes;
            program.VertexCount = vertex->MergedConstants;
            program.VertexMap = vertex->MergedMap;
        } else if (vertex->Hlsl) {
            vertexText = vertex->Text;
            attributes = 1u << xenos::SemanticSlot(0, 0) | 1u << xenos::SemanticSlot(5, 0);
            program.VertexCount = vertexText.find("vertexConstants") != std::string::npos ? 1 : 0;
        } else {
            variant.Interpolators = interpolators;
            variant.Links = &links;
            variant.Borrowed = &program.LentMap;
            variant.PreSkinned = vertex->PreSkinned;
            CENSUS_SCOPE("gpu/program", "vertex shaders translated to cg text");
            const xenos::CgResult result = xenos::TranslateToCg(vertex->Parsed, variant);
            vertexText = result.Source;
            program.VertexCount = result.Constants;
            program.VertexMap = result.ConstantMap;
            program.Textures |= result.Textures;
            attributes = result.Attributes;
        }
        char name[32];
        std::snprintf(name, sizeof(name), "v%u_%x", static_cast<unsigned>(vertex->Id), static_cast<unsigned>(interpolators));
        const auto objectOf = [&name](GLenum kind, const HostShader* shader, const std::string& text) {
            if (!shader->TextName)
                return Compile(kind, text, name);
            const GLuint object = LoadCompiled(kind, shader->TextName);
            if (object)
                GCacheNames[object] = shader->TextName;
            return object;
        };
        vertexObject = objectOf(GL_CG_VERTEX_SHADER_EXT, vertex, vertexText);
        std::snprintf(name, sizeof(name), "f%u", static_cast<unsigned>(pixel->Id));
        pixelObject = objectOf(GL_CG_FRAGMENT_SHADER_EXT, pixel, pixelText);
        const bool standsIn = (!vertexObject || !pixelObject) && StandIn(state, program, variant, interpolators, sizes, attributes, vertexObject, pixelObject);
        if (!vertexObject || !pixelObject) {
            // (a joined pair the compiler does not take is drawn as two again from the next frame on)
            // (also when the compiler has no memory to run in, or the compiled shader is not there: never a thing left undrawn)
            if (pixel->Merged) {
                // (an own text has no pair to fall back to: one refused for memory is not broken, only not there yet)
                const bool waits = pixel->Own && GCompileRefused;
                HostShader* const mine = const_cast<HostShader*>(pixel);
                (waits ? mine->Waits : mine->Broken) = true;
                const char* const why = GCompileRefused ? "no memory for the compiler" : vita::IsCompilerOpen() ? "they do not compile" : "not in the package";
                if (pixel->Own)
                    vita::Log("own text: v%u f%u cannot be made (%s): %s", unsigned(vertex->Id), unsigned(pixel->Id), why,
                              waits ? "the old way is drawn until there is room" : "the old way is drawn");
                else
                    vita::Log("light in the first draw: joined shaders v%u f%u cannot be made (%s): drawn as two again", unsigned(vertex->Id), unsigned(pixel->Id), why);
            }
            if (std::exchange(GCompileRefused, false)) {
                GPrograms.erase(key);
                GCompileAgainAt = GFrame + 60;
            }
            return nullptr;
        }
        if (indexed && !standsIn) {
            ProgramRecord record;
            record.Texts[0] = GCacheNames[vertexObject];
            record.Texts[1] = GCacheNames[pixelObject];
            record.VertexCount = program.VertexCount;
            record.PixelCount = program.PixelCount;
            record.VertexMap = program.VertexMap;
            for (const uint16_t reg : program.LentMap)
                record.VertexMap.push_back(uint16_t(reg | 0x8000));
            record.PixelMap = program.PixelMap;
            record.Textures = program.Textures;
            record.Attributes = attributes;
            record.Sizes = sizes;
            record.Interpolators = interpolators;
            if (record.Texts[0] && record.Texts[1]) {
                KeepProgram(inputs, record);
                NoteWarm(record.Texts[0], record.Texts[1]);
            }
        }
    }
    const unsigned long long linkStart = sceKernelGetProcessTimeWide();
    const GLuint id = glCreateProgram();
    if (!id) // (vitaGL has a fixed number of them and has logged it)
        return nullptr;
    glAttachShader(id, vertexObject);
    glAttachShader(id, pixelObject);
    program.VertexObject = vertexObject;
    program.PixelObject = pixelObject;
    program.Used = GFrame;
    for (uint32_t slot = 0; slot < xenos::SemanticSlots; slot++) {
        if (attributes >> slot & 1) {
            glBindAttribLocation(id, static_cast<GLuint>(program.Attributes.size()), ("a" + std::to_string(slot)).c_str());
            program.Attributes.push_back(slot);
        }
    }
    CENSUS_SCOPE("gpu/program", "programs linked (and their places looked up)");
    glLinkProgram(id);
    GLint good = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &good);
    if (!good) {
        vita::Log("program v%u f%u does not link", static_cast<unsigned>(vertex->Id), static_cast<unsigned>(pixel->Id));
        glDeleteProgram(id); // (vitaGL has 2048 places)
        return nullptr;
    }
    program.Id = id;
    program.VertexConstants = glGetUniformLocation(id, "vertexConstants");
    program.PixelConstants = glGetUniformLocation(id, "pixelConstants");
    program.LentConstants = program.LentMap.empty() ? -1 : glGetUniformLocation(id, "pk");
    program.Place = glGetUniformLocation(id, "u_place");
    program.Clip = glGetUniformLocation(id, "u_clip");
    program.Alpha = glGetUniformLocation(id, "u_alpha");
    program.Bias = glGetUniformLocation(id, "u_bias");
    program.Scale = glGetUniformLocation(id, "u_scale");
    program.BlendScale = glGetUniformLocation(id, "u_blendScale");
    program.BlendAdd = glGetUniformLocation(id, "u_blendAdd");
    for (uint32_t bit : bools)
        program.Bools.push_back({bit, glGetUniformLocation(id, ("b" + std::to_string(bit)).c_str())});
    for (uint32_t i = 0; i < 16; i++)
        if (sizes >> i & 1)
            program.Sizes.push_back({i, glGetUniformLocation(id, ("ts" + std::to_string(i)).c_str())});
    for (uint32_t i = 0; i < 16; i++)
        if (variant.ViewSamplers >> i & 1)
            if (const GLint at = glGetUniformLocation(id, ("tv" + std::to_string(i)).c_str()); at != -1)
                program.ViewSizes.push_back({i, at});
    program.ViewInv = variant.ViewTarget ? glGetUniformLocation(id, "u_viewInv") : -1;
    glUseProgram(id);
    GUsedProgram = 0;
    // (a text of the port's own scales every fetch by tv<sampler>: for a picture that is drawn whole that is no change)
    for (uint32_t i = 0; pixel->Merged && i < 16; i++)
        if ((program.Textures >> i & 1) && !(variant.ViewSamplers >> i & 1))
            if (const GLint at = glGetUniformLocation(id, ("tv" + std::to_string(i)).c_str()); at != -1)
                glUniform4f(at, 1.f, 1.f, 1.f, 1.f);
    for (uint32_t i = 0; i < MaxSamplers; i++)
        if (program.Textures >> i & 1) {
            const GLint at = glGetUniformLocation(id, ("t" + std::to_string(i)).c_str());
            // (a location is a pointer in disguise: any value but -1 is good)
            if (at != -1)
                glUniform1i(at, static_cast<GLint>(UnitOf(i)));
            else
                program.Textures &= ~(1u << i);
        }
    GProgramTimes.Link += sceKernelGetProcessTimeWide() - linkStart;
    if (!known || FullLog())
        vita::Log("program %u: v%u f%u in %u ms%s (%u programs)", unsigned(id), static_cast<unsigned>(vertex->Id), static_cast<unsigned>(pixel->Id),
              static_cast<unsigned>((sceKernelGetProcessTimeWide() - start) / 1000), known ? ", known" : "", static_cast<unsigned>(GPrograms.size()));
    return &program;
}

// vertices the cpu has skinned are drawn with the short form of their vertex shader when its program can be made, else with the
// shader itself: the bones it is given move nothing, so the picture is the same and only the gpu's time differs
uint32_t GPreSkinShort, GPreSkinLong;
Program* ProgramForOne(const DrawState& state)
{
    GAskedStraight = false;
    Program* const program = ProgramForReads(state);
    if (program || !GAskedStraight)
        return program;
    GPlainReads = true;
    Program* const plain = ProgramForReads(state);
    GPlainReads = false;
    static std::set<const void*> told;
    if (plain && told.size() < 24 && told.insert(state.PixelShader).second)
        vita::Log("straight reads: f%u has no such program, drawn with the plain one", unsigned(static_cast<const HostShader*>(state.PixelShader)->Id));
    return plain;
}

Program* ProgramForFull(const DrawState& state)
{
    Program* found = ProgramForOne(state);
    const HostShader* const vertex = static_cast<const HostShader*>(state.VertexShader);
    if (!vertex || !vertex->PreSkinned)
        return found;
    if (found) {
        GPreSkinShort++;
        return found;
    }
    static uint32_t told;
    if (told < 24 && ++told)
        vita::Log("cpu skinning: no program for the short form of v%u with f%u: drawn with the long one", unsigned(vertex->Original->Id),
                  state.PixelShader ? unsigned(static_cast<const HostShader*>(state.PixelShader)->Id) : 0u);
    GPreSkinLong++;
    DrawState plain = state;
    plain.VertexShader = const_cast<HostShader*>(vertex->Original);
    return ProgramForOne(plain);
}

// what ProgramForFull reads of the render state, by a number: the same number is the same state, though one state may get another
// number later
uint32_t LookOf(const RenderState& r)
{
    struct Look {
        uint32_t AlphaTest, AlphaFunc, Transform, Blend, Bias;
        uint32_t Src, Dest, SrcAlpha, DestAlpha, Op, OpAlpha;
        float Scale, Min, Max, Factor[4];
    };
    Look now = {};
    static_assert(sizeof(now) == 18 * 4, "no padding");
    now.AlphaTest = r.AlphaTest;
    now.Transform = r.ViewportTransform;
    now.Blend = r.AlphaBlend;
    now.Bias = r.DepthBias != 0.f;
    now.Scale = r.ColorScale[0];
    now.Min = r.ColorMin[0];
    now.Max = r.ColorMax[0];
    // (what the state leaves unused is left out, as it is there: the game leaves old values in it)
    if (r.AlphaTest)
        now.AlphaFunc = r.AlphaFunc;
    if (r.AlphaBlend) {
        now.Src = r.SrcBlend;
        now.Dest = r.DestBlend;
        now.SrcAlpha = r.SeparateAlpha ? r.SrcBlendAlpha : r.SrcBlend;
        now.DestAlpha = r.SeparateAlpha ? r.DestBlendAlpha : r.DestBlend;
        now.Op = r.BlendOp;
        now.OpAlpha = r.SeparateAlpha ? r.BlendOpAlpha : r.BlendOp;
        for (const uint32_t blend : {now.Src, now.Dest, now.SrcAlpha, now.DestAlpha})
            if (blend >= 12 && blend <= 15)
                std::memcpy(now.Factor, r.BlendFactor, sizeof(now.Factor));
    }
    struct Known {
        Look Of;
        uint32_t Number = 0;
    };
    constexpr uint32_t Places = 64, Ways = 4;
    static Known known[Places][Ways];
    static uint8_t next[Places];
    static uint32_t numbers;
    uint32_t words[sizeof(now) / 4], hash = 2166136261u;
    std::memcpy(words, &now, sizeof(now));
    for (const uint32_t word : words)
        hash = (hash ^ word) * 16777619u;
    const uint32_t place = (hash ^ hash >> 16) % Places;
    for (const Known& one : known[place])
        if (one.Number && std::memcmp(&one.Of, &now, sizeof(now)) == 0)
            return one.Number;
    GPU_TALLY("gpu/draw", "kinds of render state not seen lately", 1);
    Known& slot = known[place][next[place]++ % Ways];
    slot.Of = now;
    slot.Number = ++numbers;
    return slot.Number;
}

// what ProgramForFull reads of a draw, compared whole: a draw like one before finds its program without the key
struct ProgramInputs {
    const void* Vertex;
    const void* Pixel;
    const VertexLayout* Layout;
    uint32_t Look; // LookOf its state twice, and 1 when it has a colour target
    uint32_t Bools[8];
    uint32_t Views; // the samplers reading screen sized pictures, bit 31 drawing into one: the texts differ
    uint32_t ReadsScene; // a texture in the scene colour's format: such a draw has no curve (CurveFor)
    uint32_t Unused[2];
};
struct SeenProgram {
    ProgramInputs Inputs;
    Program* Found = nullptr;
};

// what a draw's program depends on of its textures and targets: the samplers reading screen sized pictures, bit 31 drawing into one,
// and bit 32 a read of a texture in the scene colour's format
uint64_t ReadsOf(const DrawState& state)
{
    // (a slot the shader does not read may name a texture that is gone)
    uint32_t views = 0, readsScene = 0;
    if (const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader))
        for (uint32_t left = pixel->Textures & 0xffff; left; left &= left - 1) {
            const int i = __builtin_ctz(left);
            if (const HostTexture* const bound = static_cast<const HostTexture*>(state.Textures[i])) {
                if (bound->View)
                    views |= 1u << i;
                if (bound->Desc.Format == 63)
                    readsScene = 1;
            }
        }
    if (const HostTexture* const drawn = static_cast<const HostTexture*>(state.Targets[0] ? state.Targets[0] : state.DepthTarget); drawn && drawn->View)
        views |= 1u << 31;
    return uint64_t(readsScene) << 32 | views;
}

// look: the state's number, reads: ReadsOf the draw
Program* ProgramFor(const DrawState& state, uint32_t look, uint64_t reads)
{
    static int devAidsState = -1;
    if (__builtin_expect(devAidsState < 0, 0))
        devAidsState = (std::getenv("EDAY_STEPS") || std::getenv("EDAY_BOOLS_OFF")) ? 1 : 0;
    if (devAidsState != 0)
        return ProgramForFull(state);
    alignas(16) uint32_t now[16];
    static_assert(sizeof(ProgramInputs) == sizeof(now), "no padding");
    now[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(state.VertexShader));
    now[1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(state.PixelShader));
    now[2] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(state.Layout));
    now[3] = look << 1 | (state.Targets[0] ? 1u : 0u);
    std::memcpy(now + 4, state.BoolConstants, 32);
    now[12] = static_cast<uint32_t>(reads);
    now[13] = static_cast<uint32_t>(reads >> 32);
    now[14] = now[15] = 0;
    const auto is = [&now](const SeenProgram& seen) {
        const uint32_t* const then = reinterpret_cast<const uint32_t*>(&seen.Inputs);
        uint32x4_t differs = veorq_u32(vld1q_u32(then), vld1q_u32(now));
        differs = vorrq_u32(differs, veorq_u32(vld1q_u32(then + 4), vld1q_u32(now + 4)));
        differs = vorrq_u32(differs, veorq_u32(vld1q_u32(then + 8), vld1q_u32(now + 8)));
        differs = vorrq_u32(differs, veorq_u32(vld1q_u32(then + 12), vld1q_u32(now + 12)));
        const uint32x2_t any = vorr_u32(vget_low_u32(differs), vget_high_u32(differs));
        return !(vget_lane_u32(any, 0) | vget_lane_u32(any, 1)) && seen.Found;
    };
    // the kinds of draw seen last, by a hash of what they read: four places each (with one, draws threw each other out)
    constexpr uint32_t Places = 256, Ways = 4;
    static SeenProgram seen[Places][Ways];
    static uint8_t next[Places];
    static uint32_t seenEpoch;
    if (__builtin_expect(seenEpoch != GProgramEpoch, 0)) {
        seenEpoch = GProgramEpoch;
        for (auto& row : seen)
            for (SeenProgram& one : row)
                one.Found = nullptr;
    }
    uint32_t hash = 2166136261u;
    for (const uint32_t word : now)
        hash = (hash ^ word) * 16777619u;
    const uint32_t place = (hash ^ hash >> 16) % Places;
    for (SeenProgram& known : seen[place])
        if (is(known))
            return known.Found;
    CENSUS_SCOPE("gpu/draw", "programs looked up the long way");
    Program* found = ProgramForFull(state);
    if (found) {
        SeenProgram& slot = seen[place][next[place]++ % Ways];
        std::memcpy(&slot.Inputs, now, sizeof(now));
        slot.Found = found;
    }
    return found;
}

// how full the shader patcher's areas are (patching fails with 0x805b0023 when one runs out)
void LogPatcher(const char* when)
{
    vita::Log("shader patcher %s: host %u KB, buffer %u KB, vertex usse %u KB, fragment usse %u KB", when, sceGxmShaderPatcherGetHostMemAllocated(gxm_shader_patcher) / 1024,
              sceGxmShaderPatcherGetBufferMemAllocated(gxm_shader_patcher) / 1024, sceGxmShaderPatcherGetVertexUsseMemAllocated(gxm_shader_patcher) / 1024,
              sceGxmShaderPatcherGetFragmentUsseMemAllocated(gxm_shader_patcher) / 1024);
}

// how the gpu reads an attribute after its conversion
struct AttributeForm {
    uint32_t Stream, From, To, Bytes;
    GLint Size;
    GLenum Type;
    GLboolean Normalized;
    uint32_t Swap;    // bytes in each unit a big endian stream reverses
    uint8_t Order[4]; // an 8888's bytes
};

bool FormOf(const VertexElement& element, AttributeForm* form)
{
    form->Stream = element.Stream;
    form->From = element.Offset;
    form->Normalized = GL_FALSE;
    form->Swap = 4;
    for (int i = 0; i < 4; i++)
        form->Order[i] = static_cast<uint8_t>(i);
    switch (element.Type & 0x3f) {
    case 0x24: form->Size = 1; form->Type = GL_FLOAT; form->Bytes = 4; return true;
    case 0x25: form->Size = 2; form->Type = GL_FLOAT; form->Bytes = 8; return true;
    case 0x39: form->Size = 3; form->Type = GL_FLOAT; form->Bytes = 12; return true;
    case 0x26: form->Size = 4; form->Type = GL_FLOAT; form->Bytes = 16; return true;
    case 0x06:
        form->Size = 4;
        form->Type = GL_UNSIGNED_BYTE;
        form->Bytes = 4;
        form->Normalized = element.Type & 0x200 ? GL_FALSE : GL_TRUE;
        // where x, y, z and w come from, three bits each from bit 10 (4 is 0 and 5 is 1)
        for (int i = 0; i < 4; i++)
            form->Order[i] = static_cast<uint8_t>(IsReversed(element) || IsSwapped(element) ? i : element.Type >> (10 + i * 3) & 7);
        return true;
    case 0x19: form->Size = 2; form->Type = GL_SHORT; form->Bytes = 4; form->Swap = 2; return true;
    case 0x1a: form->Size = 4; form->Type = GL_SHORT; form->Bytes = 8; form->Swap = 2; return true;
    case 0x1f: form->Size = 2; form->Type = GL_HALF_FLOAT; form->Bytes = 4; form->Swap = 2; return true;
    case 0x20: form->Size = 4; form->Type = GL_HALF_FLOAT; form->Bytes = 8; form->Swap = 2; return true;
    default: return false;
    }
}

// the attributes of a draw, interleaved
constexpr uint32_t GpuStreams = 4; // the most of the game's streams a draw reads

// what GiveVertices takes of a mesh whose vertices stay where they are
struct MeshPlaces {
    const SceGxmVertexProgram* Vertex;
    const uint8_t* Bases[GpuStreams];
    uint32_t Strides[GpuStreams];
    int8_t Slots[GpuStreams + 1];
};

struct VertexForm {
    std::vector<AttributeForm> Attributes; // one a location; Size 0 for one the layout does not give
    uint32_t Stride = 0;
    uint32_t Streams = 0; // a bit for each it reads
    // for 16 and 32 bit indices: what every mesh read whole from the game's memory at these strides shares; Bases are the last one's
    mutable MeshPlaces InPlace[2] = {};
};

VertexForm MakeForm(const Program& program, const DrawState& state)
{
    VertexForm form;
    for (uint32_t slot : program.Attributes) {
        AttributeForm attribute = {};
        bool given = false;
        for (uint32_t i = 0; state.Layout && i < state.Layout->Count && !given; i++) {
            const VertexElement& element = state.Layout->Elements[i];
            if (xenos::SemanticSlot(element.Usage, element.UsageIndex) == slot && element.Stream < MaxStreams &&
                state.Streams[element.Stream].Data)
                given = FormOf(element, &attribute);
        }
        if (!given) {
            // (0, 0, 0, 1), as the console reads a missing one
            attribute = {};
            attribute.Stream = MaxStreams;
            attribute.Size = 4;
            attribute.Type = GL_UNSIGNED_BYTE;
            attribute.Normalized = GL_TRUE;
            attribute.Bytes = 4;
        }
        attribute.To = form.Stride;
        form.Stride += attribute.Bytes;
        if (attribute.Stream < MaxStreams)
            form.Streams |= 1u << attribute.Stream;
        form.Attributes.push_back(attribute);
    }
    return form;
}

struct FormKey {
    const Program* Of;
    const void* Layout;
    uint32_t Given;
    bool operator==(const FormKey& o) const { return Of == o.Of && Layout == o.Layout && Given == o.Given; }
};
struct FormHash {
    size_t operator()(const FormKey& k) const { return (reinterpret_cast<size_t>(k.Of) >> 3) * 31u ^ reinterpret_cast<size_t>(k.Layout) >> 3 ^ k.Given; }
};
// (made on first use through a plain pointer: a static map would be a guarded load, a barrier, every draw)
std::unordered_map<FormKey, VertexForm, FormHash>* GFormsMade;

// the same, made once for a program and a layout
const VertexForm& FormFor(const Program& program, const DrawState& state)
{
    uint32_t given = 0;
    for (uint32_t left = state.Layout ? static_cast<const KeptLayout*>(state.Layout)->Streams : 0; left; left &= left - 1)
        if (const int i = __builtin_ctz(left); state.Streams[i].Data)
            given |= 1u << i;
    if (program.Form && program.FormLayout == state.Layout && program.FormGiven == given)
        return *program.Form;
    if (!GFormsMade)
        GFormsMade = new std::unordered_map<FormKey, VertexForm, FormHash>;
    std::unordered_map<FormKey, VertexForm, FormHash>& made = *GFormsMade;
    const FormKey key = {&program, state.Layout, given};
    // (the map's nodes do not move)
    const auto found = made.find(key);
    program.Form = found != made.end() ? &found->second : &made.emplace(key, MakeForm(program, state)).first->second;
    program.FormLayout = state.Layout;
    program.FormGiven = given;
    return *program.Form;
}

// dev aid (EDAY_TIME_LOG): the time in and before each target's draws (before only when every draw is timed)
struct PassTime {
    unsigned long long In = 0, Before = 0;
    uint32_t Draws = 0;
};
std::map<uint64_t, PassTime> GPasses;
unsigned long long GPassLast;
struct PassTimed {
    PassTime* Pass = nullptr;
    unsigned long long Start = 0;
#ifdef EDAY_CENSUS
    uint64_t Began = CensusTimed::Sampled ? port::census::Now() : 0;
#endif
    explicit PassTimed(const DrawState& state)
    {
        if (!GTimeLog)
            return;
        const HostTexture *colour = static_cast<const HostTexture*>(state.Targets[0]), *depth = static_cast<const HostTexture*>(state.DepthTarget);
        const HostTexture* of = colour ? colour : depth;
        if (!of)
            return;
        // (the entries are never erased and do not move)
        static const HostTexture *lastOf, *lastColour;
        static PassTime* last;
        if (of != lastOf || colour != lastColour) {
            lastOf = of;
            lastColour = colour;
            last = &GPasses[uint64_t(colour ? 1 : 0) << 48 | uint64_t(of->Desc.Width) << 32 | uint64_t(of->Desc.Height) << 16 | of->Desc.Format];
        }
        last->Draws++;
        if (!GDrawWeight)
            return;
        Pass = last;
        Start = sceKernelGetProcessTimeWide();
        if (GTimeEach && GPassLast)
            Pass->Before += Start - GPassLast;
    }
    ~PassTimed()
    {
#ifdef EDAY_CENSUS
        if (GPassNow->Draws) {
            // (timed one in 32, counted all)
            if (Began) {
                port::census::Time(*GPassNow->Draws, (port::census::Now() - Began) * 32);
                GPassNow->Draws->Calls = GPassNow->Draws->Calls + 31;
            }
            port::census::Add(*GPassNow->Indices, GDrawCount);
        }
#endif
        if (!Pass)
            return;
        GPassLast = sceKernelGetProcessTimeWide();
        Pass->In += (GPassLast - Start) * GDrawWeight;
    }
};

// memory the gpu can read where it is
bool InGpuPools(const void* at)
{
    return (at >= GGameBlock.Base && at < GGameBlock.Base + GGameBlock.Size) || (at >= GSkinBlock.Base && at < GSkinBlock.Base + GSkinBlock.Size);
}

// vertices [first, first + count) of the draw's streams in the gpu's form
void ConvertVertices(const VertexForm& form, const DrawState& state, uint32_t first, uint32_t count, uint8_t* out)
{
    CENSUS_SCOPE("gpu/vertex", "vertices converted");
    CENSUS_ADD("gpu/vertex", "vertices converted, how many", count);
    CENSUS_ADD("gpu/vertex", "vertices converted, bytes", size_t(count) * form.Stride);
    for (const AttributeForm& attribute : form.Attributes) {
        uint8_t* to = out + attribute.To;
        if (attribute.Stream == MaxStreams) {
            for (uint32_t v = 0; v < count; v++, to += form.Stride) {
                to[0] = to[1] = to[2] = 0;
                to[3] = 255;
            }
            continue;
        }
        const Stream& stream = state.Streams[attribute.Stream];
        const uint8_t* base = static_cast<const uint8_t*>(stream.Data);
        // the vertices that lie in the stream; the rest are zero
        uint32_t inside = 0;
        if (const size_t start = size_t(first) * stream.Stride + attribute.From; start + attribute.Bytes <= stream.Size)
            inside = stream.Stride ? static_cast<uint32_t>(std::min<size_t>(count, (stream.Size - attribute.Bytes - start) / stream.Stride + 1)) : count;
        const uint8_t* from = base + size_t(first) * stream.Stride + attribute.From;
        const uint32_t words = attribute.Bytes / 4;
        const auto turn = [&](auto&& change) {
            for (uint32_t v = 0; v < inside; v++, to += form.Stride, from += stream.Stride)
                for (uint32_t i = 0; i < words; i++) {
                    uint32_t word;
                    std::memcpy(&word, from + i * 4, 4);
                    word = change(word);
                    std::memcpy(to + i * 4, &word, 4);
                }
        };
        const bool swapped = stream.BigEndian;
        // each out byte's place in the word as read, worked out once for all vertices (EDAY_NO_BYTE_PLAN: per vertex)
        static const bool perVertex = std::getenv("EDAY_NO_BYTE_PLAN") != nullptr;
        if (attribute.Type == GL_UNSIGNED_BYTE && !perVertex) {
            uint32_t shift[4] = {}, keep = 0, fixed = 0;
            bool same = true, reversed = true;
            for (uint32_t i = 0; i < 4; i++) {
                const uint32_t order = attribute.Order[i];
                if (order < 4) {
                    shift[i] = (swapped ? 3 - order : order) * 8;
                    keep |= 255u << (i * 8);
                } else if (order == 5) {
                    fixed |= (attribute.Normalized ? 255u : 1u) << (i * 8);
                }
                same = same && order < 4 && shift[i] == i * 8;
                reversed = reversed && order < 4 && shift[i] == (3 - i) * 8;
            }
            for (uint32_t v = 0; v < inside; v++, to += form.Stride, from += stream.Stride) {
                uint32_t word;
                std::memcpy(&word, from, 4);
                uint32_t out4;
                if (same)
                    out4 = word;
                else if (reversed)
                    out4 = __builtin_bswap32(word);
                else
                    out4 = ((word >> shift[0] & 255) | (word >> shift[1] & 255) << 8 | (word >> shift[2] & 255) << 16 | (word >> shift[3] & 255) << 24) & keep;
                out4 |= fixed;
                std::memcpy(to, &out4, 4);
            }
        } else if (attribute.Type == GL_UNSIGNED_BYTE) {
            for (uint32_t v = 0; v < inside; v++, to += form.Stride, from += stream.Stride) {
                uint32_t word;
                std::memcpy(&word, from, 4);
                if (swapped)
                    word = __builtin_bswap32(word);
                uint32_t out4 = 0;
                for (int i = 0; i < 4; i++) {
                    const uint32_t order = attribute.Order[i];
                    out4 |= (order < 4 ? word >> (order * 8) & 255 : order == 5 ? (attribute.Normalized ? 255u : 1u) : 0u) << (i * 8);
                }
                std::memcpy(to, &out4, 4);
            }
        } else if (!swapped) {
            turn([](uint32_t w) { return w; });
        } else if (attribute.Swap == 4) {
            turn([](uint32_t w) { return __builtin_bswap32(w); });
        } else {
            turn([](uint32_t w) { return (w & 0x00ff00ffu) << 8 | (w >> 8 & 0x00ff00ffu); });
        }
        for (uint32_t v = inside; v < count; v++, to += form.Stride)
            std::memset(to, 0, attribute.Bytes);
    }
}

// a converted copy of one stream that keeps its contents
// a buffer that changes all the time is not kept. one that changed often once, as a level came in, gets another try after 300 frames
template <class T> bool ChangesTooOften(T& kept)
{
    kept.Changes = GFrame - kept.ChangedAt > 300 ? 1 : kept.Changes + 1;
    return kept.Changes > 8;
}

struct KeptVertices {
    uint8_t* Data = nullptr;
    size_t Bytes = 0;
    uint32_t Generation = 0;
    uint32_t Changes = 0;
    uint32_t ChangedAt = 0; // the frame it was last made anew
};
using VertexKey = std::tuple<uint64_t, const void*, uint32_t, uint32_t, uint32_t>;
std::map<VertexKey, KeptVertices> GVertices;

struct KeptIndices {
    GLuint Buffer = 0;
    uint32_t Generation = 0;
    size_t Size = 0;
    uint32_t Changes = 0;
    uint32_t ChangedAt = 0; // the frame it was last made anew
};
std::unordered_map<uint64_t, KeptIndices> GIndices;
// the last draw's entry, for the next draw of the same buffer (nodes do not move; ForgetBuffer drops it with its entry)
uint64_t GLastIndexId;
KeptIndices* GLastIndices;
size_t GIndexCopies; // bytes of index buffers that have a copy of vitaGL's now

// sets everything of a draw but its vertices; null when it is not drawn
// the chain of plain DrawIndexedBuffer draws: the last one's program, whose textures are in the units and whose vertices are
// bound for as long as nothing else was drawn
struct DrawChain {
    Program* Of = nullptr;  // the last plain draw's program
    uint64_t Reads = 0;     // ReadsOf the draw it was looked up for
    Program* Set = nullptr; // the program Prepare last set textures for
    const VertexForm* Form = nullptr;
    int32_t Base = 0;
    bool Plain = false; // the draw now in Prepare is one of the chain
    bool Wide = false;       // Form was set for 32 bit indices
    bool FormDirect = false; // Form was set by a direct draw
    bool Direct = false; // the last draw set its textures and vertices in the gxm alone: vitaGL's units and arrays are older
    const SceGxmFragmentProgram* Fragment = nullptr; // of a direct draw
    const SceGxmVertexProgram* Vertex = nullptr;     // the one Form was set with, when FormDirect
} GChain;

// draws given to the gxm without vitaGL: it compares and sets everything of a draw again, 54 to 91 us of the console's cpu each. the
// first draw of a program, blending and scene goes through vitaGL, which makes the programs and opens the scene; those after it take
// the programs from here and set only their constants, textures and vertices. vitaGL's calls after them go through the same filter
// (VitaGxmFilter), so each side knows what the other left in the context.
constexpr uint32_t OwnCopy = 3;
struct GxmVertices {
    const VertexForm* Form = nullptr;
    uint32_t Where = 0; // two bits a stream: 1 where the game's buffer is, 2 a kept copy; OwnCopy for the draw's own
    bool Wide = false; // for 32 bit indices
    uint32_t Strides[GpuStreams] = {};
    int8_t Slots[GpuStreams + 1] = {-1, -1, -1, -1, -1}; // the gxm's streams of them and of the attributes nobody gives
    SceGxmVertexProgram* Program = nullptr;
};
struct GxmProgram {
    const SceGxmProgram* Vertex = nullptr;
    const SceGxmProgram* Pixel = nullptr;
    SceGxmShaderPatcherId Id = nullptr;
    uint32_t VertexBytes = 0, PixelBytes = 0;                 // of the default uniform buffers
    const void *VertexMemory = nullptr, *PixelMemory = nullptr; // vitaGL's copies of them, which SendFloats writes
    int16_t Registers[16];
    int8_t Units[MaxSamplers]; // the gxm's texture of each sampler, -1 for none
    struct Blend {
        uint32_t Info;
        uint8_t Float; // is_fbo_float: 1 four half floats, 2 one 32-bit float (each its own output format)
        const SceGxmFragmentProgram* Program;
    };
    std::vector<Blend> Blends;
    std::vector<GxmVertices> Forms;
    // the uniform buffers last made of them, good for a frame and while nothing is written past this record
    const void *VertexSent = nullptr, *PixelSent = nullptr;
    uint32_t SentFrame = ~0u, SentCollections = 0;
};

// the bases and strides a draw's streams are read from (ResolveKept, or a copy of its own)
struct StreamPlaces {
    uint32_t Where = 0;
    const uint8_t* Bases[GpuStreams] = {};
    uint32_t Strides[GpuStreams] = {};
    const VertexForm* Read = nullptr; // the form with To as the places in those strides
};

bool DirectDraws()
{
    static int offState = -1;
    if (__builtin_expect(offState < 0, 0))
        offState = std::getenv("EDAY_NO_DIRECT") || std::getenv("EDAY_STEPS") || std::getenv("EDAY_BLACKOUT") ? 1 : 0;
    return !offState;
}

// whether the context's two shaders are this program's. vitaGL sets the pixel shader first and the vertex shader later, and can leave a
// draw out between the two or before both: then the context still holds another program's
bool HoldsProgram(const Program& program, const SceGxmProgram* vertex, const SceGxmProgram* pixel, const SceGxmFragmentProgram* fragment)
{
    if (!vertex || !pixel || !GxmMadeFor(fragment, vertex))
        return false;
    if (program.Gxm)
        return program.Gxm->Vertex == vertex && program.Gxm->Pixel == pixel;
    // (a uniform's parameter lies inside the shader it is of)
    const auto inside = [](const SceGxmProgram* shader, const void* at) {
        const uintptr_t from = reinterpret_cast<uintptr_t>(shader), place = reinterpret_cast<uintptr_t>(at);
        return place >= from && place < from + sceGxmProgramGetSize(shader);
    };
    const auto own = [&](GLint location) {
        if (location == -1)
            return true;
        const VglUniform* const u = UniformOf(location);
        return (u->Vertex && inside(vertex, u->Parameter)) || (u->Fragment && inside(pixel, u->Parameter));
    };
    return own(program.VertexConstants) && own(program.PixelConstants) && own(program.Place) && own(program.Alpha) && own(program.Scale);
}

// after vitaGL drew with a program: what the next draws with it need
void LearnProgram(Program* program)
{
    if (!DirectDraws() || !program || program->Direct <= 0 || program->Textures >> 16 || !GxmInScene() || cur_program != program->Id)
        return;
    const SceGxmVertexProgram* vertex;
    const SceGxmFragmentProgram* fragment;
    GxmPrograms(&vertex, &fragment);
    if (!vertex || !fragment)
        return;
    const uint8_t isFloat = is_fbo_float;
    if (program->Gxm) {
        for (const GxmProgram::Blend& b : program->Gxm->Blends)
            if (b.Info == blend_info && b.Float == isFloat)
                return;
    } else if (program->GxmTried) {
        return;
    }
    if (!HoldsProgram(*program, sceGxmVertexProgramGetProgram(vertex), sceGxmFragmentProgramGetProgram(fragment), fragment)) {
        static uint32_t told;
        if (told++ < 20)
            vita::Log("direct draws: program %u not learned, the context holds another's shaders (%s)", unsigned(program->Id), program->Gxm ? "a new blend" : "its first draw");
        return;
    }
    if (!program->GxmTried) {
        program->GxmTried = true;
        GxmProgram made;
        made.Vertex = sceGxmVertexProgramGetProgram(vertex);
        made.Pixel = sceGxmFragmentProgramGetProgram(fragment);
        if (!made.Vertex || !made.Pixel || program->Attributes.size() > 16)
            return;
        made.VertexBytes = sceGxmProgramGetDefaultUniformBufferSize(made.Vertex);
        made.PixelBytes = sceGxmProgramGetDefaultUniformBufferSize(made.Pixel);
        const auto base = [&made](GLint location, const char* name) {
            if (location == -1)
                return;
            const VglUniform* u = UniformOf(location);
            const SceGxmProgramParameter* at = u->Vertex ? sceGxmProgramFindParameterByName(made.Vertex, name) : nullptr;
            if (at)
                made.VertexMemory = static_cast<const uint8_t*>(u->Vertex) - sceGxmProgramParameterGetResourceIndex(at) * 4;
            at = u->Fragment ? sceGxmProgramFindParameterByName(made.Pixel, name) : nullptr;
            if (at)
                made.PixelMemory = static_cast<const uint8_t*>(u->Fragment) - sceGxmProgramParameterGetResourceIndex(at) * 4;
        };
        base(program->VertexConstants, "vertexConstants");
        base(program->PixelConstants, "pixelConstants");
        base(program->Place, "u_place");
        base(program->Clip, "u_clip");
        base(program->ViewInv, "u_viewInv");
        for (const auto& item : program->ViewSizes)
            base(item.second, ("tv" + std::to_string(item.first)).c_str());
        base(program->Alpha, "u_alpha");
        base(program->Bias, "u_bias");
        base(program->Scale, "u_scale");
        base(program->BlendScale, "u_blendScale");
        base(program->BlendAdd, "u_blendAdd");
        for (const auto& item : program->Bools)
            base(item.second, ("b" + std::to_string(item.first)).c_str());
        for (const auto& item : program->Sizes)
            base(item.second, ("ts" + std::to_string(item.first)).c_str());
        if ((made.VertexBytes && !made.VertexMemory) || (made.PixelBytes && !made.PixelMemory))
            return;
        for (int8_t& unit : made.Units)
            unit = -1;
        for (uint32_t i = 0; i < 16; i++)
            if (program->Textures >> i & 1)
                if (const SceGxmProgramParameter* at = sceGxmProgramFindParameterByName(made.Pixel, ("t" + std::to_string(i)).c_str()))
                    made.Units[i] = static_cast<int8_t>(sceGxmProgramParameterGetResourceIndex(at));
        for (uint32_t i = 0; i < program->Attributes.size(); i++) {
            const SceGxmProgramParameter* at = sceGxmProgramFindParameterByName(made.Vertex, ("a" + std::to_string(program->Attributes[i])).c_str());
            made.Registers[i] = at ? static_cast<int16_t>(sceGxmProgramParameterGetResourceIndex(at)) : -1;
        }
        if (sceGxmShaderPatcherRegisterProgram(gxm_shader_patcher, made.Vertex, &made.Id) < 0)
            return;
        program->Gxm = new GxmProgram(std::move(made));
        CENSUS_HOLD("gpu/direct", "programs known", 1);
    }
    if (!program->Gxm)
        return;
    program->Gxm->Blends.push_back({blend_info, isFloat, fragment});
}

}

// dev aid (EDAY_PAIR_LOG): a vertex and a pixel program drawn together for the first time, and whether they were made for each other
uint32_t TakeDepthReadBreaks() { return std::exchange(GDepthReadBreaks, 0u); }
void TellPair(const SceGxmProgram* vertex, const SceGxmProgram* pixel)
{
    GLuint ofVertex = 0, ofPixel = 0, ofBoth = 0;
    for (const auto& item : GPrograms) {
        const GxmProgram* const g = item.second.Gxm;
        if (!g)
            continue;
        if (g->Vertex == vertex)
            ofVertex = item.second.Id;
        if (g->Pixel == pixel)
            ofPixel = item.second.Id;
        if (g->Vertex == vertex && g->Pixel == pixel)
            ofBoth = item.second.Id;
    }
    vita::Log("pair: vertex of program %u, pixel of %u, both %u; vitaGL's program %u, ours %u, frame %u", unsigned(ofVertex), unsigned(ofPixel), unsigned(ofBoth), unsigned(cur_program),
              unsigned(GUsedProgram), unsigned(vgl_framecount));
}

namespace {

// the fragment program of a draw that can go to the gxm now; null when vitaGL has to make it or to open the scene
const SceGxmFragmentProgram* DirectFragment(const Program& program)
{
    if (!program.Gxm || in_use_framebuffer != active_write_fb || dirty_framebuffer || dirty_query || !GxmInScene())
        return nullptr;
    const uint8_t isFloat = is_fbo_float;
    for (const GxmProgram::Blend& b : program.Gxm->Blends)
        if (b.Info == blend_info && b.Float == isFloat)
            return b.Program;
    return nullptr;
}

// vitaGL's record of a texture by its name (the records do not move). unit 0 is nobody's (GUnits)
SceGxmTexture* GxmTextureOf(GLenum target, GLuint id)
{
    static std::vector<SceGxmTexture*> known;
    if (id >= known.size())
        known.resize(id + 256);
    SceGxmTexture*& at = known[id];
    if (!at) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(target, id);
        at = vglGetGxmTexture(target);
    }
    return at;
}

// streams that were not kept since the last present line, by reason
struct NotKept {
    uint32_t NoId, NoRoom, Changed, NoMemory;
} GNotKept;
// bytes of vertices converted into kept copies since the start, by why their buffer is not read where it is
struct CopiedFor {
    size_t Order, Place, Stride;
} GCopiedFor;

// bytes taken from the frame's memory since the last present line, by what for
struct PoolUse {
    uint32_t VertexConstants, PixelConstants, Vertices, Indices, Copies;
    uint32_t Whole; // vertex constant copies of all 256 registers
} GPoolUse;

// the constants, once the programs are set; what SendFloats changed lies in vitaGL's copy. current: the context has this program's
// false when there is no memory for them: the draw is left out
bool SendDirectConstants(const Program& program, bool current)
{
    GxmProgram& g = *program.Gxm;
    const bool kept = g.SentFrame == vgl_framecount && g.SentCollections == GCollections;
    const auto none = [&g] {
        g.SentFrame = ~0u;
        static uint32_t told;
        if (told++ < 8)
            vita::Log("direct draws: no memory for a draw's constants: left out");
        return false;
    };
    if (g.VertexBytes && (dirty_shader_vert_unifs || !kept || !current)) {
        if (dirty_shader_vert_unifs || !kept) {
            void* const to = vglReserveUniformCircularPoolBuffer(g.VertexBytes);
            if (!to)
                return none();
            std::memcpy(to, g.VertexMemory, g.VertexBytes);
            GPU_TALLY("gpu/direct", "bytes of constants copied", g.VertexBytes);
            GPoolUse.VertexConstants += g.VertexBytes;
            GPoolUse.Whole += g.VertexBytes >= 4096;
            g.VertexSent = to;
        }
        sceGxmSetVertexDefaultUniformBuffer(gxm_context, g.VertexSent);
    }
    if (g.PixelBytes && (dirty_shader_frag_unifs || !kept || !current)) {
        if (dirty_shader_frag_unifs || !kept) {
            void* const to = vglReserveUniformCircularPoolBuffer(g.PixelBytes);
            if (!to)
                return none();
            std::memcpy(to, g.PixelMemory, g.PixelBytes);
            GPU_TALLY("gpu/direct", "bytes of constants copied", g.PixelBytes);
            GPoolUse.PixelConstants += g.PixelBytes;
            g.PixelSent = to;
        }
        sceGxmSetFragmentDefaultUniformBuffer(gxm_context, g.PixelSent);
    }
    g.SentFrame = vgl_framecount;
    g.SentCollections = GCollections;
    dirty_shader_vert_unifs = dirty_shader_frag_unifs = GL_FALSE;
    return true;
}

// the patcher made no program for want of room: TrimPrograms lets go of old ones at the frame's end
bool GPatcherRefused;

// the vertex program for a form read from these places; null when the gxm makes none
const GxmVertices* DirectForm(const Program& program, const VertexForm& form, const StreamPlaces& places, bool wide = false)
{
    GxmProgram& g = *program.Gxm;
    for (const GxmVertices& v : g.Forms)
        if (v.Form == &form && v.Where == places.Where && v.Wide == wide && std::equal(v.Strides, v.Strides + GpuStreams, places.Strides))
            return v.Program ? &v : nullptr;
    if (!places.Read)
        return nullptr;
    GxmVertices made;
    made.Form = &form;
    made.Where = places.Where;
    made.Wide = wide;
    SceGxmVertexAttribute attributes[16];
    SceGxmVertexStream streams[GpuStreams + 1];
    std::memset(attributes, 0, sizeof(attributes));
    std::memset(streams, 0, sizeof(streams));
    uint32_t count = 0, used = 0;
    for (uint32_t n = 0; n < GpuStreams; n++)
        made.Strides[n] = places.Strides[n];
    for (uint32_t i = 0; i < form.Attributes.size() && i < program.Attributes.size(); i++) {
        if (g.Registers[i] < 0)
            continue;
        const AttributeForm& a = places.Read->Attributes[i];
        const bool own = places.Where == OwnCopy; // (one stream, the missing attributes are in it)
        const uint32_t from = own ? 0 : a.Stream == MaxStreams ? GpuStreams : a.Stream;
        if (made.Slots[from] < 0) {
            streams[used].stride = static_cast<uint16_t>(from == GpuStreams ? 0 : places.Strides[from]);
            streams[used].indexSource = wide ? SCE_GXM_INDEX_SOURCE_INDEX_32BIT : SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
            made.Slots[from] = static_cast<int8_t>(used++);
        }
        SceGxmVertexAttribute& to = attributes[count++];
        to.streamIndex = static_cast<uint16_t>(made.Slots[from]);
        to.offset = static_cast<uint16_t>(from == GpuStreams ? 0 : a.To);
        to.componentCount = static_cast<uint8_t>(a.Size);
        to.regIndex = static_cast<uint16_t>(g.Registers[i]);
        to.format = static_cast<uint8_t>(a.Type == GL_FLOAT ? SCE_GXM_ATTRIBUTE_FORMAT_F32
                                         : a.Type == GL_HALF_FLOAT ? SCE_GXM_ATTRIBUTE_FORMAT_F16
                                         : a.Type == GL_SHORT ? SCE_GXM_ATTRIBUTE_FORMAT_S16
                                         : a.Normalized ? SCE_GXM_ATTRIBUTE_FORMAT_U8N : SCE_GXM_ATTRIBUTE_FORMAT_U8);
    }
    const int result = sceGxmShaderPatcherCreateVertexProgram(gxm_shader_patcher, g.Id, attributes, count, streams, used, &made.Program);
    if (result < 0) {
        made.Program = nullptr;
        GPatcherRefused = true;
        static uint32_t told;
        if (told++ < 20) {
            vita::Log("direct draws: no vertex program for program %u: 0x%08x", unsigned(program.Id), unsigned(result));
            LogPatcher("at a failure");
        }
    }
    CENSUS_HOLD("gpu/direct", "vertex programs made", 1);
    g.Forms.push_back(made);
    return made.Program ? &g.Forms.back() : nullptr;
}

// the vertex program and streams of a draw; false when there is no memory for the missing attributes
bool GiveVertices(const SceGxmVertexProgram* vertex, const int8_t (&slots)[GpuStreams + 1], const uint8_t* const (&bases)[GpuStreams], const uint32_t (&strides)[GpuStreams], int32_t baseVertex)
{
    sceGxmSetVertexProgram(gxm_context, vertex);
    GChain.Vertex = vertex;
    for (uint32_t n = 0; n < GpuStreams; n++)
        if (slots[n] >= 0)
            sceGxmSetVertexStream(gxm_context, static_cast<unsigned>(slots[n]), bases[n] + int64_t(baseVertex) * strides[n]);
    if (slots[GpuStreams] >= 0) {
        // (0, 0, 0, 1) for the attributes nobody gives
        static uint8_t* none;
        if (!none) {
            none = static_cast<uint8_t*>(vglAlloc(16, VGL_MEM_RAM));
            if (!none)
                return false;
            const uint8_t one[4] = {0, 0, 0, 255};
            std::memcpy(none, one, 4);
        }
        sceGxmSetVertexStream(gxm_context, static_cast<unsigned>(slots[GpuStreams]), none);
    }
    return true;
}

// the draw now in Prepare: whether it may go to the gxm (its caller can send it so), and whether Prepare set it up that way
struct DirectDraw {
    bool Wanted = false, Taken = false;
    bool Current = false; // the context has the program's constants but for what is marked changed
} GDirect;

Program* Prepare(const DrawState& state)
{
    Open();
    HostTexture* colour = static_cast<HostTexture*>(state.Targets[0]);
    HostTexture* target = colour ? colour : static_cast<HostTexture*>(state.DepthTarget);
    if (!target) {
        GSkipped++;
        vita::LeaveOut(vita::LeftOut::NoTarget, ShaderId(state.PixelShader));
        GPU_TALLY("gpu/draw", "draws left out: no target", 1);
        return nullptr;
    }
    StampView(colour);
    StampView(static_cast<HostTexture*>(state.DepthTarget));
    if (GGaugingDraws && NextGroup(state)) {
        GUsedProgram = 0;
        GSet.Known = false;
        GChain.Set = nullptr;
        GChain.Form = nullptr;
    }
    Timed timed(1);
    // (the same shaders with other textures may need another program: ReadsOf)
    const bool mayShare = GChain.Plain && GShares.Program && GChain.Of && !Step();
    const uint64_t reads = mayShare && GShares.Textures ? GChain.Reads : ReadsOf(state);
    Program* program = mayShare && reads == GChain.Reads ? GChain.Of : nullptr;
    const bool stateSame = GSet.At == GStateAt || std::memcmp(&GSet.State, &state.State, sizeof(GSet.State)) == 0;
    if (stateSame)
        GSet.At = GStateAt;
    uint32_t look = stateSame ? GSet.Look : 0;
    if (!program) {
        if (!look)
            look = LookOf(state.State);
        if (stateSame)
            GSet.Look = look;
        program = ProgramFor(state, look, reads);
    }
    if (program)
        program->Used = GFrame;
    if (GChain.Plain) {
        GChain.Of = program;
        GChain.Reads = reads;
    }
    Program* const setBefore = GChain.Set;
    // dev aid: EDAY_SKIP_PS=n,n compiles but leaves out the draws with those pixel shaders, EDAY_SKIP_WIDTH=n those into targets that wide
    static std::vector<int> skipPixels;
    static int skipWidth;
    static bool skipRead;
    if (__builtin_expect(!skipRead, 0)) {
        for (const char* at = std::getenv("EDAY_SKIP_PS"); at && *at; at += *at == ',')
            skipPixels.push_back(int(std::strtol(at, const_cast<char**>(&at), 10)));
        skipWidth = std::getenv("EDAY_SKIP_WIDTH") ? std::atoi(std::getenv("EDAY_SKIP_WIDTH")) : -1;
        skipRead = true;
    }
    if (__builtin_expect(!skipPixels.empty() || skipWidth >= 0, 0)) {
        const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader);
        if ((pixel && std::find(skipPixels.begin(), skipPixels.end(), int(pixel->Id)) != skipPixels.end()) || (int(target->Desc.Width) == skipWidth && target->Desc.Height == 256)) {
            GChain.Of = GChain.Set = nullptr;
            GChain.Form = nullptr;
            GSkipped++;
            return nullptr;
        }
    }
    GChain.Set = nullptr;
    timed.To(2);
    // targets the last draw's, with nothing else in between: the gl holds what GApplied says
    bool targetsSame = GSet.Known && GSet.Colour == state.Targets[0] && GSet.Depth == state.DepthTarget && GSet.Coloured == (state.PixelShader != nullptr) && !Step();
    bool same = targetsSame && stateSame;
    // (a clear that still waits on something it reads comes before its target is bound: that is another scene)
    if (__builtin_expect(program && GHeldCount, 0))
        for (uint32_t i = 0; i < MaxSamplers; i++)
            if (i >= 16 || (program->Textures >> i & 1))
                if (HostTexture* const read = Read(static_cast<HostTexture*>(state.Textures[i])); read && read != colour && ShowHeldToRead(read))
                    targetsSame = same = false;
    // (a depth resolved in place is read from a scene begun after it, one that loads and stores it: vitaGL's way for the same
    // framebuffer. a scene that ended in between does not count, for it may have left the depth unstored, and the emulator never shows that)
    if (__builtin_expect(program && GDepthOwed, 0))
        for (uint32_t left = program->Textures & 0xffff; left && GDepthOwed; left &= left - 1)
            if (Read(static_cast<HostTexture*>(state.Textures[__builtin_ctz(left)])) == GDepthOwed) {
                dirty_framebuffer = GL_TRUE;
                GDepthScene = nullptr;
                targetsSame = same = false;
                GSet.Known = false;
                GTexturesAt++;
                GDepthOwed = nullptr;
                GDepthReadBreaks++;
            }
    // (another scene has none of the vertices the last one was given)
    if (!targetsSame)
        GChain.Form = nullptr;
    if (!program || (!targetsSame && !BindTargets(colour, static_cast<HostTexture*>(state.DepthTarget)))) {
        GSkipped++;
        // (the next draw may share this one's streams, which were never given)
        GChain.Form = nullptr;
        if (const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader); !program && pixel && pixel->Own)
            pixel->LeftOut++;
        vita::LeaveOut(program ? vita::LeftOut::TargetNotBound : vita::LeftOut::NoProgram, ShaderId(state.PixelShader));
        GPU_TALLY("gpu/draw", "draws left out: no program yet, or the target is not there", 1);
        return nullptr;
    }
    if (!targetsSame)
        GTexturesAt++;
    if (GGaugingDraws)
        NoteGroup(state, program->Textures);
#ifdef EDAY_CENSUS
    GPU_TALLY("gpu/draw", "draws that blend", state.State.AlphaBlend);
    GPU_TALLY("gpu/draw", "draws with an alpha test (discard)", state.State.AlphaTest);
    GPU_TALLY("gpu/draw", "draws with a partial colour mask", state.State.ColorWrite[0] != 0 && state.State.ColorWrite[0] != 0xf);
    GPU_TALLY("gpu/draw", "draws of depth alone", !state.Targets[0] || !state.PixelShader);
    GPU_TALLY("gpu/draw", "vertices or indices", GDrawCount);
#endif
    const RenderState& r = state.State;
    const float width = r.Viewport[2] != 0.f ? r.Viewport[2] : float(GameWidth(target));
    const float height = r.Viewport[3] != 0.f ? r.Viewport[3] : float(GameHeight(target));
    uint32_t mask = colour && state.PixelShader ? (Step() >= 4 && Step() < 9 ? 0xf : r.ColorWrite[0]) : 0;
    // the blend factors, and the shader's constants when its program does a constant factor
    xenos::ConstantBlend constantBlend{false, {1.f, 1.f, 1.f, 1.f}, {0.f, 0.f, 0.f, 0.f}, r.SrcBlend, r.DestBlend,
                                       r.SeparateAlpha ? r.SrcBlendAlpha : r.SrcBlend, r.SeparateAlpha ? r.DestBlendAlpha : r.DestBlend};
    // dev aid: EDAY_WATCH_CONSTANTS=1 names the draws whose pixel shader reads a constant that is no number or out of all
    // measure (over 50 for a skinned thing, 100,000 for the rest), once for each shader and register
    static const bool watch = std::getenv("EDAY_WATCH_CONSTANTS") != nullptr;
    if (__builtin_expect(watch, 0) && state.PixelShader && state.PixelConstants) {
        const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader);
        const HostShader* const vertex = static_cast<const HostShader*>(state.VertexShader);
        static std::set<std::pair<uint64_t, uint32_t>> told;
        // (and the small textures of a skinned thing: one whose fine levels never came, with its first bytes)
        static std::set<std::pair<GLuint, uint32_t>> small;
        for (uint32_t left = vertex && vertex->PreSkinned ? pixel->Textures & 0xffff : 0; left && small.size() < 80; left &= left - 1) {
            const uint32_t sampler = uint32_t(__builtin_ctz(left));
            const HostTexture* const bound = static_cast<const HostTexture*>(state.Textures[sampler]);
            if (!bound || bound->Desc.RenderTarget || std::max(bound->Desc.Width, bound->Desc.Height) > 64 || !small.insert({bound->Id, bound->Desc.Width}).second)
                continue;
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, bound->Id);
            uint32_t words[4] = {};
            const VglTextureHead* const head = bound->Desc.Cube ? nullptr : HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
            if (head && head->Data)
                std::memcpy(words, head->Data, sizeof(words));
            GSet.Known = false;
            vita::Log("small texture on a skinned thing: f%u%s sampler %u: id %u %ux%u f%u levels %u filled %d lent %d, starts %08x %08x %08x %08x", unsigned(pixel->Id),
                      pixel->Merged ? " joined" : "", unsigned(sampler), unsigned(bound->Id), unsigned(bound->Desc.Width), unsigned(bound->Desc.Height), unsigned(bound->Desc.Format),
                      unsigned(bound->Desc.Levels), int(bound->Filled), int(bound->Lent != nullptr), unsigned(words[0]), unsigned(words[1]), unsigned(words[2]), unsigned(words[3]));
        }
        // EDAY_WATCH_CONSTANTS=2: the first level of every texture a skinned thing is drawn with, a file each (skintex-*.bin: the
        // memory as the gpu reads it), to be looked at as pictures
        static const bool dumps = std::atoi(std::getenv("EDAY_WATCH_CONSTANTS")) == 2;
        static std::set<const void*> written;
        for (uint32_t left = dumps && vertex && vertex->PreSkinned && GFrame > 600 ? pixel->Textures & 0xffff : 0; left && written.size() < 160; left &= left - 1) {
            const uint32_t sampler = uint32_t(__builtin_ctz(left));
            const HostTexture* const bound = static_cast<const HostTexture*>(state.Textures[sampler]);
            if (!bound || bound->Desc.RenderTarget || bound->Desc.Cube || bound->Desc.Width < 64 || bound->Desc.Width * bound->Desc.Height > 1024 * 1024)
                continue;
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, bound->Id);
            GSet.Known = false;
            const SceGxmTexture* const gxm = vglGetGxmTexture(GL_TEXTURE_2D);
            const void* const data = gxm ? sceGxmTextureGetData(gxm) : nullptr;
            if (!data || !written.insert(data).second)
                continue;
            const uint32_t format = bound->Desc.Format & 0x3f;
            const size_t bytes = size_t(bound->Desc.Width) * bound->Desc.Height / (format == 18 ? 2 : 1);
            char path[128];
            std::snprintf(path, sizeof(path), "ux0:data/emergenceday/skintex-%u-f%u-s%u-id%u-%ux%u-t%u-g%x.bin", unsigned(GFrame), unsigned(pixel->Id), unsigned(sampler),
                          unsigned(bound->Id), unsigned(bound->Desc.Width), unsigned(bound->Desc.Height), unsigned(format), unsigned(sceGxmTextureGetFormat(gxm)));
            if (format == 18 || format == 19 || format == 20 || format == 49)
                if (std::FILE* const file = std::fopen(path, "wb")) {
                    std::fwrite(data, 1, bytes, file);
                    std::fclose(file);
                }
        }
        // EDAY_WATCH_CONSTANTS=3: every draw of one frame in 900 whose thing is skinned and has ten textures or more (the faces): its
        // constants, and the pictures it reads that were drawn. 4: also takes their parts away by turns of four seconds, all of
        // them there, then only the first draws, then only the lights that are added
        static const int faces = std::atoi(std::getenv("EDAY_WATCH_CONSTANTS"));
        if (faces >= 3 && vertex && (vertex->PreSkinned || pixel->Merged) && __builtin_popcount(pixel->Textures & 0xffff) >= 10) {
            if (faces == 4 && mask) {
                static uint64_t turn = ~0ull;
                const uint64_t now = sceKernelGetProcessTimeWide() / 4000000;
                if (now != turn) {
                    turn = now;
                    vita::Log("face: turn %u, %s", unsigned(now % 3), now % 3 == 0 ? "all" : now % 3 == 1 ? "first draws only" : "added lights only");
                }
                if (now % 3 && (r.AlphaBlend != 0) == (now % 3 == 1))
                    mask = 0;
            }
            if (GFrame % 900 == 0) {
                vita::Log("face: f%u%s (%llx) with v%u, %u constants, textures %x, blend %d %u/%u, stride %u from %p", unsigned(pixel->Id), pixel->Merged ? " joined" : "",
                          static_cast<unsigned long long>(pixel->Content), unsigned(vertex->Id), unsigned(program->PixelCount), unsigned(pixel->Textures & 0xffff),
                          int(r.AlphaBlend), unsigned(r.SrcBlend), unsigned(r.DestBlend), unsigned(state.Streams[0].Stride), state.Streams[0].Data);
                for (uint32_t left = pixel->Textures & 0xffff; left; left &= left - 1) {
                    const uint32_t sampler = uint32_t(__builtin_ctz(left));
                    const HostTexture* const bound = static_cast<const HostTexture*>(state.Textures[sampler]);
                    vita::Log("  face f%u t%u: id %u %ux%u f%u%s", unsigned(pixel->Id), unsigned(sampler), bound ? unsigned(bound->Id) : 0u, bound ? unsigned(bound->Desc.Width) : 0u,
                              bound ? unsigned(bound->Desc.Height) : 0u, bound ? unsigned(bound->Desc.Format & 0x3f) : 0u, bound && bound->Desc.RenderTarget ? " drawn" : "");
                }
                for (uint32_t i = 0; i < program->PixelCount; i++) {
                    const uint32_t reg = i < program->PixelMap.size() ? program->PixelMap[i] : i;
                    const float* const v = state.PixelConstants + reg * 4;
                    vita::Log("  face f%u c[%u] = register %u: %g %g %g %g", unsigned(pixel->Id), unsigned(i), unsigned(reg), double(v[0]), double(v[1]), double(v[2]), double(v[3]));
                }
            }
        }
        const float most = vertex && vertex->PreSkinned ? 50.f : 100000.f;
        for (uint32_t i = 0; i < program->PixelCount && told.size() < 120; i++) {
            const uint32_t reg = program->PixelMap.empty() ? i : i < program->PixelMap.size() ? program->PixelMap[i] : i;
            const float* const c = state.PixelConstants + reg * 4;
            bool odd = false;
            for (int k = 0; k < 4; k++)
                odd = odd || !(std::fabs(c[k]) <= most);
            if (odd && told.insert({pixel->Content, reg}).second)
                vita::Log("odd constant: pixel shader f%u (%llx) with v%u%s, register %u = %g %g %g %g", unsigned(pixel->Id), static_cast<unsigned long long>(pixel->Content),
                          vertex ? unsigned(vertex->Id) : 0u, vertex && vertex->PreSkinned ? " skinned" : "", unsigned(reg), double(c[0]), double(c[1]), double(c[2]), double(c[3]));
        }
    }
    if (r.AlphaBlend && program->BlendScale != -1)
        if (const xenos::ConstantBlend resolved = BlendFor(state); resolved.Shader)
            constantBlend = resolved;
    if (same) {
        GSameState++;
        GPU_TALLY("gpu/draw", "draws with the state of the one before", 1);
    } else {
    // only the groups that differ from the last draw's are given again (each gl call here is one or more gxm calls)
    const bool known = targetsSame;
    const AppliedState& was = GApplied;
    AppliedState now;
    std::memset(&now, 0, sizeof(now));
    now.View[0] = static_cast<GLint>(r.Viewport[0]);
    now.View[1] = static_cast<GLint>(r.Viewport[1]);
    now.View[2] = static_cast<GLsizei>(width);
    now.View[3] = static_cast<GLsizei>(height);
    // (a screen sized picture is drawn in its top left part)
    if (target->View) {
        now.View[0] = ViewPixels(now.View[0], GViewX);
        now.View[1] = ViewPixels(now.View[1], GViewY);
        now.View[2] = std::max(1, ViewPixels(now.View[2], GViewX));
        now.View[3] = std::max(1, ViewPixels(now.View[3], GViewY));
    }
    now.Range[0] = r.Viewport[4];
    now.Range[1] = r.Viewport[2] != 0.f ? r.Viewport[5] : 1.f;
    now.Depth = r.ZEnable && state.DepthTarget;
    if (now.Depth) {
        now.DepthFunc = CompareOf(r.ZFunc);
        now.DepthWrite = r.ZWrite;
    }
    now.Stencil = r.StencilEnable && state.DepthTarget;
    now.TwoSided = false;
    if (now.Stencil) {
        now.StencilFunc = CompareOf(r.StencilFunc);
        now.StencilRef = static_cast<GLint>(r.StencilRef & 0xff);
        now.StencilMask = r.StencilMask & 0xff;
        now.StencilOps[0] = StencilOf(r.StencilFail);
        now.StencilOps[1] = StencilOf(r.StencilZFail);
        now.StencilOps[2] = StencilOf(r.StencilPass);
        now.StencilWrite = r.StencilWriteMask & 0xff;
        now.TwoSided = r.StencilTwoSided;
        if (now.TwoSided) {
            now.BackFunc = CompareOf(r.BackStencilFunc);
            now.BackRef = static_cast<GLint>(r.BackStencilRef & 0xff);
            now.BackMask = r.BackStencilMask & 0xff;
            now.BackOps[0] = StencilOf(r.BackStencilFail);
            now.BackOps[1] = StencilOf(r.BackStencilZFail);
            now.BackOps[2] = StencilOf(r.BackStencilPass);
            now.BackWrite = r.BackStencilWriteMask & 0xff;
        }
    }
    {
        const bool marks = now.Stencil && ((now.StencilWrite && (now.StencilOps[0] != GL_KEEP || now.StencilOps[1] != GL_KEEP || now.StencilOps[2] != GL_KEEP)) ||
                                           (now.TwoSided && now.BackWrite && (now.BackOps[0] != GL_KEEP || now.BackOps[1] != GL_KEEP || now.BackOps[2] != GL_KEEP)));
        const bool writes = marks || (now.Depth && now.DepthWrite);
        SceneDepth(writes || (now.Depth && now.DepthFunc != GL_ALWAYS) || (now.Stencil && now.StencilFunc != GL_ALWAYS), writes);
    }
    // targets are drawn upside down, which turns the winding round
    now.Cull = r.CullMode == 2 || r.CullMode == 6;
    if (now.Cull)
        now.CullFace = r.CullMode == 2 ? GL_FRONT : GL_BACK;
    now.Blend = r.AlphaBlend;
    if (now.Blend) {
        now.Blends[0] = BlendOf(constantBlend.Src, r.BlendFactor, false);
        now.Blends[1] = BlendOf(constantBlend.Dest, r.BlendFactor, false);
        now.Blends[2] = BlendOf(constantBlend.SrcAlpha, r.BlendFactor, true);
        now.Blends[3] = BlendOf(constantBlend.DestAlpha, r.BlendFactor, true);
        now.Equations[0] = BlendOpOf(r.BlendOp);
        now.Equations[1] = BlendOpOf(r.SeparateAlpha ? r.BlendOpAlpha : r.BlendOp);
    }
    now.Mask = mask;
    now.Offset = r.SlopeBias != 0.f;
    if (now.Offset)
        now.OffsetFactor = r.SlopeBias;

    if (!known || std::memcmp(now.View, was.View, sizeof(now.View)) != 0)
        glViewport(now.View[0], now.View[1], now.View[2], now.View[3]);
    if (!known || std::memcmp(now.Range, was.Range, sizeof(now.Range)) != 0)
        glDepthRangef(now.Range[0], now.Range[1]);
    if (r.Scissor) {
        const int32_t left = std::max<int32_t>(r.ScissorRect[0], 0), top = std::max<int32_t>(r.ScissorRect[1], 0);
        const int32_t right = std::min<int32_t>(r.ScissorRect[2], int32_t(GameWidth(target)));
        const int32_t bottom = std::min<int32_t>(r.ScissorRect[3], int32_t(GameHeight(target)));
        if (right <= left || bottom <= top) {
            // the groups above may be given already: the next draw sets all
            vita::LeaveOut(vita::LeftOut::EmptyScissor, 0);
            GPU_TALLY("gpu/draw", "draws left out: empty scissor", 1);
            GSet.Known = false;
            return nullptr;
        }
        const bool whole = left == 0 && top == 0 && right == int32_t(GameWidth(target)) && bottom == int32_t(GameHeight(target));
        if (target->View && !whole) {
            const int32_t area[4] = {ViewPixels(left, GViewX), ViewPixels(top, GViewY), ViewPixels(right, GViewX), ViewPixels(bottom, GViewY)};
            SetScissor(area);
        } else {
            const int32_t area[4] = {left, top, right, bottom};
            SetScissor(whole ? nullptr : area);
        }
    } else {
        SetScissor(nullptr);
    }
    if (known && now.Depth && was.Depth) {
        if (now.DepthFunc != was.DepthFunc)
            glDepthFunc(now.DepthFunc);
        if (now.DepthWrite != was.DepthWrite)
            glDepthMask(now.DepthWrite ? GL_TRUE : GL_FALSE);
    } else if (!known || now.Depth != was.Depth) {
        if (now.Depth) {
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(now.DepthFunc);
            glDepthMask(now.DepthWrite ? GL_TRUE : GL_FALSE);
        } else {
            glDisable(GL_DEPTH_TEST);
            glDepthMask(GL_FALSE);
        }
    }
    if (now.Stencil && now.TwoSided) {
        // (each face set apart, and set whole each time: the one sided calls below set both faces again)
        glEnable(GL_STENCIL_TEST);
        glStencilFuncSeparate(GL_FRONT, now.StencilFunc, now.StencilRef, now.StencilMask);
        glStencilOpSeparate(GL_FRONT, now.StencilOps[0], now.StencilOps[1], now.StencilOps[2]);
        glStencilMaskSeparate(GL_FRONT, now.StencilWrite);
        glStencilFuncSeparate(GL_BACK, now.BackFunc, now.BackRef, now.BackMask);
        glStencilOpSeparate(GL_BACK, now.BackOps[0], now.BackOps[1], now.BackOps[2]);
        glStencilMaskSeparate(GL_BACK, now.BackWrite);
    } else if (known && now.Stencil && was.Stencil && !was.TwoSided) {
        if (now.StencilFunc != was.StencilFunc || now.StencilRef != was.StencilRef || now.StencilMask != was.StencilMask)
            glStencilFunc(now.StencilFunc, now.StencilRef, now.StencilMask);
        if (std::memcmp(now.StencilOps, was.StencilOps, sizeof(now.StencilOps)) != 0)
            glStencilOp(now.StencilOps[0], now.StencilOps[1], now.StencilOps[2]);
        if (now.StencilWrite != was.StencilWrite)
            glStencilMask(now.StencilWrite);
    } else if (!known || now.Stencil != was.Stencil || (now.Stencil && was.TwoSided)) {
        if (now.Stencil) {
            glEnable(GL_STENCIL_TEST);
            glStencilFunc(now.StencilFunc, now.StencilRef, now.StencilMask);
            glStencilOp(now.StencilOps[0], now.StencilOps[1], now.StencilOps[2]);
            glStencilMask(now.StencilWrite);
        } else {
            glDisable(GL_STENCIL_TEST);
        }
    }
    if (!known || now.Cull != was.Cull || now.CullFace != was.CullFace) {
        if (now.Cull) {
            glEnable(GL_CULL_FACE);
            glFrontFace(GL_CCW);
            glCullFace(now.CullFace);
        } else {
            glDisable(GL_CULL_FACE);
        }
    }
    if (known && now.Blend && was.Blend) {
        if (std::memcmp(now.Blends, was.Blends, sizeof(now.Blends)) != 0)
            glBlendFuncSeparate(now.Blends[0], now.Blends[1], now.Blends[2], now.Blends[3]);
        if (std::memcmp(now.Equations, was.Equations, sizeof(now.Equations)) != 0)
            glBlendEquationSeparate(now.Equations[0], now.Equations[1]);
    } else if (!known || now.Blend != was.Blend) {
        if (now.Blend) {
            glEnable(GL_BLEND);
            glBlendFuncSeparate(now.Blends[0], now.Blends[1], now.Blends[2], now.Blends[3]);
            glBlendEquationSeparate(now.Equations[0], now.Equations[1]);
        } else {
            glDisable(GL_BLEND);
        }
    }
    if (const int step = Step(); step && step != 3 && step < 9) {
        glDisable(GL_DEPTH_TEST);
        if (step != 1) {
            glDisable(GL_STENCIL_TEST);
            glDisable(GL_CULL_FACE);
            glDisable(GL_BLEND);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        }
    }
#ifdef EDAY_CENSUS
    // dev aid: EDAY_BARE_PS=<id>: the draws of that pixel shader go 4 seconds each as they are, with no depth test, with no culling,
    // with no blending and with none of the three. the next draw sets all its state anew
    static const int barePixel = std::getenv("EDAY_BARE_PS") ? std::atoi(std::getenv("EDAY_BARE_PS")) : -1;
    const bool bare = barePixel >= 0 && state.PixelShader && int(ShaderId(state.PixelShader)) == barePixel;
    if (bare) {
        static const unsigned long long start = sceKernelGetProcessTimeWide();
        static int told = -1;
        const int part = int((sceKernelGetProcessTimeWide() - start) / 4000000 % 5);
        if (part != told)
            vita::Log("bare draws of pixel shader %d: %s", barePixel, part == 0 ? "as they are" : part == 1 ? "no depth test" : part == 2 ? "no culling" : part == 3 ? "no blending" : "none of them");
        told = part;
        if (part == 1 || part == 4)
            glDisable(GL_DEPTH_TEST);
        if (part == 2 || part == 4)
            glDisable(GL_CULL_FACE);
        if (part == 3 || part == 4)
            glDisable(GL_BLEND);
    }
#endif
    if (!known || now.Mask != was.Mask)
        glColorMask(mask & 1, mask >> 1 & 1, mask >> 2 & 1, mask >> 3 & 1);
    if (known && now.Offset && was.Offset) {
        if (now.OffsetFactor != was.OffsetFactor || now.OffsetUnits != was.OffsetUnits)
            glPolygonOffset(now.OffsetFactor, now.OffsetUnits);
    } else if (!known || now.Offset != was.Offset) {
        if (now.Offset) {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(now.OffsetFactor, now.OffsetUnits);
        } else {
            glDisable(GL_POLYGON_OFFSET_FILL);
        }
    }
    GApplied = now;
    GSet.Known = true;
#ifdef EDAY_CENSUS
    GSet.Known = !bare;
#endif
    GSet.Colour = state.Targets[0];
    GSet.Depth = state.DepthTarget;
    GSet.Coloured = state.PixelShader != nullptr;
    std::memcpy(&GSet.State, &state.State, sizeof(GSet.State));
    GSet.Look = look;
    GSet.At = GStateAt;
    }

    timed.To(3);
    if (program->Direct < 0) {
        bool direct = IsF32(program->VertexConstants) && IsF32(program->PixelConstants) && IsF32(program->LentConstants) && IsF32(program->Place) && IsF32(program->Alpha) && IsF32(program->Bias) && IsF32(program->Scale) &&
                      IsF32(program->BlendScale) && IsF32(program->BlendAdd);
        for (const auto& item : program->Bools)
            direct = direct && IsF32(item.second);
        for (const auto& item : program->Sizes)
            direct = direct && IsF32(item.second);
        program->Direct = direct ? 1 : 0;
    }
    const SceGxmFragmentProgram* const fragment = GDirect.Wanted ? DirectFragment(*program) : nullptr;
    const bool wasDirect = GChain.Direct;
    const bool current = GUsedProgram == program->Id;
    GDirect.Taken = GChain.Direct = fragment != nullptr;
    GChain.Fragment = fragment;
    if (fragment) {
        // (what another program left marked is not this one's)
        if (!current)
            dirty_shader_vert_unifs = dirty_shader_frag_unifs = GL_FALSE;
        GPU_TALLY("gpu/direct", "program changes", !current);
        // (vitaGL does it before its own draws)
        if (dirty_scissor_state)
            __wrap_update_scissor_test();
        GUsedProgram = program->Id;
    } else if (program->Gxm) {
        program->Gxm->SentFrame = ~0u;
    }
    // a scene vitaGL is about to begin takes no chances either
    if (fragment) {
    } else if (program->Id != GUsedProgram || cur_program != program->Id || in_use_framebuffer != active_write_fb || dirty_framebuffer || dirty_query) {
        GPU_TALLY("gpu/draw", "program changes (glUseProgram)", 1);
        GPU_TALLY("gpu/draw", "program made current again, the same one", cur_program == program->Id);
        glUseProgram(program->Id);
        GUsedProgram = program->Id;
    }
    // one float, or float4 registers
    const auto send = [direct = program->Direct > 0](GLint at, const float* values, uint32_t floats) {
        if (direct)
            SendFloats(at, values, floats);
        else if (floats == 1)
            glUniform1f(at, values[0]);
        else
            glUniform4fv(at, static_cast<GLsizei>(floats / 4), values);
    };
    // packed constants gathered first
    const auto sendConstants = [&send, program](GLint at, const float* all, uint32_t count, const std::vector<uint16_t>& map, int stage, int slot) {
        if (program->Direct > 0) {
            SendStage(at, all, count, map, stage, &program->Sent[slot]);
            return;
        }
        if (map.empty()) {
            send(at, all, count * 4);
            return;
        }
        static std::vector<float> packed;
        packed.resize(map.size() * 4);
        for (size_t i = 0; i < map.size(); i++)
            std::memcpy(&packed[i * 4], all + map[i] * 4, 16);
        send(at, packed.data(), uint32_t(packed.size()));
    };
    if (program->VertexConstants != -1)
        sendConstants(program->VertexConstants, state.VertexConstants, program->VertexCount, program->VertexMap, 0, 0);
    if (program->PixelConstants != -1)
        sendConstants(program->PixelConstants, state.PixelConstants, program->PixelCount, program->PixelMap, 1, 1);
    if (program->LentConstants != -1)
        sendConstants(program->LentConstants, state.PixelConstants, uint32_t(program->LentMap.size()), program->LentMap, 1, 2);
    if (program->Place != -1) {
        const float place[4] = {r.HalfPixelOffset ? 0.f : 1.f, -1.f, 2.f / width, 2.f / height};
        send(program->Place, place, 4);
    }
    if (program->Clip != -1)
        send(program->Clip, &r.ClipPlanes[0][0], 24);
    if (program->Alpha != -1)
        send(program->Alpha, &r.AlphaRef, 1);
    if (program->Bias != -1)
        send(program->Bias, &r.DepthBias, 1);
    if (program->Scale != -1)
        send(program->Scale, &r.ColorScale[0], 1);
    if (program->BlendScale != -1) {
        send(program->BlendScale, constantBlend.Scale, 4);
        send(program->BlendAdd, constantBlend.Add, 4);
    }
    for (const auto& item : program->Bools) {
        if (item.second == -1)
            continue;
        const float on = (state.BoolConstants[item.first >> 5] & ~BoolsOff(item.first >> 5)) >> (item.first & 31) & 1 ? 1.f : 0.f;
        send(item.second, &on, 1);
    }
    for (const auto& item : program->ViewSizes) {
        const HostTexture* texture = static_cast<const HostTexture*>(state.Textures[item.first]);
        const HostTexture* stored = texture && texture->Alias ? texture->Alias : texture;
        const float width = stored ? float(stored->Desc.Width) : 1280.f, height = stored ? float(stored->Desc.Height) : 720.f;
        const float u = texture ? ViewU(texture) : GViewX, v = texture ? ViewV(texture) : GViewY;
        if (stored && stored->View && (stored->DrawnX != GViewX || stored->DrawnY != GViewY))
            GStaleViewReads++;
        const float view[4] = {u, v, u - 0.5f / width, v - 0.5f / height};
        send(item.second, view, 4);
    }
    if (program->ViewInv != -1) {
        const float inverse[4] = {1.f / GViewX, 1.f / GViewY, 0.f, 0.f};
        send(program->ViewInv, inverse, 4);
    }
    for (const auto& item : program->Sizes) {
        if (item.second == -1)
            continue;
        const HostTexture* texture = Read(static_cast<HostTexture*>(state.Textures[item.first]));
        const float size[4] = {texture ? float(GameWidth(texture)) : 1.f,
                               !texture ? 1.f : texture->Desc.Volume ? float(texture->StackDown) : float(GameHeight(texture)),
                               texture ? float(texture->StackDeep) : 1.f, 0.f};
        send(item.second, size, 4);
    }
    timed.To(4);
    GDirect.Current = current;
    if (fragment)
        sceGxmSetFragmentProgram(gxm_context, fragment);
    // the same textures for the same program are in their units still (and in the context, whoever drew)
    const bool texturesSet = GChain.Plain && GShares.Textures && targetsSame && setBefore == program && (fragment || !wasDirect);
    GPU_TALLY("gpu/direct", "draws with the textures of the one before", texturesSet);
    GChain.Set = program;
    for (uint32_t left = texturesSet ? 0 : program->Textures; left; left &= left - 1) {
        const uint32_t i = static_cast<uint32_t>(__builtin_ctz(left));
        const uint32_t unit = UnitOf(i);
        const auto give = [program, fragment, i, unit](GLenum target, GLuint id) {
            if (!fragment)
                BindUnit(unit, target, id);
            else if (program->Gxm->Units[i] >= 0)
                sceGxmSetFragmentTexture(gxm_context, static_cast<unsigned>(program->Gxm->Units[i]), GxmTextureOf(target, id));
        };
        if (HostTexture* bound = static_cast<HostTexture*>(state.Textures[i]))
            bound->Sampled = true;
        HostTexture* texture = Read(static_cast<HostTexture*>(state.Textures[i]));
        const SamplerState& sampler = state.Samplers[i];
        const uint32_t samplerBits = uint32_t(sampler.AddressU) | uint32_t(sampler.AddressV) << 8 | uint32_t(sampler.MagFilter) << 16 | uint32_t(sampler.MinFilter) << 24;
        if (fragment && texture && texture->QuickAt == GTexturesAt && texture->QuickSampler == samplerBits) {
            if (program->Gxm->Units[i] >= 0)
                sceGxmSetFragmentTexture(gxm_context, static_cast<unsigned>(program->Gxm->Units[i]), texture->QuickTexture);
            GPU_TALLY("gpu/direct", "textures given as they were before", 1);
            // (a picture drawn once and read for long counts as used by its readers, on this short way too: else its memory is
            // given back under them, DropLongIdleTargets)
            texture->TargetUsed = GFrame;
            NoteReadOfGivenBack(texture, state, i);
            continue;
        }
        // dev aid: EDAY_BLACKOUT=n, from frame n on, in the passes with depth, turns black 0 nothing, 1 the cubes, then
        // samplers 1, 2, 5, 6 to 8, 9, 13, 14, 15, four seconds each
        static int blackoutValue;
        static bool blackoutRead;
        if (__builtin_expect(!blackoutRead, 0)) {
            blackoutValue = std::getenv("EDAY_BLACKOUT") ? std::atoi(std::getenv("EDAY_BLACKOUT")) : -1;
            blackoutRead = true;
        }
        const int blackout = blackoutValue;
        if (blackout >= 0 && GFrame >= uint32_t(blackout) && state.DepthTarget && texture) {
            glActiveTexture(GL_TEXTURE0 + unit);
            if (unit < 16)
                GUnits[unit][0] = GUnits[unit][1] = ~0u;
            static unsigned long long begin;
            static uint32_t told = ~0u;
            if (!begin)
                begin = sceKernelGetProcessTimeWide();
            const uint32_t what = uint32_t((sceKernelGetProcessTimeWide() - begin) / 4000000) % 10;
            if (what != told)
                vita::Log("blackout %u", unsigned(told = what));
            static const uint32_t masks[10] = {0, 0, 1u << 1, 1u << 2, 1u << 5, 7u << 6, 1u << 12, 1u << 13, 1u << 14, 1u << 15};
            static GLuint flat, cube;
            if (!flat) {
                static const uint8_t none[4 * 64] = {};
                glGenTextures(1, &flat);
                glBindTexture(GL_TEXTURE_2D, flat);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
                glGenTextures(1, &cube);
                glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
                for (int f = 0; f < 6; f++)
                    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
            }
            if (texture->Target == GL_TEXTURE_CUBE_MAP ? what == 1 || (masks[what] >> i & 1) : (masks[what] >> i & 1)) {
                glBindTexture(texture->Target, texture->Target == GL_TEXTURE_CUBE_MAP ? cube : flat);
                continue;
            }
        }
        if (!texture || !texture->Filled) {
            // (a light's shadow picture without memory took all light away. white takes none)
            if (texture && texture->Desc.Format == 6 && texture->Desc.RenderTarget && IsViewSize(texture->Desc.Width, texture->Desc.Height)) {
                const GLuint white = WhitePicture(unit);
                NoteReadOfNothing(texture, state, i);
                give(GL_TEXTURE_2D, white);
                continue;
            }
            give(GL_TEXTURE_2D, 0);
            continue;
        }
        NoteTextureDrawn(texture);
        GPU_TALLY("gpu/texture", "textures read by draws from main memory", InMain(texture->Lent));
        GPU_TALLY("gpu/texture", "textures read by draws, one level and over 256 wide", texture->Levels < 2 && texture->Desc.Width > 256);
        texture->TargetUsed = GFrame;
        NoteReadOfGivenBack(texture, state, i);
        if (!fragment)
            BindUnit(unit, texture->Target, texture->Id);
        // (its sampler is set where it is made)
        if (texture->DepthData) {
            if (fragment)
                give(texture->Target, texture->Id);
            continue;
        }
        if (sampler.AddressU >= 4 && texture->Target == GL_TEXTURE_2D) {
            if (texture->TargetMade) {
                GBordered.insert({texture->Desc.Width, texture->Desc.Height});
            } else if (const GLuint rim = RimId(texture)) {
                give(GL_TEXTURE_2D, rim);
                continue;
            }
        }
        const GLint wrapS = sampler.AddressU == 0 ? GL_REPEAT : sampler.AddressU == 1 ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE;
        const GLint wrapT = sampler.AddressV == 0 ? GL_REPEAT : sampler.AddressV == 1 ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE;
        // one 32-bit float is not filtered, on the 360 (32_FLOAT) or by the gxm (F32): point
        const bool single = TargetKind(texture->Desc.Format) == 2 && !texture->DepthData;
        if (__builtin_expect(single && (sampler.MagFilter || sampler.MinFilter), 0)) {
            GPU_TALLY("gpu/target", "format 36 maps read with a linear filter asked (point given)", 1);
            static int told;
            if (told++ < 4)
                vita::Log("a format 36 map (one 32-bit float) is read with a linear filter asked: point given");
        }
        const GLint mag = sampler.MagFilter == 0 || single ? GL_NEAREST : GL_LINEAR;
        // dev aid: EDAY_MIP_BLEND=1 blends between the levels, which the console leaves off
        static const GLint linear = std::getenv("EDAY_MIP_BLEND") ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST;
        const GLint min = texture->Levels > 1 ? (sampler.MinFilter == 0 || single ? GL_NEAREST_MIPMAP_NEAREST : linear)
                                              : (sampler.MinFilter == 0 || single ? GL_NEAREST : GL_LINEAR);
        // the unit may not be the active one when BindUnit had nothing to do
        bool active = false;
        const auto set = [texture, unit, fragment, &active](GLenum name, GLint value, GLint* held) {
            if (*held == value)
                return;
            if (!active)
                glActiveTexture(GL_TEXTURE0 + (fragment ? 0 : unit));
            if (!active && fragment)
                glBindTexture(texture->Target, texture->Id);
            active = true;
            glTexParameteri(texture->Target, name, *held = value);
        };
        set(GL_TEXTURE_WRAP_S, wrapS, &texture->WrapS);
        set(GL_TEXTURE_WRAP_T, wrapT, &texture->WrapT);
        set(GL_TEXTURE_MAG_FILTER, mag, &texture->Mag);
        set(GL_TEXTURE_MIN_FILTER, min, &texture->Min);
        SetGamma(texture, texture->Desc.Gamma);
        // (after its sampler: the gxm takes the texture's words as they are)
        texture->QuickAt = 0;
        if (fragment) {
            give(texture->Target, texture->Id);
            texture->QuickAt = GTexturesAt;
            texture->QuickSampler = samplerBits;
            texture->QuickTexture = GxmTextureOf(texture->Target, texture->Id);
        }
    }
    if (Tracing()) {
        char textures[160] = "";
        for (uint32_t i = 0, n = 0; i < 16; i++)
            if (program->Textures >> i & 1) {
                const HostTexture* x = static_cast<const HostTexture*>(state.Textures[i]);
                const HostTexture* y = x && x->Alias ? x->Alias : x;
                n += std::snprintf(textures + n, sizeof(textures) - n, " %u=%u:%ux%u/%u%s", unsigned(i), y ? unsigned(y->Id) : 0u, y ? unsigned(y->Desc.Width) : 0u, y ? unsigned(y->Desc.Height) : 0u,
                                   y ? unsigned(y->Desc.Format) : 0u, y && y->Filled ? "" : "!");
                if (n > 140)
                    break;
            }
        vita::Log("T draw v%u f%u rt %u %ux%u f%u ds %u vp %g %g %g %g blend %d z%d/%u w%d st%d cull %u mask %x sc%d %d,%d,%d,%d%s", unsigned(static_cast<HostShader*>(state.VertexShader)->Id),
                  state.PixelShader ? unsigned(static_cast<HostShader*>(state.PixelShader)->Id) : 0u, unsigned(target->Id), unsigned(target->Desc.Width), unsigned(target->Desc.Height), unsigned(target->Desc.Format),
                  state.DepthTarget ? unsigned(static_cast<HostTexture*>(state.DepthTarget)->Id) : 0u, double(r.Viewport[0]), double(r.Viewport[1]), double(width), double(height), int(r.AlphaBlend), int(r.ZEnable),
                  unsigned(r.ZFunc), int(r.ZWrite), int(r.StencilEnable), unsigned(r.CullMode), unsigned(mask), int(r.Scissor), int(r.ScissorRect[0]), int(r.ScissorRect[1]), int(r.ScissorRect[2]), int(r.ScissorRect[3]), textures);
        // (the names of its compiled shaders, as in the package and in instead.txt)
        const auto vertexName = GCacheNames.find(program->VertexObject), pixelName = GCacheNames.find(program->PixelObject);
        uint32_t cubes = 0;
        for (uint32_t i = 0; i < 16; i++)
            if (const HostTexture* x = static_cast<const HostTexture*>(state.Textures[i]); x && (program->Textures >> i & 1) && x->Target == GL_TEXTURE_CUBE_MAP)
                cubes |= 1u << i;
        vita::Log("T   compiled v %016llX f %016llX hash %016llx cubes %x", vertexName == GCacheNames.end() ? 0ull : static_cast<unsigned long long>(vertexName->second),
                  pixelName == GCacheNames.end() ? 0ull : static_cast<unsigned long long>(pixelName->second),
                  state.PixelShader ? static_cast<unsigned long long>(static_cast<const HostShader*>(state.PixelShader)->Content) : 0ull, unsigned(cubes));
    }
    if (Tracing() && target->Desc.Width >= 1 && state.PixelShader) {
        for (uint32_t i = 0; i < program->PixelCount && i < 48; i++) {
            const uint32_t reg = program->PixelMap.empty() ? i : program->PixelMap[i];
            const float* k = state.PixelConstants + reg * 4;
            vita::Log("T   p%u %g %g %g %g", unsigned(reg), double(k[0]), double(k[1]), double(k[2]), double(k[3]));
        }
        for (uint32_t i = 0; i < program->VertexCount && i < 12; i++) {
            const uint32_t reg = program->VertexMap.empty() ? i : program->VertexMap[i];
            const float* k = state.VertexConstants + reg * 4;
            vita::Log("T   v%u %g %g %g %g", unsigned(reg), double(k[0]), double(k[1]), double(k[2]), double(k[3]));
        }
        for (const auto& b : program->Bools)
            vita::Log("T   b%u %d at %d", unsigned(b.first), int(state.BoolConstants[b.first / 32] >> (b.first % 32) & 1), int(b.second));
        if (const HostTexture* x = static_cast<const HostTexture*>(state.Textures[16]))
            vita::Log("T   vertex texture %u %ux%u f%u filled %d", unsigned(x->Id), unsigned(x->Desc.Width), unsigned(x->Desc.Height), unsigned(x->Desc.Format), int(x->Filled));
        if (program->Id == 0)
            return nullptr;
    }
    if (Tracing() && r.AlphaBlend && state.Layout) {
        vita::Log("T   blend %u/%u op %u alpha %u/%u op %u separate %d", unsigned(r.SrcBlend), unsigned(r.DestBlend), unsigned(r.BlendOp), unsigned(r.SrcBlendAlpha), unsigned(r.DestBlendAlpha),
                  unsigned(r.BlendOpAlpha), int(r.SeparateAlpha));
        // (a sprite's vertices: place, old place, size, coordinates, turn, colour)
        const Stream& m = state.Streams[0];
        for (uint32_t n = 0; n < 16 && m.Data && m.Stride == 64 && !m.BigEndian; n += 4) {
            float v[16];
            std::memcpy(v, static_cast<const uint8_t*>(m.Data) + n * 64, sizeof(v));
            vita::Log("T   sprite %u at %g %g %g size %g %g %g uv %g %g turn %g colour %g %g %g %g", unsigned(n / 4), double(v[0]), double(v[1]), double(v[2]), double(v[6]), double(v[7]), double(v[8]),
                      double(v[9]), double(v[10]), double(v[11]), double(v[12]), double(v[13]), double(v[14]), double(v[15]));
        }
    }
    if (Tracing() && state.PixelShader) {
        static int fogs, blends;
        const uint32_t id = static_cast<HostShader*>(state.VertexShader)->Id, pid = static_cast<HostShader*>(state.PixelShader)->Id;
        if (id == 6 && target->Desc.Format == 63 && fogs < 3) {
            fogs++;
            const float *v = state.VertexConstants, *p = state.PixelConstants;
            vita::Log("F v%u f%u", unsigned(id), unsigned(pid));
            for (int k : {0, 1, 2, 3, 4, 5, 35, 39, 40, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157})
                vita::Log("F   p%d %g %g %g %g", k, double(p[k * 4]), double(p[k * 4 + 1]), double(p[k * 4 + 2]), double(p[k * 4 + 3]));
            (void)v;
        }
        if ((pid == 178 || pid == 180) && blends < 4) {
            blends++;
            const HostTexture* t = static_cast<const HostTexture*>(state.Textures[4]);
            vita::Log("B f%u src %u dst %u op %u separate %d asrc %u adst %u aop %u mask %x c6 %g %g %g; t4 %u %ux%ux%u stack %u %u filled %d", unsigned(pid), unsigned(r.SrcBlend), unsigned(r.DestBlend), unsigned(r.BlendOp), int(r.SeparateAlpha), unsigned(r.SrcBlendAlpha),
                      unsigned(r.DestBlendAlpha), unsigned(r.BlendOpAlpha), unsigned(r.ColorWrite[0]), double(state.PixelConstants[24]), double(state.PixelConstants[25]), double(state.PixelConstants[26]), t ? unsigned(t->Id) : 0u, t ? unsigned(t->Desc.Width) : 0u,
                      t ? unsigned(t->Desc.Height) : 0u, t ? unsigned(t->Desc.Depth) : 0u, t ? unsigned(t->StackDown) : 0u, t ? unsigned(t->StackDeep) : 0u, t ? int(t->Filled) : 0);
        }
    }
    if (Tracing() && target->Desc.Format == 63 && state.DepthTarget && state.Layout) {
        static std::map<std::pair<const void*, uint32_t>, int> layouts;
        const uint32_t id = static_cast<HostShader*>(state.VertexShader)->Id;
        if (layouts[{state.Layout, id}]++ == 0) {
            vita::Log("Y layout of v%u:", unsigned(id));
            for (uint32_t i = 0; i < state.Layout->Count; i++) {
                const VertexElement& e = state.Layout->Elements[i];
                const Stream& m = state.Streams[e.Stream];
                const uint8_t* d = static_cast<const uint8_t*>(m.Data);
                vita::Log("Y   stream %u at %u type %x usage %u/%u slot %u stride %u be %d pool %d: %02x%02x%02x%02x %02x%02x%02x%02x", unsigned(e.Stream), unsigned(e.Offset), unsigned(e.Type), unsigned(e.Usage), unsigned(e.UsageIndex),
                          unsigned(xenos::SemanticSlot(e.Usage, e.UsageIndex)), unsigned(m.Stride), int(m.BigEndian), int(d && InGpuPools(d)), d ? d[e.Offset] : 0, d ? d[e.Offset + 1] : 0, d ? d[e.Offset + 2] : 0, d ? d[e.Offset + 3] : 0,
                          d ? d[e.Offset + 4] : 0, d ? d[e.Offset + 5] : 0, d ? d[e.Offset + 6] : 0, d ? d[e.Offset + 7] : 0);
            }
        }
    }
    // dev aid: EDAY_SHOW_SIZE=WxH shows the last texture of that size that was drawn with
    static const char* showSizeValue;
    static bool showSizeRead;
    if (__builtin_expect(!showSizeRead, 0)) {
        showSizeValue = std::getenv("EDAY_SHOW_SIZE");
        showSizeRead = true;
    }
    const char* showSize = showSizeValue;
    if (showSize) {
        unsigned w = 0, h = 0;
        std::sscanf(showSize, "%ux%u", &w, &h);
        for (uint32_t i = 0; i < 16; i++) {
            HostTexture* x = static_cast<HostTexture*>(state.Textures[i]);
            if ((program->Textures >> i & 1) && x && x->Desc.Width == w && x->Desc.Height == h && x->Filled && x->Target == GL_TEXTURE_2D)
                GShown = x;
        }
    }
    // dev aid: EDAY_RAMP=n lets 2 (or EDAY_RAMP_STEP) more draws a frame into the scene (format 63 with depth) from frame n on
    static int rampValue;
    static bool rampRead;
    if (__builtin_expect(!rampRead, 0)) {
        rampValue = std::getenv("EDAY_RAMP") ? std::atoi(std::getenv("EDAY_RAMP")) : -1;
        rampRead = true;
    }
    const int ramp = rampValue;
    if (ramp >= 0 && GFrame >= uint32_t(ramp) && target->Desc.Format == 63 && state.DepthTarget) {
        static uint32_t frame, count;
        if (frame != GFrame) {
            frame = GFrame;
            count = 0;
            if ((GFrame - uint32_t(ramp)) % 6 == 0)
                vita::Log("ramp: frame %u", unsigned(GFrame - uint32_t(ramp)));
        }
        static uint32_t stepValue;
        static bool stepRead;
        if (__builtin_expect(!stepRead, 0)) {
            stepValue = std::getenv("EDAY_RAMP_STEP") ? uint32_t(std::atoi(std::getenv("EDAY_RAMP_STEP"))) : 2;
            stepRead = true;
        }
        const uint32_t step = stepValue;
        if (++count > (GFrame - uint32_t(ramp)) * step)
            return nullptr;
        if (Tracing())
            vita::Log("R %u", unsigned(count));
    }
    static std::map<const Program*, int>* seen;
    if (Step() >= 4 && (seen ? seen : seen = new std::map<const Program*, int>)->operator[](program)++ == 0) {
        vita::Log("first draw of program %u: target %ux%u vp %g %g %g %g transform %d layout %u attributes %u constants %u/%u; c0 %g %g %g %g c1 %g %g %g %g", unsigned(program->Id),
                  unsigned(target->Desc.Width), unsigned(target->Desc.Height), double(r.Viewport[0]), double(r.Viewport[1]), double(width), double(height), int(r.ViewportTransform),
                  state.Layout ? unsigned(state.Layout->Count) : 0u, unsigned(program->Attributes.size()), unsigned(program->VertexCount), unsigned(program->PixelCount),
                  double(state.VertexConstants[0]), double(state.VertexConstants[1]), double(state.VertexConstants[2]), double(state.VertexConstants[3]),
                  double(state.VertexConstants[4]), double(state.VertexConstants[5]), double(state.VertexConstants[6]), double(state.VertexConstants[7]));
        for (uint32_t i = 0; state.Layout && i < state.Layout->Count; i++) {
            const VertexElement& e = state.Layout->Elements[i];
            vita::Log("  stream %u at %u type %x usage %u/%u stride %u size %u be %d", unsigned(e.Stream), unsigned(e.Offset), unsigned(e.Type), unsigned(e.Usage), unsigned(e.UsageIndex),
                      unsigned(state.Streams[e.Stream].Stride), unsigned(state.Streams[e.Stream].Size), int(state.Streams[e.Stream].BigEndian));
        }
    }
    GDraws++;
    GIndicesDrawn += GDrawCount;
    if (IsSkinned(state.Layout))
        GSkinnedIndices += GDrawCount;
    GJustBound = false;
    return program;
}

// the attribute arrays enabled now
uint32_t GEnabledAttributes;

void EnableAttributes(uint32_t wanted)
{
    uint32_t& enabled = GEnabledAttributes;
    for (uint32_t changed = (wanted ^ enabled) & 0xffff; changed; changed &= changed - 1) {
        const uint32_t i = static_cast<uint32_t>(__builtin_ctz(changed));
        if (wanted >> i & 1)
            glEnableVertexAttribArray(i);
        else
            glDisableVertexAttribArray(i);
    }
    enabled = wanted;
}

// what each attribute location was last pointed at (the array buffer bound then, and the offset or pointer in it)
struct PointedAttribute {
    const void* Pointer;
    GLuint Buffer;
    GLint Size;
    GLenum Type;
    GLboolean Normalized;
    GLsizei Stride;
    bool Known;
};
PointedAttribute GPointed[16];

// glVertexAttribPointer unless the location points there already. vitaGL reads a buffer's memory through its name at the
// draw, so a window moved with vglBufferData needs no new pointer.
void PointAttribute(uint32_t i, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer, GLuint buffer)
{
    PointedAttribute& was = GPointed[i & 15];
    if (was.Known && was.Pointer == pointer && was.Buffer == buffer && was.Size == size && was.Type == type && was.Normalized == normalized && was.Stride == stride)
        return;
    glVertexAttribPointer(i, size, type, normalized, stride, pointer);
    was = {pointer, buffer, size, type, normalized, stride, true};
}

// the array buffer must be 0
void SetAttributes(const VertexForm& form, const uint8_t* base)
{
    uint32_t wanted = 0;
    for (uint32_t i = 0; i < form.Attributes.size(); i++) {
        const AttributeForm& attribute = form.Attributes[i];
        PointAttribute(i, attribute.Size, attribute.Type, attribute.Normalized, static_cast<GLsizei>(form.Stride), base + attribute.To, 0);
        wanted |= 1u << i;
    }
    EnableAttributes(wanted);
}

// whether the gpu can read a stream's attribute as the game wrote it
bool ReadsAsIs(const Stream& stream, const AttributeForm& attribute)
{
    if (stream.BigEndian)
        return false;
    if (attribute.Type == GL_UNSIGNED_BYTE)
        for (uint32_t i = 0; i < 4; i++)
            if (attribute.Order[i] != i)
                return false;
    return true;
}

// the vertices of buffers that keep their contents: the level's where they are, the others' in one converted copy a stream.
// false when a stream does not keep them.
// constant attributes given since the last present line (vitaGL's constant pool wraps without a fence)
uint32_t GConstantAttributes;

const GLuint* VertexWindows()
{
    static GLuint windows[GpuStreams];
    if (!windows[0])
        glGenBuffers(GpuStreams, windows);
    return windows;
}

// counted up when memory of kept copies goes: what was found before is looked for again
uint32_t GKeptEpoch = 1;

// where the vertices of buffers that keep their contents are, made ready when they are not yet; false when a stream keeps none
bool ResolveKept(const VertexForm& form, const DrawState& state, StreamPlaces* places)
{
    CENSUS_SCOPE("gpu/vertex", "kept vertices bound the long way (made, converted or swapped in place)");
    // past this the rest is converted a draw at a time
    constexpr size_t KeptRoom = 12 * 1024 * 1024;
    const uint8_t* bases[GpuStreams] = {};
    uint32_t strides[GpuStreams] = {};
    // (kept from draw to draw so its memory is not taken again each time)
    static VertexForm read;
    read = form;
    for (const AttributeForm& attribute : form.Attributes) {
        if (attribute.Stream == MaxStreams)
            continue;
        if (attribute.Stream >= GpuStreams || !state.Streams[attribute.Stream].Id || !state.Streams[attribute.Stream].Stride) {
            GNotKept.NoId++;
            return false;
        }
    }
    for (uint32_t n = 0; n < GpuStreams; n++) {
        const Stream& stream = state.Streams[n];
        bool used = false, asIs = true;
        for (const AttributeForm& attribute : form.Attributes)
            if (attribute.Stream == n) {
                used = true;
                asIs = asIs && ReadsAsIs(stream, attribute);
            }
        if (!used)
            continue;
        if (asIs && InGpuPools(stream.Data) && !(stream.Stride & 3)) {
            bases[n] = static_cast<const uint8_t*>(stream.Data);
            strides[n] = stream.Stride;
            places->Where |= 1u << n * 2;
            for (AttributeForm& attribute : read.Attributes)
                if (attribute.Stream == n)
                    attribute.To = attribute.From;
            continue;
        }
        static VertexForm whole;
        whole.Attributes.clear();
        whole.Stride = 0;
        for (uint32_t i = 0; i < state.Layout->Count; i++) {
            AttributeForm attribute = {};
            if (state.Layout->Elements[i].Stream != n || !FormOf(state.Layout->Elements[i], &attribute))
                continue;
            attribute.To = whole.Stride;
            whole.Stride += attribute.Bytes;
            whole.Attributes.push_back(attribute);
        }
        for (AttributeForm& attribute : read.Attributes) {
            if (attribute.Stream != n)
                continue;
            const auto found = std::find_if(whole.Attributes.begin(), whole.Attributes.end(),
                                            [&](const AttributeForm& o) { return o.From == attribute.From && o.Type == attribute.Type && o.Size == attribute.Size; });
            if (found == whole.Attributes.end())
                return false;
            attribute.To = found->To;
        }
        const uint32_t count = static_cast<uint32_t>(stream.Size / stream.Stride);
        const size_t bytes = size_t(count) * whole.Stride;
        if (!bytes)
            return false;
        const VertexKey key = {stream.Id, state.Layout, n, static_cast<uint32_t>(stream.Offset), stream.Stride};
        auto at = GVertices.find(key);
        if (at == GVertices.end()) {
            if (GBufferBytes + bytes > KeptRoom) {
                GNotKept.NoRoom++;
                return false;
            }
            at = GVertices.emplace(key, KeptVertices()).first;
        }
        KeptVertices& kept = at->second;
        if (!kept.Data || kept.Generation != stream.Generation || kept.Bytes != bytes) {
            if (kept.Data && ChangesTooOften(kept)) {
                GNotKept.Changed++;
                return false;
            }
            // the gpu may still draw from the old copy: it goes some frames later, and the new contents get memory of their own
            if (kept.Data) {
                CENSUS_ADD("gpu/vertex", "kept vertex copies made again", 1);
                vglLazyFree(kept.Data);
                GKeptEpoch++;
                GBufferBytes -= kept.Bytes;
                kept.Data = nullptr;
            }
            if (!kept.Data) {
                for (vglMemType type : {VGL_MEM_RAM, VGL_MEM_VRAM, VGL_MEM_PHYCONT})
                    if (!kept.Data)
                        kept.Data = static_cast<uint8_t*>(vglAlloc(static_cast<uint32_t>(bytes), type));
                if (!kept.Data) {
                    GNotKept.NoMemory++;
                    return false;
                }
                GBufferBytes += bytes;
                kept.ChangedAt = GFrame;
            }
            ConvertVertices(whole, state, 0, count, kept.Data);
            (!asIs ? GCopiedFor.Order : !InGpuPools(stream.Data) ? GCopiedFor.Place : GCopiedFor.Stride) += bytes;
#ifdef EDAY_CENSUS
            static uint32_t told;
            if (asIs && !InGpuPools(stream.Data) && told++ < 24)
                vita::Log("vertices outside the gpu's memory: %p, %u bytes, stride %u, stream %u, generation %u; the game's block %p and %u KB", static_cast<const void*>(stream.Data),
                          unsigned(stream.Size), unsigned(stream.Stride), unsigned(n), unsigned(stream.Generation), static_cast<const void*>(GGameBlock.Base), unsigned(GGameBlock.Size / 1024));
#endif
            kept.Bytes = bytes;
            kept.Generation = stream.Generation;
        }
        bases[n] = kept.Data;
        strides[n] = whole.Stride;
        places->Where |= 2u << n * 2;
    }
    for (uint32_t n = 0; n < GpuStreams; n++) {
        places->Bases[n] = bases[n];
        places->Strides[n] = strides[n];
    }
    places->Read = &read;
    return true;
}

// a direct draw's vertices from buffers that keep their contents; null when a stream keeps none. what each mesh of a program needs is
// kept in a table, good until the next call
const MeshPlaces* FindMesh(const Program& program, const VertexForm& form, const DrawState& state, bool wide = false)
{
    constexpr uint32_t KeyWords = 32;
    struct Mesh {
        uint32_t Key[KeyWords];
        MeshPlaces Places;
    };
    // four places each: with one, meshes of the same place threw each other out every frame
    constexpr uint32_t Places = 512, Ways = 4;
    static Mesh* meshes;
    static uint32_t tags[Places][Ways];
    static uint8_t next[Places];
    if (form.Streams >> GpuStreams)
        return nullptr;
    // a mesh the gpu reads where it is needs no record of its own: only its addresses differ from the last one's
    static const bool noShared = std::getenv("EDAY_NO_AGAIN") != nullptr;
    MeshPlaces& shared = form.InPlace[wide];
    if (shared.Vertex) {
        bool all = true;
        for (uint32_t left = form.Streams; left && all; left &= left - 1) {
            const uint32_t n = static_cast<uint32_t>(__builtin_ctz(left));
            const Stream& stream = state.Streams[n];
            all = stream.Id && stream.Stride == shared.Strides[n] && !stream.BigEndian && InGpuPools(stream.Data);
            shared.Bases[n] = static_cast<const uint8_t*>(stream.Data);
        }
        if (all) {
            GPU_TALLY("gpu/direct", "meshes read in place, no look up", 1);
            return &shared;
        }
    }
    alignas(16) uint32_t key[KeyWords] = {static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&form)) | (wide ? 1u : 0u), GKeptEpoch};
    uint32_t hash = (key[0] >> 3 ^ key[0] << 31) * 2654435761u;
    for (uint32_t n = 0; n < GpuStreams; n++) {
        if (!(form.Streams >> n & 1))
            continue;
        const Stream& stream = state.Streams[n];
        if (!stream.Id || !stream.Stride)
            return nullptr;
        uint32_t* const to = key + 2 + n * 7;
        to[0] = static_cast<uint32_t>(stream.Id);
        to[1] = static_cast<uint32_t>(stream.Id >> 32);
        to[2] = stream.Generation;
        to[3] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(stream.Data));
        to[4] = static_cast<uint32_t>(stream.Offset);
        to[5] = static_cast<uint32_t>(stream.Size);
        to[6] = stream.Stride;
        hash = (hash ^ to[0] ^ to[4] << 7) * 16777619u;
        hash = (hash ^ hash >> 15 ^ to[2]) * 16777619u;
    }
    const uint32_t tag = hash | 1, place = (hash >> 16 ^ hash >> 7) % Places;
    for (uint32_t way = 0; way < Ways; way++) {
        if (tags[place][way] != tag)
            continue;
        const Mesh& mesh = meshes[place * Ways + way];
        uint32x4_t differs = veorq_u32(vld1q_u32(mesh.Key), vld1q_u32(key));
        for (uint32_t i = 4; i < KeyWords; i += 4)
            differs = vorrq_u32(differs, veorq_u32(vld1q_u32(mesh.Key + i), vld1q_u32(key + i)));
        const uint32x2_t any = vorr_u32(vget_low_u32(differs), vget_high_u32(differs));
        if (!(vget_lane_u32(any, 0) | vget_lane_u32(any, 1)))
            return &mesh.Places;
    }
    GPU_TALLY("gpu/direct", "meshes looked up the long way", 1);
    StreamPlaces places;
    // (making room for a copy may have waited for the gpu, which ends the scene: vitaGL begins the next)
    if (!ResolveKept(form, state, &places) || !GxmInScene())
        return nullptr;
    const GxmVertices* const made = DirectForm(program, form, places, wide);
    if (!made)
        return nullptr;
    uint32_t inPlace = 0;
    for (uint32_t n = 0; n < GpuStreams; n++)
        inPlace |= (form.Streams >> n & 1) << n * 2;
    if (!noShared && !shared.Vertex && form.Streams && places.Where == inPlace) {
        std::copy_n(places.Bases, GpuStreams, shared.Bases);
        std::copy_n(places.Strides, GpuStreams, shared.Strides);
        std::copy_n(made->Slots, GpuStreams + 1, shared.Slots);
        shared.Vertex = made->Program;
        return &shared;
    }
    if (!meshes)
        meshes = new Mesh[Places * Ways];
    // (finding them may have let go of copies)
    key[1] = GKeptEpoch;
    const uint32_t way = next[place]++ % Ways;
    tags[place][way] = tag;
    Mesh& mesh = meshes[place * Ways + way];
    std::memcpy(mesh.Key, key, sizeof(key));
    mesh.Places.Vertex = made->Program;
    std::copy_n(places.Bases, GpuStreams, mesh.Places.Bases);
    std::copy_n(places.Strides, GpuStreams, mesh.Places.Strides);
    std::copy_n(made->Slots, GpuStreams + 1, mesh.Places.Slots);
    return &mesh.Places;
}

// lets go of the programs no draw took for a while, with their vertex programs and the shader objects no other program holds,
// when one of the patcher's areas or of vitaGL's tables is three quarters full. the patcher frees nothing by itself, and with
// an area full every new program's draws are left out. called after a frame's swap. EDAY_TRIM_FRAMES=n: every n frames,
// whatever is n frames old (dev aid: the emulator's patcher has no limit); EDAY_NO_TRIM=1: never
void TrimPrograms()
{
    static const uint32_t every = std::getenv("EDAY_TRIM_FRAMES") ? uint32_t(std::max(std::atoi(std::getenv("EDAY_TRIM_FRAMES")), 8)) : 0;
    static const bool off = std::getenv("EDAY_NO_TRIM") != nullptr;
    static uint32_t nextAt, age = 1800, trims, trimmedAt;
    // (a refusal comes back at every draw of the program that has no room, and each trim waits for the gpu: 30 frames apart)
    const bool refusalDue = GPatcherRefused && (!trims || GFrame - trimmedAt >= 30);
    if (off || GxmInScene() || (!refusalDue && !GTrimAhead && int32_t(GFrame - nextAt) < 0))
        return;
    // (while a package loads a trim is hardly seen, in the fight after it it is: half full is enough then)
    const bool ahead = std::exchange(GTrimAhead, false);
    const uint32_t quarters = ahead ? 2 : 3;
    const bool refused = GPatcherRefused;
    GPatcherRefused = false;
    constexpr uint32_t MostPrograms = 2048, MostObjects = 4096; // vitaGL's tables
    const auto isFull = [quarters](uint32_t& vertexUsed, uint32_t& fragmentUsed) {
        vertexUsed = sceGxmShaderPatcherGetVertexUsseMemAllocated(gxm_shader_patcher);
        fragmentUsed = sceGxmShaderPatcherGetFragmentUsseMemAllocated(gxm_shader_patcher);
        return vertexUsed > PatcherVertexBytes / 4 * quarters || fragmentUsed > PatcherFragmentBytes / 4 * quarters || GPrograms.size() > MostPrograms / 4 * quarters ||
               GCompiledObjects.size() > MostObjects / 4 * quarters;
    };
    uint32_t vertexBefore, fragmentBefore;
    const bool full = isFull(vertexBefore, fragmentBefore);
    if (!full && !refused && !every) {
        nextAt = GFrame + 30;
        age = 1800;
        return;
    }
    // (a refusal takes younger ones at once; nothing younger than the gpu can still be reading)
    if (refused)
        age = std::min(age, 120u);
    if (every)
        age = every;
    // (this one takes what is old and no more, and leaves the next one's age alone)
    const uint32_t ageAfter = age;
    if (ahead && !refused && !every)
        age = 900;
    glUseProgram(0);
    GUsedProgram = 0;
    // (one wait for all that go)
    trimmedAt = GFrame;
    FinishAll();
    vgl_gpu_is_idle = GL_TRUE;
    const uint32_t before = static_cast<uint32_t>(GPrograms.size());
    uint32_t forms = 0, objects = 0;
    std::set<GLuint> held;
    std::set<const Program*> gone;
    for (auto at = GPrograms.begin(); at != GPrograms.end();) {
        Program& program = at->second;
        if (!program.Id || GFrame - program.Used < age) {
            if (program.Id) {
                held.insert(program.VertexObject);
                held.insert(program.PixelObject);
            }
            // (a form the patcher refused is asked for again)
            if (program.Gxm) {
                std::vector<GxmVertices>& kept = program.Gxm->Forms;
                kept.erase(std::remove_if(kept.begin(), kept.end(), [](const GxmVertices& v) { return !v.Program; }), kept.end());
            }
            ++at;
            continue;
        }
        if (GxmProgram* const g = program.Gxm) {
            for (const GxmVertices& v : g->Forms)
                if (v.Program) {
                    GxmReleaseVertexProgram(gxm_shader_patcher, v.Program);
                    forms++;
                }
            // (its registration goes when vitaGL unregisters the shader: another program may share it until then)
            delete g;
        }
        glDeleteProgram(program.Id);
        gone.insert(&program);
        at = GPrograms.erase(at);
    }
    if (GFormsMade)
        for (auto at = GFormsMade->begin(); at != GFormsMade->end();)
            at = gone.count(at->first.Of) ? GFormsMade->erase(at) : std::next(at);
    // (vitaGL frees a shader's vertex and fragment programs with it)
    for (auto at = GCompiledObjects.begin(); at != GCompiledObjects.end();) {
        const GLuint object = at->second;
        if (!object || held.count(object) || GFrame - GCompiledFrame[object] < age) {
            ++at;
            continue;
        }
        glDeleteShader(object);
        GCacheNames.erase(object);
        GCompiledFrame.erase(object);
        at = GCompiledObjects.erase(at);
        objects++;
    }
    vgl_gpu_is_idle = GL_FALSE;
    // whoever remembers a program, a form or a vertex program looks it up again
    GProgramEpoch++;
    GKeptEpoch++;
    GChain = DrawChain();
    GSet.Known = false;
    uint32_t vertexNow, fragmentNow;
    const bool still = isFull(vertexNow, fragmentNow);
    vita::Log("programs trimmed (time %u%s): %u of %u not drawn for %u frames let go of, with %u vertex programs and %u shader objects; vertex area %u to %u KB of %u, "
              "fragment area %u to %u KB of %u",
              ++trims, refused ? ", the patcher had refused one" : ahead ? ", a package comes in" : "", unsigned(gone.size()), before, age, forms, objects, vertexBefore / 1024, vertexNow / 1024,
              PatcherVertexBytes / 1024, fragmentBefore / 1024, fragmentNow / 1024, PatcherFragmentBytes / 1024);
    // still full: the next one takes younger programs
    if (ahead && !refused && !every) {
        age = ageAfter;
        nextAt = GFrame + 60;
        return;
    }
    age = still ? std::max(age / 2, 60u) : 1800;
    nextAt = GFrame + (every ? every : still ? 60 : 300);
}

bool BindKept(const VertexForm& form, const DrawState& state, int32_t baseVertex)
{
    StreamPlaces places;
    if (!ResolveKept(form, state, &places))
        return false;
    const VertexForm& read = *places.Read;
    const uint8_t* const* const bases = places.Bases;
    const uint32_t* const strides = places.Strides;
    // vitaGL puts an offset into the attribute, which has 16 bits for it and makes another vertex program of every one, so
    // the draw's place goes into the buffer's address
    const GLuint* const windows = VertexWindows();
    uint32_t wanted = 0;
    for (uint32_t n = 0; n < GpuStreams; n++) {
        if (!bases[n])
            continue;
        glBindBuffer(GL_ARRAY_BUFFER, windows[n]);
        vglBufferData(GL_ARRAY_BUFFER, bases[n] + size_t(baseVertex) * strides[n]);
        for (uint32_t i = 0; i < read.Attributes.size(); i++) {
            const AttributeForm& attribute = read.Attributes[i];
            if (attribute.Stream != n)
                continue;
            PointAttribute(i, attribute.Size, attribute.Type, attribute.Normalized, static_cast<GLsizei>(strides[n]), reinterpret_cast<const void*>(uintptr_t(attribute.To)), windows[n]);
            wanted |= 1u << i;
        }
    }
    for (uint32_t i = 0; i < read.Attributes.size(); i++)
        if (read.Attributes[i].Stream == MaxStreams) {
            glVertexAttrib4f(i, 0.f, 0.f, 0.f, 1.f);
            GConstantAttributes++;
        }
    EnableAttributes(wanted);
    return true;
}

// the vertices of one draw, copied
void BindCopied(const VertexForm& form, const DrawState& state, uint32_t first, uint32_t count)
{
    static std::vector<uint8_t> out;
    CENSUS_SCOPE("gpu/vertex", "vertices of one draw copied (and again by vitaGL)");
    out.resize(size_t(count) * form.Stride);
    ConvertVertices(form, state, first, count, out.data());
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    SetAttributes(form, out.data());
}

SceGxmPrimitiveType GxmPrimitiveOf(uint32_t primitive)
{
    return primitive == 6 ? SCE_GXM_PRIMITIVE_TRIANGLE_STRIP : SCE_GXM_PRIMITIVE_TRIANGLES;
}

// whether a draw of this kind may go to the gxm (lines and points change the polygon mode in vitaGL)
bool DirectPrimitive(uint32_t primitive)
{
    return DirectDraws() && (primitive == 4 || primitive == 6);
}

// the vertices of one draw turned once, into the frame's memory the gpu reads
bool SetDirectCopy(const Program& program, const VertexForm& form, const DrawState& state, uint32_t first, uint32_t count)
{
    void* const to = GxmInScene() ? vglReserveUniformCircularPoolBuffer(count * form.Stride) : nullptr;
    if (!to)
        return false;
    ConvertVertices(form, state, first, count, static_cast<uint8_t*>(to));
    GPoolUse.Vertices += count * form.Stride;
    GPoolUse.Copies++;
    StreamPlaces places;
    places.Where = OwnCopy;
    places.Bases[0] = static_cast<const uint8_t*>(to);
    places.Strides[0] = form.Stride;
    places.Read = &form;
    const GxmVertices* const made = DirectForm(program, form, places);
    return made && GiveVertices(made->Program, made->Slots, places.Bases, places.Strides, 0);
}

// indices 0, 1, 2... for draws with their vertices in order
const uint16_t* InOrder(uint32_t count)
{
    static uint16_t* order;
    constexpr uint32_t Most = 4096;
    if (!order) {
        order = static_cast<uint16_t*>(vglAlloc(Most * 2, VGL_MEM_RAM));
        for (uint32_t i = 0; order && i < Most; i++)
            order[i] = static_cast<uint16_t>(i);
    }
    if (order && count <= Most)
        return order;
    uint16_t* const own = static_cast<uint16_t*>(vglReserveUniformCircularPoolBuffer(count * 2));
    for (uint32_t i = 0; own && i < count; i++)
        own[i] = static_cast<uint16_t>(i);
    return own;
}

// a quad over the whole viewport, with the program and texture that are set
void DrawCorners()
{
    GJustBound = false;
    // without a program vitaGL would make one of its own, which needs the compiler
    if (!cur_program)
        return;
    static const float corners[] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    VertexForm form;
    AttributeForm attribute = {};
    attribute.Size = 2;
    attribute.Type = GL_FLOAT;
    form.Attributes.push_back(attribute);
    form.Stride = 8;
    SetAttributes(form, reinterpret_cast<const uint8_t*>(corners));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

// a draw self test at start for hardware runs (vita3k reads back zeros): each case draws into a 16x16 target, reads its middle
// pixel and logs it with what it should be. what failed on real vitas before: blending, dxt3/5, half float targets.
// the compressed texture modes (base format | swizzle) the self test saw the console read wrong (dxt1's red/blue
// swapped modes and bc5's gr): textures that need one are decoded on upload instead (CompressedGxmFormat).
// dev aid: EDAY_TRUST_MODES=1 keeps using them
std::set<uint32_t> GBadModes;

void SelfTest()
{
    const auto texture = [](GLenum format, const void* data, int bytes, bool compressed) {
        GLuint id;
        glGenTextures(1, &id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, id);
        if (compressed)
            glCompressedTexImage2D(GL_TEXTURE_2D, 0, format, 4, 4, 0, bytes, data);
        else
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        return id;
    };
    // (kind: 0 four bytes, 1 half floats, 2 10-bit floats)
    const auto target = [](int kind, GLuint* storage) {
        GLuint id, framebuffer;
        glGenTextures(1, &id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, kind == 1 ? GL_RGBA16F : kind == 2 ? GL_RGB10F_A2_VGL : GL_RGBA, 16, 16, 0, GL_RGBA, kind == 1 ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, id, 0);
        *storage = id;
        return framebuffer;
    };
    const auto draw = [](GLuint from, float scale) {
        glViewport(0, 0, 16, 16);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glUseProgram(GBlitProgram);
        const float rect[4] = {0.f, 0.f, 1.f, 1.f};
        glUniform4fv(GBlitRect, 1, rect);
        glUniform4f(GBlitScale, scale, scale, scale, scale);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, from);
        DrawCorners();
    };
    const auto check = [](const char* name, const uint8_t (&want)[4], int slack) -> bool {
        uint8_t got[4] = {};
        glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, got);
        bool good = true;
        for (int i = 0; i < 4; i++)
            good = good && std::abs(int(got[i]) - int(want[i])) <= slack;
        vita::Log("selftest %s: %s (read %u %u %u %u, want %u %u %u %u)", name, good ? "good" : "BAD", got[0], got[1], got[2], got[3], want[0], want[1], want[2],
                  want[3]);
        return good;
    };
    GLuint plainStorage, wideStorage, tenStorage;
    const GLuint plain = target(0, &plainStorage), wide = target(1, &wideStorage), ten = target(2, &tenStorage);
    const uint8_t red[4] = {255, 0, 0, 255}, halfGreen[4] = {0, 255, 0, 128};
    const GLuint redTexture = texture(0, red, 4, false), greenTexture = texture(0, halfGreen, 4, false);
    // dxt blocks of solid red (565 0xf800, every index 0) with alpha 128 (dxt5: alpha0 128) or 136 (dxt3: 4 bits 8)
    const uint8_t dxt1[8] = {0x00, 0xf8, 0x00, 0x00, 0, 0, 0, 0};
    const uint8_t dxt3[16] = {0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x00, 0xf8, 0x00, 0x00, 0, 0, 0, 0};
    const uint8_t dxt5[16] = {128, 0, 0, 0, 0, 0, 0, 0, 0x00, 0xf8, 0x00, 0x00, 0, 0, 0, 0};
    const GLuint dxt1Texture = texture(GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, dxt1, 8, true);
    const GLuint dxt3Texture = texture(GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, dxt3, 16, true);
    const GLuint dxt5Texture = texture(GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, dxt5, 16, true);
    const auto clearTo = [](float r, float g, float b, float a) {
        glClearColor(r, g, b, a);
        glClear(GL_COLOR_BUFFER_BIT);
    };
    glBindFramebuffer(GL_FRAMEBUFFER, plain);
    glDisable(GL_BLEND);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(redTexture, 1.f);
    check("plain", red, 2);
    clearTo(0.f, 0.f, 1.f, 1.f);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
    glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    draw(greenTexture, 1.f);
    glDisable(GL_BLEND);
    check("blend", {0, 128, 127, 128}, 3);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(dxt1Texture, 1.f);
    check("dxt1", red, 4);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(dxt3Texture, 1.f);
    check("dxt3", {255, 0, 0, 136}, 4);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(dxt5Texture, 1.f);
    check("dxt5", {255, 0, 0, 128}, 4);
    // half floats keep values past one: red drawn at 4, then copied at a quarter
    glBindFramebuffer(GL_FRAMEBUFFER, wide);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(redTexture, 4.f);
    glBindFramebuffer(GL_FRAMEBUFFER, plain);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(wideStorage, 0.25f);
    check("half float", red, 3);
    // the 10-bit floats: the same, then a blend into one (the lights blend), then a copy of one
    glBindFramebuffer(GL_FRAMEBUFFER, ten);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(redTexture, 4.f);
    glBindFramebuffer(GL_FRAMEBUFFER, plain);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(tenStorage, 0.25f);
    // (two bits of alpha: only the colours are compared)
    bool tenGood;
    {
        uint8_t got[4] = {};
        glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, got);
        tenGood = got[0] >= 252 && got[1] <= 3 && got[2] <= 3;
        vita::Log("selftest 10-bit float: %s (read %u %u %u %u, want 255 0 0 and any alpha)", tenGood ? "good" : "BAD", got[0], got[1], got[2], got[3]);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, ten);
    clearTo(0.f, 0.f, 1.f, 1.f);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
    glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    draw(greenTexture, 1.f);
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, plain);
    clearTo(0.f, 0.f, 0.f, 0.f);
    draw(tenStorage, 1.f);
    {
        // (two bits of alpha: 128 of 255 is stored as a third or two thirds)
        uint8_t blended[4] = {};
        glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, blended);
        const bool blendGood = blended[0] <= 6 && std::abs(int(blended[1]) - 128) <= 6 && std::abs(int(blended[2]) - 127) <= 6;
        vita::Log("selftest 10-bit float blend: %s (read %u %u %u %u, want 0 128 127 and any alpha)", blendGood ? "good" : "BAD", blended[0], blended[1], blended[2],
                  blended[3]);
        tenGood = tenGood && blendGood;
        const char* const asked = std::getenv("EDAY_HDR10");
        // (only when asked for: on the console a scene into one costs more than into half floats, 5.4 against 4.4 ms)
        GTenBit = asked && std::atoi(asked) != 0;
        vita::Log("hdr target: the scene colour is kept in %s (%s; the 10-bit self test: %s)", GTenBit ? "10-BIT FLOATS, half the bytes" : "half floats",
                  asked ? "EDAY_HDR10" : "not asked for", tenGood ? "good" : "BAD");
    }
    vita::Log("scene colour: %s", IsOneScene() ? "ONE SCENE: 8 bits as they are shown, every pixel shader ends with the final pass's curve (EDAY_ONE_SCENE)"
                                          : "half floats and a final pass (the package has no shaders for one scene)");
    // every swizzle mode the compressed formats are given (CompressedGxmFormat), with r, g, b apart: what the console reads
    // against what the table expects. sources r, g, b, a, 0, 1
    glBindFramebuffer(GL_FRAMEBUFFER, plain);
    std::vector<GLuint> modeTextures;
    const auto modes = [&](const char* kind, GLenum glFormat, const uint8_t* block, GLsizei bytes, uint32_t base, const uint8_t (&source)[6],
                           std::initializer_list<std::pair<uint32_t, std::array<uint8_t, 4>>> list) {
        const GLuint id = texture(glFormat, block, bytes, true);
        modeTextures.push_back(id);
        for (const auto& [bits, reads] : list) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, id);
            sceGxmTextureSetFormat(vglGetGxmTexture(GL_TEXTURE_2D), SceGxmTextureFormat(base | bits));
            clearTo(0.f, 0.f, 0.f, 0.f);
            draw(id, 1.f);
            const uint8_t want[4] = {source[reads[0]], source[reads[1]], source[reads[2]], source[reads[3]]};
            char name[48];
            std::snprintf(name, sizeof(name), "%s mode 0x%08x", kind, unsigned(bits));
            // (vita3k reads back zeros for everything: only a read that is not all zero counts against a mode)
            uint8_t seen[4] = {};
            glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, seen);
            static const bool trust = std::getenv("EDAY_TRUST_MODES") != nullptr;
            // (bc4 and bc5 blocks hold red, and red and green: the console reads other blue and
            // alpha than the 0 and 1 wanted. the game reads those formats' stored channels only (normal maps' xy,
            // specular masks' x), so only those count; else every normal map went to the cpu decode at four times the
            // memory. EDAY_STRICT_MODES=1: every channel counts)
            static const bool strict = std::getenv("EDAY_STRICT_MODES") != nullptr;
            const bool twoOrOne = base == SCE_GXM_TEXTURE_BASE_FORMAT_UBC5 || base == SCE_GXM_TEXTURE_BASE_FORMAT_SBC5 || base == SCE_GXM_TEXTURE_BASE_FORMAT_UBC4;
            bool good = check(name, want, 6);
            if (!good && twoOrOne && !strict) {
                bool stored = true;
                for (int c = 0; c < 4; c++)
                    if (reads[c] < 2)
                        stored = stored && std::abs(int(seen[c]) - int(want[c])) <= 6;
                if (stored) {
                    vita::Log("selftest %s: the stored channels are right; taken", name);
                    good = true;
                }
            }
            if (!good && (seen[0] | seen[1] | seen[2] | seen[3]) && !trust)
                GBadModes.insert(base | bits);
        }
    };
    // dxt1: 565 0xfc08 is r 255, g 130, b 66
    const uint8_t colour1[8] = {0x08, 0xfc, 0x00, 0x00, 0, 0, 0, 0};
    modes("dxt1", GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, colour1, 8, SCE_GXM_TEXTURE_BASE_FORMAT_UBC1, {255, 130, 66, 255, 0, 255},
          {{SCE_GXM_TEXTURE_SWIZZLE4_ABGR, {0, 1, 2, 3}}, {SCE_GXM_TEXTURE_SWIZZLE4_1BGR, {0, 1, 2, 5}}, {SCE_GXM_TEXTURE_SWIZZLE4_ARGB, {2, 1, 0, 3}},
           {SCE_GXM_TEXTURE_SWIZZLE4_1RGB, {2, 1, 0, 5}}, {SCE_GXM_TEXTURE_SWIZZLE4_RGBA, {3, 2, 1, 0}}});
    // dxt3 and dxt5 with the same colour and alpha 136 (dxt3: 4 bits 8) and 128 (dxt5): their modes were never tested, and
    // the console uses them (CompressedGxmFormat's Four for formats 19, 20, 52, 53)
    const uint8_t colour3[16] = {0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x08, 0xfc, 0x00, 0x00, 0, 0, 0, 0};
    const uint8_t colour35[16] = {128, 128, 0, 0, 0, 0, 0, 0, 0x08, 0xfc, 0x00, 0x00, 0, 0, 0, 0};
    const auto fourList = {std::pair<uint32_t, std::array<uint8_t, 4>>{SCE_GXM_TEXTURE_SWIZZLE4_ABGR, {0, 1, 2, 3}}, {SCE_GXM_TEXTURE_SWIZZLE4_1BGR, {0, 1, 2, 5}},
                           {SCE_GXM_TEXTURE_SWIZZLE4_ARGB, {2, 1, 0, 3}}, {SCE_GXM_TEXTURE_SWIZZLE4_1RGB, {2, 1, 0, 5}}, {SCE_GXM_TEXTURE_SWIZZLE4_RGBA, {3, 2, 1, 0}}};
    modes("dxt3", GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, colour3, 16, SCE_GXM_TEXTURE_BASE_FORMAT_UBC2, {255, 130, 66, 136, 0, 255}, fourList);
    modes("dxt5", GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, colour35, 16, SCE_GXM_TEXTURE_BASE_FORMAT_UBC3, {255, 130, 66, 128, 0, 255}, fourList);
    // bc5: r 200, g 60 (signed: r 100/127 -> 201, g -60/127 -> 0 once written)
    const uint8_t colour5[16] = {200, 200, 0, 0, 0, 0, 0, 0, 60, 60, 0, 0, 0, 0, 0, 0};
    const auto twoList = {std::pair<uint32_t, std::array<uint8_t, 4>>{SCE_GXM_TEXTURE_SWIZZLE2_GR, {0, 1, 4, 5}}, {SCE_GXM_TEXTURE_SWIZZLE2_00GR, {0, 1, 4, 4}},
                          {SCE_GXM_TEXTURE_SWIZZLE2_GRRR, {0, 0, 0, 1}}, {SCE_GXM_TEXTURE_SWIZZLE2_RGGG, {1, 1, 1, 0}},
                          {SCE_GXM_TEXTURE_SWIZZLE2_GRGR, {0, 1, 0, 1}}, {SCE_GXM_TEXTURE_SWIZZLE2_00RG, {1, 0, 4, 4}}};
    modes("bc5", GL_COMPRESSED_RG_RGTC2, colour5, 16, SCE_GXM_TEXTURE_BASE_FORMAT_UBC5, {200, 60, 0, 0, 0, 255}, twoList);
    const uint8_t signed5[16] = {100, 100, 0, 0, 0, 0, 0, 0, uint8_t(-60), uint8_t(-60), 0, 0, 0, 0, 0, 0};
    modes("signed bc5", GL_COMPRESSED_RG_RGTC2, signed5, 16, SCE_GXM_TEXTURE_BASE_FORMAT_SBC5, {201, 0, 0, 0, 0, 255}, twoList);
    // bc4: r 200
    const uint8_t colour4[8] = {200, 200, 0, 0, 0, 0, 0, 0};
    modes("bc4", GL_COMPRESSED_RED_RGTC1, colour4, 8, SCE_GXM_TEXTURE_BASE_FORMAT_UBC4, {200, 0, 0, 0, 0, 255},
          {{SCE_GXM_TEXTURE_SWIZZLE1_R, {0, 4, 4, 5}}, {SCE_GXM_TEXTURE_SWIZZLE1_000R, {0, 4, 4, 4}}, {SCE_GXM_TEXTURE_SWIZZLE1_111R, {0, 5, 5, 5}},
           {SCE_GXM_TEXTURE_SWIZZLE1_RRRR, {0, 0, 0, 0}}, {SCE_GXM_TEXTURE_SWIZZLE1_0RRR, {0, 0, 0, 4}}, {SCE_GXM_TEXTURE_SWIZZLE1_1RRR, {0, 0, 0, 5}},
           {SCE_GXM_TEXTURE_SWIZZLE1_R000, {4, 4, 4, 0}}, {SCE_GXM_TEXTURE_SWIZZLE1_R111, {5, 5, 5, 0}}});
    for (GLuint id : modeTextures) {
        ForgetUnits(id);
        glDeleteTextures(1, &id);
    }
    // the scissor is the gpu's region clip (__wrap_update_scissor_test): a draw scissored to 4..12 of a 64x64 target, read at 20
    // (outside the scissor, inside its 32 pixel tile) and at 40 (outside both). red at 20 means the console widens a scissor
    // to whole tiles (class 52; vita3k clips to the pixel and reads back zeros anyway)
    {
        GLuint storage, framebuffer;
        glGenTextures(1, &storage);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, storage);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, storage, 0);
        glDisable(GL_BLEND);
        clearTo(0.f, 0.f, 0.f, 0.f);
        const int32_t area[4] = {4, 4, 12, 12};
        SetScissor(area);
        glViewport(0, 0, 64, 64);
        glUseProgram(GBlitProgram);
        const float rect[4] = {0.f, 0.f, 1.f, 1.f};
        glUniform4fv(GBlitRect, 1, rect);
        glUniform4f(GBlitScale, 1.f, 1.f, 1.f, 1.f);
        glBindTexture(GL_TEXTURE_2D, redTexture);
        DrawCorners();
        SetScissor(nullptr);
        uint8_t inside[4] = {}, tile[4] = {}, outside[4] = {};
        glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, inside);
        glReadPixels(20, 20, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, tile);
        glReadPixels(40, 40, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, outside);
        vita::Log("selftest scissor: inside %u, same tile outside %u, other tile %u (red; %s)", inside[0], tile[0], outside[0],
                  !inside[0] ? "no reading" : tile[0] ? "the console WIDENS scissors to 32 pixel tiles" : "exact");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        FinishAll();
        glDeleteFramebuffers(1, &framebuffer);
        ForgetUnits(storage);
        glDeleteTextures(1, &storage);
    }
    // a scene's valid region (RegionOf): a 128x128 target cleared to green whole, then to red in a scene of its first 64x64. a red that does not
    // reach the region's own pixels turns the regions off. (the emulator draws all of it, and reads back zeros)
    {
        GLuint storage, framebuffer;
        glGenTextures(1, &storage);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, storage);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 128, 128, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, storage, 0);
        SetScissor(nullptr);
        glViewport(0, 0, 128, 128);
        clearTo(0.f, 1.f, 0.f, 1.f);
        glBindFramebuffer(GL_FRAMEBUFFER, plain);
        glFinish();
        GRegionTested.xMax = GRegionTested.yMax = 63;
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glViewport(0, 0, 128, 128);
        clearTo(1.f, 0.f, 0.f, 1.f);
        glBindFramebuffer(GL_FRAMEBUFFER, plain);
        glFinish();
        GRegionTested = {};
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        uint8_t inside[4] = {}, edge[4] = {}, outside[4] = {};
        glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, inside);
        glReadPixels(63, 63, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, edge);
        glReadPixels(100, 100, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, outside);
        const bool reads = inside[0] | inside[1] | edge[0] | edge[1] | outside[0] | outside[1];
        GRegionsBad = reads && (inside[0] < 200 || edge[0] < 200);
        vita::Log("selftest scene region: inside %u %u, its last pixel %u %u, outside %u %u (%s)", inside[0], inside[1], edge[0], edge[1], outside[0], outside[1],
                  !reads ? "no reading" : GRegionsBad ? "BAD: scenes stay whole" : outside[1] > 200 ? "good: tiles outside are left alone" : "tiles outside are drawn all the same");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        FinishAll();
        glDeleteFramebuffers(1, &framebuffer);
        ForgetUnits(storage);
        glDeleteTextures(1, &storage);
    }
    // what a full screen scene costs the gpu by the memory and format of its target: the emulator cannot tell (EDAY_NO_SPEEDTEST: left out)
    if (!std::getenv("EDAY_NO_SPEEDTEST")) {
        struct Kind {
            const char* Name;
            vglMemType Memory;
        };
        const Kind kinds[3] = {{"video", VGL_MEM_VRAM}, {"contiguous", VGL_MEM_PHYCONT}, {"main", VGL_MEM_RAM}};
        for (int wideTarget = 0; wideTarget < 3; wideTarget++)
            for (const Kind& kind : kinds) {
                const uint32_t room = 960u * 544u * (wideTarget == 1 ? 8u : 4u);
                void* const block = vglAlloc(room, kind.Memory);
                if (!block) {
                    vita::Log("selftest speed %s in %s memory: no room", wideTarget == 1 ? "half float" : wideTarget ? "10-bit float" : "8 bit", kind.Name);
                    continue;
                }
                sceDmacMemset(block, 0, room);
                GLuint storage, framebuffer;
                glGenTextures(1, &storage);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, storage);
                glTexImage2D(GL_TEXTURE_2D, 0, wideTarget == 1 ? GL_RGBA16F : wideTarget ? GL_RGB10F_A2_VGL : GL_RGBA, 8, 8, 0, GL_RGBA, wideTarget == 1 ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE,
                             nullptr);
                SceGxmTexture* const gxm = vglGetGxmTexture(GL_TEXTURE_2D);
                VglTextureHead* const head = HeadOf(gxm);
                if (head->Data)
                    vglFree(head->Data);
                head->Data = block;
                sceGxmTextureInitLinear(gxm, block, sceGxmTextureGetFormat(gxm), 960, 544, 1);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glGenFramebuffers(1, &framebuffer);
                glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, storage, 0);
                glDisable(GL_DEPTH_TEST);
                glDisable(GL_STENCIL_TEST);
                glDisable(GL_CULL_FACE);
                glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
                SetScissor(nullptr);
                // a scene of each sort: cleared only, four opaque full screen draws, four blended ones, cleared in a region of a quarter
                unsigned took[4] = {};
                for (int sort = 0; sort < 4; sort++) {
                    glFinish();
                    if (sort == 3)
                        GRegionTested = {479, 287};
                    const unsigned long long start = sceKernelGetProcessTimeWide();
                    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
                    glViewport(0, 0, 960, 544);
                    glDisable(GL_BLEND);
                    clearTo(0.f, 0.f, 0.f, 0.f);
                    if (sort == 2) {
                        glEnable(GL_BLEND);
                        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ZERO);
                        glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
                    }
                    glUseProgram(GBlitProgram);
                    const float rect[4] = {0.f, 0.f, 1.f, 1.f};
                    glUniform4fv(GBlitRect, 1, rect);
                    glUniform4f(GBlitScale, 1.f, 1.f, 1.f, 1.f);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, greenTexture);
                    for (int i = 0; sort && sort < 3 && i < 4; i++)
                        DrawCorners();
                    glDisable(GL_BLEND);
                    // (the scene ends when another target is bound)
                    glBindFramebuffer(GL_FRAMEBUFFER, plain);
                    glFinish();
                    took[sort] = unsigned(sceKernelGetProcessTimeWide() - start);
                    GRegionTested = {};
                }
                vita::Log("selftest speed %s in %s memory (960x544, ms): cleared only %.2f, four opaque draws %.2f, four blended draws %.2f, cleared in a region of 480x288 %.2f",
                          wideTarget == 1 ? "half float" : wideTarget ? "10-bit float" : "8 bit", kind.Name, took[0] / 1000., took[1] / 1000., took[2] / 1000., took[3] / 1000.);
                // what the vertex stage and the tiling take, with the shortest vertex program: small triangles from a list of their
                // own corners, a smaller set of them with vertices of 8 and of 44 bytes (what a vertex's size costs), then a grid whose
                // corners are shared, in rows and in a mixed order (what the order of an index list costs)
                if (wideTarget == 0 && kind.Memory == VGL_MEM_VRAM) {
                    for (int variant = 0; variant < 5; variant++) {
                        // (the wide vertices are copied into the vertex ring for every draw: fewer of them, and the same count
                        // with narrow ones beside it)
                        const int Across = variant == 1 || variant == 2 ? 30 : 60, Down = Across, Vertices = Across * Down * 6, Draws = variant == 1 || variant == 2 ? 4 : 6;
                        const int stride = variant == 2 ? 44 : 8;
                        const bool shared = variant >= 3;
                        std::vector<uint8_t> data;
                        std::vector<uint16_t> indices;
                        const auto put = [&data, stride](float x, float y) {
                            const size_t at = data.size();
                            data.resize(at + size_t(stride));
                            std::memcpy(&data[at], &x, 4);
                            std::memcpy(&data[at + 4], &y, 4);
                        };
                        if (!shared) {
                            for (int y = 0; y < Down; y++)
                                for (int x = 0; x < Across; x++) {
                                    const float x0 = x / float(Across), y0 = y / float(Down), x1 = x0 + 0.006f, y1 = y0 + 0.009f;
                                    const float corners[12] = {x0, y0, x1, y0, x0, y1, x1, y0, x1, y1, x0, y1};
                                    for (int i = 0; i < 6; i++)
                                        put(corners[i * 2], corners[i * 2 + 1]);
                                }
                        } else {
                            for (int y = 0; y <= Down; y++)
                                for (int x = 0; x <= Across; x++)
                                    put(x / float(Across), y / float(Down));
                            std::vector<uint32_t> cells(Across * Down);
                            for (uint32_t i = 0; i < cells.size(); i++)
                                cells[i] = i;
                            // (a fixed mix: the same on every boot)
                            uint32_t seed = 12345;
                            for (size_t i = cells.size(); variant == 4 && i > 1; i--) {
                                seed = seed * 1664525u + 1013904223u;
                                std::swap(cells[i - 1], cells[(seed >> 8) % i]);
                            }
                            for (const uint32_t cell : cells) {
                                const uint16_t a = uint16_t(cell / Across * (Across + 1) + cell % Across), b = uint16_t(a + 1), c = uint16_t(a + Across + 1), d = uint16_t(c + 1);
                                for (const uint16_t index : {a, b, c, b, d, c})
                                    indices.push_back(index);
                            }
                        }
                        glFinish();
                        const unsigned long long start = sceKernelGetProcessTimeWide();
                        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
                        glViewport(0, 0, 960, 544);
                        glDisable(GL_BLEND);
                        clearTo(0.f, 0.f, 0.f, 0.f);
                        glUseProgram(GBlitProgram);
                        const float rect[4] = {0.f, 0.f, 1.f, 1.f};
                        glUniform4fv(GBlitRect, 1, rect);
                        glUniform4f(GBlitScale, 1.f, 1.f, 1.f, 1.f);
                        glActiveTexture(GL_TEXTURE0);
                        glBindTexture(GL_TEXTURE_2D, greenTexture);
                        GJustBound = false;
                        if (cur_program) {
                            glBindBuffer(GL_ARRAY_BUFFER, 0);
                            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
                            VertexForm form;
                            AttributeForm attribute = {};
                            attribute.Size = 2;
                            attribute.Type = GL_FLOAT;
                            form.Attributes.push_back(attribute);
                            form.Stride = uint32_t(stride);
                            SetAttributes(form, data.data());
                            for (int i = 0; i < Draws; i++) {
                                if (shared)
                                    glDrawElements(GL_TRIANGLES, GLsizei(indices.size()), GL_UNSIGNED_SHORT, indices.data());
                                else
                                    glDrawArrays(GL_TRIANGLES, 0, Vertices);
                            }
                        }
                        glBindFramebuffer(GL_FRAMEBUFFER, plain);
                        glFinish();
                        const unsigned took = unsigned(sceKernelGetProcessTimeWide() - start);
                        const int triangles = Vertices / 3 * Draws;
                        static const char* const names[5] = {"small ones, 8 byte vertices", "fewer small ones, 8 byte vertices", "fewer small ones, 44 byte vertices",
                                                             "a grid with shared corners, in rows", "a grid with shared corners, mixed order"};
                        vita::Log("selftest speed triangles: %d as %s in %d draws took %.2f ms (%.1f million a second)", triangles, names[variant], Draws, took / 1000.,
                                  took ? double(triangles) / took : 0.);
                    }
                    // what a screen of pixels costs by its pixel shader, four blended screens each (hidden ones are not shaded):
                    // one texture read with its coordinate straight from the vertices, from the interpolator's second pair,
                    // and worked out in the shader; then four reads with a short sum, straight, and four worked out with a
                    // world shader's worth of arithmetic. the gaps say what the translated shaders' worked out reads and
                    // length cost on the console (nearly all of them have both)
                    {
                        static const char* const testVertex =
                            "uniform float4 u_rect;\n"
                            "void main(float2 a_at, float4 out v0 : TEXCOORD0, float4 out v1 : TEXCOORD1, float4 out v2 : TEXCOORD2, float4 out v3 : TEXCOORD3,\n"
                            "          float4 out position : POSITION)\n"
                            "{\n"
                            "    float2 at = u_rect.xy + a_at * u_rect.zw;\n"
                            "    v0 = float4(at, at);\n"
                            "    v1 = float4(at + 0.01, at);\n"
                            "    v2 = float4(at + 0.02, at);\n"
                            "    v3 = float4(at + 0.03, at);\n"
                            "    position = float4(a_at.x * 2.0 - 1.0, a_at.y * 2.0 - 1.0, 0.0, 1.0);\n"
                            "}\n";
                        static const char* const head = "uniform sampler2D t0 : TEXUNIT0;\nuniform float4 u_scale;\n";
                        static const char* const bodies[5] = {
                            "float4 main(float4 v0 : TEXCOORD0) : COLOR { return tex2D(t0, v0.xy) * u_scale; }\n",
                            "float4 main(float4 v0 : TEXCOORD0) : COLOR { return tex2D(t0, v0.zw) * u_scale; }\n",
                            "float4 main(float4 v0 : TEXCOORD0) : COLOR { return tex2D(t0, v0.xy * u_scale.xy + u_scale.zw) * u_scale; }\n",
                            "float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1, float4 v2 : TEXCOORD2, float4 v3 : TEXCOORD3) : COLOR\n"
                            "{\n"
                            "    float4 a = tex2D(t0, v0.xy), b = tex2D(t0, v1.xy), c = tex2D(t0, v2.xy), d = tex2D(t0, v3.xy);\n"
                            "    return (a * b + c * d) * u_scale;\n"
                            "}\n",
                            "float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1, float4 v2 : TEXCOORD2, float4 v3 : TEXCOORD3) : COLOR\n"
                            "{\n"
                            "    float4 a = tex2D(t0, v0.zw * u_scale.xy + u_scale.zw), b = tex2D(t0, v1.xy * u_scale.yx);\n"
                            "    float3 n = normalize(a.xyz * 2.0 - 1.0 + v2.xyz * u_scale.x);\n"
                            "    float4 c = tex2D(t0, v2.xy + n.xy * 0.02), d = tex2D(t0, v3.zw + n.yz * u_scale.w);\n"
                            "    float3 l0 = normalize(v1.xyz - u_scale.xyz), l1 = normalize(v3.xyz + u_scale.yzw), h = normalize(l0 + l1);\n"
                            "    float3 lit = c.xyz * saturate(dot(n, l0)) + d.xyz * saturate(dot(n, l1)) + b.xyz * pow(saturate(dot(n, h)), 12.0);\n"
                            "    float3 graded = pow(max(saturate(lit - u_scale.www * 0.01) * u_scale.xyz, 0.00001), u_scale.yyy + 0.5);\n"
                            "    float fog = saturate(dot(v0.xyz, u_scale.xyz) * 0.5 + length(v2.xy) * u_scale.w);\n"
                            "    return float4(lerp(graded, u_scale.zzz, fog) * (0.5 + 0.5 * dot(graded, float3(0.3, 0.59, 0.11))), a.w * b.w) * u_scale;\n"
                            "}\n"};
                        static const char* const names[5] = {"one read straight from the vertices", "one read from the interpolator's second pair", "one read worked out",
                                                             "four reads straight and a short sum", "four reads worked out and a world shader's arithmetic"};
                        GCompileNow = true;
                        const GLuint vertex = Compile(GL_CG_VERTEX_SHADER_EXT, testVertex, "pixeltest_v");
                        for (int variant = 0; variant < 5; variant++) {
                            const std::string text = std::string(head) + bodies[variant];
                            const GLuint pixel = Compile(GL_CG_FRAGMENT_SHADER_EXT, text.c_str(), "pixeltest_f");
                            const GLuint program = LinkCorners(vertex, pixel);
                            if (!program) {
                                vita::Log("selftest speed pixels: %s: its program is not in the package", names[variant]);
                                continue;
                            }
                            // (twice: the first go pays for the program's first use, the second is the one that counts)
                            unsigned took = 0;
                            for (int go = 0; go < 2; go++) {
                                glFinish();
                                const unsigned long long start = sceKernelGetProcessTimeWide();
                                glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
                                glViewport(0, 0, 960, 544);
                                glDisable(GL_BLEND);
                                clearTo(0.f, 0.f, 0.f, 0.f);
                                glEnable(GL_BLEND);
                                glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ONE, GL_ONE);
                                glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
                                glUseProgram(program);
                                const float rect[4] = {0.f, 0.f, 1.f, 1.f};
                                glUniform4fv(PlaceIn(program, "u_rect"), 1, rect);
                                glUniform4f(PlaceIn(program, "u_scale"), 0.25f, 0.5f, 0.125f, 0.0625f);
                                glActiveTexture(GL_TEXTURE0);
                                glBindTexture(GL_TEXTURE_2D, greenTexture);
                                for (int i = 0; i < 4; i++)
                                    DrawCorners();
                                glDisable(GL_BLEND);
                                glBindFramebuffer(GL_FRAMEBUFFER, plain);
                                glFinish();
                                took = unsigned(sceKernelGetProcessTimeWide() - start);
                            }
                            vita::Log("selftest speed pixels: four blended screens of %s took %.2f ms", names[variant], took / 1000.);
                            glUseProgram(0);
                            glDeleteProgram(program);
                        }
                        GCompileNow = false;
                    }
                }
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                FinishAll();
                glDeleteFramebuffers(1, &framebuffer);
                ForgetUnits(storage);
                glDeleteTextures(1, &storage);
            }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    FinishAll();
    for (GLuint framebuffer : {plain, wide, ten})
        glDeleteFramebuffers(1, &framebuffer);
    for (GLuint id : {plainStorage, wideStorage, tenStorage, redTexture, greenTexture, dxt1Texture, dxt3Texture, dxt5Texture}) {
        ForgetUnits(id);
        glDeleteTextures(1, &id);
    }
    GUsedProgram = 0;
    GSet.Known = false;
}


// a texture over the whole of what is bound
void DrawTexture(HostTexture* from, const float* rect, float scale)
{
    GUsedProgram = 0;
    GSet.Known = false;
    SetScissor(nullptr);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(GBlitProgram);
    glUniform4fv(GBlitRect, 1, rect);
    glUniform4f(GBlitScale, scale, scale, scale, scale);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, from->Id);
    DrawCorners();
}

// the views of a texture's levels and faces, let go of with it (above Copy)
void DropViews(HostTexture* texture);
// a clear of part of the target, exactly (above Copy)
void ClearRect(GLbitfield bits, const int32_t* area, const float* colour, float depth, uint32_t stencil);

}

// what each of r, g, b, a of a compressed texture reads, as an index into r, g, b, a, 0, 1. channels the block does not
// hold read 0 (alpha 1), as the mac's bc4 and bc5 do.
static void CompressedSources(const TextureDesc& desc, uint8_t* out)
{
    const uint32_t channels = desc.Format == 58 || desc.Format == 59 ? 1 : desc.Format == 49 || desc.Format == 60 ? 2 : 4;
    for (uint32_t i = 0; i < 4; i++) {
        uint8_t from = desc.Swizzle[i] < 6 ? desc.Swizzle[i] : uint8_t(i);
        if (from < 4 && from >= channels)
            from = from == 3 ? 5 : 4;
        out[i] = from;
    }
}

// the gxm format of a compressed texture with its fetch swizzle in the format's swizzle bits. false when the gxm has no
// mode for that swizzle (only modes that read the same whichever way their names are taken are used).
static bool CompressedGxmFormat(const TextureDesc& desc, SceGxmTextureFormat* format, SceGxmTextureFormat* plain)
{
    struct Mode {
        uint32_t Bits;
        uint8_t Reads[4];
    };
    static const Mode Four[] = {{SCE_GXM_TEXTURE_SWIZZLE4_ABGR, {0, 1, 2, 3}}, {SCE_GXM_TEXTURE_SWIZZLE4_1BGR, {0, 1, 2, 5}},
                                {SCE_GXM_TEXTURE_SWIZZLE4_ARGB, {2, 1, 0, 3}}, {SCE_GXM_TEXTURE_SWIZZLE4_1RGB, {2, 1, 0, 5}},
                                {SCE_GXM_TEXTURE_SWIZZLE4_RGBA, {3, 2, 1, 0}}};
    // (vitaGL's plain bc5 and bc4 modes, gr and r, are taken to read as the mac's)
    static const Mode Two[] = {{SCE_GXM_TEXTURE_SWIZZLE2_GR, {0, 1, 4, 5}},   {SCE_GXM_TEXTURE_SWIZZLE2_00GR, {0, 1, 4, 4}},
                               {SCE_GXM_TEXTURE_SWIZZLE2_GRRR, {0, 0, 0, 1}}, {SCE_GXM_TEXTURE_SWIZZLE2_RGGG, {1, 1, 1, 0}},
                               {SCE_GXM_TEXTURE_SWIZZLE2_GRGR, {0, 1, 0, 1}}, {SCE_GXM_TEXTURE_SWIZZLE2_00RG, {1, 0, 4, 4}}};
    static const Mode One[] = {{SCE_GXM_TEXTURE_SWIZZLE1_R, {0, 4, 4, 5}},    {SCE_GXM_TEXTURE_SWIZZLE1_000R, {0, 4, 4, 4}},
                               {SCE_GXM_TEXTURE_SWIZZLE1_111R, {0, 5, 5, 5}}, {SCE_GXM_TEXTURE_SWIZZLE1_RRRR, {0, 0, 0, 0}},
                               {SCE_GXM_TEXTURE_SWIZZLE1_0RRR, {0, 0, 0, 4}}, {SCE_GXM_TEXTURE_SWIZZLE1_1RRR, {0, 0, 0, 5}},
                               {SCE_GXM_TEXTURE_SWIZZLE1_R000, {4, 4, 4, 0}}, {SCE_GXM_TEXTURE_SWIZZLE1_R111, {5, 5, 5, 0}}};
    uint32_t base;
    const Mode* modes;
    size_t count;
    switch (desc.Format) {
    case 18: case 51: base = SCE_GXM_TEXTURE_BASE_FORMAT_UBC1; modes = Four; count = std::size(Four); break;
    case 19: case 52: base = SCE_GXM_TEXTURE_BASE_FORMAT_UBC2; modes = Four; count = std::size(Four); break;
    case 20: case 53: base = SCE_GXM_TEXTURE_BASE_FORMAT_UBC3; modes = Four; count = std::size(Four); break;
    // signed ones read -1 to 1, as the mac's snorm bc5 and bc4
    case 49: base = desc.Signed ? SCE_GXM_TEXTURE_BASE_FORMAT_SBC5 : SCE_GXM_TEXTURE_BASE_FORMAT_UBC5; modes = Two; count = std::size(Two); break;
    // (not compressed, for the textures that are read where they lie)
    case 6: base = SCE_GXM_TEXTURE_BASE_FORMAT_U8U8U8U8; modes = Four; count = std::size(Four); break;
    // (dxt3a, 58, is no bc4: it is decoded)
    case 59: base = desc.Signed ? SCE_GXM_TEXTURE_BASE_FORMAT_SBC4 : SCE_GXM_TEXTURE_BASE_FORMAT_UBC4; modes = One; count = std::size(One); break;
    default: return false;
    }
    // what vitaGL sets on upload
    *plain = SceGxmTextureFormat(base == SCE_GXM_TEXTURE_BASE_FORMAT_UBC5 ? uint32_t(SCE_GXM_TEXTURE_FORMAT_UBC5_GR)
                                 : base == SCE_GXM_TEXTURE_BASE_FORMAT_UBC4 ? uint32_t(SCE_GXM_TEXTURE_FORMAT_UBC4_R)
                                 : base | SCE_GXM_TEXTURE_SWIZZLE4_ABGR);
    uint8_t reads[4];
    CompressedSources(desc, reads);
    for (size_t i = 0; i < count; i++)
        if (std::memcmp(modes[i].Reads, reads, 4) == 0 && !GBadModes.count(base | modes[i].Bits)) {
            *format = SceGxmTextureFormat(base | modes[i].Bits);
            return true;
        }
    return false;
}

// a bc4 or bc3 alpha block's 16 values; signed ones as int8 bit patterns (-127 to 127)
static void DecodeAlphaBlock(const uint8_t* b, bool isSigned, uint8_t* out)
{
    float a0, a1;
    if (isSigned) {
        a0 = float(std::max<int8_t>(int8_t(b[0]), -127));
        a1 = float(std::max<int8_t>(int8_t(b[1]), -127));
    } else {
        a0 = b[0];
        a1 = b[1];
    }
    float table[8] = {a0, a1};
    if (a0 > a1) {
        for (int i = 1; i < 7; i++)
            table[i + 1] = (a0 * float(7 - i) + a1 * float(i)) / 7.f;
    } else {
        for (int i = 1; i < 5; i++)
            table[i + 1] = (a0 * float(5 - i) + a1 * float(i)) / 5.f;
        table[6] = isSigned ? -127.f : 0.f;
        table[7] = isSigned ? 127.f : 255.f;
    }
    uint64_t bits = 0;
    for (int i = 0; i < 6; i++)
        bits |= uint64_t(b[2 + i]) << (8 * i);
    for (int i = 0; i < 16; i++) {
        const float v = std::round(table[bits >> (3 * i) & 7]);
        out[i] = isSigned ? uint8_t(int8_t(v)) : uint8_t(v);
    }
}

// a bc1 to bc3 colour block's 16 texels as rgba bytes (alpha 255, or 0 for bc1's transparent texels)
static void DecodeColourBlock(const uint8_t* b, bool threeColour, uint8_t (*out)[4])
{
    const uint32_t c[2] = {uint32_t(b[0] | b[1] << 8), uint32_t(b[2] | b[3] << 8)};
    uint8_t table[4][4];
    for (int k = 0; k < 2; k++) {
        table[k][0] = uint8_t((c[k] >> 11 & 31) * 255 / 31);
        table[k][1] = uint8_t((c[k] >> 5 & 63) * 255 / 63);
        table[k][2] = uint8_t((c[k] & 31) * 255 / 31);
        table[k][3] = 255;
    }
    const bool four = !threeColour || c[0] > c[1];
    for (int i = 0; i < 3; i++) {
        if (four) {
            table[2][i] = uint8_t((2 * table[0][i] + table[1][i] + 1) / 3);
            table[3][i] = uint8_t((table[0][i] + 2 * table[1][i] + 1) / 3);
        } else {
            table[2][i] = uint8_t((table[0][i] + table[1][i]) / 2);
            table[3][i] = 0;
        }
    }
    table[2][3] = 255;
    table[3][3] = four ? 255 : 0;
    const uint32_t bits = uint32_t(b[4]) | uint32_t(b[5]) << 8 | uint32_t(b[6]) << 16 | uint32_t(b[7]) << 24;
    for (int i = 0; i < 16; i++)
        std::memcpy(out[i], table[bits >> (2 * i) & 3], 4);
}

// a level of a compressed texture as 8_8_8_8 texels (signed bc4 and bc5 as signed bytes), before the fetch swizzle.
// channels the block does not hold are 0, alpha 1.
static void DecodeBlocks(uint32_t format, bool isSigned, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height, std::vector<uint8_t>& out)
{
    out.assign(size_t(width) * height * 4, 0);
    const bool one = format == 58 || format == 59, two = format == 49 || format == 60;
    const bool snorm = isSigned && (one || two);
    const uint32_t block = format == 18 || format == 51 || one || format == 60 || format == 61 ? 8 : 16;
    for (uint32_t by = 0; by < (height + 3) / 4; by++)
        for (uint32_t bx = 0; bx < (width + 3) / 4; bx++) {
            const uint8_t* b = static_cast<const uint8_t*>(data) + size_t(by) * rowBytes + size_t(bx) * block;
            uint8_t texels[16][4] = {};
            if (format == 58 || format == 61) {
                // dxt3a: 4 bit values, texel i in bits 4i, times 17 (signed: those bytes as int8). dxt3a_as_1_1_1_1: each
                // value's top bit in all four channels (xenia's loaders)
                uint64_t bits = 0;
                for (int i = 0; i < 8; i++)
                    bits |= uint64_t(b[i]) << (8 * i);
                for (int i = 0; i < 16; i++) {
                    const uint32_t v = uint32_t(bits >> (4 * i) & 15);
                    if (format == 58) {
                        texels[i][0] = uint8_t(v * 17);
                        texels[i][3] = snorm ? 127 : 255;
                    } else {
                        std::memset(texels[i], v & 8 ? 255 : 0, 4);
                    }
                }
            } else if (format == 60) {
                // ctx1: endpoints g0 r0 g1 r1 (bytes 0 to 3), dxt1's four colour indices, thirds truncated (xenia's
                // texture_load_ctx1); signed endpoints as int8
                const uint32_t bits = uint32_t(b[4]) | uint32_t(b[5]) << 8 | uint32_t(b[6]) << 16 | uint32_t(b[7]) << 24;
                int e[2][2];
                for (int k = 0; k < 2; k++)
                    for (int c = 0; c < 2; c++)
                        e[k][c] = snorm ? int(int8_t(b[k * 2 + (c == 0 ? 1 : 0)])) : int(b[k * 2 + (c == 0 ? 1 : 0)]);
                static const int Weight1[4] = {0, 3, 1, 2};
                for (int i = 0; i < 16; i++) {
                    const int w = Weight1[bits >> (2 * i) & 3];
                    for (int c = 0; c < 2; c++)
                        texels[i][c] = uint8_t(((3 - w) * e[0][c] + w * e[1][c]) / 3);
                    texels[i][3] = snorm ? 127 : 255;
                }
            } else if (one || two) {
                uint8_t values[16];
                for (int k = 0; k < (two ? 2 : 1); k++) {
                    DecodeAlphaBlock(b + k * 8, snorm, values);
                    for (int i = 0; i < 16; i++)
                        texels[i][k] = values[i];
                }
                for (int i = 0; i < 16; i++)
                    texels[i][3] = snorm ? 127 : 255;
            } else {
                DecodeColourBlock(b + (block == 16 ? 8 : 0), block == 8, texels);
                if (format == 19 || format == 52) {
                    for (int i = 0; i < 16; i++)
                        texels[i][3] = uint8_t((b[i / 2] >> (i % 2 * 4) & 15) * 17);
                } else if (block == 16) {
                    uint8_t values[16];
                    DecodeAlphaBlock(b, false, values);
                    for (int i = 0; i < 16; i++)
                        texels[i][3] = values[i];
                }
            }
            for (uint32_t i = 0; i < 16; i++) {
                const uint32_t x = bx * 4 + i % 4, y = by * 4 + i / 4;
                if (x < width && y < height)
                    std::memcpy(&out[(size_t(y) * width + x) * 4], texels[i], 4);
            }
        }
}

// a block format: one vitaGL takes, or ctx1 and dxt3a_as_1_1_1_1, which are always decoded
static bool IsBlockFormat(uint32_t format)
{
    return CompressedFormat(format) != 0 || format == 60 || format == 61;
}

// a texture's line in GFormatBytes
inline size_t& FormatBucket(const HostTexture* texture)
{
    const uint32_t format = texture->Desc.Format & 63;
    return GFormatBytes[format][IsBlockFormat(texture->Desc.Format) && !texture->Compressed];
}

void LeaveLent(HostTexture* texture);

Texture NewTexture(const TextureDesc& desc)
{
    HostTexture* texture = new HostTexture;
    CENSUS_HOLD("gpu/texture", "texture records (targets too)", 1);
    texture->Desc = desc;
    // (a texture from a file is a whole picture; one a copy of a screen sized one lands in becomes one, Copy)
    texture->View = (desc.RenderTarget || desc.DepthStencil) && !desc.Cube && !desc.Volume && desc.Levels <= 1 && IsViewSize(desc.Width, desc.Height);
    texture->GameW = desc.Width;
    texture->GameH = desc.Height;
    texture->Target = desc.Cube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
    // a swizzle the gxm has no mode for: the texture is decoded on upload and kept uncompressed
    SceGxmTextureFormat format, plain;
    const bool moded = CompressedGxmFormat(desc, &format, &plain);
    texture->Compressed = CompressedFormat(desc.Format) != 0 && moded;
    return texture;
}

void MakeTexture(Texture handle)
{
    GTextures.insert(static_cast<const HostTexture*>(handle));
    GTexturesAt++;
    Open();
    HostTexture* texture = static_cast<HostTexture*>(handle);
    if (!texture->Desc.DepthStencil)
        glGenTextures(1, &texture->Id);
}

size_t UploadBytes(Texture handle, uint32_t rowBytes, uint32_t height)
{
    return size_t(rowBytes) * (IsBlockFormat(static_cast<const HostTexture*>(handle)->Desc.Format) ? std::max<uint32_t>((height + 3) / 4, 1) : height);
}

// vitaGL frees deleted memory 4 presents later; a loading screen presents a few times a second, so freed textures stood
// in video memory until it ran out. With the gpu idle (glFinish) four
// collection cycles free them at once. Done at a present: after textures were destroyed
// (a movie's end, a level's unload), and when video memory is low (at most every 2 s).
std::set<HostTexture*> GStaying; // those it moved into the game heap's
extern "C" int garbage_collector(unsigned int args, void* arg);
size_t GReleaseBytes; // destroyed since the last release
void ReleaseFreedWhenDue()
{
    // (each waits for the gpu to run dry. one that gave nothing back makes the next one wait twice as long, up to some 17 minutes)
    static unsigned long long lastLow, pause = 2000000;
    const unsigned long long now = sceKernelGetProcessTimeWide();
    bool due = GReleaseBytes > 2 * 1024 * 1024;
    if (!due && now - lastLow > pause) {
        if (CountsMemory() && vglMemFree(VGL_MEM_VRAM) < 8 * 1024 * 1024) {
            lastLow = now;
            due = true;
        }
    }
    if (!due)
        return;
    CENSUS_SCOPE("gpu/memory", "freed memory collected at a present");
    CENSUS_ADD("gpu/memory", "bytes destroyed since the last time", GReleaseBytes);
    GReleaseBytes = 0;
    // (vita3k reads what was just freed a moment longer, whatever is waited for, and crashes now and then: there it goes four frames
    // later, as vitaGL has it)
    if (!CountsMemory())
        return;
    const size_t before = vglMemFree(VGL_MEM_VRAM), beforeMain = vglMemFree(VGL_MEM_RAM);
    FinishAll();
    for (int i = 0; i < 4; i++)
        garbage_collector(0, nullptr);
    const size_t after = vglMemFree(VGL_MEM_VRAM), afterMain = vglMemFree(VGL_MEM_RAM);
    const bool gained = after > before + 256 * 1024 || afterMain > beforeMain + 256 * 1024;
    pause = gained ? 2000000 : std::min(pause * 2, 1024000000ull);
    if (gained || after < 8 * 1024 * 1024)
        vita::Log("released freed memory: cdram %u -> %u KB free, main %u -> %u KB free", unsigned(before / 1024), unsigned(after / 1024),
                  unsigned(beforeMain / 1024), unsigned(afterMain / 1024));
}

// freed textures stand in vitaGL's lists until a few presents later, and a game thread that waits for memory shows none
void ReleaseFreedNow()
{
    GReleaseBytes = 0;
    if (!CountsMemory())
        return;
    const size_t before = vglMemFree(VGL_MEM_VRAM), beforeMain = vglMemFree(VGL_MEM_RAM);
    FinishAll();
    GCollections++;
    for (int i = 0; i < 4; i++)
        garbage_collector(0, nullptr);
    vita::Log("released freed memory for a request: cdram %u -> %u KB free, main %u -> %u KB free", unsigned(before / 1024),
              unsigned(vglMemFree(VGL_MEM_VRAM) / 1024), unsigned(beforeMain / 1024), unsigned(vglMemFree(VGL_MEM_RAM) / 1024));
}

void DestroyTexture(Texture handle)
{
    GSet.Known = false;
    HostTexture* texture = static_cast<HostTexture*>(handle);
    if (!texture)
        return;
    CENSUS_SCOPE("gpu/texture", "textures destroyed (all framebuffers looked through)");
    CENSUS_ADD("gpu/texture", "framebuffers looked through for a destroyed texture", GFramebuffers.size());
    CENSUS_HOLD("gpu/texture", "texture records (targets too)", -1);
    GTargets.erase(texture);
    GUnlent.erase(texture);
    GStaying.erase(texture);
    if (GBoundColour == texture || GBoundDepth == texture) {
        GBoundScene = nullptr;
        GBoundColour = GBoundDepth = nullptr;
    }
    DropRim(texture);
    // the targets whose pictures it holds get them back first
    Settle(texture, true);
    DropHeld(texture);
    DropViews(texture);
    for (auto it = GFramebuffers.begin(); it != GFramebuffers.end();) {
        if (it->first.first == texture && it->first.second && it->first.second->Colour == texture)
            const_cast<HostTexture*>(it->first.second)->Colour = nullptr;
        if (it->first.first == texture || it->first.second == texture) {
            // vitaGL would free the shared depth with it
            reinterpret_cast<VglFramebuffer*>(it->second)->Depth = nullptr;
            // and the render target others use
            reinterpret_cast<VglFramebuffer*>(it->second)->Target = nullptr;
            glDeleteFramebuffers(1, &it->second);
            it = GFramebuffers.erase(it);
        } else {
            ++it;
        }
    }
    // (textures it was resolved to and the depths shared by targets without one keep the pointer, so the record stays, also when its
    // memory went to others before)
    if (texture->DepthData || texture->Desc.DepthStencil) {
        if (texture->DepthData)
            DropDepth(texture, true);
        return;
    }
    if (texture->TargetMade && !texture->Lent && !texture->NoColour && texture->Id) {
        const size_t room = size_t((texture->Desc.Width + 7) & ~7u) * texture->Desc.Height * TargetTexel(texture->Desc.Format);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture->Id);
        VglTextureHead* const head = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
        if (room >= KeptLeast && head->Data) {
            KeepBlock(head->Data, room);
            head->Data = nullptr;
        }
    }
    (texture->Desc.RenderTarget || !texture->Levels ? GTargetBytes : GTextureBytes) -= texture->Bytes;
    GReleaseBytes += texture->Bytes;
    if (texture->DrawnWindow)
        GEverDrawnBytes -= texture->Bytes;
    if (!texture->Desc.RenderTarget && texture->Levels)
        FormatBucket(texture) -= texture->Bytes;
    LeaveLent(texture);
    if (texture->Id) {
        ForgetUnits(texture->Id);
        glDeleteTextures(1, &texture->Id);
    }
    GTextures.erase(texture);
    delete texture;
}

// a freed buffer's index buffer, converted vertices and in place record let go of
// all that was drawn so far is done, on the gpu too
void FinishGpu() { FinishAll(); }

void ForgetBuffer(uint64_t id)
{
    if (!id)
        return;
    const auto indices = GIndices.find(id);
    if (indices != GIndices.end()) {
        if (indices->second.Buffer) {
            glDeleteBuffers(1, &indices->second.Buffer);
            GIndexCopies -= indices->second.Size;
        }
        // (ids are never given twice, so a record left here would stay for good)
        if (GLastIndexId == id)
            GLastIndices = nullptr;
        GIndices.erase(indices);
    }
    // (the copies are in the order of their buffers)
    for (auto at = GVertices.lower_bound(VertexKey{id, {}, 0, 0, 0}); at != GVertices.end() && std::get<0>(at->first) == id;) {
        if (at->second.Data) {
            CENSUS_ADD("gpu/memory", "vertex copies of freed buffers let go of", 1);
            vglLazyFree(at->second.Data);
            GKeptEpoch++;
            GBufferBytes -= at->second.Bytes;
        }
        at = GVertices.erase(at);
    }
}

// dev aid (EDAY_THREAD_TIME): the uploads, by size, format and level, logged every 300 frames
std::map<uint64_t, uint32_t> GUploads;
// (the per draw and per bind traces: EDAY_THREAD_TIME=2 only; 1, the default on the vita, is the cheap breakdowns)
bool UploadLog()
{
    static int logState = -1;
    if (__builtin_expect(logState < 0, 0)) {
        const char* level = std::getenv("EDAY_THREAD_TIME");
        logState = level && std::atoi(level) >= 2 ? 1 : 0;
    }
    const bool log = logState != 0;
    return log;
}

// the gxm's 8 bit format that gives a one byte texel's channels what the fetch swizzle does (they went up as 8_8_8_8, four
// times the memory). false when there is none.
static bool ByteGxmFormat(const TextureDesc& desc, SceGxmTextureFormat* format)
{
    if (TexelBytes(desc.Format) != 1 || desc.Signed || desc.Cube || desc.Volume || desc.RenderTarget)
        return false;
    // x, y, z, w: r the texel, 0, 1
    char is[5] = {};
    for (int i = 0; i < 4; i++)
        is[i] = desc.Swizzle[i] == 4 ? '0' : desc.Swizzle[i] == 5 ? '1' : 'r';
    // (the gxm's names go from w to x)
    static const struct {
        const char* Is;
        SceGxmTextureFormat Format;
    } formats[] = {{"rrrr", SCE_GXM_TEXTURE_FORMAT_U8_RRRR}, {"rrr1", SCE_GXM_TEXTURE_FORMAT_U8_1RRR}, {"rrr0", SCE_GXM_TEXTURE_FORMAT_U8_0RRR},
                   {"000r", SCE_GXM_TEXTURE_FORMAT_U8_R000}, {"111r", SCE_GXM_TEXTURE_FORMAT_U8_R111}, {"r000", SCE_GXM_TEXTURE_FORMAT_U8_000R},
                   {"r111", SCE_GXM_TEXTURE_FORMAT_U8_111R}};
    for (const auto& one : formats)
        if (std::strcmp(one.Is, is) == 0) {
            *format = one.Format;
            return true;
        }
    static int told;
    if (told++ < 8)
        vita::Log("8 bit texture %ux%u format %u reads as %s: kept as 8_8_8_8", unsigned(desc.Width), unsigned(desc.Height), unsigned(desc.Format), is);
    return false;
}

// a gxm texture pointed at other memory (stride 0: vitaGL's own linear layout), its sampling kept
static bool Retarget(SceGxmTexture* gxm, const void* data, uint32_t width, uint32_t height, uint32_t stride)
{
    const SceGxmTextureFormat format = sceGxmTextureGetFormat(gxm);
    const SceGxmTextureFilter min = sceGxmTextureGetMinFilter(gxm), mag = sceGxmTextureGetMagFilter(gxm);
    const SceGxmTextureMipFilter mip = sceGxmTextureGetMipFilter(gxm);
    const SceGxmTextureAddrMode u = sceGxmTextureGetUAddrMode(gxm), v = sceGxmTextureGetVAddrMode(gxm);
    const int result = stride ? sceGxmTextureInitLinearStrided(gxm, data, format, width, height, stride) : sceGxmTextureInitLinear(gxm, data, format, width, height, 0);
    if (result < 0)
        return false;
    sceGxmTextureSetMinFilter(gxm, min);
    sceGxmTextureSetMagFilter(gxm, mag);
    sceGxmTextureSetMipFilter(gxm, mip);
    sceGxmTextureSetUAddrMode(gxm, u);
    sceGxmTextureSetVAddrMode(gxm, v);
    return true;
}

// (asked on any thread)
static bool PlacedFormat(const TextureDesc& desc, SceGxmTextureFormat* format)
{
    static const bool off = std::getenv("EDAY_NO_PLACED") != nullptr;
    SceGxmTextureFormat plain;
    if (off || desc.Cube || desc.Volume || desc.RenderTarget || desc.DepthStencil || desc.ResolveTarget || (desc.Format == 6 && desc.Signed))
        return false;
    return CompressedGxmFormat(desc, format, &plain) || ByteGxmFormat(desc, format);
}
bool ReadsPlaced(const TextureDesc& desc)
{
    SceGxmTextureFormat format;
    return PlacedFormat(desc, &format);
}
void PlaceTexture(Texture handle, const void* data)
{
    HostTexture* const texture = static_cast<HostTexture*>(handle);
    SceGxmTextureFormat format;
    if (!texture || !texture->Id || !PlacedFormat(texture->Desc, &format))
        return;
    GTexturesAt++;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    // vitaGL's record from a small texture, whose memory goes again
    const uint8_t none[4] = {};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
    SceGxmTexture* const gxm = vglGetGxmTexture(GL_TEXTURE_2D);
    VglTextureHead* const head = HeadOf(gxm);
    vglFree(head->Data);
    head->Data = nullptr;
    const uint32_t levels = std::max(texture->Desc.Levels, 1u);
    if (const int result = sceGxmTextureInitSwizzled(gxm, data, format, texture->Desc.Width, texture->Desc.Height, levels); result < 0) {
        static int told;
        if (told++ < 8)
            vita::Log("a placed texture %ux%u, %u levels, format %u: %x", unsigned(texture->Desc.Width), unsigned(texture->Desc.Height), unsigned(levels),
                      unsigned(texture->Desc.Format), unsigned(result));
        return;
    }
    head->MipCount = static_cast<uint8_t>(levels);
    head->UseMips = levels > 1;
    texture->Levels = levels;
    texture->Filled = true;
    texture->TopWidth = texture->Desc.Width;
    texture->TopHeight = texture->Desc.Height;
    texture->WrapS = texture->WrapT = texture->Mag = texture->Min = -1;
    GSet.Known = false;
}

// a movie plane (one byte texels,
// handed on from its own memory) is read by the gpu where bink wrote it, in the game block the gpu has
// mapped. the first upload makes vitaGL's texture (its format); later ones only point it at the plane. the d3d layer's
// BlockUntilNotBusy waits for the gpu's fence before bink writes the buffer again (VitaSubmit.cpp UploadTaken)
static bool ReadInPlace(HostTexture* texture, uint32_t level, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    if (!InPlaceOn() || level || !texture->Filled || texture->Levels != 1 || texture->Target != GL_TEXTURE_2D || TexelBytes(texture->Desc.Format) != 1 ||
        texture->TargetMade || texture->Lent || (rowBytes & 15) || (reinterpret_cast<uintptr_t>(data) & 15) || width < 64 || !InGpuPools(data))
        return false;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    SceGxmTexture* gxm = vglGetGxmTexture(GL_TEXTURE_2D);
    if (sceGxmTextureGetData(gxm) != data && !Retarget(gxm, data, width, height, rowBytes))
        return false;
    if (!texture->InPlace) {
        texture->InPlace = true;
        static int told;
        if (told++ < 8)
            vita::Log("movie plane %ux%u read in place (stride %u)", unsigned(width), unsigned(height), unsigned(rowBytes));
    }
    GSet.Known = false;
    return true;
}

// a level that is there already is about to be written: vitaGL moves a texture that was drawn in the last frames to new memory
// first, as the gpu may still read the old, but it does not see the draws that are sent past it. it is told here (the frame of the
// last draw stands in front of its record). EDAY_WRITE_DRAWN=1: written where the gpu reads. (the texture is bound)
static void RenewStorage(HostTexture* texture)
{
    static const bool off = std::getenv("EDAY_WRITE_DRAWN") != nullptr;
    if (off || !texture->Sampled || texture->RenewedAt == GFrame + 1)
        return;
    texture->RenewedAt = GFrame + 1;
    reinterpret_cast<uint32_t*>(HeadOf(vglGetGxmTexture(texture->Target)))[-1] = vgl_framecount;
    static uint32_t times;
    if (++times == 1 || times % 4096 == 0)
        vita::Log("textures written again after draws of them: %u so far, this one %ux%u format %u", unsigned(times), unsigned(texture->Desc.Width), unsigned(texture->Desc.Height),
                  unsigned(texture->Desc.Format));
}

// a level of a cube's face, in a layout of all six faces with all their levels. vitaGL knows one level of a cube and takes each
// further one for a new texture: a cube with levels ended as one of a single texel a face, over the memory of the others.
// a face is its whole chain in morton order, padded to 2 KB from 32 texels on. false: vitaGL's own upload is right for it.
// EDAY_OLD_CUBES=1: vitaGL's upload for all
static bool UploadCubeLevel(HostTexture* texture, uint32_t level, uint32_t face, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    const uint32_t top = texture->Desc.Width, levels = std::max(texture->Desc.Levels, 1u);
    SceGxmTextureFormat format, plain;
    static const bool old = std::getenv("EDAY_OLD_CUBES") != nullptr;
    if (old || levels < 2 || !texture->Compressed || texture->Desc.RenderTarget || face >= 6 || level >= levels || top != texture->Desc.Height || (top & (top - 1)) ||
        !CompressedGxmFormat(texture->Desc, &format, &plain))
        return false;
    const uint32_t number = texture->Desc.Format, block = number == 18 || number == 51 || number == 59 ? 8 : 16;
    const auto across = [top](uint32_t at) { return std::max(((top >> at) + 3) / 4, 1u); };
    uint32_t before = 0, chain = 0;
    for (uint32_t i = 0; top >> i; i++) {
        before += i < level ? across(i) * across(i) * block : 0;
        chain += across(i) * across(i) * block;
    }
    if (top >= 32)
        chain = (chain + 2047) & ~2047u;
    SceGxmTexture* const gxm = vglGetGxmTexture(GL_TEXTURE_CUBE_MAP);
    if (!texture->Filled) {
        if (level || !MustFit(chain * 6))
            return true;
        // vitaGL's record from a small cube, whose memory goes again. (with no pixels: vitaGL copies those with a transfer, which
        // may end after the memory has a new owner)
        for (int i = 0; i < 6; i++)
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        void* memory = vglAlloc(chain * 6, VGL_MEM_VRAM);
        if (!memory)
            memory = vglAlloc(chain * 6, VGL_MEM_RAM);
        if (!memory || sceGxmTextureInitCube(gxm, memory, format, top, top, levels) < 0) {
            static int told;
            if (told++ < 8)
                vita::Log("a cube of %u with %u levels has no memory or no form: left out", unsigned(top), unsigned(levels));
            if (memory)
                vglFree(memory);
            return true;
        }
        std::memset(memory, 0, chain * 6);
        VglTextureHead* const head = HeadOf(gxm);
        vglFree(head->Data);
        head->Data = memory;
        head->MipCount = static_cast<uint8_t>(levels);
        head->UseMips = true;
        texture->Bytes += chain * 6;
        GTextureBytes += chain * 6;
        FormatBucket(texture) += chain * 6;
        texture->WrapS = texture->WrapT = texture->Mag = texture->Min = -1;
        GSet.Known = false;
    }
    uint8_t* const to = static_cast<uint8_t*>(HeadOf(gxm)->Data) + size_t(chain) * face + before;
    const uint32_t side = across(level), rows = std::max((height + 3) / 4, 1u), row = std::max((width + 3) / 4, 1u);
    for (uint32_t y = 0; y < std::min(rows, side); y++)
        for (uint32_t x = 0; x < std::min(row, side); x++) {
            uint32_t place = 0;
            for (uint32_t bit = 0; side >> (bit + 1); bit++)
                place |= (y >> bit & 1) << (bit * 2) | (x >> bit & 1) << (bit * 2 + 1);
            std::memcpy(to + size_t(place) * block, static_cast<const uint8_t*>(data) + size_t(y) * rowBytes + size_t(x) * block, block);
        }
    texture->Filled = true;
    texture->Levels = std::max(texture->Levels, level + 1);
    texture->TopWidth = texture->TopHeight = top;
    texture->UploadFrame = GFrame;
    texture->Uploads++;
    return true;
}

void UploadTexture(Texture handle, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    GTexturesAt++;
    HostTexture* texture = static_cast<HostTexture*>(handle);
    SceGxmTextureFormat byteFormat;
    if (!texture || !texture->Id || !data || (texture->Desc.Volume && level))
        return;
    if (ReadInPlace(texture, level, data, rowBytes, width, height))
        return;
    // (one read in place goes back to vitaGL's own memory before that is written)
    if (texture->InPlace) {
        texture->InPlace = false;
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture->Id);
        SceGxmTexture* gxm = vglGetGxmTexture(GL_TEXTURE_2D);
        Retarget(gxm, HeadOf(gxm)->Data, texture->Desc.Width, texture->Desc.Height, 0);
    }
    // movie planes (one byte, 640 wide or more): how the first ones go up
    if (TexelBytes(texture->Desc.Format) == 1 && width >= 640 && level == 0) {
        static int told;
        if (told < 12) {
            told++;
            const uint8_t* bytes = static_cast<const uint8_t*>(data);
            SceGxmTextureFormat probe;
            const bool alpha = texture->Desc.Swizzle[0] == 4 && texture->Desc.Swizzle[3] == 0 && rowBytes == width;
            const bool byte = !alpha && ByteGxmFormat(texture->Desc, &probe) && !texture->TargetMade;
            vita::Log("one byte texture %p %ux%u format %u swizzle %u%u%u%u row %u levels %u: %s; bytes %u %u %u %u", static_cast<void*>(texture), unsigned(width),
                      unsigned(height), unsigned(texture->Desc.Format), unsigned(texture->Desc.Swizzle[0]), unsigned(texture->Desc.Swizzle[1]),
                      unsigned(texture->Desc.Swizzle[2]), unsigned(texture->Desc.Swizzle[3]), unsigned(rowBytes), unsigned(texture->Levels),
                      alpha ? "alpha path" : byte ? "byte format path" : "other path", unsigned(bytes[0]), unsigned(bytes[size_t(rowBytes) * (height / 2) + width / 2]),
                      unsigned(bytes[size_t(rowBytes) * (height / 4) + width / 4]), unsigned(bytes[size_t(rowBytes) * (height - 1) + width - 1]));
        }
    }
#ifdef EDAY_CENSUS
    const size_t censusBytes = UploadBytes(handle, rowBytes, height);
    const bool again = level < texture->Levels;
    port::census::Node& censusUpload = NamedNode("gpu/upload", (again ? "written again: " : "new: ") + (again ? std::to_string(width) + "x" + std::to_string(height) + " f" + std::to_string(texture->Desc.Format) : std::string("levels")));
    const port::census::Scope censusScope(censusUpload);
    port::census::Add(NamedNode("gpu/upload", again ? "bytes written again" : "bytes new"), censusBytes);
#endif
    if (texture->Owes || !texture->Owed.empty())
        Settle(texture, false);
    ShowHeld(texture);
    if (texture->Lent && !texture->DepthData && !(texture->LentTarget ? DropTarget(texture) : ReturnTexture(texture, true)))
        return;
    if (UploadLog())
        GUploads[uint64_t(width) << 40 | uint64_t(height) << 24 | uint64_t(texture->Desc.Format) << 8 | std::min<uint32_t>(level, 255)]++;
    uint32_t format = texture->Desc.Format;
    // a volume's slices go below each other, as one picture when the last is here
    static std::vector<uint8_t> stack;
    if (texture->Desc.Volume && texture->Desc.Depth > 1 && !texture->Stacked) {
        const uint32_t rows = IsBlockFormat(format) ? std::max<uint32_t>((height + 3) / 4, 1) : height;
        const size_t bytes = size_t(rowBytes) * rows;
        if (height * texture->Desc.Depth > 4096 || slice >= texture->Desc.Depth)
            return;
        stack.resize(bytes * texture->Desc.Depth);
        std::memcpy(&stack[bytes * slice], data, bytes);
        if (slice + 1 < texture->Desc.Depth)
            return;
        uint32_t across = width, down = height, deep = texture->Desc.Depth, row = rowBytes;
        // half size, as the other textures are
        if (!IsBlockFormat(format) && TexelBytes(format) == 4 && across >= 8 && down >= 8 && deep >= 8) {
            for (uint32_t z = 0; z < deep / 2; z++)
                for (uint32_t y = 0; y < down / 2; y++)
                    for (uint32_t x = 0; x < across / 2; x++)
                        for (uint32_t i = 0; i < 4; i++) {
                            uint32_t sum = 4;
                            for (uint32_t k = 0; k < 8; k++)
                                sum += stack[bytes * (z * 2 + (k >> 2)) + size_t(row) * (y * 2 + (k >> 1 & 1)) + (x * 2 + (k & 1)) * 4 + i];
                            // (never past what is still to be read)
                            stack[(size_t(z) * (down / 2) + y) * (across / 2) * 4 + x * 4 + i] = static_cast<uint8_t>(sum / 8);
                        }
            across /= 2;
            down /= 2;
            deep /= 2;
            row = across * 4;
        }
        texture->Stacked = true;
        texture->StackDown = down;
        texture->StackDeep = deep;
        UploadTexture(handle, 0, 0, stack.data(), row, across, down * deep);
        texture->Stacked = false;
        std::vector<uint8_t>().swap(stack);
        return;
    }
    if (texture->Target == GL_TEXTURE_CUBE_MAP && texture->Desc.Levels > 1) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture->Id);
        // (a cube that vitaGL uploads keeps its first level: it has no others)
        if (UploadCubeLevel(texture, level, slice, data, rowBytes, width, height) || level)
            return;
    }
    // the mip chain goes in order
    if (level > texture->Levels)
        return;
    // a compressed texture with a swizzle the gxm has no mode for goes up as 8_8_8_8, read through the swizzle
    TextureDesc read = texture->Desc;
    static std::vector<uint8_t> decoded;
    if (IsBlockFormat(format) && !texture->Compressed) {
        CENSUS_SCOPE("gpu/upload", "block formats decoded to 8_8_8_8");
        CENSUS_ADD("gpu/upload", "pixels of them", size_t(width) * height);
        DecodeBlocks(format, read.Signed, data, rowBytes, width, height, decoded);
        data = decoded.data();
        rowBytes = width * 4;
        read.Format = format = 6;
    }
    // (vitaGL writes to null without it: the loading movie's planes over a level that fills the memory, at a checkpoint's reload)
    if (level >= texture->Levels) {
        const bool single = TexelBytes(format) == 1 && ((texture->Desc.Swizzle[0] == 4 && texture->Desc.Swizzle[3] == 0 && rowBytes == width) || ByteGxmFormat(texture->Desc, &byteFormat));
        const uint32_t texel = IsBlockFormat(format) ? 0 : single ? 1 : IsWide(read) ? 8 : 4;
        const size_t bytes = texel ? size_t((width + 7) & ~7u) * height * texel : size_t(rowBytes) * std::max((height + 3) / 4, 1u);
        if (!MustFit(level ? (texture->Bytes + bytes) * 2 : bytes)) {
            static int told;
            if (told++ < 20)
                vita::Log("no memory for level %u of a %ux%u texture: left out", unsigned(level), unsigned(width), unsigned(height));
            return;
        }
    }
    const GLenum target = texture->Target == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + slice : GL_TEXTURE_2D;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(texture->Target, texture->Id);
    if (const GLenum compressed = CompressedFormat(format)) {
        if (texture->Desc.Signed && !level)
            vita::Log("signed compressed texture %ux%u format %u", static_cast<unsigned>(width), static_cast<unsigned>(height), static_cast<unsigned>(format));
        const uint32_t rows = std::max<uint32_t>((height + 3) / 4, 1);
        const uint32_t block = format == 18 || format == 51 || format == 58 || format == 59 ? 8 : 16;
        const uint32_t tight = std::max<uint32_t>((width + 3) / 4, 1) * block;
        const void* from = data;
        static std::vector<uint8_t> packed;
        if (rowBytes != tight) {
            packed.resize(size_t(tight) * rows);
            for (uint32_t y = 0; y < rows; y++)
                std::memcpy(&packed[size_t(y) * tight], static_cast<const uint8_t*>(data) + size_t(y) * rowBytes, std::min(tight, rowBytes));
            from = packed.data();
        }
        texture->Bytes += tight * rows;
        GTextureBytes += tight * rows;
        FormatBucket(texture) += tight * rows;
        glCompressedTexImage2D(target, static_cast<GLint>(level), compressed, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0,
                               static_cast<GLsizei>(tight * rows), from);
        // the fetch swizzle (and the sign of bc4 and bc5) in the format's bits
        SceGxmTextureFormat moded, plain;
        if (CompressedGxmFormat(texture->Desc, &moded, &plain) && moded != plain)
            sceGxmTextureSetFormat(vglGetGxmTexture(texture->Target), moded);
    } else if (TexelBytes(format) == 1 && texture->Desc.Swizzle[0] == 4 && texture->Desc.Swizzle[3] == 0 && rowBytes == width) {
        // alpha alone (the movies' planes)
        if (level < texture->Levels) {
            RenewStorage(texture);
            glTexSubImage2D(target, static_cast<GLint>(level), 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_ALPHA,
                            GL_UNSIGNED_BYTE, data);
        } else {
            glTexImage2D(target, static_cast<GLint>(level), GL_ALPHA, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_ALPHA,
                         GL_UNSIGNED_BYTE, data);
        }
    } else if (ByteGxmFormat(texture->Desc, &byteFormat) && !texture->TargetMade) {
        static std::vector<uint8_t> packed;
        const void* from = data;
        if (rowBytes != width) {
            packed.resize(size_t(width) * height);
            for (uint32_t y = 0; y < height; y++)
                std::memcpy(&packed[size_t(y) * width], static_cast<const uint8_t*>(data) + size_t(y) * rowBytes, width);
            from = packed.data();
        }
        if (level < texture->Levels) {
            RenewStorage(texture);
            glTexSubImage2D(target, static_cast<GLint>(level), 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_ALPHA,
                            GL_UNSIGNED_BYTE, from);
        } else {
            glTexImage2D(target, static_cast<GLint>(level), GL_ALPHA, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_ALPHA,
                         GL_UNSIGNED_BYTE, from);
            texture->Bytes += size_t(width) * height;
            GTextureBytes += size_t(width) * height;
            FormatBucket(texture) += size_t(width) * height;
        }
        // (vitaGL picks its texel size from the base format, which stays)
        sceGxmTextureSetFormat(vglGetGxmTexture(texture->Target), byteFormat);
    } else if (IsWide(read)) {
        if (level)
            return;
        std::vector<uint16_t> pixels(size_t(width) * height * 4);
        const uint32_t bytes = TexelBytes(format);
        const uint8_t* swizzle = texture->Desc.Swizzle;
        for (uint32_t y = 0; y < height; y++) {
            const uint8_t* from = static_cast<const uint8_t*>(data) + size_t(y) * rowBytes;
            uint16_t* to = &pixels[size_t(y) * width * 4];
            for (uint32_t x = 0; x < width; x++, from += bytes, to += 4) {
                float texel[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 1.f};
                ReadWideTexel(format, texture->Desc.Signed, from, texel);
                for (int i = 0; i < 4; i++)
                    to[i] = FloatToHalf(texel[swizzle[i] < 6 ? swizzle[i] : i]);
            }
        }
        glTexImage2D(target, 0, GL_RGBA16F, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_RGBA, GL_HALF_FLOAT, pixels.data());
        // red first, as it was written
        if (target == GL_TEXTURE_2D)
            sceGxmTextureSetFormat(vglGetGxmTexture(GL_TEXTURE_2D), SCE_GXM_TEXTURE_FORMAT_F16F16F16F16_ABGR);
        if (!texture->Filled) {
            texture->Bytes += pixels.size() * 2;
            GTextureBytes += pixels.size() * 2;
            FormatBucket(texture) += pixels.size() * 2;
        }
        vita::Log("wide texture %ux%u format %u signed %d", static_cast<unsigned>(width), static_cast<unsigned>(height), static_cast<unsigned>(format), int(texture->Desc.Signed));
    } else {
        static std::vector<uint8_t> pixels;
        CENSUS_ADD("gpu/upload", "pixels turned to 8_8_8_8 one by one", size_t(width) * height);
        pixels.resize(size_t(width) * height * 4);
        const uint32_t bytes = TexelBytes(format);
        const uint8_t* swizzle = texture->Desc.Swizzle;
        if (format == 6 || format == 2 || format == 8 || format == 9) {
            // the formats that change each frame (movie planes, small dynamic maps) without ReadTexel for each texel: each
            // channel is a byte of the texel (the one byte for 8 bit formats) or a constant 0 or 255
            int pick[4];
            for (int i = 0; i < 4; i++) {
                const uint32_t from = swizzle[i] < 6 ? swizzle[i] : uint32_t(i);
                pick[i] = from == 4 ? -1 : from == 5 ? -2 : bytes == 1 ? 0 : int(from);
            }
            for (uint32_t y = 0; y < height; y++) {
                const uint8_t* from = static_cast<const uint8_t*>(data) + size_t(y) * rowBytes;
                uint8_t* to = &pixels[size_t(y) * width * 4];
                uint32_t x = 0;
                for (; x + 16 <= width; x += 16, from += bytes * 16, to += 64) {
                    uint8x16x4_t in, out;
                    if (bytes == 1)
                        in.val[0] = vld1q_u8(from);
                    else
                        in = vld4q_u8(from);
                    for (int i = 0; i < 4; i++)
                        out.val[i] = pick[i] >= 0 ? in.val[pick[i]] : vdupq_n_u8(pick[i] == -1 ? 0 : 255);
                    vst4q_u8(to, out);
                }
                for (; x < width; x++, from += bytes, to += 4)
                    for (int i = 0; i < 4; i++)
                        to[i] = pick[i] >= 0 ? from[pick[i]] : pick[i] == -1 ? 0 : 255;
            }
        } else {
            for (uint32_t y = 0; y < height; y++) {
                const uint8_t* from = static_cast<const uint8_t*>(data) + size_t(y) * rowBytes;
                uint8_t* to = &pixels[size_t(y) * width * 4];
                for (uint32_t x = 0; x < width; x++, from += bytes, to += 4) {
                    uint8_t texel[6] = {0, 0, 0, 0, 0, 255};
                    ReadTexel(format, from, texel);
                    for (int i = 0; i < 4; i++)
                        to[i] = texel[swizzle[i] < 6 ? swizzle[i] : i];
                }
            }
        }
        if (level >= texture->Levels) {
            texture->Bytes += pixels.size();
            GTextureBytes += pixels.size();
            FormatBucket(texture) += pixels.size();
        }
        if (level < texture->Levels && texture->Target == GL_TEXTURE_2D) {
            RenewStorage(texture);
            glTexSubImage2D(target, static_cast<GLint>(level), 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_RGBA,
                            GL_UNSIGNED_BYTE, pixels.data());
        }
        else
            glTexImage2D(target, static_cast<GLint>(level), GL_RGBA, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_RGBA,
                         GL_UNSIGNED_BYTE, pixels.data());
        if (pixels.size() > 0x40000)
            std::vector<uint8_t>().swap(pixels);
    }
    if (decoded.size() > 0x40000)
        std::vector<uint8_t>().swap(decoded);
    if (level == 0 && !texture->Filled) {
        glTexParameteri(texture->Target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(texture->Target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        texture->Min = texture->Mag = GL_LINEAR;
    }
    texture->Filled = true;
    texture->TargetMade = false;
    texture->Levels = std::max(texture->Levels, level + 1);
    if (!level) {
        texture->TopWidth = width;
        texture->TopHeight = height;
    }
    texture->UploadFrame = GFrame;
    texture->Uploads++;
    if (texture->Target == GL_TEXTURE_2D && !texture->Desc.RenderTarget && !texture->Restless)
        GUnlent.insert(texture);
    static int told;
    if (const GLenum error = glGetError(); error != GL_NO_ERROR && told++ < 30)
        vita::Log("upload %ux%u level %u format %u: gl error %x", static_cast<unsigned>(width), static_cast<unsigned>(height),
                  static_cast<unsigned>(level), static_cast<unsigned>(format), static_cast<unsigned>(error));
}

size_t VideoFree()
{
    return Probe(0x10000, size_t(32) << 20);
}

// lent memory textures no longer use, with the frame they let go of it: the gpu may still read it for a few
std::vector<std::pair<void*, uint32_t>> GLentFreed;

void FreeLent(bool all)
{
    size_t kept = 0;
    for (const auto& item : GLentFreed) {
        if (!all && GFrame - item.second < 5)
            GLentFreed[kept++] = item;
        else
            host::FreeLentBlock(item.first);
    }
    GLentFreed.resize(kept);
}

// a texture about to be deleted leaves its lent memory: vitaGL must not free it
void LeaveLent(HostTexture* texture)
{
    if (!texture->Lent || texture->DepthData)
        return;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    HeadOf(vglGetGxmTexture(GL_TEXTURE_2D))->Data = nullptr;
    GLentFreed.push_back({texture->Lent, GFrame});
    GLentBytes -= std::min(GLentBytes, texture->LentBytes);
    texture->LentBytes = 0;
    texture->Lent = nullptr;
    texture->LentTarget = false;
}

// what a texture's levels take in vitaGL's memory, counted here: vita3k gives 0 for the size of a vitaGL block. 0 for one whose
// layout is not known
size_t TextureRoom(const HostTexture* texture)
{
    const TextureDesc& desc = texture->Desc;
    const uint32_t width = texture->TopWidth, height = texture->TopHeight;
    const uint32_t blockBytes = IsBlockFormat(desc.Format) ? (desc.Format == 18 || desc.Format == 51 || desc.Format == 58 || desc.Format == 59 ? 8 : 16) : 0;
    const bool powers = !(width & (width - 1)) && !(height & (height - 1));
    if (!width || !height || (blockBytes && (!texture->Compressed || !powers)) || (texture->Levels > 1 && !powers) || IsWide(desc))
        return 0;
    const size_t texel = blockBytes ? 0 : texture->Bytes >= size_t(width) * height * 4 ? 4 : TexelBytes(desc.Format);
    size_t bytes = 256; // (and what the smallest levels are padded to)
    for (uint32_t i = 0, w = width, h = height; i < texture->Levels; i++, w = std::max(w / 2, 1u), h = std::max(h / 2, 1u))
        bytes += blockBytes ? size_t(std::max((w + 3) / 4, 1u)) * std::max((h + 3) / 4, 1u) * blockBytes : size_t((w + 7) & ~7u) * h * texel;
    return bytes;
}

// an uploaded texture moved out of vitaGL's memory, which the targets need, into the game's idle memory until the game wants it
bool GNoIdle; // the last one found no such memory
bool LendTexture(HostTexture* texture)
{
    static const bool off = std::getenv("EDAY_NO_LEND") != nullptr;
    // (nothing the gpu draws into: the game heap's memory is cached by the cpu)
    if (off || texture->Lent || texture->TargetMade || texture->Desc.RenderTarget || texture->Target != GL_TEXTURE_2D || !texture->Levels)
        return false;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    VglTextureHead* head = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
    const size_t bytes = TextureRoom(texture);
    if (!bytes || !head->Data || sceGxmTextureGetData(&head->Gxm) != head->Data)
        return false;
    void* block = host::LendBlock(bytes);
    GNoIdle = !block;
    if (!block)
        return false;
    CENSUS_SCOPE("gpu/memory", "textures moved out of vitaGL's memory");
    CENSUS_ADD("gpu/memory", "bytes of them", bytes);
    // (vitaGL may have the gpu copy levels into place)
    sceGxmTransferFinish();
    sceDmacMemcpy(block, head->Data, bytes);
    sceGxmTextureSetData(&head->Gxm, block);
    // (one that was drawn with goes when the frames under way are done)
    vglLazyFree(head->Data);
    head->Data = block;
    texture->Lent = block;
    GStaying.insert(texture);
    texture->LentBytes = texture->Bytes;
    GLentBytes += texture->LentBytes;
    return true;
}

// a lent texture back in vitaGL's memory: to stay there when it is about to be written again
bool ReturnTexture(HostTexture* texture, bool restless)
{
    const size_t bytes = TextureRoom(texture);
    CENSUS_SCOPE("gpu/memory", "textures moved back into vitaGL's memory");
    void* block = nullptr;
    for (vglMemType type : {VGL_MEM_VRAM, VGL_MEM_RAM})
        if (!block)
            block = vglAlloc(static_cast<uint32_t>(bytes), type);
    if (!block)
        return false;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    VglTextureHead* head = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
    sceDmacMemcpy(block, texture->Lent, bytes);
    sceGxmTextureSetData(&head->Gxm, block);
    head->Data = block;
    GLentFreed.push_back({texture->Lent, GFrame});
    GLentBytes -= std::min(GLentBytes, texture->LentBytes);
    texture->LentBytes = 0;
    texture->Lent = nullptr;
    texture->Restless = restless;
    if (!restless)
        GUnlent.insert(texture);
    GSet.Known = false;
    return true;
}

// textures uploaded a few frames ago moved out, about most bytes of them
void LendTextures(size_t most, uint32_t age)
{
    size_t moved = 0;
    for (auto at = GUnlent.begin(); at != GUnlent.end() && moved < most;) {
        HostTexture* texture = *at;
        if (GFrame - texture->UploadFrame < age) {
            ++at;
            continue;
        }
        GNoIdle = false;
        if (!texture->Restless && LendTexture(texture))
            moved += texture->Bytes;
        // (tried again when there is some)
        if (GNoIdle)
            break;
        at = GUnlent.erase(at);
    }
    if (moved)
        GSet.Known = false;
}

// a target's storage in lent memory given back: it is made anew at the next draw into it (its picture is gone, as after a level's change)
bool DropTarget(HostTexture* target)
{
    if (!target->LentTarget)
        return false;
    DropViews(target);
    // (the targets whose pictures lay in it have nothing to get back: they would be drawn from memory that is somebody else's)
    for (HostTexture* const owing : target->Owed)
        owing->Owes = nullptr;
    target->Owed.clear();
    for (auto it = GFramebuffers.begin(); it != GFramebuffers.end();) {
        if (it->first.first != target) {
            ++it;
            continue;
        }
        reinterpret_cast<VglFramebuffer*>(it->second)->Depth = nullptr;
        reinterpret_cast<VglFramebuffer*>(it->second)->Target = nullptr;
        glDeleteFramebuffers(1, &it->second);
        it = GFramebuffers.erase(it);
    }
    LeaveLent(target);
    GTargetBytes -= std::min(GTargetBytes, target->Bytes);
    target->Bytes = 0;
    target->Filled = target->TargetMade = false;
    target->WrapS = target->WrapT = target->Mag = target->Min = -1;
    ForgetUnits(target->Id);
    GSet.Known = false;
    GUsedProgram = 0;
    return true;
}

// room in one piece for what vitaGL is about to be asked for, made out of the textures not on screen when there is none. false: not to
// be asked for, vitaGL does not check what it gets
bool MustFit(size_t bytes)
{
    CENSUS_SCOPE("gpu/memory", "room looked for before something new (MustFit)");
    // (and some left over for what vitaGL takes without asking here: looked at every quarter of a megabyte)
    constexpr size_t Reserve = 1024 * 1024;
    static size_t since = Reserve;
    since += bytes;
    const auto fits = [bytes] {
        if (since >= Reserve / 4) {
            if (Probe(0x4000, Reserve + bytes) < Reserve + bytes)
                return false;
            since = 0;
        }
        for (vglMemType type : {VGL_MEM_VRAM, VGL_MEM_RAM, VGL_MEM_PHYCONT})
            if (void* block = vglAlloc(static_cast<uint32_t>(bytes + 4096), type)) {
                vglFree(block);
                return true;
            }
        return false;
    };
    if (fits())
        return true;
    // (each try waits for the gpu: once a frame)
    static uint32_t tried = ~0u;
    if (tried == GFrame)
        return false;
    tried = GFrame;
    if (FreeKeptBlock(bytes + 4096)) {
        FinishAll();
        Collect();
        if (fits())
            return true;
    }
    // (four times what is asked for first: the last step costs every texture's copy)
    LendTextures(4 * bytes, 2);
    FinishAll();
    Collect();
    if (fits())
        return true;
    LendTextures(~size_t(0), 2);
    FinishAll();
    Collect();
    if (fits())
        return true;
    DropIdleTarget(bytes);
    FinishAll();
    Collect();
    return fits();
}

// a depth target's memory given back; the next pass that wants it makes it anew (MakeDepth)
void DropDepth(HostTexture* depth, bool keep)
{
    FinishAll();
    DropViews(depth);
    for (auto it = GFramebuffers.begin(); it != GFramebuffers.end();) {
        if (it->first.second != depth) {
            ++it;
            continue;
        }
        reinterpret_cast<VglFramebuffer*>(it->second)->Depth = nullptr;
        reinterpret_cast<VglFramebuffer*>(it->second)->Target = nullptr;
        glDeleteFramebuffers(1, &it->second);
        it = GFramebuffers.erase(it);
    }
    ForgetUnits(depth->Id);
    glDeleteTextures(1, &depth->Id);
    depth->Id = 0;
    if (depth->Lent) {
        // (frames under way may still draw into it: freed some frames later, as lent textures are; the game block's next owner
        // took the gpu's depth writes, a candidate for the havok listener array holding 1.0f in vita3k run mm-a)
        GLentFreed.push_back({depth->Lent, GFrame});
    } else {
        const size_t texels = size_t((depth->Desc.Width + 31) & ~31u) * ((depth->Desc.Height + 31) & ~31u);
        for (int i = 0; i < 2; i++) {
            const size_t bytes = texels * (i ? 1 : 4) + 15;
            if (keep && texels * 4 >= KeptLeast)
                KeepBlock(depth->DepthBlocks[i], bytes);
            else
                vglFree(depth->DepthBlocks[i]);
        }
    }
    depth->Lent = depth->DepthBlocks[0] = depth->DepthBlocks[1] = nullptr;
    depth->DepthData = nullptr;
    depth->Filled = false;
    GTargetBytes -= std::min(GTargetBytes, depth->Bytes);
    depth->Bytes = 0;
    GTargets.erase(depth);
    GDepths.erase(std::remove(GDepths.begin(), GDepths.end(), depth), GDepths.end());
    GSet.Known = false;
    GUsedProgram = 0;
}

// a colour target's storage given up, whichever memory it is in: the next draw into it makes it anew
void DropColourTarget(HostTexture* target)
{
    const bool lent = target->LentTarget;
    target->LentTarget = true;
    DropTarget(target);
    if (!lent) {
        const uint8_t none[4] = {};
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, target->Id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
        target->LentTarget = false;
    }
}

// a large target no pass drew into or read for a while gives its memory up, the next draw into it makes it anew: the smallest that has
// room for bytes, else the largest. (one at a time: a loading movie's first picture once cost the level behind it all of its targets, and
// small textures were in their place when it wanted them back)
void DropIdleTarget(size_t bytes)
{
    constexpr uint32_t Idle = 60;
    HostTexture* best = nullptr;
    for (HostTexture* target : GTargets) {
        if (target->Bytes < 512 * 1024 || GFrame - target->TargetUsed < Idle || (!target->DepthData && (target->NoColour || !target->TargetMade)))
            continue;
        const bool enough = target->Bytes >= bytes, had = best && best->Bytes >= bytes;
        if (!best || (enough && (!had || target->Bytes < best->Bytes)) || (!enough && !had && target->Bytes > best->Bytes))
            best = target;
    }
    if (!best)
        return;
    vita::Log("%starget %ux%u not used for %u frames: its memory goes to others (%u KB wanted)", best->DepthData ? "depth " : "", unsigned(best->Desc.Width), unsigned(best->Desc.Height),
              unsigned(GFrame - best->TargetUsed), unsigned(bytes / 1024));
    if (best->DepthData) {
        DropDepth(best, false);
        return;
    }
    DropColourTarget(best);
}

// a colour target that nothing drew into or read for half a minute of frames gives its memory back unasked: the console's frame
// keeps a picture for every effect, the ones cut here and the ones a view does not use stand idle with 2 to 4 MB of video
// memory each. the next draw into one makes it anew. EDAY_KEEP_IDLE_TARGETS: they stay
void DropLongIdleTargets()
{
    // a picture drawn once and read for long (a mirror's, a screen's in the level) is read through its texture, whose memory is
    // the target's own: every read of a texture counts as a use of the target its picture lies in (the draws' three ways of
    // setting a texture all stamp it), only the frame's own screen sized pictures are given back at all, and a draw that
    // reads one that was given back and not drawn since says so in the log (NoteReadOfGivenBack). EDAY_KEEP_IDLE_TARGETS=1: off
    static const bool drops = DropsIdleTargets();
    constexpr uint32_t Idle = 1800;
    // (who holds the targets' memory, now and then: the large ones with their size, format and frames since their last use)
    if (GFrame % 1800 == 900) {
        char text[900];
        int at = 0;
        size_t held = 0;
        for (HostTexture* target : GTargets) {
            if (!target->TargetMade || target->NoColour || target->Bytes < 512 * 1024)
                continue;
            held += target->Bytes;
            if (at < int(sizeof(text)) - 60)
                at += std::snprintf(text + at, sizeof(text) - size_t(at), " | %ux%u f%u%s %u KB, %u frames ago", unsigned(target->Desc.Width), unsigned(target->Desc.Height),
                                    unsigned(target->Desc.Format), target->DepthData || target->Desc.DepthStencil ? " depth" : target->Screen ? " screen" : "",
                                    unsigned(target->Bytes / 1024), unsigned(GFrame - target->TargetUsed));
        }
        vita::Log("targets held: %u KB%s", unsigned(held / 1024), at ? text : "");
    }
    if (!drops || GFrame % 120)
        return;
    const std::set<HostTexture*> targets = GTargets;
    for (HostTexture* target : targets) {
        // (the frame's own screen sized pictures only: they are drawn anew in every frame that needs them. a picture made once and read
        // for long is not touched)
        if (!IsViewSize(target->Desc.Width, target->Desc.Height) || target->DepthData || target->Desc.DepthStencil || target->Screen || target->NoColour || !target->TargetMade || target->Bytes < 512 * 1024 || target->Held
            || target->Owes || !target->Owed.empty() || GFrame - target->TargetUsed < Idle || target == GBoundColour)
            continue;
        vita::Log("target %ux%u f%u idle for %u frames: its %u KB are given back", unsigned(target->Desc.Width), unsigned(target->Desc.Height), unsigned(target->Desc.Format),
                  unsigned(GFrame - target->TargetUsed), unsigned(target->Bytes / 1024));
        DropColourTarget(target);
        target->GivenBack = GFrame ? GFrame : 1;
    }
}

// memory for a large target when vitaGL has no room left for it; null when it has, or when nobody else does
void* SpareTarget(size_t bytes)
{
    // (its free memory can be in pieces too small: after a target found none, this comes first)
    const bool waits = GTargetWaits && GFrame - GTargetWaits < 600;
    if (bytes < 1024 * 1024 || (!waits && VideoFree() >= bytes + 1024 * 1024))
        return nullptr;
    if (void* block = host::LendBlock(bytes))
        return block;
    // (what an idle one gives back may be the room itself: the targets' share of the game's block is one of the two places it goes)
    DropIdleTarget(bytes);
    return host::LendBlock(bytes);
}

// before a target is made: textures not on screen give way to it
namespace {
void MakeRoom(size_t bytes)
{
    while (VideoFree() < bytes + 2 * 1024 * 1024 && FreeKeptBlock(bytes)) {
        FinishAll();
        Collect();
    }
    if (VideoFree() >= bytes + 2 * 1024 * 1024)
        return;
    // (as much as is missing, and all of them only when that was not enough)
    LendTextures(bytes + 2 * 1024 * 1024 - VideoFree(), 2);
    FinishAll();
    Collect();
    if (VideoFree() >= bytes + 2 * 1024 * 1024)
        return;
    LendTextures(~size_t(0), 2);
    FinishAll();
    Collect();
}
}

// a depth target's memory moved into the level geometry's spare room, or out of it. its contents are not kept: every frame
// clears what it tests against
bool MoveDepth(HostTexture* depth, bool lend)
{
    if (!depth->DepthData || (depth->Lent != nullptr) == lend)
        return false;
    CENSUS_SCOPE("gpu/memory", "depth targets moved between vitaGL's and the level geometry's memory");
    const size_t texels = size_t((depth->Desc.Width + 31) & ~31u) * ((depth->Desc.Height + 31) & ~31u);
    uint8_t* blocks[2] = {};
    if (lend) {
        blocks[0] = static_cast<uint8_t*>(host::LendBlock(texels * 5 + 15));
        blocks[1] = blocks[0] ? blocks[0] + texels * 4 : nullptr;
    } else {
        for (int i = 0; i < 2; i++)
            for (vglMemType type : {VGL_MEM_VRAM, VGL_MEM_RAM, VGL_MEM_PHYCONT})
                if (!blocks[i])
                    blocks[i] = static_cast<uint8_t*>(vglAlloc(static_cast<uint32_t>(texels * (i ? 1 : 4) + 15), type));
    }
    if (!blocks[0] || !blocks[1]) {
        for (uint8_t* block : blocks)
            if (block && !lend)
                vglFree(block);
        return false;
    }
    FinishAll();
    const auto align = [](void* memory) { return reinterpret_cast<uint32_t*>((reinterpret_cast<uintptr_t>(memory) + 15) & ~uintptr_t(15)); };
    uint32_t* const data = align(blocks[0]);
    uint32_t* const stencil = align(blocks[1]);
    FillDepth(data, stencil, texels);
    depth->Surface.depthData = data;
    depth->Surface.stencilData = stencil;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depth->Id);
    sceGxmTextureSetData(vglGetGxmTexture(GL_TEXTURE_2D), data);
    // (the old blocks may still be drawn into by frames under way)
    if (depth->Lent) {
        GLentFreed.push_back({depth->Lent, GFrame});
    } else {
        vglLazyFree(depth->DepthBlocks[0]);
        vglLazyFree(depth->DepthBlocks[1]);
    }
    depth->DepthBlocks[0] = blocks[0];
    depth->DepthBlocks[1] = blocks[1];
    depth->DepthData = data;
    depth->Lent = lend ? blocks[0] : nullptr;
    GSet.Known = false;
    GUsedProgram = 0;
    return true;
}

// the depth targets that are not there yet moved into the spare room, now and then
void LendDepths()
{
    if (GFrame % 60 || !LendDepth())
        return;
    // (one in the target budget stays: the gpu loads and stores a depth in main memory two to three times slower)
    for (HostTexture* depth : GDepths)
        if (!depth->Lent && !InBudget(depth->DepthBlocks[0]) && MoveDepth(depth, true))
            vita::Log("depth target %ux%u moved to the level geometry's memory", unsigned(depth->Desc.Width), unsigned(depth->Desc.Height));
}

// the textures in the game's memory copied back out of it, as many as vitaGL has room for
void ReturnStaying()
{
    const std::set<HostTexture*> staying = GStaying;
    for (HostTexture* texture : staying)
        if (texture->Lent) {
            if (VideoFree() < TextureRoom(texture) + 3 * 1024 * 1024)
                continue;
            if (!ReturnTexture(texture, false))
                break;
        }
}

void TakeBackPages()
{
    GTexturesAt++;
    unsigned moved = 0;
    std::vector<HostTexture*> stuck;
    for (HostTexture* depth : GDepths)
        if (depth->Lent) {
            // textures not on screen give way
            if (!MoveDepth(depth, false)) {
                MakeRoom(size_t(depth->Desc.Width + 31) * (depth->Desc.Height + 31) * 5);
                if (!MoveDepth(depth, false)) {
                    stuck.push_back(depth);
                    continue;
                }
            }
            moved++;
        }
    // (what is in them does not outlast a frame: made anew at the next pass)
    for (HostTexture* depth : stuck)
        DropDepth(depth, false);
    if (moved || !stuck.empty())
        vita::Log("%u depth targets left the level geometry's memory, %u dropped", moved, unsigned(stuck.size()));
    ReturnStaying();
    const std::set<HostTexture*> targets = GTargets;
    for (HostTexture* target : targets)
        if (target->LentTarget)
            DropTarget(target);
    if (GLentFreed.empty())
        return;
    vita::Log("%u lent textures given back", unsigned(GLentFreed.size()));
    FinishAll();
    FreeLent(true);
}

namespace {
std::atomic<bool> GLevelShown{true};

void WorkAtPresent()
{
    CENSUS_SCOPE("gpu", "at a present: programs made ready, memory lent");
#ifdef EDAY_CENSUS
    WatchRing("before the gauge");
#endif
    GaugeFrame();
#ifdef EDAY_CENSUS
    WatchRing("in the gauge");
#endif
    StepWarm(GLevelShown ? 2000000 : 12000);
    FreeLent(false);
    // (before the targets of a level are made: they need about as much. measured by taking it all, so every fourth frame only)
    static size_t free;
    if (GFrame % 4 == 0 || !free)
        free = VideoFree();
    if (free < 24 * 1024 * 1024)
        LendTextures(1024 * 1024, 4);
    // (a load is many seconds and few frames)
    while (!GKeptBlocks.empty() && GFrame - GKeptBlocks.front().Frame > 600) {
        vglLazyFree(GKeptBlocks.front().Data);
        GKeptBlocks.erase(GKeptBlocks.begin());
    }
    LendDepths();
    DropLongIdleTargets();
}
}

Shader CreateShader(bool pixel, const void* code)
{
    static uint32_t next;
    HostShader* shader = new HostShader;
    shader->Pixel = pixel;
    shader->Id = ++next;
    const char* text = static_cast<const char*>(code);
    if (std::memcmp(text, "HLSL", 4) == 0) {
        shader->Hlsl = true;
        shader->Text = TextCg(pixel, text);
        shader->Textures = !pixel ? 0 : std::strstr(text, "PlaneY") ? 7 : 1;
        shader->Valid = true;
    } else {
        shader->Valid = xenos::ParseShader(code, &shader->Parsed) && !shader->Parsed.MemExport;
        shader->Textures = shader->Valid ? xenos::TexturesRead(shader->Parsed) : 0;
        if (shader->Valid) {
            shader->Names = std::make_unique<shaderjoin::Names>();
            shaderjoin::ReadNames(code, shader->Names.get());
        }
        if (shader->Parsed.MemExport) {
            vita::Log("shader %u exports to memory", unsigned(shader->Id));
        }
    }
    shader->Content = ContentOf(*shader);
    {
        const std::lock_guard<std::mutex> guard(GShadersLock);
        GShaders.push_back(shader);
    }
    return shader;
}

// a draw Prepare set up that is not sent this way: the constants it wrote for the program are newer than the copy the gxm has
void NotSent(Program* program)
{
    if (program && program->Gxm)
        program->Gxm->SentFrame = ~0u;
}

void TellDraw(const char* kind, const DrawState& state, uint32_t start, uint32_t count, int32_t base);
void Draw(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count)
{
    TellDraw("plain", state, start, count, 0);
    GDrawCount = count;
    GPU_TALLY("gpu/draw", "draws with vertices in order", 1);
    Timed all(0);
    PassTimed pass(state);
    GDirect.Wanted = DirectPrimitive(primitive) && count <= 0xffff;
    Program* program = Prepare(state);
    GDirect.Wanted = false;
    if (!program || !count)
        return NotSent(program);
    const VertexForm& form = FormFor(*program, state);
    if (GDirect.Taken) {
        const uint16_t* const order = InOrder(count);
        const MeshPlaces* const places = order ? FindMesh(*program, form, state) : nullptr;
        const bool set = order && ((places && GiveVertices(places->Vertex, places->Slots, places->Bases, places->Strides, static_cast<int32_t>(start))) ||
                                   SetDirectCopy(*program, form, state, start, count));
        if (set) {
            GPU_TALLY("gpu/direct", "draws with vertices in order", 1);
            if (SendDirectConstants(*program, GDirect.Current))
                sceGxmDraw(gxm_context, GxmPrimitiveOf(primitive), SCE_GXM_INDEX_FORMAT_U16, order, count);
            return;
        }
        GUsedProgram = 0;
        GDraws--;
        program = Prepare(state);
        if (!program)
            return;
    }
    if (BindKept(form, state, 0)) {
        glDrawArrays(PrimitiveOf(primitive), static_cast<GLint>(start), static_cast<GLsizei>(count));
        LearnProgram(program);
    } else {
        BindCopied(form, state, start, count);
        glDrawArrays(PrimitiveOf(primitive), 0, static_cast<GLsizei>(count));
        LearnProgram(program);
    }
}

void DrawIndexed(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count, IndexRange range)
{
    TellDraw("indexed", state, 0, count, 0);
    GDrawCount = count;
    // (the writer's range: its indices are narrowed already)
    const bool known = range.Most >= range.Least;
    GPU_TALLY("gpu/draw", "draws with copied indices", 1);
    GPU_TALLY("gpu/draw", "indices looked through again and narrowed", known ? 0 : count);
    GPU_TALLY("gpu/draw", "draws with copied indices narrowed by the writer", known);
    Timed all(0);
    PassTimed pass(state);
    GDirect.Wanted = DirectPrimitive(primitive);
    Program* program = Prepare(state);
    GDirect.Wanted = false;
    if (!program || !count)
        return NotSent(program);
    uint32_t least = 0xffffffff, most = 0;
    const auto index = [&](uint32_t i) {
        return indexBytes == 2 ? uint32_t(static_cast<const uint16_t*>(indices)[i]) : static_cast<const uint32_t*>(indices)[i];
    };
    if (known) {
        least = range.Least;
        most = range.Most;
    } else {
        for (uint32_t i = 0; i < count; i++) {
            least = std::min(least, index(i));
            most = std::max(most, index(i));
        }
    }
    const uint32_t vertices = most - least + 1;
    if (vertices > 65536) {
        NotSent(program);
        return vita::LeaveOut(vita::LeftOut::TooFarApart, ShaderId(state.PixelShader));
    }
    const VertexForm& form = FormFor(*program, state);
    if (GDirect.Taken) {
        uint16_t* const to = static_cast<uint16_t*>(vglReserveUniformCircularPoolBuffer(count * 2));
        GPoolUse.Indices += count * 2;
        // (vertices that stay are read where they are, from the lowest index on: the level's walls have new indices each frame)
        const MeshPlaces* const places = to ? FindMesh(*program, form, state) : nullptr;
        const bool set = to && ((places && GiveVertices(places->Vertex, places->Slots, places->Bases, places->Strides, static_cast<int32_t>(least))) ||
                                SetDirectCopy(*program, form, state, least, vertices));
        if (set) {
            if (known)
                std::memcpy(to, indices, size_t(count) * 2);
            else
                for (uint32_t i = 0; i < count; i++)
                    to[i] = static_cast<uint16_t>(index(i) - least);
            GPU_TALLY("gpu/direct", "draws with copied indices", 1);
            if (SendDirectConstants(*program, GDirect.Current))
                sceGxmDraw(gxm_context, GxmPrimitiveOf(primitive), SCE_GXM_INDEX_FORMAT_U16, to, count);
            return;
        }
        GUsedProgram = 0;
        GDraws--;
        program = Prepare(state);
        if (!program)
            return;
    }
    BindCopied(form, state, least, vertices);
    static std::vector<uint16_t> narrow;
    if (!known) {
        narrow.resize(count);
        for (uint32_t i = 0; i < count; i++)
            narrow[i] = static_cast<uint16_t>(index(i) - least);
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDrawElements(PrimitiveOf(primitive), static_cast<GLsizei>(count), GL_UNSIGNED_SHORT, known ? indices : narrow.data());
    LearnProgram(program);
}

// dev aid (EDAY_THREAD_TIME): draws that repeat the one before but for up to 12 constant registers (what instancing could
// fold into it), and the most registers such a run changed, logged every 300 frames
uint32_t GRepeats, GRepeatRegisters, GBufferDraws;
void CountRepeat(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count, int32_t baseVertex)
{
    static DrawState last;
    static float vertex[ConstantRegisters * 4], pixel[ConstantRegisters * 4];
    static uint32_t bools[8];
    static IndexSource lastSource;
    static uint32_t lastPrimitive, lastStart, lastCount;
    static int32_t lastBase;
    GBufferDraws++;
    bool same = state.VertexShader == last.VertexShader && state.PixelShader == last.PixelShader && state.Layout == last.Layout &&
                std::memcmp(&state.State, &last.State, sizeof(RenderState)) == 0 && std::memcmp(state.Targets, last.Targets, sizeof(last.Targets)) == 0 &&
                state.DepthTarget == last.DepthTarget && std::memcmp(state.Textures, last.Textures, sizeof(last.Textures)) == 0 &&
                std::memcmp(state.Samplers, last.Samplers, sizeof(last.Samplers)) == 0 && std::memcmp(state.Streams, last.Streams, sizeof(last.Streams)) == 0 &&
                std::memcmp(state.BoolConstants, bools, sizeof(bools)) == 0 && source.Id == lastSource.Id && source.Generation == lastSource.Generation &&
                primitive == lastPrimitive && startIndex == lastStart && count == lastCount && baseVertex == lastBase;
    uint32_t changed = 0;
    if (same) {
        for (uint32_t r = 0; r < ConstantRegisters && changed <= 12; r++) {
            changed += std::memcmp(&state.VertexConstants[r * 4], &vertex[r * 4], 16) != 0;
            changed += std::memcmp(&state.PixelConstants[r * 4], &pixel[r * 4], 16) != 0;
        }
        if (changed <= 12) {
            GRepeats++;
            GRepeatRegisters = std::max(GRepeatRegisters, changed);
        }
    }
    last = state;
    std::memcpy(vertex, state.VertexConstants, sizeof(vertex));
    std::memcpy(pixel, state.PixelConstants, sizeof(pixel));
    std::memcpy(bools, state.BoolConstants, sizeof(bools));
    lastSource = source;
    lastPrimitive = primitive;
    lastStart = startIndex;
    lastCount = count;
    lastBase = baseVertex;
}

// dev aid: EDAY_TELL_PS=n logs the draws with that pixel shader: what they draw, where, and constants that are no number
void TellDraw(const char* kind, const DrawState& state, uint32_t start, uint32_t count, int32_t base)
{
    static int wanted = -2, told;
    if (__builtin_expect(wanted == -2, 0))
        wanted = std::getenv("EDAY_TELL_PS") ? std::atoi(std::getenv("EDAY_TELL_PS")) : -1;
    const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader);
    if (__builtin_expect(wanted < 0, 1) || !pixel || int(pixel->Id) != wanted || told >= 40)
        return;
    told++;
    std::string bad;
    for (uint32_t r = 0; r < ConstantRegisters * 4; r++) {
        if (!std::isfinite(state.VertexConstants[r]) || std::fabs(state.VertexConstants[r]) > 1e8f)
            bad += " v" + std::to_string(r / 4) + "." + std::to_string(r % 4) + "=" + std::to_string(state.VertexConstants[r]);
        if (!std::isfinite(state.PixelConstants[r]) || std::fabs(state.PixelConstants[r]) > 1e8f)
            bad += " p" + std::to_string(r / 4) + "." + std::to_string(r % 4) + "=" + std::to_string(state.PixelConstants[r]);
    }
    const HostTexture* const target = static_cast<const HostTexture*>(state.Targets[0]);
    vita::Log("tell %s frame %u: start %u count %u base %d, target %ux%u f%u, blend %u %u %u, z %u, textures %x:%s", kind, unsigned(GFrame), unsigned(start), unsigned(count), int(base),
              target ? unsigned(target->Desc.Width) : 0, target ? unsigned(target->Desc.Height) : 0, target ? unsigned(target->Desc.Format) : 0, unsigned(state.State.AlphaBlend),
              unsigned(state.State.SrcBlend), unsigned(state.State.DestBlend), unsigned(state.State.ZEnable), [&] { unsigned m = 0; for (int i = 0; i < 16; i++) m |= unsigned(state.Textures[i] != nullptr) << i; return m; }(),
              bad.substr(0, 300).c_str());
    const auto row = [](const float* c, int r) { char t[80]; std::snprintf(t, sizeof(t), " [%d] %g %g %g %g", r, double(c[r * 4]), double(c[r * 4 + 1]), double(c[r * 4 + 2]), double(c[r * 4 + 3])); return std::string(t); };
    std::string text;
    for (int r : {95, 96, 97, 127, 135, 143, 150, 152, 153, 156, 157, 0, 1, 2, 3, 4, 5})
        text += row(state.PixelConstants, r);
    vita::Log("tell p%s", text.c_str());
    text.clear();
    for (int r = 0; r < 16; r++)
        text += row(state.VertexConstants, r);
    vita::Log("tell v%s", text.c_str());
}

// the dev aids that Prepare looks at for each draw
bool DrawAids()
{
    static int state = -1;
    if (__builtin_expect(state < 0, 0)) {
        state = 0;
        for (const char* name : {"EDAY_NO_AGAIN", "EDAY_STEPS", "EDAY_STEPS_AT", "EDAY_TRACE", "EDAY_TRACE_AT", "EDAY_SKIP_PS", "EDAY_SKIP_WIDTH", "EDAY_SHOW_SIZE", "EDAY_RAMP", "EDAY_BARE_PS"})
            if (std::getenv(name))
                state = 1;
    }
    return state;
}

// a draw with the shaders, state and targets of the direct draw just before it: only its constants, and the textures and vertices that
// are others, are given to the gxm. false when anything has to be looked at again, with nothing changed that Prepare would miss
bool DrawAgain(const DrawState& state, uint32_t primitive, const void* indices, bool wide, uint32_t count, int32_t baseVertex)
{
    Program* const program = GChain.Set;
    if (!GShares.Program || !program || program != GChain.Of || !GChain.Direct || !GChain.Fragment || GUsedProgram != program->Id || !GSet.Known || GSet.At != GStateAt ||
        GGaugingDraws || GHeldCount || dirty_scissor_state || in_use_framebuffer != active_write_fb || dirty_framebuffer || dirty_query || !GxmInScene() || DrawAids())
        return false;
    // other textures: only those given before with this sampler, for a program that needs none of their sizes
    const SceGxmTexture* textures[16];
    if (!GShares.Textures) {
        if (!program->ViewSizes.empty() || !program->Sizes.empty())
            return false;
        for (uint32_t left = program->Textures; left; left &= left - 1) {
            const uint32_t i = static_cast<uint32_t>(__builtin_ctz(left));
            HostTexture* const bound = static_cast<HostTexture*>(state.Textures[i]);
            // (a picture that was scaled as it went is drawn back first, a screen sized one or the scene's may need another program)
            if (!bound || (bound->Owes && bound->OwesScale != 1.f) || bound->View || bound->Desc.Format == 63)
                return false;
            const HostTexture* const texture = Read(bound);
            const SamplerState& sampler = state.Samplers[i];
            if (!texture || texture->QuickAt != GTexturesAt ||
                texture->QuickSampler != (uint32_t(sampler.AddressU) | uint32_t(sampler.AddressV) << 8 | uint32_t(sampler.MagFilter) << 16 | uint32_t(sampler.MinFilter) << 24))
                return false;
            textures[i] = texture->QuickTexture;
            const_cast<HostTexture*>(texture)->TargetUsed = GFrame;
            NoteReadOfGivenBack(texture, state, i);
        }
    }
    const VertexForm* const form = GShares.Streams && GChain.Form ? GChain.Form : &FormFor(*program, state);
    if (!GShares.Streams || GChain.Form != form || GChain.Base != baseVertex || !GChain.FormDirect || GChain.Wide != wide) {
        GChain.Form = nullptr;
        const MeshPlaces* const places = FindMesh(*program, *form, state, wide);
        if (!places || !GiveVertices(places->Vertex, places->Slots, places->Bases, places->Strides, baseVertex))
            return false;
        GChain.Form = form;
        GChain.Base = baseVertex;
        GChain.FormDirect = true;
        GChain.Wide = wide;
    } else {
        GPU_TALLY("gpu/direct", "draws with the vertices of the one before", 1);
        sceGxmSetVertexProgram(gxm_context, GChain.Vertex);
    }
    // (the emulator pairs the programs wrongly when one of the two is not given with each draw)
    sceGxmSetFragmentProgram(gxm_context, GChain.Fragment);
    if (!GShares.Textures)
        for (uint32_t left = program->Textures; left; left &= left - 1) {
            const uint32_t i = static_cast<uint32_t>(__builtin_ctz(left));
            static_cast<HostTexture*>(state.Textures[i])->Sampled = true;
            if (program->Gxm->Units[i] >= 0)
                sceGxmSetFragmentTexture(gxm_context, static_cast<unsigned>(program->Gxm->Units[i]), textures[i]);
        }
    if (program->VertexConstants != -1)
        SendStage(program->VertexConstants, state.VertexConstants, program->VertexCount, program->VertexMap, 0, &program->Sent[0]);
    if (program->PixelConstants != -1)
        SendStage(program->PixelConstants, state.PixelConstants, program->PixelCount, program->PixelMap, 1, &program->Sent[1]);
    if (program->LentConstants != -1)
        SendStage(program->LentConstants, state.PixelConstants, uint32_t(program->LentMap.size()), program->LentMap, 1, &program->Sent[2]);
    if (SendDirectConstants(*program, true))
        sceGxmDraw(gxm_context, GxmPrimitiveOf(primitive), wide ? SCE_GXM_INDEX_FORMAT_U32 : SCE_GXM_INDEX_FORMAT_U16, indices, count);
    GSameState++;
    GDraws++;
    GIndicesDrawn += count;
    if (IsSkinned(state.Layout))
        GSkinnedIndices += count;
    GJustBound = false;
    GPU_TALLY("gpu/draw", "draws with the state of the one before", 1);
    GPU_TALLY("gpu/draw", "vertices or indices", count);
    GPU_TALLY("gpu/direct", "draws from kept buffers", 1);
    GPU_TALLY("gpu/direct", "of them with programs, state and targets of the one before (short way)", 1);
    GPU_TALLY("gpu/direct", "draws with indices read in place", 1);
    GPU_TALLY("gpu/direct", "of them with 32 bit indices", wide);
    return true;
}

bool DrawIndexedBufferNow(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                          int32_t baseVertex)
{
    TellDraw("indexed buffer", state, startIndex, count, baseVertex);
    GDrawCount = count;
    GPU_TALLY("gpu/draw", "draws from kept buffers", 1);
    Timed all(0);
    PassTimed pass(state);
    // indices in the game's block are read where they are: its writes wait for the gpu (VitaSubmit), so there is no copy
    static const bool copies = std::getenv("EDAY_COPY_INDICES") != nullptr;
    const bool wide = source.Bytes == 4;
    const bool inPlace = (!copies || wide) && !source.BigEndian && InGpuPools(source.Data) && !(reinterpret_cast<uintptr_t>(source.Data) & (source.Bytes - 1));
    if (wide && !inPlace)
        return false;
    if (inPlace && count && DirectPrimitive(primitive) &&
        DrawAgain(state, primitive, static_cast<const uint8_t*>(source.Data) + size_t(startIndex) * source.Bytes, wide, count, baseVertex))
        return true;
    static KeptIndices none;
    if (!inPlace && (!GLastIndices || GLastIndexId != source.Id)) {
        GLastIndices = &GIndices[source.Id];
        GLastIndexId = source.Id;
    }
    KeptIndices& kept = inPlace ? none : *GLastIndices;
    const bool fresh = !inPlace && (!kept.Buffer || kept.Generation != source.Generation || kept.Size != source.Size);
    if (fresh && kept.Buffer && ChangesTooOften(kept))
        return false;
    if (fresh)
        kept.ChangedAt = GFrame;
    GDirect.Wanted = !fresh && DirectPrimitive(primitive);
    Program* program = Prepare(state);
    GDirect.Wanted = false;
    if (!program || !count) {
        // (nothing sent: vitaGL has not given its textures to the gxm, and nobody its vertices)
        GChain.Set = nullptr;
        GChain.Form = nullptr;
        NotSent(program);
        return true;
    }
    Timed last(9);
    const VertexForm& form = FormFor(*program, state);
    last.To(10);
    if (GDirect.Taken) {
        bool set = GChain.Plain && GShares.Streams && GChain.Form == &form && GChain.Base == baseVertex && GChain.FormDirect && GChain.Wide == wide;
        if (!set) {
            const MeshPlaces* const places = FindMesh(*program, form, state, wide);
            set = places && GiveVertices(places->Vertex, places->Slots, places->Bases, places->Strides, baseVertex);
            GChain.Form = set && GChain.Plain ? &form : nullptr;
            GChain.Base = baseVertex;
            GChain.FormDirect = true;
            GChain.Wide = wide;
        } else {
            sceGxmSetVertexProgram(gxm_context, GChain.Vertex);
        }
        if (set) {
            last.To(11);
            GPU_TALLY("gpu/direct", "draws from kept buffers", 1);
            // vitaGL's buffer record; the frame it was last drawn with keeps its memory from being freed too early
            struct VglBuffer {
                const uint16_t* Data;
                int32_t Size;
                void* Take;
                uint32_t LastFrame;
            };
            const uint8_t* indices = static_cast<const uint8_t*>(source.Data);
            if (!inPlace) {
                VglBuffer* const buffer = reinterpret_cast<VglBuffer*>(uintptr_t(kept.Buffer));
                buffer->LastFrame = vgl_framecount;
                indices = reinterpret_cast<const uint8_t*>(buffer->Data);
            }
            GPU_TALLY("gpu/direct", "draws with indices read in place", inPlace);
            GPU_TALLY("gpu/direct", "of them with 32 bit indices", wide);
            if (SendDirectConstants(*program, GDirect.Current))
                sceGxmDraw(gxm_context, GxmPrimitiveOf(primitive), wide ? SCE_GXM_INDEX_FORMAT_U32 : SCE_GXM_INDEX_FORMAT_U16, indices + size_t(startIndex) * source.Bytes, count);
            return true;
        }
        GUsedProgram = 0;
        GDraws--;
        if (wide) {
            GChain.Set = nullptr;
            NotSent(program);
            return false;
        }
        program = Prepare(state);
        if (!program)
            return true;
    }
    // (a program's first draw goes through vitaGL, with indices of 16 bits)
    if (wide) {
        GChain.Set = nullptr;
        GChain.Form = nullptr;
        GDraws--;
        return false;
    }
    // (another part of the same mesh: its vertices are bound still)
    if (!GChain.Plain || !GShares.Streams || GChain.Form != &form || GChain.Base != baseVertex || GChain.FormDirect) {
        GChain.Form = nullptr;
        if (!BindKept(form, state, baseVertex)) {
            GDraws--;
            return false;
        }
        if (GChain.Plain) {
            GChain.Form = &form;
            GChain.Base = baseVertex;
            GChain.FormDirect = false;
        }
    }
    if (fresh && !MustFit(source.Size)) {
        GChain.Form = nullptr;
        GDraws--;
        return false;
    }
    if (inPlace) {
        // (vitaGL takes a copy of this draw's indices for the frame)
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        last.To(11);
        glDrawElements(PrimitiveOf(primitive), static_cast<GLsizei>(count), GL_UNSIGNED_SHORT, static_cast<const uint16_t*>(source.Data) + startIndex);
        LearnProgram(program);
        return true;
    }
    if (!kept.Buffer)
        glGenBuffers(1, &kept.Buffer);
    else if (fresh)
        GIndexCopies -= kept.Size;
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, kept.Buffer);
    if (fresh) {
        static std::vector<uint16_t> swapped;
        CENSUS_SCOPE("gpu/vertex", "index buffers swapped and kept");
        CENSUS_ADD("gpu/vertex", "bytes of them", source.Size);
        swapped.resize(source.Size / 2);
        std::memcpy(swapped.data(), source.Data, swapped.size() * 2);
        if (source.BigEndian)
            for (uint16_t& value : swapped)
                value = __builtin_bswap16(value);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(swapped.size() * 2), swapped.data(), GL_STATIC_DRAW);
        kept.Generation = source.Generation;
        kept.Size = source.Size;
        GIndexCopies += kept.Size;
    }
    last.To(11);
    glDrawElements(PrimitiveOf(primitive), static_cast<GLsizei>(count), GL_UNSIGNED_SHORT,
                   reinterpret_cast<const void*>(uintptr_t(startIndex) * 2));
    LearnProgram(program);
    return true;
}

bool DrawIndexedBuffer(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                       int32_t baseVertex)
{
    if (UploadLog())
        CountRepeat(state, primitive, source, startIndex, count, baseVertex);
    GChain.Plain = true;
    const bool drawn = DrawIndexedBufferNow(state, primitive, source, startIndex, count, baseVertex);
    GChain.Plain = false;
    return drawn;
}

void Clear(const DrawState& state, uint32_t flags, const int32_t* rect, const float* color, float depth, uint32_t stencil)
{
    GUsedProgram = 0;
    Timed all(6);
    GSet.Known = false;
    Open();
    HostTexture* const colourTarget = static_cast<HostTexture*>(state.Targets[0]);
    HostTexture* const depthTarget = static_cast<HostTexture*>(state.DepthTarget);
    // a part of a screen sized picture: its part of the drawn top left (a whole one stays whole)
    int32_t viewRect[4];
    StampView(colourTarget);
    StampView(depthTarget);
    if (HostTexture* const t = colourTarget ? colourTarget : depthTarget; rect && t && t->View &&
        !(rect[0] <= 0 && rect[1] <= 0 && rect[2] >= int32_t(GameWidth(t)) && rect[3] >= int32_t(GameHeight(t)))) {
        viewRect[0] = ViewPixels(rect[0], GViewX);
        viewRect[1] = ViewPixels(rect[1], GViewY);
        viewRect[2] = ViewPixels(rect[2], GViewX);
        viewRect[3] = ViewPixels(rect[3], GViewY);
        rect = viewRect;
    }
    const auto covers = [rect](const HostTexture* t) { return !t || !rect || (rect[0] <= 0 && rect[1] <= 0 && rect[2] >= int32_t(t->Desc.Width) && rect[3] >= int32_t(t->Desc.Height)); };
    // a clear of all of it leaves nothing of the old picture
    if (colourTarget && (flags & 4) && covers(colourTarget)) {
        Settle(colourTarget, true);
        DropHeld(colourTarget);
    }
    // a whole clear waits for the targets' next use
    const bool colourHolds = !colourTarget || (colourTarget->Filled && colourTarget->TargetMade && !colourTarget->Compressed && !colourTarget->Desc.DepthStencil && colourTarget->Target == GL_TEXTURE_2D &&
                                               colourTarget->Desc.Levels <= 1 && !colourTarget->Desc.Volume);
    if (HoldsClears() && colourHolds && covers(colourTarget) && covers(depthTarget) && (!depthTarget || depthTarget->DepthData || depthTarget->Unkept) && !Step()) {
        if (colourTarget && (flags & 4)) {
            GHeldCount++;
            colourTarget->Held = GL_COLOR_BUFFER_BIT;
            if (color)
                std::copy_n(color, 4, colourTarget->HeldColour);
            else
                std::fill_n(colourTarget->HeldColour, 4, 0.f);
        }
        if (depthTarget && (flags & 3)) {
            if (!depthTarget->Held)
                GHeldCount++;
            depthTarget->Held |= (flags & 1 ? GL_DEPTH_BUFFER_BIT : 0) | (flags & 2 ? GL_STENCIL_BUFFER_BIT : 0);
            if (flags & 1)
                depthTarget->HeldDepth = depth;
            if (flags & 2)
                depthTarget->HeldStencil = static_cast<GLint>(stencil);
        }
        GPU_TALLY("gpu/copy", "clears held for the target's next use", 1);
        return;
    }
    const bool bound = BindTargets(static_cast<HostTexture*>(state.Targets[0]), static_cast<HostTexture*>(state.DepthTarget));
    if (Tracing()) {
        const HostTexture *t = static_cast<HostTexture*>(state.Targets[0]), *d = static_cast<HostTexture*>(state.DepthTarget);
        vita::Log("T clear %x %s colour %g %g %g %g depth %g rt %u %ux%u f%u ds %u %ux%u bound %d", unsigned(flags), rect ? "rect" : "", color ? double(color[0]) : 0., color ? double(color[1]) : 0.,
                  color ? double(color[2]) : 0., color ? double(color[3]) : 0., double(depth), t ? unsigned(t->Id) : 0u, t ? unsigned(t->Desc.Width) : 0u, t ? unsigned(t->Desc.Height) : 0u,
                  t ? unsigned(t->Desc.Format) : 0u, d ? unsigned(d->Id) : 0u, d ? unsigned(d->Desc.Width) : 0u, d ? unsigned(d->Desc.Height) : 0u, int(bound));
    }
    if (!bound)
        return;
#ifdef EDAY_CENSUS
    GPU_TALLY("gpu/copy", "clears", 1);
    GPU_TALLY("gpu/copy", "clears of a part", rect != nullptr);
    GPU_TALLY("gpu/copy", "clears with something drawn before them", !GJustBound);
    GPU_TALLY("gpu/copy", "clears of depth that load the old one first", state.DepthTarget && (flags & 1) && !((flags & 3) == 3 && !rect && GJustBound));
#endif
    // a whole clear of depth and stencil as the first thing in a new scene: the old depth need not be loaded
    if (GJustBound && state.DepthTarget && (flags & 3) == 3 && !rect && !NoDepthModes())
        vglSetNextSceneDepthMode(GL_FALSE, GL_TRUE);
    else
        SceneDepth(flags & 3, flags & 3);
    GJustBound = false;
    GLbitfield bits = 0;
    if (flags & 1)
        bits |= GL_DEPTH_BUFFER_BIT;
    if (flags & 2)
        bits |= GL_STENCIL_BUFFER_BIT;
    if (flags & 4)
        bits |= GL_COLOR_BUFFER_BIT;
    if (!bits)
        return;
    if (rect) {
        // within the target, as a draw's scissor is
        const HostTexture* target = static_cast<HostTexture*>(state.Targets[0] ? state.Targets[0] : state.DepthTarget);
        const int32_t width = int32_t(target->Desc.Width), height = int32_t(target->Desc.Height);
        const int32_t area[4] = {std::max<int32_t>(rect[0], 0), std::max<int32_t>(rect[1], 0), std::min(rect[2], width), std::min(rect[3], height)};
        if (area[2] <= area[0] || area[3] <= area[1])
            return;
        // the region clip takes whole tiles: a rectangle off them is cleared exactly by a draw
        const bool tiled = !(area[0] & 31) && !(area[1] & 31) && (!(area[2] & 31) || area[2] == width) && (!(area[3] & 31) || area[3] == height);
        if (!tiled) {
            ClearRect(bits, area, color, depth, stencil);
            return;
        }
        const bool whole = !area[0] && !area[1] && area[2] == width && area[3] == height;
        SetScissor(whole ? nullptr : area);
    } else {
        SetScissor(nullptr);
    }
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilMask(0xff);
    if (color)
        glClearColor(color[0], color[1], color[2], color[3]);
    if (Step() == 8)
        glClearColor(0.f, 1.f, 0.f, 1.f);
    glClearDepthf(depth);
    glClearStencil(static_cast<GLint>(stencil));
    glClear(bits);
}

extern "C" GLboolean dirty_framebuffer;

namespace {

bool IsPow2(uint32_t value)
{
    return value && !(value & (value - 1));
}

// bytes a texel of 8 bit or half float colour, 0 for other formats
uint32_t ColourBytes(SceGxmTextureFormat format)
{
    const uint32_t base = format & 0x9f000000u;
    return base == SCE_GXM_TEXTURE_BASE_FORMAT_U8U8U8U8 ? 4 : base == SCE_GXM_TEXTURE_BASE_FORMAT_F16F16F16F16 ? 8 : 0;
}

// a level or a cube face of a texture as a texture of its own: a stand-in whose gxm texture is that memory
struct TextureView {
    HostTexture Host;
    SceGxmTexture* Gxm = nullptr;
    void* Own = nullptr;        // the stand-in's own memory, given back before it is deleted
    const void* Base = nullptr; // where the texture's memory was when the view was made
};
// by texture, level, face and whether it is drawn into
std::map<std::tuple<const HostTexture*, uint32_t, uint32_t, bool>, TextureView*> GViews;

// the storage of a cube the gpu draws into: six faces of 8 bit colour (vitaGL's cubes have no other kind, and no levels)
bool MakeCubeStorage(HostTexture* texture)
{
    if (texture->Filled)
        return !texture->Compressed;
    const uint32_t size = texture->Desc.Width;
    if (texture->Compressed || !IsPow2(size) || texture->Desc.Height != size || (texture->NoRoom && GFrame - texture->NoRoom < 30))
        return false;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture->Id);
    for (GLenum face = 0; face < 6; face++)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGBA, static_cast<GLsizei>(size), static_cast<GLsizei>(size), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    texture->Min = texture->Mag = GL_LINEAR;
    if (!HeadOf(vglGetGxmTexture(GL_TEXTURE_CUBE_MAP))->Data) {
        static int told;
        if (told++ < 20)
            vita::Log("no memory for a %u cube target: not drawn into", static_cast<unsigned>(size));
        texture->NoRoom = GFrame;
        return false;
    }
    texture->Filled = true;
    texture->Bytes = size_t((size + 7) & ~7u) * size * 4 * 6;
    GTargetBytes += texture->Bytes;
    vita::Log("cube target %u format %u%s", static_cast<unsigned>(size), static_cast<unsigned>(texture->Desc.Format),
              IsFloatTarget(texture->Desc.Format) ? " (kept in 8 bits)" : "");
    return true;
}

// a cube face's memory (swizzled), its size and format; with make, the cube gets storage first
uint8_t* FaceData(HostTexture* texture, uint32_t face, bool make, uint32_t* width, uint32_t* height, SceGxmTextureFormat* format, const void** base)
{
    if (face >= 6 || (make ? !MakeCubeStorage(texture) : !texture->Filled || texture->Compressed))
        return nullptr;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture->Id);
    SceGxmTexture* gxm = vglGetGxmTexture(GL_TEXTURE_CUBE_MAP);
    VglTextureHead* head = HeadOf(gxm);
    *format = sceGxmTextureGetFormat(gxm);
    *width = sceGxmTextureGetWidth(gxm);
    *height = sceGxmTextureGetHeight(gxm);
    if (ColourBytes(*format) != 4 || !head->Data || !IsPow2(*width) || !IsPow2(*height))
        return nullptr;
    *base = head->Data;
    // as vitaGL lays the faces out
    return static_cast<uint8_t*>(head->Data) + size_t((*width + 7) & ~7u) * *height * 4 * face;
}

// a level's memory of a 2d texture, its size and format. with make, the levels below the first get room (vitaGL's layout)
// when the texture was never uploaded, so that the gpu alone fills them.
uint8_t* LevelData(HostTexture* texture, uint32_t level, bool make, uint32_t* width, uint32_t* height, SceGxmTextureFormat* format, const void** base)
{
    if (texture->Target != GL_TEXTURE_2D || texture->Compressed || texture->Desc.DepthStencil || texture->DepthData)
        return nullptr;
    if (!texture->Filled) {
        if (!make)
            return nullptr;
        MakeTargetStorage(texture);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    SceGxmTexture* gxm = vglGetGxmTexture(GL_TEXTURE_2D);
    VglTextureHead* head = HeadOf(gxm);
    *format = sceGxmTextureGetFormat(gxm);
    const uint32_t bytes = ColourBytes(*format);
    const uint32_t across = sceGxmTextureGetWidth(gxm), down = sceGxmTextureGetHeight(gxm);
    if (!bytes || !head->Data)
        return nullptr;
    if (level) {
        // an uploaded texture may have dropped its first levels (half size textures)
        if (!make)
            for (uint32_t w = texture->Desc.Width; level && w > across; w /= 2)
                level--;
    }
    if (level) {
        if (!IsPow2(across) || !IsPow2(down))
            return nullptr;
        uint32_t most = 1;
        for (uint32_t x = across, y = down; x > 1 && y > 1; x /= 2, y /= 2)
            most++;
        if (level >= most)
            return nullptr;
        if (head->MipCount < level + 1) {
            if (!make || texture->Levels)
                return nullptr;
            // vitaGL makes room for the whole chain at once (its downscale of the empty first level does no harm)
            const uint32_t count = std::min(most, std::max(texture->Desc.Levels, level + 1));
            const bool wide = bytes == 8;
            const size_t before = texture->Bytes;
            glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(count - 1), wide ? GL_RGBA16F : GL_RGBA, static_cast<GLsizei>(std::max(across >> (count - 1), 1u)),
                         static_cast<GLsizei>(std::max(down >> (count - 1), 1u)), 0, GL_RGBA, wide ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
            if (head->MipCount < level + 1 || !head->Data) {
                vita::Log("no levels for a %ux%u target", static_cast<unsigned>(across), static_cast<unsigned>(down));
                return nullptr;
            }
            texture->Levels = head->MipCount;
            // vitaGL set its sampler afresh
            texture->WrapS = texture->WrapT = texture->Mag = texture->Min = -1;
            size_t chain = 0;
            for (uint32_t j = 0; j < texture->Levels; j++)
                chain += size_t(std::max(across >> j, 8u)) * std::max(down >> j, 1u) * bytes;
            // (DestroyTexture takes a texture with levels from the textures' count unless it is a render target)
            GTargetBytes -= before;
            (texture->Desc.RenderTarget ? GTargetBytes : GTextureBytes) += chain;
            texture->Bytes = chain;
        }
    }
    size_t offset = 0;
    for (uint32_t j = 0; j < level; j++)
        offset += size_t(std::max(across >> j, 8u)) * std::max(down >> j, 1u) * bytes;
    *width = std::max(across >> level, 1u);
    *height = std::max(down >> level, 1u);
    *base = head->Data;
    return static_cast<uint8_t*>(head->Data) + offset;
}

void DropView(TextureView* view)
{
    GSet.Known = false;
    if (GBoundColour == &view->Host) {
        GBoundScene = nullptr;
        GBoundColour = nullptr;
    }
    for (auto it = GFramebuffers.begin(); it != GFramebuffers.end();) {
        if (it->first.first == &view->Host) {
            if (it->first.second && it->first.second->Colour == &view->Host)
                const_cast<HostTexture*>(it->first.second)->Colour = nullptr;
            // the shared depth and render target stay (as in DestroyTexture)
            reinterpret_cast<VglFramebuffer*>(it->second)->Depth = nullptr;
            reinterpret_cast<VglFramebuffer*>(it->second)->Target = nullptr;
            glDeleteFramebuffers(1, &it->second);
            it = GFramebuffers.erase(it);
        } else {
            ++it;
        }
    }
    HeadOf(view->Gxm)->Data = view->Own;
    ForgetUnits(view->Host.Id);
    glDeleteTextures(1, &view->Host.Id);
    delete view;
}

// a level or face of a texture as a texture of its own, to draw into or to read; null when vitaGL has no such part
TextureView* ViewOf(HostTexture* texture, uint32_t level, uint32_t slice, bool target)
{
    const bool cube = texture->Target == GL_TEXTURE_CUBE_MAP;
    // vitaGL keeps no levels of cubes, and the volumes' slices are not views
    if ((cube && level) || (!cube && slice))
        return nullptr;
    uint32_t width = 0, height = 0;
    SceGxmTextureFormat format = SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR;
    const void* base = nullptr;
    uint8_t* data = cube ? FaceData(texture, slice, target, &width, &height, &format, &base) : LevelData(texture, level, target, &width, &height, &format, &base);
    if (!data)
        return nullptr;
    TextureView*& view = GViews[std::make_tuple(texture, level, slice, target)];
    // the texture's memory moved (uploaded again): the old view points at freed memory
    if (view && view->Base != base) {
        DropView(view);
        view = nullptr;
    }
    if (view)
        return view;
    view = new TextureView;
    view->Base = base;
    HostTexture& host = view->Host;
    host.Desc = texture->Desc;
    host.Desc.Width = width;
    host.Desc.Height = height;
    host.Desc.Depth = 1;
    host.Desc.Levels = 1;
    host.Desc.Cube = host.Desc.Volume = host.Desc.DepthStencil = false;
    host.Filled = true;
    const bool wide = ColourBytes(format) == 8;
    glGenTextures(1, &host.Id);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, host.Id);
    // a small one, for vitaGL's format of it
    glTexImage2D(GL_TEXTURE_2D, 0, wide ? GL_RGBA16F : GL_RGBA, 8, 8, 0, GL_RGBA, wide ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
    view->Gxm = vglGetGxmTexture(GL_TEXTURE_2D);
    // its record points at the part too, or vitaGL takes the framebuffer for stale and attaches it again (linear)
    VglTextureHead* head = HeadOf(view->Gxm);
    view->Own = head->Data;
    head->Data = data;
    if (cube)
        sceGxmTextureInitSwizzled(view->Gxm, data, format, width, height, 1);
    else
        sceGxmTextureInitLinear(view->Gxm, data, format, width, height, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    host.Min = host.Mag = GL_LINEAR;
    if (target && BindTarget(&host) && cube) {
        // a face is drawn swizzled, as the cube reads it (after the first clear, which covers it all)
        for (const auto& entry : GFramebuffers) {
            if (entry.first.first != &host)
                continue;
            SceGxmColorSurface& surface = reinterpret_cast<VglFramebuffer*>(entry.second)->ColourSurface;
            sceGxmColorSurfaceInit(&surface, sceGxmColorSurfaceGetFormat(&surface), SCE_GXM_COLOR_SURFACE_SWIZZLED, SCE_GXM_COLOR_SURFACE_SCALE_NONE,
                                   SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT, width, height, width, data);
        }
        // a new scene, which takes the surface as it is now
        dirty_framebuffer = GL_TRUE;
    }
    return view;
}

// where a copy of a level and face goes: the texture itself, or a view of that part of it
HostTexture* TargetOf(HostTexture* texture, uint32_t level, uint32_t slice)
{
    if (!level && !slice && texture->Target == GL_TEXTURE_2D)
        return texture;
    TextureView* view = ViewOf(texture, level, slice, true);
    if (!view) {
        static int told;
        if (told++ < 8)
            vita::Log("no target for level %u slice %u of a %ux%u%s texture", static_cast<unsigned>(level), static_cast<unsigned>(slice), static_cast<unsigned>(texture->Desc.Width),
                      static_cast<unsigned>(texture->Desc.Height), texture->Target == GL_TEXTURE_CUBE_MAP ? " cube" : "");
    }
    return view ? &view->Host : nullptr;
}

// a texture's filter for a copy (and what Prepare holds of it)
void FilterFor(HostTexture* texture, bool linear)
{
    // (one 32-bit float is never filtered, see Prepare)
    const GLint filter = linear && TargetKind(texture->Desc.Format) != 2 ? GL_LINEAR : GL_NEAREST;
    if (texture->DepthData || (texture->Min == filter && texture->Mag == filter))
        return;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    texture->Min = texture->Mag = filter;
}

// whether the gpu turns the red, green and blue it reads from gamma to linear
void SetGamma(HostTexture* texture, bool gamma)
{
    SceGxmTexture* const gxm = GxmTextureOf(texture->Target, texture->Id);
    const SceGxmTextureGammaMode mode = gamma ? SCE_GXM_TEXTURE_GAMMA_BGR : SCE_GXM_TEXTURE_GAMMA_NONE;
    if (sceGxmTextureGetGammaMode(gxm) == mode)
        return;
    static int told;
    if (const int result = sceGxmTextureSetGammaMode(gxm, mode); result < 0 && told++ < 8)
        vita::Log("format %u has no gamma mode: %x", unsigned(texture->Desc.Format), unsigned(result));
}

// a clear of a rectangle the region clip cannot give exactly (it clips whole 32 pixel tiles): a quad through a viewport of
// just that rectangle, coloured by the blit shader over white, at the depth its depth range gives it
void ClearRect(GLbitfield bits, const int32_t* area, const float* colour, float depth, uint32_t stencil)
{
    GUsedProgram = 0;
    GPU_TALLY("gpu/copy", "clears done as a textured quad", 1);
    GPU_TALLY("gpu/copy", "pixels of them", int64_t(area[2] - area[0]) * (area[3] - area[1]));
    static GLuint white;
    glActiveTexture(GL_TEXTURE0);
    if (!white) {
        const std::vector<uint8_t> ones(8 * 8 * 4, 255);
        glGenTextures(1, &white);
        glBindTexture(GL_TEXTURE_2D, white);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, ones.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    static const float black[4] = {}, whole[4] = {0.f, 0.f, 1.f, 1.f};
    GSet.Known = false;
    SceneDepth(bits & (GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT), bits & (GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT));
    // the tiles around it as well, which spares the rest of the target
    SetScissor(area);
    const GLboolean coloured = bits & GL_COLOR_BUFFER_BIT ? GL_TRUE : GL_FALSE;
    glColorMask(coloured, coloured, coloured, coloured);
    if (bits & GL_DEPTH_BUFFER_BIT) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_ALWAYS);
        glDepthMask(GL_TRUE);
    } else {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
    }
    glDepthRangef(depth, depth);
    if (bits & GL_STENCIL_BUFFER_BIT) {
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS, static_cast<GLint>(stencil & 0xff), 0xff);
        glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
        glStencilMask(0xff);
    } else {
        glDisable(GL_STENCIL_TEST);
    }
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glViewport(area[0], area[1], static_cast<GLsizei>(area[2] - area[0]), static_cast<GLsizei>(area[3] - area[1]));
    glUseProgram(GBlitProgram);
    glUniform4fv(GBlitRect, 1, whole);
    glUniform4fv(GBlitScale, 1, colour ? colour : black);
    glBindTexture(GL_TEXTURE_2D, white);
    DrawCorners();
}

void DropViews(HostTexture* texture)
{
    for (auto it = GViews.begin(); it != GViews.end();) {
        if (std::get<0>(it->first) == texture) {
            DropView(it->second);
            it = GViews.erase(it);
        } else {
            ++it;
        }
    }
}

}

// a copy into another format (the console converts as it resolves, as the Mac's): what each channel the destination's swizzle
// reads becomes, from the source's colour. the storage here is rgba read without a swizzle, so the map holds the swizzle too.
// false when it is the colour as it is.
bool CopyMap(const HostTexture& from, const HostTexture& to, float scale, float rows[4][4], float add[4])
{
    if (from.Desc.Format == to.Desc.Format)
        return false;
    const uint8_t* swizzle = to.Desc.Swizzle;
    // the memory channel k holds the source channel that the swizzle last reads from k
    int order[4] = {-1, -1, -1, -1};
    for (int c = 0; c < 4; c++)
        if (swizzle[c] < 4)
            order[swizzle[c]] = c;
    bool same = true;
    for (int c = 0; c < 4; c++) {
        add[c] = 0.f;
        for (int j = 0; j < 4; j++)
            rows[c][j] = 0.f;
        const uint32_t k = swizzle[c];
        if (k == 5)
            add[c] = 1.f;
        else if (k < 4)
            rows[c][order[k]] = scale;
        same = same && rows[c][c] == 1.f && add[c] == 0.f;
        for (int j = 0; j < 4; j++)
            same = same && (j == c || rows[c][j] == 0.f);
    }
    return !same;
}

void DrawMapped(HostTexture* from, const float* rect, const float rows[4][4], const float* add)
{
    GUsedProgram = 0;
    GSet.Known = false;
    SetScissor(nullptr);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(GMapProgram);
    glUniform4fv(GMapRect, 1, rect);
    for (int i = 0; i < 4; i++)
        glUniform4fv(GMapRows[i], 1, rows[i]);
    glUniform4fv(GMapAdd, 1, add);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, from->Id);
    DrawCorners();
}

namespace {

// a target that owes gets its picture back from where it lives (a copy, BeginTargets does it)
void Restore(HostTexture* texture)
{
    HostTexture* const from = texture->Owes;
    if (!from || (BindTarget(texture) && !texture->Owes))
        return;
    // (no target to draw it into: the picture is lost)
    from->Owed.erase(std::remove(from->Owed.begin(), from->Owed.end(), texture), from->Owed.end());
    texture->Owes = nullptr;
}

void Settle(HostTexture* texture, bool overwritten)
{
    while (!texture->Owed.empty())
        Restore(texture->Owed.back());
    if (!texture->Owes)
        return;
    if (overwritten) {
        // its picture is not needed: the debt goes
        HostTexture* from = texture->Owes;
        from->Owed.erase(std::remove(from->Owed.begin(), from->Owed.end(), texture), from->Owed.end());
        texture->Owes = nullptr;
        GSwapCounts[2]++;
        return;
    }
    Restore(texture);
}

// the picture of the scene in hand multiplied by a power of two inside the gpu's tile memory, as the last draw of that scene. false
// when the target is not the one being drawn. EDAY_NO_SCALE_IN_PLACE: never, the resolve is a copy of its own then
bool ScaleInPlace(HostTexture* target, float scale)
{
    static const bool off = std::getenv("EDAY_NO_SCALE_IN_PLACE") != nullptr;
    if (off || target->Held || GBoundColour != target || GBoundScene != active_write_fb || in_use_framebuffer != active_write_fb || dirty_framebuffer)
        return false;
    CENSUS_SCOPE("gpu/copy", "pictures scaled in the scene that drew them");
    static GLuint white;
    glActiveTexture(GL_TEXTURE0);
    if (!white) {
        const std::vector<uint8_t> ones(8 * 8 * 4, 255);
        glGenTextures(1, &white);
        glBindTexture(GL_TEXTURE_2D, white);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, ones.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    GUsedProgram = 0;
    GSet.Known = false;
    SetScissor(nullptr);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    // what is there times what is drawn, all four channels
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ZERO, GL_SRC_COLOR, GL_ZERO, GL_SRC_ALPHA);
    glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    glViewport(0, 0, static_cast<GLsizei>(target->Desc.Width), static_cast<GLsizei>(target->Desc.Height));
    static const float whole[4] = {0.f, 0.f, 1.f, 1.f};
    glUseProgram(GScaleProgram);
    glUniform4fv(GScaleRect, 1, whole);
    glUniform4f(GScaleScale, scale, scale, scale, scale);
    glBindTexture(GL_TEXTURE_2D, white);
    DrawCorners();
    glDisable(GL_BLEND);
    return true;
}

// a resolve of a whole target into a texture of its size and storage takes the target's storage instead of drawing a
// copy (no change of target, so no scene): the target takes the texture's and owes it its picture (Settle)
bool SwapCopy(HostTexture* from, const int32_t* rect, HostTexture* to, uint32_t slice, int32_t toX, int32_t toY, float scale)
{
    static int offState = -1;
    if (__builtin_expect(offState < 0, 0))
        offState = (std::getenv("EDAY_NO_SWAP") != nullptr) ? 1 : 0;
    const bool off = offState != 0;
    if (off)
        return false;
    float rows[4][4], add[4];
    // (a screen sized picture drawn at a part below the whole: a copy of exactly that part is all of its picture, and the
    // texture takes the part with the storage)
    const bool drawnPart = from->View && rect && rect[0] == 0 && rect[1] == 0 && rect[2] == ViewPixels(int32_t(from->Desc.Width), from->DrawnX) &&
                           rect[3] == ViewPixels(int32_t(from->Desc.Height), from->DrawnY);
    const bool whole = (!rect || drawnPart || (rect[0] == 0 && rect[1] == 0 && rect[2] == int32_t(from->Desc.Width) && rect[3] == int32_t(from->Desc.Height))) && toX == 0 && toY == 0;
    // the texture has this very picture: the target gave it its storage, and nothing was drawn into either since
    if (whole && !slice && scale == 1.f && from->Owes == to && from->OwesScale == 1.f && !from->Held && !to->Held) {
        GPU_TALLY("gpu/copy", "copies of a picture that is there already", 1);
        return true;
    }
    int exponent;
    if (!whole || slice || std::frexp(scale, &exponent) != 0.5f || (scale != 1.f && TargetKind(from->Desc.Format) != 1 && TargetKind(from->Desc.Format) != 3) || from->Sampled || from->Owes || !from->Owed.empty() || to->Owes || from->DepthData || to->DepthData ||
        from->Alias || to->Alias || from->Desc.Width != to->Desc.Width || from->Desc.Height != to->Desc.Height || from->Desc.Levels > 1 || to->Desc.Levels > 1 ||
        from->Target != GL_TEXTURE_2D || to->Target != GL_TEXTURE_2D || from->Desc.Cube || to->Desc.Cube || from->Desc.Volume || to->Desc.Volume ||
        from->Compressed || to->Compressed || TargetKind(from->Desc.Format) != TargetKind(to->Desc.Format) || CopyMap(*from, *to, 1.f, rows, add) ||
        !from->TargetMade || (to->Filled && !to->TargetMade)) {
        // (a whole copy of a screen sized picture that is drawn all the same: why, for the first pairs)
        static std::set<std::pair<const HostTexture*, const HostTexture*>> told;
        if (whole && !slice && from->Desc.Width == 960 && to->Desc.Width == 960 && from->Desc.Height == to->Desc.Height && told.size() < 12 && told.insert({from, to}).second)
            vita::Log("copied, not swapped: %ux%u f%u id %u to f%u id %u: sampled %d, owes %d (id %u, %ux%u f%u, shown %d), owed to %u, target owes %d, aliases %d %d, made %d, target filled %d made %d, scale %g",
                      unsigned(from->Desc.Width), unsigned(from->Desc.Height), unsigned(from->Desc.Format), unsigned(from->Id), unsigned(to->Desc.Format), unsigned(to->Id),
                      int(from->Sampled), int(from->Owes != nullptr), from->Owes ? unsigned(from->Owes->Id) : 0u, from->Owes ? unsigned(from->Owes->Desc.Width) : 0u,
                      from->Owes ? unsigned(from->Owes->Desc.Height) : 0u, from->Owes ? unsigned(from->Owes->Desc.Format) : 0u, int(from->Owes && from->Owes->Screen), unsigned(from->Owed.size()), int(to->Owes != nullptr), int(from->Alias != nullptr), int(to->Alias != nullptr),
                      int(from->TargetMade), int(to->Filled), int(to->TargetMade), double(scale));
        return false;
    }
    for (const auto& view : GViews)
        if (std::get<0>(view.first) == from || std::get<0>(view.first) == to)
            return false;
    for (const auto& entry : GFramebuffers)
        if (entry.first.second && (entry.first.second->Colour == from || entry.first.second->Colour == to))
            return false;
    // a target that is only cleared so far: the texture takes the same clear
    if (from->Held && to->Filled) {
        Settle(to, true);
        if (!to->Held)
            GHeldCount++;
        to->Held = from->Held;
        for (int i = 0; i < 4; i++)
            to->HeldColour[i] = from->HeldColour[i] * scale;
        return true;
    }
    if (scale != 1.f && !ScaleInPlace(from, scale))
        return false;
    ShowHeld(from);
    DropHeld(to);
    // what owes the texture gets it back before its storage moves
    while (!to->Owed.empty())
        Restore(to->Owed.back());
    to->DrawnX = from->DrawnX;
    to->DrawnY = from->DrawnY;
    std::swap(from->Id, to->Id);
    std::swap(from->Filled, to->Filled);
    std::swap(from->Bytes, to->Bytes);
    std::swap(from->Levels, to->Levels);
    std::swap(from->WrapS, to->WrapS);
    std::swap(from->WrapT, to->WrapT);
    std::swap(from->Min, to->Min);
    std::swap(from->Mag, to->Mag);
    std::swap(from->TargetMade, to->TargetMade);
    // (the mark tells of the storage: left behind, a picture just drawn counted as one given back)
    std::swap(from->GivenBack, to->GivenBack);
    std::swap(from->Lent, to->Lent);
    std::swap(from->LentTarget, to->LentTarget);
    std::swap(from->LentBytes, to->LentBytes);
    // (both are asked when lent memory is wanted back)
    GTargets.insert(from);
    GTargets.insert(to);
    // the framebuffers go with the storage they draw into
    std::vector<std::pair<std::pair<const HostTexture*, const HostTexture*>, GLuint>> moved;
    for (auto it = GFramebuffers.begin(); it != GFramebuffers.end();) {
        if (it->first.first == from || it->first.first == to) {
            moved.push_back({{it->first.first == from ? to : from, it->first.second}, it->second});
            it = GFramebuffers.erase(it);
        } else {
            ++it;
        }
    }
    for (const auto& entry : moved)
        GFramebuffers[entry.first] = entry.second;
    from->Owes = to;
    from->OwesScale = 1.f / scale;
    to->Owed.push_back(from);
    to->Filled = true;
    GSet.Known = false;
    GUsedProgram = 0;
    GSwapCounts[0]++;
    return true;
}

}

// the outermost pixels of a target that is read with a black border
static void BlackenEdge(HostTexture* target, const float* colour = nullptr)
{
    CENSUS_SCOPE("gpu/copy", "target edges blackened for the lights");
    if (!BindTarget(target))
        return;
    const int32_t w = int32_t(target->Desc.Width), h = int32_t(target->Desc.Height);
    // (two pixels: a viewport one pixel wide draws nothing)
    const int32_t edges[4][4] = {{0, 0, w, 2}, {0, h - 2, w, h}, {0, 0, 2, h}, {w - 2, 0, w, h}};
    for (const auto& edge : edges)
        ClearRect(GL_COLOR_BUFFER_BIT, edge, colour, 1.f, 0);
    SetScissor(nullptr);
}

// dev aid (EDAY_THREAD_TIME): copies a frame that could swap storage instead, and why the others cannot
uint32_t GCopyCounts[2];
std::string GCopyWhy;

void Resolve(Texture fromHandle, const int32_t* rect, Texture toHandle, uint32_t slice, int32_t toX, int32_t toY, float scale)
{
    GUsedProgram = 0;
    Timed all(6);
    HostTexture* from = static_cast<HostTexture*>(fromHandle);
    HostTexture* to = static_cast<HostTexture*>(toHandle);
    // (a copy is a use of both ends: a picture that is only ever copied into and shown counted as idle, and the idle rule gave
    // its memory back every two seconds)
    for (HostTexture* end : {from, to})
        if (end) {
            end->TargetUsed = GFrame;
            // (not by Read: that brings a picture scaled as it went back first, a copy of the whole screen)
            if (HostTexture* const stored = end->Owes ? end->Owes : end->Alias)
                stored->TargetUsed = GFrame;
        }
    // the same resolve once more with nothing drawn in between: the texture has this very picture, scaled the same
    if (from && to && from != to && from->Owes == to && !rect && !slice && !toX && !toY && from->OwesScale * scale == 1.f && !from->Held && !to->Held) {
        GPU_TALLY("gpu/copy", "copies of a picture that is there already", 1);
        return;
    }
    if (Tracing())
        vita::Log("T copy %u %ux%u f%u -> %u %ux%u f%u slice %u rect %d filled %d scale %g", from ? unsigned(from->Id) : 0u, from ? unsigned(from->Desc.Width) : 0u, from ? unsigned(from->Desc.Height) : 0u,
                  from ? unsigned(from->Desc.Format) : 0u, to ? unsigned(to->Id) : 0u, to ? unsigned(to->Desc.Width) : 0u, to ? unsigned(to->Desc.Height) : 0u, to ? unsigned(to->Desc.Format) : 0u,
                  unsigned(slice), int(rect != nullptr), from ? int(from->Filled) : 0, double(scale));
    // a resolved depth is the depth target's own memory
    if (from && to && from != to && from->DepthData) {
        GPU_TALLY("gpu/copy", "depth resolves that cost nothing (read in place)", 1);
        if (from->Desc.Width != to->Desc.Width || from->Desc.Height != to->Desc.Height || (rect && (rect[0] != toX || rect[1] != toY))) {
            static int told;
            if (told++ < 8)
                vita::Log("depth %ux%u resolved to another place or size (%ux%u): read as it lies", unsigned(from->Desc.Width), unsigned(from->Desc.Height),
                          unsigned(to->Desc.Width), unsigned(to->Desc.Height));
        }
        // (a clear of the stencil alone goes on waiting: nobody reads that)
        if (from->Held != GL_STENCIL_BUFFER_BIT)
            ShowHeld(from);
        // (what the scene in hand wrote is in memory once it ended. it goes on until a draw reads the depth: decals, lights and most
        // translucent things need no scene of their own. EDAY_DEPTH_ENDS_SCENE=1: it ends here)
        static const bool endsHere = std::getenv("EDAY_DEPTH_ENDS_SCENE") != nullptr;
        if (GBoundDepth == from && in_use_framebuffer == active_write_fb && endsHere)
            dirty_framebuffer = GL_TRUE;
        GDepthOwed = from;
        GSet.Known = false;
        GTexturesAt++;
        to->Alias = from;
        to->Filled = true;
        to->View = from->View;
        return;
    }
    // the one scene frame's picture goes into the one that is shown: drawn whole, the two swap their storage and nothing is
    // copied. (drawn at a part of its size it is made a whole picture below, copied this once and swapped from then on: the
    // one scene frame does without the view's scale)
    // (the scene's picture may lie in its texture already, given there by a swap before the translucent things)
    if (HostTexture* const scene = from && to && from != to && to->Screen && from->Filled && IsScene8(from->Desc.Format) ? Read(from) : nullptr;
        scene && scene != to && scene->Desc.Width == to->Desc.Width && scene->Desc.Height == to->Desc.Height && (!scene->View || (scene->DrawnX == 1.f && scene->DrawnY == 1.f)) &&
        SwapCopy(scene, nullptr, to, 0, 0, 0, 1.f)) {
        static uint32_t swaps;
        if (++swaps % 1800 == 1)
            vita::Log("one scene: the scene's picture reached the shown one by a swap of storage %u times", unsigned(swaps));
        return;
    }
    if (from && to && from != to && to->Screen && !from->Desc.DepthStencil && from->Desc.Width == to->Desc.Width && from->Desc.Height == to->Desc.Height)
        MakeScreen(from);
    if (!from || !to || from == to || !from->Filled || from->Desc.DepthStencil)
        return;
    // screen sized pictures: the drawn top left part of one to the same part of the other
    int32_t viewRect[4];
    // (at the part the source was drawn at: a copy holds the same part)
    const float partX = from->View ? from->DrawnX : GViewX, partY = from->View ? from->DrawnY : GViewY;
    if (from->View && rect) {
        viewRect[0] = ViewPixels(rect[0], partX);
        viewRect[1] = ViewPixels(rect[1], partY);
        viewRect[2] = ViewPixels(rect[2], partX);
        viewRect[3] = ViewPixels(rect[3], partY);
        rect = viewRect;
    }
    if (from->View && !to->View && !to->Screen && !to->Desc.Cube && !to->Desc.Volume && IsViewSize(to->Desc.Width, to->Desc.Height))
        to->View = true;
    if (to->View) {
        toX = ViewPixels(toX, partX);
        toY = ViewPixels(toY, partY);
        to->DrawnX = partX;
        to->DrawnY = partY;
    }
    if (GBordered.count({from->Desc.Width, from->Desc.Height}) && from->TargetMade && !from->Owes)
        BlackenEdge(from);
    if (SwapCopy(from, rect, to, slice, toX, toY, scale)) {
        GPU_TALLY("gpu/copy", "resolves done by swapping storage", 1);
        return;
    }
#ifdef EDAY_CENSUS
    {
        const int64_t pixels = rect ? int64_t(rect[2] - rect[0]) * (rect[3] - rect[1]) : int64_t(from->Desc.Width) * from->Desc.Height;
        GPU_TALLY("gpu/copy", "resolves drawn as a copy", 1);
        GPU_TALLY("gpu/copy", "pixels of them", pixels);
        char name[96];
        std::snprintf(name, sizeof(name), "copy %ux%u f%u to %ux%u f%u%s", unsigned(from->Desc.Width), unsigned(from->Desc.Height), unsigned(from->Desc.Format), unsigned(to->Desc.Width),
                      unsigned(to->Desc.Height), unsigned(to->Desc.Format), scale != 1.f ? " scaled" : "");
        port::census::Add(NamedNode("gpu/copy", name), pixels);
    }
#endif
    // (a source whose picture was swapped away reads it where it is)
    from = Read(from);
    ShowHeld(from);
    // nothing is left of what it covers
    if (from != to && !slice && toX == 0 && toY == 0 && to->Desc.Width == from->Desc.Width && to->Desc.Height == from->Desc.Height && to->Target == GL_TEXTURE_2D && !to->DepthData &&
        (!rect || (rect[0] == 0 && rect[1] == 0 && rect[2] >= int32_t(from->Desc.Width) && rect[3] >= int32_t(from->Desc.Height)))) {
        Settle(to, true);
        DropHeld(to);
    }
    if (UploadLog()) {
        float rows[4][4], add[4];
        const bool whole = (!rect || (rect[0] == 0 && rect[1] == 0 && rect[2] == int32_t(from->Desc.Width) && rect[3] == int32_t(from->Desc.Height))) && toX == 0 && toY == 0;
        const bool swappable = whole && !slice && scale == 1.f && from->Desc.Width == to->Desc.Width && from->Desc.Height == to->Desc.Height &&
                               TargetKind(from->Desc.Format) == TargetKind(to->Desc.Format) && !CopyMap(*from, *to, 1.f, rows, add) && to->Desc.Levels <= 1 &&
                               to->Target == GL_TEXTURE_2D && !to->Desc.Cube && !to->Desc.Volume;
        GCopyCounts[swappable ? 1 : 0]++;
        if (!swappable && GCopyWhy.size() < 4000) {
            char why[96];
            std::snprintf(why, sizeof(why), " %ux%u/%u->%ux%u/%u%s%s", unsigned(from->Desc.Width), unsigned(from->Desc.Height), unsigned(from->Desc.Format),
                          unsigned(to->Desc.Width), unsigned(to->Desc.Height), unsigned(to->Desc.Format), whole ? "" : " part", scale != 1.f ? " scaled" : "");
            if (!whole && rect && GCopyWhy.size() < 600)
                std::snprintf(why + std::strlen(why), sizeof(why) - std::strlen(why), " [%d,%d,%d,%d at %d,%d]", int(rect[0]), int(rect[1]), int(rect[2]), int(rect[3]), int(toX), int(toY));
            GCopyWhy += why;
        }
    }
    HostTexture* into = TargetOf(to, 0, slice);
    if (!into || !BindTarget(into))
        return;
    const int32_t x = rect ? rect[0] : 0, y = rect ? rect[1] : 0;
    int32_t width = rect ? rect[2] - rect[0] : int32_t(from->Desc.Width);
    int32_t height = rect ? rect[3] - rect[1] : int32_t(from->Desc.Height);
    // within the source, and within the level written (as the Mac)
    width = std::min(width, int32_t(from->Desc.Width) - x);
    height = std::min(height, int32_t(from->Desc.Height) - y);
    width = std::min(width, int32_t(into->Desc.Width) - toX);
    height = std::min(height, int32_t(into->Desc.Height) - toY);
    if (width <= 0 || height <= 0)
        return;
    const float place[4] = {float(x) / float(from->Desc.Width), float(y) / float(from->Desc.Height), float(width) / float(from->Desc.Width),
                            float(height) / float(from->Desc.Height)};
    glViewport(toX, toY, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    float rows[4][4], add[4];
    if (CopyMap(*from, *to, scale, rows, add)) {
        static std::vector<uint64_t> told;
        const uint64_t key = uint64_t(from->Desc.Format) << 40 | uint64_t(to->Desc.Format) << 32 | uint32_t(to->Desc.Swizzle[0]) << 24 | uint32_t(to->Desc.Swizzle[1]) << 16 |
                             uint32_t(to->Desc.Swizzle[2]) << 8 | to->Desc.Swizzle[3];
        if (std::find(told.begin(), told.end(), key) == told.end() && told.size() < 32 && (told.push_back(key), true))
            vita::Log("copy mapped: %ux%u f%u -> f%u swizzle %d%d%d%d", unsigned(from->Desc.Width), unsigned(from->Desc.Height), unsigned(from->Desc.Format),
                      unsigned(to->Desc.Format), to->Desc.Swizzle[0], to->Desc.Swizzle[1], to->Desc.Swizzle[2], to->Desc.Swizzle[3]);
        DrawMapped(from, place, rows, add);
    }
    else
        DrawTexture(from, place, scale);
}

// a pause's picture: the shown target's whole picture into a texture of its size, which is read whole at any view scale like
// the shown one. the world is not drawn while it is kept: when the target budget has no run for it, a large target that stood
// idle gives its memory up first (the next draw into that one makes it anew)
void KeepPicture(Texture fromHandle, Texture keptHandle)
{
    HostTexture* const from = static_cast<HostTexture*>(fromHandle);
    HostTexture* const kept = static_cast<HostTexture*>(keptHandle);
    if (!from || !kept || from == kept)
        return;
    MakeScreen(kept);
    if (!kept->Filled && GBudget.Base) {
        const size_t bytes = size_t((kept->Desc.Width + 7) & ~7u) * kept->Desc.Height * TargetTexel(kept->Desc.Format) + BudgetPage;
        size_t largest = 0;
        for (const auto& run : GBudget.Free)
            largest = std::max(largest, run.second);
        if (largest < bytes) {
            DropIdleTarget(bytes);
            FinishAll();
            Collect();
        }
    }
    Resolve(fromHandle, nullptr, keptHandle, 0, 0, 0, 1.f);
    // (a write to the card is not felt here, and a player who leaves from the pause menu loads no other level)
    latewrites::Flush();
}

// what the gpu left in the shadows' depth picture, every 300 frames: a right one is mostly 1 with one body's depths in it. all 1, no 1
// or depths spread over the whole picture is a picture drawn wrong, which no emulator shows
void TellShadowPicture()
{
    static uint32_t next;
    if (int32_t(GFrame - next) < 0)
        return;
    for (const HostTexture* depth : GDepths) {
        if (!depth->DepthData || depth->Desc.Width != 864 || depth->Desc.Height != 864 || GFrame - depth->TargetUsed > 2)
            continue;
        next = GFrame + 300;
        uint32_t covered = 0, looked = 0, odd = 0, left = 864, top = 864, right = 0, bottom = 0;
        float nearest = 2.f, farthest = -1.f;
        const float* const texels = static_cast<const float*>(depth->DepthData);
        for (uint32_t y = 4; y < 864; y += 8)
            for (uint32_t x = 4; x < 864; x += 8) {
                const float d = std::fabs(texels[y * 864 + x]);
                looked++;
                if (!(d <= 1.f)) {
                    odd++;
                } else if (d < 1.f) {
                    covered++;
                    nearest = std::min(nearest, d), farthest = std::max(farthest, d);
                    left = std::min(left, x), right = std::max(right, x), top = std::min(top, y), bottom = std::max(bottom, y);
                }
            }
        vita::Log("shadow picture: %u of %u places covered, %u odd, from %u %u to %u %u, depths %.5f to %.5f, in main memory %d", unsigned(covered), unsigned(looked), unsigned(odd),
                  unsigned(left), unsigned(top), unsigned(right), unsigned(bottom), double(nearest), double(farthest), int(InMain(depth->Lent)));
        return;
    }
}

// a depth texture written into a depth target, through the blit's vertex shader
const char* const DepthPixel = R"(uniform sampler2D t0 : TEXUNIT0;
uniform float4 u_scale;
void main(float2 v_at : TEXCOORD0,
    float out outDepth : DEPTH,
    float4 out outColor : COLOR)
{
    outDepth = saturate(tex2D(t0, v_at).x + u_scale.x);
    outColor = float4(0.0, 0.0, 0.0, 0.0);
}
)";

void WriteDepth(Texture depthHandle, Texture fromHandle, float offset)
{
    GUsedProgram = 0;
    Timed all(6);
    HostTexture* const depth = static_cast<HostTexture*>(depthHandle);
    HostTexture* const from = Read(static_cast<HostTexture*>(fromHandle));
    if (!depth || !from)
        return;
    GSet.Known = false;
    // the texture is this target's own memory: its depth is there, only the stencil is to be 0
    if (from == depth) {
        GPU_TALLY("gpu/copy", "depths restored that were there still", 1);
        // no scene of its own for it: the stencil's clear waits for the next scene that has this depth (EDAY_CONSOLE_SCENES: at once)
        static const bool atOnce = std::getenv("EDAY_CONSOLE_SCENES") != nullptr;
        if (HoldsClears() && !atOnce && (depth->DepthData || depth->Unkept) && !Step()) {
            if (!depth->Held)
                GHeldCount++;
            depth->Held |= GL_STENCIL_BUFFER_BIT;
            depth->HeldStencil = 0;
            GPU_TALLY("gpu/copy", "clears held for the target's next use", 1);
            return;
        }
        if (!BindTargets(nullptr, depth))
            return;
        SceneDepth(true, true);
        SetScissor(nullptr);
        glStencilMask(0xff);
        glClearStencil(0);
        glClear(GL_STENCIL_BUFFER_BIT);
        return;
    }
    if (!from->Filled || from->Target != GL_TEXTURE_2D)
        return;
    static GLuint program;
    static GLint rectAt = -1, scaleAt = -1;
    static int tries;
    if (!program && tries < 3) {
        tries++;
        const GLuint vertex = Compile(GL_CG_VERTEX_SHADER_EXT, BlitVertex, "blit_v");
        const GLuint pixel = Compile(GL_CG_FRAGMENT_SHADER_EXT, DepthPixel, "depth_f");
        if (!vertex || !pixel)
            return;
        program = LinkCorners(vertex, pixel);
        rectAt = PlaceIn(program, "u_rect");
        scaleAt = PlaceIn(program, "u_scale");
    }
    if (!program)
        return;
    ShowHeldToRead(from);
    if (!BindTargets(nullptr, depth))
        return;
    SceneDepth(true, true);
    SetScissor(nullptr);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glDepthMask(GL_TRUE);
    glDepthRangef(0.f, 1.f);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 0, 0xff);
    glStencilOp(GL_ZERO, GL_ZERO, GL_ZERO);
    glStencilMask(0xff);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glViewport(0, 0, static_cast<GLsizei>(depth->Desc.Width), static_cast<GLsizei>(depth->Desc.Height));
    FilterFor(from, false);
    glUseProgram(program);
    // (a depth drawn at a part of its size, into one that is whole: that part)
    const bool part = from->View && !depth->View;
    const float whole[4] = {0.f, 0.f, part ? ViewU(from) : 1.f, part ? ViewV(from) : 1.f};
    glUniform4fv(rectAt, 1, whole);
    glUniform4f(scaleAt, offset, 0.f, 0.f, 0.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, from->Id);
    DrawCorners();
}

uint32_t ShaderTextures(Shader shader) { return static_cast<const HostShader*>(shader)->Textures; }
uint64_t ShaderContent(Shader shader) { return static_cast<const HostShader*>(shader)->Content; }

void ReadTexture(Texture handle, void* data, uint32_t rowBytes)
{
    HostTexture* const texture = Read(static_cast<HostTexture*>(handle));
    if (!texture || !texture->Id || !texture->Filled || !data)
        return;
    ShowHeld(texture);
    FinishAll();
    const SceGxmTexture* const gxm = GxmTextureOf(texture->Target, texture->Id);
    const uint32_t base = sceGxmTextureGetFormat(gxm) & 0x9f000000u;
    const uint8_t* const from = static_cast<const uint8_t*>(sceGxmTextureGetData(gxm));
    if (!from || base != SCE_GXM_TEXTURE_BASE_FORMAT_U8U8U8U8 || TexelBytes(texture->Desc.Format) != 4) {
        static int told;
        if (told++ < 8)
            vita::Log("a %ux%u texture of format %u cannot be read back (gxm format %x)", unsigned(texture->Desc.Width), unsigned(texture->Desc.Height),
                      unsigned(texture->Desc.Format), unsigned(base));
        return;
    }
    const uint32_t stride = ((texture->Desc.Width + 7) & ~7u) * 4, bytes = std::min(rowBytes, texture->Desc.Width * 4);
    for (uint32_t y = 0; y < texture->Desc.Height; y++)
        std::memcpy(static_cast<uint8_t*>(data) + size_t(y) * rowBytes, from + size_t(y) * stride, bytes);
}

#ifdef EDAY_CENSUS
// every 60 frames: what is alive in here, and where it lies
static void CensusMemory()
{
    static uint32_t frames;
    if (frames++ % 60)
        return;
    CENSUS_SCOPE("gpu/memory", "this look at the memory (the census's own)");
    const auto level = [](const char* name, int64_t value) {
        port::census::Node& node = NamedNode("gpu/memory", name);
        port::census::Hold(node, value - node.Live);
    };
    size_t never = 0, idle = 0, loaded = 0, main = 0, single = 0, neverCount = 0;
    size_t neverAge[3] = {}, neverSize[3] = {}, neverOneLevel = 0, neverCube = 0, neverLent = 0;
    for (const HostTexture* texture : GTextures) {
        if (texture->Desc.RenderTarget || !texture->Levels)
            continue;
        loaded++;
        if (!texture->DrawnWindow) {
            never += texture->Bytes;
            neverCount++;
            // how the never drawn ones came: how long ago, how big, how many levels (for paging them out)
            const uint32_t age = GFrame - texture->UploadFrame;
            neverAge[age < 60 ? 0 : age < 600 ? 1 : 2] += texture->Bytes;
            neverSize[texture->TopWidth >= 512 || texture->TopHeight >= 512 ? 0 : texture->TopWidth >= 256 || texture->TopHeight >= 256 ? 1 : 2] += texture->Bytes;
            neverOneLevel += texture->Levels < 2 ? texture->Bytes : 0;
            neverCube += texture->Target == GL_TEXTURE_CUBE_MAP ? texture->Bytes : 0;
            neverLent += texture->Lent ? texture->Bytes : 0;
        } else if (GDrawnWindow - texture->DrawnWindow > 5) {
            idle += texture->Bytes;
        }
        main += InMain(texture->Lent) ? texture->Bytes : 0;
        single += texture->Levels < 2 && texture->Desc.Width >= 128 ? texture->Bytes : 0;
    }
    level("bytes of textures", GTextureBytes);
    level("bytes of textures in main memory", main);
    level("bytes of textures never drawn with", never);
    level("bytes of textures not drawn with for 600 frames", idle);
    level("bytes of textures of one level, 128 wide or more", single);
    level("textures", loaded);
    level("textures never drawn with", neverCount);
    level("bytes never drawn: uploaded under 60 frames ago", neverAge[0]);
    level("bytes never drawn: uploaded 60 to 600 frames ago", neverAge[1]);
    level("bytes never drawn: uploaded over 600 frames ago", neverAge[2]);
    level("bytes never drawn: 512 or more on a side", neverSize[0]);
    level("bytes never drawn: 256 on a side", neverSize[1]);
    level("bytes never drawn: 128 or less", neverSize[2]);
    level("bytes never drawn: one level only", neverOneLevel);
    level("bytes never drawn: cube maps", neverCube);
    level("bytes never drawn: lent out of vitaGL's memory already", neverLent);
    size_t targets = 0, depths = 0, mainTargets = 0, unused = 0;
    for (const HostTexture* target : GTargets) {
        (target->DepthData ? depths : targets) += target->Bytes;
        mainTargets += InMain(target->Lent) ? target->Bytes : 0;
        unused += GFrame - target->TargetUsed > 120 ? target->Bytes : 0;
        char name[96];
        std::snprintf(name, sizeof(name), "target %ux%u f%u in %s memory", unsigned(target->Desc.Width), unsigned(target->Desc.Height), target->DepthData ? 1000u : unsigned(target->Desc.Format),
                      InMain(target->Lent) ? "main" : "video");
        port::census::Add(NamedNode("gpu/memory", name), target->Bytes * 60);
    }
    level("bytes of colour targets", targets);
    level("bytes of depth targets", depths);
    level("bytes of targets in main memory", mainTargets);
    level("bytes of targets not used for 120 frames", unused);
    level("bytes of kept converted vertices", GBufferBytes);
    size_t indices = 0, empty = 0;
    for (const auto& kept : GIndices) {
        indices += kept.second.Buffer ? kept.second.Size : 0;
        empty += !kept.second.Buffer;
    }
    level("bytes of kept index buffers", indices);
    level("index buffer records", GIndices.size());
    level("index buffer records of freed buffers", empty);
    level("converted vertex copies", GVertices.size());
    size_t blocks = 0;
    for (const KeptBlock& block : GKeptBlocks)
        blocks += block.Bytes;
    level("bytes of target blocks kept for the next target", blocks);
    level("programs", GPrograms.size());
    level("framebuffers", GFramebuffers.size());
    level("views of levels and faces", GViews.size());
    level("KB free in video memory, as vitaGL says", vglMemFree(VGL_MEM_VRAM) / 1024);
    level("KB free in vitaGL's main memory", vglMemFree(VGL_MEM_RAM) / 1024);
    level("KB free in its contiguous memory", vglMemFree(VGL_MEM_PHYCONT) / 1024);
}

// the gxm filter's counts and this thread's since the last present
extern "C" uint32_t GGxmFiltered[4][2];
#ifdef EDAY_GXM_STATES
extern "C" uint32_t GGxmStates[2];
#endif
static void CensusPresent()
{
    static uint32_t last[4][2];
    static const char* const names[4][2] = {{"vertex programs set", "vertex programs left out, set already"}, {"fragment programs set", "fragment programs left out, set already"},
                                            {"vertex streams set", "vertex streams left out, set already"}, {"textures set", "textures left out, set already"}};
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 2; k++) {
            const uint32_t now = GGxmFiltered[i][k];
            port::census::Add(NamedNode("gpu/gxm", names[i][k]), now >= last[i][k] ? now - last[i][k] : now);
            last[i][k] = now;
        }
#ifdef EDAY_GXM_STATES
    CENSUS_ADD("gpu/gxm", "states set", GGxmStates[0]);
    CENSUS_ADD("gpu/gxm", "states left out, set already", GGxmStates[1]);
    GGxmStates[0] = GGxmStates[1] = 0;
#endif
    GiveTallies(GGpuTallies);
    CensusMemory();
}
#endif

void Present(Texture handle, uint32_t width, uint32_t height)
{
    GUsedProgram = 0;
    GSet.Known = false;
    Open();
    TellShadowPicture();
    // (showing a picture is a use of it)
    if (HostTexture* const shown = static_cast<HostTexture*>(handle)) {
        shown->TargetUsed = GFrame;
        if (HostTexture* const stored = Read(shown))
            stored->TargetUsed = GFrame;
    }
#ifdef EDAY_CENSUS
    CensusPresent();
#endif
    ReleaseFreedWhenDue();
    WorkAtPresent();
    HostTexture* front = static_cast<HostTexture*>(handle);
    MakeScreen(front);
    // vitaGL opens its scissor mask with a quad at depth 1 that the depth test can fail, so the tests are off and the
    // depth is cleared before anything is drawn
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    SetScissor(nullptr);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthRangef(0.f, 1.f);
    if (front && front->Filled) {
        CENSUS_SCOPE("gpu/present", "held draws of the front shown (ShowHeld)");
        ShowHeld(Read(front));
    }
    CENSUS_SCOPE("gpu/present", "rest of the present (screen drawn, swap, logs)");
    // (the system keyboard is drawn by the swap into a display buffer while it is up)
    const bool dialog = vita::PollTextDialog();
    // the front's own memory for the display (ShowsDirect): a whole screen of plain bytes, in no dev view
    void* direct = nullptr;
    static void* lastDirect;
    static uint32_t againFrames;
    static const bool showsTargets = std::getenv("EDAY_SHOW_TARGETS") != nullptr;
    if (ShowsDirect() && !dialog && !GShown && !showsTargets && front && front->Filled && !front->View) {
        HostTexture* const stored = Read(front);
        if (stored->TargetMade && !stored->Compressed && stored->Desc.Width == uint32_t(ScreenWidth) && stored->Desc.Height == uint32_t(ScreenHeight) &&
            TargetKind(stored->Desc.Format) == 0) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, stored->Id);
            direct = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D))->Data;
            GSet.Known = false;
            if (!direct || (reinterpret_cast<uintptr_t>(direct) & 255) || !DisplayReads(direct)) {
                direct = nullptr;
            } else if (!DisplaySyncs().count(direct)) {
                // (its scenes were begun without an object: copied this time, right from the next on)
                DisplaySyncOf(direct);
                direct = nullptr;
            } else if (direct == lastDirect) {
                // (the display still reads it, or was to: this frame's scenes were drawn over the picture on the screen)
                againFrames++;
                direct = nullptr;
            }
        }
    }
    lastDirect = direct;
    static uint32_t directFrames, copiedFrames;
    (direct ? directFrames : copiedFrames)++;
    if ((directFrames + copiedFrames) % 600 == 0 && ShowsDirect()) {
        vita::Log("shown from the picture's own memory in %u of %u frames, %u copied as the display had the same memory, the display's last answer %x", unsigned(directFrames), unsigned(directFrames + copiedFrames),
                  unsigned(againFrames),
                  unsigned(vgl_display_result));
        directFrames = copiedFrames = againFrames = 0;
    }
    if (!direct) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        GOwnDepth = false;
        // the screen's depth is read by nobody
        if (HoldsClears() && !NoDepthModes())
            vglSetNextSceneDepthMode(GL_FALSE, GL_FALSE);
        glViewport(0, 0, ScreenWidth, ScreenHeight);
        static const float ground = std::getenv("EDAY_SHOW_TARGETS") ? 0.3f : 0.f;
        glClearColor(ground, ground, ground, 1.f);
        glClearDepthf(1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        // dev aid: EDAY_SHOW_TARGETS=n shows every target from frame n on
        static int showFromValue;
        static bool showFromRead;
        if (__builtin_expect(!showFromRead, 0)) {
            showFromValue = std::getenv("EDAY_SHOW_TARGETS") ? std::atoi(std::getenv("EDAY_SHOW_TARGETS")) : -1;
            showFromRead = true;
        }
        const int showFrom = showFromValue;
        static int shown;
        if (showFrom >= 0 && shown++ >= showFrom && !GFramebuffers.empty()) {
            // every distinct colour target in a grid, left to right and down in the log's order
            std::vector<HostTexture*> all;
            for (const auto& entry : GFramebuffers) {
                HostTexture* texture = const_cast<HostTexture*>(entry.first.first);
                if (std::find(all.begin(), all.end(), texture) == all.end())
                    all.push_back(texture);
            }
            std::sort(all.begin(), all.end(), [](const HostTexture* x, const HostTexture* y) {
                return std::make_tuple(y->Desc.Width * y->Desc.Height, y->Id) < std::make_tuple(x->Desc.Width * x->Desc.Height, x->Id);
            });
            // the large depth targets first, with EDAY_SHOW_DEPTHS (each needs a cpu mapped copy a frame)
            static const bool depths = std::getenv("EDAY_SHOW_DEPTHS") != nullptr;
            for (HostTexture* depth : GDepths)
                if (depths && depth->Desc.Width >= 400)
                    all.insert(all.begin(), depth);
            static size_t logged;
            for (size_t i = 0; i < all.size(); i++) {
                if (logged != all.size())
                    vita::Log("cell %u: %ux%u format %u id %u%s", unsigned(i), unsigned(all[i]->Desc.Width), unsigned(all[i]->Desc.Height), unsigned(all[i]->Desc.Format), unsigned(all[i]->Id),
                              all[i] == front ? " (the front)" : "");
                // pages of 48, ten seconds each
                const size_t page = size_t(sceKernelGetProcessTimeWide() / 10000000) % ((all.size() + 47) / 48);
                if (i / 48 != page)
                    continue;
                glViewport(GLint(i % 8) * 120, ScreenHeight - 90 - GLint(i % 48 / 8) * 90, 118, 88);
                const float flipped[4] = {0.f, 1.f, 1.f, -1.f};
                DrawTexture(all[i], flipped, 1.f);
            }
            logged = all.size();
        } else if (GShown) {
            const float whole[4] = {0.f, 1.f, 1.f, -1.f};
            glViewport(0, 0, ScreenWidth, ScreenHeight);
            DrawTexture(GShown, whole, 1.f);
        } else if (front && front->Filled) {
            // the top row first in the texture, the bottom first on the screen (a screen sized one: its drawn top left part)
            const float flipped[4] = {0.f, front->View ? ViewV(front) : 1.f, front->View ? ViewU(front) : 1.f, front->View ? -ViewV(front) : -1.f};
            DrawTexture(Read(front), flipped, 1.f);
        } else {
            glClearColor(0.f, 0.f, 0.f, 1.f);
            glClear(GL_COLOR_BUFFER_BIT);
        }
    }
    // dev aid: EDAY_DUMP_FRAMES=n writes the presented texture every n seconds (vita3k needs surface sync for it)
    static int dumpEveryValue;
    static bool dumpEveryRead;
    if (__builtin_expect(!dumpEveryRead, 0)) {
        dumpEveryValue = std::getenv("EDAY_DUMP_FRAMES") ? std::atoi(std::getenv("EDAY_DUMP_FRAMES")) : 0;
        dumpEveryRead = true;
    }
    const int dumpEvery = dumpEveryValue;
    if (HostTexture* shown = dumpEvery > 0 ? Read(front) : nullptr) {
        static unsigned told;
        const unsigned turn = unsigned(sceKernelGetProcessTimeWide() / 1000000 / dumpEvery);
        if (turn != told && shown->Filled) {
            told = turn;
            FinishAll();
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, shown->Id);
            char path[96];
            std::snprintf(path, sizeof(path), "ux0:data/emergenceday/dump_%u_%ux%u.rgba", turn * dumpEvery, unsigned(shown->Desc.Width), unsigned(shown->Desc.Height));
            if (FILE* file = std::fopen(path, "wb")) {
                const uint8_t* data = static_cast<const uint8_t*>(vglGetTexDataPointer(GL_TEXTURE_2D));
                const size_t bytes = size_t(shown->Desc.Width) * shown->Desc.Height * 4;
                static uint8_t part[16384];
                for (size_t at = 0; data && at < bytes; at += sizeof(part)) {
                    const size_t count = std::min(sizeof(part), bytes - at);
                    std::memcpy(part, data + at, count);
                    std::fwrite(part, 1, count, file);
                }
                std::fclose(file);
            }
        }
    }
    {
        Timed swap(5);
        const unsigned long long start = sceKernelGetProcessTimeWide();
        // the console's present interval (the 360 shows each frame for 2 refreshes: 30 a second); EDAY_NO_VSYNC none
        static const bool noVsync = std::getenv("EDAY_NO_VSYNC") != nullptr;
        // a playing movie keeps its own pace (bink's clock): its frames wait for the next refresh only, so a decode that
        // runs past one 30 a second slot costs 17 ms and not 33
        const bool movie = start - GMovieFrameAt.load(std::memory_order_relaxed) < 100000;
        // a frame that comes later than its slot is shown at the next refresh and nothing waits after it: the wait only holds
        // fast frames to the console's rate, behind a late one it kept the next frame out of the display queue for up to two
        // refreshes more. the picture still changes at a refresh, so nothing tears. EDAY_LATE_WAIT=1: every frame waits
        static const bool lateWaits = std::getenv("EDAY_LATE_WAIT") != nullptr;
        static unsigned long long lastSwap;
        static uint32_t lateFrames, allFrames;
        const bool late = !lateWaits && lastSwap && start - lastSwap > 36000;
        lastSwap = start;
        lateFrames += late;
        if (++allFrames == 1800) {
            port::vita::Log("present: %u of 1800 frames came after their slot and were shown without the wait that follows", static_cast<unsigned>(lateFrames));
            allFrames = lateFrames = 0;
        }
        vsync_interval = noVsync || late ? 0 : movie ? std::min<uint32_t>(1, GPresentInterval.load()) : GPresentInterval.load();
        if (direct)
            vglSwapBuffersFrom(direct, DisplaySyncOf(direct));
        else
            vglSwapBuffers(dialog ? GL_TRUE : GL_FALSE);
        GPresentFence.store(ScenesEnded(), std::memory_order_release);
        const uint32_t swapped = static_cast<uint32_t>(sceKernelGetProcessTimeWide() - start);
        GSwapTime += swapped;
        GSwapTotal += swapped;
    }
    // (vitaGL's own draws ask the patcher too)
    if (vita::TakePatcherRefusals())
        GPatcherRefused = true;
    TrimPrograms();
    CENSUS_FRAME();
    // the next frame's part of the screen sized pictures: all of them, less by the load
    {
        int32_t drawnWidth, drawnHeight;
        port::gfx::ViewScaleSize(960, 544, &drawnWidth, &drawnHeight);
        GViewX = NoView() ? 1.f : float(drawnWidth) / 960.f;
        GViewY = NoView() ? 1.f : float(drawnHeight) / 544.f;
    }
    // dev aid: EDAY_COMPILE_ALL compiles every shader at the first frame, to see which fail
    static int allState = -1;
    if (__builtin_expect(allState < 0, 0))
        allState = (std::getenv("EDAY_COMPILE_ALL") != nullptr) ? 1 : 0;
    const bool all = allState != 0;
    static bool done;
    if (all && !done) {
        done = true;
        unsigned good = 0, bad = 0;
        const std::lock_guard<std::mutex> guard(GShadersLock);
        for (const HostShader* shader : GShaders) {
            if (shader->Hlsl || !shader->Valid)
                continue;
            xenos::CgVariant variant;
            variant.Interpolators = 0x803ff;
            const xenos::CgResult result = xenos::TranslateToCg(shader->Parsed, variant);
            char name[32];
            std::snprintf(name, sizeof(name), "%s%u", shader->Pixel ? "f" : "v", static_cast<unsigned>(shader->Id));
            vita::Log("compiling %s (%u words)", name, static_cast<unsigned>(shader->Parsed.Code.size()));
            const GLuint id = Compile(shader->Pixel ? GL_CG_FRAGMENT_SHADER_EXT : GL_CG_VERTEX_SHADER_EXT, result.Source, name);
            id ? good++ : bad++;
            if (id)
                glDeleteShader(id);
            if ((good + bad) % 50 == 0)
                vita::Log("compiled %u, %u failed", good, bad);
        }
        vita::Log("compiled %u, %u failed: all done", good, bad);
    }
    static uint32_t frames;
    GFrame = frames;
    // frame times between presents: the average and worst of each 120 (and how many took over 33 and 50 ms)
    static unsigned long long lastPresent, sum, worst;
    static uint32_t timed, over33, over50;
    {
        const unsigned long long now = sceKernelGetProcessTimeWide();
        if (lastPresent) {
            const unsigned long long took = now - lastPresent;
            sum += took;
            worst = std::max(worst, took);
            timed++;
            over33 += took > 33400;
            over50 += took > 50100;
        }
        lastPresent = now;
    }
    if (frames % 600 == 300) {
        host::LogThreadTimes();
        // the formats holding the most texture memory ("d" = a block format decoded to 8_8_8_8)
        size_t left[128];
        for (int i = 0; i < 128; i++)
            left[i] = GFormatBytes[i / 2][i & 1];
        char line[400];
        int used = std::snprintf(line, sizeof(line), "texture memory by format:");
        for (int shown = 0; shown < 8 && used < int(sizeof(line)) - 32; shown++) {
            int best = 0;
            for (int i = 1; i < 128; i++)
                if (left[i] > left[best])
                    best = i;
            if (left[best] < 0x10000)
                break;
            used += std::snprintf(line + used, sizeof(line) - used, " f%d%s %u KB", best / 2, (best & 1) ? "d" : "",
                                  static_cast<unsigned>(left[best] / 1024));
            left[best] = 0;
        }
        vita::Log("%s", line);
    }
    if (frames % 120 == 0 && timed) {
        vita::Log("frame times: %.1f ms average (%.1f fps), worst %.1f ms, %u over 33 ms, %u over 50 ms in %u frames", double(sum) / timed / 1000.0,
                  1e6 * timed / double(sum), double(worst) / 1000.0, unsigned(over33), unsigned(over50), unsigned(timed));
        sum = worst = 0;
        timed = over33 = over50 = 0;
    }
    if (frames++ % 120 == 0) {
        CENSUS_SCOPE("gpu/present", "the port's own logs every 120 frames (targets map, strings)");
        vita::LogMemory("running");
#ifdef EDAY_CENSUS
        for (int i = 0; i < 6; i++)
            host::LookAtStacks();
#endif
    LOG_SETTLED("gpu memory: lent to textures %u KB", unsigned(GLentBytes / 1024));
    vita::Log("gpu memory: textures %u KB, targets %u KB, buffers %u KB", static_cast<unsigned>(GTextureBytes / 1024),
                  static_cast<unsigned>(GTargetBytes / 1024), static_cast<unsigned>(GBufferBytes / 1024));
    LogPatcher("now");
        {
            // the tables that grow with play, against vitaGL's fixed ones where there is one
            size_t shaders;
            {
                const std::lock_guard<std::mutex> guard(GShadersLock);
                shaders = GShaders.size();
            }
            vita::Log("tables now: programs %u of 2048, shader objects %u of 4096, vertex forms %u, index records %u, vertex copies %u, framebuffers %u, "
                      "views %u, upload records %u, game shaders %u",
                      unsigned(GPrograms.size()), unsigned(GCompiledObjects.size()), GFormsMade ? unsigned(GFormsMade->size()) : 0u, unsigned(GIndices.size()),
                      unsigned(GVertices.size()), unsigned(GFramebuffers.size()), unsigned(GViews.size()), unsigned(GUploads.size()), unsigned(shaders));
        }
        LogMemoryMap();
        vita::Log("texture memory drawn with: %u KB in 120 frames, %u KB of what is loaded was ever drawn", static_cast<unsigned>(GDrawnBytes / 1024),
                  static_cast<unsigned>(GEverDrawnBytes / 1024));
        {
            // the targets by size and format: how many, their memory, and how much of it was not used for 120 frames
            std::map<std::tuple<uint32_t, uint32_t, uint32_t>, std::array<uint32_t, 3>> kinds;
            size_t idle = 0;
            for (const HostTexture* t : GTargets) {
                auto& kind = kinds[{t->Desc.Width, t->Desc.Height, t->DepthData ? 1000 : t->Desc.Format}];
                kind[0]++;
                kind[1] += static_cast<uint32_t>(t->Bytes / 1024);
                if (GFrame - t->TargetUsed > 120) {
                    kind[2] += static_cast<uint32_t>(t->Bytes / 1024);
                    idle += t->Bytes;
                }
            }
            std::string line;
            for (const auto& kind : kinds)
                if (kind.second[1] >= 256)
                    line += " " + std::to_string(std::get<0>(kind.first)) + "x" + std::to_string(std::get<1>(kind.first)) +
                            (std::get<2>(kind.first) == 1000 ? "d" : "f" + std::to_string(std::get<2>(kind.first))) + ":" + std::to_string(kind.second[0]) +
                            "=" + std::to_string(kind.second[1]) + "/" + std::to_string(kind.second[2]);
            LOG_SETTLED("targets not used for 120 frames: %u KB; size and format: count=KB/unused KB:%s", unsigned(idle / 1024), line.c_str());
        }
        GDrawnBytes = 0;
        GDrawnWindow++;
        LOG_SETTLED("programs so far: %u shaders from the pack, %u from files, %u made ready early; reading %u ms, making %u ms, linking %u ms", unsigned(GProgramTimes.FromPack),
                  unsigned(GProgramTimes.FromFiles), unsigned(GProgramTimes.Warmed), unsigned(GProgramTimes.Read / 1000), unsigned(GProgramTimes.Make / 1000), unsigned(GProgramTimes.Link / 1000));
        {
            static unsigned long long before, skinnedBefore;
            LOG_SETTLED("indices drawn: %u a frame in 120 frames, %u of them with bone weights (skinned by the vertex program)", unsigned((GIndicesDrawn - before) / 120),
                      unsigned((GSkinnedIndices - skinnedBefore) / 120));
            before = GIndicesDrawn;
            skinnedBefore = GSkinnedIndices;
        }
        LOG_SETTLED("present %u (%ux%u): %u draws, %u not drawn, %u programs, %u framebuffers, %u views, %u constant attributes in 120 frames; vitaGL free: cdram %u KB, main %u KB", static_cast<unsigned>(frames),
                  static_cast<unsigned>(width), static_cast<unsigned>(height), static_cast<unsigned>(GDraws), static_cast<unsigned>(GSkipped),
                  static_cast<unsigned>(GPrograms.size()), static_cast<unsigned>(GFramebuffers.size()), static_cast<unsigned>(GViews.size()), static_cast<unsigned>(GConstantAttributes),
                  static_cast<unsigned>(vglMemFree(VGL_MEM_VRAM) / 1024), static_cast<unsigned>(vglMemFree(VGL_MEM_RAM) / 1024));
        LOG_SETTLED("frame memory a frame: vertex constants %u KB (%u copies of all 256), pixel constants %u KB, vertices %u KB in %u draws, indices %u KB",
                  unsigned(GPoolUse.VertexConstants / 120 / 1024), unsigned(GPoolUse.Whole / 120), unsigned(GPoolUse.PixelConstants / 120 / 1024),
                  unsigned(GPoolUse.Vertices / 120 / 1024), unsigned(GPoolUse.Copies / 120), unsigned(GPoolUse.Indices / 120 / 1024));
        GPoolUse = {};
        if (GPreSkinShort | GPreSkinLong)
            vita::Log("cpu skinning in 120 frames: %u kinds of draw took the short form of their vertex shader, %u the long one", unsigned(GPreSkinShort), unsigned(GPreSkinLong));
        GPreSkinShort = GPreSkinLong = 0;
        LOG_SETTLED("vertices not kept in 120 frames: %u in no buffer, %u no room (%u KB kept), %u changed too often, %u no memory", unsigned(GNotKept.NoId), unsigned(GNotKept.NoRoom),
                  unsigned(GBufferBytes / 1024), unsigned(GNotKept.Changed), unsigned(GNotKept.NoMemory));
        GNotKept = {};
        LOG_SETTLED("vertices converted into kept copies since the start: %u KB for their byte order, %u KB outside the game's block, %u KB for their stride; index buffers copied and kept: %u KB",
                  unsigned(GCopiedFor.Order / 1024), unsigned(GCopiedFor.Place / 1024), unsigned(GCopiedFor.Stride / 1024), unsigned(GIndexCopies / 1024));
        // (a picture read at another part than it was drawn at shows a cutout in the top left; the front's own part and the frame's)
        LOG_SETTLED("present: front %ux%u view %d filled %d, part %.3f x %.3f, drawn at %.3f, frame part %.3f; %u reads of pictures drawn at another part in 120 frames",
                  front ? unsigned(front->Desc.Width) : 0u, front ? unsigned(front->Desc.Height) : 0u, front ? int(front->View) : -1, front ? int(front->Filled) : -1,
                  double(front && front->View ? ViewU(front) : 1.f), double(front && front->View ? ViewV(front) : 1.f), double(front ? front->DrawnX : 1.f), double(GViewX),
                  unsigned(GStaleViewReads));
        GStaleViewReads = 0;
        if (GScissorsOffTiles)
            LOG_SETTLED("scissors off the 32 pixel tiles in 120 frames: %u (the console widens them to whole tiles), last %d,%d to %d,%d", unsigned(GScissorsOffTiles),
                      GScissorOffTile[0], GScissorOffTile[1], GScissorOffTile[2], GScissorOffTile[3]);
        GScissorsOffTiles = 0;
        GConstantAttributes = 0;
#ifdef EDAY_TLS_COUNT
        vita::Log("thread_local lookups: %u a frame", GTlsLookups / 120);
        GTlsLookups = 0;
        LogTlsHot();
#endif
        // vitaGL's scenes by depth mode since the last line: neither loaded nor stored, loaded only, stored only, both
        LOG_SETTLED("depth modes in 120 frames: none %u, load %u, store %u, both %u", vgl_depth_mode_scenes[0], vgl_depth_mode_scenes[1], vgl_depth_mode_scenes[2],
                  vgl_depth_mode_scenes[3]);
        std::memset(vgl_depth_mode_scenes, 0, sizeof(vgl_depth_mode_scenes));
    }
    if (GCompileMarked) {
        sceIoRemove(CompilingMark);
        GCompileMarked = false;
    }
    if (GTraceTargets) {
        GTraceTargets = false;
        for (size_t at = 0; at < GTargetTrace.size(); at += 900)
            vita::Log("targets in a frame:%s", GTargetTrace.substr(at, 900).c_str());
        GTargetTrace.clear();
    }
    if (frames % 600 == 599 && !GCopiedBack.empty()) {
        std::string line;
        for (const auto& [name, count] : GCopiedBack)
            if (line.size() < 700)
                line += " | " + name + ": " + std::to_string(count);
        vita::Log("pictures copied back in 600 frames%s", line.c_str());
        GCopiedBack.clear();
    }
    if (UploadLog() && frames % 300 == 299) {
        vita::Log("buffer draws in 300 frames: %u, of them %u repeat the one before but for up to 12 registers (at most %u changed)", unsigned(GBufferDraws),
                  unsigned(GRepeats), unsigned(GRepeatRegisters));
        GBufferDraws = GRepeats = GRepeatRegisters = 0;
        GTraceTargets = true;
        vita::Log("copies in 300 frames: %u swapped, %u given back, %u dropped by a clear; %u others could, %u not:%s", unsigned(GSwapCounts[0]), unsigned(GSwapCounts[1]),
                  unsigned(GSwapCounts[2]), unsigned(GCopyCounts[1]), unsigned(GCopyCounts[0]), GCopyWhy.substr(0, 500).c_str());
        GCopyCounts[0] = GCopyCounts[1] = 0;
        GSwapCounts[0] = GSwapCounts[1] = GSwapCounts[2] = 0;
        GCopyWhy.clear();
    }
#ifdef EDAY_GXM_COUNT
    if (frames % 60 == 0)
        vita::GxmCountReport(60);
#endif
    if (UploadLog() && frames % 300 == 0 && !GUploads.empty()) {
        std::vector<std::pair<uint32_t, uint64_t>> top;
        for (const auto& e : GUploads)
            top.push_back({e.second, e.first});
        std::sort(top.rbegin(), top.rend());
        for (size_t i = 0; i < top.size() && i < 8; i++)
            vita::Log("uploads in 300 frames: %u of %ux%u format %u level %u", unsigned(top[i].first), unsigned(top[i].second >> 40),
                      unsigned(top[i].second >> 24 & 0xffff), unsigned(top[i].second >> 8 & 0xffff), unsigned(top[i].second & 0xff));
        GUploads.clear();
    }
    GDraws = GSkipped = GGaugeDraws = 0;
    GPassLast = GTimeLog ? sceKernelGetProcessTimeWide() : 0;
    static unsigned long long last;
    if (GTimeLog && frames % 60 == 0) {
        for (auto& entry : GPasses) {
            PassTime& p = entry.second;
            if (p.In + p.Before > 60 * 800)
                vita::Log("pass %ux%u format %u%s: %u draws, %u us in them, %u before", unsigned(entry.first >> 32 & 0xffff), unsigned(entry.first >> 16 & 0xffff), unsigned(entry.first & 0xffff),
                          entry.first >> 48 ? "" : " (depth)", unsigned(p.Draws / 60), unsigned(p.In / 60), unsigned(p.Before / 60));
            p = PassTime();
        }
        const unsigned long long now = sceKernelGetProcessTimeWide();
        vita::Log("times a frame: %u us; draws %u (programs %u, targets and state %u, constants %u, textures %u), swap %u, clears and copies %u, visibility %u; hiding %u, forms %u, vertices %u, the draw itself %u", unsigned((now - last) / 60), unsigned(GTimes[0] / 60),
                  unsigned(GTimes[1] / 60), unsigned(GTimes[2] / 60), unsigned(GTimes[3] / 60), unsigned(GTimes[4] / 60),
                  unsigned(GTimes[5] / 60), unsigned(GTimes[6] / 60), unsigned(GTimes[7] / 60),
                  unsigned(GTimes[8] / 60), unsigned(GTimes[9] / 60), unsigned(GTimes[10] / 60), unsigned(GTimes[11] / 60));
        LOG_SETTLED("draws with the last one's state: %u a frame", unsigned(GSameState / 60));
        GSameState = 0;
        last = now;
        std::memset(GTimes, 0, sizeof(GTimes));
    }
}

}

// a level's load nears its end: what it draws with is made ready from now on
void port::gfx::WarmLevel(const char* map)
{
    std::string name;
    for (const char* at = map; *at && *at != '.'; at++)
        name = *at == '/' || *at == '\\' ? "" : name + char(std::tolower(static_cast<unsigned char>(*at)));
    port::gfx::gpu::GLevelShown = false;
    const std::lock_guard<std::mutex> guard(port::gfx::gpu::GWarm.Lock);
    port::gfx::gpu::GWarm.Wanted = name;
}

// a world is on screen (from a load's end until the game quits to the main menu): only then are 3d views scaled
// (VitaSubmit.cpp ViewScaleSize)
std::atomic<bool> GWorldShown{false};

void port::gfx::WarmPackage(const char* package)
{
    std::string name;
    for (; *package; package++)
        name += char(std::tolower(static_cast<unsigned char>(*package)));
    const std::lock_guard<std::mutex> guard(port::gfx::gpu::GWarm.Lock);
    port::gfx::gpu::GWarm.Packages.push_back(std::move(name));
}

void port::gfx::LevelShown()
{
    GWorldShown = true;
    port::gfx::gpu::GLevelShown = true;
}


// the refreshes each frame is shown for
std::atomic<uint32_t> GPresentInterval{1};
std::atomic<uint64_t> GMovieFrameAt{0};
void port::gfx::MovieFrame() { GMovieFrameAt.store(sceKernelGetProcessTimeWide(), std::memory_order_relaxed); }
std::atomic<uint64_t> GKeptPictureAt{0};
void port::gfx::KeptPictureFrame() { GKeptPictureAt.store(sceKernelGetProcessTimeWide(), std::memory_order_relaxed); }
