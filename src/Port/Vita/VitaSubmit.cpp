// PortGfx.h on the vita: the game's threads write what they draw into a ring, and the gpu thread reads it and gives it to
// vitaGL (VitaGpu.h). memory the gpu thread reads later (buffers that keep their contents) is named, the rest is copied.
#include "PortStages.h"
#include "VitaGpu.h"
#include "PortLock.h"
#include "VitaPort.h"

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

extern std::atomic<bool> GWorldShown;  // VitaGfx.cpp: a world is on screen
extern std::atomic<uint64_t> GMovieFrameAt; // VitaGfx.cpp: when the last movie frame was drawn

namespace host {
extern void (*GTakeBackVideo)();
void NoteThread(const char* name);
void LogThreadTimes();
}

namespace port::gfx {

int GpuThreadId;

namespace gpu {
KeptDraw* GKept;
bool GCoversTarget;
uint32_t ScenesDone();                    // VitaGxmFilter.cpp
extern std::atomic<uint32_t> GPresentFence; // VitaGfx.cpp
bool InPlaceOn();                         // VitaGfx.cpp
}

namespace {

constexpr uint32_t RingBytes = 1024 * 1024;
// what is written before the gpu thread is told, so that it is not woken for each draw
constexpr uint32_t KickBytes = 16 * 1024;
// more data than this with one command is not copied into the ring
constexpr size_t MostInline = 64 * 1024;
// the shader compiler runs on the gpu thread and needs more than the game's threads have
constexpr uint32_t StackBytes = 1024 * 1024;
// the most upload data waiting in the heap; past it the caller waits
constexpr size_t MostUploads = 2 * 1024 * 1024;
// all the state a draw can change
constexpr uint32_t MostState = sizeof(DrawState) + ConstantRegisters * 2 * (16 + 4) + 256;
// a buffer that changed this often is copied with each draw (as the backend's own copies end)
constexpr uint32_t MostChanges = 8;

enum class Op : uint16_t { Skip, Draw, DrawIndexed, DrawBuffer, Clear, Copy, Blit, DrawDepth, DrawDistances, Present, MakeTexture, DestroyTexture, Upload, ForgetBuffer, Page, TakeBack, Caller, DrawKept, FreeKept, FreeCopy };

struct Header {
    Op What;
    uint16_t Parts; // of the state, with a draw
    uint32_t Bytes; // with the header
};

// the parts of the state that differ from the last draw's, in this order
enum : uint16_t { PartState = 1, PartTargets = 2, PartTextures = 4, PartSamplers = 8, PartStreams = 16, PartVertex = 32, PartPixel = 64, PartBools = 128, PartCovers = 256 };

struct DrawCommand {
    Shader Vertex, Pixel;
    const VertexLayout* Layout;
    uint32_t Primitive, Start, Count, IndexBytes;
    const void* Indices;
    uint32_t Inside; // bytes of vertices and indices between this and the state
};
struct BufferCommand {
    DrawCommand Draw;
    IndexSource Source;
    int32_t BaseVertex;
};
struct KeptCommand {
    Shader Vertex, Pixel;
    const VertexLayout* Layout;
    KeptDraw* Kept;
    uint32_t More; // indices of the sections after it that go with it (JoinKept)
};
struct ClearCommand {
    Texture Target, Depth;
    uint32_t Flags, Stencil;
    float Far;
    bool HasRect, HasColor;
    int32_t Rect[4];
    float Color[4];
};
struct CopyCommand {
    Texture From, To;
    bool HasRect;
    int32_t Rect[4];
    uint32_t Level, Slice;
    int32_t X, Y;
    float Scale;
};
struct BlitCommand {
    Texture From, To;
    uint32_t FromLevel, FromSlice, ToLevel, ToSlice;
    bool Linear;
    float Scale;
};
struct DepthCommand {
    Texture Depth, Distances;
    float Slope, Offset;
};
struct DistancesCommand {
    Texture Target, Depth;
    float Slope, Offset, None;
};
struct PresentCommand {
    Texture Front;
    uint32_t Width, Height;
};
struct UploadCommand {
    Texture To;
    uint32_t Level, Slice, RowBytes, Width, Height;
    const void* Data;
    size_t Owned; // bytes of the heap to free after it
};

struct PageCommand {
    Texture To;
    TexturePage Page;
};
// the heap block of a draw too large for the ring, freed once the draw before it is read
struct FreeCopyCommand {
    void* Block;
    size_t Bytes;
};

constexpr uint32_t Round(size_t bytes)
{
    return static_cast<uint32_t>((bytes + 7) & ~size_t(7));
}

alignas(64) uint8_t GRing[RingBytes];

// places in the ring only go up. the gpu thread knows their low words, the writer (under Lock) the whole ones.
uint64_t GWritten, GPresentEnd;
std::atomic<uint32_t> GKicked{0}, GDone{0};
std::atomic<bool> GAsleep{false}, GWaiting{false};
std::atomic<uint32_t> GWaitFor{0};
std::atomic<size_t> GUploads{0};
// bytes of draws too large for the ring waiting in the heap; past the most the writer waits for the ring as before
std::atomic<size_t> GDrawCopies{0};
constexpr size_t MostDrawCopies = 1024 * 1024;
SceUID GWork = -1, GRoom = -1;

// dev aid: EDAY_THREAD_TIME logs the gpu thread's time and the writers' waits a frame, every 60 frames
bool GTimed;
std::atomic<uint32_t> GWaited{0}, GSlept{0};
std::atomic<uint64_t> GWaitedAll{0}; // (only grows: WaitedUs)

// dynamic resolution: the gpu thread's sums since the writer last took them (microseconds), added at each of its presents
std::atomic<uint32_t> GLoadFrames{0}, GLoadWall{0}, GLoadCpu{0}, GLoadIdle{0}, GLoadSwap{0};
// (gpu thread) asleep with nothing to do, since boot
uint64_t GIdleTotal;

// the calling thread's run time (the kernel's count, microseconds), 0 when it gives none
uint64_t ThreadCpu()
{
    SceKernelThreadInfo info = {};
    info.size = sizeof(info);
    return sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0 ? 0 : info.runClocks;
}

// (gpu thread) a frame's load added for the writer: its time, its own run time, time asleep and in the swap
void NoteGpuFrame()
{
    static uint64_t lastWall, lastCpu, lastIdle, lastSwap;
    const uint64_t wall = sceKernelGetProcessTimeWide(), cpu = ThreadCpu(), idle = GIdleTotal, swap = gpu::GSwapTotal;
    if (lastWall) {
        GLoadWall += static_cast<uint32_t>(wall - lastWall);
        GLoadCpu += static_cast<uint32_t>(cpu >= lastCpu ? cpu - lastCpu : 0);
        GLoadIdle += static_cast<uint32_t>(idle - lastIdle);
        GLoadSwap += static_cast<uint32_t>(swap - lastSwap);
        GLoadFrames++;
    }
    lastWall = wall;
    lastCpu = cpu;
    lastIdle = idle;
    lastSwap = swap;
}

port::RecursiveLock& Lock()
{
    static port::RecursiveLock* lockFast;
    if (__builtin_expect(!lockFast, 0)) {
        static port::RecursiveLock& lockMade = *new port::RecursiveLock;
        lockFast = &lockMade;
    }
    port::RecursiveLock& lock = *lockFast;
    return lock;
}

// ------------------------------------------------------------------ the gpu thread

// the state as the draws read so far have left it
struct ReadState {
    DrawState Draw = {};
    float Vertex[ConstantRegisters * 4] = {}, Pixel[ConstantRegisters * 4] = {};
    uint32_t Bools[8] = {};
};

struct Reader {
    const uint8_t* At;
    template <class T>
    const T& Take(uint32_t count = 1)
    {
        const T& value = *reinterpret_cast<const T*>(At);
        At += Round(sizeof(T) * count);
        return value;
    }
};

template <class T, size_t N>
void ReadSlots(Reader& from, T (&to)[N])
{
    uint32_t mask = from.Take<uint32_t>();
    for (; mask; mask &= mask - 1)
        to[__builtin_ctz(mask)] = from.Take<T>();
}

void ReadConstants(Reader& from, float* to, int stage)
{
    gpu::ConstantStamps& stamps = gpu::GConstants[stage];
    stamps.Of = to;
    stamps.Last = ++gpu::GConstantStamp;
    for (;;) {
        const uint32_t run = from.Take<uint32_t>();
        if (!run)
            return;
        const uint32_t start = run >> 16, count = run & 0xffff;
        std::memcpy(to + start * 4, &from.Take<float>(count * 4), count * 16);
        GPU_TALLY("gpu/ring", "bytes of constants read out of the ring", count * 16);
        for (uint32_t block = start / 16; block <= (start + count - 1) / 16; block++)
            stamps.Blocks[block] = stamps.Last;
    }
}

template <class Command>
void ReadDraw(Reader& from, uint16_t parts, const Command& draw, ReadState& state)
{
    state.Draw.VertexShader = draw.Vertex;
    state.Draw.PixelShader = draw.Pixel;
    state.Draw.Layout = draw.Layout;
    if (parts & PartState) {
        std::memcpy(&state.Draw.State, &from.Take<RenderState>(), sizeof(RenderState));
        gpu::GStateAt++;
    }
    if (parts & PartTargets) {
        std::copy_n(&from.Take<Texture>(MaxTargets), MaxTargets, state.Draw.Targets);
        state.Draw.DepthTarget = from.Take<Texture>();
    }
    if (parts & PartTextures)
        ReadSlots(from, state.Draw.Textures);
    if (parts & PartSamplers)
        ReadSlots(from, state.Draw.Samplers);
    if (parts & PartStreams)
        ReadSlots(from, state.Draw.Streams);
    if (parts & PartVertex)
        ReadConstants(from, state.Vertex, 0);
    if (parts & PartPixel)
        ReadConstants(from, state.Pixel, 1);
    if (parts & PartBools)
        std::copy_n(&from.Take<uint32_t>(8), 8, state.Bools);
}

// what a kept block holds put over the state; what it changed of it
struct KeptChanges {
    bool Textures = false, Streams = false, Bools = false;
};
KeptChanges PutKept(const KeptDraw& kept, ReadState& state)
{
    KeptChanges changed;
    const Texture* texture = kept.Textures;
    for (uint32_t mask = kept.TextureMask; mask; mask &= mask - 1, texture++) {
        Texture& to = state.Draw.Textures[__builtin_ctz(mask)];
        changed.Textures |= to != *texture;
        to = *texture;
    }
    for (uint32_t mask = kept.StreamMask; mask; mask &= mask - 1) {
        const uint32_t n = __builtin_ctz(mask);
        if (std::memcmp(&state.Draw.Streams[n], &kept.Streams[n], sizeof(Stream)) != 0) {
            std::memcpy(static_cast<void*>(&state.Draw.Streams[n]), &kept.Streams[n], sizeof(Stream));
            changed.Streams = true;
        }
    }
    gpu::ConstantStamps& stamps = gpu::GConstants[1];
    bool stamped = false;
    const float* values = kept.Values;
    for (uint32_t i = 0; i < kept.RunCount; i++) {
        const uint32_t start = kept.Runs[i].Start, count = kept.Runs[i].Count;
        if (std::memcmp(state.Pixel + start * 4, values, count * 16) != 0) {
            std::memcpy(state.Pixel + start * 4, values, count * 16);
            if (!stamped) {
                stamped = true;
                stamps.Of = state.Pixel;
                stamps.Last = ++gpu::GConstantStamp;
            }
            for (uint32_t block = start / 16; block <= (start + count - 1) / 16; block++)
                stamps.Blocks[block] = stamps.Last;
        }
        values += count * 4;
    }
    const uint32_t bools = (state.Bools[4] & ~kept.BoolMask) | kept.BoolBits;
    changed.Bools = bools != state.Bools[4];
    state.Bools[4] = bools;
    return changed;
}

// a draw from a kept index buffer whose vertices the backend could not keep: its indices widened, its vertices copied
void DrawWidened(const DrawState& state, const BufferCommand& command)
{
    CENSUS_SCOPE("gpu/draw", "kept draws done again with widened indices and copied vertices");
    GPU_TALLY("gpu/draw", "indices widened for them", command.Draw.Count);
    static std::vector<uint32_t> wide;
    wide.resize(command.Draw.Count);
    const uint16_t* indices = static_cast<const uint16_t*>(command.Source.Data) + command.Draw.Start;
    for (uint32_t i = 0; i < command.Draw.Count; i++)
        wide[i] = uint32_t(command.Source.BigEndian ? __builtin_bswap16(indices[i]) : indices[i]) + static_cast<uint32_t>(command.BaseVertex);
    gpu::DrawIndexed(state, command.Draw.Primitive, wide.data(), 4, command.Draw.Count);
}

// dev aid (EDAY_THREAD_TIME): the stack filled with a pattern, and the most of it that was used
constexpr uint32_t StackMark = 0x5aa55aa5;
uint32_t* GStackLow;

__attribute__((noinline)) void MarkStack()
{
    SceKernelThreadInfo info = {};
    info.size = sizeof(info);
    if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0)
        return;
    GStackLow = static_cast<uint32_t*>(info.stack);
    uint32_t* const end = reinterpret_cast<uint32_t*>((reinterpret_cast<uintptr_t>(__builtin_frame_address(0)) & ~uintptr_t(3)) - 1024);
    for (volatile uint32_t* at = GStackLow; at < end; at++)
        *at = StackMark;
}

uint32_t StackUsed()
{
    uint32_t clean = 0;
    while (GStackLow && clean < StackBytes / 4 && GStackLow[clean] == StackMark)
        clean++;
    return StackBytes - clean * 4;
}

void Run(const Header& header, ReadState& state)
{
    Reader from = {reinterpret_cast<const uint8_t*>(&header) + Round(sizeof(Header))};
#ifdef EDAY_CENSUS
    // (in the order of Op. a batch that had to go first counts with the command after it)
    static port::census::Node commands[] = {
        {"gpu/thread", "command: skip to the ring's start"}, {"gpu/thread", "command: draw (one in 32 timed)"}, {"gpu/thread", "command: draw, indices copied (one in 32 timed)"},
        {"gpu/thread", "command: draw, kept buffer (one in 32 timed)"}, {"gpu/thread", "command: clear"}, {"gpu/thread", "command: copy (resolve)"},
        {"gpu/thread", "command: blit"}, {"gpu/thread", "command: draw depth"}, {"gpu/thread", "command: draw distances"}, {"gpu/thread", "command: present"},
        {"gpu/thread", "command: make texture"}, {"gpu/thread", "command: destroy texture"}, {"gpu/thread", "command: upload"},
        {"gpu/thread", "command: forget buffer"}, {"gpu/thread", "command: texture page"}, {"gpu/thread", "command: take back memory"},
        {"gpu/thread", "command: census caller"}, {"gpu/thread", "command: draw, kept section (one in 32 timed)"}, {"gpu/thread", "command: free a kept section"},
        {"gpu/thread", "command: free a large draw's copy"}};
    // (of the draws only one in 32 is timed, and counts for 32)
    struct Timed {
        port::census::Node& To;
        uint32_t Stands; // 0: not timed
        uint64_t Start;
        ~Timed()
        {
            if (Stands)
                port::census::Time(To, (port::census::Now() - Start) * Stands);
        }
    };
    static uint32_t draws;
    const bool isDraw = header.What == Op::Draw || header.What == Op::DrawIndexed || header.What == Op::DrawBuffer || header.What == Op::DrawKept;
    const uint32_t stands = header.What == Op::Skip || header.What == Op::Caller ? 0 : !isDraw ? 1 : (draws++ & 31) ? 0 : 32;
    const Timed timed = {commands[int(header.What)], stands, stands ? port::census::Now() : 0};
    GPU_TALLY("gpu/ring", "bytes of commands", header.Bytes);
#endif
    static bool afterBuffer;
    if (header.What != Op::DrawBuffer && header.What != Op::Skip && header.What != Op::Caller && header.What != Op::DrawKept && header.What != Op::FreeKept) {
        afterBuffer = false;
    }
    switch (header.What) {
    case Op::Skip:
        break;
    case Op::Caller:
#ifdef EDAY_CENSUS
        gpu::CensusCaller(from.Take<const void*>());
#endif
        break;
    case Op::Draw: {
        const DrawCommand& c = from.Take<DrawCommand>();
        from.At += c.Inside;
        ReadDraw(from, header.Parts, c, state);
        if (header.Parts & PartCovers) {
            // (taken at its word only when nothing of the state keeps pixels back; the alpha of a picture may stay as it is)
            const RenderState& s = state.Draw.State;
            const float* const v = s.Viewport;
            gpu::GCoversTarget = !s.AlphaBlend && !s.AlphaTest && (!state.Draw.DepthTarget || (!s.StencilEnable && !s.ZEnable)) &&
                                 (!s.Scissor || (s.ScissorRect[0] <= 0 && s.ScissorRect[1] <= 0 && s.ScissorRect[2] >= 0xffff && s.ScissorRect[3] >= 0xffff)) &&
                                 (s.ColorWrite[0] & 7) == 7 &&
                                 v[0] == 0.f && v[1] == 0.f && v[2] == 0.f && v[3] == 0.f;
        }
        gpu::Draw(state.Draw, c.Primitive, c.Start, c.Count);
        gpu::GCoversTarget = false;
        break;
    }
    case Op::DrawIndexed: {
        const DrawCommand& c = from.Take<DrawCommand>();
        const gpu::IndexRange range = from.Take<gpu::IndexRange>();
        from.At += c.Inside;
        ReadDraw(from, header.Parts, c, state);
        gpu::DrawIndexed(state.Draw, c.Primitive, c.Indices, c.IndexBytes, c.Count, range);
        break;
    }
    case Op::DrawBuffer: {
        const BufferCommand& c = from.Take<BufferCommand>();
        gpu::GShares.Program = afterBuffer && !(header.Parts & (PartState | PartTargets | PartBools)) && c.Draw.Vertex == state.Draw.VertexShader &&
                               c.Draw.Pixel == state.Draw.PixelShader && c.Draw.Layout == state.Draw.Layout;
        gpu::GShares.Textures = afterBuffer && !(header.Parts & (PartTextures | PartSamplers));
        gpu::GShares.Streams = afterBuffer && !(header.Parts & PartStreams);
        ReadDraw(from, header.Parts, c.Draw, state);
        afterBuffer = gpu::DrawIndexedBuffer(state.Draw, c.Draw.Primitive, c.Source, c.Draw.Start, c.Draw.Count, c.BaseVertex);
        if (!afterBuffer)
            DrawWidened(state.Draw, c);
        break;
    }
    case Op::DrawKept: {
        const KeptCommand& c = from.Take<KeptCommand>();
        KeptDraw& kept = *c.Kept;
        const bool sameProgram = afterBuffer && !(header.Parts & (PartState | PartTargets)) && c.Vertex == state.Draw.VertexShader &&
                                 c.Pixel == state.Draw.PixelShader && c.Layout == state.Draw.Layout;
        // (bools that came with the draw lose the block's bits, so they are compared with those before both)
        uint32_t bools[8];
        std::memcpy(bools, state.Bools, sizeof(bools));
        ReadDraw(from, header.Parts, c, state);
        const KeptChanges changed = PutKept(kept, state);
        gpu::GShares.Program = sameProgram && std::memcmp(bools, state.Bools, sizeof(bools)) == 0;
        gpu::GShares.Textures = afterBuffer && !(header.Parts & (PartTextures | PartSamplers)) && !changed.Textures;
        gpu::GShares.Streams = afterBuffer && !(header.Parts & PartStreams) && !changed.Streams;
        gpu::GKept = &kept;
        afterBuffer = gpu::DrawIndexedBuffer(state.Draw, kept.Primitive, kept.Source, kept.Start, kept.Count + c.More, 0);
        gpu::GKept = nullptr;
        if (!afterBuffer)
            DrawWidened(state.Draw, {{c.Vertex, c.Pixel, c.Layout, kept.Primitive, kept.Start, kept.Count + c.More, 2, nullptr, 0}, kept.Source, 0});
        break;
    }
    case Op::FreeKept:
        std::free(from.Take<KeptDraw*>());
        break;
    case Op::FreeCopy: {
        const FreeCopyCommand& c = from.Take<FreeCopyCommand>();
        std::free(c.Block);
        GDrawCopies -= c.Bytes;
        break;
    }
    case Op::Clear: {
        const ClearCommand& c = from.Take<ClearCommand>();
        static DrawState targets = {};
        targets.Targets[0] = c.Target;
        targets.DepthTarget = c.Depth;
        gpu::Clear(targets, c.Flags, c.HasRect ? c.Rect : nullptr, c.HasColor ? c.Color : nullptr, c.Far, c.Stencil);
        break;
    }
    case Op::Copy: {
        const CopyCommand& c = from.Take<CopyCommand>();
        gpu::Copy(c.From, c.HasRect ? c.Rect : nullptr, c.To, c.Level, c.Slice, c.X, c.Y, c.Scale);
        break;
    }
    case Op::Blit: {
        const BlitCommand& c = from.Take<BlitCommand>();
        gpu::Blit(c.From, c.FromLevel, c.FromSlice, c.To, c.ToLevel, c.ToSlice, c.Linear, c.Scale);
        break;
    }
    case Op::DrawDepth: {
        const DepthCommand& c = from.Take<DepthCommand>();
        static DrawState targets = {};
        targets.DepthTarget = c.Depth;
        gpu::DrawDepth(targets, c.Distances, c.Slope, c.Offset);
        break;
    }
    case Op::DrawDistances: {
        const DistancesCommand& c = from.Take<DistancesCommand>();
        gpu::DrawDistances(c.Target, c.Depth, c.Slope, c.Offset, c.None);
        break;
    }
    case Op::Present: {
        const PresentCommand& c = from.Take<PresentCommand>();
        gpu::Present(c.Front, c.Width, c.Height);
        NoteGpuFrame();
        static unsigned long long last;
        static uint32_t frames;
        if (GTimed && ++frames == 60) {
            const unsigned long long now = sceKernelGetProcessTimeWide();
            const uint32_t slept = GSlept.exchange(0), waited = GWaited.exchange(0);
            if (last)
                vita::Log("gpu thread a frame: work %.1f ms (large uploads %.1f, swap %.1f), idle %.1f ms; writers waited %.1f ms; stack used %u KB", double(now - last - slept) / 60000.,
                          double(gpu::GUploadTime) / 60000., double(gpu::GSwapTime) / 60000.,
                          double(slept) / 60000., double(waited) / 60000., StackUsed() / 1024);
            gpu::GUploadTime = gpu::GSwapTime = 0;
            last = now;
            frames = 0;
        }
        break;
    }
    case Op::MakeTexture:
        gpu::MakeTexture(from.Take<Texture>());
        break;
    case Op::DestroyTexture:
        gpu::DestroyTexture(from.Take<Texture>());
        break;
    case Op::TakeBack:
        gpu::TakeBackPages();
        break;
    case Op::ForgetBuffer:
        gpu::ForgetBuffer(from.Take<uint64_t>());
        break;
    case Op::Page: {
        const PageCommand& c = from.Take<PageCommand>();
        gpu::SetTexturePage(c.To, c.Page);
        break;
    }
    case Op::Upload: {
        const UploadCommand& c = from.Take<UploadCommand>();
        const unsigned long long start = GTimed && c.Owned ? sceKernelGetProcessTimeWide() : 0;
        gpu::UploadTexture(c.To, c.Level, c.Slice, c.Data, c.RowBytes, c.Width, c.Height);
        if (start)
            gpu::GUploadTime += static_cast<uint32_t>(sceKernelGetProcessTimeWide() - start);
        if (c.Owned) {
            std::free(const_cast<void*>(c.Data));
            GUploads -= c.Owned;
        }
        break;
    }
    }
}

int GpuThread(SceSize, void*)
{
    host::NoteThread("gpu");
    GpuThreadId = sceKernelGetThreadId();
    if (GTimed)
        MarkStack();
    static ReadState state;
    state.Draw.VertexConstants = state.Vertex;
    state.Draw.PixelConstants = state.Pixel;
    state.Draw.BoolConstants = state.Bools;
    uint32_t at = 0;
    for (;;) {
        while (GKicked.load() == at) {
            // (asleep is set before the place is looked at again, and the writer moves the place before it looks at asleep)
            GAsleep = true;
            if (GKicked.load() != at) {
                GAsleep = false;
                break;
            }
            const unsigned long long start = sceKernelGetProcessTimeWide();
            CENSUS_SCOPE("gpu/thread", "asleep, nothing to do");
            sceKernelWaitSema(GWork, 1, nullptr);
            const uint32_t slept = static_cast<uint32_t>(sceKernelGetProcessTimeWide() - start);
            GIdleTotal += slept;
            if (GTimed)
                GSlept += slept;
        }
        // the place done is published every 32 commands and at the end of what was kicked, not after each one (each
        // publish and waiter check is a few memory barriers)
        uint32_t since = 0;
        CENSUS_SCOPE("gpu/thread", "at work (from a wake to an empty ring)");
        for (const uint32_t end = GKicked.load(); at != end;) {
            const Header& header = *reinterpret_cast<const Header*>(GRing + at % RingBytes);
            const uint32_t bytes = header.Bytes;
            Run(header, state);
            at += bytes;
            if (++since < 32 && at != end)
                continue;
            since = 0;
            GDone = at;
            if (GWaiting.load() && int32_t(at - GWaitFor.load()) >= 0 && GWaiting.exchange(false))
                sceKernelSignalSema(GRoom, 1);
        }
    }
    return 0;
}

// ------------------------------------------------------------------ the game's threads (all under Lock)

void Start()
{
    if (GWork >= 0)
        return;
    GTimed = std::getenv("EDAY_THREAD_TIME") != nullptr;
    GWork = sceKernelCreateSema("gpu work", 0, 0, 1, nullptr);
    GRoom = sceKernelCreateSema("gpu room", 0, 0, 1, nullptr);
    const SceUID thread = sceKernelCreateThread("gpu", GpuThread, 0x10000100, StackBytes, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0)
        vita::Log("no gpu thread (0x%08x)", static_cast<unsigned>(thread));
}

void Kick()
{
    GKicked = static_cast<uint32_t>(GWritten);
    WRITER_TALLY("gpu/writer", "kicks", 1);
    if (GAsleep.exchange(false)) {
        WRITER_TALLY("gpu/writer", "kicks that woke the gpu thread", 1);
        sceKernelSignalSema(GWork, 1);
    }
}

// the end of what the gpu thread has done
uint64_t Done()
{
    return GWritten - uint32_t(static_cast<uint32_t>(GWritten) - GDone.load());
}

// the last Done the writer saw: enough for most room checks without reading the shared place again
uint64_t GSeenDone;

#ifdef EDAY_CENSUS
// the waits by the function that asked for them (the writer's own are for room in the ring)
port::census::Node& WaitNode(const char* why)
{
    static struct {
        const char* Why;
        port::census::Node* Of;
    } known[16];
    uint32_t i = 0;
    for (; i < 15 && known[i].Of && known[i].Why != why; i++) {
    }
    if (!known[i].Of) {
        char* const name = static_cast<char*>(std::malloc(96));
        std::snprintf(name, 96, "waits for the gpu thread in %s", i < 15 ? why : "others");
        known[i] = {why, new port::census::Node("gpu/writer", name)};
    }
    return *known[i].Of;
}
void WaitUntil(uint64_t place, const char* why = __builtin_FUNCTION())
#else
void WaitUntil(uint64_t place)
#endif
{
    if (GSeenDone >= place)
        return;
    GSeenDone = Done();
    if (GSeenDone >= place)
        return;
    Kick();
#ifdef EDAY_CENSUS
    const port::census::Scope waited(WaitNode(why));
#endif
    const unsigned long long start = GTimed ? sceKernelGetProcessTimeWide() : 0;
    while (Done() < place) {
        GWaitFor = static_cast<uint32_t>(place);
        GWaiting = true;
        // (either side that clears it has seen the other)
        if (Done() >= place && GWaiting.exchange(false))
            break;
        sceKernelWaitSema(GRoom, 1, nullptr);
    }
    if (GTimed) {
        const uint64_t waited = sceKernelGetProcessTimeWide() - start;
        GWaited += static_cast<uint32_t>(waited);
        GWaitedAll += waited;
    }
}

// a command being written, at most the bytes it asked for in one piece
struct Writer {
    uint8_t* First;
    uint8_t* At;

