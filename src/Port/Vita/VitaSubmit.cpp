// PortGfx.h on the vita: the game's threads write what they draw into a ring, and the gpu thread reads it and gives it to
// vitaGL (VitaGpu.h). memory the gpu thread reads later (buffers that keep their contents) is named, the rest is copied.
#include "PortStages.h"
#include "PortThread.h"
#include "HostVita.h"
#include "PortLock.h"
#include "VitaGpu.h"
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
extern std::atomic<uint64_t> GKeptPictureAt; // VitaGfx.cpp: when a frame was last drawn over a pause's kept picture

namespace port::gfx {

int GpuThreadId;

namespace gpu {
uint32_t ScenesEnded();                   // VitaGxmFilter.cpp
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
uint32_t StackBytes = 1024 * 1024;
// the most upload data waiting in the heap; past it the caller waits
constexpr size_t MostUploads = 2 * 1024 * 1024;
// all the state a draw can change
constexpr uint32_t MostState = sizeof(DrawState) + ConstantRegisters * 2 * (16 + 4) + 256;
// a buffer that changed this often is copied with each draw (as the backend's own copies end)
constexpr uint32_t MostChanges = 8;

enum class Op : uint16_t { Skip, Draw, DrawIndexed, DrawBuffer, Clear, Resolve, WriteDepth, Present, MakeTexture, DestroyTexture, Forget, Upload, ForgetBuffer, TakeBack, Finish, FreeCopy, PlaceTexture, List, KeepPicture, Count };

struct Header {
    Op What;
    uint16_t Parts; // of the state, with a draw
    uint32_t Bytes; // with the header
};

// the parts of the state that differ from the last draw's, in this order
enum : uint16_t { PartState = 1, PartTargets = 2, PartTextures = 4, PartSamplers = 8, PartStreams = 16, PartVertex = 32, PartPixel = 64, PartBools = 128 };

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
struct ClearCommand {
    Texture Target, Depth;
    uint32_t Flags, Stencil;
    float Far;
    bool HasRect, HasColor;
    int32_t Rect[4];
    float Color[4];
};
struct ResolveCommand {
    Texture From, To;
    bool HasRect;
    int32_t Rect[4];
    uint32_t Slice;
    int32_t X, Y;
    float Scale;
};
struct KeepCommand {
    Texture From, Kept;
};
struct WriteDepthCommand {
    Texture Depth, From;
    float Offset;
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
struct PlaceCommand {
    Texture To;
    const void* Data;
};
// commands recorded apart from the ring, read where they lie
struct ListCommand {
    const uint8_t* First;
    uint32_t Bytes;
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
// the presents of the last frames: where each ends in the ring (writer), and the fence of the gpu's work before it (gpu thread)
constexpr uint32_t KeptPresents = 8;
uint64_t GPresentPlaces[KeptPresents];
std::atomic<uint32_t> GPresentFences[KeptPresents];
uint32_t GPresentsWritten;
std::atomic<uint32_t> GPresentsRun{0};
// the gpu itself is done with everything before this place
uint64_t GGpuDone;
uint32_t GGpuFrames; // and with so many presents
std::atomic<bool> GAsleep{false}, GWaiting{false};
std::atomic<uint32_t> GWaitFor{0};
std::atomic<size_t> GUploads{0};
// bytes of draws too large for the ring waiting in the heap; past the most the writer waits for the ring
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

// a draw from a kept index buffer whose vertices the backend could not keep: its indices widened, its vertices copied
void DrawWidened(const DrawState& state, const BufferCommand& command)
{
    CENSUS_SCOPE("gpu/draw", "kept draws done again with widened indices and copied vertices");
    GPU_TALLY("gpu/draw", "indices widened for them", command.Draw.Count);
    if (command.Source.Bytes == 4)
        return gpu::DrawIndexed(state, command.Draw.Primitive, static_cast<const uint32_t*>(command.Source.Data) + command.Draw.Start, 4, command.Draw.Count);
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

// vertices the cpu skinned carry the number of their writing in the buffer's last word (UnSkeletalRender.cpp): another number than
// the draw's means that the next pose went over them before this thread came to the draw
std::atomic<uint32_t> GSkinnedDraws{0}, GOverwrittenDraws{0};
void CheckSkinned(const DrawState& draw)
{
    const auto* const layout = static_cast<const gpu::KeptLayout*>(draw.Layout);
    for (uint32_t left = layout ? layout->Streams : 0; left; left &= left - 1) {
        const Stream& s = draw.Streams[__builtin_ctz(left)];
        if (!s.Turns || !s.Id || !s.Data || s.Size < 4096 || (s.Size & 4095))
            continue;
        GSkinnedDraws.fetch_add(1, std::memory_order_relaxed);
        if (*reinterpret_cast<const volatile uint32_t*>(static_cast<const uint8_t*>(s.Data) + s.Size - 4) != s.Generation)
            GOverwrittenDraws.fetch_add(1, std::memory_order_relaxed);
    }
}

void Run(const Header& header, ReadState& state)
{
    Reader from = {reinterpret_cast<const uint8_t*>(&header) + Round(sizeof(Header))};
#ifdef EDAY_CENSUS
    // (in the order of Op. a batch that had to go first counts with the command after it)
    static port::census::Node commands[] = {
        {"gpu/thread", "command: skip to the ring's start"}, {"gpu/thread", "command: draw (one in 32 timed)"}, {"gpu/thread", "command: draw, indices copied (one in 32 timed)"},
        {"gpu/thread", "command: draw, kept buffer (one in 32 timed)"}, {"gpu/thread", "command: clear"}, {"gpu/thread", "command: copy (resolve)"},
        {"gpu/thread", "command: write depth"}, {"gpu/thread", "command: present"},
        {"gpu/thread", "command: make texture"}, {"gpu/thread", "command: destroy texture"}, {"gpu/thread", "command: forget a target's picture"}, {"gpu/thread", "command: upload"},
        {"gpu/thread", "command: forget buffer"}, {"gpu/thread", "command: take back memory"},
        {"gpu/thread", "command: finish"}, {"gpu/thread", "command: free a large draw's copy"}, {"gpu/thread", "command: place texture"}, {"gpu/thread", "command: a list of draws"},
        {"gpu/thread", "command: keep a pause's picture"}};
    static_assert(sizeof(commands) / sizeof(commands[0]) == size_t(Op::Count), "a name for each command");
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
    const bool isDraw = header.What == Op::Draw || header.What == Op::DrawIndexed || header.What == Op::DrawBuffer;
    const uint32_t stands = header.What == Op::Skip ? 0 : !isDraw ? 1 : (draws++ & 31) ? 0 : 32;
    const Timed timed = {commands[int(header.What)], stands, stands ? port::census::Now() : 0};
    GPU_TALLY("gpu/ring", "bytes of commands", header.Bytes);
#endif
    static bool afterBuffer;
    if (header.What != Op::DrawBuffer && header.What != Op::Skip)
        afterBuffer = false;
    switch (header.What) {
    case Op::Skip:
        break;
    case Op::Draw: {
        const DrawCommand& c = from.Take<DrawCommand>();
        from.At += c.Inside;
        ReadDraw(from, header.Parts, c, state);
        gpu::Draw(state.Draw, c.Primitive, c.Start, c.Count);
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
        CheckSkinned(state.Draw);
        afterBuffer = gpu::DrawIndexedBuffer(state.Draw, c.Draw.Primitive, c.Source, c.Draw.Start, c.Draw.Count, c.BaseVertex);
        if (!afterBuffer)
            DrawWidened(state.Draw, c);
        break;
    }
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
    case Op::Resolve: {
        const ResolveCommand& c = from.Take<ResolveCommand>();
        gpu::Resolve(c.From, c.HasRect ? c.Rect : nullptr, c.To, c.Slice, c.X, c.Y, c.Scale);
        break;
    }
    case Op::WriteDepth: {
        const WriteDepthCommand& c = from.Take<WriteDepthCommand>();
        gpu::WriteDepth(c.Depth, c.From, c.Offset);
        break;
    }
    case Op::Present: {
        const PresentCommand& c = from.Take<PresentCommand>();
        gpu::Present(c.Front, c.Width, c.Height);
        const uint32_t run = GPresentsRun.load(std::memory_order_relaxed);
        GPresentFences[run % KeptPresents].store(gpu::GPresentFence.load(std::memory_order_acquire), std::memory_order_relaxed);
        GPresentsRun.store(run + 1, std::memory_order_release);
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
    case Op::List: {
        const ListCommand& c = from.Take<ListCommand>();
        for (const uint8_t *at = c.First, *const end = at + c.Bytes; at != end;) {
            const Header& inner = *reinterpret_cast<const Header*>(at);
            at += inner.Bytes;
            Run(inner, state);
        }
        break;
    }
    case Op::MakeTexture:
        gpu::MakeTexture(from.Take<Texture>());
        break;
    case Op::DestroyTexture:
        gpu::DestroyTexture(from.Take<Texture>());
        break;
    case Op::Forget:
        gpu::Forget(from.Take<Texture>());
        break;
    case Op::KeepPicture: {
        const KeepCommand& c = from.Take<KeepCommand>();
        gpu::KeepPicture(c.From, c.Kept);
        break;
    }
    case Op::TakeBack:
        if (from.Take<uint32_t>())
            gpu::ReleaseFreedNow();
        else
            gpu::TakeBackPages();
        break;
    case Op::PlaceTexture: {
        const PlaceCommand& c = from.Take<PlaceCommand>();
        gpu::PlaceTexture(c.To, c.Data);
        break;
    }
    case Op::Finish:
        gpu::FinishGpu();
        break;
    case Op::ForgetBuffer:
        gpu::ForgetBuffer(from.Take<uint64_t>());
        break;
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
            // (a wait the kernel refuses is a look every half millisecond)
            if (sceKernelWaitSema(GWork, 1, nullptr) < 0)
                sceKernelDelayThread(500);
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
    static bool started;
    if (started)
        return;
    started = true;
    GTimed = std::getenv("EDAY_THREAD_TIME") != nullptr;
    GWork = sceKernelCreateSema("gpu work", 0, 0, 1, nullptr);
    GRoom = sceKernelCreateSema("gpu room", 0, 0, 1, nullptr);
    // (the shader compiler goes deep on long programs)
    if (std::getenv("EDAY_COMPILE"))
        StackBytes = 8 * 1024 * 1024;
    // (above the threads that feed it: the last step to the screen goes first)
    const SceUID thread = sceKernelCreateThread("gpu", GpuThread, port::GpuPriority, StackBytes, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0) {
        vita::Log("no gpu thread (0x%08x): nothing can be drawn", static_cast<unsigned>(thread));
        vita::LogMemory("no gpu thread");
        std::abort();
    }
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
        if (sceKernelWaitSema(GRoom, 1, nullptr) < 0)
            sceKernelDelayThread(500);
    }
    if (GTimed) {
        const uint64_t waited = sceKernelGetProcessTimeWide() - start;
        GWaited += static_cast<uint32_t>(waited);
        GWaitedAll += waited;
    }
}

struct List;
uint8_t* RoomIn(List& list, uint32_t bytes);
void WroteTo(List& list, uint32_t bytes);

// a command being written, at most the bytes it asked for in one piece
struct Writer {
    uint8_t* First;
    uint8_t* At;
    List* const To;

    Writer(Op what, size_t most, List* list = nullptr) : To(list)
    {
        const uint32_t room = Round(sizeof(Header)) + Round(most);
        if (To) {
            First = At = RoomIn(*To, room);
            Put(Header{what, 0, 0});
            return;
        }
        Start();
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
        if (To) {
            WroteTo(*To, Head().Bytes);
            return;
        }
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
    // (no value a draw has: the next draw gives all that it reads)
    void Forget()
    {
        std::memset(static_cast<void*>(this), 0xff, sizeof(*this));
        Of = nullptr;
        StateAt = 0;
    }
} GLast;

// a number one thread writes and both recording threads read
template <class T>
struct Shared {
    std::atomic<T> Value{0};
    operator T() const { return Value.load(std::memory_order_relaxed); }
    T operator=(T value)
    {
        Value.store(value, std::memory_order_relaxed);
        return value;
    }
    void operator++(int) { *this = T(*this + 1); }
};

// how the gpu thread comes to a buffer that has an id
struct BufferUse {
    Shared<uint32_t> Generation, Changes;
    uint64_t End = 0; // of the last command that reads it where it is
    bool InList = false; // read by a draw of a list that is not handed in
    // locks that found the gpu thread still to read it while it was read in place; from MostLockWaits on it is copied
    uint32_t LockWaits = 0;
    // of an index buffer: the highest index in it, once looked for in these contents
    Shared<uint32_t> Highest;
    std::atomic<bool> HighestKnown{false};
};
constexpr uint32_t MostLockWaits = 3;
std::unordered_map<uint64_t, BufferUse> GBuffers;
// a new record against the second thread's lookups (all else that changes the map's contents is under Lock)
std::mutex GRecordsLock;

BufferUse& UseOf(uint64_t id, uint32_t generation)
{
    // (records do not move and stay until their buffer is gone, whose id nobody asks for again; ids are handed out in order, so
    // the low bits spread them. EDAY_NO_HELD_RECORDS: the map every time)
    static const bool off = std::getenv("EDAY_NO_HELD_RECORDS") != nullptr;
    static struct {
        uint64_t Id;
        BufferUse* Use;
    } last[1024];
    auto& held = last[id % 1024];
    if (held.Id != id || !held.Use || off) {
        WRITER_TALLY("gpu/writer", "buffer uses looked up in their map (not held)", 1);
        const std::lock_guard<std::mutex> records(GRecordsLock);
        const auto made = GBuffers.try_emplace(id);
        if (made.second) {
            made.first->second.Generation = generation;
            CENSUS_HOLD("gpu/writer", "buffer records", 1);
        }
        held = {id, &made.first->second};
    }
    if (held.Use->Generation != generation) {
        held.Use->Generation = generation;
        held.Use->HighestKnown = false;
        held.Use->Changes++;
        WRITER_TALLY("gpu/writer", "buffers changed since their last draw", 1);
    }
    return *held.Use;
}

bool Keeps(const BufferUse& use)
{
    return use.Changes <= MostChanges;
}

// ---- lists: draws recorded apart from the ring (PortGfx.h DrawList) ----

constexpr uint32_t BlockBytes = 64 * 1024, MostBlocks = 16;
// (a draw with more data goes to the heap)
constexpr size_t MostInlineInList = 16 * 1024;
struct Block {
    uint8_t* Data = nullptr;
    uint32_t At = 0;
    bool Busy = false;    // a list writes into it
    uint32_t Waiting = 0; // lists with draws in it that are not handed in
    uint64_t End = 0;     // of the last command that reads it
};
std::mutex GBlocksLock;
Block GBlocks[MostBlocks];

struct Part {
    Block* In;
    uint32_t From, To;
};
// the draw before, which takes the next triangles of the same buffer with it
struct LastDraw {
    BufferCommand* Command = nullptr;
    uint64_t Place = 0, End = 0;
};
struct List : DrawList {
    int Thread = 0;
    bool Direct = false; // handed in: draws go into the ring
    bool Holds = false;  // the last part's block is this list's to write (left, another list has it)
    WrittenState Last;
    std::vector<Part> Parts;
    std::vector<BufferUse*> Uses;
    LastDraw Before;
    uint64_t Written = 0;
};
LastDraw GBefore;

// memory for bytes in one piece at the list's end; false when the blocks are all in use
bool MakeRoom(List& list, uint32_t bytes)
{
    if (list.Holds && list.Parts.back().To + bytes <= BlockBytes)
        return true;
    const std::lock_guard<std::mutex> guard(GBlocksLock);
    if (list.Holds)
        list.Parts.back().In->Busy = false;
    list.Holds = false;
    Block* best = nullptr;
    for (Block& block : GBlocks)
        if (block.Data && !block.Busy && block.At + bytes <= BlockBytes && (!best || block.At > best->At))
            best = &block;
    for (uint32_t i = 0; i < MostBlocks && !best; i++)
        if (!GBlocks[i].Data && (GBlocks[i].Data = static_cast<uint8_t*>(std::malloc(BlockBytes))))
            best = &GBlocks[i];
        else if (!GBlocks[i].Data)
            break;
    if (!best || bytes > BlockBytes)
        return false;
    best->Busy = list.Holds = true;
    best->Waiting++;
    list.Parts.push_back({best, best->At, best->At});
    return true;
}
uint8_t* RoomIn(List& list, uint32_t) { return list.Parts.back().In->Data + list.Parts.back().To; }
void WroteTo(List& list, uint32_t bytes)
{
    Part& part = list.Parts.back();
    part.To += bytes;
    part.In->At = part.To;
    list.Written += bytes;
}
void LeaveBlock(List& list)
{
    if (!list.Holds)
        return;
    const std::lock_guard<std::mutex> guard(GBlocksLock);
    list.Parts.back().In->Busy = list.Holds = false;
}
void DropParts(List& list)
{
    const std::lock_guard<std::mutex> guard(GBlocksLock);
    for (const Part& part : list.Parts)
        part.In->Waiting--;
    list.Parts.clear();
}

// the lists that are open: the thread that writes the ring, and how it hands them all in
std::atomic<bool> GListsOpen{false};
std::atomic<SceUID> GListsThread{0};
void (*GSettle)();
// the thread that records beside it
std::atomic<SceUID> GListsHelper{0};
// before a command that the draws of an open list must not come after
void SettleDraws()
{
    if (!GListsOpen.load(std::memory_order_acquire))
        return;
    const SceUID self = sceKernelGetThreadId();
    if (self == GListsThread.load())
        return GSettle();
    // (the lists close only once the helper's own chunk is done: waiting here, for memory in the middle of it, would never end)
    if (self == GListsHelper.load())
        return;
    while (GListsOpen.load(std::memory_order_acquire))
        sceKernelDelayThread(200);
}

// the records of buffers that are gone. one is kept while a list is open, which may have it among its uses. (under Lock)
std::vector<uint64_t> GGoneRecords;
void DropRecords()
{
    if (GGoneRecords.empty())
        return;
    const std::lock_guard<std::mutex> records(GRecordsLock);
    for (const uint64_t id : GGoneRecords)
        GBuffers.erase(id);
    CENSUS_HOLD("gpu/writer", "buffer records", -static_cast<int64_t>(GGoneRecords.size()));
    GGoneRecords.clear();
}
void DropRecord(uint64_t id)
{
    GGoneRecords.push_back(id);
    if (!GListsOpen.load(std::memory_order_acquire))
        DropRecords();
}

// the record of a buffer for the thread that changes none: null when it is new or has other contents
BufferUse* ReadyUse(int thread, uint64_t id, uint32_t generation)
{
    static struct {
        uint64_t Id;
        BufferUse* Use;
    } last[2][512];
    auto& held = last[thread][id % 512];
    if (held.Id != id || !held.Use) {
        const std::lock_guard<std::mutex> records(GRecordsLock);
        const auto found = GBuffers.find(id);
        if (found == GBuffers.end())
            return nullptr;
        held = {id, &found->second};
    }
    return held.Use->Generation == generation && Keeps(*held.Use) ? held.Use : nullptr;
}

}

void SetListsHelper() { GListsHelper = sceKernelGetThreadId(); }
DrawList* MakeDrawList(int thread)
{
    List* const list = new List;
    list->Thread = thread;
    return list;
}
void StartDrawList(DrawList* given, bool onlyReady)
{
    List& list = *static_cast<List*>(given);
    LeaveBlock(list);
    DropParts(list);
    list.OnlyReady = onlyReady;
    list.Refused = list.Direct = false;
    list.Draws = 0;
    list.Uses.clear();
    list.Before = {};
    list.Written = 0;
    list.Last.Forget();
}
void EndDrawList(DrawList* list) { LeaveBlock(*static_cast<List*>(list)); }
void SubmitDrawList(DrawList* given)
{
    List& list = *static_cast<List*>(given);
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (list.Direct)
        return;
    LeaveBlock(list);
    for (const Part& part : list.Parts)
        if (part.To != part.From)
            Writer(Op::List, sizeof(ListCommand)).Put(ListCommand{part.In->Data + part.From, part.To - part.From});
    {
        const std::lock_guard<std::mutex> blocks(GBlocksLock);
        for (const Part& part : list.Parts)
            part.In->End = GWritten;
    }
    DropParts(list);
    for (BufferUse* const use : list.Uses) {
        use->End = GWritten;
        use->InList = false;
    }
    list.Uses.clear();
    std::memcpy(static_cast<void*>(&GLast), &list.Last, sizeof(GLast));
    GBefore = {};
    list.Direct = true;
    Kick();
}
void OpenDrawLists(void (*settle)())
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    DropRecords();
    const uint64_t done = Done();
    {
        const std::lock_guard<std::mutex> blocks(GBlocksLock);
        for (Block& block : GBlocks)
            if (!block.Busy && !block.Waiting && block.End <= done)
                block.At = 0;
    }
    GSettle = settle;
    GListsThread = sceKernelGetThreadId();
    GListsOpen.store(true, std::memory_order_release);
}
void CloseDrawLists() { GListsOpen.store(false, std::memory_order_release); }

namespace {

// one layout for all declarations with the same elements. a declaration and its elements stay for good (GfxDraw.cpp), so its address
// names it
// (each recording thread has its own place to look first; which: 0 the ring's and the lists of its thread, 1 the second thread's)
const gpu::KeptLayout* LayoutOf(const VertexLayout* layout, int thread)
{
    static const VertexLayout* lastOfs[2];
    static const gpu::KeptLayout* lasts[2];
    const VertexLayout*& lastOf = lastOfs[thread];
    const gpu::KeptLayout*& last = lasts[thread];
    if (layout == lastOf)
        return last;
    lastOf = layout;
    if (!layout)
        return last = nullptr;
    static struct {
        const VertexLayout* Of;
        const gpu::KeptLayout* Made;
    } held[2][64];
    auto& mine = held[thread][reinterpret_cast<uintptr_t>(layout) / 8 % 64];
    if (mine.Of == layout)
        return last = mine.Made;
    const auto same = [layout](const VertexLayout* o) {
        return o->Count == layout->Count && std::memcmp(o->Elements, layout->Elements, layout->Count * sizeof(VertexElement)) == 0;
    };
    WRITER_TALLY("gpu/writer", "vertex layouts looked up the long way (hash)", 1);
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < layout->Count; i++) {
        const VertexElement& e = layout->Elements[i];
        for (uint32_t value : {e.Stream, e.Offset, e.Type, e.Usage << 8 | e.UsageIndex})
            hash = (hash ^ value) * 16777619u;
    }
    static std::mutex lock;
    const std::lock_guard<std::mutex> guard(lock);
    static std::unordered_multimap<uint32_t, const gpu::KeptLayout*>* madeMap;
    if (!madeMap)
        madeMap = new std::unordered_multimap<uint32_t, const gpu::KeptLayout*>;
    std::unordered_multimap<uint32_t, const gpu::KeptLayout*>& made = *madeMap;
    for (auto found = made.equal_range(hash); found.first != found.second; ++found.first)
        if (same(found.first->second)) {
            mine = {layout, found.first->second};
            return last = found.first->second;
        }
    VertexElement* elements = new VertexElement[layout->Count];
    std::memcpy(elements, layout->Elements, layout->Count * sizeof(VertexElement));
    auto* const kept = new gpu::KeptLayout;
    kept->Elements = elements;
    kept->Count = layout->Count;
    for (uint32_t i = 0; i < layout->Count; i++)
        if (elements[i].Stream < MaxStreams)
            kept->Streams |= 1u << elements[i].Stream;
    last = kept;
    made.emplace(hash, last);
    mine = {layout, last};
    CENSUS_HOLD("gpu/writer", "vertex layouts", 1);
    return last;
}

// the d3d layer's mark on a stream's Generation: the game announces writes of this buffer only after making them
// (PortMemoryWritten), too late for a wait, so the gpu thread never reads it where it is (D3D.cpp kWrittenBeforeTold)
constexpr uint32_t WrittenBeforeTold = 0x80000000u;

// whether a buffer the cpu rewrites too often to keep is read where it is by the gpu thread, its next lock waiting for that
// read (BufferUse End), instead of its vertices being copied into the ring (EDAY_COPY_DRAWS: copied)
bool ReadInPlace()
{
    static const bool copy = std::getenv("EDAY_COPY_DRAWS") != nullptr;
    return !copy;
}

// the streams of a draw as the gpu thread gets them: those that stay are named, those read in place go as bare memory (no
// id, so the gpu thread converts the vertices it uses from there), of the others the vertices it uses copied
struct DrawStreams {
    const gpu::KeptLayout* const Layout;
    Stream Streams[MaxStreams]; // those the layout reads
    BufferUse* Kept[MaxStreams];
    uint32_t KeptCount = 0;
    BufferUse* Read[MaxStreams];
    uint32_t ReadCount = 0;
    uint32_t Copied = 0, InPlace = 0; // a bit for each
    size_t From[MaxStreams], Bytes[MaxStreams], Total = 0;
    bool Ready = true; // (for a list that takes only what is)

    explicit DrawStreams(const DrawState& state) : Layout(LayoutOf(state.Layout, state.List ? static_cast<List*>(state.List)->Thread : 0))
    {
        const List* const only = state.List && state.List->OnlyReady ? static_cast<List*>(state.List) : nullptr;
        for (uint32_t left = Layout ? Layout->Streams : 0; left; left &= left - 1) {
            const uint32_t n = static_cast<uint32_t>(__builtin_ctz(left));
            // (the bytes between its members too, it is compared whole)
            std::memcpy(static_cast<void*>(&Streams[n]), &state.Streams[n], sizeof(Stream));
            if (!Streams[n].Data)
                continue;
            if (only) {
                BufferUse* const use = Streams[n].Id && !Streams[n].Turns ? ReadyUse(only->Thread, Streams[n].Id, Streams[n].Generation) : nullptr;
                if (!use) {
                    Ready = false;
                    return;
                }
                Kept[KeptCount++] = use;
                continue;
            }
            if (Streams[n].Id) {
                BufferUse& use = UseOf(Streams[n].Id, Streams[n].Generation);
                // (read where it is by the gpu: its next lock waits until the gpu is past it, WaitForGpu)
                if (Streams[n].Turns)
                    use.Changes = 0;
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
    // whether a stream the gpu would read where it is ends before this vertex: past the end lies other memory, or none at all
    // and the gpu stops with a page fault
    bool EndsBefore(uint32_t vertex) const
    {
        for (uint32_t left = Layout ? Layout->Streams & ~(Copied | InPlace) : 0; left; left &= left - 1) {
            const Stream& s = Streams[__builtin_ctz(left)];
            if (s.Data && s.Stride && size_t(vertex) * s.Stride >= s.Size)
                return true;
        }
        return false;
    }
    // all vertices copied, those past a stream's end left out (the gpu thread makes them zero)
    void CopyAll()
    {
        KeptCount = ReadCount = 0;
        InPlace = Copied = 0;
        for (uint32_t left = Layout ? Layout->Streams : 0; left; left &= left - 1)
            if (const uint32_t n = static_cast<uint32_t>(__builtin_ctz(left)); Streams[n].Data)
                Copied |= 1u << n;
    }
    void Measure(uint32_t first, uint32_t count)
    {
        if (count && EndsBefore(first + count - 1)) {
            TellPastEnd(first, count);
            CopyAll();
        }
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
    void TellPastEnd(uint32_t first, uint32_t count) const
    {
        static unsigned told;
        if (++told > 24 && (told & (told - 1)))
            return;
        char line[400];
        int at = std::snprintf(line, sizeof(line), "draw past its vertices (time %u): vertices %u to %u;", told, unsigned(first), unsigned(first + count - 1));
        for (uint32_t left = Layout->Streams; left && at < static_cast<int>(sizeof(line)); left &= left - 1) {
            const uint32_t n = static_cast<uint32_t>(__builtin_ctz(left));
            const Stream& s = Streams[n];
            at += std::snprintf(line + at, sizeof(line) - at, " stream %u: buffer %llu at %p, %u bytes, %u a vertex%s;", unsigned(n), static_cast<unsigned long long>(s.Id), s.Data,
                                unsigned(s.Size), unsigned(s.Stride), s.Turns ? ", takes turns" : "");
        }
        vita::Log("%s", line);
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
    static void MarkIn(List& list, BufferUse& use)
    {
        // (the buffers of a list that takes only what is ready are not written while it is open)
        const size_t looked = std::min<size_t>(list.Uses.size(), 6);
        if (std::find(list.Uses.end() - looked, list.Uses.end(), &use) != list.Uses.end())
            return;
        list.Uses.push_back(&use);
        if (!list.OnlyReady)
            use.InList = true;
    }
    // after the draw's command: a lock of these buffers waits until the gpu thread is past it
    void Mark(List* list)
    {
        if (list) {
            for (uint32_t i = 0; i < KeptCount; i++)
                MarkIn(*list, *Kept[i]);
            for (uint32_t i = 0; i < ReadCount; i++)
                MarkIn(*list, *Read[i]);
            return;
        }
        for (uint32_t i = 0; i < KeptCount; i++)
            Kept[i]->End = GWritten;
        for (uint32_t i = 0; i < ReadCount; i++)
            Read[i]->End = GWritten;
    }
};

// a heap block for the indices and copied vertices of a draw too large for the ring, so that the writer need not wait for the
// gpu thread to read the game's memory; the gpu thread frees it after the draw (EDAY_NO_DRAW_HEAP: waits)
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
    void Hand(List* list)
    {
        Writer(Op::FreeCopy, sizeof(FreeCopyCommand), list).Put(FreeCopyCommand{Block, Bytes});
    }
};

// the slots of mask that differ from the last draw's: a bit for each, then the slots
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

// the most a draw's state takes with the registers that wait to be sent
size_t StateBytes(const DrawState& state)
{
    size_t registers = 0;
    for (uint32_t i = 0; i < ConstantRegisters / 64; i++)
        registers += static_cast<size_t>(__builtin_popcountll(state.VertexChanged[i]) + __builtin_popcountll(state.PixelChanged[i]));
    return sizeof(DrawState) + registers * (16 + 8) + 256;
}
// where a draw goes: its list (with room for it) or null for the ring. false when the list does not take it. needsRing: what the
// draw reads does not stay, so the gpu thread has to be waited for
bool FindTarget(const DrawState& state, size_t bytes, bool needsRing, List*& to)
{
    to = static_cast<List*>(state.List);
    if (to && to->Direct)
        to = nullptr;
    if (!to)
        return true;
    // (a draw's heap copy is followed by its own small command)
    if (!needsRing && MakeRoom(*to, static_cast<uint32_t>(bytes + StateBytes(state) + 256))) {
        to->Draws++;
        return true;
    }
    if (to->OnlyReady) {
        to->Refused = true;
        return false;
    }
    SettleDraws();
    to = nullptr;
    return true;
}

void WriteState(Writer& to, const DrawState& state, const DrawStreams& streams)
{
    uint16_t parts = 0;
    WrittenState& GLast = to.To ? to.To->Last : gfx::GLast;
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
    // (what lies in the streams the layout does not read is nobody's)
    if (streams.Layout && WriteSetSlots(to, streams.Streams, GLast.Streams, streams.Layout->Streams))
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

// whether the gpu itself is done with what stands before a place in the ring: the newest present it has shown tells
bool GpuIsPast(uint64_t place)
{
    if (place <= GGpuDone)
        return true;
    const uint32_t run = GPresentsRun.load(std::memory_order_acquire);
    // (the slot of the present under way is about to be written)
    for (uint32_t back = 1; back < KeptPresents && back <= run; back++) {
        const uint32_t slot = (run - back) % KeptPresents;
        if (GPresentsWritten - (run - back) > KeptPresents)
            break;
        if (static_cast<int32_t>(gpu::ScenesDone() - GPresentFences[slot].load(std::memory_order_relaxed)) >= 0) {
            GGpuDone = std::max(GGpuDone, GPresentPlaces[slot]);
            GGpuFrames = std::max(GGpuFrames, run - back + 1);
            break;
        }
    }
    return place <= GGpuDone;
}
// waits for a buffer of an earlier frame: how many, their time, and those that had to empty the whole queue (the present logs it)
struct {
    uint32_t Waits, Micros, Longest, Finishes;
} GPlaceWaits;
void WaitForPlace(uint64_t place, const void* caller = nullptr)
{
    if (GpuIsPast(place))
        return;
    STAGE_SCOPE("waits for a buffer the gpu still read");
    const uint64_t start = sceKernelGetProcessTimeWide();
    // the frame that read it is on its way: its end is waited for. (emptying the queue instead took every later frame's head start
    // with it, and a gpu that is a frame behind was then waited for at every pose)
    if (GPresentsWritten && GPresentPlaces[(GPresentsWritten - 1) % KeptPresents] >= place)
        while (!GpuIsPast(place) && sceKernelGetProcessTimeWide() - start < 200000)
            sceKernelDelayThread(200);
    if (!GpuIsPast(place)) {
        Writer(Op::Finish, sizeof(uint32_t)).Put(uint32_t(0));
        WaitUntil(GWritten);
        GGpuDone = GWritten;
        GPlaceWaits.Finishes++;
    }
    const uint32_t took = static_cast<uint32_t>(sceKernelGetProcessTimeWide() - start);
    GPlaceWaits.Waits++;
    GPlaceWaits.Micros += took;
    GPlaceWaits.Longest = std::max(GPlaceWaits.Longest, took);
    // (a wait this long is a stop the player sees: who asked, for the program's symbols to name)
    static uint32_t told;
    if (took > 50000 && told++ < 40)
        vita::Log("a buffer the gpu still read was waited for %u ms, asked for from %p %p", unsigned(took / 1000), __builtin_return_address(0), caller);
}
// of the memory that is given back late (FreeLater): what waits now, and how many since the last line
uint32_t GLateBytes = 0, GLateCount = 0;
void ReportPlaceWaits()
{
    vita::ReportLeftOut();
    static uint32_t presents;
    if (++presents % 600)
        return;
    // (0 ended: the fence that says what the gpu is done with does not move, and memory is given back while it is read)
    const uint32_t ended = gpu::ScenesEnded();
    vita::Log("gpu fence: %u scenes ended, %u of them not done yet", unsigned(ended), unsigned(ended - gpu::ScenesDone()));
    if (const uint32_t drawn = GSkinnedDraws.exchange(0))
        vita::Log("skinned draws in 600 frames: %u, of them %u whose vertices were already another pose's (WRONG when not 0)", unsigned(drawn),
                  unsigned(GOverwrittenDraws.exchange(0)));
    if (GPlaceWaits.Waits)
        vita::Log("waits for a buffer the gpu still read, in 600 frames: %u, %.1f ms in all, longest %.1f ms, %u emptied the queue", unsigned(GPlaceWaits.Waits),
                  GPlaceWaits.Micros / 1000., GPlaceWaits.Longest / 1000., unsigned(GPlaceWaits.Finishes));
    if (GLateCount)
        vita::Log("buffers given back after the gpu was past them, in 600 frames: %u, %u KB wait now", unsigned(GLateCount), unsigned(GLateBytes / 1024));
    GLateCount = 0;
    GPlaceWaits = {};
}
// a buffer the gpu reads in place: its draws so far done on the gpu itself. one wait serves every buffer drawn before it
void WaitForGpu(const BufferUse& use, const void* caller = nullptr)
{
    if (Keeps(use))
        WaitForPlace(use.End, caller);
}

// a buffer that a draw of an open list reads: that list is handed in first
void SettleBuffer(uint64_t id)
{
    if (!GListsOpen.load(std::memory_order_acquire))
        return;
    {
        const std::lock_guard<port::RecursiveLock> guard(Lock());
        const auto found = GBuffers.find(id);
        if (found == GBuffers.end() || !found->second.InList)
            return;
    }
    SettleDraws();
}

void WaitForBuffer(uint64_t id)
{
    SettleBuffer(id);
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (const auto found = GBuffers.find(id); found != GBuffers.end()) {
        BufferUse& use = found->second;
        // a buffer read in place that the game locks again before the gpu thread is past its draw: copied once this repeats
        if (!Keeps(use) && use.LockWaits < MostLockWaits && Done() < use.End) {
            use.LockWaits++;
            WRITER_TALLY("gpu/writer", "locks of buffers read in place that waited for the gpu thread", 1);
            WRITER_TALLY("gpu/writer", "buffers read in place copied again from now (their locks waited 3 times)", use.LockWaits == MostLockWaits);
        }
        WaitForGpu(use, __builtin_return_address(0));
        WaitUntil(use.End);
    }
}

// memory whose buffer was freed or written anew while the gpu had draws of it to do
struct LateFree {
    uint64_t End;
    void* Memory;
    uint32_t Bytes;
    void (*Release)(void*);
};
std::vector<LateFree> GLateFrees;
// how much of it may wait: a level that goes has many megabytes of buffers, and with room for them nothing has to be waited for
uint32_t MostLateBytes() { return std::max<uint32_t>(4 * 1024 * 1024, static_cast<uint32_t>(host::FreeGameMemory() / 4)); }

bool FreeLater(uint64_t id, void* memory, uint32_t bytes, void (*release)(void*), bool forget)
{
    if (!id || !memory)
        return false;
    SettleBuffer(id);
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    const auto found = GBuffers.find(id);
    if (found == GBuffers.end() || GpuIsPast(found->second.End) || GLateBytes + bytes > MostLateBytes())
        return false;
    GLateFrees.push_back({found->second.End, memory, bytes, release});
    GLateBytes += bytes;
    GLateCount++;
    if (forget) {
        Writer(Op::ForgetBuffer, sizeof(uint64_t)).Put(id);
        DropRecord(id);
    }
    return true;
}

// (the memory goes back without the lock: the heap's own is taken there)
void FreeLateOnes()
{
    std::vector<LateFree> done;
    uint64_t past;
    {
        const std::lock_guard<port::RecursiveLock> guard(Lock());
        GpuIsPast(GWritten);
        past = GGpuDone;
        for (size_t i = 0; i < GLateFrees.size();) {
            if (!GpuIsPast(GLateFrees[i].End)) {
                i++;
                continue;
            }
            done.push_back(GLateFrees[i]);
            GLateBytes -= GLateFrees[i].Bytes;
            GLateFrees[i] = GLateFrees.back();
            GLateFrees.pop_back();
        }
    }
    host::LetGoOfHeld(past);
    for (const LateFree& one : done)
        one.Release(one.Memory);
}

void WaitForAll()
{
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    WaitUntil(GWritten);
}

// the thread of the lists may hold the lock while it waits for the helper's chunk: the helper tries for 20 ms and then does
// without the memory
bool LockToTakeBack(std::unique_lock<port::RecursiveLock>& guard)
{
    if (sceKernelGetThreadId() != GListsHelper.load()) {
        guard.lock();
        return true;
    }
    for (int tries = 0; tries < 100; tries++) {
        if (guard.try_lock())
            return true;
        sceKernelDelayThread(200);
    }
    return false;
}

// host::GTakeBackVideo: the game is about to take the memory lent to textures
void TakeBackVideo()
{
    std::unique_lock<port::RecursiveLock> guard(Lock(), std::defer_lock);
    if (!LockToTakeBack(guard))
        return;
    Writer(Op::TakeBack, sizeof(uint32_t)).Put(uint32_t(0));
    WaitUntil(GWritten);
}

// host::GReleaseVideo: destroyed textures leave the memory before the caller asks for it again
void ReleaseVideo()
{
    SettleDraws();
    {
        std::unique_lock<port::RecursiveLock> guard(Lock(), std::defer_lock);
        if (!LockToTakeBack(guard))
            return;
        Writer(Op::TakeBack, sizeof(uint32_t)).Put(uint32_t(1));
        WaitUntil(GWritten);
        // (what was freed while the gpu read it is wanted now)
        if (!GLateFrees.empty() || host::HasHeldFrees())
            WaitForPlace(GWritten);
    }
    FreeLateOnes();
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
        GWaits = {WaitForBuffer, WaitForAll, std::getenv("EDAY_WAIT_FREES") ? nullptr : FreeLater};
        host::GTakeBackVideo = TakeBackVideo;
        host::GReleaseVideo = ReleaseVideo;
    }
    return texture;
}

void DestroyTexture(Texture texture)
{
    if (!texture)
        return;
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::DestroyTexture, sizeof(Texture)).Put(texture);
}

void Forget(Texture target)
{
    if (!target)
        return;
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::Forget, sizeof(Texture)).Put(target);
}

void ForgetBuffer(uint64_t id)
{
    if (!id)
        return;
    SettleBuffer(id);
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (const auto found = GBuffers.find(id); found != GBuffers.end()) {
        WaitForGpu(found->second, __builtin_return_address(0));
        // (one changed too often to be kept is still read by the gpu thread, from memory that goes after this)
        WaitUntil(found->second.End);
        DropRecord(id);
    }
    Writer(Op::ForgetBuffer, sizeof(uint64_t)).Put(id);
}

void ForgetPlacedBuffer(uint64_t id, const void* data, size_t bytes)
{
    if (!id)
        return;
    SettleBuffer(id);
    {
        const std::lock_guard<port::RecursiveLock> guard(Lock());
        const auto found = GBuffers.find(id);
        if (found == GBuffers.end() || GpuIsPast(found->second.End) || host::HoldForGpu(data, bytes, found->second.End)) {
            if (found != GBuffers.end())
                DropRecord(id);
            Writer(Op::ForgetBuffer, sizeof(uint64_t)).Put(id);
            return;
        }
    }
    ForgetBuffer(id);
}

void UploadTexture(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height)
{
    if (!texture || !data)
        return;
    // (another thread's uploads are of textures that no draw has read)
    if (sceKernelGetThreadId() == GListsThread.load())
        SettleDraws();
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
    {
        const std::lock_guard<port::RecursiveLock> guard(Lock());
        WaitUntil(place);
        if (!gpu::InPlaceOn())
            return;
        // the gpu reads the planes where they lie (VitaGfx.cpp ReadInPlace): the frames shown so far done on the gpu itself
        WaitUntil(GPresentEnd);
    }
    // (without the lock: a load beside the movie hands its textures on meanwhile)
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

Shader CreateShader(bool pixel, const void* code)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "shaders read (microcode parsed)");
    CENSUS_HOLD("gpu/writer", "shaders (never let go of)", 1);
    return gpu::CreateShader(pixel, code);
}

// (a shader's programs stay: the next level draws with most of them)
void DestroyShader(Shader) {}
// every program is shipped compiled, so there is nothing to do ahead
void CompileAhead(Shader, bool) {}
uint32_t ShaderTextures(Shader shader) { return gpu::ShaderTextures(shader); }
uint64_t ShaderContent(Shader shader) { return gpu::ShaderContent(shader); }
Shader OwnPixelShader(const char* text, uint32_t constants, uint32_t textures, uint32_t interpolators) { return gpu::OwnPixelShader(text, constants, textures, interpolators); }
const char* OwnPixelShaderFault(const char* text, uint32_t* leftOut) { return gpu::OwnPixelShaderFault(text, leftOut); }
Shader BentPixelShader(Shader original, uint32_t pixelRegister, uint32_t* sampler) { return gpu::BentPixelShader(original, pixelRegister, sampler); }
Shader SceneFreePixelShader(Shader original, uint32_t scene, uint32_t depth) { return gpu::SceneFreePixelShader(original, scene, depth); }
// (made on the thread that records the draws: it reads only what a shader is from its making on)
uint32_t ShaderId(Shader shader) { return gpu::ShaderId(shader); }
Shader PreSkinnedForm(Shader vertex) { return gpu::PreSkinnedForm(vertex); }
uint32_t TexturesOf(Shader pixel) { return gpu::TexturesOf(pixel); }
const JoinedLights* JoinLights(const DrawState& first, const LightPair* lights, uint32_t count, bool* waits) { return gpu::JoinLights(first, lights, count, waits); }
bool IsOneScene() { return gpu::IsOneScene(); }
const MergedShaders* MergeShaders(const DrawState& first, Shader secondVertex, Shader secondPixel, const Texture* secondTextures, bool* waits)
{
    return gpu::MergeShaders(first, secondVertex, secondPixel, secondTextures, waits);
}

// waits until all that was recorded is drawn, so the gpu thread stands still while the texture is read
void ReadTexture(Texture texture, void* data, uint32_t rowBytes)
{
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    WaitUntil(GWritten);
    gpu::ReadTexture(texture, data, rowBytes);
}

// dev aid: EDAY_SKIP_DRAWS drops every draw here (what the render thread costs without recording them)
bool SkipDraws()
{
    static int skipState = -1;
    if (__builtin_expect(skipState < 0, 0))
        skipState = (std::getenv("EDAY_SKIP_DRAWS") != nullptr) ? 1 : 0;
    const bool skip = skipState != 0;
    return skip;
}

// Lock for a draw, but for one of the second thread's lists: that reads only what stays as it is
struct DrawGuard {
    const bool Locked;
    explicit DrawGuard(const DrawState& state) : Locked(!state.List || !state.List->OnlyReady)
    {
        if (Locked)
            Lock().lock();
    }
    ~DrawGuard()
    {
        if (Locked)
            Lock().unlock();
    }
    DrawGuard(const DrawGuard&) = delete;
};
bool Refuse(const DrawState& state)
{
    state.List->Refused = true;
    return true;
}

void Draw(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count)
{
    const DrawGuard guard(state);
    CENSUS_SCOPE("gpu/writer", "draw written (vertices in order)");
    if (!count || SkipDraws())
        return;
    DrawStreams streams(state);
    if (!streams.Ready || (state.List && state.List->OnlyReady && streams.EndsBefore(start + count - 1)))
        return void(Refuse(state));
    streams.Measure(start, count);
    const bool inside = streams.Total <= MostInline;
    List* list;
    if (!FindTarget(state, sizeof(DrawCommand) + streams.Total, streams.Total > MostInlineInList, list))
        return;
    {
        Writer to(Op::Draw, sizeof(DrawCommand) + (list ? StateBytes(state) : MostState) + (inside ? streams.Total : 0), list);
        to.Put(DrawCommand{state.VertexShader, state.PixelShader, streams.Layout, primitive, start, count, 0, nullptr,
                           inside ? static_cast<uint32_t>(streams.Total) : 0});
        if (inside)
            streams.Write(to);
        WriteState(to, state, streams);
    }
    streams.Mark(list);
    if (!inside)
        WaitUntil(GWritten);
}

void DrawIndexed(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count)
{
    const DrawGuard guard(state);
    if (state.List && state.List->OnlyReady)
        return void(Refuse(state));
    CENSUS_SCOPE("gpu/writer", "draw written (indices copied)");
    if (!count || SkipDraws())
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
        return vita::LeaveOut(vita::LeftOut::TooFarApart, gpu::ShaderId(state.PixelShader));
    streams.Measure(least, most - least + 1);
    const size_t indexSize = size_t(count) * indexBytes, all = streams.Total + Round(indexSize);
    const bool inside = all <= (state.List ? MostInlineInList : MostInline);
    HeapBlock heap(inside ? 0 : all);
    List* list;
    FindTarget(state, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + (inside ? all : 0), !inside && !heap.Block, list);
    {
        Writer to(Op::DrawIndexed, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + (list ? StateBytes(state) : MostState) + (inside ? all : 0), list);
        DrawCommand& put = to.Put(DrawCommand{state.VertexShader, state.PixelShader, streams.Layout, primitive, 0, count, indexBytes, indices,
                                                  inside ? static_cast<uint32_t>(all) : 0});
        to.Put(gpu::IndexRange{});
        if (inside) {
            put.Indices = std::memcpy(to.Take(indexSize), indices, indexSize);
            streams.Write(to);
        } else if (heap.Block) {
            put.Indices = std::memcpy(heap.Take(indexSize), indices, indexSize);
            streams.Write(heap);
        }
        WriteState(to, state, streams);
    }
    streams.Mark(list);
    if (heap.Block)
        heap.Hand(list);
    else if (!inside)
        WaitUntil(GWritten);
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
    if (most < least || most - least >= 65536) {
        vita::LeaveOut(vita::LeftOut::TooFarApart, gpu::ShaderId(state.PixelShader));
        return true;
    }
    std::optional<DrawStreams> own;
    DrawStreams& streams = made ? *made : own.emplace(state);
    streams.Measure(least, most - least + 1);
    // the indices go narrowed to 16 bits from least with their range, so the gpu thread need not look through them again
    // (EDAY_NO_WRITER_RANGE: widened to 32 bits, the range found again there)
    static const bool wideOnly = std::getenv("EDAY_NO_WRITER_RANGE") != nullptr;
    const uint32_t indexBytes = wideOnly ? 4 : 2;
    const size_t indexSize = size_t(count) * indexBytes, all = streams.Total + Round(indexSize);
    const bool inside = all <= (state.List ? MostInlineInList : MostInline);
    HeapBlock heap(inside ? 0 : all);
    List* list;
    FindTarget(state, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + (inside ? all : 0), !inside && !heap.Block, list);
    // (with neither, the gpu thread reads them here and the game's vertices in place, waited for below)
    static std::vector<uint32_t> outside;
    {
        Writer to(Op::DrawIndexed, sizeof(DrawCommand) + sizeof(gpu::IndexRange) + (list ? StateBytes(state) : MostState) + (inside ? all : 0), list);
        DrawCommand& put = to.Put(DrawCommand{state.VertexShader, state.PixelShader, streams.Layout, primitive, 0, count, indexBytes, nullptr,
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
        WriteState(to, state, streams);
    }
    streams.Mark(list);
    if (heap.Block)
        heap.Hand(list);
    else if (!inside)
        WaitUntil(GWritten);
    return true;
}

}

namespace {

uint32_t HighestOf(const IndexSource& source, size_t start, size_t count)
{
    uint32_t most = 0;
    if (source.Bytes == 4) {
        const uint32_t* const values = static_cast<const uint32_t*>(source.Data) + start;
        for (size_t i = 0; i < count; i++)
            most = std::max(most, values[i]);
    } else {
        const uint16_t* const values = static_cast<const uint16_t*>(source.Data) + start;
        if (source.BigEndian)
            for (size_t i = 0; i < count; i++)
                most = std::max<uint32_t>(most, __builtin_bswap16(values[i]));
        else
            for (size_t i = 0; i < count; i++)
                most = std::max<uint32_t>(most, values[i]);
    }
    return most;
}

// whether a draw's indices stay inside its vertices. the whole index buffer's highest answers for nearly all; the draw's own
// part is looked through where that one is too high, and kept
bool StaysInside(const DrawStreams& streams, BufferUse& use, const IndexSource& source, uint32_t startIndex, uint32_t count, int32_t baseVertex,
                 bool onlyReady)
{
    if (!use.HighestKnown.load(std::memory_order_acquire)) {
        if (onlyReady)
            return false;
        use.Highest = HighestOf(source, 0, source.Size / source.Bytes);
        use.HighestKnown.store(true, std::memory_order_release);
    }
    if (!streams.EndsBefore(use.Highest + static_cast<uint32_t>(baseVertex)))
        return true;
    if (onlyReady) // (the kept parts below are the other thread's)
        return !streams.EndsBefore(HighestOf(source, startIndex, count) + static_cast<uint32_t>(baseVertex));
    static struct {
        uint64_t Id;
        uint32_t Generation, Start, Count, Highest;
    } parts[512];
    auto& part = parts[(source.Id * 31 + startIndex) % 512];
    if (part.Id != source.Id || part.Generation != source.Generation || part.Start != startIndex || part.Count != count)
        part = {source.Id, source.Generation, startIndex, count, HighestOf(source, startIndex, count)};
    return !streams.EndsBefore(part.Highest + static_cast<uint32_t>(baseVertex));
}

}

bool DrawIndexedBuffer(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                       int32_t baseVertex)
{
    const DrawGuard guard(state);
    const bool onlyReady = state.List && state.List->OnlyReady;
    // 32 bit indices are drawn as copied ones (EDAY_INDEX32: read where they are)
    static const bool noWide = std::getenv("EDAY_INDEX32") == nullptr;
    const bool wide = source.Bytes == 4 && !noWide && !source.BigEndian && !baseVertex;
    if (!source.Id || !source.Data || (source.Bytes != 2 && !wide) || baseVertex < 0 || size_t(startIndex + count) * source.Bytes > source.Size)
        return onlyReady && Refuse(state);
    CENSUS_SCOPE_FEW("gpu/writer", "draw written (kept buffers)");
    if (!count || SkipDraws())
        return true;
#ifdef EDAY_CENSUS
    // (a skinned partition sets its bones, three registers each, before its draw)
    const bool skinned = __builtin_popcountll(state.VertexChanged[0]) + __builtin_popcountll(state.VertexChanged[1]) +
                             __builtin_popcountll(state.VertexChanged[2]) + __builtin_popcountll(state.VertexChanged[3]) > 36;
    WRITER_TALLY("gpu/writer", "kept-buffer draws with over 36 vertex registers set (skinned)", skinned);
#endif
    BufferUse* const found = onlyReady ? ReadyUse(static_cast<List*>(state.List)->Thread, source.Id, source.Generation) : &UseOf(source.Id, source.Generation);
    if (!found)
        return Refuse(state);
    BufferUse& indices = *found;
    if (!Keeps(indices)) {
        if (wide)
            return false;
        WRITER_TALLY("gpu/writer", "draws copied: index buffer changed over 8 times", 1);
        WRITER_TALLY("gpu/writer", "draws copied: of them skinned (over 36 vertex registers set)", skinned);
        if (WidenInRing())
            return WriteWidened(state, primitive, source, startIndex, count, baseVertex);
        return false;
    }
    DrawStreams streams(state);
    if (!streams.Ready)
        return Refuse(state);
    if (streams.Copied || streams.InPlace) {
        if (wide)
            return false;
        WRITER_TALLY("gpu/writer", "draws copied: vertices changed over 8 times or in no buffer", 1);
        WRITER_TALLY("gpu/writer", "draws copied: of them skinned (over 36 vertex registers set)", skinned);
        if (WidenInRing())
            return WriteWidened(state, primitive, source, startIndex, count, baseVertex, &streams);
        return false;
    }
    if (!StaysInside(streams, indices, source, startIndex, count, baseVertex, onlyReady)) {
        if (onlyReady)
            return Refuse(state);
        // (32 bit indices go through DrawIndexed, which looks at the same)
        if (wide)
            return false;
        return WriteWidened(state, primitive, source, startIndex, count, baseVertex, &streams);
    }
    List* list;
    if (!FindTarget(state, sizeof(BufferCommand), false, list))
        return true;
    {
        Writer to(Op::DrawBuffer, sizeof(BufferCommand) + (list ? StateBytes(state) : MostState), list);
        const uint64_t place = list ? list->Written : GWritten;
        BufferCommand& put = to.Put(BufferCommand{{state.VertexShader, state.PixelShader, streams.Layout, primitive, startIndex, count, source.Bytes, nullptr, 0}, source, baseVertex});
        WriteState(to, state, streams);
        // the triangles behind those of the draw before, with nothing else new: that draw takes them too, while the gpu thread was
        // not told of it yet (EDAY_NO_JOIN: each its own draw)
        static const bool noJoin = std::getenv("EDAY_NO_JOIN") != nullptr;
        constexpr uint32_t triangleList = 4, mostJoined = 60000;
        auto& [last, lastPlace, lastEnd] = list ? list->Before : GBefore;
        if (last && !noJoin && !to.Head().Parts && lastEnd == place && (list || int32_t(static_cast<uint32_t>(lastPlace) - GKicked.load(std::memory_order_relaxed)) >= 0) &&
            primitive == triangleList && last->Draw.Primitive == triangleList && last->Draw.Vertex == put.Draw.Vertex && last->Draw.Pixel == put.Draw.Pixel &&
            last->Draw.Layout == put.Draw.Layout && last->Source.Id == source.Id && last->Source.Generation == source.Generation && last->Source.Data == source.Data &&
            last->BaseVertex == baseVertex && last->Draw.Start + last->Draw.Count == startIndex && last->Draw.Count + count <= mostJoined) {
            last->Draw.Count += count;
            to.At = to.First;
            WRITER_TALLY("gpu/writer", "draws joined to the one before (the next triangles of the same buffer)", 1);
        } else {
            last = &put;
            lastPlace = place;
            lastEnd = place + static_cast<uint32_t>(to.At - to.First);
        }
    }
    streams.Mark(list);
    if (list)
        DrawStreams::MarkIn(*list, indices);
    else
        indices.End = GWritten;
    return true;
}

void Clear(const DrawState& state, uint32_t flags, const int32_t* rect, const float* color, float depth, uint32_t stencil)
{
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    ClearCommand command = {state.Targets[0], state.DepthTarget, flags, stencil, depth, rect != nullptr, color != nullptr, {}, {}};
    if (rect)
        std::copy_n(rect, 4, command.Rect);
    if (color)
        std::copy_n(color, 4, command.Color);
    Writer(Op::Clear, sizeof(command)).Put(command);
}

void Resolve(Texture from, const int32_t* rect, Texture to, uint32_t slice, int32_t toX, int32_t toY, float scale)
{
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    ResolveCommand command = {from, to, rect != nullptr, {}, slice, toX, toY, scale};
    if (rect)
        std::copy_n(rect, 4, command.Rect);
    Writer(Op::Resolve, sizeof(command)).Put(command);
}

void KeepPicture(Texture from, Texture kept)
{
    if (!from || !kept)
        return;
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    const KeepCommand command = {from, kept};
    Writer(Op::KeepPicture, sizeof(command)).Put(command);
}

void WriteDepth(Texture depthTarget, Texture from, float offset)
{
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::WriteDepth, sizeof(WriteDepthCommand)).Put(WriteDepthCommand{depthTarget, from, offset});
}

// ------------------------------------------------------------------ dynamic resolution

// the 3d views are drawn smaller when frames are over budget because they wait on the gpu: the view is drawn in the top left of
// its targets at ViewScaleSize and the final pass stretches them over the screen. the load is measured at each present (the
// frame's time, the render thread's run time, the gpu thread's run time, sleep and swap), the size is chosen every quarter second.
// the rule holds a frame rate: full size while the frame keeps it, smaller only while the gpu is what is waited for, and larger
// again as soon as the larger size would still keep it, or when the frame is late by the game, where a small picture buys nothing.
// dev switches: EDAY_RENDER_SCALE=0.75 pins a scale (0.5 to 1), EDAY_DYNRES=0 turns it off, EDAY_DYNRES_FPS sets the rate held
// (30), EDAY_DYNRES_FLOOR the smallest scale (0.5), EDAY_DYNRES_OLD=1 the rule before this one.
namespace {

// 1 down to 0.5 of the vita's 960x544 by 1/32 (to 480x272)
constexpr int ScaleLevels = 17;
constexpr uint64_t WindowUs = 250000, LogUs = 10000000;

bool HoldsRate()
{
    static const bool on = std::getenv("EDAY_DYNRES_OLD") == nullptr;
    return on;
}
// the longest a window's mean frame may be and still count as shown at the rate held: the display shows a frame after a whole
// number of refreshes, so a window with one frame in twelve a refresh late still passes. the rule before: the console's
// present interval with a little room
double BudgetMs()
{
    static const double ms = [] {
        const char* const text = std::getenv("EDAY_DYNRES_FPS");
        const double fps = text ? std::atof(text) : 30.0;
        return HoldsRate() ? 1000.0 / std::clamp(fps, 10.0, 60.0) * 1.08 : 1000.0 / 30.0 * 1.04;
    }();
    return ms;
}
// the last level the rule may choose
int LastLevel()
{
    static const int last = [] {
        const char* const text = std::getenv("EDAY_DYNRES_FLOOR");
        const double floor = std::clamp(text ? std::atof(text) : 0.5, 0.5, 1.0);
        return std::clamp(static_cast<int>((1.0 - floor) * 32.0 + 0.5), 0, ScaleLevels - 1);
    }();
    return last;
}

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
            vita::Log("dynres: following the load, 3d views 1 to %.3f of full size, a frame of %.1f ms held (%s)", double(LevelScale(LastLevel())), BudgetMs(),
                      HoldsRate() ? "smaller only while the gpu is waited for" : "the rule before");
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

// the frames' choice. a size left for a smaller one waits 8 s before it is tried again, twice as long each time it had to be
// left again soon (up to 2 minutes), so the scale does not swing between two sizes.
struct ScaleChoice {
    uint64_t Left[ScaleLevels] = {}, Wait[ScaleLevels] = {};
    uint64_t RaisedAt = 0;
    int RaisedTo = -1, Calm = 0, OverRuns = 0;
    unsigned Downs = 0, Ups = 0;
    const char* Why = "starting";

    // the rule that holds a frame's slot on the display. smaller: while the window is over the slot's time and the gpu thread
    // stands waiting for the gpu, a sixteenth of the scale at a time. larger: a step at a time while the slot is held, or when
    // the frame is late and the gpu is not what is waited for
    void HoldDecide(const Load& l, uint64_t now)
    {
        const int level = GScaleLevel.load(), last = LastLevel();
        if (l.Over && l.GpuBound) {
            Calm = 0;
            // (two windows in a row: one late window is a stop of some other kind, not the gpu's load)
            if (++OverRuns < 2) {
                Why = "over the frame's time once, waits on the gpu";
                return;
            }
            OverRuns = 0;
            if (level >= last) {
                Why = "over the frame's time, waits on the gpu, at the smallest size";
                return;
            }
            // (a step that is not enough yet moves no measured time, the display shows a frame after whole refreshes: it is
            // not judged, the next one follows)
            Why = "over the frame's time, waits on the gpu";
            const int next = std::min(level + 2, last);
            for (int i = level; i < next; i++) {
                Wait[i] = RaisedTo == i && now - RaisedAt < 30000000 ? std::min<uint64_t>(std::max<uint64_t>(Wait[i], 8000000) * 2, 120000000) : std::max<uint64_t>(Wait[i], 8000000);
                Left[i] = now;
            }
            GScaleLevel = next;
            Downs++;
            return;
        }
        OverRuns = 0;
        const bool gpuFree = l.GpuWait < 0.15 * l.Frame;
        Why = !l.Over ? "within the frame's time" : gpuFree ? "over the frame's time by the game, the gpu has room" : "over the frame's time, the gpu not the cause";
        if (level == 0)
            return;
        // larger: while the frame is shown in its slot (the next size is a trial: its wait above brings it back), or when the
        // frame is late and the gpu is not what is waited for
        const bool room = l.Over ? gpuFree : true;
        if (!room) {
            Calm = 0;
            return;
        }
        if (++Calm < (l.Over ? 3 : 8) || now - Left[level - 1] < Wait[level - 1])
            return;
        GScaleLevel = level - 1;
        RaisedAt = now;
        RaisedTo = level - 1;
        Calm = 0;
        Ups++;
    }

    void Decide(const LoadSums& w, uint64_t now)
    {
        if (Mode().Mode != 2 || !w.Frames)
            return;
        const Load l = LoadOf(w);
        if (HoldsRate()) {
            HoldDecide(l, now);
            return;
        }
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
        // (a movie's frames say nothing about the world's load, and neither do frames over a pause's kept picture: the level
        // stays where the world left it)
        if (!swing && now - ::GMovieFrameAt.load(std::memory_order_relaxed) >= 250000 && now - ::GKeptPictureAt.load(std::memory_order_relaxed) >= 250000)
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
    // decode on the cpu, which a smaller picture does not lower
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
    SettleDraws();
    FreeLateOnes();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    CENSUS_SCOPE("gpu/writer", "present written (with the wait for the frame before)");
    NoteWriterFrame();
    Writer(Op::Present, sizeof(PresentCommand)).Put(PresentCommand{frontBuffer, width, height});
    GPresentPlaces[GPresentsWritten++ % KeptPresents] = GWritten;
    ReportPlaceWaits();
#ifdef EDAY_CENSUS
    gpu::GiveTallies(gpu::GWriterTallies);
#endif
    Kick();
    // a frame behind at most
    WaitUntil(GPresentEnd);
    GPresentEnd = GWritten;
}

bool ReadsPlaced(const TextureDesc& desc) { return gpu::ReadsPlaced(desc); }
void PlaceTexture(Texture texture, const void* data)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    Writer(Op::PlaceTexture, sizeof(PlaceCommand)).Put(PlaceCommand{texture, data});
}
uint64_t GetPlace()
{
    SettleDraws();
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    return GWritten;
}
bool IsBufferPast(uint64_t id)
{
    SettleBuffer(id);
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    const auto found = GBuffers.find(id);
    return found == GBuffers.end() || GpuIsPast(found->second.End);
}
bool IsGpuPast(uint64_t place)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    return GpuIsPast(place);
}
uint32_t GetFrame()
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    return GPresentsWritten + 1;
}
bool IsFrameDone(uint32_t frame)
{
    const std::lock_guard<port::RecursiveLock> guard(Lock());
    if (frame <= GGpuFrames)
        return true;
    if (frame > GPresentsWritten)
        return false;
    // (the end of that frame's present is asked for)
    if (GPresentsWritten - frame < KeptPresents && GpuIsPast(GPresentPlaces[(frame - 1) % KeptPresents]))
        GGpuFrames = std::max(GGpuFrames, frame);
    return frame <= GGpuFrames;
}
void FinishGpu()
{
    SettleDraws();
    {
        const std::lock_guard<port::RecursiveLock> guard(Lock());
        if (GWork >= 0)
            WaitForPlace(GWritten);
    }
    FreeLateOnes();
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
bool QueryResult(Query, uint32_t* pixels, bool)
{
    CENSUS_ADD("gpu/writer", "occlusion query results asked for (always seen, so nothing is culled by them)", 1);
    *pixels = 0xffff;
    return true;
}

}
