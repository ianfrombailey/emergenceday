#include <malloc.h>
// the vita's graphics backend on vitaGL, run by the gpu thread (VitaGpu.h). shaders are the console's microcode translated to cg (XenosCg)
// and compiled per pair of shaders; vertex streams are converted to what the gpu reads; targets are drawn top row
// first, as d3d keeps them.
#include "VitaGpu.h"
#include "PortCensus.h"
#include "PortView.h"
#include "VitaPort.h"
#include "XenosCg.h"
#include "VitaNativeCg.h"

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
#include <map>
#include <memory>
#include <set>
#include <mutex>
#include <string>
#include <tuple>
#include <unordered_map>

// the vitaGL clone's memory map hooks (vitaGL.h, emergenceday patch)
extern "C" {
extern void* (*vgl_overflow_alloc)(size_t alignment, size_t size);
extern int (*vgl_foreign_free)(void* ptr);
extern size_t (*vgl_foreign_size)(void* ptr);
}
#include <vector>

void KickWatchdog(); // Launcher, Main.cpp

namespace host {
void NoteThread(const char* name);
void LogThreadTimes();
}

// vitaGL's own
// vitaGL's swap interval (its display callback waits this many refreshes); the present interval below
extern "C" uint32_t vsync_interval;
extern std::atomic<uint32_t> GPresentInterval;
extern std::atomic<uint64_t> GMovieFrameAt;
extern "C" {
extern SceGxmContext* gxm_context;
extern GLboolean dirty_scissor_state, is_rendering_display;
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

namespace host {
bool PhysicalPool(int index, void** base, size_t* size);
void* LendVideoBlock(size_t size);
void* LendSpareBlock(size_t size);
void FreePhysicalBlock(void* block);
bool PhysicalPoolCached(int index);
void ArenaMemory(void** base, size_t* size);
void SetArenaMapped();
bool ArenaWanted();
size_t ArenaLent();
bool NewlibWanted(size_t bytes);
const void* ArenaPiece(size_t* size);
void CheckHeldPieces();
bool NewlibBack();
void* LendStayingBlock(size_t size);
void* OverflowBlock(size_t size, size_t alignment); // the game block's memory for vitaGL when its pools are full (the memory map)
const void* StayingPiece(const void* block);
void* PhysicalBlock(size_t size, size_t alignment);
}

namespace port::gfx::gpu {

// the gpu's scene fence (VitaGxmFilter.cpp): scenes ended so far, and those whose fragments are done
uint32_t ScenesEnded();
uint32_t ScenesDone();
// the scenes ended up to the last present (the writer's UploadTaken waits for the gpu to be done with them)
std::atomic<uint32_t> GPresentFence{0};
// dev aid: EDAY_COPY_PLANES=1 copies the movies' planes into vitaGL's memory as before (ReadInPlace off)
bool InPlaceOn()
{
    static const bool off = std::getenv("EDAY_COPY_PLANES") != nullptr;
    return !off;
}

// all the gpu was given done, before memory it may still use is let go of: vitaGL's copies are a queue of their own, which
// glFinish does not wait for (a late one read freed memory: Third Echelon's first half crashed at each release)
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
void Collect()
{
    static const bool forced = std::getenv("EDAY_COLLECT") != nullptr;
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

// one frame every ten seconds is drawn a pass at a time, each waited for, and logged: what a pass costs the cpu and the gpu (always on:
// the emulator cannot tell)
struct GaugedPass {
    uint32_t Width, Height, Format, Draws;
    bool Depth;
    uint32_t Cpu, Gpu;
};
std::vector<GaugedPass> GGauged;
bool GGauging;
unsigned long long GGaugeStart;
uint32_t GGaugeDraws;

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
// (these four serve the draw gauge too, which every build has)
// the code that set the targets (CensusCaller), as its place from KickWatchdog: scratch/census/callers.py gives the name
const void* GCaller;
unsigned CallerPlace(const void* caller)
{
    return caller ? unsigned((reinterpret_cast<uintptr_t>(caller) & ~1u) - (reinterpret_cast<uintptr_t>(&KickWatchdog) & ~1u)) : 0u;
}
// the vertices or indices of the draw in Prepare
uint32_t GDrawCount;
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
    // the part its picture was last drawn at (GViewX and GViewY then): reads take this part, not this frame's (hardware test 9)
    float DrawnX = 1.f, DrawnY = 1.f;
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
    // what a direct draw gave for it last: good while GTexturesAt is QuickAt and the draw's sampler is the same
    uint32_t QuickAt = 0, QuickSampler = 0;
    SceGxmTexture* QuickTexture = nullptr;
    bool NoColour = false;   // stands for the colour of passes that have none: no memory, its surface is off
    bool TargetMade = false; // its storage was made by MakeTargetStorage (only such storage is swapped)
    // a texture whose levels are read from its file when drawn with (TexturePage): its request number, the small levels
    // that stand in, and the frame a draw last read it
    uint32_t Page = 0, PageDrawn = 0, PageAgain = 0;
    bool PageIn = false, PageAsked = false;
    bool PageUsed = false; // a draw read it since its whole levels went up: those no draw read go first when memory runs short
    uint32_t PageRegistered = 0; // the frame it was registered: a load's own pages go last (a load is one frame or a few)
    GLuint SmallId = 0;
    uint32_t SmallLevels = 0, SmallTopWidth = 0, SmallTopHeight = 0;
    size_t SmallBytes = 0;
    size_t StandInMain = 0; // bytes of its stand-in moved to vitaGL's main memory (MoveStandIn)
    void* Lent = nullptr;    // its levels are in the level geometry's memory or the game heap's (LendTexture)
    void* SmallLent = nullptr; // the same for a page's small levels while its whole ones are in
    uint32_t TopWidth = 0, TopHeight = 0; // the largest level it has
    uint32_t UploadFrame = 0;
    uint32_t Uploads = 0;
    uint32_t NoRoom = 0; // the frame its storage last found no memory: tried again some frames later, not at every draw
    uint32_t NoRoomChanges = 0; // GRoomChanges then: tried again at its next use once pages went up that can give way
    struct RimCopy* Rim = nullptr; // its stand-in with a black rim (RimId)
    bool Restless = false; // written again after it was lent: stays in vitaGL's memory
    size_t LentBytes = 0;  // what it counts for in GLentBytes
    bool LentTarget = false; // what is lent is a target's storage
    uint32_t TargetUsed = 0; // the frame a target was last drawn to or read in
    uint32_t GivenAt = 0;    // a depth: the frame its distances were taken in, plus one (DrawDistances). nothing reads it after that but the pass itself
    uint32_t ReachFrame = 0; // a depth: the frame Reach is of
    uint32_t Reach[2] = {};  // how far right and down that frame's draws into it reached (their viewports), for DrawDistances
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
// a screen sized picture drawn to now holds this frame's part
void StampView(HostTexture* texture)
{
    if (texture && texture->View) {
        texture->DrawnX = GViewX;
        texture->DrawnY = GViewY;
    }
}
// reads of a picture drawn at another part than this frame's (the class of test 9's picture in the top left), logged each 120 frames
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
    bool Lit = false;      // xenos::LitPixel makes it
    uint32_t Name[2] = {}; // its number and flags in the game's table (GShaderName)
    std::string Package;   // its shader package entry ("SM3001.pso"), empty for others
    uint32_t Native = 0;   // the family of the vita's own program for it (VitaNativeCg), 0 none
    std::string Text;      // hlsl as cg
    xenos::ParsedShader Parsed;
    uint64_t Content = 0; // a hash of it, the same in every run (ProgramIndex)
    xenos::CgResult Facts; // a pixel shader's, for any variant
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
    GLint VertexConstants = -1, PixelConstants = -1, Place = -1, Alpha = -1, Scale = -1, Clip = -1;
    GLint BlendScale = -1, BlendAdd = -1; // a constant blend factor done in the shader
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
    uint64_t Bools; // a hash of those it reads
    uint32_t Views; // dynamic resolution: the samplers reading screen sized pictures, bit 31 drawing into one
    bool operator<(const ProgramKey& o) const
    {
        return std::tie(Vertex, Pixel, Flags, Components, Bools, Views) < std::tie(o.Vertex, o.Pixel, o.Flags, o.Components, o.Bools, o.Views);
    }
};

std::map<ProgramKey, Program> GPrograms;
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

bool ListShader(GLenum kind, const std::string& text)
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
    if (sceIoGetstat(done.c_str(), &stat) >= 0)
        return false;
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
std::vector<HostTexture*> GDepths;
HostTexture* GShown;
uint32_t GHeatedLast;
uint32_t GHeated; // draws of the lit pass since its last copy (Heat)
GLuint GHeatTexture, GHeatBuffer;

// how far a draw into a depth reached this frame (its viewport's right and bottom)
void NoteReach(HostTexture* depth, int32_t right, int32_t bottom)
{
    if (depth->ReachFrame != GFrame) {
        depth->ReachFrame = GFrame;
        depth->Reach[0] = depth->Reach[1] = 0;
    }
    depth->Reach[0] = std::max(depth->Reach[0], uint32_t(std::max<int32_t>(right, 0)));
    depth->Reach[1] = std::max(depth->Reach[1], uint32_t(std::max<int32_t>(bottom, 0)));
}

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

// dev aid: EDAY_HEAT=1 shows how often the lit pass draws each pixel (a 16th of white a time), 2 only what blends
int Heat()
{
    static int heat = -1;
    if (__builtin_expect(heat < 0, 0))
        heat = std::getenv("EDAY_HEAT") ? std::atoi(std::getenv("EDAY_HEAT")) : 0;
    return heat;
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

// dev aid for vita3k: EDAY_KEEP_TEXT=1. the market's projected text is drawn into its 512x256 targets for a few frames
// only; vita3k keeps 64 surfaces and writes none back, so the text is lost once they leave its cache. each frame they get a
// draw that writes nothing, which keeps them in. hardware keeps target memory and does not need it.
std::vector<HostTexture*> GKeptText;
bool KeepText()
{
    static int onState = -1;
    if (__builtin_expect(onState < 0, 0))
        onState = (std::getenv("EDAY_KEEP_TEXT") != nullptr) ? 1 : 0;
    const bool on = onState != 0;
    return on;
}
void KeepTextTarget(HostTexture* texture)
{
    if (KeepText() && texture && texture->Desc.Width == 512 && texture->Desc.Height == 256 && !texture->Desc.DepthStencil &&
        std::find(GKeptText.begin(), GKeptText.end(), texture) == GKeptText.end())
        GKeptText.push_back(texture);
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

constexpr char ShaderCache[] = "ux0:data/shader_cache/CLMD00001s";
constexpr char CompilingMark[] = "ux0:data/emergenceday/compiling";
bool GCompileMarked;
bool GCompileWaits; // a shader waits for the memory the compiler takes, until the frame's end (PagesAtPresent)

std::map<GLuint, uint64_t> GCacheNames; // of the shaders compiled in this run (ProgramRecord::Texts)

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
    if (!Step() && ListShader(kind, text))
        return 0;
    // programs that differ in their other shader share this one
    static std::map<std::pair<GLenum, size_t>, GLuint> made;
    GLuint& kept = made[{kind, std::hash<std::string>()(text)}];
    if (kept && !GCompileNow)
        return kept;
    // (the compiler takes it from newlib's heap, and crashes without)
    if (host::NewlibWanted(14 * 1024 * 1024)) {
        GCompileWaits = true;
        return 0;
    }
    const GLuint shader = glCreateShader(kind);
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
    // a crash while vitaGL writes the compiled program into its cache leaves an empty file that breaks every later boot: the a compile was under way (DropEmptyShaders)
    // mark says a compile was under way (DropEmptyShaders); it is set at a frame's first compile and goes at its present
    if (!GCompileMarked) {
        const SceUID mark = sceIoOpen(CompilingMark, SCE_O_WRONLY | SCE_O_CREAT, 0777);
        if (mark >= 0)
            sceIoClose(mark);
        GCompileMarked = true;
    }
    glCompileShader(shader);
    GCacheNames[shader] = vgl_last_shader_hash;
    // (a boot or a load can compile for minutes: the game's watchdog takes five without a frame for a hang and crashes it)
    KickWatchdog();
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

uint64_t ContentOf(const HostShader& shader)
{
    uint64_t hash = Mix(0xcbf29ce484222325ull, shader.Text.data(), shader.Text.size());
    const xenos::ParsedShader& p = shader.Parsed;
    const uint8_t flags[5] = {shader.Pixel, shader.Hlsl, p.ParamGen, p.Corners, p.MemExport};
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

struct ProgramIndex {
    std::unordered_map<uint64_t, ProgramRecord> Programs;
    std::unordered_map<uint64_t, std::array<uint32_t, 8>> Bools; // the bool constants a shader reads, by its content
    SceUID File = -1;
} GIndex;

constexpr uint32_t IndexProgram = 0x47505250, IndexBools = 0x4c4f4f42;

void OpenIndex(const std::string& folder)
{
    const std::string path = folder + "/programs.idx";
    const uint64_t stamp = xenos::TranslatorStamp();
    std::vector<uint32_t> words;
    if (FILE* file = std::fopen(path.c_str(), "rb")) {
        std::fseek(file, 0, SEEK_END);
        words.resize(size_t(std::max(std::ftell(file), 0l)) / 4);
        std::fseek(file, 0, SEEK_SET);
        words.resize(std::fread(words.data(), 4, words.size(), file));
        std::fclose(file);
    }
    const bool good = words.size() >= 2 && std::memcmp(words.data(), &stamp, 8) == 0;
    // a record: its kind, its words, what it is for, and the rest. one cut off at the end is left out, and the file goes on from there
    size_t at = 2;
    while (good && at + 4 <= words.size()) {
        const uint32_t kind = words[at], count = words[at + 1];
        if ((kind != IndexProgram && kind != IndexBools) || count < 4 || at + count > words.size())
            break;
        uint64_t key;
        std::memcpy(&key, &words[at + 2], 8);
        const uint32_t* from = &words[at + 4];
        if (kind == IndexBools && count == 12) {
            std::copy_n(from, 8, GIndex.Bools[key].begin());
        } else if (kind == IndexProgram && count >= 15) {
            ProgramRecord& r = GIndex.Programs[key];
            std::memcpy(r.Texts, from, 16);
            r.VertexCount = from[4], r.PixelCount = from[5], r.Textures = from[6], r.Attributes = from[7], r.Sizes = from[8], r.Interpolators = from[9];
            const uint32_t maps = from[10], vertex = maps & 0xffff, pixel = maps >> 16;
            if (count != 15 + (vertex + pixel + 1) / 2) {
                GIndex.Programs.erase(key);
                break;
            }
            const uint16_t* registers = reinterpret_cast<const uint16_t*>(from + 11);
            r.VertexMap.assign(registers, registers + vertex);
            r.PixelMap.assign(registers + vertex, registers + vertex + pixel);
        }
        at += count;
    }
    sceIoMkdir("ux0:data/shader_cache", 0777);
    sceIoMkdir(folder.c_str(), 0777);
    GIndex.File = sceIoOpen(path.c_str(), SCE_O_WRONLY | SCE_O_CREAT | (good ? 0 : SCE_O_TRUNC), 0777);
    if (GIndex.File >= 0) {
        if (good)
            sceIoLseek(GIndex.File, SceOff(at) * 4, SCE_SEEK_SET);
        else
            sceIoWrite(GIndex.File, &stamp, 8);
    }
    vita::Log("program index: %u programs, %u shaders%s", unsigned(GIndex.Programs.size()), unsigned(GIndex.Bools.size()), good ? "" : " (new: the translator is another)");
}

void AppendIndex(uint32_t kind, uint64_t key, const std::vector<uint32_t>& rest)
{
    if (GIndex.File < 0)
        return;
    std::vector<uint32_t> words = {kind, uint32_t(rest.size() + 4), uint32_t(key), uint32_t(key >> 32)};
    words.insert(words.end(), rest.begin(), rest.end());
    sceIoWrite(GIndex.File, words.data(), SceSize(words.size() * 4));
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

bool ReadPackFile(const std::string& path, std::vector<uint8_t>& data)
{
    for (const ShaderPack::File& file : GPack.Files)
        if (path == file.Path) {
            data.resize(file.Size);
            return sceIoPread(GPack.Handle, data.data(), file.Size, file.Place) == int(file.Size);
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
        if (sceIoPread(GPack.Handle, data.data(), at->Size, at->Place) != int(at->Size))
            return nullptr;
        *size = at->Size;
        return data.data();
    }
    return nullptr;
}

// the compiled shader of a cache name, from the pack or the cache's files; 0 when neither has it
GLuint LoadCompiled(GLenum kind, uint64_t name)
{
    static std::map<std::pair<GLenum, uint64_t>, GLuint> made;
    GLuint& kept = made[{kind, name}];
    if (kept)
        return kept;
    CENSUS_SCOPE("gpu/program", "compiled shaders read from the pack or files and made");
    CENSUS_HOLD("gpu/program", "compiled shader objects (never let go of)", 1);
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
    glShaderBinary(1, &shader, 0, code, GLsizei(size));
    GLint good = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &good);
    GProgramTimes.Read += read - start;
    GProgramTimes.Make += sceKernelGetProcessTimeWide() - read;
    return kept = good ? shader : 0;
}

// --- the shaders a level draws with, made while it loads ---
// the list of each level (the pack's, and what this console found besides, in the cache's folder warm): the names of a vertex and a pixel
// shader for each program
struct WarmList {
    std::mutex Lock;
    std::string Wanted; // by the game thread, as a level's load nears its end
    std::string Level;
    std::set<std::pair<uint64_t, uint64_t>> Known;
    std::vector<std::pair<uint64_t, uint64_t>> Todo;
    size_t Next = 0;
    SceUID File = -1;
} GWarm;

void BeginWarm()
{
    std::string level;
    {
        const std::lock_guard<std::mutex> guard(GWarm.Lock);
        level.swap(GWarm.Wanted);
    }
    if (level.empty())
        return;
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

// for as long as given; all of them once the loading screen is gone
void StepWarm(unsigned microseconds)
{
    BeginWarm();
    const unsigned long long start = sceKernelGetProcessTimeWide();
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
    sceIoWrite(GWarm.File, names, sizeof(names));
}

// the pools the level's vertices are in, which the gpu reads as they are
struct Pool {
    const uint8_t* Base;
    size_t Size;
    bool Cached; // cpu cached: the gpu must not read it where it is
};
std::vector<Pool> GPools;

void CompileList()
{
    const SceUID folder = sceIoDopen(ShaderList);
    if (folder < 0)
        return;
    std::vector<std::string> names;
    SceIoDirent entry = {};
    while (sceIoDread(folder, &entry) > 0) {
        const std::string name = entry.d_name;
        if (name.size() > 3 && name.compare(name.size() - 3, 3, ".cg") == 0)
            names.push_back(name);
        entry = {};
    }
    sceIoDclose(folder);
    GCompileNow = true;
    unsigned done = 0;
    for (const std::string& name : names) {
        const std::string path = std::string(ShaderList) + "/" + name;
        std::string text;
        if (FILE* file = std::fopen(path.c_str(), "rb")) {
            char part[4096];
            for (size_t got; (got = std::fread(part, 1, sizeof(part), file)) > 0;)
                text.append(part, got);
            std::fclose(file);
        }
        sceIoRename(path.c_str(), (path + ".try").c_str());
        const unsigned long long start = sceKernelGetProcessTimeWide();
        const GLuint shader = Compile(name[0] == 'v' ? GL_CG_VERTEX_SHADER_EXT : GL_CG_FRAGMENT_SHADER_EXT, text, name.c_str());
        if (shader) {
            glDeleteShader(shader);
            sceIoRename((path + ".try").c_str(), (path + ".done").c_str());
        }
        vita::Log("listed shader %u of %u: %s %s in %u ms", ++done, static_cast<unsigned>(names.size()), name.c_str(), shader ? "good" : "bad",
                  static_cast<unsigned>((sceKernelGetProcessTimeWide() - start) / 1000));
    }
    GCompileNow = false;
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
    if (write(root + "/programs.idx", index.data(), index.size()))
        write(marker, &GPack.Check, sizeof(GPack.Check));
}

// (below DrawCorners)
void SelfTest();
void ReserveTargetBlocks();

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
    // (vertex programs: one for each program and vertex form of the direct draws; 512 KB ran out in Market on the console, test 12,
    // and every later one failed: 0x805b0023, its draws left out)
    vglSetupShaderPatcher(1536 * 1024, 1536 * 1024, 3584 * 1024);
    // no fast math: the game's shaders count on infinities and zeros
    // the compiler's level: at 2, its default, it crashes on a few shaders (test 9 died in one). dev aid: EDAY_SHARK_OPT=0..4
    const char* const level = std::getenv("EDAY_SHARK_OPT");
    vglSetupRuntimeShaderCompiler(level ? static_cast<shark_opt>(std::atoi(level)) : static_cast<shark_opt>(3), GL_FALSE, GL_FALSE, GL_FALSE);
    DropEmptyShaders();
    TakePackIndex();
    vglSetShaderCachePath(ShaderCache);
    OpenIndex(ShaderCache);
    // a frame's uniforms and copied vertices, a third for each display buffer: Market peaks at about 3.5 MB a frame
    vglSetCircularPoolSize(11 * 1024 * 1024);
    // the main memory vitaGL leaves for render targets and thread stacks (with 12 MB a vita ran out at the title's 35th target); the
    // rest is vitaGL's RAM heap, which Market fills (textures 65 MB and targets 38 MB besides its VRAM). dev aid:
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
    // and no forced collection when a heap is full: it frees memory the gpu may still read (test 2's gpu crash); a failed
    // allocation is logged instead
    vglSetUnsafeAllocations(GL_FALSE);
    const SceUInt64 initStart = sceKernelGetProcessTimeWide();
    vglInitExtended(0, ScreenWidth, ScreenHeight, leave, SCE_GXM_MULTISAMPLE_NONE);
    // (hardware test 2 spent ~150 s in here at the first boot: vitaGL made 512 shader cache folders on the card)
    vita::Log("vitaGL: started in %llu ms", (unsigned long long)((sceKernelGetProcessTimeWide() - initStart) / 1000));
    // dev aid: EDAY_NO_VSYNC shows a frame's real time, which the wait rounds up to whole 60ths
    vglWaitVblankStart(std::getenv("EDAY_NO_VSYNC") ? GL_FALSE : GL_TRUE);
    // packed vertex data goes through one gxm stream instead of one per attribute (patched vitaGL);
    // EDAY_MANY_STREAMS keeps the old way
    vglSetSingleVertexStream(std::getenv("EDAY_MANY_STREAMS") ? GL_FALSE : GL_TRUE);
    vita::Log("vitaGL: command ring at %p, vertex ring at %p, fragment ring at %p", vdm_ring_buffer_addr[0], vertex_ring_buffer_addr[0], fragment_ring_buffer_addr[0]);
    void* poolBase;
    size_t poolSize;
    for (int i = 0; host::PhysicalPool(i, &poolBase, &poolSize); i++) {
        const int result = poolBase ? sceGxmMapMemory(poolBase, poolSize, SCE_GXM_MEMORY_ATTRIB_RW) : -1;
        vita::Log("pool %d: %u KB at %p, mapped %x", i, static_cast<unsigned>(poolSize / 1024), poolBase, static_cast<unsigned>(result));
        if (result >= 0)
            GPools.push_back({static_cast<const uint8_t*>(poolBase), poolSize, host::PhysicalPoolCached(i)});
    }
    host::ArenaMemory(&poolBase, &poolSize);
    if (const int result = poolBase ? sceGxmMapMemory(poolBase, poolSize, SCE_GXM_MEMORY_ATTRIB_RW) : -1; result >= 0)
        host::SetArenaMapped();
    else
        vita::Log("game heap not mapped for the gpu: %x", static_cast<unsigned>(result));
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
    GBlitProgram = glCreateProgram();
    glAttachShader(GBlitProgram, vertex);
    glAttachShader(GBlitProgram, pixel);
    glBindAttribLocation(GBlitProgram, 0, "a_at");
    glLinkProgram(GBlitProgram);
    GBlitRect = glGetUniformLocation(GBlitProgram, "u_rect");
    GBlitScale = glGetUniformLocation(GBlitProgram, "u_scale");
    GScaleProgram = glCreateProgram();
    glAttachShader(GScaleProgram, vertex);
    glAttachShader(GScaleProgram, pixel);
    glBindAttribLocation(GScaleProgram, 0, "a_at");
    glLinkProgram(GScaleProgram);
    GScaleRect = glGetUniformLocation(GScaleProgram, "u_rect");
    GScaleScale = glGetUniformLocation(GScaleProgram, "u_scale");
    GMapProgram = glCreateProgram();
    glAttachShader(GMapProgram, vertex);
    glAttachShader(GMapProgram, map);
    glBindAttribLocation(GMapProgram, 0, "a_at");
    glLinkProgram(GMapProgram);
    GMapRect = glGetUniformLocation(GMapProgram, "u_rect");
    const char* const rows[4] = {"u_r", "u_g", "u_b", "u_a"};
    for (int i = 0; i < 4; i++)
        GMapRows[i] = glGetUniformLocation(GMapProgram, rows[i]);
    GMapAdd = glGetUniformLocation(GMapProgram, "u_add");
    SelfTest();
    ReserveTargetBlocks();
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

// a target whose values go past 1
bool IsFloatTarget(uint32_t format)
{
    switch (format) {
    case 13: case 21: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 36: case 37: case 63: return true;
    default: return false;
    }
}

#ifndef GL_R32F
#define GL_R32F 0x822E
#endif

// format 36 (the 360's 32_FLOAT: the actor shadow maps) is stored as four half floats: the vita refuses a one 32-bit float
// surface (hardware test 2: fragment patching UNSUPPORTED, sceGxmBeginScene INVALID_VALUE; vita3k accepts it). dev aid:
// EDAY_SHADOW_F32=1 makes them one 32-bit float (the clone of vitaGL's F32 surfaces)
bool SingleFloatTarget(uint32_t format)
{
    static const bool single = std::getenv("EDAY_SHADOW_F32") != nullptr;
    return format == 36 && single;
}

// a target's storage: 0 four bytes, 1 four half floats, 2 one 32-bit float (storage is swapped only within a kind)
int TargetKind(uint32_t format)
{
    return SingleFloatTarget(format) ? 2 : IsFloatTarget(format) ? 1 : 0;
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
    *internal = kind == 2 ? GL_R32F : kind ? GL_RGBA16F : GL_RGBA;
    *layout = kind == 2 ? GL_RED : GL_RGBA;
    *type = kind == 2 ? GL_FLOAT : kind ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;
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
    case 3: case 4: case 10: case 15: case 24: case 27: case 30: return 2;
    case 21: case 26: case 29: case 32: case 34: case 37: return 8;
    case 35: case 38: return 16;
    default: return 4;
    }
}

void MakeRoom(size_t bytes);
void WantPage(HostTexture* texture);
void PagesAtPresent();
std::map<uint32_t, HostTexture*> GPages;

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
size_t DropOldPages(size_t bytes, uint32_t age, bool unused = true);
size_t DropForPiece(size_t bytes, uint32_t age, size_t before);
bool PieceDrop();
bool DropTarget(HostTexture* target);
size_t PageBytesIn();  // of the textures with a page that are in
bool GStandInFrame;    // a draw of this frame read a stand-in
uint32_t GTargetWaits; // the frame a target last found no room: textures stay out until it has some
uint32_t GRoomChanges; // counted up when a page is registered: something new may give way, even within a frame (a load is one)
bool PagePressure();
bool RoomForVideo(size_t bytes);
extern size_t GStandInMainBytes; // stand-ins in vitaGL's main memory (MoveStandIn)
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

// the storage of large targets that are gone, for the next ones, when it came from vitaGL's memory: a level's reload asks
// for the same sizes again. what nobody wants goes after a while, or when room is short
struct KeptBlock {
    void* Data;
    size_t Bytes;
    uint32_t Frame;
};
std::vector<KeptBlock> GKeptBlocks;
constexpr size_t KeptLeast = 512 * 1024;

// the memory map (hardware tests 4 to 9: every failure was one pool empty while another had room). video memory: a target
// budget taken at the start while it is in one piece, from which every large target's storage comes, and the rest for
// textures; what vitaGL cannot place in its own pools goes to the game block (gpu mapped, OverflowBlock). the budget is
// from test 9's peak (22.7 MB of targets). dev aids: EDAY_TARGET_BUDGET_MB=n, EDAY_NO_OVERFLOW=1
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
    GBudget.Misses++;
    return nullptr;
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
    host::FreePhysicalBlock(data);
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
    // (none by default: 24 MB taken at the start pushed the vault's textures out of video memory into the game block, which
    // then ran full at the baby save's load and crashed; 12 still did once (Vita3K, chat 45). targets come from video memory
    // as before until the memory map's stage 2 gives the game block room)
    const char* mb = std::getenv("EDAY_TARGET_BUDGET_MB");
    const size_t size = size_t(mb ? std::atoi(mb) : 0) * 1024 * 1024;
    if (size)
        GBudget.Base = static_cast<uint8_t*>(vglAlloc(static_cast<uint32_t>(size), VGL_MEM_VRAM));
    if (GBudget.Base) {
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
        vita::Log("no memory for a %ux%u target: not drawn into (textures %u KB of them %u KB lent and %u KB pages, targets %u KB, buffers %u KB)", static_cast<unsigned>(texture->Desc.Width),
                  static_cast<unsigned>(texture->Desc.Height), unsigned(GTextureBytes / 1024), unsigned(GLentBytes / 1024), unsigned(PageBytesIn() / 1024), unsigned(GTargetBytes / 1024),
                  unsigned(GBufferBytes / 1024));
    static uint32_t probed;
    if (GFrame - probed > 120) {
        probed = GFrame;
        size_t largest = 0;
        const size_t large = Probe(0x100000, ~size_t(0), &largest), small = Probe(0x4000, ~size_t(0));
        vita::Log("no target: vitaGL has %u KB in pieces of 1 MB and up (largest %u KB), %u KB in all of 16 KB and up; it counts %u KB", unsigned(large / 1024), unsigned(largest / 1024),
                  unsigned(small / 1024), unsigned(VideoFree() / 1024));
    }
    // what holds the memory, once: the textures that are not read from their files, by size and format
    static bool listed;
    if (!listed) {
        listed = true;
        std::map<std::array<uint32_t, 5>, std::array<size_t, 2>> kinds;
        size_t small = 0;
        for (const HostTexture* t : GTextures) {
            if (!t->Bytes || t->TargetMade || t->DepthData)
                continue;
            if (t->Page) {
                small += t->PageIn ? t->SmallBytes : t->Bytes;
                continue;
            }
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
        vita::Log("small levels of textures read from files: %u KB; the other textures, size f format l levels: count=KB:", unsigned(small / 1024));
        vita::Log(" %s", text.c_str());
    }
    // free memory in pieces too small for it: once in a while every texture read from its file steps aside, and is read again after
    static uint32_t tries, cleared;
    tries = GTargetWaits && GFrame - GTargetWaits < 30 ? tries + 1 : 1;
    if (tries > 4 && (!cleared || GFrame - cleared > 600)) {
        cleared = GFrame;
        const size_t room = size_t((texture->Desc.Width + 7) & ~7u) * texture->Desc.Height * TargetTexel(texture->Desc.Format);
        const size_t freed = DropForPiece(room, 0, ~size_t(0) / 2);
        FinishAll();
        Collect();
        size_t largest = 0;
        Probe(0x40000, ~size_t(0), &largest);
        vita::Log("a target waits: %u KB of textures stepped aside, the largest piece is %u KB now", unsigned(freed / 1024), unsigned(largest / 1024));
    }
    texture->NoRoom = GTargetWaits = GFrame;
    texture->NoRoomChanges = GRoomChanges;
}

// whether video memory has room for a block and some more beside it, for shaders and vertices
bool VideoHolds(size_t bytes)
{
    void* const block = vglAlloc(static_cast<uint32_t>(bytes + 3 * 1024 * 1024), VGL_MEM_VRAM);
    if (block)
        vglFree(block);
    return block != nullptr;
}

// video memory made free for a large target: textures move out of it, or step aside until they are read again
bool EmptyVideo(size_t bytes)
{
    for (int step = 0; step < 2; step++) {
        if (step)
            DropForPiece(bytes, 0, bytes + 8 * 1024 * 1024);
        else
            LendTextures(bytes + 8 * 1024 * 1024, 0);
        FinishAll();
        Collect();
        if (VideoHolds(bytes))
            return true;
        // (a piece made for it: the reserve beside it need not be in the same piece)
        if (step && PieceDrop())
            if (void* block = vglAlloc(static_cast<uint32_t>(bytes), VGL_MEM_VRAM)) {
                const bool rest = Probe(0x10000, 3 * 1024 * 1024) >= 3 * 1024 * 1024;
                vglFree(block);
                if (rest)
                    return true;
            }
    }
    vita::Log("no video memory for a target of %u KB", unsigned(bytes / 1024));
    return false;
}

// the storage of a texture the gpu draws into
void MakeTargetStorage(HostTexture* texture)
{
    texture->TargetUsed = GFrame;
    if (texture->Filled || (texture->NoRoom && GFrame - texture->NoRoom < 8 && (texture->NoRoomChanges == GRoomChanges || !PagePressure())))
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
    void* idle = kept ? kept : !texture->NoColour && room >= 1024 * 1024 ? host::LendVideoBlock(room) : nullptr;
    if (!texture->NoColour && !idle) {
        MakeRoom(room);
        idle = SpareTarget(room);
        // the last of vitaGL's memory is for what cannot do without: shaders, vertices (a null one crashed)
        if (!idle && room >= 512 * 1024 && Probe(0x10000, room + 1024 * 1024) < room + 1024 * 1024) {
            LendTextures(~size_t(0), 0);
            DropForPiece(room, 1, ~size_t(0) / 2);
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
        DropForPiece(room, 1, ~size_t(0) / 2);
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
    // vitaGL hands out recycled memory: a new target starts at zero, as on the mac (fallout's eye adaptation reads its 1x1
    // targets back each frame, and a nan from old memory stays for good)
    if (!idle && !texture->NoColour)
        sceDmacMemset(HeadOf(vglGetGxmTexture(GL_TEXTURE_2D))->Data, 0, room);
    texture->Filled = true;
    texture->TargetMade = true;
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
    static uint32_t* row;
    constexpr size_t RowBytes = 64 * 1024;
    if (!row) {
        row = static_cast<uint32_t*>(memalign(64, RowBytes));
        std::fill_n(row, RowBytes / 4, 0xbf800000u);
    }
    for (size_t at = 0; at < texels * 4; at += RowBytes)
        sceDmacMemcpy(static_cast<uint8_t*>(depth) + at, row, std::min(RowBytes, texels * 4 - at));
    sceDmacMemset(stencil, 0, texels);
}

// the memory and surface of a depth target
bool MakeDepth(HostTexture* depth)
{
    depth->TargetUsed = GFrame;
    if (depth->DepthData || depth->Unkept)
        return true;
    // the menus' movies are drawn into a square this large in one pass, and nothing reads its depth: 5 MB written and read for nothing
    if (depth->Desc.Width == 1024 && depth->Desc.Height == 1024) {
        MakeUnkeptDepth(depth);
        return true;
    }
    const uint32_t width = (depth->Desc.Width + 31) & ~31u, height = (depth->Desc.Height + 31) & ~31u;
    CENSUS_SCOPE("gpu/memory", "depth targets made");
    // memory the gpu sees (vglMemalign's is not)
    const auto take = [](size_t bytes) {
        void* memory = TakeKeptBlock(bytes + 15);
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
    const bool fast = VideoHolds(size_t(width) * height * 5 + 30);
    depth->Lent = LendDepth() && !fast ? host::LendVideoBlock(size_t(width) * height * 5 + 15) : nullptr;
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
    if (!dataBlock && RoomForVideo(size_t(width) * height * 5)) {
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

// dev aid: EDAY_NO_HOLD clears at once, loads and stores the depth of every scene that has one, as before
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

// what the scene in hand does with the depth of its own that its targets have: not loaded until something tests it, not stored until
// something writes it. a draw that needs more begins the scene again, and those targets load and store from the start for a while
struct DepthUse {
    uint32_t LoadUntil = 0, StoreUntil = 0;
};
std::map<const void*, DepthUse> GDepthUses;
bool GOwnDepth, GDepthLoaded, GDepthStored;
const void* GDepthScene; // the framebuffer whose scene began with the two above, null for one begun in another way

// the targets bound last, and the framebuffer they were bound with
const HostTexture *GBoundColour, *GBoundDepth;
const void* GBoundScene;

void SceneDepth(bool tests, bool writes)
{
    if (!GOwnDepth)
        return;
    // (what is still written to a depth whose distances are taken matters within the scene only: loaded, not stored)
    if (writes && GBoundDepth->GivenAt == GFrame + 1) {
        GPU_TALLY("gpu/scene", "depth writes that need no store: its distances are taken", in_use_framebuffer != active_write_fb);
        tests = true;
        writes = false;
    }
    if (in_use_framebuffer != active_write_fb) {
        const DepthUse& use = GDepthUses[active_write_fb];
        GDepthStored = writes || (GFrame < use.StoreUntil && GBoundDepth->GivenAt != GFrame + 1);
        GDepthLoaded = tests || GDepthStored || GFrame < use.LoadUntil;
        vglSetNextSceneDepthMode(GDepthLoaded ? GL_TRUE : GL_FALSE, GDepthStored ? GL_TRUE : GL_FALSE);
        GDepthScene = active_write_fb;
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
    GBoundColour = colour;
    GBoundDepth = depth;
    GBoundScene = active_write_fb;
    if (ownDepth && depth->Held)
        depth->GivenAt = 0;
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
        if (gpu::GCoversTarget) {
            GPU_TALLY("gpu/copy", "pictures not copied back: the draw covers them", 1);
            return;
        }
        GSwapCounts[1]++;
        CENSUS_SCOPE("gpu/copy", "pictures copied back after a swapped resolve");
        GPU_TALLY("gpu/copy", "pixels copied back so", size_t(colour->Desc.Width) * colour->Desc.Height);
#ifdef EDAY_CENSUS
        port::census::Add(NamedNode("gpu/copy", "copied back: " + std::to_string(colour->Desc.Width) + "x" + std::to_string(colour->Desc.Height) + " f" + std::to_string(colour->Desc.Format)), 1);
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

// (the draw gauge is in every build: the hardware log names the costly draws; EDAY_CENSUS adds the callers and the pixels)
// every second gauged frame goes a few draws at a time (those of one pixel shader, eight at most), GroupsAFrame such groups a frame: what
// each costs the gpu, and the pixels that pass their depth test (a gxm visibility test). each group's gpu time holds ~0.8-1.3 ms of
// the wait itself (scene ended, stored and loaded again: test 14)
struct GaugedGroup {
    uint32_t Index = 0, Width = 0, Height = 0, Format = 0, Draws = 0, Indices = 0, Cpu = 0, Gpu = 0;
    int Pixels = -1;
    const void* Caller = nullptr;
    std::string What;
};
std::vector<GaugedGroup> GGroups;
bool GGaugingDraws, GGroupOpen, GGroupFresh;
uint32_t GGroupFirst, GGroupIndex, GGroupDraws;
// (a menu frame is ~160 groups: one gauged frame shows all of it, Market in three)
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
        group.Caller = GCaller;
        char text[320];
        std::snprintf(text, sizeof(text), "v%u f%u (%s %s%s) blend %d %u/%u z %d func %u write %d test %d mask %x stencil %d scissor %d %d,%d,%d,%d cull %u textures",
                      vertex ? unsigned(vertex->Id) : 0u, pixel ? unsigned(pixel->Id) : 0u, vertex ? vertex->Package.c_str() : "", pixel ? pixel->Package.c_str() : "",
                      pixel && pixel->Native ? " native" : "", int(r.AlphaBlend), unsigned(r.SrcBlend), unsigned(r.DestBlend), int(r.ZEnable), unsigned(r.ZFunc), int(r.ZWrite),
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
        vita::Log("gauged draws %u: %ux%u f%u @%08x: %u draws %u indices, cpu %.2f gpu %.2f ms, pixels %d; %s", unsigned(g.Index), unsigned(g.Width), unsigned(g.Height), unsigned(g.Format),
                  CallerPlace(g.Caller), unsigned(g.Draws), unsigned(g.Indices), g.Cpu / 1000., g.Gpu / 1000., g.Pixels, g.What.c_str());
    vita::Log("gauged draws: groups %u to %u of %u in the frame", unsigned(GGroupFirst), unsigned(GGroupFirst + GGroups.size()), unsigned(GGroupIndex + 1));
    GGroupFirst = GGroupIndex + 1 > GGroupFirst + GroupsAFrame ? GGroupFirst + GroupsAFrame : 0;
    GGroups.clear();
    GGroupIndex = GGroupDraws = 0;
}

#ifdef EDAY_CENSUS
// what comes next is another pass: counted by its target and the code that asked for it
void NotePass(const HostTexture* colour, const HostTexture* depth)
{
    const HostTexture* const of = colour ? colour : depth;
    if (!of)
        return;
    static const void *lastColour, *lastDepth;
    static std::map<std::tuple<uint32_t, uint32_t, uint32_t, bool, const void*>, CensusPass> passes;
    CensusPass& pass = passes[{of->Desc.Width, of->Desc.Height, colour ? colour->Desc.Format : 1000, depth != nullptr, GCaller}];
    if (!pass.Draws) {
        char name[96];
        std::snprintf(name, sizeof(name), "%ux%u f%u%s @%08x", unsigned(of->Desc.Width), unsigned(of->Desc.Height), colour ? unsigned(colour->Desc.Format) : 1000u, depth ? "+depth" : "",
                      CallerPlace(GCaller));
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
    }
    GGauged.push_back({of ? of->Desc.Width : 0, of ? of->Desc.Height : 0, colour ? colour->Desc.Format : 1000, 0, depth != nullptr, 0, 0});
    GGaugeDraws = GDraws;
    GGaugeStart = sceKernelGetProcessTimeWide();
}

// at a present: the gauged frame's passes logged, or the next one begun when it is time
void GaugeFrame()
{
    static unsigned long long next = 10000000;
    {
    static uint32_t gauged;
    if (GGauging && GGaugingDraws) {
        EndGroups();
        GGauging = GGaugingDraws = false;
        next = sceKernelGetProcessTimeWide() + 10000000;
        return;
    }
    GGaugingDraws = !GGauging && sceKernelGetProcessTimeWide() > next && ++gauged % 2 == 0;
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
            char text[96];
            std::snprintf(text, sizeof(text), " | %ux%u f%u%s %u draws %.1f+%.1f", unsigned(p.Width), unsigned(p.Height), unsigned(p.Format), p.Depth ? "d" : "", unsigned(p.Draws), p.Cpu / 1000., p.Gpu / 1000.);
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
        next = sceKernelGetProcessTimeWide() + 10000000;
    } else if (sceKernelGetProcessTimeWide() > next) {
        CENSUS_ADD("gpu", "frames gauged: each pass waited for (always on, every 10 s)", 1);
        glFinish();
        GGauging = true;
        GGaugeDraws = GDraws;
        GGaugeStart = sceKernelGetProcessTimeWide();
    }
}

bool BindTargets(HostTexture* colour, HostTexture* depth)
{
    if (GGauging)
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
    // (storage the cpu made is a target's from here on, so that a whole copy into it can be a swap: the menus' text, copied each frame)
    if (!colour->TargetMade && !colour->Page && !colour->Compressed && !colour->Lent && colour->Levels <= 1 && colour->Desc.Width == 1024 && colour->Desc.Height == 1024)
        colour->TargetMade = true;
    CENSUS_SCOPE("gpu/target", "framebuffers made");
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    if ((!ownDepth || depth->Unkept) && !NoDepthModes())
        vglSetNextSceneDepthMode(GL_FALSE, GL_FALSE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour->Id, 0);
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

// what a draw reads for a texture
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

// bink's own shaders, the only hlsl the game has, in this backend's terms (the movies are drawn in pixels)
std::string BinkCg(bool pixel, const char* text)
{
    if (!pixel)
        return "uniform float4 u_place;\nvoid main(float4 a13, float4 a0, float4 out o0 : TEXCOORD0, float4 out position : POSITION)\n"
               "{ o0 = a0; position = float4(a13.x * u_place.z - 1.0, (1.0 - a13.y * u_place.w) * u_place.y, 0.0, 1.0); }\n";
    // fallout's hlsl (MoviePlayer.cpp): each plane's x, the colour rows in c0..c2, c3.x the constant term and c3.w the
    // alpha (hardware test 3: an older form read the planes' a, which these formats give as 1, and took c0 for a colour
    // scale: one yellow)
    const bool alpha = std::strstr(text, "tex3") != nullptr;
    std::string out = "#define c pixelConstants\nuniform float4 c[4];\nuniform sampler2D t0 : TEXUNIT0;\nuniform sampler2D t1 : TEXUNIT1;\n"
                      "uniform sampler2D t2 : TEXUNIT2;\n";
    if (alpha)
        out += "uniform sampler2D t3 : TEXUNIT3;\n";
    out += "float4 main(float4 v0 : TEXCOORD0) : COLOR\n{\n"
           "    float2 at = v0.xy;\n"
           "    float4 k = float4(tex2D(t0, at).x, tex2D(t1, at).x, tex2D(t2, at).x, c[3].x);\n";
    out += alpha ? "    float alpha = tex2D(t3, at).x * c[3].w;\n" : "    float alpha = c[3].w;\n";
    return out + "    return float4(dot(c[0], k), dot(c[1], k), dot(c[2], k), alpha);\n}\n";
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

// a lit material's solid surface, which the game draws without writing alpha: its shader writes the alpha that is there
bool WritesWholeMask(const DrawState& state)
{
    const HostShader* pixel = static_cast<const HostShader*>(state.PixelShader);
    // (lit shaders, and translated ones drawn opaque into the lit picture: under the solids its alpha is the clear's 0)
    return pixel && state.State.ColorWrite[0] == 7 && !state.State.AlphaBlend &&
           (pixel->Lit || (state.Targets[0] && static_cast<const HostTexture*>(state.Targets[0])->Desc.Format == 63 && state.DepthTarget));
}

Program* ProgramForFullOne(const DrawState& state)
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
    variant.ClipPlanes = variant.ScreenSpace ? 0u : state.State.ClipEnable & 0x3f;
    for (uint32_t i = 0; i < 16; i++)
        if (const HostTexture* bound = static_cast<const HostTexture*>(state.Textures[i]); bound && bound->View)
            variant.ViewSamplers |= 1u << i;
    if (const HostTexture* drawn = static_cast<const HostTexture*>(state.Targets[0] ? state.Targets[0] : state.DepthTarget); drawn && drawn->View)
        variant.ViewTarget = true;
    const uint32_t views = variant.ViewSamplers | (variant.ViewTarget ? 1u << 31 : 0u);
    variant.BlendConstant = state.State.AlphaBlend && state.PixelShader && BlendFor(state).Shader;
    for (uint32_t i = 0; !vertex->Hlsl && state.Layout && i < state.Layout->Count; i++) {
        const VertexElement& element = state.Layout->Elements[i];
        const uint32_t format = element.Type & 0x3f;
        const uint64_t given = format == 0x24 ? 1 : format == 0x25 || format == 0x19 || format == 0x1f ? 2 : format == 0x39 ? 3 : 0;
        const uint32_t slot = xenos::SemanticSlot(element.Usage, element.UsageIndex);
        if (slot < xenos::SemanticSlots && !(variant.Components >> (slot * 2) & 3))
            variant.Components |= given << (slot * 2);
    }
    if (!vertex->Hlsl && vertex->Parsed.Corners) {
        variant.SpriteKind = std::clamp(int(state.VertexConstants[51 * 4]), 0, 15);
        variant.SpriteTurn = std::clamp(int(state.VertexConstants[100 * 4 + 3]), 0, 7);
    }
    variant.OpaqueAlpha = WritesWholeMask(state);
    // (the clip planes in the bits left: 6, 7, 12, 13, 22, 23)
    const uint32_t clipBits = (variant.ClipPlanes & 3u) << 6 | (variant.ClipPlanes >> 2 & 3u) << 12 | (variant.ClipPlanes >> 4 & 3u) << 22;
    const uint32_t flags = clipBits | (variant.OpaqueAlpha ? 32u : 0u) | (variant.SpriteKind >= 0 ? 0x80u | uint32_t(variant.SpriteKind) | uint32_t(variant.SpriteTurn) << 4 : 0u) << 24 | (variant.BlendConstant ? 1u << 14 : 0u) | variant.AlphaFunc | (variant.ColorScale ? 8u : 0u) | (variant.ScreenSpace ? 16u : 0u) | (uint32_t(variant.ColorMax) & 0x3f) << 16 | (Step() >= 3 && Step() < 9 ? uint32_t(std::max(Step(), 4)) << 8 : 0u);
    uint32_t boolValues[8];
    for (uint32_t i = 0; i < 8; i++)
        boolValues[i] = state.BoolConstants[i] & ~BoolsOff(i);
    // the last draw's program when its key would be the same (the shaders' BoolsRead are known once they were drawn with)
    static struct {
        const HostShader* Vertex = nullptr;
        const HostShader* Pixel = nullptr;
        uint32_t Flags = 0;
        uint64_t Components = 0;
        uint32_t Bools[8] = {};
        uint32_t Native = 0;
        Program* Found = nullptr;
    } last;
    static const bool nativeOffLast = std::getenv("EDAY_NO_NATIVE") != nullptr;
    const uint32_t nativeLast = pixel->Native && !nativeOffLast && state.PixelShader && state.PixelConstants ? native::Key(pixel->Native, state.PixelConstants) : 0u;
    if (last.Found && vertex == last.Vertex && pixel == last.Pixel && flags == last.Flags && variant.Components == last.Components && nativeLast == last.Native) {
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
    // the vita's own program where it has one: its key (light counts, alpha test) is part of the program's
    static const bool nativeOff = std::getenv("EDAY_NO_NATIVE") != nullptr;
    const uint32_t nativeKey = pixel->Native && !nativeOff && state.PixelShader && state.PixelConstants ? native::Key(pixel->Native, state.PixelConstants) : 0u;
    if (nativeKey)
        boolHash = (boolHash ^ (native::Stamp() << 8 | nativeKey)) * 0x100000001b3ull;
    const ProgramKey key = {vertex, pixel, flags, variant.Components, boolHash, views};
    auto found = GPrograms.find(key);
    if (found != GPrograms.end()) {
        last.Vertex = vertex;
        last.Pixel = pixel;
        last.Flags = flags;
        last.Components = variant.Components;
        last.Native = nativeLast;
        for (uint32_t i = 0; i < 8; i++)
            last.Bools[i] = boolValues[i] & ReadMask(vertex, pixel, i);
        last.Found = &found->second;
        return found->second.Id ? &found->second : nullptr;
    }
    Program& program = GPrograms[key];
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
    inputs = Mix(inputs, &boolHash, 8);
    inputs = Mix(inputs, &views, 4);
    const uint8_t drawn = state.PixelShader != nullptr;
    inputs = Mix(inputs, &drawn, 1);
    static const bool indexed = !std::getenv("EDAY_SHADER_LIST") && !std::getenv("EDAY_STEPS") && !std::getenv("EDAY_NO_INDEX") && !Heat();
    if (const auto kept = GIndex.Programs.find(inputs); indexed && kept != GIndex.Programs.end()) {
        const ProgramRecord& record = kept->second;
        vertexObject = LoadCompiled(GL_CG_VERTEX_SHADER_EXT, record.Texts[0]);
        pixelObject = vertexObject ? LoadCompiled(GL_CG_FRAGMENT_SHADER_EXT, record.Texts[1]) : 0;
        if (pixelObject) {
            program.VertexCount = record.VertexCount;
            program.PixelCount = record.PixelCount;
            program.VertexMap = record.VertexMap;
            program.PixelMap = record.PixelMap;
            // (kept after the vertex shader's own, from 0x8000 on)
            const auto lent = std::find_if(program.VertexMap.begin(), program.VertexMap.end(), [](uint16_t reg) { return reg >= 0x8000; });
            for (auto at = lent; at != program.VertexMap.end(); ++at)
                program.LentMap.push_back(uint16_t(*at & 0x7fff));
            program.VertexMap.erase(lent, program.VertexMap.end());
            program.Textures = record.Textures;
            attributes = record.Attributes;
            sizes = record.Sizes;
            interpolators = record.Interpolators;
            NoteWarm(record.Texts[0], record.Texts[1]);
        }
    }
    const bool known = pixelObject != 0;
    if (!known) {
        std::string vertexText, pixelText;
        std::vector<xenos::CgLink> links;
        if (pixel->Hlsl) {
            pixelText = pixel->Text;
            // (bink's: four rows of constants)
            program.PixelCount = state.PixelShader ? 4 : 0;
            program.Textures = state.PixelShader ? 0xf : 0;
            interpolators = state.PixelShader ? 1 : 0;
        } else if (native::Program made; nativeKey && native::PixelProgram(pixel->Native, nativeKey, variant, &made)) {
            // dev aid for the package (a console compiles nothing): EDAY_NATIVE_ALL=1 compiles the program of every key of
            // this draw's family and parts, so that the tour's shader cache holds them all
            static const bool all = std::getenv("EDAY_NATIVE_ALL") != nullptr;
            if (all)
                for (const uint32_t other : native::AllKeys(pixel->Native))
                    if (native::Program more; other != nativeKey && native::PixelProgram(pixel->Native, other, variant, &more)) {
                        char name[32];
                        std::snprintf(name, sizeof(name), "f%u_%x", static_cast<unsigned>(pixel->Id), static_cast<unsigned>(other));
                        Compile(GL_CG_FRAGMENT_SHADER_EXT, more.Source, name);
                    }
            pixelText = std::move(made.Source);
            program.PixelCount = uint32_t(made.ConstantMap.size());
            program.PixelMap = std::move(made.ConstantMap);
            program.Textures = made.Textures;
            interpolators = made.Interpolators;
        } else {
            CENSUS_SCOPE("gpu/program", "pixel shaders translated to cg text");
            xenos::CgResult result = xenos::TranslateToCg(pixel->Parsed, variant);
            pixelText = result.Source;
            // (the short ones are the depth pass's, which the rest is tested against)
            if (Heat() && Heat() < 3 && state.PixelShader && pixelText.size() > 4500)
                pixelText = "void main(out float4 color : COLOR) { color = float4(0.0625, 0.0625, 0.0625, 1.0); }\n";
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
        if (vertex->Hlsl) {
            vertexText = vertex->Text;
            attributes = 1u << 13 | 1u;
        } else {
            variant.Interpolators = interpolators;
            variant.Links = &links;
            variant.Borrowed = &program.LentMap;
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
        vertexObject = Compile(GL_CG_VERTEX_SHADER_EXT, vertexText, name);
        std::snprintf(name, sizeof(name), "f%u", static_cast<unsigned>(pixel->Id));
        pixelObject = Compile(GL_CG_FRAGMENT_SHADER_EXT, pixelText, name);
        // a native program the package lacks (the console compiles nothing): the translated one instead, so that the draw is
        // never left out for it
        if (!pixelObject && nativeKey && !pixel->Hlsl && !vertex->Hlsl) {
            static int told;
            if (told++ < 20)
                vita::Log("native program of %s (key %x) not made: the translated one instead", pixel->Package.c_str(), unsigned(nativeKey));
            variant.Interpolators = 0;
            xenos::CgResult result = xenos::TranslateToCg(pixel->Parsed, variant);
            program.PixelCount = result.Constants;
            program.PixelMap = result.ConstantMap;
            program.Textures = result.Textures;
            interpolators = result.Interpolators;
            links = result.Links;
            program.LentMap = result.Borrowed;
            sizes = result.Sizes;
            variant.Interpolators = interpolators;
            variant.Links = &links;
            variant.Borrowed = &program.LentMap;
            const xenos::CgResult again = xenos::TranslateToCg(vertex->Parsed, variant);
            program.VertexCount = again.Constants;
            program.VertexMap = again.ConstantMap;
            program.Textures |= again.Textures;
            attributes = again.Attributes;
            std::snprintf(name, sizeof(name), "v%u_%x", static_cast<unsigned>(vertex->Id), static_cast<unsigned>(interpolators));
            vertexObject = Compile(GL_CG_VERTEX_SHADER_EXT, again.Source, name);
            std::snprintf(name, sizeof(name), "f%u", static_cast<unsigned>(pixel->Id));
            pixelObject = vertexObject ? Compile(GL_CG_FRAGMENT_SHADER_EXT, result.Source, name) : 0;
        }
        if (!vertexObject || !pixelObject) {
            if (GCompileWaits)
                GPrograms.erase(key); // asked for again next frame
            return nullptr;
        }
        if (indexed) {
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
    glAttachShader(id, vertexObject);
    glAttachShader(id, pixelObject);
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
        return nullptr;
    }
    program.Id = id;
    program.VertexConstants = glGetUniformLocation(id, "vertexConstants");
    program.PixelConstants = glGetUniformLocation(id, "pixelConstants");
    program.LentConstants = program.LentMap.empty() ? -1 : glGetUniformLocation(id, "pk");
    program.Place = glGetUniformLocation(id, "u_place");
    program.Clip = glGetUniformLocation(id, "u_clip");
    program.Alpha = glGetUniformLocation(id, "u_alpha");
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
    vita::Log("program v%u f%u (%s %s%s) in %u ms%s (%u programs)", static_cast<unsigned>(vertex->Id), static_cast<unsigned>(pixel->Id),
              vertex->Package.c_str(), pixel->Package.c_str(), nativeKey ? ", native" : "",
              static_cast<unsigned>((sceKernelGetProcessTimeWide() - start) / 1000), known ? ", known" : "", static_cast<unsigned>(GPrograms.size()));
    return &program;
}

// dev aid: EDAY_LIGHT_SETS=1 (the tours that make the package) makes, with each lit program, the programs of every set of lights
// StrongestLights can give it (at most two: points first, spots first, the sun), so that the console finds them all (test 13 lacked some)
Program* ProgramForFull(const DrawState& state)
{
    Program* const found = ProgramForFullOne(state);
    static const bool sets = std::getenv("EDAY_LIGHT_SETS") != nullptr;
    static bool inside;
    const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader);
    if (!sets || inside || !found || !pixel || !pixel->Lit)
        return found;
    static std::set<std::pair<const void*, uint32_t>> done;
    if (!done.insert({pixel, state.BoolConstants[4] & ~0xffu}).second)
        return found;
    inside = true;
    DrawState other = state;
    uint32_t bools[8];
    std::memcpy(bools, state.BoolConstants, sizeof(bools));
    other.BoolConstants = bools;
    for (const uint32_t lights : {0x00u, 0x01u, 0x10u, 0x80u, 0x03u, 0x11u, 0x81u, 0x30u, 0x90u}) {
        bools[4] = (state.BoolConstants[4] & ~0xffu) | lights;
        ProgramForFullOne(other);
    }
    inside = false;
    return found;
}

// what ProgramForFull reads of the render state, by a number: the same number is the same state, though one state may get another
// number later
uint32_t LookOf(const RenderState& r)
{
    struct Look {
        uint32_t AlphaTest, AlphaFunc, Transform, Blend, Whole;
        uint32_t Src, Dest, SrcAlpha, DestAlpha, Op, OpAlpha;
        float Scale, Min, Max, Factor[4];
    };
    Look now = {};
    static_assert(sizeof(now) == 18 * 4, "no padding");
    now.AlphaTest = r.AlphaTest;
    now.Transform = r.ViewportTransform;
    now.Blend = r.AlphaBlend;
    now.Whole = r.ColorWrite[0] == 7;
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
    uint32_t Look; // LookOf its state twice, and 1 when it has a colour target; the sprite's kind and turn from bit 24 on
    uint32_t Bools[8];
};
struct SeenProgram {
    ProgramInputs Inputs;
    Program* Found = nullptr;
};

// look: the state's number. hint: where a kept block remembers the place its program was found in, null for none
Program* ProgramFor(const DrawState& state, uint32_t look, void** hint)
{
    static int devAidsState = -1;
    if (__builtin_expect(devAidsState < 0, 0))
        devAidsState = (std::getenv("EDAY_STEPS") || std::getenv("EDAY_BOOLS_OFF")) ? 1 : 0;
    if (devAidsState != 0)
        return ProgramForFull(state);
    alignas(16) uint32_t now[12];
    static_assert(sizeof(ProgramInputs) == sizeof(now), "no padding");
    now[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(state.VertexShader));
    now[1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(state.PixelShader));
    now[2] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(state.Layout));
    now[3] = look << 1 | (state.Targets[0] ? 1u : 0u);
    // (a sprite's program is made for its kind and turn, which are constants: as ProgramForFull reads them)
    if (const HostShader* const vertex = static_cast<const HostShader*>(state.VertexShader); vertex && !vertex->Hlsl && vertex->Parsed.Corners)
        now[3] ^= (0x80u | uint32_t(std::clamp(int(state.VertexConstants[51 * 4]), 0, 15)) | uint32_t(std::clamp(int(state.VertexConstants[100 * 4 + 3]), 0, 7)) << 4) << 24;
    std::memcpy(now + 4, state.BoolConstants, 32);
    const auto is = [&now](const SeenProgram& seen) {
        const uint32_t* const then = reinterpret_cast<const uint32_t*>(&seen.Inputs);
        uint32x4_t differs = veorq_u32(vld1q_u32(then), vld1q_u32(now));
        differs = vorrq_u32(differs, veorq_u32(vld1q_u32(then + 4), vld1q_u32(now + 4)));
        differs = vorrq_u32(differs, veorq_u32(vld1q_u32(then + 8), vld1q_u32(now + 8)));
        const uint32x2_t any = vorr_u32(vget_low_u32(differs), vget_high_u32(differs));
        return !(vget_lane_u32(any, 0) | vget_lane_u32(any, 1)) && seen.Found;
    };
    if (hint && *hint && is(*static_cast<const SeenProgram*>(*hint)))
        return static_cast<const SeenProgram*>(*hint)->Found;
    // the kinds of draw seen last, by a hash of what they read: four places each (with one, 325 draws of a Market frame threw each other out)
    constexpr uint32_t Places = 256, Ways = 4;
    static SeenProgram seen[Places][Ways];
    static uint8_t next[Places];
    uint32_t hash = 2166136261u;
    for (const uint32_t word : now)
        hash = (hash ^ word) * 16777619u;
    const uint32_t place = (hash ^ hash >> 16) % Places;
    for (SeenProgram& known : seen[place])
        if (is(known)) {
            if (hint)
                *hint = &known;
            return known.Found;
        }
    CENSUS_SCOPE("gpu/draw", "programs looked up the long way");
    Program* found = ProgramForFull(state);
    // a lit surface whose mix of lights the package lacks (the console cannot compile it) is drawn with fewer of them, spots first,
    // not left out: those made walls and the words on the ground vanish in test 13
    const HostShader* const pixel = static_cast<const HostShader*>(state.PixelShader);
    if (!found && pixel && pixel->Lit && (state.BoolConstants[4] & 0xff)) {
        DrawState fewer = state;
        uint32_t bools[8];
        std::memcpy(bools, state.BoolConstants, sizeof(bools));
        fewer.BoolConstants = bools;
        static uint32_t told;
        for (uint32_t lights = state.BoolConstants[4] & 0xff; lights && !found;) {
            const uint32_t drop = lights & 0x70 ? 31 - __builtin_clz(lights & 0x70) : 31 - __builtin_clz(lights);
            lights &= ~(1u << drop);
            bools[4] = (state.BoolConstants[4] & ~0xffu) | lights;
            found = ProgramForFull(fewer);
        }
        if (told++ < 40)
            vita::Log("lights 0x%02x of pixel shader f%u not in the package: %s", unsigned(state.BoolConstants[4] & 0xff), unsigned(pixel->Id),
                      found ? "drawn with fewer" : "left out");
    }
    if (found) {
        SeenProgram& slot = seen[place][next[place]++ % Ways];
        std::memcpy(&slot.Inputs, now, sizeof(now));
        slot.Found = found;
        if (hint)
            *hint = &slot;
    }
    return found;
}

// how full the shader patcher's areas are (test 12 and 13: patching failed with 0x805b0023 once Market was loaded)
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
            form->Order[i] = static_cast<uint8_t>(element.Type >> (10 + i * 3) & 7);
        return true;
    case 0x19: form->Size = 2; form->Type = GL_SHORT; form->Bytes = 4; form->Swap = 2; return true;
    case 0x1a: form->Size = 4; form->Type = GL_SHORT; form->Bytes = 8; form->Swap = 2; return true;
    case 0x1f: form->Size = 2; form->Type = GL_HALF_FLOAT; form->Bytes = 4; form->Swap = 2; return true;
    case 0x20: form->Size = 4; form->Type = GL_HALF_FLOAT; form->Bytes = 8; form->Swap = 2; return true;
    default: return false;
    }
}

// the attributes of a draw, interleaved
struct VertexForm {
    std::vector<AttributeForm> Attributes; // one a location; Size 0 for one the layout does not give
    uint32_t Stride = 0;
    uint32_t Streams = 0; // a bit for each it reads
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

// the same, made once for a program and a layout
const VertexForm& FormFor(const Program& program, const DrawState& state)
{
    uint32_t given = 0;
    for (uint32_t i = 0; i < MaxStreams; i++)
        given |= state.Streams[i].Data ? 1u << i : 0u;
    if (program.Form && program.FormLayout == state.Layout && program.FormGiven == given)
        return *program.Form;
    struct Key {
        const Program* Of;
        const void* Layout;
        uint32_t Given;
        bool operator==(const Key& o) const { return Of == o.Of && Layout == o.Layout && Given == o.Given; }
    };
    struct Hash {
        size_t operator()(const Key& k) const { return (reinterpret_cast<size_t>(k.Of) >> 3) * 31u ^ reinterpret_cast<size_t>(k.Layout) >> 3 ^ k.Given; }
    };
    // (made on first use through a plain pointer: a static map would be a guarded load, a barrier, every draw)
    static std::unordered_map<Key, VertexForm, Hash>* madeMap;
    if (!madeMap)
        madeMap = new std::unordered_map<Key, VertexForm, Hash>;
    std::unordered_map<Key, VertexForm, Hash>& made = *madeMap;
    const Key key = {&program, state.Layout, given};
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

bool InPools(const void* at)
{
    for (const Pool& pool : GPools)
        if (at >= pool.Base && at < pool.Base + pool.Size)
            return true;
    return false;
}

// in a pool the gpu can read where it is (fallout's one block is cached, as vitaGL's own main memory the gpu reads)
bool InGpuPools(const void* at)
{
    for (const Pool& pool : GPools)
        if (at >= pool.Base && at < pool.Base + pool.Size)
            return true;
    return false;
}

// a buffer whose vertices are turned to the gpu's form where they are, an element at a time as draws ask for them
struct PlacedBuffer {
    uint32_t Generation = 0;
    std::vector<AttributeForm> Done; // From counts from the buffer's start, within a vertex
    std::vector<std::pair<const void*, size_t>> Ready; // the forms (and offsets in it) whose attributes are all done
};
std::unordered_map<uint64_t, PlacedBuffer> GPlaced;
// the records found last, by the buffer's number (the map's nodes do not move; ForgetBuffer takes one out)
struct FoundPlaced {
    uint64_t Id = 0;
    PlacedBuffer* Buffer = nullptr;
} GFoundPlaced[256];
// the gpu thread alone changes GPlaced and the buffers' memory, under this; the occluders' draws read both on the render thread
std::mutex GPlacedLock;

bool IsPlaced(const Stream& stream, const AttributeForm& attribute)
{
    const auto found = GPlaced.find(stream.Id);
    if (!stream.Id || found == GPlaced.end() || found->second.Generation != stream.Generation)
        return false;
    const uint32_t from = (attribute.From + static_cast<uint32_t>(stream.Offset)) % stream.Stride;
    for (const AttributeForm& done : found->second.Done)
        if (done.From == from && done.Bytes == attribute.Bytes)
            return true;
    return false;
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
        const bool placed = IsPlaced(stream, attribute);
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
        const bool swapped = !placed && stream.BigEndian;
        // each out byte's place in the word as read, worked out once for all vertices (EDAY_NO_BYTE_PLAN: per vertex)
        static const bool perVertex = std::getenv("EDAY_NO_BYTE_PLAN") != nullptr;
        if (!placed && attribute.Type == GL_UNSIGNED_BYTE && !perVertex) {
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
        } else if (!placed && attribute.Type == GL_UNSIGNED_BYTE) {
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
struct KeptVertices {
    uint8_t* Data = nullptr;
    size_t Bytes = 0;
    uint32_t Generation = 0;
    uint32_t Changes = 0;
};
using VertexKey = std::tuple<uint64_t, const void*, uint32_t, uint32_t, uint32_t>;
std::map<VertexKey, KeptVertices> GVertices;

struct KeptIndices {
    GLuint Buffer = 0;
    uint32_t Generation = 0;
    size_t Size = 0;
    uint32_t Changes = 0;
};
std::unordered_map<uint64_t, KeptIndices> GIndices;

// sets everything of a draw but its vertices; null when it is not drawn
// the chain of plain DrawIndexedBuffer draws: the last one's program, whose textures are in the units and whose vertices are
// bound for as long as nothing else was drawn
struct DrawChain {
    Program* Of = nullptr;  // the last plain draw's program
    Program* Set = nullptr; // the program Prepare last set textures for
    const VertexForm* Form = nullptr;
    int32_t Base = 0;
    bool Plain = false; // the draw now in Prepare is one of the chain
    bool FormDirect = false; // Form was set by a direct draw
    bool Direct = false; // the last draw set its textures and vertices in the gxm alone: vitaGL's units and arrays are older
} GChain;

// draws given to the gxm without vitaGL: it compares and sets everything of a draw again, 54 to 91 us of the console's cpu each. the
// first draw of a program, blending and scene goes through vitaGL, which makes the programs and opens the scene; those after it take
// the programs from here and set only their constants, textures and vertices. vitaGL's calls after them go through the same filter
// (VitaGxmFilter), so each side knows what the other left in the context.
struct GxmVertices {
    const VertexForm* Form = nullptr;
    uint32_t Where = 0; // two bits a stream: 1 where the game's buffer is, 2 a kept copy; 3 for the draw's own copy
    uint32_t Strides[2] = {};
    int8_t Slots[3] = {-1, -1, -1}; // the gxm's streams of the two and of the attributes nobody gives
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
    uint32_t SentFrame = ~0u;
};

// the bases and strides a draw's streams are read from (ResolveKept, or a copy of its own)
struct StreamPlaces {
    uint32_t Where = 0;
    const uint8_t* Bases[2] = {};
    uint32_t Strides[2] = {};
    const VertexForm* Read = nullptr; // the form with To as the places in those strides
};

bool DirectDraws()
{
    static int offState = -1;
    if (__builtin_expect(offState < 0, 0))
        offState = std::getenv("EDAY_NO_DIRECT") || std::getenv("EDAY_STEPS") || std::getenv("EDAY_BLACKOUT") ? 1 : 0;
    return !offState;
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
    const uint8_t isFloat = is_fbo_float;
    for (const GxmProgram::Blend& b : program->Gxm->Blends)
        if (b.Info == blend_info && b.Float == isFloat)
            return;
    program->Gxm->Blends.push_back({blend_info, isFloat, fragment});
}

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

// the constants, once the programs are set; what SendFloats changed lies in vitaGL's copy. current: the context has this program's
void SendDirectConstants(const Program& program, bool current)
{
    GxmProgram& g = *program.Gxm;
    const bool kept = g.SentFrame == vgl_framecount;
    if (g.VertexBytes && (dirty_shader_vert_unifs || !kept || !current)) {
        if (dirty_shader_vert_unifs || !kept) {
            void* const to = vglReserveUniformCircularPoolBuffer(g.VertexBytes);
            std::memcpy(to, g.VertexMemory, g.VertexBytes);
            GPU_TALLY("gpu/direct", "bytes of constants copied", g.VertexBytes);
            g.VertexSent = to;
        }
        sceGxmSetVertexDefaultUniformBuffer(gxm_context, g.VertexSent);
    }
    if (g.PixelBytes && (dirty_shader_frag_unifs || !kept || !current)) {
        if (dirty_shader_frag_unifs || !kept) {
            void* const to = vglReserveUniformCircularPoolBuffer(g.PixelBytes);
            std::memcpy(to, g.PixelMemory, g.PixelBytes);
            GPU_TALLY("gpu/direct", "bytes of constants copied", g.PixelBytes);
            g.PixelSent = to;
        }
        sceGxmSetFragmentDefaultUniformBuffer(gxm_context, g.PixelSent);
    }
    g.SentFrame = vgl_framecount;
    dirty_shader_vert_unifs = dirty_shader_frag_unifs = GL_FALSE;
}

// the vertex program for a form read from these places; null when the gxm makes none
const GxmVertices* DirectForm(const Program& program, const VertexForm& form, const StreamPlaces& places)
{
    GxmProgram& g = *program.Gxm;
    for (const GxmVertices& v : g.Forms)
        if (v.Form == &form && v.Where == places.Where && v.Strides[0] == places.Strides[0] && v.Strides[1] == places.Strides[1])
            return v.Program ? &v : nullptr;
    if (!places.Read)
        return nullptr;
    GxmVertices made;
    made.Form = &form;
    made.Where = places.Where;
    SceGxmVertexAttribute attributes[16];
    SceGxmVertexStream streams[3];
    std::memset(attributes, 0, sizeof(attributes));
    std::memset(streams, 0, sizeof(streams));
    uint32_t count = 0, used = 0;
    for (uint32_t n = 0; n < 2; n++)
        made.Strides[n] = places.Strides[n];
    for (uint32_t i = 0; i < form.Attributes.size() && i < program.Attributes.size(); i++) {
        if (g.Registers[i] < 0)
            continue;
        const AttributeForm& a = places.Read->Attributes[i];
        const bool own = places.Where == 3; // (one stream, the missing attributes are in it)
        const uint32_t from = own ? 0 : a.Stream == MaxStreams ? 2 : a.Stream;
        if (made.Slots[from] < 0) {
            streams[used].stride = static_cast<uint16_t>(from == 2 ? 0 : places.Strides[from]);
            streams[used].indexSource = SCE_GXM_INDEX_SOURCE_INDEX_16BIT;
            made.Slots[from] = static_cast<int8_t>(used++);
        }
        SceGxmVertexAttribute& to = attributes[count++];
        to.streamIndex = static_cast<uint16_t>(made.Slots[from]);
        to.offset = static_cast<uint16_t>(from == 2 ? 0 : a.To);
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
        vita::Log("direct draws: no vertex program for program %u: 0x%08x", unsigned(program.Id), unsigned(result));
        static bool told;
        if (!told && (told = true))
            LogPatcher("at the first failure");
    }
    CENSUS_HOLD("gpu/direct", "vertex programs made", 1);
    g.Forms.push_back(made);
    return made.Program ? &g.Forms.back() : nullptr;
}

// the vertex program and streams of a draw; false when there is no memory for the missing attributes
bool GiveVertices(const SceGxmVertexProgram* vertex, const int8_t (&slots)[3], const uint8_t* const (&bases)[2], const uint32_t (&strides)[2], int32_t baseVertex)
{
    sceGxmSetVertexProgram(gxm_context, vertex);
    for (uint32_t n = 0; n < 2; n++)
        if (slots[n] >= 0)
            sceGxmSetVertexStream(gxm_context, static_cast<unsigned>(slots[n]), bases[n] + int64_t(baseVertex) * strides[n]);
    if (slots[2] >= 0) {
        // (0, 0, 0, 1) for the attributes nobody gives
        static uint8_t* none;
        if (!none) {
            none = static_cast<uint8_t*>(vglAlloc(16, VGL_MEM_RAM));
            if (!none)
                return false;
            const uint8_t one[4] = {0, 0, 0, 255};
            std::memcpy(none, one, 4);
        }
        sceGxmSetVertexStream(gxm_context, static_cast<unsigned>(slots[2]), none);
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
    // (a sprite's program depends on its constants)
    const HostShader* shader = static_cast<const HostShader*>(state.VertexShader);
    Program* program = GChain.Plain && GShares.Program && GChain.Of && !Step() && !shader->Parsed.Corners ? GChain.Of : nullptr;
    const bool stateSame = GSet.At == GStateAt || std::memcmp(&GSet.State, &state.State, sizeof(GSet.State)) == 0;
    if (stateSame)
        GSet.At = GStateAt;
    uint32_t look = stateSame ? GSet.Look : 0;
    if (!program) {
        if (!look)
            look = LookOf(state.State);
        if (stateSame)
            GSet.Look = look;
        program = ProgramFor(state, look, GKept && GChain.Plain ? &GKept->Backend[2] : nullptr);
    }
    if (GChain.Plain)
        GChain.Of = program;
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
                if (HostTexture* const read = Read(static_cast<HostTexture*>(state.Textures[i])); read && read->Held && read != colour) {
                    ShowHeld(read);
                    targetsSame = same = false;
                }
    // (another scene has none of the vertices the last one was given)
    if (!targetsSame)
        GChain.Form = nullptr;
    if (!program || (!targetsSame && !BindTargets(colour, static_cast<HostTexture*>(state.DepthTarget)))) {
        GSkipped++;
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
    GPU_TALLY("gpu/draw", "draws with a partial colour mask", state.State.ColorWrite[0] != 0 && state.State.ColorWrite[0] != 0xf && !WritesWholeMask(state));
    GPU_TALLY("gpu/draw", "draws of depth alone", !state.Targets[0] || !state.PixelShader);
    GPU_TALLY("gpu/draw", "vertices or indices", GDrawCount);
#endif
    RenderState added;
    const bool heated = Heat() && colour && target->Desc.Format == 63 && target->Desc.Width == 720 && state.DepthTarget;
    if (heated) {
        GHeated++;
        added = state.State;
        if (Heat() < 3) {
        added.SrcBlend = added.DestBlend = 1;
        added.BlendOp = 0;
        if (Heat() == 2 && !state.State.AlphaBlend)
            added.SrcBlend = 0;
        added.AlphaBlend = true;
        added.SeparateAlpha = false;
        }
    }
    const RenderState& r = heated ? added : state.State;
    const float width = r.Viewport[2] != 0.f ? r.Viewport[2] : float(GameWidth(target));
    const float height = r.Viewport[3] != 0.f ? r.Viewport[3] : float(GameHeight(target));
    const uint32_t mask = colour && state.PixelShader ? (Step() >= 4 && Step() < 9 ? 0xf : WritesWholeMask(state) ? 0xf : r.ColorWrite[0]) : 0;
    // the blend factors, and the shader's constants when its program does a constant factor
    xenos::ConstantBlend constantBlend{false, {1.f, 1.f, 1.f, 1.f}, {0.f, 0.f, 0.f, 0.f}, r.SrcBlend, r.DestBlend,
                                       r.SeparateAlpha ? r.SrcBlendAlpha : r.SrcBlend, r.SeparateAlpha ? r.DestBlendAlpha : r.DestBlend};
    if (r.AlphaBlend && program->BlendScale != -1)
        if (const xenos::ConstantBlend resolved = BlendFor(state); resolved.Shader)
            constantBlend = resolved;
    if (same) {
        GSameState++;
        GPU_TALLY("gpu/draw", "draws with the state of the one before", 1);
        if (HostTexture* const depth = static_cast<HostTexture*>(state.DepthTarget); depth && depth->ReachFrame != GFrame)
            NoteReach(depth, GApplied.View[0] + GApplied.View[2], GApplied.View[1] + GApplied.View[3]);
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
    now.Range[1] = r.Viewport[5] != 0.f ? r.Viewport[5] : 1.f;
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
    // a shadow's box marks its depth, then is drawn again at equal depth by another vertex shader, whose positions are not the
    // same to the last bit as they are on the console: the mark goes a little further back
    const bool marksDepth = !mask && r.ZEnable && r.ZWrite && r.ZFunc == 7 && r.StencilEnable;
    now.Offset = marksDepth || r.SlopeBias != 0.f;
    if (now.Offset) {
        now.OffsetFactor = marksDepth ? 1.f : r.SlopeBias;
        now.OffsetUnits = marksDepth ? 16.f : 0.f;
    }

    if (!known || std::memcmp(now.View, was.View, sizeof(now.View)) != 0)
        glViewport(now.View[0], now.View[1], now.View[2], now.View[3]);
    // (a draw whose state is the last one's has its viewport too: it was noted then)
    if (HostTexture* const depth = static_cast<HostTexture*>(state.DepthTarget))
        NoteReach(depth, now.View[0] + now.View[2], now.View[1] + now.View[3]);
    if (!known || std::memcmp(now.Range, was.Range, sizeof(now.Range)) != 0)
        glDepthRangef(now.Range[0], now.Range[1]);
    if (r.Scissor) {
        const int32_t left = std::max<int32_t>(r.ScissorRect[0], 0), top = std::max<int32_t>(r.ScissorRect[1], 0);
        const int32_t right = std::min<int32_t>(r.ScissorRect[2], int32_t(GameWidth(target)));
        const int32_t bottom = std::min<int32_t>(r.ScissorRect[3], int32_t(GameHeight(target)));
        if (right <= left || bottom <= top) {
            // the groups above may be given already: the next draw sets all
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
    GSet.Colour = state.Targets[0];
    GSet.Depth = state.DepthTarget;
    GSet.Coloured = state.PixelShader != nullptr;
    std::memcpy(&GSet.State, &state.State, sizeof(GSet.State));
    GSet.Look = look;
    GSet.At = GStateAt;
    }

    timed.To(3);
    if (program->Direct < 0) {
        bool direct = IsF32(program->VertexConstants) && IsF32(program->PixelConstants) && IsF32(program->LentConstants) && IsF32(program->Place) && IsF32(program->Alpha) && IsF32(program->Scale) &&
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
            // (still drawn with: not to be dropped as old)
            if (texture->Page)
                WantPage(texture);
            if (program->Gxm->Units[i] >= 0)
                sceGxmSetFragmentTexture(gxm_context, static_cast<unsigned>(program->Gxm->Units[i]), texture->QuickTexture);
            GPU_TALLY("gpu/direct", "textures given as they were before", 1);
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
        if (texture && texture->Page)
            WantPage(texture);
        if (!texture || !texture->Filled) {
            give(GL_TEXTURE_2D, 0);
            continue;
        }
        NoteTextureDrawn(texture);
        GPU_TALLY("gpu/texture", "textures read by draws from main memory", InMain(texture->Lent));
        GPU_TALLY("gpu/texture", "textures read by draws, one level and over 256 wide", texture->Levels < 2 && texture->Desc.Width > 256);
        texture->TargetUsed = GFrame;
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
        const GLint min = texture->Levels > 1 ? (sampler.MinFilter == 0 || single ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_NEAREST)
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
        // (after its sampler: the gxm takes the texture's words as they are)
        texture->QuickAt = 0;
        if (fragment) {
            give(texture->Target, texture->Id);
            texture->QuickAt = GTexturesAt;
            texture->QuickSampler = samplerBits;
            texture->QuickTexture = GxmTextureOf(texture->Target, texture->Id);
        }
    }
    static int flash;
    if (target->Desc.Width == 1024 && target->Desc.Height == 1024 && flash++ < 6) {
        vita::Log("draw into 1024: v%u f%u vp %g %g %g %g transform %d scissor %d blend %d %u %u write %x z %d stencil %d cull %u alphatest %d", unsigned(static_cast<HostShader*>(state.VertexShader)->Id),
                  state.PixelShader ? unsigned(static_cast<HostShader*>(state.PixelShader)->Id) : 0u, double(r.Viewport[0]), double(r.Viewport[1]), double(r.Viewport[2]), double(r.Viewport[3]), int(r.ViewportTransform),
                  int(r.Scissor), int(r.AlphaBlend), unsigned(r.SrcBlend), unsigned(r.DestBlend), unsigned(r.ColorWrite[0]), int(r.ZEnable), int(r.StencilEnable), unsigned(r.CullMode), int(r.AlphaTest));
        vita::Log("  scissor %d %d %d %d; c0 %g %g %g %g c1 %g %g %g %g; p0 %g %g %g %g p1 %g %g %g %g", int(r.ScissorRect[0]), int(r.ScissorRect[1]), int(r.ScissorRect[2]), int(r.ScissorRect[3]),
                  double(state.VertexConstants[0]), double(state.VertexConstants[1]), double(state.VertexConstants[2]), double(state.VertexConstants[3]), double(state.VertexConstants[4]), double(state.VertexConstants[5]),
                  double(state.VertexConstants[6]), double(state.VertexConstants[7]), double(state.PixelConstants[0]), double(state.PixelConstants[1]), double(state.PixelConstants[2]), double(state.PixelConstants[3]),
                  double(state.PixelConstants[4]), double(state.PixelConstants[5]), double(state.PixelConstants[6]), double(state.PixelConstants[7]));
        for (uint32_t i = 0; i < 4; i++)
            if (const HostTexture* t = static_cast<const HostTexture*>(state.Textures[i]))
                vita::Log("  texture %u: %ux%u format %u swizzle %d%d%d%d filled %d levels %u", unsigned(i), unsigned(t->Desc.Width), unsigned(t->Desc.Height), unsigned(t->Desc.Format), t->Desc.Swizzle[0],
                          t->Desc.Swizzle[1], t->Desc.Swizzle[2], t->Desc.Swizzle[3], int(t->Filled), unsigned(t->Levels));
        for (uint32_t i = 0; state.Layout && i < state.Layout->Count; i++) {
            const VertexElement& e = state.Layout->Elements[i];
            vita::Log("  stream %u at %u type %x usage %u/%u stride %u size %u be %d", unsigned(e.Stream), unsigned(e.Offset), unsigned(e.Type), unsigned(e.Usage), unsigned(e.UsageIndex),
                      unsigned(state.Streams[e.Stream].Stride), unsigned(state.Streams[e.Stream].Size), int(state.Streams[e.Stream].BigEndian));
        }
        for (int c : {196, 197})
            vita::Log("  c%d %g %g %g %g", c, double(state.VertexConstants[c * 4]), double(state.VertexConstants[c * 4 + 1]), double(state.VertexConstants[c * 4 + 2]), double(state.VertexConstants[c * 4 + 3]));
        for (int i = 0; i < 4 && state.Streams[0].Data; i++) {
            const float* v = reinterpret_cast<const float*>(static_cast<const uint8_t*>(state.Streams[0].Data) + i * state.Streams[0].Stride);
            const float* x = state.VertexConstants + 196 * 4;
            vita::Log("  vertex %g %g lands at %g %g", double(v[0]), double(v[1]), double(v[0] * x[0] + v[1] * x[1] + x[3]), double(v[0] * x[4] + v[1] * x[5] + x[7]));
        }
        const HostTexture* ds = static_cast<const HostTexture*>(state.DepthTarget);
        vita::Log("  zfunc %u zwrite %d depth target %p %ux%u, generic location vc %d place %d count %u", unsigned(r.ZFunc), int(r.ZWrite), state.DepthTarget, ds ? unsigned(ds->Desc.Width) : 0u, ds ? unsigned(ds->Desc.Height) : 0u,
                  int(program->VertexConstants), int(program->Place), unsigned(program->VertexCount));
        if (const float* v = static_cast<const float*>(state.Streams[0].Data))
            vita::Log("  vertex %g %g %g %g %g %g", double(v[0]), double(v[1]), double(v[2]), double(v[3]), double(v[4]), double(v[5]));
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
                          unsigned(xenos::SemanticSlot(e.Usage, e.UsageIndex)), unsigned(m.Stride), int(m.BigEndian), int(d && InPools(d)), d ? d[e.Offset] : 0, d ? d[e.Offset + 1] : 0, d ? d[e.Offset + 2] : 0, d ? d[e.Offset + 3] : 0,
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

// IsPlaced with the buffer's record in hand (its generation the stream's)
bool PlacedIn(const PlacedBuffer& placed, const Stream& stream, const AttributeForm& attribute)
{
    const uint32_t from = (attribute.From + static_cast<uint32_t>(stream.Offset)) % stream.Stride;
    for (const AttributeForm& done : placed.Done)
        if (done.From == from && done.Bytes == attribute.Bytes)
            return true;
    return false;
}

// the vertices of buffers that keep their contents: the level's where they are, the others' in one converted copy a stream.
// false when a stream does not keep them.
// constant attributes given since the last present line (vitaGL's constant pool wraps without a fence)
uint32_t GConstantAttributes;

const GLuint* VertexWindows()
{
    static GLuint windows[2];
    if (!windows[0])
        glGenBuffers(2, windows);
    return windows;
}

// BindKept for a mesh whose vertices are all in the gpu's form where they are (most draws)
bool BindReady(const VertexForm& form, const DrawState& state, int32_t baseVertex)
{
    if (!form.Streams || form.Streams > 3)
        return false;
    for (uint32_t n = 0; n < 2; n++) {
        if (!(form.Streams >> n & 1))
            continue;
        const Stream& stream = state.Streams[n];
        const FoundPlaced& found = GFoundPlaced[stream.Id & 255];
        if (!stream.Id || found.Id != stream.Id || found.Buffer->Generation != stream.Generation || !stream.BigEndian || !stream.Stride)
            return false;
        const auto& ready = found.Buffer->Ready;
        if (std::find(ready.begin(), ready.end(), std::pair<const void*, size_t>(&form, stream.Offset)) == ready.end())
            return false;
    }
    const GLuint* const windows = VertexWindows();
    uint32_t wanted = 0;
    for (uint32_t n = 0; n < 2; n++) {
        if (!(form.Streams >> n & 1))
            continue;
        const Stream& stream = state.Streams[n];
        glBindBuffer(GL_ARRAY_BUFFER, windows[n]);
        vglBufferData(GL_ARRAY_BUFFER, static_cast<const uint8_t*>(stream.Data) + size_t(baseVertex) * stream.Stride);
        for (uint32_t i = 0; i < form.Attributes.size(); i++) {
            const AttributeForm& attribute = form.Attributes[i];
            if (attribute.Stream != n)
                continue;
            PointAttribute(i, attribute.Size, attribute.Type, attribute.Normalized, static_cast<GLsizei>(stream.Stride), reinterpret_cast<const void*>(uintptr_t(attribute.From)), windows[n]);
            wanted |= 1u << i;
        }
    }
    for (uint32_t i = 0; i < form.Attributes.size(); i++)
        if (form.Attributes[i].Stream == MaxStreams) {
            glVertexAttrib4f(i, 0.f, 0.f, 0.f, 1.f);
            GConstantAttributes++;
        }
    EnableAttributes(wanted);
    return true;
}

// counted up when memory of kept copies goes: what was found before is looked for again
uint32_t GKeptEpoch = 1;

// where the vertices of buffers that keep their contents are, made ready when they are not yet; false when a stream keeps none
bool ResolveKept(const VertexForm& form, const DrawState& state, StreamPlaces* places)
{
    CENSUS_SCOPE("gpu/vertex", "kept vertices bound the long way (made, converted or swapped in place)");
    // past this the rest is converted a draw at a time
    constexpr size_t KeptRoom = 12 * 1024 * 1024;
    const uint8_t* bases[2] = {nullptr, nullptr};
    uint32_t strides[2] = {0, 0};
    // (kept from draw to draw so its memory is not taken again each time)
    static VertexForm read;
    read = form;
    for (const AttributeForm& attribute : form.Attributes) {
        if (attribute.Stream == MaxStreams)
            continue;
        if (attribute.Stream > 1 || !state.Streams[attribute.Stream].Id || !state.Streams[attribute.Stream].Stride)
            return false;
    }
    for (uint32_t n = 0; n < 2; n++) {
        const Stream& stream = state.Streams[n];
        bool used = false;
        for (const AttributeForm& attribute : form.Attributes)
            used |= attribute.Stream == n;
        if (!used)
            continue;
        if (stream.BigEndian && InGpuPools(stream.Data) && !(stream.Stride & 3)) {
            auto at = GPlaced.find(stream.Id);
            if (at == GPlaced.end() || at->second.Generation != stream.Generation) {
                const std::lock_guard<std::mutex> guard(GPlacedLock);
                at = GPlaced.try_emplace(stream.Id).first;
                at->second.Generation = stream.Generation;
                at->second.Done.clear();
                at->second.Ready.clear();
            }
            PlacedBuffer& placed = at->second;
            uint8_t* start = static_cast<uint8_t*>(const_cast<void*>(stream.Data)) - stream.Offset;
            const size_t size = stream.Size + stream.Offset;
            for (const AttributeForm& attribute : form.Attributes) {
                if (attribute.Stream != n || PlacedIn(placed, stream, attribute))
                    continue;
                const std::lock_guard<std::mutex> guard(GPlacedLock);
                AttributeForm done = attribute;
                done.From = (attribute.From + static_cast<uint32_t>(stream.Offset)) % stream.Stride;
                CENSUS_SCOPE("gpu/vertex", "attributes of a whole buffer turned in place");
                CENSUS_ADD("gpu/vertex", "bytes of those buffers", size);
                for (uint8_t* at = start + done.From; at + done.Bytes <= start + size; at += stream.Stride) {
                    uint8_t bytes[16];
                    for (uint32_t i = 0; i < done.Bytes; i++)
                        bytes[i] = at[(i / done.Swap) * done.Swap + done.Swap - 1 - i % done.Swap];
                    if (done.Type == GL_UNSIGNED_BYTE) {
                        for (int i = 0; i < 4; i++)
                            at[i] = done.Order[i] < 4 ? bytes[done.Order[i]] : done.Order[i] == 5 ? (done.Normalized ? 255 : 1) : 0;
                    } else {
                        std::memcpy(at, bytes, done.Bytes);
                    }
                }
                placed.Done.push_back(done);
            }
            if (placed.Ready.size() >= 8)
                placed.Ready.clear();
            placed.Ready.push_back({&form, stream.Offset});
            GFoundPlaced[stream.Id & 255] = {stream.Id, &placed};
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
            if (GBufferBytes + bytes > KeptRoom)
                return false;
            at = GVertices.emplace(key, KeptVertices()).first;
        }
        KeptVertices& kept = at->second;
        if (!kept.Data || kept.Generation != stream.Generation || kept.Bytes != bytes) {
            if (kept.Data && ++kept.Changes > 8)
                return false;
            if (kept.Data && kept.Bytes != bytes) {
                CENSUS_ADD("gpu/vertex", "kept vertex copies of a new size: whole gpu waited for to free the old", 1);
                FinishAll();
                vglFree(kept.Data);
                GKeptEpoch++;
                GBufferBytes -= kept.Bytes;
                kept.Data = nullptr;
            }
            if (!kept.Data) {
                for (vglMemType type : {VGL_MEM_RAM, VGL_MEM_VRAM, VGL_MEM_PHYCONT})
                    if (!kept.Data)
                        kept.Data = static_cast<uint8_t*>(vglAlloc(static_cast<uint32_t>(bytes), type));
                if (!kept.Data) {
                    kept.Changes = 8;
                    return false;
                }
                GBufferBytes += bytes;
            }
            ConvertVertices(whole, state, 0, count, kept.Data);
            kept.Bytes = bytes;
            kept.Generation = stream.Generation;
        }
        bases[n] = kept.Data;
        strides[n] = whole.Stride;
        places->Where |= 2u << n * 2;
    }
    for (uint32_t n = 0; n < 2; n++) {
        places->Bases[n] = bases[n];
        places->Strides[n] = strides[n];
    }
    places->Read = &read;
    return true;
}

// what GiveVertices takes of a mesh whose vertices stay where they are
struct MeshPlaces {
    const SceGxmVertexProgram* Vertex;
    const uint8_t* Bases[2];
    uint32_t Strides[2];
    int8_t Slots[3];
};

// a direct draw's vertices from buffers that keep their contents; null when a stream keeps none. what each mesh of a program needs is
// kept in a table (menu and Market draw some 1000 a frame, each looked up in three maps before), good until the next call
const MeshPlaces* FindMesh(const Program& program, const VertexForm& form, const DrawState& state)
{
    struct Mesh {
        uint32_t Key[16];
        MeshPlaces Places;
    };
    // four places each: with one, meshes of the same place threw each other out every frame
    constexpr uint32_t Places = 512, Ways = 4;
    static Mesh* meshes;
    static uint32_t tags[Places][Ways];
    static uint8_t next[Places];
    if (form.Streams > 3)
        return nullptr;
    alignas(16) uint32_t key[16] = {static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&form)), GKeptEpoch};
    uint32_t hash = (key[0] >> 3) * 2654435761u;
    for (uint32_t n = 0; n < 2; n++) {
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
    if (!meshes)
        meshes = new Mesh[Places * Ways];
    const uint32_t tag = hash | 1, place = (hash >> 16 ^ hash >> 7) % Places;
    for (uint32_t way = 0; way < Ways; way++) {
        if (tags[place][way] != tag)
            continue;
        const Mesh& mesh = meshes[place * Ways + way];
        uint32x4_t differs = veorq_u32(vld1q_u32(mesh.Key), vld1q_u32(key));
        for (uint32_t i = 4; i < 16; i += 4)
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
    const GxmVertices* const made = DirectForm(program, form, places);
    if (!made)
        return nullptr;
    // (finding them may have let go of copies)
    key[1] = GKeptEpoch;
    const uint32_t way = next[place]++ % Ways;
    tags[place][way] = tag;
    Mesh& mesh = meshes[place * Ways + way];
    std::memcpy(mesh.Key, key, sizeof(key));
    mesh.Places.Vertex = made->Program;
    std::copy_n(places.Bases, 2, mesh.Places.Bases);
    std::copy_n(places.Strides, 2, mesh.Places.Strides);
    std::copy_n(made->Slots, 3, mesh.Places.Slots);
    return &mesh.Places;
}

// the same for a kept section (GKept), whose buffers and places in them never change: found once for a program and a layout. the
// blocks are freed by others, so these live here, the longest there given to the next block; each says whose it is
struct KeptMesh {
    const KeptDraw* Owner = nullptr;
    const Program* Of = nullptr;
    const VertexLayout* Layout = nullptr;
    uint32_t Epoch = 0;
    const VertexForm* Form = nullptr;
    MeshPlaces Places = {};
};
KeptMesh* NewKeptMesh()
{
    constexpr uint32_t Most = 2048;
    static KeptMesh* all;
    static uint32_t next;
    if (!all)
        all = new KeptMesh[Most];
    return &all[next++ % Most];
}

bool BindKept(const VertexForm& form, const DrawState& state, int32_t baseVertex)
{
    if (BindReady(form, state, baseVertex))
        return true;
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
    for (uint32_t n = 0; n < 2; n++) {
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
    StreamPlaces places;
    places.Where = 3;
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
// the compressed texture modes (base format | swizzle) the self test saw the console read wrong (hardware test 2: dxt1's red/blue
// swapped modes and bc5's gr read wrong): textures that need one are decoded on upload instead (CompressedGxmFormat).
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
    const auto target = [](bool wide, GLuint* storage) {
        GLuint id, framebuffer;
        glGenTextures(1, &id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, wide ? GL_RGBA16F : GL_RGBA, 16, 16, 0, GL_RGBA, wide ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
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
    GLuint plainStorage, wideStorage;
    const GLuint plain = target(false, &plainStorage), wide = target(true, &wideStorage);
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
    // every swizzle mode the compressed formats are given (CompressedGxmFormat), with r, g, b apart: what the console reads
    // against what the table expects (test 14: colours and lights wrong on the console only). sources r, g, b, a, 0, 1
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
            // (bc4 and bc5 blocks hold red, and red and green: hardware test 10 read the right red and green but blue 66 and
            // alpha 0 where 0 and 1 were wanted. the game reads those formats' stored channels only (normal maps' xy,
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
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    FinishAll();
    for (GLuint framebuffer : {plain, wide})
        glDeleteFramebuffers(1, &framebuffer);
    for (GLuint id : {plainStorage, wideStorage, redTexture, greenTexture, dxt1Texture, dxt3Texture, dxt5Texture}) {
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

// the occluders' depth on the cpu, half as wide and high as the console's: the nearest at each pixel, and the farthest in each
// 8x8 tile of those. kept from one view's test to the next, drawn anew when other occluders are noted.
constexpr int HideWidth = 256, HideHeight = 128, HideTile = 8;
constexpr int HideRows = HideHeight / HideTile, HideColumns = HideWidth / HideTile;
static_assert(HideColumns == 32 && HideWidth <= 256); // (a bit each, and places in a byte)
// (drawn in bands of four rows of tiles, so that two threads can share the picture)
constexpr int HideBands = 4, HideBand = HideHeight / HideBands;
static float GHideDepth[HideHeight][HideWidth];
static float GHideTiles[HideRows][HideColumns];
static uint32_t GHidePicture; // counted up with each picture drawn
static uint32_t GHideTriangles, GHideSkipped;
static unsigned long long GHideTime;

// up to 32 neighbouring triangles of an occluder with corners of their own: x's, y's, then z's, each filled up to a multiple of four
struct HideRun {
    float Low[3], High[3];
    uint32_t Corners, Room, Triangles; // Room: the corners with those filled up
    uint32_t FirstCorner, FirstTriangle;
};
// an occluder's part as it is drawn each frame: its corners as floats, and its triangles in order with strips undone
struct HidePart {
    uint64_t Id = 0, Indices = 0;
    uint32_t Generation = 0, IndexGeneration = 0, Start = 0, Count = 0, Base = 0, Primitive = 0, From = 0, Stride = 0, Type = 0, Serial = 0;
    size_t Offset = 0;
    std::vector<HideRun> Runs;
    std::vector<float> Corners;
    std::vector<uint8_t> Triangles; // three corners of the run each
};
// what one draw of it came with. kept to the view's test, which draws them all, or none when they are the last picture's
struct HideUse {
    const HidePart* Part;
    uint32_t Serial, Cull;
    float Rows[4][4], Scale[4];
};
static std::vector<HideUse> GHideUses, GHideDrawn;
static uint32_t GHideEpoch; // counted up when the parts are let go of
static std::vector<std::unique_ptr<HidePart>> GHideLoose; // of buffers without a name: for one frame

// a run on the picture: its tiles, and how near it gets (below 0 when it reaches behind the eye)
struct HideWork {
    float Near;
    const HideRun* Run;
    const HideUse* Use;
    uint8_t Left, Top, Right, Bottom;
};
static std::vector<HideWork> GHideWork;

static void HideTriangle(const float* x, const float* y, const float* z, uint32_t cull, int from, int end)
{
    const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    // 6 drops what turns counter clockwise on the screen, 2 clockwise
    if (area == 0.f || (cull == 6 && area < 0.f) || (cull == 2 && area > 0.f))
        return;
    const float lowX = std::min(std::min(x[0], x[1]), x[2]), highX = std::max(std::max(x[0], x[1]), x[2]);
    const float lowY = std::min(std::min(y[0], y[1]), y[2]), highY = std::max(std::max(y[0], y[1]), y[2]);
    if (!(highX > 0.f && highY > from && lowX < HideWidth && lowY < end))
        return;
    // the pixels whose centres are in its box (often none), and only this band's rows
    int left = int(std::max(lowX, 0.f) + 0.5f), top = int(std::max(lowY, float(from)) + 0.5f);
    left -= left > 0 && left - 0.5f >= lowX;
    top -= top > from && top - 0.5f >= lowY;
    const int right = int(std::min(highX, float(HideWidth)) + 0.5f) - 1, bottom = int(std::min(highY, float(end)) + 0.5f) - 1;
    if (left > right || top > bottom)
        return;
    const float over = 1.f / area;
    const float acrossZ = ((z[1] - z[0]) * (y[2] - y[0]) - (z[2] - z[0]) * (y[1] - y[0])) * over;
    const float downZ = ((z[2] - z[0]) * (x[1] - x[0]) - (z[1] - z[0]) * (x[2] - x[0])) * over;
    // the farthest it gets in a pixel
    const float back = (std::fabs(acrossZ) + std::fabs(downZ)) * 0.5f;
    // each edge's crossing of a row as a line in the row's centre (once a triangle, not a division a row and edge)
    float cross[3][2], flat[3][2];
    int kind[3];
    for (int i = 0; i < 3; i++) {
        const int j = i == 2 ? 0 : i + 1;
        const float slope = (y[i] - y[j]) * over;
        const float a1 = (x[j] - x[i]) * over, a0 = (x[i] * (y[j] - y[i]) - (x[j] - x[i]) * y[i]) * over;
        kind[i] = slope > 0.f ? 1 : slope < 0.f ? 2 : 0;
        if (kind[i]) {
            cross[i][0] = -a1 / slope;
            cross[i][1] = -a0 / slope - 0.5f;
        }
        flat[i][0] = a1;
        flat[i][1] = a0;
    }
    const float32x4_t steps = {0.f, 1.f, 2.f, 3.f};
    const float32x4_t stride = vdupq_n_f32(acrossZ * 4.f);
    for (int row = top; row <= bottom; row++) {
        const float py = row + 0.5f;
        // where the row is inside all three edges. (first and last are whole and not below 0 here, so a cast rounds down: no call
        // of ceil and floor for each edge of each row)
        int first = left, last = right;
        for (int i = 0; i < 3 && first <= last; i++) {
            const float at = kind[i] ? cross[i][0] * py + cross[i][1] : 0.f;
            if (kind[i] == 1) {
                if (at > float(last)) {
                    last = -1;
                } else if (at > float(first)) {
                    first = int(at);
                    first += float(first) < at;
                }
            } else if (kind[i] == 2) {
                if (at < float(first))
                    last = -1;
                else if (at < float(last))
                    last = int(at);
            } else if (flat[i][0] * py + flat[i][1] < 0.f) {
                last = -1;
            }
        }
        if (first > last)
            continue;
        float* kept = GHideDepth[row];
        const float start = z[0] + acrossZ * (0.5f - x[0]) + downZ * (py - y[0]) + back;
        int column = first;
        float32x4_t value = vaddq_f32(vdupq_n_f32(start + acrossZ * column), vmulq_n_f32(steps, acrossZ));
        for (; column + 3 <= last; column += 4) {
            vst1q_f32(kept + column, vminq_f32(vld1q_f32(kept + column), value));
            value = vaddq_f32(value, stride);
        }
        for (; column <= last; column++)
            kept[column] = std::min(kept[column], start + acrossZ * column);
    }
}

// the corners and triangles of a part read out of the game's buffers. false: nothing to draw
template <class Index>
static bool ReadPart(HidePart* part, const DrawState& state, const VertexForm& form, uint32_t primitive, uint32_t count, Index index)
{
    part->Runs.clear();
    part->Corners.clear();
    part->Triangles.clear();
    uint32_t least = 0xffffffff, most = 0;
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t at = index(i);
        if (primitive == 6 && at == 0xffff)
            continue;
        least = std::min(least, at);
        most = std::max(most, at);
    }
    if (least > most || most - least > 20000)
        return false;
    const AttributeForm& attribute = form.Attributes[0];
    const uint32_t corners = most - least + 1;
    static std::vector<uint8_t> raw;
    raw.resize(size_t(corners) * form.Stride);
    {
        const std::lock_guard<std::mutex> guard(GPlacedLock);
        ConvertVertices(form, state, least, corners, raw.data());
    }
    std::vector<std::array<float, 3>> places(corners);
    const float unit = attribute.Type == GL_SHORT && attribute.Normalized ? 1.f / 32767.f : 1.f;
    for (uint32_t v = 0; v < corners; v++) {
        std::array<float, 3>& in = places[v];
        in = {};
        for (int i = 0; i < std::min<int>(attribute.Size, 3); i++) {
            if (attribute.Type == GL_FLOAT) {
                std::memcpy(&in[i], &raw[v * form.Stride + i * 4], 4);
            } else {
                int16_t value;
                std::memcpy(&value, &raw[v * form.Stride + i * 2], 2);
                in[i] = value * unit;
            }
        }
    }
    // the run in hand: its corners' places, and each corner's number in it (as long as the stamp is the run's)
    std::vector<uint32_t> in;
    std::vector<std::pair<uint32_t, uint8_t>> numbers(corners, {0u, uint8_t(0)});
    uint32_t stamp = 1;
    const auto finish = [&] {
        HideRun run = {{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}, uint32_t(in.size()), uint32_t(in.size() + 3) & ~3u, 0, uint32_t(part->Corners.size()), 0};
        run.FirstTriangle = part->Runs.empty() ? 0 : part->Runs.back().FirstTriangle + part->Runs.back().Triangles * 3;
        run.Triangles = (uint32_t(part->Triangles.size()) - run.FirstTriangle) / 3;
        for (int k = 0; k < 3; k++)
            for (uint32_t c = 0; c < run.Room; c++) {
                const float value = places[in[std::min<size_t>(c, in.size() - 1)]][k];
                part->Corners.push_back(value);
                run.Low[k] = std::min(run.Low[k], value);
                run.High[k] = std::max(run.High[k], value);
            }
        part->Runs.push_back(run);
        in.clear();
        stamp++;
    };
    uint32_t turn = 0, triangles = 0;
    for (uint32_t i = 2; i < count; i += primitive == 4 ? 3 : 1) {
        uint32_t k[3] = {index(i - 2), index(i - 1), index(i)};
        if (primitive == 6) {
            if (k[0] == 0xffff || k[1] == 0xffff || k[2] == 0xffff) {
                turn = 0;
                continue;
            }
            if (turn++ & 1)
                std::swap(k[0], k[1]);
        }
        // (a strip's seams cover nothing)
        if (k[0] == k[1] || k[1] == k[2] || k[0] == k[2])
            continue;
        for (uint32_t at : k) {
            auto& number = numbers[at - least];
            if (number.first != stamp) {
                number = {stamp, uint8_t(in.size())};
                in.push_back(at - least);
            }
            part->Triangles.push_back(number.second);
        }
        if (++triangles % 32 == 0)
            finish();
    }
    if (!in.empty())
        finish();
    return !part->Runs.empty();
}

// an occluder's draw noted for the first test of a record (MakeHidden). indices is the index buffer's name, null for none
template <class Index>
static void HideDraw(const DrawState& state, uint32_t primitive, uint32_t count, const IndexSource* indices, uint32_t startIndex, uint32_t base, Index index)
{
    const unsigned long long start = sceKernelGetProcessTimeWide();
    CENSUS_SCOPE("gpu/cpu", "occluders' draws noted");
    CENSUS_ADD("gpu/cpu", "indices of occluders", count);
    static VertexForm form;
    form.Attributes.clear();
    for (uint32_t i = 0; state.Layout && i < state.Layout->Count && form.Attributes.empty(); i++) {
        const VertexElement& element = state.Layout->Elements[i];
        AttributeForm attribute = {};
        if (xenos::SemanticSlot(element.Usage, element.UsageIndex) == 13 && element.Stream < MaxStreams && state.Streams[element.Stream].Data &&
            FormOf(element, &attribute) && (attribute.Type == GL_FLOAT || attribute.Type == GL_SHORT)) {
            form.Stride = attribute.Bytes;
            form.Attributes.push_back(attribute);
        }
    }
    if (form.Attributes.empty() || (primitive != 4 && primitive != 6) || count < 3)
        return;
    const AttributeForm& attribute = form.Attributes[0];
    const Stream& stream = state.Streams[attribute.Stream];
    static std::unordered_map<uint64_t, HidePart>* partsMap;
    if (!partsMap)
        partsMap = new std::unordered_map<uint64_t, HidePart>;
    if (GHideUses.empty()) {
        GHideLoose.clear();
        if (partsMap->size() > 4096) {
            partsMap->clear();
            GHideEpoch++;
            GHideDrawn.clear();
        }
    }
    HidePart* part;
    const uint32_t type = uint32_t(attribute.Type) << 8 | uint32_t(attribute.Size) << 1 | (attribute.Normalized ? 1 : 0);
    if (stream.Id && indices && indices->Id) {
        // (occluders are the level's: the same ones each frame)
        uint64_t key = stream.Id * 0x9e3779b97f4a7c15ull;
        for (uint64_t value : {uint64_t(indices->Id), uint64_t(startIndex) << 32 | count, uint64_t(base) << 8 | primitive, uint64_t(stream.Offset) << 8 | attribute.From})
            key = (key ^ value ^ key >> 29) * 0xbf58476d1ce4e5b9ull;
        part = &(*partsMap)[key];
        if (part->Id != stream.Id || part->Indices != indices->Id || part->Generation != stream.Generation || part->IndexGeneration != indices->Generation || part->Start != startIndex ||
            part->Count != count || part->Base != base || part->Primitive != primitive || part->From != attribute.From || part->Stride != stream.Stride || part->Offset != stream.Offset ||
            part->Type != type) {
            static uint32_t serials;
            CENSUS_SCOPE("gpu/cpu", "an occluder's corners read anew");
            part->Serial = ++serials;
            part->Id = stream.Id;
            part->Indices = indices->Id;
            part->Generation = stream.Generation;
            part->IndexGeneration = indices->Generation;
            part->Start = startIndex;
            part->Count = count;
            part->Base = base;
            part->Primitive = primitive;
            part->From = attribute.From;
            part->Stride = stream.Stride;
            part->Offset = stream.Offset;
            part->Type = type;
            ReadPart(part, state, form, primitive, count, index);
        }
    } else {
        GHideLoose.push_back(std::make_unique<HidePart>());
        part = GHideLoose.back().get();
        ReadPart(part, state, form, primitive, count, index);
    }
    if (!part->Triangles.empty()) {
        HideUse use;
        std::memset(static_cast<void*>(&use), 0, sizeof(use));
        use.Part = part;
        use.Serial = part->Serial; // (0 for a loose one, never the same as the last frame's)
        use.Cull = state.State.CullMode;
        const float* c = state.VertexConstants;
        // both matrices in one
        for (int r = 0; r < 4; r++)
            for (int k = 0; k < 4; k++) {
                const float* view = c + (8 + r) * 4;
                use.Rows[r][k] = view[0] * c[5 * 4 + k] + view[1] * c[6 * 4 + k] + view[2] * c[7 * 4 + k] + (k == 3 ? view[3] : 0.f);
            }
        std::copy_n(c + 4 * 4, 3, use.Scale);
        use.Scale[3] = 1.f;
        GHideUses.push_back(use);
    }
    GHideTime += sceKernelGetProcessTimeWide() - start;
}

static float32x4_t Reciprocal(float32x4_t w)
{
    float32x4_t over = vrecpeq_f32(w);
    over = vmulq_f32(over, vrecpsq_f32(w, over));
    return vmulq_f32(over, vrecpsq_f32(w, over));
}
static bool AnyOf(uint32x4_t mask)
{
    return vget_lane_u64(vreinterpret_u64_u32(vorr_u32(vget_low_u32(mask), vget_high_u32(mask))), 0) != 0;
}

// a tile's farthest pixel
static float HideFarthest(int row, int column)
{
    // (8 wide tiles: two neon loads a row)
    float32x4_t far = vdupq_n_f32(0.f);
    for (int y = 0; y < HideTile; y++) {
        const float* line = &GHideDepth[row * HideTile + y][column * HideTile];
        far = vmaxq_f32(far, vmaxq_f32(vld1q_f32(line), vld1q_f32(line + 4)));
    }
    const float32x2_t half = vpmax_f32(vget_low_f32(far), vget_high_f32(far));
    return vget_lane_f32(vpmax_f32(half, half), 0);
}

// a run's box on the picture. false: none of it is there
static bool PlaceRun(const HideRun& run, const HideUse& use, HideWork* work)
{
    float low[3], high[3];
    for (int k = 0; k < 3; k++) {
        low[k] = std::min(run.Low[k] * use.Scale[k], run.High[k] * use.Scale[k]);
        high[k] = std::max(run.Low[k] * use.Scale[k], run.High[k] * use.Scale[k]);
    }
    const float32x4_t x = {low[0], high[0], low[0], high[0]}, y = {low[1], low[1], high[1], high[1]};
    float32x4_t lowX = vdupq_n_f32(1e30f), lowY = lowX, highX = vdupq_n_f32(-1e30f), highY = highX, nearest = lowX;
    uint32x4_t behind = vdupq_n_u32(0), front = behind;
    for (const float at : {low[2], high[2]}) {
        float32x4_t clip[4];
        for (int r = 0; r < 4; r++)
            clip[r] = vaddq_f32(vaddq_f32(vmulq_n_f32(x, use.Rows[r][0]), vmulq_n_f32(y, use.Rows[r][1])), vdupq_n_f32(use.Rows[r][2] * at + use.Rows[r][3]));
        const uint32x4_t before = vcgtq_f32(clip[3], vdupq_n_f32(1.1e-3f));
        behind = vorrq_u32(behind, vmvnq_u32(before));
        front = vorrq_u32(front, vcgtq_f32(clip[3], vdupq_n_f32(0.9e-3f)));
        const float32x4_t over = Reciprocal(clip[3]);
        const float32x4_t px = vmulq_f32(clip[0], over), py = vmulq_f32(clip[1], over);
        lowX = vminq_f32(lowX, px);
        highX = vmaxq_f32(highX, px);
        lowY = vminq_f32(lowY, py);
        highY = vmaxq_f32(highY, py);
        nearest = vminq_f32(nearest, vmulq_f32(clip[2], over));
    }
    if (!AnyOf(front))
        return false;
    work->Run = &run;
    work->Use = &use;
    if (AnyOf(behind)) {
        work->Near = -1.f;
        work->Left = work->Top = 0;
        work->Right = HideColumns - 1;
        work->Bottom = HideRows - 1;
        return true;
    }
    const auto least = [](float32x4_t v) {
        const float32x2_t h = vpmin_f32(vget_low_f32(v), vget_high_f32(v));
        return vget_lane_f32(vpmin_f32(h, h), 0);
    };
    // in pixels, and a little more for the last digits
    const float left = (least(lowX) * 0.5f + 0.5f) * HideWidth - 0.01f, right = (0.5f - least(vnegq_f32(highX)) * 0.5f) * HideWidth + 0.01f;
    const float top = (0.5f + least(vnegq_f32(highY)) * 0.5f) * HideHeight - 0.01f, bottom = (0.5f - least(lowY) * 0.5f) * HideHeight + 0.01f;
    if (!(right > 0.f && bottom > 0.f && left < HideWidth && top < HideHeight))
        return false;
    const float near = least(nearest);
    work->Near = near > 0.f ? near * (1.f - 4e-6f) : 0.f;
    work->Left = uint8_t(std::max(left, 0.f)) / HideTile;
    work->Top = uint8_t(std::max(top, 0.f)) / HideTile;
    work->Right = uint8_t(std::min(right, HideWidth - 1.f)) / HideTile;
    work->Bottom = uint8_t(std::min(bottom, HideHeight - 1.f)) / HideTile;
    return true;
}

// a run's triangles in the rows of one band
static void DrawRun(const HideRun& run, const HideUse& use, int from, int end)
{
    constexpr uint32_t Most = 96;
    alignas(16) float x[Most], y[Most], z[Most];
    alignas(16) uint32_t front[Most];
    const float* const corners = &use.Part->Corners[run.FirstCorner];
    float32x4_t rows[4][3];
    for (int r = 0; r < 4; r++)
        for (int k = 0; k < 3; k++)
            rows[r][k] = vdupq_n_f32(use.Rows[r][k] * use.Scale[k]);
    const float32x4_t half = vdupq_n_f32(0.5f);
    for (uint32_t i = 0; i < run.Corners; i += 4) {
        const float32x4_t in[3] = {vld1q_f32(corners + i), vld1q_f32(corners + run.Room + i), vld1q_f32(corners + run.Room * 2 + i)};
        float32x4_t clip[4];
        for (int r = 0; r < 4; r++)
            clip[r] = vaddq_f32(vmlaq_f32(vmlaq_f32(vmulq_f32(in[0], rows[r][0]), in[1], rows[r][1]), in[2], rows[r][2]), vdupq_n_f32(use.Rows[r][3]));
        vst1q_u32(front + i, vcgeq_f32(clip[3], vdupq_n_f32(1e-3f)));
        const float32x4_t over = Reciprocal(clip[3]);
        vst1q_f32(x + i, vmulq_n_f32(vmlaq_f32(half, vmulq_f32(clip[0], over), half), HideWidth));
        vst1q_f32(y + i, vmulq_n_f32(vmlsq_f32(half, vmulq_f32(clip[1], over), half), HideHeight));
        vst1q_f32(z + i, vmulq_f32(clip[2], over));
    }
    const uint8_t* at = &use.Part->Triangles[run.FirstTriangle];
    for (uint32_t i = 0; i < run.Triangles; i++, at += 3) {
        const uint32_t a = at[0], b = at[1], c = at[2];
        // (one that reaches behind the eye is left out, which hides less)
        if (!(front[a] & front[b] & front[c]))
            continue;
        const float px[3] = {x[a], x[b], x[c]}, py[3] = {y[a], y[b], y[c]}, pz[3] = {z[a], z[b], z[c]};
        HideTriangle(px, py, pz, use.Cull, from, end);
    }
}

// a band of the occluders' picture, the nearest occluders first: what lies behind those already drawn changes no pixel
static void DrawBand(int band)
{
    const int from = band * HideBand, end = from + HideBand, firstRow = from / HideTile, lastRow = end / HideTile - 1;
    std::fill(&GHideDepth[from][0], &GHideDepth[from][0] + HideWidth * HideBand, 1.f);
    uint32_t stale[HideBand / HideTile] = {}; // a bit for each tile drawn into since its farthest pixel was looked for
    for (int row = firstRow; row <= lastRow; row++)
        std::fill_n(GHideTiles[row], HideColumns, 1.f);
    for (const HideWork& work : GHideWork) {
        const int top = std::max<int>(work.Top, firstRow), bottom = std::min<int>(work.Bottom, lastRow);
        if (top > bottom)
            continue;
        const uint32_t columns = (~0u >> (31 - work.Right)) & (~0u << work.Left);
        bool behind = work.Near > 0.f;
        for (int row = top; behind && row <= bottom; row++)
            for (int column = work.Left; behind && column <= work.Right; column++) {
                float& farthest = GHideTiles[row][column];
                if (farthest > work.Near && stale[row - firstRow] & 1u << column) {
                    farthest = HideFarthest(row, column);
                    stale[row - firstRow] &= ~(1u << column);
                }
                behind = farthest <= work.Near;
            }
        if (behind)
            continue;
        DrawRun(*work.Run, *work.Use, from, end);
        for (int row = top; row <= bottom; row++)
            stale[row - firstRow] |= columns;
    }
    for (int row = firstRow; row <= lastRow; row++)
        for (uint32_t left = stale[row - firstRow]; left; left &= left - 1)
            GHideTiles[row][__builtin_ctz(left)] = HideFarthest(row, __builtin_ctz(left));
}

// work on a view is shared with a second thread, a piece at a time: whoever is free takes the next, and when the other got no core
// the calling thread has done them all. only a piece the other is in the middle of is waited for.
static struct ViewShare {
    void (*Work)(uint32_t piece, uint32_t thread) = nullptr;
    uint32_t Count = 0;
    std::atomic<uint32_t> Next{0};
    std::atomic<bool> Open{false};
    std::atomic<uint32_t> Inside{0}; // 1 while the second thread looks or works, 2 when the first waits for it to leave
    SceUID Wake = -1, Left = -1;
} GViewShare;

static void TakePieces(uint32_t thread)
{
    for (;;) {
        const uint32_t piece = GViewShare.Next.fetch_add(1);
        if (piece >= GViewShare.Count)
            break;
        GViewShare.Work(piece, thread);
    }
}

static int ViewThread(SceSize, void*)
{
    host::NoteThread("visibility");
    for (;;) {
        sceKernelWaitSema(GViewShare.Wake, 1, nullptr);
        GViewShare.Inside = 1;
        if (GViewShare.Open) {
            CENSUS_SCOPE("gpu/cpu", "visibility tested, the second thread's share");
            TakePieces(1);
        }
        if (GViewShare.Inside.exchange(0) == 2)
            sceKernelSignalSema(GViewShare.Left, 1);
    }
    return 0;
}

// whether there is a second thread (EDAY_NO_EXPORT_SPLIT: there is not)
static bool ViewShared()
{
    static int state = -1;
    if (state < 0) {
        state = 0;
        if (!std::getenv("EDAY_NO_EXPORT_SPLIT")) {
            GViewShare.Wake = sceKernelCreateSema("visibility", 0, 0, 1, nullptr);
            GViewShare.Left = sceKernelCreateSema("visibility left", 0, 0, 1, nullptr);
            const SceUID thread = sceKernelCreateThread("visibility", ViewThread, 0x10000100, 32 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
            if (GViewShare.Wake >= 0 && GViewShare.Left >= 0 && thread >= 0 && sceKernelStartThread(thread, 0, nullptr) >= 0)
                state = 1;
        }
    }
    return state > 0;
}

// count pieces of work done, on both threads when they are worth it
static void ShareWork(void (*work)(uint32_t piece, uint32_t thread), uint32_t count, bool both)
{
    GViewShare.Work = work;
    GViewShare.Count = count;
    GViewShare.Next = 0;
    if (!both || !ViewShared()) {
        TakePieces(0);
        return;
    }
    GViewShare.Open = true;
    sceKernelSignalSema(GViewShare.Wake, 1);
    TakePieces(0);
    GViewShare.Open = false;
    uint32_t inside = 1;
    if (GViewShare.Inside.compare_exchange_strong(inside, 2)) {
        CENSUS_SCOPE("gpu/cpu", "waited for the second thread's last records");
        sceKernelWaitSema(GViewShare.Left, 1, nullptr);
    }
}

// the occluders' picture, from the draws noted since the last view's
static void MakeHidden()
{
    const unsigned long long start = sceKernelGetProcessTimeWide();
    CENSUS_SCOPE("gpu/cpu", "occluders drawn on the cpu");
    bool same = GHideUses.size() == GHideDrawn.size() && !GHideUses.empty() && std::memcmp(static_cast<const void*>(GHideUses.data()), GHideDrawn.data(), GHideUses.size() * sizeof(HideUse)) == 0;
    for (size_t i = 0; same && i < GHideUses.size(); i++)
        same = GHideUses[i].Serial != 0;
    if (same) {
        CENSUS_ADD("gpu/cpu", "occluders' pictures kept from the last frame", 1);
        return;
    }
    GHideDrawn.swap(GHideUses);
    GHidePicture++;
    GHideWork.clear();
    for (const HideUse& use : GHideDrawn)
        for (const HideRun& run : use.Part->Runs) {
            HideWork work;
            if (PlaceRun(run, use, &work)) {
                GHideWork.push_back(work);
                GHideTriangles += run.Triangles;
            } else {
                GHideSkipped += run.Triangles;
            }
        }
    std::sort(GHideWork.begin(), GHideWork.end(), [](const HideWork& a, const HideWork& b) { return a.Near < b.Near; });
    ShareWork([](uint32_t piece, uint32_t) { DrawBand(int(piece)); }, HideBands, GHideWork.size() >= 12);
    GHideTime += sceKernelGetProcessTimeWide() - start;
}

// the draws that only feed the gpu's own occlusion test. true when they need no drawing.
template <class Index>
static bool HideTakes(const DrawState& state, uint32_t primitive, uint32_t count, const IndexSource* indices, uint32_t startIndex, uint32_t base, Index index)
{
    const RenderState& r = state.State;
    if (state.Targets[0] || !state.DepthTarget)
        return false;
    // its levels
    if (state.PixelShader)
        return r.ZFunc == 7 && r.Viewport[2] <= 256.f && r.Viewport[2] == r.Viewport[3] * 2.f;
    if (r.Viewport[2] != 512.f || r.Viewport[3] != 256.f)
        return false;
    const HostShader* vertex = static_cast<const HostShader*>(state.VertexShader);
    if (vertex && vertex->Id == 136)
        HideDraw(state, primitive, count, indices, startIndex, base, index);
    return true;
}

// whether a box is behind the occluders, whose picture is made (MakeHidden). Many: it stands for all that lies in it, so it has to
// be wholly in front of the eye's near plane
template <bool Many>
static bool Hidden(const float (&m)[4][4], const float* centre, const float* extents)
{
    // its eight corners, four at a time: those at the low z, then those at the high one
    const float32x4_t x = {centre[0] - extents[0], centre[0] + extents[0], centre[0] - extents[0], centre[0] + extents[0]};
    const float32x4_t y = {centre[1] - extents[1], centre[1] - extents[1], centre[1] + extents[1], centre[1] + extents[1]};
    float32x4_t flat[4];
    for (int k = 0; k < 4; k++)
        flat[k] = vaddq_f32(vmulq_n_f32(x, m[0][k]), vmulq_n_f32(y, m[1][k]));
    float32x4_t low[2] = {vdupq_n_f32(1.f), vdupq_n_f32(1.f)}, high[2] = {vdupq_n_f32(-1.f), vdupq_n_f32(-1.f)}, nearest = vdupq_n_f32(1.f);
    for (int half = 0; half < 2; half++) {
        const float at = half ? centre[2] + extents[2] : centre[2] - extents[2];
        const float32x4_t w = vaddq_f32(flat[3], vdupq_n_f32(at * m[2][3] + m[3][3])), z = vaddq_f32(flat[2], vdupq_n_f32(at * m[2][2] + m[3][2]));
        if (AnyOf(vcleq_f32(w, vdupq_n_f32(1e-3f))) || (Many && AnyOf(vcltq_f32(z, vdupq_n_f32(0.f)))))
            return false;
        const float32x4_t over = Reciprocal(w);
        for (int k = 0; k < 2; k++) {
            const float32x4_t flatAt = vmulq_f32(vaddq_f32(flat[k], vdupq_n_f32(at * m[2][k] + m[3][k])), over);
            low[k] = vminq_f32(low[k], flatAt);
            high[k] = vmaxq_f32(high[k], flatAt);
        }
        nearest = vminq_f32(nearest, vmulq_f32(vabsq_f32(z), over));
    }
    const auto least = [](float32x4_t v) {
        const float32x2_t h = vpmin_f32(vget_low_f32(v), vget_high_f32(v));
        return vget_lane_f32(vpmin_f32(h, h), 0);
    };
    const auto most = [](float32x4_t v) {
        const float32x2_t h = vpmax_f32(vget_low_f32(v), vget_high_f32(v));
        return vget_lane_f32(vpmax_f32(h, h), 0);
    };
    const float lowX = least(low[0]), lowY = least(low[1]), highX = most(high[0]), highY = most(high[1]);
    // (a little nearer than it is, for neon's last digits: never hidden where a plain division would show it)
    const float near = least(nearest) * (1.f - (Many ? 1e-5f : 2e-6f));
    // a pixel more on each side, for the size of these
    const int left = std::max(0, int(std::floor((std::max(lowX, -1.f) * 0.5f + 0.5f) * HideWidth)) - 1);
    const int right = std::min(HideWidth - 1, int(std::floor((std::min(highX, 1.f) * 0.5f + 0.5f) * HideWidth)) + 1);
    const int top = std::max(0, int(std::floor((0.5f - std::min(highY, 1.f) * 0.5f) * HideHeight)) - 1);
    const int bottom = std::min(HideHeight - 1, int(std::floor((0.5f - std::max(lowY, -1.f) * 0.5f) * HideHeight)) + 1);
    if (left > right || top > bottom)
        return false;
    for (int row = top / HideTile; row <= bottom / HideTile; row++)
        for (int column = left / HideTile; column <= right / HideTile; column++) {
            if (GHideTiles[row][column] < near)
                continue;
            const int from = std::max(left - column * HideTile, 0), to = std::min(right - column * HideTile, HideTile - 1);
            static const uint32_t places[8] = {0, 1, 2, 3, 4, 5, 6, 7};
            const uint32x4_t first = vdupq_n_u32(uint32_t(from)), last = vdupq_n_u32(uint32_t(to)), one = vld1q_u32(places), two = vld1q_u32(places + 4);
            const uint32x4_t inOne = vandq_u32(vcgeq_u32(one, first), vcleq_u32(one, last)), inTwo = vandq_u32(vcgeq_u32(two, first), vcleq_u32(two, last));
            const float32x4_t limit = vdupq_n_f32(near);
            uint32x4_t shown = vdupq_n_u32(0);
            const int lowest = std::min(bottom, row * HideTile + HideTile - 1);
            for (int y = std::max(top, row * HideTile); y <= lowest; y++) {
                const float* line = &GHideDepth[y][column * HideTile];
                shown = vorrq_u32(shown, vorrq_u32(vandq_u32(vcgeq_f32(vld1q_f32(line), limit), inOne), vandq_u32(vcgeq_f32(vld1q_f32(line + 4), limit), inTwo)));
            }
            if (AnyOf(shown))
                return false;
        }
    return true;
}

// a view's test in hand, made from its query: read only while the two threads share it, but for what each finds
static struct ViewTest {
    const ViewQuery* Query;
    const ViewTree* Tree;
    const ViewRun* Loose;
    uint32_t TreePieces, LoosePieces;
    bool Occluders;
    float Farthest;    // the largest nearness of the tree's kinds
    uint32_t On[7];    // by a record's kind: all bits when it is drawn at all
    float Reach[7];
    // a record whose scale, squared and times this, is less than its squared distance is too small to be seen, unless its kind is Any
    // (all are when the projection is not a plain perspective). Boxes: the same for the tree's kinds together
    float Size[7], BoxSize;
    uint32_t Any[7];
    bool BoxAny, BoxOn;
    // what each thread found: list << 29 | record << 8 | result bits
    std::vector<uint32_t> Found[2], FoundLoose[2];
    uint32_t Hidden[2], Tested[2];
} GViewTest;

// the planes (of those in mask) a box still crosses, or -1 outside one. (a unit to spare each way)
static int32_t CrossedPlanes(const ViewQuery& query, const float* centre, const float* extents, uint32_t mask)
{
    for (uint32_t left = mask; left; left &= left - 1) {
        const uint32_t i = __builtin_ctz(left);
        const float* p = query.Planes[i];
        const float x = std::fabs(p[0]), y = std::fabs(p[1]), z = std::fabs(p[2]);
        const float at = p[0] * centre[0] + p[1] * centre[1] + p[2] * centre[2] + p[3];
        const float reach = x * extents[0] + y * extents[1] + z * extents[2], spare = x + y + z;
        if (at + reach < -spare)
            return -1;
        if (at - reach > spare)
            mask &= ~(1u << i);
    }
    return int32_t(mask);
}

// what may be true of the records in a box
struct BoxState {
    uint32_t Planes;   // those that it crosses
    bool Seen;         // some may be in view and large enough
    bool OnlyShown;    // and of them only those that are never hidden
};

static bool HiddenBox(const ViewTest& test, const float* centre, const float* extents)
{
    return extents[0] < 1e6f && extents[1] < 1e6f && extents[2] < 1e6f && Hidden<true>(test.Query->ViewProjection, centre, extents);
}

// false when nothing in it can be told of. hide: it is looked for behind the occluders
static bool EnterBox(const ViewTest& test, const ViewBox& box, const BoxState& above, bool hide, BoxState* state)
{
    const ViewQuery& query = *test.Query;
    float centre[3], extents[3], squared = 0.f;
    for (int k = 0; k < 3; k++) {
        centre[k] = (box.Low[k] + box.High[k]) * 0.5f;
        extents[k] = (box.High[k] - box.Low[k]) * 0.5f;
        const float away = std::max(std::max(box.Low[k] - query.Eye[k], query.Eye[k] - box.High[k]), 0.f);
        squared += away * away;
    }
    const float reach = test.Farthest + box.Radius + 1.f;
    const bool near = squared < reach * reach;
    *state = above;
    if (state->Seen && !test.BoxAny && !(box.Scale * box.Scale * test.BoxSize >= squared))
        state->Seen = false;
    if (state->Seen && above.Planes) {
        const int32_t crossed = CrossedPlanes(query, centre, extents, above.Planes);
        if (crossed < 0)
            state->Seen = false;
        else
            state->Planes = uint32_t(crossed);
    }
    if (hide && state->Seen && !state->OnlyShown && squared > 0.f && HiddenBox(test, centre, extents))
        state->OnlyShown = true;
    if (state->OnlyShown && !box.Shown)
        state->Seen = false;
    return state->Seen || near;
}

// a leaf's records, four at a time
static void TestLeaf(const ViewTest& test, const ViewLeaf& leaf, const BoxState& state, uint32_t list, uint32_t thread, std::vector<uint32_t>* found)
{
    const ViewQuery& query = *test.Query;
    const float32x4_t zero = vdupq_n_f32(0.f), eyeX = vdupq_n_f32(query.Eye[0]), eyeY = vdupq_n_f32(query.Eye[1]), eyeZ = vdupq_n_f32(query.Eye[2]);
    float squares[16];
    uint8_t bits[16];
    uint32_t seen = 0, taken = 0; // a bit each: seen but for the occluders, and to be told of
    const uint32_t may = !state.Seen ? 0 : state.OnlyShown ? leaf.Live & leaf.Shown : leaf.Live;
    for (uint32_t i = 0; i < 16; i += 4) {
        const uint32_t live = leaf.Live >> i & 15;
        if (!live)
            continue;
        const uint8_t* const kinds = leaf.Kind + i;
        const float32x4_t x = vld1q_f32(leaf.Centre[0] + i), y = vld1q_f32(leaf.Centre[1] + i), z = vld1q_f32(leaf.Centre[2] + i), radius = vld1q_f32(leaf.Radius + i);
        const float32x4_t toX = vsubq_f32(x, eyeX), toY = vsubq_f32(y, eyeY), toZ = vsubq_f32(z, eyeZ);
        const float32x4_t squared = vaddq_f32(vaddq_f32(vmulq_f32(toX, toX), vmulq_f32(toY, toY)), vmulq_f32(toZ, toZ));
        vst1q_f32(squares + i, squared);
        const auto byKind = [kinds](const float* values) {
            float32x4_t all = vdupq_n_f32(values[kinds[0]]);
            all = vld1q_lane_f32(&values[kinds[1]], all, 1);
            all = vld1q_lane_f32(&values[kinds[2]], all, 2);
            return vld1q_lane_f32(&values[kinds[3]], all, 3);
        };
        static const uint32_t places[4] = {1, 2, 4, 8};
        const auto mask = [](uint32x4_t all) {
            const uint32x4_t each = vandq_u32(all, vld1q_u32(places));
            const uint32x2_t both = vpadd_u32(vget_low_u32(each), vget_high_u32(each));
            return vget_lane_u32(vpadd_u32(both, both), 0);
        };
        const float32x4_t reach = vaddq_f32(byKind(test.Reach), radius);
        const uint32_t near = live & mask(vandq_u32(vcgtq_f32(reach, zero), vcltq_f32(squared, vmulq_f32(reach, reach))));
        for (uint32_t k = 0; k < 4; k++)
            bits[i + k] = near >> k & 1 ? 0xe0 | 12 : 0xe0;
        taken |= near << i;
        uint32_t asked = may >> i & 15;
        if (!asked)
            continue;
        // large enough: exactly in the turn below
        const float32x4_t scale = vld1q_f32(leaf.Scale + i);
        uint32_t large = 0;
        for (uint32_t k = 0; k < 4; k++)
            large |= (test.Any[kinds[k]] & 1) << k;
        if (large != 15)
            large |= mask(vcgeq_f32(vmulq_f32(vmulq_f32(scale, scale), byKind(test.Size)), squared));
        for (uint32_t k = 0; k < 4; k++)
            large &= ~((~test.On[kinds[k]] & 1) << k);
        asked &= large;
        if (asked && state.Planes) {
            const float32x4_t wide = vld1q_f32(leaf.Extents[0] + i), high = vld1q_f32(leaf.Extents[1] + i), deep = vld1q_f32(leaf.Extents[2] + i);
            uint32x4_t in = vdupq_n_u32(~0u);
            for (uint32_t left = state.Planes; left; left &= left - 1) {
                const float32x4_t plane = vld1q_f32(query.Planes[__builtin_ctz(left)]), sizes = vabsq_f32(plane);
                float32x4_t out = vmulq_lane_f32(x, vget_low_f32(plane), 0);
                out = vaddq_f32(out, vmulq_lane_f32(y, vget_low_f32(plane), 1));
                out = vaddq_f32(out, vmulq_lane_f32(z, vget_high_f32(plane), 0));
                out = vaddq_f32(out, vdupq_lane_f32(vget_high_f32(plane), 1));
                out = vaddq_f32(out, vmulq_lane_f32(wide, vget_low_f32(sizes), 0));
                out = vaddq_f32(out, vmulq_lane_f32(high, vget_low_f32(sizes), 1));
                out = vaddq_f32(out, vmulq_lane_f32(deep, vget_high_f32(sizes), 0));
                in = vandq_u32(in, vcgeq_f32(out, zero));
            }
            asked &= mask(in);
        }
        seen |= asked << i;
    }
    // the sizes as the shaders compare them
    const auto row = [&query](uint32_t at, float size, float distance) {
        const float* v = query.Projection[at];
        return (v[0] + v[1]) * size + v[2] * distance + v[3];
    };
    uint32_t hideable = 0;
    for (uint32_t left = seen; left; left &= left - 1) {
        const uint32_t i = __builtin_ctz(left);
        const float* const setting = query.Settings[leaf.Kind[i]];
        const float distance = std::sqrt(squares[i]), scale = leaf.Scale[i], w = row(3, scale, distance);
        const float area = row(0, scale, distance) * row(1, scale, distance), depth = w * w;
        if (!(area >= depth * setting[1])) {
            seen &= ~(1u << i);
            continue;
        }
        const bool close = distance < setting[3] * 4.f + leaf.Radius[i];
        bits[i] |= 3 | (close ? 4 : 0) | (area < depth * setting[2] ? 16 : 0);
        if (test.Occluders && !(leaf.Shown & 1u << i))
            hideable |= 1u << i;
    }
    if (hideable) {
        uint32_t hidden = 0;
        // several of them: the box round those may answer at once
        if (__builtin_popcount(hideable) > 2) {
            float centre[3], extents[3];
            for (int k = 0; k < 3; k++) {
                float low = 1e30f, high = -1e30f;
                for (uint32_t left = hideable; left; left &= left - 1) {
                    const uint32_t i = __builtin_ctz(left);
                    low = std::min(low, leaf.Centre[k][i] - leaf.Extents[k][i]);
                    high = std::max(high, leaf.Centre[k][i] + leaf.Extents[k][i]);
                }
                centre[k] = (low + high) * 0.5f;
                extents[k] = (high - low) * 0.5f;
            }
            if (HiddenBox(test, centre, extents))
                hidden = hideable;
        }
        if (!hidden) {
            for (uint32_t left = hideable; left; left &= left - 1) {
                const uint32_t i = __builtin_ctz(left);
                const float centre[3] = {leaf.Centre[0][i], leaf.Centre[1][i], leaf.Centre[2][i]};
                const float extents[3] = {leaf.Extents[0][i], leaf.Extents[1][i], leaf.Extents[2][i]};
                if (Hidden<false>(query.ViewProjection, centre, extents))
                    hidden |= 1u << i;
            }
        }
        GViewTest.Hidden[thread] += __builtin_popcount(hidden);
        for (uint32_t left = hidden; left; left &= left - 1) {
            const uint32_t i = __builtin_ctz(left);
            bits[i] = bits[i] & 8 ? 0xe0 | 12 : 0xe0;
        }
        seen &= ~hidden;
    }
    for (uint32_t left = taken | seen; left; left &= left - 1) {
        const uint32_t i = __builtin_ctz(left);
        found->push_back(list << 29 | leaf.Index[i] << 8 | bits[i]);
    }
    GViewTest.Tested[thread] += __builtin_popcount(leaf.Live);
}

// sixteen records from a place in a run on, as a leaf that no box is round
static void TestRun(const ViewTest& test, const ViewRun& run, uint32_t from, uint32_t list, uint32_t thread, std::vector<uint32_t>* found)
{
    ViewLeaf leaf;
    leaf.Live = leaf.Shown = 0;
    for (uint32_t i = 0; i < 16; i++) {
        // (filled up with the last one)
        const uint32_t at = std::min(from + i, run.Count - 1);
        uint32_t index = run.Index ? run.Index[at] : at;
        const bool live = at == from + i && index < run.Limit;
        if (!live)
            index = 0;
        const float* const r = run.Records + size_t(index) * 12;
        if (run.Index && from + i + 4 < run.Count)
            __builtin_prefetch(run.Records + size_t(run.Index[from + i + 4]) * 12);
        for (int k = 0; k < 3; k++) {
            leaf.Centre[k][i] = r[k];
            leaf.Extents[k][i] = r[4 + k];
        }
        leaf.Radius[i] = r[7];
        leaf.Scale[i] = r[9];
        leaf.Index[i] = index;
        leaf.Kind[i] = uint8_t(r[8] > 0.f ? std::min(r[8], 6.f) : 0.f);
        leaf.Live |= (live ? 1u : 0u) << i;
        leaf.Shown |= (r[10] == 0.f ? 1u : 0u) << i;
    }
    if (leaf.Live)
        TestLeaf(test, leaf, {(1u << test.Query->PlaneCount) - 1, true, false}, list, thread, found);
}

// four groups of the tree, or sixty four of the loose records
static void TestPiece(uint32_t piece, uint32_t thread)
{
    const ViewTest& test = GViewTest;
    const ViewQuery& query = *test.Query;
    const uint32_t planes = (1u << query.PlaneCount) - 1;
    if (piece < test.TreePieces) {
        const ViewTree& tree = *test.Tree;
        const BoxState all = {planes, test.BoxOn, false};
        for (uint32_t g = piece * 4; g < std::min(piece * 4 + 4, tree.GroupCount); g++) {
            BoxState group, leaf;
            if (!EnterBox(test, tree.Groups[g], all, test.Occluders, &group))
                continue;
            for (uint32_t l = tree.Groups[g].First; l < tree.Groups[g].End; l++) {
                if (!EnterBox(test, tree.Leaves[l], group, false, &leaf))
                    continue;
                const ViewLeaf& contents = tree.Contents[l];
                for (uint32_t at = 0; at < sizeof(ViewLeaf); at += 32)
                    __builtin_prefetch(reinterpret_cast<const uint8_t*>(&contents) + at);
                TestLeaf(test, contents, leaf, 0, thread, &GViewTest.Found[thread]);
            }
        }
        return;
    }
    if (!test.Loose->Limit)
        return;
    const uint32_t from = (piece - test.TreePieces) * 64;
    for (uint32_t i = from; i < std::min(from + 64, test.Loose->Count); i += 16)
        TestRun(test, *test.Loose, i, 0, thread, &GViewTest.FoundLoose[thread]);
}

uint32_t OccludersNoted() { return uint32_t(GHideUses.size()); }

bool KeepOccluder(uint32_t index, KeptOccluder* kept)
{
    const HideUse& use = GHideUses[index];
    if (!use.Serial)
        return false;
    const HidePart& part = *use.Part;
    *kept = {use.Part, GHideEpoch, use.Serial, use.Cull, part.Id, part.Indices, part.Generation, part.IndexGeneration};
    return true;
}

bool NoteOccluder(const KeptOccluder& kept, const float (*rows)[4], const float* view)
{
    const HidePart* const part = static_cast<const HidePart*>(kept.Part);
    if (kept.Epoch != GHideEpoch || part->Serial != kept.Serial)
        return false;
    HideUse use;
    std::memset(static_cast<void*>(&use), 0, sizeof(use));
    use.Part = part;
    use.Serial = kept.Serial;
    use.Cull = kept.Cull;
    // (as HideDraw works them out, to the last digit)
    for (int r = 0; r < 4; r++)
        for (int k = 0; k < 4; k++)
            use.Rows[r][k] = view[r] * rows[1][k] + view[4 + r] * rows[2][k] + view[8 + r] * rows[3][k] + (k == 3 ? view[12 + r] : 0.f);
    std::copy_n(rows[0], 3, use.Scale);
    use.Scale[3] = 1.f;
    GHideUses.push_back(use);
    return true;
}

// a memory exporting draw is not done here at all, so nothing comes of these
void BeginExport(void*, size_t) {}
void EndExport() {}

void TestView(const ViewQuery& query, const ViewTree& tree, const ViewRun (&runs)[5], ViewSeen* seen)
{
    CENSUS_SCOPE("gpu/cpu", "visibility tested on the cpu");
    const unsigned long long start = sceKernelGetProcessTimeWide();
    ViewTest& test = GViewTest;
    test.Query = &query;
    test.Tree = &tree;
    test.Loose = &runs[0];
    test.Occluders = query.Occluders && !GHideUses.empty();
    if (test.Occluders)
        MakeHidden();
    const auto& p = query.Projection;
    const float across = p[0][0] + p[0][1], down = p[1][0] + p[1][1];
    const bool plain = p[0][2] == 0.f && p[0][3] == 0.f && p[1][2] == 0.f && p[1][3] == 0.f && p[3][0] + p[3][1] == 0.f && p[3][3] == 0.f && p[3][2] != 0.f && across * down > 0.f;
    test.Farthest = -1.f;
    test.BoxSize = 0.f;
    test.BoxAny = test.BoxOn = false;
    for (uint32_t k = 0; k < 7; k++) {
        const float* const setting = query.Settings[k];
        test.On[k] = setting[0] != 0.f ? ~0u : 0;
        test.Reach[k] = setting[3];
        const bool any = !plain || !(setting[1] > 0.f);
        test.Any[k] = any ? ~0u : 0;
        test.Size[k] = any ? 0.f : across * down / (p[3][2] * p[3][2] * setting[1]) * 1.001f;
        if (k > 2)
            continue;
        test.Farthest = std::max(test.Farthest, setting[3]);
        if (test.On[k]) {
            test.BoxOn = true;
            test.BoxAny |= any;
            test.BoxSize = std::max(test.BoxSize, test.Size[k]);
        }
    }
    for (uint32_t t = 0; t < 2; t++) {
        test.Found[t].clear();
        test.FoundLoose[t].clear();
        test.Hidden[t] = test.Tested[t] = 0;
    }
    // the leaves' answers are the last ones when nothing they come from has changed
    const uint32_t picture = test.Occluders ? GHidePicture : 0;
    const bool kept = tree.Serial && seen->TreeSerial == tree.Serial && seen->Picture == picture && std::memcmp(&seen->Query, &query, sizeof(query)) == 0;
    if (kept)
        CENSUS_ADD("gpu/cpu", "views whose leaves gave the same as the last time", 1);
    test.TreePieces = kept ? 0 : (tree.GroupCount + 3) / 4;
    test.LoosePieces = (runs[0].Count + 63) / 64;
    const uint32_t pieces = test.TreePieces + test.LoosePieces;
    ShareWork(TestPiece, pieces, pieces > 6);
    if (!kept) {
        seen->Leaves.assign(test.Found[0].begin(), test.Found[0].end());
        seen->Leaves.insert(seen->Leaves.end(), test.Found[1].begin(), test.Found[1].end());
        seen->TreeSerial = tree.Serial;
        seen->Picture = picture;
        seen->Query = query;
    }
    seen->Index.clear();
    seen->Results.clear();
    const auto put = [seen](uint32_t found) {
        seen->Index.push_back(found >> 8 & 0x1fffff);
        seen->Results.push_back(uint8_t(found));
    };
    // the first list's in the order of their records, by a bit for each record
    static std::vector<uint32_t> marks;
    static std::vector<uint8_t> results;
    marks.assign((runs[0].Limit + 31) / 32, 0);
    if (results.size() < runs[0].Limit)
        results.resize(runs[0].Limit);
    for (const std::vector<uint32_t>* found : {&seen->Leaves, &test.FoundLoose[0], &test.FoundLoose[1]})
        for (const uint32_t one : *found) {
            const uint32_t index = one >> 8 & 0x1fffff;
            if (index >= runs[0].Limit)
                continue;
            marks[index >> 5] |= 1u << (index & 31);
            results[index] = uint8_t(one);
        }
    for (uint32_t word = 0; word < marks.size(); word++)
        for (uint32_t left = marks[word]; left; left &= left - 1) {
            const uint32_t index = word * 32 + __builtin_ctz(left);
            put(index << 8 | results[index]);
        }
    seen->Ranges[0] = {0, int32_t(seen->Index.size())};
    // the few records of the other lists
    for (uint32_t list = 1; list < 5; list++) {
        std::vector<uint32_t>& found = test.FoundLoose[0];
        found.clear();
        for (uint32_t i = 0; runs[list].Limit && i < runs[list].Count; i += 16)
            TestRun(test, runs[list], i, list, 0, &found);
        seen->Ranges[list] = {int32_t(seen->Index.size()), int32_t(found.size())};
        for (const uint32_t one : found)
            put(one);
    }
    // the next view's occluders are noted from nothing
    GHideUses.clear();
    const uint32_t tested = test.Tested[0] + test.Tested[1], hidden = test.Hidden[0] + test.Hidden[1];
    CENSUS_ADD("gpu/cpu", "records tested for the main view", tested);
    CENSUS_ADD("gpu/cpu", "records found visible", seen->Index.size());
    CENSUS_ADD("gpu/cpu", "records hidden by the occluders", hidden);
    CENSUS_ADD("gpu/cpu", "triangles of occluders", GHideTriangles);
    static uint32_t views;
    if (views++ % 600 < 2)
        vita::Log("visibility: %u seen of %u records (%u loose), %u tested one by one, %u hidden, by %u triangles in %u parts (%u off the picture) in %u us, all in %u us%s", unsigned(seen->Index.size()), unsigned(runs[0].Limit), unsigned(runs[0].Count),
                  unsigned(tested), unsigned(hidden), unsigned(GHideTriangles), unsigned(GHideTriangles ? GHideWork.size() : 0), unsigned(GHideSkipped), unsigned(GHideTime), unsigned(sceKernelGetProcessTimeWide() - start), kept ? ", leaves as before" : "");
    GHideTriangles = GHideSkipped = 0;
    GHideTime = 0;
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
// in video memory until it ran out (hardware tests 2 and 3: gpu crash in loading). With the gpu idle (glFinish) four
// collection cycles free them at once (Delta Squad's ReleaseFreed). Done at a present: after textures were destroyed
// (a movie's end, a level's unload), and when video memory is low (at most every 2 s).
std::set<HostTexture*> GStaying; // those it moved into the game heap's
extern "C" int garbage_collector(unsigned int args, void* arg);
size_t GReleaseBytes; // destroyed since the last release
void ReleaseFreedWhenDue()
{
    static unsigned long long lastLow;
    const unsigned long long now = sceKernelGetProcessTimeWide();
    bool due = GReleaseBytes > 2 * 1024 * 1024;
    if (!due && now - lastLow > 2000000) {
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
    if (after > before + 256 * 1024 || afterMain > beforeMain + 256 * 1024 || after < 8 * 1024 * 1024)
        vita::Log("released freed memory: cdram %u -> %u KB free, main %u -> %u KB free", unsigned(before / 1024), unsigned(after / 1024),
                  unsigned(beforeMain / 1024), unsigned(afterMain / 1024));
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
    DropRim(texture);
    GKeptText.erase(std::remove(GKeptText.begin(), GKeptText.end(), texture), GKeptText.end());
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
    if (texture->DepthData) {
        // (textures that read it keep the pointer, so the record stays)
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
    GStandInMainBytes -= texture->StandInMain;
    if (texture->Page) {
        GPages.erase(texture->Page);
        CENSUS_HOLD("gpu/pages", "textures with a page", -1);
    }
    if (texture->SmallId) {
        if (texture->SmallLent) {
            std::swap(texture->Id, texture->SmallId);
            texture->Lent = texture->SmallLent;
            LeaveLent(texture);
            std::swap(texture->Id, texture->SmallId);
        }
        ForgetUnits(texture->SmallId);
        glDeleteTextures(1, &texture->SmallId);
        GTextureBytes -= texture->SmallBytes;
        FormatBucket(texture) -= texture->SmallBytes;
    }
    if (texture->Id) {
        ForgetUnits(texture->Id);
        glDeleteTextures(1, &texture->Id);
    }
    GTextures.erase(texture);
    delete texture;
}

// a freed buffer's index buffer, converted vertices and in place record let go of (its entry in GIndices stays, empty: a
// draw keeps a pointer to the last one)
void ForgetBuffer(uint64_t id)
{
    if (!id)
        return;
    const auto indices = GIndices.find(id);
    if (indices != GIndices.end() && indices->second.Buffer) {
        glDeleteBuffers(1, &indices->second.Buffer);
        indices->second = KeptIndices();
    }
    bool waited = false;
    CENSUS_ADD("gpu/memory", "kept vertex copies looked through for a freed buffer", GVertices.size());
    for (auto at = GVertices.begin(); at != GVertices.end();) {
        if (std::get<0>(at->first) != id) {
            ++at;
            continue;
        }
        if (at->second.Data) {
            if (!waited) {
                CENSUS_ADD("gpu/memory", "freed buffers whose vertex copies made the whole gpu be waited for", 1);
                FinishAll();
                waited = true;
            }
            vglFree(at->second.Data);
            GKeptEpoch++;
            GBufferBytes -= at->second.Bytes;
        }
        at = GVertices.erase(at);
    }
    const std::lock_guard<std::mutex> guard(GPlacedLock);
    GFoundPlaced[id & 255] = {};
    GPlaced.erase(id);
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

// port (vita hardware test 9: the intro's planes cost the gpu thread 14 ms a frame in copies): a movie plane (one byte texels,
// handed on from its own memory, D3D.cpp UploadLevels) is read by the gpu where bink wrote it, in the game block the gpu has
// mapped. the first upload makes vitaGL's texture (its format); later ones only point it at the plane. the d3d layer's
// BlockUntilNotBusy waits for the gpu's fence before bink writes the buffer again (VitaSubmit.cpp UploadTaken)
static bool ReadInPlace(HostTexture* texture, uint32_t level, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    if (!InPlaceOn() || level || !texture->Filled || texture->Levels != 1 || texture->Target != GL_TEXTURE_2D || TexelBytes(texture->Desc.Format) != 1 ||
        texture->TargetMade || texture->Lent || texture->Page || (rowBytes & 15) || (reinterpret_cast<uintptr_t>(data) & 15) || width < 64 || !InGpuPools(data))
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
    // movie planes (one byte, 640 wide or more): how the first ones go up (hardware test 3: the opening movie was one yellow)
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
        // a level that is there already is filled in place: new storage each frame churns the gpu's heap
        if (level < texture->Levels)
            glTexSubImage2D(target, static_cast<GLint>(level), 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_ALPHA,
                            GL_UNSIGNED_BYTE, data);
        else
            glTexImage2D(target, static_cast<GLint>(level), GL_ALPHA, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_ALPHA,
                         GL_UNSIGNED_BYTE, data);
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
        if (level < texture->Levels && texture->Target == GL_TEXTURE_2D)
            glTexSubImage2D(target, static_cast<GLint>(level), 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_RGBA,
                            GL_UNSIGNED_BYTE, pixels.data());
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

// --- textures read from their files when drawn with ---
// a level's textures are all loaded with it, and most are never on screen (the menu draws 23 of its 64 MB). those a pack
// holds as plain levels stay there until a draw wants them.

std::map<uint32_t, TexturePage> GPagePlaces; // gpu thread only, by request number
struct PageRequest {
    uint32_t Number;
    TexturePage Page;
};
std::mutex GPageLock;
std::deque<PageRequest> GPageRequests;
struct PageResult {
    uint32_t Number;
    void* Data;
    size_t Bytes;
};
std::deque<PageResult> GPageResults;
size_t GPageResultBytes; // of the results waiting (under GPageLock)
SceUID PageSemaphore(int which)
{
    static const SceUID made[3] = {sceKernelCreateSema("pages wanted", 0, 0, 0x7fffffff, nullptr),
                                   sceKernelCreateSema("pages taken", 0, 0, 0x7fffffff, nullptr),
                                   sceKernelCreateSema("pages given", 0, 0, 0x7fffffff, nullptr)};
    return made[which];
}
uint32_t GPagesRead, GPagesDropped;     // since the last log line

// what the page reader does, for the log when nothing comes: 0 reads, 1 waits for room in the results, 2 waits for a request
std::atomic<int> GReaderState{2};
std::atomic<unsigned long long> GReaderSince{0};
void ReaderIs(int state)
{
    GReaderState = state;
    GReaderSince = sceKernelGetProcessTimeWide();
}

uint32_t TakePageRequest(TexturePage* page)
{
    // no more than the frames take in a little while (a level's first picture had a hundred waiting); the results are in
    // newlib's heap, which has little to spare
    constexpr size_t MostWaiting = 24, MostWaitingBytes = 4 * 1024 * 1024;
    for (;;) {
        {
            const std::lock_guard<std::mutex> guard(GPageLock);
            if (GPageResults.size() < MostWaiting && GPageResultBytes < MostWaitingBytes)
                break;
        }
        ReaderIs(1);
        // (woken when the gpu thread takes one; the timeout only guards against a lost post)
        SceUInt timeout = 100000;
        sceKernelWaitSema(PageSemaphore(1), 1, &timeout);
    }
    ReaderIs(2);
    for (;;) {
        sceKernelWaitSema(PageSemaphore(0), 1, nullptr);
        const std::lock_guard<std::mutex> guard(GPageLock);
        if (GPageRequests.empty())
            continue;
        ReaderIs(0);
        // the one that lies closest after the last in the file: its neighbours are unpacked with it
        static uint32_t lastFile, lastPos;
        const auto distance = [](const PageRequest& one) {
            return one.Page.File != lastFile ? 0xffffffffu : one.Page.Level[0].Pos - lastPos; // (those before it wrap to far away)
        };
        const auto next = std::min_element(GPageRequests.begin(), GPageRequests.end(), [&](const PageRequest& x, const PageRequest& y) { return distance(x) < distance(y); });
        const PageRequest request = *next;
        GPageRequests.erase(next);
        lastFile = request.Page.File;
        lastPos = request.Page.Level[0].Pos;
        *page = request.Page;
        return request.Number;
    }
}

std::atomic<bool> GPagesAwaited{false}; // the gpu thread waits for pages (a level's first frames): GivePage wakes it

void GivePage(uint32_t request, void* data, size_t bytes)
{
    {
        const std::lock_guard<std::mutex> guard(GPageLock);
        GPageResults.push_back({request, data, data ? bytes : 0});
        GPageResultBytes += data ? bytes : 0;
    }
    if (GPagesAwaited)
        sceKernelSignalSema(PageSemaphore(2), 1);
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
            host::FreePhysicalBlock(item.first);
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

// an uploaded texture moved out of vitaGL's memory, which the targets need: a page into what is free anywhere (it can be read again), another
// (stays) into the game heap's idle memory until the game wants it
bool GNoIdle; // the last one found no such memory
bool LendTexture(HostTexture* texture, bool stays)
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
    void* block = stays ? host::LendStayingBlock(bytes) : host::LendVideoBlock(bytes);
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
    if (stays)
        vglLazyFree(head->Data);
    else
        vglFree(head->Data);
    head->Data = block;
    texture->Lent = block;
    if (stays)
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
        // (a page's whole levels read again were lent when they were read; LendTexture passes over those. those uploaded at
        // the load, as all kept textures, are lent as before: dropped first when the game takes the memory back)
        if (!texture->Restless && LendTexture(texture, true))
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
    // (each try waits for the gpu: once a frame, or again when a page went up since, which can give way)
    static uint32_t tried = ~0u, changes;
    if (tried == GFrame && (changes == GRoomChanges || !PagePressure()))
        return false;
    tried = GFrame;
    changes = GRoomChanges;
    if (FreeKeptBlock(bytes + 4096)) {
        FinishAll();
        Collect();
        if (fits())
            return true;
    }
    LendTextures(~size_t(0), 2);
    DropOldPages(bytes * 2 + 4 * 1024 * 1024, 2);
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
    const bool lent = best->LentTarget;
    best->LentTarget = true;
    DropTarget(best);
    if (!lent) {
        const uint8_t none[4] = {};
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, best->Id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, none);
        best->LentTarget = false;
    }
}

// memory for a large target when vitaGL has no room left for it; null when it has, or when nobody else does
void* SpareTarget(size_t bytes)
{
    // (its free memory can be in pieces too small: after a target found none, this comes first)
    const bool waits = GTargetWaits && GFrame - GTargetWaits < 600;
    if (bytes < 1024 * 1024 || (!waits && VideoFree() >= bytes + 1024 * 1024))
        return nullptr;
    if (void* block = host::LendSpareBlock(bytes))
        return block;
    DropIdleTarget(bytes);
    return nullptr;
}

// a texture's memory given back; its small levels stand in again
void DropPage(HostTexture* texture)
{
    CENSUS_ADD("gpu/pages", "bytes of pages dropped", texture->Bytes);
    // (what draws gave for it before is gone)
    GTexturesAt++;
    LeaveLent(texture);
    ForgetUnits(texture->Id);
    glDeleteTextures(1, &texture->Id);
    GTextureBytes -= texture->Bytes;
    FormatBucket(texture) -= texture->Bytes;
    GReleaseBytes += texture->Bytes;
    if (texture->DrawnWindow) {
        GEverDrawnBytes -= texture->Bytes;
        texture->DrawnWindow = 0;
    }
    texture->Id = texture->SmallId;
    texture->Lent = texture->SmallLent;
    texture->SmallLent = nullptr;
    texture->Levels = texture->SmallLevels;
    texture->Bytes = texture->SmallBytes;
    // (what lending copies is worked out from it)
    texture->TopWidth = texture->SmallTopWidth;
    texture->TopHeight = texture->SmallTopHeight;
    texture->SmallId = 0;
    texture->SmallBytes = 0;
    texture->Filled = texture->Levels != 0;
    if (!texture->Id)
        glGenTextures(1, &texture->Id);
    texture->WrapS = texture->WrapT = texture->Mag = texture->Min = -1;
    texture->PageIn = false;
    CENSUS_ADD("gpu/upload", "textures dropped, to be read again", 1);
    CENSUS_ADD("gpu/pages", "pages dropped", 1);
    GPagesDropped++;
    GSet.Known = false;
}

// textures moved out of vitaGL's memory and pages dropped for something that found no room; false when nothing could go
bool RoomForVideo(size_t bytes)
{
    if (!PagePressure())
        return false;
    CENSUS_SCOPE("gpu/memory", "room made for a depth target that found none (textures lent, pages dropped)");
    LendTextures(~size_t(0), 2);
    const size_t dropped = DropOldPages(bytes + 2 * 1024 * 1024, 2);
    FinishAll();
    Collect();
    static int told;
    if (told++ < 20)
        vita::Log("a depth target found no memory: %u KB of pages dropped for it", unsigned(dropped / 1024));
    return true;
}

size_t PageBytesIn()
{
    size_t bytes = 0;
    for (const auto& page : GPages)
        bytes += page.second->PageIn ? page.second->Bytes : 0;
    return bytes;
}

// dev aid: EDAY_NO_PAGE_PRESSURE=1 drops pages by age alone and tries for room once a frame, as before
bool PagePressure()
{
    static const bool off = std::getenv("EDAY_NO_PAGE_PRESSURE") != nullptr;
    return !off;
}

// a page registered in the last frames: the load under way (or just done) wants it, so it goes only when nothing else frees enough.
// dev aid: EDAY_NO_LOAD_GUARD=1 lets them go first as the others (round 4)
bool PageOfLoad(const HostTexture* texture)
{
    constexpr uint32_t LoadFrames = 120;
    static const bool off = std::getenv("EDAY_NO_LOAD_GUARD") != nullptr;
    return !off && PagePressure() && !texture->PageUsed && GFrame - texture->PageRegistered < LoadFrames;
}

// whether a page may go now: its whole levels are in (not still on their way as uploads: those would land in its stand-in) and it
// was not drawn with in the last age frames, or no draw read it yet
bool PageMayGo(uint32_t number, const HostTexture* texture, uint32_t age, bool unused)
{
    return texture->PageIn && (GFrame - texture->PageDrawn >= age || (unused && !texture->PageUsed)) && texture->Levels >= GPagePlaces[number].Levels;
}

// the textures longest not drawn with dropped, until bytes are free of them; none that was drawn in the last age frames. those no
// draw read since they went up go first and whatever their age: a load uploads all of a cell's textures in one frame
size_t DropOldPages(size_t bytes, uint32_t age, bool unused)
{
    std::vector<HostTexture*> in;
    unused = unused && PagePressure();
    for (const auto& page : GPages)
        if (PageMayGo(page.first, page.second, age, unused))
            in.push_back(page.second);
    // (stable: of a load's, all of one frame, the first registered go first. the load's own go last)
    std::stable_sort(in.begin(), in.end(), [unused](const HostTexture* a, const HostTexture* b) {
        if (PageOfLoad(a) != PageOfLoad(b))
            return !PageOfLoad(a);
        if (unused && a->PageUsed != b->PageUsed)
            return !a->PageUsed;
        return a->PageDrawn < b->PageDrawn;
    });
    size_t dropped = 0;
    for (HostTexture* texture : in) {
        if (dropped >= bytes)
            break;
        dropped += texture->Bytes;
        CENSUS_ADD("gpu/pages", "pages dropped that no draw had read (memory short)", texture->PageUsed ? 0 : 1);
        DropPage(texture);
    }
    return dropped;
}

bool PieceDrop()
{
    static const bool off = std::getenv("EDAY_NO_PIECE_DROP") != nullptr;
    return !off && PagePressure();
}

// pages side by side in vitaGL's memory dropped until one piece of bytes is free there: a target wants one piece, and pages dropped
// by age alone left holes of one texture each (r7: 61 MB free, none of 4 MB, every page dropped and every later read refused).
// the free pieces are found by taking them; the run of free pieces and pages that makes the piece with the fewest page bytes goes,
// the load's own pages only when no other run does. 0 when no run makes it (dropping more would not either).
// dev aid: EDAY_NO_PIECE_DROP=1 drops by age as before, up to before bytes
size_t DropForPiece(size_t bytes, uint32_t age, size_t before)
{
    if (!PieceDrop())
        return DropOldPages(before, age);
    CENSUS_SCOPE("gpu/memory", "pages side by side dropped for one piece (DropForPiece)");
    struct Place {
        uintptr_t At, End;
        HostTexture* Page; // null: free
    };
    std::vector<Place> places;
    glActiveTexture(GL_TEXTURE0);
    for (const auto& page : GPages) {
        HostTexture* texture = page.second;
        if (texture->Lent || !PageMayGo(page.first, texture, age, true))
            continue;
        glBindTexture(GL_TEXTURE_2D, texture->Id);
        const VglTextureHead* head = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
        const size_t room = TextureRoom(texture);
        if (head->Data)
            places.push_back({reinterpret_cast<uintptr_t>(head->Data), reinterpret_cast<uintptr_t>(head->Data) + (room ? room : texture->Bytes), texture});
    }
    GSet.Known = false;
    if (places.empty())
        return 0;
    // (what the gpu still holds is let go of first; a piece under 16 KB is not looked for, the walk passes over such gaps)
    constexpr size_t Piece = 0x4000;
    FinishAll();
    Collect();
    {
        std::vector<void*> taken;
        for (vglMemType type : {VGL_MEM_VRAM, VGL_MEM_RAM})
            for (size_t size = size_t(16) << 20; size >= Piece;) {
                void* block = vglAlloc(static_cast<uint32_t>(size), type);
                if (!block) {
                    size /= 2;
                    continue;
                }
                taken.push_back(block);
                places.push_back({reinterpret_cast<uintptr_t>(block), reinterpret_cast<uintptr_t>(block) + size, nullptr});
            }
        for (void* block : taken)
            vglFree(block);
    }
    std::sort(places.begin(), places.end(), [](const Place& a, const Place& b) { return a.At < b.At; });
    // the cheapest run: free pieces and pages with no more than a small gap between them (anything else there stays)
    const size_t need = bytes + 64 * 1024;
    size_t bestFirst = 0, bestLast = 0, bestCost = ~size_t(0);
    for (int withLoad = 0; withLoad < 2 && bestCost == ~size_t(0); withLoad++) {
        const auto passable = [&](size_t i) { return !places[i].Page || withLoad || !PageOfLoad(places[i].Page); };
        size_t first = 0, cost = 0;
        for (size_t last = 0; last < places.size(); last++) {
            if (!passable(last) || (last > first && places[last].At > places[last - 1].End + Piece)) {
                first = last + (passable(last) ? 0 : 1);
                cost = 0;
                if (first > last)
                    continue;
            }
            cost += places[last].Page ? places[last].End - places[last].At : 0;
            // (the front of the run goes while the rest still makes the piece)
            while (first < last && places[last].End - places[first + 1].At >= need) {
                cost -= places[first].Page ? places[first].End - places[first].At : 0;
                first++;
            }
            if (places[last].End - places[first].At >= need && cost < bestCost) {
                bestCost = cost;
                bestFirst = first;
                bestLast = last;
            }
        }
    }
    static int told;
    if (bestCost == ~size_t(0)) {
        if (told++ < 20)
            vita::Log("no run of free memory and pages makes a piece of %u KB: no page dropped for it", unsigned(bytes / 1024));
        return 0;
    }
    size_t dropped = 0;
    unsigned pages = 0;
    for (size_t i = bestFirst; i <= bestLast; i++)
        if (places[i].Page && places[i].Page->PageIn) {
            dropped += places[i].Page->Bytes;
            pages++;
            CENSUS_ADD("gpu/pages", "pages dropped that no draw had read (memory short)", places[i].Page->PageUsed ? 0 : 1);
            DropPage(places[i].Page);
        }
    FinishAll();
    Collect();
    if (told++ < 20)
        vita::Log("a piece of %u KB made: %u pages side by side dropped (%u KB)", unsigned(bytes / 1024), pages, unsigned(dropped / 1024));
    return dropped;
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
    LendTextures(~size_t(0), 2);
    DropOldPages(bytes + 2 * 1024 * 1024, 2);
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
        blocks[0] = static_cast<uint8_t*>(host::LendVideoBlock(texels * 5 + 15));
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
    for (HostTexture* depth : GDepths)
        if (!depth->Lent && MoveDepth(depth, true))
            vita::Log("depth target %ux%u moved to the level geometry's memory", unsigned(depth->Desc.Width), unsigned(depth->Desc.Height));
}

// the textures in the game heap's memory copied back out of it, a whole piece of it at a time, as many as vitaGL has room for
void ReturnStaying()
{
    std::map<const void*, std::pair<size_t, std::vector<HostTexture*>>> pieces;
    for (HostTexture* texture : GStaying)
        if (texture->Lent)
            if (const void* piece = host::StayingPiece(texture->Lent)) {
                auto& in = pieces[piece];
                in.first += TextureRoom(texture);
                in.second.push_back(texture);
            }
    for (const auto& piece : pieces) {
        if (VideoFree() < piece.second.first + 3 * 1024 * 1024)
            continue;
        for (HostTexture* texture : piece.second.second)
            if (!ReturnTexture(texture, false))
                break;
    }
}

// the game's heap comes near its end: one piece of it given back, not all. (all of it in a frame that had no room for the targets
// elsewhere was all of it again the next frame, and a black picture for good)
void GiveBackPiece()
{
    size_t size = 0;
    const uint8_t* const base = static_cast<const uint8_t*>(host::ArenaPiece(&size));
    if (!base)
        return;
    const auto in = [&](const void* at) { return at && at >= base && at < base + size; };
    unsigned targets = 0, depths = 0, textures = 0;
    const std::set<HostTexture*> all = GTargets;
    for (HostTexture* target : all) {
        if (!in(target->Lent))
            continue;
        if (target->DepthData) {
            DropDepth(target, false);
            depths++;
        } else if (target->LentTarget) {
            DropTarget(target);
            targets++;
        }
    }
    for (const auto& page : GPages)
        if (page.second->PageIn && (in(page.second->Lent) || in(page.second->SmallLent))) {
            DropPage(page.second);
            textures++;
        }
    const std::set<HostTexture*> staying = GStaying;
    for (HostTexture* texture : staying)
        if (in(texture->Lent) && !texture->DepthData && !texture->LentTarget) {
            if (MustFit(TextureRoom(texture)) && ReturnTexture(texture, false))
                textures++;
        }
    FinishAll();
    FreeLent(true);
    vita::Log("%u KB of the game heap given back: %u targets, %u depth targets and %u textures were in it", unsigned(size / 1024), targets, depths, textures);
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
    for (const auto& page : GPages)
        if (page.second->PageIn && (page.second->Lent || page.second->SmallLent))
            DropPage(page.second);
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

// a page's stand-in moved to vitaGL's main memory: each sat between two whole textures in video memory, so pages dropped left holes
// no larger than one texture, and a 4 MB target found none in 60 MB free (r7). a stand-in is a few KB and drawn only while its page
// is out. dev aid: EDAY_NO_STANDIN_MOVE=1 leaves them in video memory
size_t GStandInMainBytes;
void MoveStandIn(HostTexture* texture)
{
    constexpr size_t MostInMain = 6 * 1024 * 1024; // (vitaGL's main memory is ~16 MB and has other uses)
    static const bool off = std::getenv("EDAY_NO_STANDIN_MOVE") != nullptr;
    if (off || texture->Lent || texture->StandInMain || !texture->Levels || texture->Target != GL_TEXTURE_2D)
        return;
    const size_t bytes = TextureRoom(texture);
    if (!bytes || GStandInMainBytes + bytes > MostInMain)
        return;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->Id);
    VglTextureHead* head = HeadOf(vglGetGxmTexture(GL_TEXTURE_2D));
    if (!head->Data || sceGxmTextureGetData(&head->Gxm) != head->Data)
        return;
    void* block = vglAlloc(static_cast<uint32_t>(bytes), VGL_MEM_RAM);
    if (!block)
        return;
    CENSUS_ADD("gpu/pages", "stand-ins moved to vitaGL's main memory", 1);
    // (vitaGL may have the gpu copy levels into place; no draw read it yet, as LendTexture's unkept case)
    sceGxmTransferFinish();
    sceDmacMemcpy(block, head->Data, bytes);
    sceGxmTextureSetData(&head->Gxm, block);
    vglFree(head->Data);
    // (vitaGL's own block: it frees it with the texture, as ReturnTexture's)
    head->Data = block;
    GStandInMainBytes += bytes;
    texture->StandInMain = bytes;
}

uint32_t GPageNumber; // the last texture given a place in a file
void SetTexturePage(Texture handle, const TexturePage& page)
{
    HostTexture* texture = static_cast<HostTexture*>(handle);
    GTexturesAt++;
    if (texture->Page) {
        GPages.erase(texture->Page);
        CENSUS_HOLD("gpu/pages", "textures with a page", -1);
    }
    texture->Page = ++GPageNumber;
    GPages[texture->Page] = texture;
    GPagePlaces[texture->Page] = page;
    CENSUS_ADD("gpu/pages", "pages registered", 1);
    CENSUS_HOLD("gpu/pages", "textures with a page", 1);
    if (!page.Whole)
        return;
    // the levels uploaded so far are the stand-in, the whole ones come as uploads next into a texture of their own. it is
    // in as if it were read, and as new as one just drawn with (those not drawn with since go first)
    if (texture->Levels) {
        MoveStandIn(texture);
        texture->SmallId = texture->Id;
        texture->SmallLent = texture->Lent;
        texture->Lent = nullptr;
        texture->SmallLevels = texture->Levels;
        texture->SmallBytes = texture->Bytes;
        texture->SmallTopWidth = texture->TopWidth;
        texture->SmallTopHeight = texture->TopHeight;
        glGenTextures(1, &texture->Id);
    }
    if (texture->DrawnWindow) {
        GEverDrawnBytes -= texture->Bytes;
        texture->DrawnWindow = 0;
    }
    GUnlent.erase(texture);
    texture->Levels = 0;
    texture->Bytes = 0;
    texture->Filled = false;
    texture->WrapS = texture->WrapT = texture->Mag = texture->Min = -1;
    texture->PageIn = true;
    texture->PageAsked = false;
    texture->PageDrawn = GFrame;
    texture->PageRegistered = GFrame;
    texture->PageUsed = false;
    GRoomChanges++;
    GSet.Known = false;
}

// a read texture's levels uploaded. false when there is no room (its small levels stay, and a later draw asks again)
bool FillPage(HostTexture* texture, const uint8_t* data)
{
    const TexturePage& page = GPagePlaces[texture->Page];
    CENSUS_SCOPE("gpu/upload", "textures read from their files put in");
    size_t bytes = 0;
    for (uint32_t i = 0; i < page.Levels; i++)
        bytes += page.Level[i].Bytes;
    // it only passes through vitaGL's memory, each level beside the ones before it, on its way to the idle memory (a vita has less free
    // there than the reserve once the targets are made: nothing was ever read)
    if (GTargetWaits && GFrame - GTargetWaits < 40)
        return false;
    // (and leaves some for what cannot wait: shaders, vertices)
    const size_t passing = bytes * 5 / 2 + 1536 * 1024;
    if (VideoFree() < passing) {
        LendTextures(~size_t(0), 2);
        DropOldPages(bytes, 30);
        FinishAll();
        Collect();
        if (VideoFree() < passing && texture->Levels)
            return false;
    }
    if (texture->Levels) {
        texture->SmallId = texture->Id;
        texture->SmallLent = texture->Lent;
        texture->Lent = nullptr;
        texture->SmallLevels = texture->Levels;
        texture->SmallBytes = texture->Bytes;
        texture->SmallTopWidth = texture->TopWidth;
        texture->SmallTopHeight = texture->TopHeight;
        glGenTextures(1, &texture->Id);
    }
    if (texture->DrawnWindow) {
        GEverDrawnBytes -= texture->Bytes;
        texture->DrawnWindow = 0;
    }
    texture->Levels = 0;
    texture->Bytes = 0;
    texture->Filled = false;
    texture->WrapS = texture->WrapT = texture->Mag = texture->Min = -1;
    for (uint32_t i = 0; i < page.Levels; i++) {
        const uint32_t faces = std::max(page.Faces, 1u);
        for (uint32_t face = 0; face < faces; face++)
            UploadTexture(texture, i, face, data + page.Level[i].Bytes / faces * face, page.Level[i].RowBytes, page.Level[i].Width, page.Level[i].Height);
        data += page.Level[i].Bytes;
    }
    texture->PageIn = true;
    texture->PageUsed = true;
    GUnlent.erase(texture);
    LendTexture(texture, false);
    GPagesRead++;
    GSet.Known = false;
    return true;
}

// what the reading thread has ready, at most about bytes of it
uint32_t GPagesOut;      // asked for and not here yet
bool GHideFrame;         // the frame about to be shown was drawn with small levels

unsigned long long GPageInAt; // when a result was last taken (put in, or let go of)
bool GPagesHeldBack;           // the first result waits for room (FillPage refused it)

// false when the first waiting result found no room: it stays first (read once, not again) and the rest wait behind it
bool TakePages(size_t most)
{
    // dev aid: EDAY_PAGE_REREAD=1 lets a result that found no room go and asks for it again 60 frames later (round 4: the reader
    // read the same textures again and again while a target waited, and none went in)
    static const bool reread = std::getenv("EDAY_PAGE_REREAD") != nullptr;
    GPagesHeldBack = false;
    for (size_t taken = 0; taken < most;) {
        PageResult result;
        {
            const std::lock_guard<std::mutex> guard(GPageLock);
            if (GPageResults.empty())
                return true;
            result = GPageResults.front();
            GPageResults.pop_front();
            GPageResultBytes -= result.Bytes;
        }
        const auto found = GPages.find(result.Number);
        if (found != GPages.end()) {
            HostTexture* texture = found->second;
            // (one that could not be read is asked for again ten seconds later)
            if (result.Data && !texture->PageIn && !FillPage(texture, static_cast<const uint8_t*>(result.Data))) {
                // (nor will the next ones fit, and each try waits for the gpu)
                if (!reread) {
                    CENSUS_ADD("gpu/pages", "results held back: no room for them yet (not read again)", 1);
                    const std::lock_guard<std::mutex> guard(GPageLock);
                    GPageResults.push_front(result);
                    GPageResultBytes += result.Bytes;
                    GPagesHeldBack = true;
                    return false;
                }
                texture->PageAgain = GFrame + 60;
                taken = most;
            }
            texture->PageAsked = false;
            if (!result.Data)
                texture->PageAgain = GFrame + 600;
            taken += texture->Bytes;
        }
        sceKernelSignalSema(PageSemaphore(1), 1);
        GPagesOut--;
        GPageInAt = sceKernelGetProcessTimeWide();
        std::free(result.Data);
    }
    return true;
}

// a line when pages were asked for and none came in for a second: what the reader and this thread wait on
void TellPagesStuck(unsigned long long now)
{
    static unsigned long long toldAt;
    static unsigned told;
    if (!GPagesOut) {
        GPageInAt = now;
        return;
    }
    if (now - GPageInAt < 1000000 || now - toldAt < 1000000 || told >= 40)
        return;
    toldAt = now;
    told++;
    size_t requests, results, resultBytes;
    {
        const std::lock_guard<std::mutex> guard(GPageLock);
        requests = GPageRequests.size();
        results = GPageResults.size();
        resultBytes = GPageResultBytes;
    }
    static const char* const states[] = {"reading a file", "waiting for room among the results", "waiting for a request"};
    const int state = std::clamp(GReaderState.load(), 0, 2);
    vita::Log("texture pages: %u asked and none put in for %u ms; %u requests not taken, %u results (%u KB) waiting%s; the reader is %s for %u ms%s",
              unsigned(GPagesOut), unsigned((now - GPageInAt) / 1000), unsigned(requests), unsigned(results), unsigned(resultBytes / 1024),
              GPagesHeldBack ? ", the first held back for room" : "", states[state], unsigned((now - GReaderSince.load()) / 1000),
              GTargetWaits && GFrame - GTargetWaits < 40 ? " (a target waits for room: no page goes in meanwhile)" : "");
}

namespace {
// a draw reads the texture: asked for if it is not in
void WantPage(HostTexture* texture)
{
    texture->PageDrawn = GFrame;
    texture->PageUsed = true;
    if (texture->PageIn)
        return;
    CENSUS_ADD("gpu/pages", "draws with a stand-in (page not in)", 1);
    GStandInFrame = true;
    if (!texture->PageAsked && GFrame >= texture->PageAgain) {
        texture->PageAsked = true;
        const PageRequest request = {texture->Page, GPagePlaces[texture->Page]};
        {
            const std::lock_guard<std::mutex> guard(GPageLock);
            GPageRequests.push_back(request);
        }
        if (!GPagesOut++)
            GPageInAt = sceKernelGetProcessTimeWide();
        sceKernelSignalSema(PageSemaphore(0), 1);
    }
}

std::atomic<bool> GLevelShown{true};
std::atomic<bool> GLoadingScreenGone{false}; // the game's loading screen went (LevelShown): its first frames wait for asked textures


// dev aid: EDAY_SHADOW_PEEK=1 logs what the 256x256 format 36 targets (actor shadow maps) hold, a few times: the range of
// their first channel and how many texels left their clear. half floats, or one 32-bit float with EDAY_SHADOW_F32=1
void PeekShadowMaps()
{
    static const bool on = std::getenv("EDAY_SHADOW_PEEK") != nullptr;
    static int peeks;
    if (!on || peeks >= 6 || GFrame % 300 != 150)
        return;
    for (const HostTexture* target : GTargets) {
        if (target->Desc.Format != 36 || !target->TargetMade || !target->Filled || GFrame - target->TargetUsed > 2 || peeks >= 6)
            continue;
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, target->Id);
        SceGxmTexture* gxm = vglGetGxmTexture(GL_TEXTURE_2D);
        const void* data = sceGxmTextureGetData(gxm);
        const uint32_t base = sceGxmTextureGetFormat(gxm) & 0x9f000000u;
        const bool half = base == SCE_GXM_TEXTURE_BASE_FORMAT_F16F16F16F16;
        if (!data || (!half && base != SCE_GXM_TEXTURE_BASE_FORMAT_F32))
            continue;
        peeks++;
        FinishAll();
        const uint32_t width = target->Desc.Width, height = target->Desc.Height, stride = (width + 7) & ~7u;
        // the first channel of texel i; channel c of the first texel (an F32 has only red)
        const auto red = [data, half](size_t i) {
            if (half)
                return HalfToFloat(static_cast<const uint16_t*>(data)[i * 4]);
            float value;
            std::memcpy(&value, static_cast<const uint8_t*>(data) + i * 4, 4);
            return value;
        };
        const auto channel = [data, half, &red](int c) { return half ? HalfToFloat(static_cast<const uint16_t*>(data)[c]) : c ? 0.f : red(0); };
        const float first = red(0);
        float least = 1e30f, most = -1e30f;
        unsigned moved = 0, steps = 0;
        float lastValue = first;
        for (uint32_t y = 0; y < height; y++)
            for (uint32_t x = 0; x < width; x++) {
                const float value = red(size_t(y) * stride + x);
                least = std::min(least, value);
                most = std::max(most, value);
                moved += value != first;
                steps += value != lastValue;
                lastValue = value;
            }
        vita::Log("shadow map %u (%ux%u f36, %s): first texel %g %g %g %g; red from %g to %g, %u texels differ from the first, %u changes along rows", unsigned(target->Id),
                  unsigned(width), unsigned(height), half ? "half floats" : "one 32-bit float", double(first), double(channel(1)), double(channel(2)), double(channel(3)),
                  double(least), double(most), moved, steps);
    }
    GSet.Known = false;
}

void PagesAtPresent()
{
    PeekShadowMaps();
    CENSUS_SCOPE("gpu", "at a present: textures from files, programs made ready, memory lent");
    // places of textures that are gone
    if (GPagePlaces.size() > GPages.size() + 64)
        for (auto at = GPagePlaces.begin(); at != GPagePlaces.end();)
            at = GPages.count(at->first) ? std::next(at) : GPagePlaces.erase(at);
    // a level's first pictures wait for their textures, behind the loading screen's last one, and are not shown until they have them: at
    // a few frames a second they were seconds in coming
    static uint32_t warmAt, warmUntil, hideUntil;
    static unsigned long long lastPresent, waited;
    if (GStandInFrame)
        CENSUS_ADD("gpu/pages", "frames drawn with a stand-in", 1);
    GStandInFrame = false;
    // (fallout registers a cell's textures whole as it loads them: what is asked for in the first frames after the game's loading
    // screen went (LevelShown) is textures dropped before and drawn again. never a cell streamed in during play, never the
    // loading screen's own frames)
    if (GLoadingScreenGone.exchange(false))
        warmAt = GFrame + 30;
    if (GPagesOut && GFrame <= warmAt) {
        // (what comes into view a little later, as the title's logo after its fade, is waited for as well)
        warmUntil = GFrame + 60;
        hideUntil = GFrame + 8;
        waited = 0;
        warmAt = 0;
    }
    GaugeFrame();
    StepWarm(GLevelShown ? 2000000 : 12000);
    const unsigned long long now = sceKernelGetProcessTimeWide();
    // dev aid: EDAY_NO_TEXTURE_WAIT=1 lets them come in as they do later (vita3k 4652 crashes when one scene brings more than its
    // 16 staging buffers take)
    static const bool noWait = std::getenv("EDAY_NO_TEXTURE_WAIT") != nullptr;
    if (GPagesOut && GFrame <= warmUntil && waited < 5000000 && !noWait) {
        const unsigned long long before = waited;
        CENSUS_SCOPE("gpu/upload", "a level's first textures waited for");
        // dev aid: EDAY_OLD_PAGE_WAIT=1 looks every millisecond and waits out the five seconds, as before
        static const bool oldWait = std::getenv("EDAY_OLD_PAGE_WAIT") != nullptr;
        GPagesAwaited = true;
        while (GPagesOut && waited < 5000000) {
            // (one held back for room: nothing more goes in until the frames go on and make some)
            if (!TakePages(~size_t(0) / 2) && !oldWait) {
                vita::Log("waiting for the first textures: no room for what was read, %u still out; going on with stand-ins", unsigned(GPagesOut));
                waited = 5000000;
                break;
            }
            if (oldWait) {
                sceKernelDelayThread(1000);
            } else if (GPagesOut) {
                // (woken by the reader. one that gives nothing for a quarter second waits on something behind this thread, as
                // a game thread's upload into the full ring: the frames go on with stand-ins instead of five seconds of none)
                SceUInt timeout = 250000;
                if (sceKernelWaitSema(PageSemaphore(2), 1, &timeout) < 0) {
                    CENSUS_ADD("gpu/pages", "level start waits given up: no page came for 250 ms", 1);
                    vita::Log("waiting for the first textures: none came for 250 ms, %u still out after %u ms; going on with stand-ins (the 5000 next is the cap)",
                              unsigned(GPagesOut), unsigned((before + sceKernelGetProcessTimeWide() - now) / 1000));
                    waited = 5000000;
                    break;
                }
            }
            waited = before + sceKernelGetProcessTimeWide() - now;
        }
        GPagesAwaited = false;
        // (only until the level was shown once: a black frame later on would flash)
        GHideFrame = GFrame <= hideUntil;
        // (what it showed asks for more: until a frame has all it wants, or the five seconds are over)
        hideUntil = GHideFrame ? GFrame + 4 : hideUntil;
        warmUntil = std::max(warmUntil, GFrame + 4);
        vita::Log("waited %u ms for the first textures", unsigned(waited / 1000));
    }
    // (about a megabyte every 33 ms, however long the frames are)
    TakePages(1024 * 1024 * size_t(std::clamp<unsigned long long>((now - lastPresent) / 33000, 1, noWait ? 2 : 12)));
    lastPresent = sceKernelGetProcessTimeWide();
    TellPagesStuck(lastPresent);
    FreeLent(false);
    // (before the targets of a level are made: they need about as much)
    // (measured by taking it all, so every fourth frame only)
    static size_t free;
    if (GFrame % 4 == 0 || !free)
        free = VideoFree();
    if (free < 24 * 1024 * 1024) {
        // textures not drawn with for ten seconds give their memory back first (read again if they are wanted); then the
        // others are lent out of vitaGL's memory
        // (by age only: a loading screen's presents would let go of the cell being loaded, none of it drawn yet)
        if (DropOldPages(2 * 1024 * 1024, 600, false))
            free = 0;
        LendTextures(1024 * 1024, 4);
    }
    // the game comes near the end of its heap: what is lent of it goes back
    // dev aid: EDAY_GIVE_BACK=n does it every n seconds (with EDAY_LEND_CHECK: is it let go of for good?)
    static const int every = std::getenv("EDAY_GIVE_BACK") ? std::atoi(std::getenv("EDAY_GIVE_BACK")) : 0;
    static unsigned long long given;
    if (every) {
        host::CheckHeldPieces();
        if (now - given > every * 1000000ull) {
            given = now;
            GiveBackPiece();
        }
    }
    if (GCompileWaits || host::NewlibBack())
        TakeBackPages();
    else if (host::ArenaWanted())
        GiveBackPiece();
    GCompileWaits = false;
    // (a load is many seconds and few frames)
    while (!GKeptBlocks.empty() && GFrame - GKeptBlocks.front().Frame > 600) {
        vglLazyFree(GKeptBlocks.front().Data);
        GKeptBlocks.erase(GKeptBlocks.begin());
    }
    LendDepths();
}
}

Shader CreateShader(bool pixel, const void* code)
{
    static uint32_t next;
    HostShader* shader = new HostShader;
    shader->Pixel = pixel;
    shader->Id = ++next;
    std::copy_n(GShaderName, 2, shader->Name);
    if (GShaderPackageName) {
        shader->Package = GShaderPackageName;
        shader->Native = native::Family(GShaderPackageName, pixel);
    }
    const char* text = static_cast<const char*>(code);
    if (std::memcmp(text, "HLSL", 4) == 0) {
        shader->Hlsl = true;
        shader->Text = BinkCg(pixel, text);
        shader->Valid = true;
    } else {
        shader->Valid = xenos::ParseShader(code, &shader->Parsed) && !shader->Parsed.MemExport;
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

bool TakesCorners(Shader shader)
{
    const HostShader* vertex = static_cast<const HostShader*>(shader);
    return vertex && vertex->Valid && !vertex->Hlsl && vertex->Parsed.Corners;
}

bool OnCpu(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count)
{
    if (const HostShader* pixel = static_cast<const HostShader*>(state.PixelShader); pixel && pixel->Parsed.MemExport) {
        return true; // (the shaders here cannot write memory: TestView does what those that did are for)
    }
    return HideTakes(state, primitive, count, nullptr, 0, 0, [&](uint32_t i) { return start + i; });
}

bool OnCpu(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count)
{
    return HideTakes(state, primitive, count, nullptr, 0, 0, [&](uint32_t i) {
        return indexBytes == 2 ? uint32_t(static_cast<const uint16_t*>(indices)[i]) : static_cast<const uint32_t*>(indices)[i];
    });
}

bool OnCpu(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count, int32_t baseVertex)
{
    return HideTakes(state, primitive, count, &source, startIndex, uint32_t(baseVertex), [&](uint32_t i) {
        const uint16_t value = static_cast<const uint16_t*>(source.Data)[startIndex + i];
        return uint32_t(source.BigEndian ? __builtin_bswap16(value) : value) + uint32_t(baseVertex);
    });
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
        return;
    const VertexForm& form = FormFor(*program, state);
    if (GDirect.Taken) {
        const uint16_t* const order = InOrder(count);
        const MeshPlaces* const places = order ? FindMesh(*program, form, state) : nullptr;
        const bool set = order && ((places && GiveVertices(places->Vertex, places->Slots, places->Bases, places->Strides, static_cast<int32_t>(start))) ||
                                   SetDirectCopy(*program, form, state, start, count));
        if (set) {
            GPU_TALLY("gpu/direct", "draws with vertices in order", 1);
            SendDirectConstants(*program, GDirect.Current);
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
        return;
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
    if (vertices > 65536)
        return;
    const VertexForm& form = FormFor(*program, state);
    if (GDirect.Taken) {
        uint16_t* const to = static_cast<uint16_t*>(vglReserveUniformCircularPoolBuffer(count * 2));
        if (to && SetDirectCopy(*program, form, state, least, vertices)) {
            if (known)
                std::memcpy(to, indices, size_t(count) * 2);
            else
                for (uint32_t i = 0; i < count; i++)
                    to[i] = static_cast<uint16_t>(index(i) - least);
            GPU_TALLY("gpu/direct", "draws with copied indices", 1);
            SendDirectConstants(*program, GDirect.Current);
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

bool DrawIndexedBufferNow(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                          int32_t baseVertex)
{
    TellDraw("indexed buffer", state, startIndex, count, baseVertex);
    GDrawCount = count;
    GPU_TALLY("gpu/draw", "draws from kept buffers", 1);
    Timed all(0);
    PassTimed pass(state);
    // the last draw's entry when it is the same buffer (entries are never erased and their nodes do not move)
    static uint64_t lastId;
    static KeptIndices* lastKept;
    if (!lastKept || lastId != source.Id) {
        // (a kept block remembers its own)
        void** const known = GKept && GKept->Source.Id == source.Id ? &GKept->Backend[0] : nullptr;
        lastKept = known && *known ? static_cast<KeptIndices*>(*known) : &GIndices[source.Id];
        lastId = source.Id;
        if (known)
            *known = lastKept;
    }
    KeptIndices& kept = *lastKept;
    const bool fresh = !kept.Buffer || kept.Generation != source.Generation || kept.Size != source.Size;
    if (fresh && kept.Buffer && ++kept.Changes > 8)
        return false;
    GDirect.Wanted = !fresh && DirectPrimitive(primitive);
    Program* program = Prepare(state);
    GDirect.Wanted = false;
    if (!program || !count) {
        // (nothing sent: vitaGL has not given its textures to the gxm)
        GChain.Set = nullptr;
        return true;
    }
    Timed last(9);
    KeptMesh* own = GKept ? static_cast<KeptMesh*>(GKept->Backend[1]) : nullptr;
    if (own && own->Owner != GKept)
        own = nullptr;
    const bool ownGood = own && own->Of == program && own->Layout == state.Layout && own->Epoch == GKeptEpoch;
    const VertexForm& form = ownGood ? *own->Form : FormFor(*program, state);
    last.To(10);
    if (GDirect.Taken) {
        bool set = GChain.Plain && GShares.Streams && GChain.Form == &form && GChain.Base == baseVertex && GChain.FormDirect;
        if (!set) {
            const MeshPlaces* const places = ownGood ? &own->Places : FindMesh(*program, form, state);
            set = places && GiveVertices(places->Vertex, places->Slots, places->Bases, places->Strides, baseVertex);
            if (set && GKept && !ownGood) {
                if (!own)
                    GKept->Backend[1] = own = NewKeptMesh();
                // (making the mesh ready may have counted the epoch up)
                *own = {GKept, program, state.Layout, GKeptEpoch, &form, *places};
            }
            GPU_TALLY("gpu/direct", "kept sections whose vertices were known", ownGood);
            GChain.Form = set && GChain.Plain ? &form : nullptr;
            GChain.Base = baseVertex;
            GChain.FormDirect = true;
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
            VglBuffer* const buffer = reinterpret_cast<VglBuffer*>(uintptr_t(kept.Buffer));
            buffer->LastFrame = vgl_framecount;
            SendDirectConstants(*program, GDirect.Current);
            sceGxmDraw(gxm_context, GxmPrimitiveOf(primitive), SCE_GXM_INDEX_FORMAT_U16, buffer->Data + startIndex, count);
            return true;
        }
        GUsedProgram = 0;
        GDraws--;
        program = Prepare(state);
        if (!program)
            return true;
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
    if (!kept.Buffer)
        glGenBuffers(1, &kept.Buffer);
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
    // (the actor shadow maps are 32-bit float on the 360 and half floats here: what they start from, for the slate patches)
    if (colourTarget && (flags & 4) && colourTarget->Desc.Format == 36) {
        static int told;
        if (told++ < 6)
            vita::Log("clear of a %ux%u format 36 target (360: one 32-bit float): colour %g %g %g %g%s", unsigned(colourTarget->Desc.Width), unsigned(colourTarget->Desc.Height),
                      color ? double(color[0]) : 0., color ? double(color[1]) : 0., color ? double(color[2]) : 0., color ? double(color[3]) : 0., rect ? ", a part" : "");
    }
    // a clear of all of it leaves nothing of the old picture
    if (colourTarget && (flags & 4) && covers(colourTarget)) {
        Settle(colourTarget, true);
        DropHeld(colourTarget);
    }
    // a whole clear waits for the targets' next use
    const bool colourHolds = !colourTarget || (colourTarget->Filled && colourTarget->TargetMade && !colourTarget->Compressed && !colourTarget->Desc.DepthStencil && colourTarget->Target == GL_TEXTURE_2D &&
                                               colourTarget->Desc.Levels <= 1 && !colourTarget->Desc.Volume && std::find(GKeptText.begin(), GKeptText.end(), colourTarget) == GKeptText.end());
    if (HoldsClears() && colourHolds && covers(colourTarget) && covers(depthTarget) && (!depthTarget || depthTarget->DepthData || depthTarget->Unkept) && !Step() && !KeepText()) {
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
    KeepTextTarget(static_cast<HostTexture*>(state.Targets[0]));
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
    if (state.DepthTarget && (flags & 3))
        static_cast<HostTexture*>(state.DepthTarget)->GivenAt = 0;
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

// a target that owes gets its picture back from where it lives (a copy, as before swaps: BeginTargets does it)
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
bool SwapCopy(HostTexture* from, const int32_t* rect, HostTexture* to, uint32_t level, uint32_t slice, int32_t toX, int32_t toY, float scale)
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
    int exponent;
    if (!whole || level || slice || std::frexp(scale, &exponent) != 0.5f || (scale != 1.f && TargetKind(from->Desc.Format) != 1) || from->Sampled || from->Owes || !from->Owed.empty() || to->Owes || from->DepthData || to->DepthData ||
        from->Alias || to->Alias || from->Desc.Width != to->Desc.Width || from->Desc.Height != to->Desc.Height || from->Desc.Levels > 1 || to->Desc.Levels > 1 ||
        from->Target != GL_TEXTURE_2D || to->Target != GL_TEXTURE_2D || from->Desc.Cube || to->Desc.Cube || from->Desc.Volume || to->Desc.Volume ||
        from->Compressed || to->Compressed || TargetKind(from->Desc.Format) != TargetKind(to->Desc.Format) || CopyMap(*from, *to, 1.f, rows, add) ||
        !from->TargetMade || (to->Filled && !to->TargetMade))
        return false;
    if (std::find(GKeptText.begin(), GKeptText.end(), from) != GKeptText.end() || std::find(GKeptText.begin(), GKeptText.end(), to) != GKeptText.end())
        return false;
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

void Copy(Texture fromHandle, const int32_t* rect, Texture toHandle, uint32_t level, uint32_t slice, int32_t toX, int32_t toY, float scale)
{
    GUsedProgram = 0;
    Timed all(6);
    HostTexture* from = static_cast<HostTexture*>(fromHandle);
    HostTexture* to = static_cast<HostTexture*>(toHandle);
    if (Tracing())
        vita::Log("T copy %u %ux%u f%u -> %u %ux%u f%u level %u slice %u rect %d filled %d scale %g", from ? unsigned(from->Id) : 0u, from ? unsigned(from->Desc.Width) : 0u, from ? unsigned(from->Desc.Height) : 0u,
                  from ? unsigned(from->Desc.Format) : 0u, to ? unsigned(to->Id) : 0u, to ? unsigned(to->Desc.Width) : 0u, to ? unsigned(to->Desc.Height) : 0u, to ? unsigned(to->Desc.Format) : 0u,
                  unsigned(level), unsigned(slice), int(rect != nullptr), from ? int(from->Filled) : 0, double(scale));
    if (from && to && from != to && from->DepthData) {
        GPU_TALLY("gpu/copy", "depth resolves that cost nothing (read in place)", 1);
        to->Alias = from;
        to->Filled = true;
        to->View = from->View;
        return;
    }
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
    if (from->View && !to->View && level == 0 && !to->Desc.Cube && !to->Desc.Volume && IsViewSize(to->Desc.Width, to->Desc.Height))
        to->View = true;
    if (to->View) {
        toX = ViewPixels(toX, partX);
        toY = ViewPixels(toY, partY);
        to->DrawnX = partX;
        to->DrawnY = partY;
    }
    // dev aid (shadow map patches): EDAY_EDGE36=0 leaves the edges of copies into format 36 (shadow maps) alone, =1 makes
    // them 1.0 (far: lit) instead of black
    static const int edge36 = std::getenv("EDAY_EDGE36") ? std::atoi(std::getenv("EDAY_EDGE36")) : -1;
    if (GBordered.count({from->Desc.Width, from->Desc.Height}) && from->TargetMade && !from->Owes) {
        static const float white[4] = {1.f, 1.f, 1.f, 1.f};
        if ((to->Desc.Format & 63) != 36 || edge36 < 0)
            BlackenEdge(from);
        else if (edge36 == 1)
            BlackenEdge(from, white);
    }
    if (Heat() && GHeated > 60 && from->Desc.Format == 63 && from->Desc.Width == 720) {
        GHeatedLast = GHeated;
        GHeated = 0;
        if (!GHeatTexture) {
            glGenTextures(1, &GHeatTexture);
            glBindTexture(GL_TEXTURE_2D, GHeatTexture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 720, 408, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glGenFramebuffers(1, &GHeatBuffer);
            glBindFramebuffer(GL_FRAMEBUFFER, GHeatBuffer);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, GHeatTexture, 0);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, GHeatBuffer);
        glViewport(0, 0, 720, 408);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_CULL_FACE);
        SetScissor(nullptr);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        const float whole[4] = {0.f, 0.f, 1.f, 1.f};
        static uint32_t told;
        if (told++ % 200 == 0)
            vita::Log("heat: copy of %ux%u f%u after %u draws", from->Desc.Width, from->Desc.Height, from->Desc.Format, GHeatedLast);
        DrawTexture(Read(from), whole, 1.f);
        GSet.Known = false;
        GUsedProgram = 0;
    }
    if (SwapCopy(from, rect, to, level, slice, toX, toY, scale)) {
        GPU_TALLY("gpu/copy", "resolves done by swapping storage", 1);
        return;
    }
#ifdef EDAY_CENSUS
    {
        const int64_t pixels = rect ? int64_t(rect[2] - rect[0]) * (rect[3] - rect[1]) : int64_t(from->Desc.Width) * from->Desc.Height;
        GPU_TALLY("gpu/copy", "resolves drawn as a copy", 1);
        GPU_TALLY("gpu/copy", "pixels of them", pixels);
        char name[96];
        std::snprintf(name, sizeof(name), "copy %ux%u f%u to %ux%u f%u level %u%s @%08x", unsigned(from->Desc.Width), unsigned(from->Desc.Height), unsigned(from->Desc.Format), unsigned(to->Desc.Width),
                      unsigned(to->Desc.Height), unsigned(to->Desc.Format), unsigned(level), scale != 1.f ? " scaled" : "", CallerPlace(GCaller));
        port::census::Add(NamedNode("gpu/copy", name), pixels);
    }
#endif
    // (a source whose picture was swapped away reads it where it is)
    from = Read(from);
    ShowHeld(from);
    // nothing is left of what it covers
    if (from != to && !level && !slice && toX == 0 && toY == 0 && to->Desc.Width == from->Desc.Width && to->Desc.Height == from->Desc.Height && to->Target == GL_TEXTURE_2D && !to->DepthData &&
        (!rect || (rect[0] == 0 && rect[1] == 0 && rect[2] >= int32_t(from->Desc.Width) && rect[3] >= int32_t(from->Desc.Height)))) {
        Settle(to, true);
        DropHeld(to);
    }
    if (UploadLog()) {
        float rows[4][4], add[4];
        const bool whole = (!rect || (rect[0] == 0 && rect[1] == 0 && rect[2] == int32_t(from->Desc.Width) && rect[3] == int32_t(from->Desc.Height))) && toX == 0 && toY == 0;
        const bool swappable = whole && !level && !slice && scale == 1.f && from->Desc.Width == to->Desc.Width && from->Desc.Height == to->Desc.Height &&
                               TargetKind(from->Desc.Format) == TargetKind(to->Desc.Format) && !CopyMap(*from, *to, 1.f, rows, add) && to->Desc.Levels <= 1 &&
                               to->Target == GL_TEXTURE_2D && !to->Desc.Cube && !to->Desc.Volume;
        GCopyCounts[swappable ? 1 : 0]++;
        if (!swappable && GCopyWhy.size() < 4000) {
            char why[96];
            std::snprintf(why, sizeof(why), " %ux%u/%u->%ux%u/%u%s%s%s", unsigned(from->Desc.Width), unsigned(from->Desc.Height), unsigned(from->Desc.Format),
                          unsigned(to->Desc.Width), unsigned(to->Desc.Height), unsigned(to->Desc.Format), whole ? "" : " part", level ? " level" : "", scale != 1.f ? " scaled" : "");
            if (!whole && rect && GCopyWhy.size() < 600)
                std::snprintf(why + std::strlen(why), sizeof(why) - std::strlen(why), " [%d,%d,%d,%d at %d,%d]", int(rect[0]), int(rect[1]), int(rect[2]), int(rect[3]), int(toX), int(toY));
            GCopyWhy += why;
        }
    }
    HostTexture* into = TargetOf(to, level, slice);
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
    // (a level or face view goes with its texture, so only a whole texture is kept)
    if (into == to && std::find(GKeptText.begin(), GKeptText.end(), from) != GKeptText.end())
        KeepTextTarget(into);
}

void Blit(Texture fromHandle, uint32_t fromLevel, uint32_t fromSlice, Texture toHandle, uint32_t toLevel, uint32_t toSlice, bool linear, float scale)
{
    GUsedProgram = 0;
    HostTexture* from = static_cast<HostTexture*>(fromHandle);
    HostTexture* to = static_cast<HostTexture*>(toHandle);
    if (!from || !to || from == to || !from->Filled || from->Desc.DepthStencil)
        return;
    CENSUS_SCOPE("gpu/copy", "blits between levels, faces and sizes");
    GPU_TALLY("gpu/copy", "pixels of blits", size_t(std::max(to->Desc.Width >> toLevel, 1u)) * std::max(to->Desc.Height >> toLevel, 1u));
    float place[4] = {0.f, 0.f, 1.f, 1.f};
    HostTexture* source = Read(from);
    ShowHeld(source);
    if (from->Desc.Volume && from->Desc.Depth > 1) {
        // a volume's slices are below each other in one picture (fewer of them at half size)
        if (fromLevel || fromSlice >= from->Desc.Depth)
            return;
        const uint32_t deep = std::max<uint32_t>(from->StackDeep, 1);
        place[1] = float(fromSlice * deep / from->Desc.Depth) / float(deep);
        place[3] = 1.f / float(deep);
    } else if (fromLevel || fromSlice || from->Target != GL_TEXTURE_2D) {
        TextureView* view = ViewOf(from, fromLevel, fromSlice, false);
        if (!view)
            return;
        source = &view->Host;
    }
    HostTexture* into = TargetOf(to, toLevel, toSlice);
    if (!into || !BindTarget(into))
        return;
    FilterFor(source, linear);
    // screen sized pictures: only their drawn top left part
    if (from->View && place[2] == 1.f && place[3] == 1.f) {
        place[2] = ViewU(from);
        place[3] = ViewV(from);
    }
    const bool intoView = into->View || (to->View && into == to);
    StampView(into);
    glViewport(0, 0, static_cast<GLsizei>(intoView ? std::max(1, ViewPixels(int32_t(GameWidth(into)), GViewX)) : int32_t(into->Desc.Width)),
               static_cast<GLsizei>(intoView ? std::max(1, ViewPixels(int32_t(GameHeight(into)), GViewY)) : int32_t(into->Desc.Height)));
    DrawTexture(source, place, scale);
}

// the depth written from view distances: slope / distance + offset, through the blit's vertex shader
const char* const DepthPixel = R"(uniform sampler2D t0 : TEXUNIT0;
uniform float4 u_scale;
void main(float2 v_at : TEXCOORD0,
    float out outDepth : DEPTH,
    float4 out outColor : COLOR)
{
    outDepth = saturate(u_scale.x / tex2D(t0, v_at).x + u_scale.y);
    outColor = float4(0.0, 0.0, 0.0, 0.0);
}
)";

void DrawDepth(const DrawState& state, Texture distancesHandle, float slope, float offset)
{
    GUsedProgram = 0;
    Timed all(6);
    HostTexture* depth = static_cast<HostTexture*>(state.DepthTarget);
    HostTexture* distances = Read(static_cast<HostTexture*>(distancesHandle));
    if (!depth || !distances || !distances->Filled || distances->Target != GL_TEXTURE_2D || distances == depth)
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
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, pixel);
        glBindAttribLocation(program, 0, "a_at");
        glLinkProgram(program);
        rectAt = glGetUniformLocation(program, "u_rect");
        scaleAt = glGetUniformLocation(program, "u_scale");
    }
    if (!program)
        return;
    ShowHeld(distances);
    // (a colour target that is bound with it stays: what is drawn over this depth is the same scene then)
    HostTexture* const colour = static_cast<HostTexture*>(state.Targets[0]);
    const bool together = colour && colour != distances && colour->Desc.Width == depth->Desc.Width && colour->Desc.Height == depth->Desc.Height;
    if (!BindTargets(together ? colour : nullptr, depth))
        return;
    SceneDepth(true, true);
    GSet.Known = false;
    SetScissor(nullptr);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glDepthMask(GL_TRUE);
    glDepthRangef(0.f, 1.f);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glViewport(0, 0, static_cast<GLsizei>(depth->Desc.Width), static_cast<GLsizei>(depth->Desc.Height));
    NoteReach(depth, int32_t(depth->Desc.Width), int32_t(depth->Desc.Height));
    FilterFor(distances, false);
    glUseProgram(program);
    static const float whole[4] = {0.f, 0.f, 1.f, 1.f};
    glUniform4fv(rectAt, 1, whole);
    glUniform4f(scaleAt, slope, offset, 0.f, 0.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, distances->Id);
    DrawCorners();
}

// view distances from a depth target: slope / (depth - offset), and what stands for none where nothing was drawn
const char* const DistancePixel = R"(uniform sampler2D t0 : TEXUNIT0;
uniform float4 u_scale;
float4 main(float2 v_at : TEXCOORD0) : COLOR
{
    float depth = tex2D(t0, v_at).x;
    return float4(depth > 0.0 ? u_scale.x / (depth - u_scale.y) : u_scale.z, 0.0, 0.0, 1.0);
}
)";

void DrawDistances(Texture targetHandle, Texture depthHandle, float slope, float offset, float none)
{
    GUsedProgram = 0;
    Timed all(6);
    HostTexture *target = static_cast<HostTexture*>(targetHandle), *depth = static_cast<HostTexture*>(depthHandle);
    if (!target || !depth || !depth->DepthData)
        return;
    CENSUS_SCOPE("gpu/copy", "distances made from the lit pass's depth");
    static GLuint program;
    static GLint rectAt = -1, scaleAt = -1;
    static int tries;
    if (!program && tries < 3) {
        tries++;
        const GLuint vertex = Compile(GL_CG_VERTEX_SHADER_EXT, BlitVertex, "blit_v");
        const GLuint pixel = Compile(GL_CG_FRAGMENT_SHADER_EXT, DistancePixel, "distance_f");
        if (!vertex || !pixel)
            return;
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, pixel);
        glBindAttribLocation(program, 0, "a_at");
        glLinkProgram(program);
        rectAt = glGetUniformLocation(program, "u_rect");
        scaleAt = glGetUniformLocation(program, "u_scale");
    }
    if (!program)
        return;
    ShowHeld(depth);
    // (a depth without memory of its own: the spare BindTargets would take may be the one that is read)
    static std::map<std::pair<uint32_t, uint32_t>, HostTexture*> unkept;
    HostTexture*& spare = unkept[{target->Desc.Width, target->Desc.Height}];
    if (!spare) {
        spare = new HostTexture;
        spare->Desc = target->Desc;
        spare->Desc.DepthStencil = true;
        MakeUnkeptDepth(spare);
    }
    // all of it is written
    Settle(target, true);
    DropHeld(target);
    if (!BindTargets(target, spare))
        return;
    depth->GivenAt = GFrame + 1;
    GSet.Known = false;
    SetScissor(nullptr);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    // only as far as this frame's draws into the depth reached, one pixel more for filtered reads at the edge: a view drawn smaller
    // (dynamic resolution) is read in its top left alone. EDAY_WHOLE_DISTANCES: the whole target as before
    static const bool whole = std::getenv("EDAY_WHOLE_DISTANCES") != nullptr;
    uint32_t width = target->Desc.Width, height = target->Desc.Height;
    if (!whole && depth->ReachFrame == GFrame && depth->Reach[0] && depth->Reach[1] && depth->Desc.Width == width && depth->Desc.Height == height) {
        width = std::min(width, depth->Reach[0] + 1);
        height = std::min(height, depth->Reach[1] + 1);
    }
    GPU_TALLY("gpu/copy", "pixels of distances taken", width * height);
    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    glUseProgram(program);
    const float rect[4] = {0.f, 0.f, float(width) / float(target->Desc.Width), float(height) / float(target->Desc.Height)};
    glUniform4fv(rectAt, 1, rect);
    glUniform4f(scaleAt, slope, offset, none, 0.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depth->Id);
    DrawCorners();
}

#ifdef EDAY_CENSUS
void CensusCaller(const void* caller) { GCaller = caller; }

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
    level("vertex buffers turned in place", GPlaced.size());
    level("converted vertex copies", GVertices.size());
    size_t blocks = 0;
    for (const KeptBlock& block : GKeptBlocks)
        blocks += block.Bytes;
    level("bytes of target blocks kept for the next target", blocks);
    level("programs", GPrograms.size());
    level("framebuffers", GFramebuffers.size());
    level("views of levels and faces", GViews.size());
    level("textures that can be read from files", GPages.size());
    level("bytes of those that are in", PageBytesIn());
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
#ifdef EDAY_CENSUS
    CensusPresent();
#endif
    ReleaseFreedWhenDue();
    // the kept text targets (EDAY_KEEP_TEXT), each with a draw with colour writes off (vitaGL's glClear ignores the mask)
    if (KeepText()) {
        for (HostTexture* t : GKeptText)
            if (t->Filled && BindTarget(t)) {
                static const float whole[4] = {0.f, 0.f, 1.f, 1.f};
                GUsedProgram = 0;
                GSet.Known = false;
                SetScissor(nullptr);
                glDisable(GL_DEPTH_TEST);
                glDisable(GL_STENCIL_TEST);
                glDisable(GL_BLEND);
                glDisable(GL_CULL_FACE);
                glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
                glUseProgram(GBlitProgram);
                glUniform4fv(GBlitRect, 1, whole);
                glUniform4f(GBlitScale, 1.f, 1.f, 1.f, 1.f);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, t->Id);
                DrawCorners();
                glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            }
    }
    PagesAtPresent();
    HostTexture* front = static_cast<HostTexture*>(handle);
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
    } else if (GHeatTexture) {
        HostTexture heat;
        heat.Id = GHeatTexture;
        const float whole[4] = {0.f, 0.f, 1.f, 1.f};
        DrawTexture(&heat, whole, 1.f);
    } else if (GShown) {
        const float whole[4] = {0.f, 1.f, 1.f, -1.f};
        glViewport(0, 0, ScreenWidth, ScreenHeight);
        DrawTexture(GShown, whole, 1.f);
    } else if (GHideFrame) {
        GHideFrame = false;
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
    } else if (front && front->Filled) {
        // the top row first in the texture, the bottom first on the screen (a screen sized one: its drawn top left part)
        const float flipped[4] = {0.f, front->View ? ViewV(front) : 1.f, front->View ? ViewU(front) : 1.f, front->View ? -ViewV(front) : -1.f};
        DrawTexture(Read(front), flipped, 1.f);
    } else {
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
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
        // runs past one 30 a second slot costs 17 ms and not 33 (vita hardware test 2: the opening movie ran at 19 fps)
        const bool movie = start - GMovieFrameAt.load(std::memory_order_relaxed) < 100000;
        vsync_interval = noVsync ? 0 : movie ? std::min<uint32_t>(1, GPresentInterval.load()) : GPresentInterval.load();
        // (the system keyboard is drawn by the swap while it is up)
        vglSwapBuffers(vita::PollTextDialog() ? GL_TRUE : GL_FALSE);
        GPresentFence.store(ScenesEnded(), std::memory_order_release);
        const uint32_t swapped = static_cast<uint32_t>(sceKernelGetProcessTimeWide() - start);
        GSwapTime += swapped;
        GSwapTotal += swapped;
    }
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
        vita::Log("gpu memory: %u KB of the game heap lent", unsigned(host::ArenaLent() / 1024));
    vita::Log("gpu memory: lent to textures %u KB", unsigned(GLentBytes / 1024));
    vita::Log("gpu memory: textures %u KB, targets %u KB, buffers %u KB", static_cast<unsigned>(GTextureBytes / 1024),
                  static_cast<unsigned>(GTargetBytes / 1024), static_cast<unsigned>(GBufferBytes / 1024));
    LogPatcher("now");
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
            vita::Log("targets not used for 120 frames: %u KB; size and format: count=KB/unused KB:%s", unsigned(idle / 1024), line.c_str());
        }
        if (!GPages.empty())
            vita::Log("textures read when drawn: %u, %u KB of them in; %u read and %u dropped in 120 frames", unsigned(GPages.size()),
                      unsigned(PageBytesIn() / 1024), unsigned(GPagesRead), unsigned(GPagesDropped));
        GPagesRead = GPagesDropped = 0;
        GDrawnBytes = 0;
        GDrawnWindow++;
        vita::Log("programs so far: %u shaders from the pack, %u from files, %u made ready early; reading %u ms, making %u ms, linking %u ms", unsigned(GProgramTimes.FromPack),
                  unsigned(GProgramTimes.FromFiles), unsigned(GProgramTimes.Warmed), unsigned(GProgramTimes.Read / 1000), unsigned(GProgramTimes.Make / 1000), unsigned(GProgramTimes.Link / 1000));
        vita::Log("present %u (%ux%u): %u draws, %u not drawn, %u programs, %u framebuffers, %u views, %u constant attributes in 120 frames; vitaGL free: cdram %u KB, main %u KB", static_cast<unsigned>(frames),
                  static_cast<unsigned>(width), static_cast<unsigned>(height), static_cast<unsigned>(GDraws), static_cast<unsigned>(GSkipped),
                  static_cast<unsigned>(GPrograms.size()), static_cast<unsigned>(GFramebuffers.size()), static_cast<unsigned>(GViews.size()), static_cast<unsigned>(GConstantAttributes),
                  static_cast<unsigned>(vglMemFree(VGL_MEM_VRAM) / 1024), static_cast<unsigned>(vglMemFree(VGL_MEM_RAM) / 1024));
        // (test 7: the picture in the top left; which front was shown and how much of it)
        // (test 9: a picture read at another part than it was drawn at shows a cutout in the top left; the front's own part and the frame's)
        vita::Log("present: front %ux%u view %d filled %d, part %.3f x %.3f, drawn at %.3f, frame part %.3f; %u reads of pictures drawn at another part in 120 frames",
                  front ? unsigned(front->Desc.Width) : 0u, front ? unsigned(front->Desc.Height) : 0u, front ? int(front->View) : -1, front ? int(front->Filled) : -1,
                  double(front && front->View ? ViewU(front) : 1.f), double(front && front->View ? ViewV(front) : 1.f), double(front ? front->DrawnX : 1.f), double(GViewX),
                  unsigned(GStaleViewReads));
        GStaleViewReads = 0;
        if (GScissorsOffTiles)
            vita::Log("scissors off the 32 pixel tiles in 120 frames: %u (the console widens them to whole tiles), last %d,%d to %d,%d", unsigned(GScissorsOffTiles),
                      GScissorOffTile[0], GScissorOffTile[1], GScissorOffTile[2], GScissorOffTile[3]);
        GScissorsOffTiles = 0;
        GConstantAttributes = 0;
#ifdef EDAY_TLS_COUNT
        vita::Log("thread_local lookups: %u a frame", GTlsLookups / 120);
        GTlsLookups = 0;
        LogTlsHot();
#endif
        // vitaGL's scenes by depth mode since the last line: neither loaded nor stored, loaded only, stored only, both
        vita::Log("depth modes in 120 frames: none %u, load %u, store %u, both %u", vgl_depth_mode_scenes[0], vgl_depth_mode_scenes[1], vgl_depth_mode_scenes[2],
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
        vita::Log("draws with the last one's state: %u a frame", unsigned(GSameState / 60));
        GSameState = 0;
        last = now;
        std::memset(GTimes, 0, sizeof(GTimes));
    }
}

}

// a level's load nears its end: what it draws with is made ready from now on
namespace port::gfx {
void WarmLevel(const char* map);
void LevelShown();
void WorldGone();
}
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
// (VitaSubmit.cpp ViewScaleSize; hardware test 3: the main menu was drawn small with black borders while it warmed up)
std::atomic<bool> GWorldShown{false};
void port::gfx::WorldGone() { GWorldShown = false; }

void port::gfx::LevelShown()
{
    GWorldShown = true;
    port::gfx::gpu::GLevelShown = true;
    port::gfx::gpu::GLoadingScreenGone = true;
}


// the refreshes each frame is shown for (D3DDevice_SetRenderState_PresentInterval); 1 until the game sets it
std::atomic<uint32_t> GPresentInterval{1};
std::atomic<uint64_t> GMovieFrameAt{0};
void port::gfx::MovieFrame() { GMovieFrameAt.store(sceKernelGetProcessTimeWide(), std::memory_order_relaxed); }
void port::gfx::SetPresentInterval(uint32_t refreshes) { GPresentInterval = refreshes; }
double port::gfx::FrameBudgetMs() { return 1000.0 / 60.0 * double(std::max<uint32_t>(1, GPresentInterval.load())); }