    Writer(Op what, size_t most)
    {
        Start();
        const uint32_t room = Round(sizeof(Header)) + Round(most);
        if (const uint32_t tail = RingBytes - static_cast<uint32_t>(GWritten % RingBytes); tail < room) {
            WaitUntil(GWritten + tail - std::min<uint64_t>(GWritten + tail, RingBytes));
            *reinterpret_cast<Header*>(GRing + GWritten % RingBytes) = {Op::Skip, 0, tail};
            GWritten += tail;
        }
        WaitUntil(GWritten + room - std::min<uint64_t>(GWritten + room, RingBytes));
        First = At = GRing + GWritten % RingBytes;
        Put(Header{what, 0, 0});
    }
    ~Writer()
    {
        Head().Bytes = static_cast<uint32_t>(At - First);
        GWritten += Head().Bytes;
        // (only this side writes the kicked place)
        if (static_cast<uint32_t>(GWritten) - GKicked.load(std::memory_order_relaxed) >= KickBytes)
            Kick();
    }
    Header& Head() { return *reinterpret_cast<Header*>(First); }
    void* Take(size_t bytes)
    {
        void* at = At;
        At += Round(bytes);
        return at;
    }
    template <class T>
    T& Put(const T& value)
    {
        return *static_cast<T*>(std::memcpy(Take(sizeof(T)), &value, sizeof(T)));
    }
};

// the state as the draws written so far have left it
struct WrittenState {
    RenderState State;
    const DrawState* Of = nullptr; // whose state it was, and its StateAt
    uint32_t StateAt = 0;
    Texture Targets[MaxTargets], DepthTarget;
    Texture Textures[MaxSamplers];
    SamplerState Samplers[MaxSamplers];
    Stream Streams[MaxStreams];
    uint32_t Bools[8];
} GLast;

// how the gpu thread comes to a buffer that has an id
struct BufferUse {
    uint32_t Generation = 0, Changes = 0;
    uint64_t End = 0; // of the last command that reads it where it is
    // locks that found the gpu thread still to read it while it was read in place; from MostLockWaits on it is copied
    uint32_t LockWaits = 0;
};
constexpr uint32_t MostLockWaits = 3;
std::unordered_map<uint64_t, BufferUse> GBuffers;

BufferUse& UseOf(uint64_t id, uint32_t generation)
{
    // (records stay for good and do not move; ids are handed out in order, so the low bits spread them. EDAY_NO_HELD_RECORDS:
    // the map every time)
    static const bool off = std::getenv("EDAY_NO_HELD_RECORDS") != nullptr;
    static struct {
        uint64_t Id;
        BufferUse* Use;
    } last[1024];
    auto& held = last[id % 1024];
    if (held.Id != id || !held.Use || off) {
        WRITER_TALLY("gpu/writer", "buffer uses looked up in their map (not held)", 1);
        const auto made = GBuffers.try_emplace(id);
        if (made.second) {
            made.first->second.Generation = generation;
            CENSUS_HOLD("gpu/writer", "buffer records (never let go of)", 1);
        }
        held = {id, &made.first->second};
    }
    if (held.Use->Generation != generation) {
        held.Use->Generation = generation;
        held.Use->Changes++;
        WRITER_TALLY("gpu/writer", "buffers changed since their last draw", 1);
    }
    return *held.Use;
}

bool Keeps(const BufferUse& use)
{
    return use.Changes <= MostChanges;
}

}

namespace {

// the game's declarations can go before they are drawn with, so each set of elements has a layout that stays
const VertexLayout* LayoutOf(const VertexLayout* layout)
{
    static const VertexLayout* last = nullptr;
    const auto same = [layout](const VertexLayout* o) {
        return o->Count == layout->Count && std::memcmp(o->Elements, layout->Elements, layout->Count * sizeof(VertexElement)) == 0;
    };
    if (!layout || (last && same(last)))
        return layout ? last : nullptr;
    // the made layout each declaration had lately, checked by its elements as the address may now be another's
    // (EDAY_NO_HELD_RECORDS: hashed every time)
    static const bool off = std::getenv("EDAY_NO_HELD_RECORDS") != nullptr;
    static struct {
        const VertexLayout* Of;
        const VertexLayout* Made;
    } held[64];
    auto& mine = held[reinterpret_cast<uintptr_t>(layout) / 8 % 64];
    if (mine.Of == layout && same(mine.Made) && !off)
        return last = mine.Made;
    WRITER_TALLY("gpu/writer", "vertex layouts looked up the long way (hash)", 1);
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < layout->Count; i++) {
        const VertexElement& e = layout->Elements[i];
        for (uint32_t value : {e.Stream, e.Offset, e.Type, e.Usage << 8 | e.UsageIndex})
            hash = (hash ^ value) * 16777619u;
    }
    static std::unordered_multimap<uint32_t, const VertexLayout*>* madeMap;
    if (!madeMap)
        madeMap = new std::unordered_multimap<uint32_t, const VertexLayout*>;
    std::unordered_multimap<uint32_t, const VertexLayout*>& made = *madeMap;
    for (auto found = made.equal_range(hash); found.first != found.second; ++found.first)
        if (same(found.first->second)) {
            mine = {layout, found.first->second};
            return last = found.first->second;
        }
    VertexElement* elements = new VertexElement[layout->Count];
    std::memcpy(elements, layout->Elements, layout->Count * sizeof(VertexElement));
    last = new VertexLayout{elements, layout->Count};
    made.emplace(hash, last);
    mine = {layout, last};
    CENSUS_HOLD("gpu/writer", "vertex layouts", 1);
    return last;
}

// the d3d layer's mark on a stream's Generation: the game announces writes of this buffer only after making them
// (PortMemoryWritten), too late for a wait, so the gpu thread never reads it where it is (D3D.cpp kWrittenBeforeTold)
constexpr uint32_t WrittenBeforeTold = 0x80000000u;

// whether a buffer the cpu rewrites too often to keep is read where it is by the gpu thread, its next lock waiting for that
// read (BufferUse End), instead of its vertices being copied into the ring (EDAY_COPY_DRAWS: copied, as before)
bool ReadInPlace()
{
    static const bool copy = std::getenv("EDAY_COPY_DRAWS") != nullptr;
    return !copy;
}

// the streams of a draw as the gpu thread gets them: those that stay are named, those read in place go as bare memory (no
// id, so the gpu thread converts the vertices it uses from there), of the others the vertices it uses copied
struct DrawStreams {
    Stream Streams[MaxStreams];
    BufferUse* Kept[MaxStreams];
    uint32_t KeptCount = 0;
    BufferUse* Read[MaxStreams];
    uint32_t ReadCount = 0;
    uint32_t Copied = 0, InPlace = 0; // a bit for each
    size_t From[MaxStreams], Bytes[MaxStreams], Total = 0;

    explicit DrawStreams(const DrawState& state)
    {
        std::memcpy(static_cast<void*>(Streams), state.Streams, sizeof(Streams));
        uint32_t seen = 0;
        for (uint32_t i = 0; state.Layout && i < state.Layout->Count; i++) {
            const uint32_t n = state.Layout->Elements[i].Stream;
            if (n >= MaxStreams || seen >> n & 1 || !Streams[n].Data)
                continue;
            seen |= 1u << n;
            if (Streams[n].Id) {
                BufferUse& use = UseOf(Streams[n].Id, Streams[n].Generation);
                if (Keeps(use)) {
                    Kept[KeptCount++] = &use;
                    continue;
                }
                if (ReadInPlace() && use.LockWaits < MostLockWaits && !(Streams[n].Generation & WrittenBeforeTold)) {
                    Read[ReadCount++] = &use;
                    InPlace |= 1u << n;
                    Stream& s = Streams[n];
                    s.Id = 0;
                    s.Generation = 0;
                    s.Offset = 0;
                    continue;
                }
                WRITER_TALLY("gpu/writer", "streams copied: announced after their writes (face morphs)", (Streams[n].Generation & WrittenBeforeTold) != 0);
                WRITER_TALLY("gpu/writer", "streams copied: their locks waited 3 times", use.LockWaits >= MostLockWaits);
            } else {
                WRITER_TALLY("gpu/writer", "streams copied: in no buffer (no id)", 1);
            }
            Copied |= 1u << n;
        }
    }
    void Measure(uint32_t first, uint32_t count)
    {
        for (uint32_t mask = Copied; mask; mask &= mask - 1) {
            const uint32_t n = __builtin_ctz(mask);
            const Stream& s = Streams[n];
            From[n] = std::min(size_t(first) * s.Stride, s.Size);
            Bytes[n] = s.Stride ? std::min(size_t(count) * s.Stride, s.Size - From[n]) : s.Size;
            Total += Round(Bytes[n]);
        }
#ifdef EDAY_CENSUS
        WRITER_TALLY("gpu/writer", "draws with vertices read in place by the gpu thread (not copied)", InPlace != 0);
        for (uint32_t mask = InPlace; mask; mask &= mask - 1) {
            const Stream& s = Streams[__builtin_ctz(mask)];
            const size_t from = std::min(size_t(first) * s.Stride, s.Size);
            WRITER_TALLY("gpu/writer", "bytes of vertices read in place (not copied into the ring)", s.Stride ? std::min(size_t(count) * s.Stride, s.Size - from) : s.Size);
        }
#endif
    }
    // (into the ring, or a draw's heap block)
    template <class To>
    void Write(To& to)
    {
        for (uint32_t mask = Copied; mask; mask &= mask - 1) {
            const uint32_t n = __builtin_ctz(mask);
            Stream& s = Streams[n];
            void* at = to.Take(Bytes[n]);
            std::memcpy(at, static_cast<const uint8_t*>(s.Data) + From[n], Bytes[n]);
            WRITER_TALLY("gpu/writer", "bytes of vertices copied into the ring", Bytes[n]);
            // (the vertices keep their numbers)
            s.Data = static_cast<const uint8_t*>(at) - From[n];
            s.Size = From[n] + Bytes[n];
            s.Id = 0;
            s.Generation = 0;
            s.Offset = 0;
        }
    }
    // after the draw's command: a lock of these buffers waits until the gpu thread is past it
    void Mark()
    {
        for (uint32_t i = 0; i < KeptCount; i++)
            Kept[i]->End = GWritten;
        for (uint32_t i = 0; i < ReadCount; i++)
            Read[i]->End = GWritten;
    }
};

// a heap block for the indices and copied vertices of a draw too large for the ring, so that the writer need not wait for the
// gpu thread to read the game's memory; the gpu thread frees it after the draw (EDAY_NO_DRAW_HEAP: waits as before)
struct HeapBlock {
    uint8_t* Block = nullptr;
    uint8_t* At = nullptr;
    size_t Bytes = 0;

    explicit HeapBlock(size_t bytes)
    {
        static const bool off = std::getenv("EDAY_NO_DRAW_HEAP") != nullptr;
        if (!bytes || off || GDrawCopies.load() + bytes > MostDrawCopies)
            return;
        Block = At = static_cast<uint8_t*>(std::malloc(bytes));
        if (!Block)
            return;
        Bytes = bytes;
        GDrawCopies += bytes;
        CENSUS_ADD("gpu/writer", "bytes of large draws copied to the heap (no wait for the gpu thread)", bytes);
    }
    void* Take(size_t bytes)
    {
        void* at = At;
        At += Round(bytes);
        return at;
    }
    // after the draw's command
    void Hand()
    {
        Writer(Op::FreeCopy, sizeof(FreeCopyCommand)).Put(FreeCopyCommand{Block, Bytes});
    }
};

// the slots of mask only (those set since the last draw), as WriteSlots writes them
template <class T, size_t N>
bool WriteSetSlots(Writer& to, const T (&now)[N], T (&last)[N], uint32_t mask)
{
    uint32_t changed = 0;
    for (uint32_t m = mask; m; m &= m - 1) {
        const uint32_t i = __builtin_ctz(m);
        if (std::memcmp(&now[i], &last[i], sizeof(T)) != 0)
            changed |= 1u << i;
    }
    if (!changed)
        return false;
    to.Put(changed);
    for (uint32_t m = changed; m; m &= m - 1) {
        const uint32_t i = __builtin_ctz(m);
        std::memcpy(static_cast<void*>(&last[i]), &now[i], sizeof(T));
        to.Put(now[i]);
    }
    return true;
}

template <class T, size_t N>
bool WriteSlots(Writer& to, const T (&now)[N], T (&last)[N])
{
    if (std::memcmp(now, last, sizeof(now)) == 0)
        return false;
    uint32_t& mask = to.Put(uint32_t(0));
    for (uint32_t i = 0; i < N; i++) {
        if (std::memcmp(&now[i], &last[i], sizeof(T)) == 0)
            continue;
        std::memcpy(static_cast<void*>(&last[i]), &now[i], sizeof(T));
        to.Put(now[i]);
        mask |= 1u << i;
    }
    return true;
}

bool WriteConstants(Writer& to, const float* constants, uint64_t* changed)
{
    // port dev aid: EDAY_ALL_CONSTANTS sends every register with every draw (as the mac does)
    static const bool all = std::getenv("EDAY_ALL_CONSTANTS") != nullptr;
    if (all)
        std::memset(changed, 0xff, ConstantRegisters / 8);
    bool any = false;
    for (uint32_t at = 0; at < ConstantRegisters;) {
        const uint64_t bits = changed[at / 64] >> at % 64;
        if (!bits) {
            at = (at / 64 + 1) * 64;
            continue;
        }
        at += __builtin_ctzll(bits);
        uint32_t end = at;
        while (end < ConstantRegisters) {
            const uint64_t clear = ~(changed[end / 64] >> end % 64);
            const uint32_t left = 64 - end % 64, set = clear ? std::min<uint32_t>(__builtin_ctzll(clear), left) : left;
            end += set;
            if (set < left)
                break;
        }
        to.Put(uint32_t(at << 16 | (end - at)));
        std::memcpy(to.Take((end - at) * 16), constants + at * 4, (end - at) * 16);
        WRITER_TALLY("gpu/writer", "bytes of constants copied into the ring", (end - at) * 16);
        WRITER_TALLY("gpu/writer", "runs of constants copied into the ring", 1);
        at = end;
        any = true;
    }
    if (any) {
        to.Put(uint32_t(0));
        std::memset(changed, 0, ConstantRegisters / 8);
    }
    return any;
}

bool GNextCovers; // NextDrawCovers, under Lock

void WriteState(Writer& to, const DrawState& state, const Stream* streams)
{
    uint16_t parts = GNextCovers ? PartCovers : 0;
    GNextCovers = false;
    const bool stateKnown = state.StateAt && state.StateAt == GLast.StateAt && &state == GLast.Of;
    GLast.Of = &state;
    GLast.StateAt = state.StateAt;
    WRITER_TALLY("gpu/writer", "draws whose render state was known by its stamp (not compared)", stateKnown);
    if (!stateKnown && std::memcmp(&state.State, &GLast.State, sizeof(RenderState)) != 0) {
        std::memcpy(static_cast<void*>(&GLast.State), &state.State, sizeof(RenderState));
        std::memcpy(to.Take(sizeof(RenderState)), &state.State, sizeof(RenderState));
        parts |= PartState;
    }
    if (std::memcmp(state.Targets, GLast.Targets, sizeof(GLast.Targets)) != 0 || state.DepthTarget != GLast.DepthTarget) {
        std::memcpy(GLast.Targets, state.Targets, sizeof(GLast.Targets));
        GLast.DepthTarget = state.DepthTarget;
        std::memcpy(to.Take(sizeof(state.Targets)), state.Targets, sizeof(state.Targets));
        to.Put(state.DepthTarget);
        parts |= PartTargets;
    }
    // the d3d layer says which slots it set (const_cast: the masks are the backend's to clear)
    DrawState& changing = const_cast<DrawState&>(state);
    if (WriteSetSlots(to, state.Textures, GLast.Textures, changing.TexturesSet))
        parts |= PartTextures;
    if (WriteSetSlots(to, state.Samplers, GLast.Samplers, changing.SamplersSet))
        parts |= PartSamplers;
    changing.TexturesSet = changing.SamplersSet = 0;
    // (null: the draw has its streams from its kept block)
    if (streams && WriteSlots(to, *reinterpret_cast<const Stream (*)[MaxStreams]>(streams), GLast.Streams))
        parts |= PartStreams;
    if (WriteConstants(to, state.VertexConstants, state.VertexChanged))
        parts |= PartVertex;
    if (WriteConstants(to, state.PixelConstants, state.PixelChanged))
        parts |= PartPixel;
    if (std::memcmp(state.BoolConstants, GLast.Bools, sizeof(GLast.Bools)) != 0) {
        std::memcpy(GLast.Bools, state.BoolConstants, sizeof(GLast.Bools));
        std::memcpy(to.Take(sizeof(GLast.Bools)), GLast.Bools, sizeof(GLast.Bools));
        parts |= PartBools;
    }
    to.Head().Parts = parts;
#ifdef EDAY_CENSUS
    WRITER_TALLY("gpu/writer", "draws written", 1);
    WRITER_TALLY("gpu/writer", "draws with other render states", (parts & PartState) != 0);
    WRITER_TALLY("gpu/writer", "draws with other targets", (parts & PartTargets) != 0);
    WRITER_TALLY("gpu/writer", "draws with other textures", (parts & PartTextures) != 0);
    WRITER_TALLY("gpu/writer", "draws with other samplers", (parts & PartSamplers) != 0);
    WRITER_TALLY("gpu/writer", "draws with other streams", (parts & PartStreams) != 0);
    WRITER_TALLY("gpu/writer", "draws with other vertex constants", (parts & PartVertex) != 0);
    WRITER_TALLY("gpu/writer", "draws with other pixel constants", (parts & PartPixel) != 0);
    WRITER_TALLY("gpu/writer", "draws with nothing but their vertices new", parts == 0);
    static Shader lastPixel, lastVertex;
    WRITER_TALLY("gpu/writer", "draws with other shaders", state.PixelShader != lastPixel || state.VertexShader != lastVertex);
    lastPixel = state.PixelShader;
    lastVertex = state.VertexShader;
#endif
}

void WaitForBuffer(uint64_t id)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (const auto found = GBuffers.find(id); found != GBuffers.end()) {
        BufferUse& use = found->second;
        // a buffer read in place that the game locks again before the gpu thread is past its draw: copied once this repeats
        if (!Keeps(use) && use.LockWaits < MostLockWaits && Done() < use.End) {
            use.LockWaits++;
            WRITER_TALLY("gpu/writer", "locks of buffers read in place that waited for the gpu thread", 1);
            WRITER_TALLY("gpu/writer", "buffers read in place copied again from now (their locks waited 3 times)", use.LockWaits == MostLockWaits);
        }
        WaitUntil(use.End);
    }
}

void WaitForAll()
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    WaitUntil(GWritten);
}

// host::GTakeBackVideo: the game is about to take the memory lent to textures
void TakeBackVideo()
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::TakeBack, sizeof(uint32_t)).Put(uint32_t(0));
    WaitUntil(GWritten);
}

}

Texture CreateTexture(const TextureDesc& desc)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "textures made (record and command)");
    const bool first = GWork < 0;
    const Texture texture = gpu::NewTexture(desc);
    Writer(Op::MakeTexture, sizeof(Texture)).Put(texture);
    // the first sets vitaGL up, which takes the memory that is free
    if (first) {
        WaitUntil(GWritten);
        GWaits = {WaitForBuffer, WaitForAll};
        host::GTakeBackVideo = TakeBackVideo;
    }
    return texture;
}

void DestroyTexture(Texture texture)
{
    if (!texture)
        return;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::DestroyTexture, sizeof(Texture)).Put(texture);
}

void ForgetBuffer(uint64_t id)
{
    if (!id)
        return;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::ForgetBuffer, sizeof(uint64_t)).Put(id);
}

void UploadTexture(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    if (!texture || !data)
        return;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    UploadCommand command = {texture, level, slice, rowBytes, width, height, data, 0};
    const size_t bytes = gpu::UploadBytes(texture, rowBytes, height);
    CENSUS_SCOPE("gpu/writer", "texture uploads written");
    CENSUS_ADD("gpu/writer", "bytes of textures to upload", bytes);
    const bool inside = bytes <= MostInline;
    if (!inside && GUploads.load() + bytes <= MostUploads) {
        if (void* copy = std::malloc(bytes)) {
            CENSUS_ADD("gpu/writer", "bytes of large uploads copied to the heap", bytes);
            command.Data = std::memcpy(copy, data, bytes);
            command.Owned = bytes;
            GUploads += bytes;
        }
    }
    {
        Writer to(Op::Upload, Round(sizeof(command)) + (inside ? bytes : 0));
        UploadCommand& put = to.Put(command);
        if (inside)
            put.Data = std::memcpy(to.Take(bytes), data, bytes);
    }
    if (!inside && !command.Owned) {
        CENSUS_ADD("gpu/writer", "large uploads not copied: the whole ring waited for", 1);
        WaitUntil(GWritten);
    }
}

uint64_t UploadTextureBorrowed(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    if (!texture || !data)
        return 0;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "texture uploads written, borrowed (no copy)");
    {
        Writer to(Op::Upload, Round(sizeof(UploadCommand)));
        to.Put(UploadCommand{texture, level, slice, rowBytes, width, height, data, 0});
    }
    return GWritten;
}

bool UploadIsTaken(uint64_t place)
{
    if (Done() < place)
        return false;
    // (the present after it done on the gpu itself: the fence of the last present)
    return !gpu::InPlaceOn() || (Done() >= GPresentEnd && static_cast<int32_t>(gpu::ScenesDone() - gpu::GPresentFence.load(std::memory_order_acquire)) >= 0);
}

void UploadTaken(uint64_t place)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    WaitUntil(place);
    if (!gpu::InPlaceOn())
        return;
    // the gpu reads the planes where they lie (VitaGfx.cpp ReadInPlace): the frames shown so far done on the gpu itself
    WaitUntil(GPresentEnd);
    const uint32_t fence = gpu::GPresentFence.load(std::memory_order_acquire);
    const unsigned long long start = sceKernelGetProcessTimeWide();
    while (static_cast<int32_t>(gpu::ScenesDone() - fence) < 0) {
        if (sceKernelGetProcessTimeWide() - start > 200000) {
            static int told;
            if (told++ < 8)
                vita::Log("movie planes: the gpu fence did not reach %u in 200 ms (at %u)", unsigned(fence), unsigned(gpu::ScenesDone()));
            break;
        }
        sceKernelDelayThread(200);
    }
}

#ifdef EDAY_CENSUS
// the code that sets the targets, told by the d3d layer: what comes next is counted as its pass
void CensusCaller(const void* caller)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    static const void* last;
    if (GWork < 0 || caller == last)
        return;
    last = caller;
    Writer(Op::Caller, sizeof(caller)).Put(caller);
}
#endif

bool TakesCorners(Shader shader) { return gpu::TakesCorners(shader); }

uint32_t PageSum(const void* data, size_t bytes)
{
    uint32_t sum = 2166136261u;
    const uint8_t* at = static_cast<const uint8_t*>(data);
    for (; bytes >= 4; bytes -= 4, at += 4) {
        uint32_t word;
        std::memcpy(&word, at, 4);
        sum = (sum ^ word) * 16777619u;
    }
    return sum;
}

uint32_t TakePageRequest(TexturePage* page) { return gpu::TakePageRequest(page); }
void GivePage(uint32_t request, void* data, size_t bytes) { gpu::GivePage(request, data, bytes); }

void SetTexturePage(Texture texture, const TexturePage& page)
{
    if (!texture)
        return;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::Page, Round(sizeof(PageCommand))).Put(PageCommand{texture, page});
}

Shader CreateShader(bool pixel, const void* code)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "shaders read (microcode parsed)");
    CENSUS_HOLD("gpu/writer", "shaders (never let go of)", 1);
    return gpu::CreateShader(pixel, code);
}

void DestroyShader(Shader) {}

void BeginExport(void* target, size_t bytes)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    gpu::BeginExport(target, bytes);
}

void EndExport()
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    gpu::EndExport();
}

uint64_t WaitedUs() { return GWaitedAll.load(std::memory_order_relaxed); }

// dev aid: EDAY_SKIP_DRAWS drops every draw here, after the cpu's visibility draws (what the render thread costs
// without recording them)
bool SkipDraws()
{
    static int skipState = -1;
    if (__builtin_expect(skipState < 0, 0))
        skipState = (std::getenv("EDAY_SKIP_DRAWS") != nullptr) ? 1 : 0;
    const bool skip = skipState != 0;
    return skip;
}

void NextDrawCovers()
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    GNextCovers = true;
}

void Draw(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "draw written (vertices in order)");
    if (gpu::OnCpu(state, primitive, start, count) || !count || SkipDraws())
        return;
    DrawStreams streams(state);
    streams.Measure(start, count);
    const bool inside = streams.Total <= MostInline;
    {
        Writer to(Op::Draw, sizeof(DrawCommand) + MostState + (inside ? streams.Total : 0));
        to.Put(DrawCommand{state.VertexShader, state.PixelShader, LayoutOf(state.Layout), primitive, start, count, 0, nullptr,
                           inside ? static_cast<uint32_t>(streams.Total) : 0});
        if (inside)
            streams.Write(to);
        WriteState(to, state, streams.Streams);
    }
    streams.Mark();
    if (!inside)
        WaitUntil(GWritten);
}

void DrawIndexed(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "draw written (indices copied)");
    if (gpu::OnCpu(state, primitive, indices, indexBytes, count) || !count || SkipDraws())
        return;
    WRITER_TALLY("gpu/writer", "indices looked through for their range", count);
    DrawStreams streams(state);
    uint32_t least = 0xffffffff, most = 0;
    const auto index = [&](uint32_t i) {
        return indexBytes == 2 ? uint32_t(static_cast<const uint16_t*>(indices)[i]) : static_cast<const uint32_t*>(indices)[i];
    };
    for (uint32_t i = 0; i < count; i++) {
        least = std::min(least, index(i));
        most = std::max(most, index(i));
    }
    if (most - least >= 65536)
        return;
    streams.Measure(least, most - least + 1);
    const size_t indexSize = size_t(count) * indexBytes, all = streams.Total + Round(indexSize);
    const bool inside = all <= MostInline;
    HeapBlock heap(inside ? 0 : all);
    {
        Writer to(Op::DrawIndexed, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + MostState + (inside ? all : 0));
        DrawCommand& put = to.Put(DrawCommand{state.VertexShader, state.PixelShader, LayoutOf(state.Layout), primitive, 0, count, indexBytes, indices,
                                                  inside ? static_cast<uint32_t>(all) : 0});
        to.Put(gpu::IndexRange{});
        if (inside) {
            put.Indices = std::memcpy(to.Take(indexSize), indices, indexSize);
            streams.Write(to);
        } else if (heap.Block) {
            put.Indices = std::memcpy(heap.Take(indexSize), indices, indexSize);
            streams.Write(heap);
        }
        WriteState(to, state, streams.Streams);
    }
    streams.Mark();
    if (heap.Block)
        heap.Hand();
    else if (!inside)
        WaitUntil(GWritten);
}

bool DrawSprites(const DrawState& state, const VertexLayout* corners, uint32_t first, uint32_t sprites)
{
    for (uint32_t i = 0; i < corners->Count; i++)
        if (corners->Elements[i].Stream != 0)
            return false;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE_FEW("gpu/writer", "sprites written (four corners each)");
    if (SkipDraws())
        return true;
    // two triangles a sprite, the same for every draw
    constexpr uint32_t Most = 256;
    static uint16_t quads[Most * 6];
    if (!quads[1]) {
        for (uint32_t i = 0; i < Most * 6; i++) {
            static constexpr uint8_t corner[6] = {0, 1, 2, 0, 2, 3};
            quads[i] = static_cast<uint16_t>(i / 6 * 4 + corner[i % 6]);
        }
    }
    const Stream& from = state.Streams[0];
    const uint32_t stride = from.Stride, wide = stride + 4;
    uint32_t numbers[4];
    for (uint32_t i = 0; i < 4; i++) {
        const float number = static_cast<float>(i);
        std::memcpy(&numbers[i], &number, 4);
        if (from.BigEndian)
            numbers[i] = __builtin_bswap32(numbers[i]);
    }
    static Stream streams[MaxStreams];
    std::memcpy(static_cast<void*>(streams), state.Streams, sizeof(streams));
    const uint8_t* in = static_cast<const uint8_t*>(from.Data) + size_t(first) * stride;
    const uint32_t most = std::max<uint32_t>(std::min<uint32_t>(Most, MostInline / (size_t(wide) * 4)), 1);
    while (sprites) {
        const uint32_t count = std::min(sprites, most), bytes = count * 4 * wide;
        Writer to(Op::DrawIndexed, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + MostState + bytes);
        to.Put(DrawCommand{state.VertexShader, state.PixelShader, LayoutOf(corners), 4, 0, count * 6, 2, quads, Round(bytes)});
        to.Put(gpu::IndexRange{0, count * 4 - 1});
        uint8_t* out = static_cast<uint8_t*>(to.Take(bytes));
        streams[0] = {out, bytes, wide, from.BigEndian, 0, 0};
        for (uint32_t i = 0; i < count; i++, in += stride) {
            for (uint32_t number : numbers) {
                std::memcpy(out, in, stride);
                std::memcpy(out + stride, &number, 4);
                out += wide;
            }
        }
        WriteState(to, state, streams);
        sprites -= count;
    }
    return true;
}

namespace {

// a kept-buffer draw whose buffers the cpu writes too often to keep: the same command the d3d layer's widened indices made
// through DrawIndexed, its indices widened straight into the ring (EDAY_NO_RING_WIDEN: refused, the d3d layer widens)
bool WidenInRing()
{
    static const bool off = std::getenv("EDAY_NO_RING_WIDEN") != nullptr;
    return !off;
}

bool WriteWidened(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                  int32_t baseVertex, DrawStreams* made = nullptr)
{
    CENSUS_SCOPE("gpu/writer", "draw written (kept buffers refused, indices widened into the ring)");
    WRITER_TALLY("gpu/writer", "indices looked through for their range", count);
    const uint16_t* const raw = static_cast<const uint16_t*>(source.Data) + startIndex;
    const auto value = [&](uint32_t i) { return uint32_t(source.BigEndian ? __builtin_bswap16(raw[i]) : raw[i]); };
    uint32_t least = 0xffff, most = 0;
    for (uint32_t i = 0; i < count; i++) {
        least = std::min(least, value(i));
        most = std::max(most, value(i));
    }
    const uint32_t base = static_cast<uint32_t>(baseVertex);
    least += base;
    most += base;
    // (as DrawIndexed: a range past 16 bits is not drawn)
    if (most < least || most - least >= 65536)
        return true;
    std::optional<DrawStreams> own;
    DrawStreams& streams = made ? *made : own.emplace(state);
    streams.Measure(least, most - least + 1);
    // the indices go narrowed to 16 bits from least with their range, so the gpu thread need not look through them again
    // (EDAY_NO_WRITER_RANGE: widened to 32 bits, the range found again there)
    static const bool wideOnly = std::getenv("EDAY_NO_WRITER_RANGE") != nullptr;
    const uint32_t indexBytes = wideOnly ? 4 : 2;
    const size_t indexSize = size_t(count) * indexBytes, all = streams.Total + Round(indexSize);
    const bool inside = all <= MostInline;
    HeapBlock heap(inside ? 0 : all);
    // (with neither, the gpu thread reads them here and the game's vertices in place, waited for below)
    static std::vector<uint32_t> outside;
    {
        Writer to(Op::DrawIndexed, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + MostState + (inside ? all : 0));
        DrawCommand& put = to.Put(DrawCommand{state.VertexShader, state.PixelShader, LayoutOf(state.Layout), primitive, 0, count, indexBytes, nullptr,
                                              inside ? static_cast<uint32_t>(all) : 0});
        to.Put(wideOnly ? gpu::IndexRange{} : gpu::IndexRange{least, most});
        void* at;
        if (inside) {
            at = to.Take(indexSize);
        } else if (heap.Block) {
            at = heap.Take(indexSize);
        } else {
            outside.resize(count);
            at = outside.data();
        }
        if (wideOnly) {
            uint32_t* const wide = static_cast<uint32_t*>(at);
            for (uint32_t i = 0; i < count; i++)
                wide[i] = value(i) + base;
        } else {
            uint16_t* const narrow = static_cast<uint16_t*>(at);
            const uint32_t from = least - base;
            for (uint32_t i = 0; i < count; i++)
                narrow[i] = static_cast<uint16_t>(value(i) - from);
        }
        put.Indices = at;
        if (inside)
            streams.Write(to);
        else if (heap.Block)
            streams.Write(heap);
        WriteState(to, state, streams.Streams);
    }
    streams.Mark();
    if (heap.Block)
        heap.Hand();
    else if (!inside)
        WaitUntil(GWritten);
    return true;
}

}

bool DrawIndexedBuffer(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                       int32_t baseVertex)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (!source.Id || !source.Data || source.Bytes != 2 || baseVertex < 0 || size_t(startIndex + count) * 2 > source.Size)
        return false;
    CENSUS_SCOPE_FEW("gpu/writer", "draw written (kept buffers)");
    if (gpu::OnCpu(state, primitive, source, startIndex, count, baseVertex) || !count || SkipDraws())
        return true;
#ifdef EDAY_CENSUS
    // (a skinned partition sets its bones, three registers each, before its draw)
    const bool skinned = __builtin_popcountll(state.VertexChanged[0]) + __builtin_popcountll(state.VertexChanged[1]) +
                             __builtin_popcountll(state.VertexChanged[2]) + __builtin_popcountll(state.VertexChanged[3]) > 36;
    WRITER_TALLY("gpu/writer", "kept-buffer draws with over 36 vertex registers set (skinned)", skinned);
#endif
    BufferUse& indices = UseOf(source.Id, source.Generation);
    if (!Keeps(indices)) {
        WRITER_TALLY("gpu/writer", "draws copied: index buffer changed over 8 times", 1);
        WRITER_TALLY("gpu/writer", "draws copied: of them skinned (over 36 vertex registers set)", skinned);
        if (WidenInRing())
            return WriteWidened(state, primitive, source, startIndex, count, baseVertex);
        return false;
    }
    DrawStreams streams(state);
    if (streams.Copied || streams.InPlace) {
        WRITER_TALLY("gpu/writer", "draws copied: vertices changed over 8 times or in no buffer", 1);
        WRITER_TALLY("gpu/writer", "draws copied: of them skinned (over 36 vertex registers set)", skinned);
        if (WidenInRing())
            return WriteWidened(state, primitive, source, startIndex, count, baseVertex, &streams);
        return false;
    }
    {
        Writer to(Op::DrawBuffer, sizeof(BufferCommand) + MostState);
        to.Put(BufferCommand{{state.VertexShader, state.PixelShader, LayoutOf(state.Layout), primitive, startIndex, count, 2, nullptr, 0}, source, baseVertex});
        WriteState(to, state, streams.Streams);
    }
    streams.Mark();
    indices.End = GWritten;
    return true;
}

bool ReadyKept(KeptDraw& draw, const VertexLayout* layout)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    const IndexSource& source = draw.Source;
    if (!source.Id || !source.Data || source.Bytes != 2 || size_t(draw.Start + draw.Count) * 2 > source.Size || !draw.Count)
        return false;
    // every stream the layout reads has to be the block's
    uint32_t read = 0;
    for (uint32_t i = 0; layout && i < layout->Count; i++)
        read |= 1u << layout->Elements[i].Stream;
    if (!read || (read & ~draw.StreamMask))
        return false;
    std::memset(draw.Uses, 0, sizeof(draw.Uses));
    for (uint32_t i = 0; i <= KeptDraw::MaxKeptStreams; i++) {
        const bool indices = i == KeptDraw::MaxKeptStreams;
        // (an empty stream is read as nothing, as in any draw)
        if (!indices && (!(draw.StreamMask >> i & 1) || !draw.Streams[i].Data))
            continue;
        if (!indices && !draw.Streams[i].Id)
            return false;
        BufferUse& use = indices ? UseOf(source.Id, source.Generation) : UseOf(draw.Streams[i].Id, draw.Streams[i].Generation);
        if (!Keeps(use))
            return false;
        draw.Uses[i] = &use;
    }
    return true;
}

// whether a block's triangles are the ones after another's in the same buffers, with the same textures and constants
static bool Follows(const KeptDraw& draw, const KeptDraw& last, uint32_t end)
{
    if (draw.Start != end || draw.Source.Id != last.Source.Id || draw.Primitive != 4 || last.Primitive != 4 || draw.TextureMask != last.TextureMask ||
        draw.StreamMask != last.StreamMask || draw.RunCount != last.RunCount || draw.BoolMask != last.BoolMask || draw.BoolBits != last.BoolBits ||
        draw.Source.Generation != last.Source.Generation || draw.Source.Data != last.Source.Data)
        return false;
    if (std::memcmp(draw.Textures, last.Textures, __builtin_popcount(draw.TextureMask) * sizeof(Texture)) != 0)
        return false;
    for (uint32_t mask = draw.StreamMask; mask; mask &= mask - 1)
        if (std::memcmp(&draw.Streams[__builtin_ctz(mask)], &last.Streams[__builtin_ctz(mask)], sizeof(Stream)) != 0)
            return false;
    uint32_t values = 0;
    for (uint32_t i = 0; i < draw.RunCount; i++) {
        if (draw.Runs[i].Start != last.Runs[i].Start || draw.Runs[i].Count != last.Runs[i].Count)
            return false;
        values += draw.Runs[i].Count;
    }
    return std::memcmp(draw.Values, last.Values, values * 16) == 0;
}

// the last command when it draws a kept block, for a block that only goes on with it (under Lock)
static struct {
    KeptCommand* Command;
    const KeptDraw* Draw;
    uint64_t Start, End; // its place in the ring
} GLastKept;

// the draw just written goes with the command before it: nothing differs but the range of indices, and the gpu thread was not told
// of that command yet
static bool JoinKept(const Writer& to, const KeptCommand& command)
{
    static const bool off = std::getenv("EDAY_NO_JOIN") != nullptr;
    if (off || !GLastKept.Command || GLastKept.End != GWritten || reinterpret_cast<const Header*>(to.First)->Parts != 0 ||
        int32_t(static_cast<uint32_t>(GLastKept.Start) - GKicked.load(std::memory_order_relaxed)) < 0)
        return false;
    KeptCommand& last = *GLastKept.Command;
    if (last.Vertex != command.Vertex || last.Pixel != command.Pixel || last.Layout != command.Layout ||
        !Follows(*command.Kept, *GLastKept.Draw, GLastKept.Draw->Start + GLastKept.Draw->Count + last.More))
        return false;
    last.More += command.Kept->Count;
    return true;
}

bool DrawKept(const DrawState& state, KeptDraw& draw)
{
    if (!state.Targets[0])
        return false;
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (SkipDraws())
        return true;
    {
        Writer to(Op::DrawKept, sizeof(KeptCommand) + MostState);
        KeptCommand& command = to.Put(KeptCommand{state.VertexShader, state.PixelShader, LayoutOf(state.Layout), &draw, 0});
        WriteState(to, state, nullptr);
        if (JoinKept(to, command)) {
            WRITER_TALLY("gpu/writer", "kept sections joined with the one before", 1);
            to.At = to.First;
        } else {
            GLastKept = {&command, &draw, GWritten, GWritten + uint64_t(to.At - to.First)};
        }
    }
    for (void* use : draw.Uses)
        if (use)
            static_cast<BufferUse*>(use)->End = GWritten;
    WRITER_TALLY("gpu/writer", "draws of kept sections", 1);
    return true;
}

void LeaveKept(const KeptDraw& draw)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    const Texture* texture = draw.Textures;
    for (uint32_t mask = draw.TextureMask; mask; mask &= mask - 1)
        GLast.Textures[__builtin_ctz(mask)] = *texture++;
    for (uint32_t mask = draw.StreamMask; mask; mask &= mask - 1) {
        const uint32_t n = __builtin_ctz(mask);
        std::memcpy(static_cast<void*>(&GLast.Streams[n]), &draw.Streams[n], sizeof(Stream));
    }
    GLast.Bools[4] = (GLast.Bools[4] & ~draw.BoolMask) | draw.BoolBits;
    WRITER_TALLY("gpu/writer", "kept sections put back into the state", 1);
}

void FreeKept(KeptDraw* draw)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::FreeKept, sizeof(draw)).Put(draw);
}

void Clear(const DrawState& state, uint32_t flags, const int32_t* rect, const float* color, float depth, uint32_t stencil)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    ClearCommand command = {state.Targets[0], state.DepthTarget, flags, stencil, depth, rect != nullptr, color != nullptr, {}, {}};
    if (rect)
        std::copy_n(rect, 4, command.Rect);
    if (color)
        std::copy_n(color, 4, command.Color);
    Writer(Op::Clear, sizeof(command)).Put(command);
}

void Copy(Texture from, const int32_t* rect, Texture to, uint32_t level, uint32_t slice, int32_t toX, int32_t toY, float scale)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CopyCommand command = {from, to, rect != nullptr, {}, level, slice, toX, toY, scale};
    if (rect)
        std::copy_n(rect, 4, command.Rect);
    Writer(Op::Copy, sizeof(command)).Put(command);
}

void Blit(Texture from, uint32_t fromLevel, uint32_t fromSlice, Texture to, uint32_t toLevel, uint32_t toSlice, bool linear, float scale)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::Blit, sizeof(BlitCommand)).Put(BlitCommand{from, to, fromLevel, fromSlice, toLevel, toSlice, linear, scale});
}

void DrawDepth(const DrawState& state, Texture distances, float slope, float offset)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::DrawDepth, sizeof(DepthCommand)).Put(DepthCommand{state.DepthTarget, distances, slope, offset});
}

void DrawDistances(Texture target, Texture depth, float slope, float offset, float none)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::DrawDistances, sizeof(DistancesCommand)).Put(DistancesCommand{target, depth, slope, offset, none});
}

// ------------------------------------------------------------------ dynamic resolution

// the 3d views are drawn smaller when frames are over budget because they wait on the gpu: D3DDrv draws them in the top left of
// their targets at ViewScaleSize and the final pass stretches them over the screen. the load is measured at each present (the
// frame's time, the render thread's run time, the gpu thread's run time, sleep and swap), the size is chosen every half second.
// dev switches: EDAY_RENDER_SCALE=0.75 pins a scale (0.5 to 1), EDAY_DYNRES=0 turns it off.
namespace {

// 1 down to 0.5 of the vita's 960x544 by 1/32 (to 480x272)
constexpr int ScaleLevels = 17;
constexpr uint64_t WindowUs = 500000, LogUs = 10000000;
// a frame's time at the console's present interval (30 a second for fallout), with a little room for the display's timing
double BudgetMs() { return port::gfx::FrameBudgetMs() * 1.04; }

float LevelScale(int level) { return 1.f - 0.03125f * static_cast<float>(level); }

// 0 off, 1 pinned, 2 following the load
struct ScaleMode {
    int Mode = 2;
    float Pinned = 1.f;
    ScaleMode()
    {
        const char* off = std::getenv("EDAY_DYNRES");
        const char* pin = std::getenv("EDAY_RENDER_SCALE");
        const float value = pin ? static_cast<float>(std::atof(pin)) : 0.f;
        if (off && off[0] == '0')
            Mode = 0;
        else if (value >= 0.5f && value <= 1.f) {
            Mode = 1;
            Pinned = value;
        }
        if (Mode == 0)
            vita::Log("dynres: off (EDAY_DYNRES=0), 3d views at full size");
        else if (Mode == 1)
            vita::Log("dynres: pinned at %.3f (EDAY_RENDER_SCALE)", double(Pinned));
        else
            vita::Log("dynres: following the load, 3d views 1 to %.3f of full size, budget %.1f ms at the start", double(LevelScale(ScaleLevels - 1)), BudgetMs());
    }
};

const ScaleMode& Mode()
{
    static const ScaleMode mode;
    return mode;
}

std::atomic<int> GScaleLevel{0};

// sums over a window of frames (microseconds)
struct LoadSums {
    uint32_t Frames = 0, GpuFrames = 0;
    uint64_t Wall = 0, Render = 0, GpuWall = 0, GpuCpu = 0, GpuIdle = 0, GpuSwap = 0;
    void Add(const LoadSums& o)
    {
        Frames += o.Frames;
        GpuFrames += o.GpuFrames;
        Wall += o.Wall;
        Render += o.Render;
        GpuWall += o.GpuWall;
        GpuCpu += o.GpuCpu;
        GpuIdle += o.GpuIdle;
        GpuSwap += o.GpuSwap;
    }
};

// a window's load a frame, in ms
struct Load {
    double Frame, Render, GpuCpu, GpuIdle, GpuSwap, GpuWait;
    bool Over, GpuBound, CpuBound;
};

Load LoadOf(const LoadSums& w)
{
    Load l = {};
    const double frames = w.Frames ? w.Frames : 1, gpuFrames = w.GpuFrames ? w.GpuFrames : 1;
    l.Frame = w.Wall / frames / 1000.0;
    l.Render = w.Render / frames / 1000.0;
    l.GpuCpu = w.GpuCpu / gpuFrames / 1000.0;
    l.GpuIdle = w.GpuIdle / gpuFrames / 1000.0;
    l.GpuSwap = w.GpuSwap / gpuFrames / 1000.0;
    // the gpu thread blocked on the gpu: what is neither its own work nor a wait for work (the swap alone when the kernel gives
    // no run times)
    const double gpuWall = w.GpuWall / gpuFrames / 1000.0;
    l.GpuWait = w.GpuCpu ? std::max(0.0, gpuWall - l.GpuCpu - l.GpuIdle) : l.GpuSwap;
    l.Over = l.Frame > BudgetMs();
    l.GpuBound = l.GpuWait > 2.0 && l.GpuWait > 0.2 * l.Frame;
    l.CpuBound = w.Render && l.Render > 0.9 * l.Frame;
    return l;
}

// the frames' choice: a step smaller when over budget and the gpu holds the frame back (two when far behind), a step larger after
// two calm seconds. a size left for a smaller one waits 8 s before it is tried again, twice as long each time it fails within
// 15 s of being tried (up to 2 minutes), so the scale does not swing between two sizes.
struct ScaleChoice {
    uint64_t Left[ScaleLevels] = {}, Wait[ScaleLevels] = {};
    uint64_t RaisedAt = 0;
    int RaisedTo = -1, Calm = 0;
    unsigned Downs = 0, Ups = 0;
    const char* Why = "starting";

    void Decide(const LoadSums& w, uint64_t now)
    {
        if (Mode().Mode != 2 || !w.Frames)
            return;
        const Load l = LoadOf(w);
        const int level = GScaleLevel.load();
        if (l.Over && l.GpuBound && !l.CpuBound) {
            Why = "over budget, waits on the gpu";
            Calm = 0;
            if (level >= ScaleLevels - 1)
                return;
            const int next = std::min(level + (l.GpuWait > 0.5 * l.Frame ? 2 : 1), ScaleLevels - 1);
            Wait[level] = RaisedTo == level && now - RaisedAt < 15000000 ? std::min<uint64_t>(std::max<uint64_t>(Wait[level], 8000000) * 2, 120000000) : 8000000;
            Left[level] = now;
            GScaleLevel = next;
            Downs++;
            return;
        }
        if (l.Over && l.GpuBound) {
            // the render thread and the gpu both full: neither way helps for sure
            Why = "over budget, render thread and gpu both full";
            Calm = 0;
            return;
        }
        Why = !l.Over ? "within budget" : l.CpuBound ? "over budget, render thread full" : "over budget, not waiting on the gpu";
        if (level == 0 || ++Calm < 4 || now - Left[level - 1] < Wait[level - 1])
            return;
        GScaleLevel = level - 1;
        RaisedAt = now;
        RaisedTo = level - 1;
        Calm = 0;
        Ups++;
    }
};

ScaleChoice GChoice;
// the last view's sizes, for the log
int32_t GDrawnSize[2], GFullSize[2];

// (the writer, under Lock) a frame's load taken in at its present: the window decides, every 10 s a log line
void NoteWriterFrame()
{
    static uint64_t lastWall, lastCpu, nextLog;
    static int lastThread;
    static LoadSums window, logged;
    const uint64_t now = sceKernelGetProcessTimeWide(), cpu = ThreadCpu();
    const int thread = sceKernelGetThreadId();
    LoadSums frame;
    if (lastWall && thread == lastThread) {
        frame.Frames = 1;
        frame.Wall = now - lastWall;
        frame.Render = cpu >= lastCpu ? cpu - lastCpu : 0;
    }
    lastWall = now;
    lastCpu = cpu;
    lastThread = thread;
    frame.GpuFrames = GLoadFrames.exchange(0);
    frame.GpuWall = GLoadWall.exchange(0);
    frame.GpuCpu = GLoadCpu.exchange(0);
    frame.GpuIdle = GLoadIdle.exchange(0);
    frame.GpuSwap = GLoadSwap.exchange(0);
    window.Add(frame);
    logged.Add(frame);
    // dev aid: EDAY_DYNRES_SWING=s steps the scale through every level and back, one step each s seconds (vita3k gives no
    // run times, so the load never moves it there)
    static const uint64_t swing = [] {
        const char* value = std::getenv("EDAY_DYNRES_SWING");
        return value ? uint64_t(std::atoi(value)) * 1000000 : 0;
    }();
    if (window.Wall >= WindowUs) {
        // (a movie's frames say nothing about the world's load: the level stays where the world left it)
        if (!swing && now - ::GMovieFrameAt.load(std::memory_order_relaxed) >= 250000)
            GChoice.Decide(window, now);
        window = {};
    }
    static uint64_t swungAt;
    static int swingStep;
    if (swing && Mode().Mode == 2 && now - swungAt >= swing) {
        swungAt = now;
        const int phase = swingStep++ % (2 * (ScaleLevels - 1));
        GScaleLevel = phase < ScaleLevels - 1 ? phase : 2 * (ScaleLevels - 1) - phase;
        vita::Log("dynres: swing to level %d (%.3f)", GScaleLevel.load(), double(LevelScale(GScaleLevel.load())));
    }
    if (!nextLog)
        nextLog = now + LogUs;
    if (now < nextLog || Mode().Mode == 0)
        return;
    nextLog = now + LogUs;
    const Load l = LoadOf(logged);
    const float scale = Mode().Mode == 1 ? Mode().Pinned : LevelScale(GScaleLevel.load());
    vita::Log("dynres: scale %.3f (%s), view %dx%d of %dx%d; a frame %.1f ms (%.1f fps): render thread cpu %.1f, gpu thread cpu %.1f, waits on the gpu %.1f "
              "(swap %.1f), idle %.1f; %s; %u down, %u up in 10 s",
              double(scale), Mode().Mode == 1 ? "pinned" : "load", int(GDrawnSize[0]), int(GDrawnSize[1]), int(GFullSize[0]), int(GFullSize[1]), l.Frame,
              l.Frame > 0 ? 1000.0 / l.Frame : 0.0, l.Render, l.GpuCpu, l.GpuWait, l.GpuSwap, l.GpuIdle, GChoice.Why, GChoice.Downs, GChoice.Ups);
    GChoice.Downs = GChoice.Ups = 0;
    logged = {};
}

}

void ViewScaleSize(int32_t width, int32_t height, int32_t* drawnWidth, int32_t* drawnHeight)
{
    const ScaleMode& mode = Mode();
    // menus with no world behind them are always drawn whole (VitaGfx.cpp GWorldShown), and so are movies: their cost is the
    // decode on the cpu, which a smaller picture does not lower (hardware test 9: the intro went to 0.5 and showed a cutout)
    const bool movie = sceKernelGetProcessTimeWide() - ::GMovieFrameAt.load(std::memory_order_relaxed) < 250000;
    const float scale = mode.Mode == 0 || movie || !::GWorldShown.load(std::memory_order_relaxed) ? 1.f
                        : mode.Mode == 1                                           ? mode.Pinned
                                                                                   : LevelScale(GScaleLevel.load());
    *drawnWidth = width;
    *drawnHeight = height;
    // (sizes kept at multiples of 4, so the quarter pictures are the same part of their targets)
    if (scale < 1.f && width >= 16 && height >= 16) {
        *drawnWidth = std::min(width, std::max<int32_t>(4, static_cast<int32_t>(width * scale / 4.f + 0.5f) * 4));
        *drawnHeight = std::min(height, std::max<int32_t>(4, static_cast<int32_t>(height * scale / 4.f + 0.5f) * 4));
    }
    GDrawnSize[0] = *drawnWidth;
    GDrawnSize[1] = *drawnHeight;
    GFullSize[0] = width;
    GFullSize[1] = height;
}

void Present(Texture frontBuffer, uint32_t width, uint32_t height)
{
    port::stages::Frame();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "present written (with the wait for the frame before)");
    NoteWriterFrame();
    Writer(Op::Present, sizeof(PresentCommand)).Put(PresentCommand{frontBuffer, width, height});
#ifdef EDAY_CENSUS
    gpu::GiveTallies(gpu::GWriterTallies);
#endif
    Kick();
    // a frame behind at most
    WaitUntil(GPresentEnd);
    GPresentEnd = GWritten;
}

void GetVideoSize(uint32_t* width, uint32_t* height)
{
    // the vita's own screen
    *width = 960;
    *height = 544;
}

// occlusion queries: not counted on the vita yet, so whatever was asked about counts as seen
Query CreateQuery()
{
    CENSUS_HOLD("gpu/writer", "occlusion queries (none answered: all count as seen)", 1);
    return new uint32_t(0);
}
void DestroyQuery(Query query)
{
    CENSUS_HOLD("gpu/writer", "occlusion queries (none answered: all count as seen)", -1);
    delete static_cast<uint32_t*>(query);
}
void BeginQuery(Query) {}
void EndQuery(Query) {}
bool QueryResult(Query, uint32_t* pixels)
{
    CENSUS_ADD("gpu/writer", "occlusion query results asked for (always seen, so nothing is culled by them)", 1);
    *pixels = 0xffff;
    return true;
}

// open: the ramp is not applied on the vita yet
void SetGammaRamp(const uint16_t (*)[256]) {}

}
