// the vita platform layer: start up, the pad, the folders and the dev aids.
#include "PortApp.h"
#include "HostCensus.h"
#include "HostVita.h"
#include "PortLock.h"
#include "VitaPort.h"

#include <atomic>
#include <malloc.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/touch.h>
#include <psp2/ime_dialog.h>
#include <psp2/common_dialog.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>
#include <utility>
#include <string>
#include <vector>

extern "C" {
// newlib's heap: the host's malloc and new (the game's own memory is in HostVitaMemory.cpp's block). a build that compiles
// shaders sets EDAY_NEWLIB_MB=36: the compiler waits for 14 MB free
#ifndef EDAY_NEWLIB_MB
#define EDAY_NEWLIB_MB 28
#endif
unsigned int _newlib_heap_size_user = EDAY_NEWLIB_MB * 1024 * 1024;
unsigned int _pthread_stack_default_user = 256 * 1024;
// vita-elf-create reads it by name. the static objects of the game are made on this stack
__attribute__((used, externally_visible)) int sceUserMainThreadStackSize = 1024 * 1024;
}

// the keyboard's request and its state (AskText, PollTextDialog)
struct TextRequest {
    std::u16string Prompt, Suggested;
    uint32_t MaxLength = 0;
    std::function<void(const char16_t*)> Done;
    bool Wanted = false, Open = false;
    char16_t Buffer[SCE_IME_DIALOG_MAX_TEXT_LENGTH + 1] = {};
};
static std::mutex GTextLock;
static TextRequest GText;

namespace {

int (*GGame)(int, char**);
std::string GCommandLine;

// xinput's button bits
enum : uint16_t {
    PadUp = 0x1, PadDown = 0x2, PadLeft = 0x4, PadRight = 0x8, PadStart = 0x10, PadBack = 0x20, PadThumbL = 0x40,
    PadThumbR = 0x80, PadBumperL = 0x100, PadBumperR = 0x200, PadA = 0x1000, PadB = 0x2000, PadX = 0x4000, PadY = 0x8000,
};

int GameThread(SceSize, void*)
{
    host::NoteThread("game");
    // the command line of dev.txt, one word at a time
    std::string text = "emergenceday " + GCommandLine;
    std::vector<char*> words;
    for (char* word = std::strtok(text.data(), " "); word; word = std::strtok(nullptr, " "))
        words.push_back(word);
    words.push_back(nullptr);
    return GGame(static_cast<int>(words.size()) - 1, words.data());
}

// dev aid: each NAME=value line of ux0:data/emergenceday/dev.txt becomes an environment variable. COMMANDLINE is the
// game's command line.
void ReadDevFile()
{
    FILE* file = std::fopen((std::string(port::vita::Root) + "/dev.txt").c_str(), "rb");
    if (!file)
        return;
    char line[8192];
    while (std::fgets(line, sizeof(line), file)) {
        line[std::strcspn(line, "\r\n")] = 0;
        char* equals = std::strchr(line, '=');
        if (!equals)
            continue;
        *equals = 0;
        port::vita::Log("dev: %s=%s", line, equals + 1);
        if (std::strcmp(line, "COMMANDLINE") == 0)
            GCommandLine = equals + 1;
        else
            setenv(line, equals + 1, 1);
    }
    std::fclose(file);
}

// dev aid: EDAY_PAD_SEQ="a@5-5.2,ly+@10-14" holds a control between two times in seconds
struct SeqItem {
    std::string Name;
    double Start, End;
};

const std::vector<SeqItem>& PadSequence()
{
    static const std::vector<SeqItem> items = [] {
        std::vector<SeqItem> out;
        const char* text = std::getenv("EDAY_PAD_SEQ");
        std::string rest = text ? text : "";
        while (!rest.empty()) {
            const size_t comma = rest.find(',');
            const std::string body = rest.substr(0, comma);
            rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
            const size_t at = body.find('@');
            const size_t dash = body.find('-', at);
            if (at != std::string::npos && dash != std::string::npos)
                out.push_back({body.substr(0, at), std::atof(body.c_str() + at + 1), std::atof(body.c_str() + dash + 1)});
        }
        return out;
    }();
    return items;
}

void Press(port::PadState* state, const std::string& name)
{
    static const struct { const char* Name; uint16_t Bit; } buttons[] = {
        {"a", PadA}, {"b", PadB}, {"x", PadX}, {"y", PadY}, {"lb", PadBumperL}, {"rb", PadBumperR},
        {"start", PadStart}, {"back", PadBack}, {"up", PadUp}, {"down", PadDown}, {"left", PadLeft},
        {"right", PadRight}, {"ls", PadThumbL}, {"rs", PadThumbR},
    };
    for (const auto& button : buttons) {
        if (name == button.Name)
            state->Buttons |= button.Bit;
    }
    if (name == "lt") state->LeftTrigger = 255;
    if (name == "rt") state->RightTrigger = 255;
    if (name == "lx+") state->LeftX = 32767;
    if (name == "lx-") state->LeftX = -32768;
    if (name == "ly+") state->LeftY = 32767;
    if (name == "ly-") state->LeftY = -32768;
    if (name == "rx+") state->RightX = 32767;
    if (name == "rx-") state->RightX = -32768;
    if (name == "ry+") state->RightY = 32767;
    if (name == "ry-") state->RightY = -32768;
}

// the vita's sticks stop short of their full travel
int16_t StickValue(int value)
{
    const float scaled = std::clamp((value - 128) / 112.f, -1.f, 1.f);
    return static_cast<int16_t>(scaled * 32767.f);
}

// whether menus are up (the engine says so each tick): the rear touch pad does nothing then, as hands rest on it and the
// bumpers switch menu tabs
bool GMenusOpen;
// when the last game tick and the one before it started: a frame can be longer than a tap, so a read takes in the samples since
unsigned long long GTickStart, GTickBefore;

// the console buttons the vita lacks, on the quarters of the rear touch pad: the bumpers above, the stick clicks below.
// the edges, where hands rest, do nothing.
void ReadRearQuarters(port::PadState* state, const SceTouchData& touch)
{
    constexpr int left = 288, right = 1631, top = 202, bottom = 795;
    for (SceUInt32 i = 0; i < touch.reportNum; i++) {
        const int x = touch.report[i].x, y = touch.report[i].y;
        if (x < left || x > right || y < top || y > bottom)
            continue;
        const bool rightSide = x > (left + right) / 2;
        // each quarter's first touch is logged, to see on hardware that they arrive
        static bool told[4];
        const int quarter = (y < (top + bottom) / 2 ? 0 : 2) + (rightSide ? 1 : 0);
        if (!told[quarter]) {
            told[quarter] = true;
            static const char* const names[4] = {"left bumper", "right bumper", "left stick click", "right stick click"};
            port::vita::Log("rear touch: %s (%d, %d)", names[quarter], x, y);
        }
        if (y < (top + bottom) / 2)
            state->Buttons |= rightSide ? PadBumperR : PadBumperL;
        else
            state->Buttons |= rightSide ? PadThumbR : PadThumbL;
    }
}

void ReadRearTouch(port::PadState* state)
{
    if (GMenusOpen)
        return;
    // (with the touches since the last tick, as for the buttons)
    SceTouchData touches[64];
    const int count = sceTouchPeek(SCE_TOUCH_PORT_BACK, touches, 64);
    SceTouchData touch;
    const int now = sceTouchPeek(SCE_TOUCH_PORT_BACK, &touch, 1);
    // (a pad that gives no samples is started again every few seconds)
    static unsigned silent;
    if (now > 0)
        silent = 0;
    else if (++silent % 200 == 0) {
        const int started = sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);
        if (silent <= 1000)
            port::vita::Log("rear touch: no samples (0x%08x), started again (0x%08x)", unsigned(now), unsigned(started));
    }
    // (told once each: a refusal, samples, and a touch that comes)
    static bool toldRefused, toldSamples, toldTouch;
    if (now > 0 && !std::exchange(toldSamples, true))
        port::vita::Log("rear touch: the pad gives samples");
    if (now < 0 && !std::exchange(toldRefused, true))
        port::vita::Log("rear touch: the pad is refused (0x%08x)", unsigned(now));
    if (now > 0 && touch.reportNum && !std::exchange(toldTouch, true))
        port::vita::Log("rear touch: first touch at %d %d", int(touch.report[0].x), int(touch.report[0].y));
    if (now >= 0)
        ReadRearQuarters(state, touch);
    for (int i = 0; i < count; i++)
        if (touches[i].timeStamp >= GTickBefore && touches[i].timeStamp < GTickStart)
            ReadRearQuarters(state, touches[i]);
}

}

namespace port::gfx {
extern int GpuThreadId; // (VitaSubmit.cpp)
}

// the c library's allocator, wrapped at the link (Launcher CMakeLists) where the library itself calls it: _malloc_r, _calloc_r,
// _realloc_r, _free_r and _memalign_r. malloc, calloc, realloc and free go through these, and so does what the library asks for
// on its own (a number printed or read takes its digits from _calloc_r, and stops the game when it gets none). what newlib cannot give comes out
// of the game's block, and free and realloc tell those blocks by address.
extern "C" {
void* __real__malloc_r(struct _reent* reent, size_t size);
void* __real__realloc_r(struct _reent* reent, void* memory, size_t size);
void __real__free_r(struct _reent* reent, void* memory);
void* __real__memalign_r(struct _reent* reent, size_t alignment, size_t size);
}

// the threads inside newlib's memalign or realloc now. memalign cuts the block its own malloc gives it, so that one must be
// newlib's; realloc calls its malloc with the heap's lock held, and the last resort takes the game heap's lock, which other code
// holds while it asks newlib. so the inner malloc of both never falls back: realloc's fallback comes after it has let go
static std::atomic<uintptr_t> GInside[8];

static bool Inside()
{
    const uintptr_t me = port::ThreadRegister();
    for (const auto& slot : GInside)
        if (slot.load(std::memory_order_relaxed) == me)
            return true;
    return false;
}

// marks the calling thread as inside for a scope (more threads at once than slots: the rest wait their turn)
struct InsideScope {
    std::atomic<uintptr_t>* Mine = nullptr;
    InsideScope()
    {
        const uintptr_t me = port::ThreadRegister();
        for (;;) {
            for (auto& slot : GInside) {
                uintptr_t none = 0;
                if (slot.compare_exchange_strong(none, me, std::memory_order_relaxed)) {
                    Mine = &slot;
                    return;
                }
            }
            sceKernelDelayThread(100);
        }
    }
    ~InsideScope() { Mine->store(0, std::memory_order_relaxed); }
};

// counts a request (1) or a free (-1) of the watched thread
static inline void Watch(int blocks, size_t size)
{
    const uintptr_t watched = port::vita::GWatchedThread.load(std::memory_order_relaxed);
    if (__builtin_expect(watched != 0, 0) && watched == port::ThreadRegister()) {
        port::vita::GWatchedBlocks.fetch_add(blocks, std::memory_order_relaxed);
        if (blocks > 0)
            port::vita::GWatchedBytes.fetch_add(static_cast<unsigned>(size), std::memory_order_relaxed);
    }
}

// who holds the heap's blocks: one request in 32 is remembered by its block until that is freed, and the memory report names the
// code with the most of them alive. a count that grows from report to report is what stays behind. EDAY_NO_SAMPLES: off
namespace {
struct HeapSample {
    std::atomic<uintptr_t> Block;
    uint32_t From, Size;
};
constexpr unsigned SampleSlots = 16384, SampleEvery = 32;
HeapSample GSamples[SampleSlots];
std::atomic<unsigned> GSampleTurn;
bool GSamplesOff;
inline HeapSample& SampleOf(const void* block) { return GSamples[(reinterpret_cast<uintptr_t>(block) >> 3) * 2654435761u >> 18]; }
inline void NoteSample(void* block, size_t size, const void* from)
{
    if (!block || GSamplesOff || GSampleTurn.fetch_add(1, std::memory_order_relaxed) % SampleEvery)
        return;
    HeapSample& sample = SampleOf(block);
    sample.From = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(from));
    sample.Size = static_cast<uint32_t>(size);
    sample.Block.store(reinterpret_cast<uintptr_t>(block), std::memory_order_relaxed);
}
// (operator new asks through malloc: the code that called it is the one to name)
inline void ResiteSample(const void* block, const void* from)
{
    HeapSample& sample = SampleOf(block);
    if (sample.Block.load(std::memory_order_relaxed) == reinterpret_cast<uintptr_t>(block))
        sample.From = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(from));
}
inline void DropSample(const void* block)
{
    HeapSample& sample = SampleOf(block);
    if (sample.Block.load(std::memory_order_relaxed) == reinterpret_cast<uintptr_t>(block))
        sample.Block.store(0, std::memory_order_relaxed);
}
}
extern "C" void (*vgl_note_caller)(const void* block, const void* from); // (patched into vitaGL)
namespace port::vita {
void ReportHeapSamples(bool always)
{
    static const bool off = GSamplesOff = std::getenv("EDAY_NO_SAMPLES") != nullptr;
    static unsigned calls;
    if (off || (calls++ % 6 && !always))
        return;
    // (the code is loaded at another place in every run: this function's address places the others in the elf)
    static bool told;
    if (!told) {
        told = true;
        vgl_note_caller = [](const void* block, const void* from) { ResiteSample(block, from); };
        Log("heap blocks by who asked: ReportHeapSamples is at %p in this run", reinterpret_cast<void*>(&ReportHeapSamples));
    }
    struct Site {
        uint32_t From, Count, Bytes;
    };
    static Site sites[512];
    unsigned numSites = 0, alive = 0, bytes = 0;
    for (const HeapSample& sample : GSamples) {
        if (!sample.Block.load(std::memory_order_relaxed))
            continue;
        const uint32_t from = sample.From, size = sample.Size;
        alive++;
        bytes += size;
        unsigned s = 0;
        while (s < numSites && sites[s].From != from)
            s++;
        if (s == numSites && numSites < 512)
            sites[numSites++] = {from, 0, 0};
        if (s < numSites) {
            sites[s].Count++;
            sites[s].Bytes += size;
        }
    }
    std::sort(sites, sites + numSites, [](const Site& a, const Site& b) { return a.Bytes > b.Bytes; });
    char line[900];
    int at = 0;
    for (unsigned s = 0; s < std::min(numSites, 20u) && at < static_cast<int>(sizeof(line)) - 48; s++)
        at += std::snprintf(line + at, sizeof(line) - at, " %08x %u/%uK", static_cast<unsigned>(sites[s].From), static_cast<unsigned>(sites[s].Count * SampleEvery),
                            static_cast<unsigned>(sites[s].Bytes / 1024 * SampleEvery));
    Log("heap blocks by who asked (one in %u remembered, counts times %u): about %u alive with %u KB, from %u places; the most bytes (code blocks/KB):%s", SampleEvery,
        SampleEvery, alive * SampleEvery, bytes / 1024 * SampleEvery, numSites, line);
}
}

static void* LastResort(struct _reent* reent, size_t size, const void* from, size_t alignment = 8)
{
    // the game's block first. what the graphics borrowed comes back only when it has no such piece either (not from the gpu's
    // own thread: it waits for that one): taking it back throws the depth targets and the lent textures out
    void* memory = host::LastResortBlock(size, alignment);
    static std::atomic<bool> asking;
    static std::atomic<unsigned> tookBack;
    // (nor for a line of the log: the gpu's thread, which is waited for, may stand before the log's lock)
    if (!memory && host::GTakeBackVideo && sceKernelGetThreadId() != port::gfx::GpuThreadId && !port::vita::HoldsLog() && !asking.exchange(true)) {
        host::GTakeBackVideo();
        asking = false;
        const unsigned times = ++tookBack;
        if ((times & (times - 1)) == 0)
            port::vita::Log("malloc: the memory lent to the graphics was taken back for %u bytes (time %u)", unsigned(size), times);
        memory = alignment <= 8 ? __real__malloc_r(reent, size) : nullptr;
        if (!memory)
            memory = host::LastResortBlock(size, alignment);
    }
    if (!memory && host::GiveReserve(size))
        memory = host::LastResortBlock(size, alignment);
    static std::atomic<unsigned> blocks, bytes, failed;
    static std::atomic<bool> telling;
    const unsigned count = memory ? ++blocks : ++failed;
    if (memory)
        bytes += static_cast<unsigned>(size);
    if ((count & (count - 1)) == 0 && !telling.exchange(true)) {
        const struct mallinfo heap = mallinfo();
        if (memory)
            port::vita::Log("malloc: newlib has no %u bytes in one piece (%u KB used of %u KB taken, %u free pieces), asked from %p: "
                            "block %u from the game's, %u KB so far, %d held now",
                            unsigned(size), unsigned(heap.uordblks) / 1024, unsigned(heap.arena) / 1024, unsigned(heap.ordblks), from, count,
                            bytes.load() / 1024, static_cast<int>(host::LastResortBlocks()));
        else
            port::vita::Log("malloc: NO MEMORY for %u bytes asked from %p: newlib %u KB used of %u KB taken, and the game's block "
                            "has no such piece either (time %u)",
                            unsigned(size), from, unsigned(heap.uordblks) / 1024, unsigned(heap.arena) / 1024, count);
        telling = false;
    }
    return memory;
}

// small blocks come from the game's memory first: newlib's 28 MB filled up with them in a long level, and from then on every
// request searched a full heap before it was sent on. it begins once the graphics have started (VitaGfx.cpp): vitaGL finds
// newlib's heap by a small block of it, and maps what that lies in for the gpu. EDAY_SMALL_IN_NEWLIB=1: newlib first
static void* SmallFirst(size_t size)
{
    if (size > host::MostSmallBytes || Inside())
        return nullptr;
    return host::SmallBlock(size);
}

extern "C" void* __wrap__malloc_r(struct _reent* reent, size_t size)
{
    Watch(1, size);
    if (void* const small = SmallFirst(size)) {
        NoteSample(small, size, __builtin_return_address(0));
        return small;
    }
    if (void* memory = __real__malloc_r(reent, size)) {
        NoteSample(memory, size, __builtin_return_address(0));
        return memory;
    }
    if (Inside())
        return nullptr;
    void* const last = LastResort(reent, size ? size : 1, __builtin_return_address(0));
    NoteSample(last, size, __builtin_return_address(0));
    return last;
}

// (not newlib's: that one reads the header of the block its malloc gave it to see how much to clear)
extern "C" void* __wrap__calloc_r(struct _reent* reent, size_t count, size_t size)
{
    const unsigned long long whole = static_cast<unsigned long long>(count) * size;
    if (whole > 0x7fffffffull)
        return nullptr;
    Watch(1, static_cast<size_t>(whole));
    void* memory = SmallFirst(static_cast<size_t>(whole));
    if (!memory)
        memory = __real__malloc_r(reent, static_cast<size_t>(whole));
    if (!memory && !Inside())
        memory = LastResort(reent, whole ? static_cast<size_t>(whole) : 1, __builtin_return_address(0));
    if (memory)
        std::memset(memory, 0, static_cast<size_t>(whole));
    NoteSample(memory, static_cast<size_t>(whole), __builtin_return_address(0));
    return memory;
}

extern "C" void __wrap__free_r(struct _reent* reent, void* memory)
{
    if (memory) {
        Watch(-1, 0);
        DropSample(memory);
    }
    if (memory && host::FreeLastResort(memory))
        return;
    __real__free_r(reent, memory);
}

static void* ReallocBlock(struct _reent* reent, void* memory, size_t size);
extern "C" void* __wrap__realloc_r(struct _reent* reent, void* memory, size_t size)
{
    // (the old block's sample goes, the new one takes its turn like any request)
    if (memory)
        DropSample(memory);
    void* const moved = ReallocBlock(reent, memory, size);
    NoteSample(moved, size, __builtin_return_address(0));
    return moved;
}
static void* ReallocBlock(struct _reent* reent, void* memory, size_t size)
{
    if (memory && host::LastResortBlocks()) {
        if (const size_t held = host::LastResortSize(memory)) {
            if (!size) {
                host::FreeLastResort(memory);
                return nullptr;
            }
            if (size <= held)
                return memory;
            void* const moved = __wrap__malloc_r(reent, size);
            if (moved) {
                std::memcpy(moved, memory, held);
                host::FreeLastResort(memory);
            }
            return moved;
        }
    }
    void* moved;
    {
        const InsideScope inside;
        moved = __real__realloc_r(reent, memory, size);
    }
    if (moved || !size)
        return moved;
    // newlib left the old block as it was
    moved = LastResort(reent, size, __builtin_return_address(0));
    if (moved && memory) {
        std::memcpy(moved, memory, std::min(size, static_cast<size_t>(malloc_usable_size(memory))));
        __real__free_r(reent, memory);
    }
    return moved;
}

extern "C" void* __wrap__memalign_r(struct _reent* reent, size_t alignment, size_t size)
{
    {
        const InsideScope inside;
        if (void* const memory = __real__memalign_r(reent, alignment, size)) {
            NoteSample(memory, size, __builtin_return_address(0));
            return memory;
        }
    }
    void* const last = LastResort(reent, size ? size : 1, __builtin_return_address(0), alignment);
    NoteSample(last, size, __builtin_return_address(0));
    return last;
}

// the library's, telling who asked for what could not be had
void* operator new(size_t size)
{
#ifdef EDAY_CENSUS
    host::GCensusNews++;
    host::GCensusNewBytes += static_cast<unsigned>(size);
    // one request in 32, by thread and by the code that asks
    if (host::GCensusNews % 32 == 0) {
        const char* const thread = host::CensusThread();
        const uintptr_t from = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
        port::census::AddTo(port::census::Keyed(reinterpret_cast<uintptr_t>(thread), from, 0x32, "system/new", "%s makes memory at %08x (bytes, one call in 32)", thread,
                                                static_cast<unsigned>(from)), static_cast<int64_t>(size));
    }
#endif
    if (void* const memory = std::malloc(size ? size : 1)) {
        ResiteSample(memory, __builtin_return_address(0));
        return memory;
    }
    port::vita::Log("out of memory in operator new: %u bytes asked from %p", static_cast<unsigned>(size), __builtin_return_address(0));
    port::vita::LogMemory("out");
    std::abort();
}

// (the library's asks for the memory itself, and every block would have the library's name)
void* operator new(size_t size, std::align_val_t alignment)
{
    if (void* const memory = memalign(std::max(static_cast<size_t>(alignment), sizeof(void*)), size ? size : 1)) {
        ResiteSample(memory, __builtin_return_address(0));
        return memory;
    }
    port::vita::Log("out of memory in operator new: %u bytes asked from %p", static_cast<unsigned>(size), __builtin_return_address(0));
    port::vita::LogMemory("out");
    std::abort();
}

// (the library's calls the one above, which ends the game: a caller of this one can do without)
void* operator new(size_t size, const std::nothrow_t&) noexcept { return std::malloc(size ? size : 1); }
void* operator new[](size_t size, const std::nothrow_t&) noexcept { return std::malloc(size ? size : 1); }

namespace port {

int RunApp(int (*game)(int, char**), int, char**)
{
    std::setvbuf(stdout, nullptr, _IOLBF, 1024);
    std::setvbuf(stderr, nullptr, _IOLBF, 1024);
    // (before the game takes its memory: later there is no contiguous memory left for anyone)
    const int touchStarted = sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    sceIoMkdir(vita::Root, 0777);

    SceIoStat info;
    std::memset(&info, 0, sizeof(info));
    sceIoGetstat("app0:eboot.bin", &info);
    vita::Log("emergence day: eboot %u bytes; clocks: cpu %d, bus %d, gpu %d, xbar %d MHz", static_cast<unsigned>(info.st_size),
              scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(),
              scePowerGetGpuXbarClockFrequency());
    vita::Log("rear touch: the pad was started (0x%08x)", unsigned(touchStarted));
    vita::Log("shader compiler: %s", sceIoGetstat("ur0:data/libshacccg.suprx", &info) >= 0 ? "there" : "NOT there");
    host::NoteThread("main");
    // (the memory line makes the game's block, whose size the dev file may set)
    ReadDevFile();
    vita::LogMemory("start");
    // dev aid: EDAY_HARDWARE_MEMORY=1 takes what vita3k gives a program beyond a vita
    if (std::getenv("EDAY_HARDWARE_MEMORY")) {
        sceKernelAllocMemBlock("as on a vita", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, 42 * 1024 * 1024, nullptr);
        vita::LogMemory("as on a vita");
    }
    vita::StartProfiler();
    vita::FindDisc();
    host::StartWatch();

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);

    GGame = game;
    const SceUID thread = sceKernelCreateThread("game main", GameThread, 0x10000100, 2 * 1024 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0) {
        vita::Log("no game thread (0x%08x)", thread);
        ExitApp(1);
    }
    int result = 0;
    sceKernelWaitThreadEnd(thread, &result, nullptr);
    ExitApp(result);
}

void ExitApp(int code)
{
    vita::Log("exit (%d)", code);
    vita::FlushLog();
    sceKernelExitProcess(code);
    for (;;)
        sceKernelDelayThread(1000000);
}

bool QuitRequested()
{
    return false;
}

void ReadPad(uint32_t index, PadState* state)
{
    *state = {};
    if (index != 0) {
        CENSUS_ADD("system/pad", "pads read that are not there", 1);
        return;
    }
    CENSUS_SCOPE("system/pad", "pad and rear touch read");
    state->Connected = true;
    SceCtrlData pad;
    if (sceCtrlPeekBufferPositive(0, &pad, 1) >= 0) {
        SceCtrlData past[64];
        const int count = sceCtrlPeekBufferPositive(0, past, 64);
        for (int i = 0; i < count; i++)
            if (past[i].timeStamp >= GTickBefore && past[i].timeStamp < GTickStart)
                pad.buttons |= past[i].buttons;
        static const struct { uint32_t Vita; uint16_t Bit; } buttons[] = {
            {SCE_CTRL_UP, PadUp}, {SCE_CTRL_DOWN, PadDown}, {SCE_CTRL_LEFT, PadLeft}, {SCE_CTRL_RIGHT, PadRight},
            {SCE_CTRL_START, PadStart}, {SCE_CTRL_SELECT, PadBack}, {SCE_CTRL_CROSS, PadA}, {SCE_CTRL_CIRCLE, PadB},
            {SCE_CTRL_SQUARE, PadX}, {SCE_CTRL_TRIANGLE, PadY},
        };
        for (const auto& button : buttons) {
            if (pad.buttons & button.Vita)
                state->Buttons |= button.Bit;
        }
        if (pad.buttons & SCE_CTRL_LTRIGGER)
            state->LeftTrigger = 255;
        if (pad.buttons & SCE_CTRL_RTRIGGER)
            state->RightTrigger = 255;
        state->LeftX = StickValue(pad.lx);
        state->LeftY = StickValue(255 - pad.ly);
        state->RightX = StickValue(pad.rx);
        state->RightY = StickValue(255 - pad.ry);
    }
    ReadRearTouch(state);

    const double now = sceKernelGetProcessTimeWide() / 1000000.0;
    for (const SeqItem& item : PadSequence()) {
        if (now >= item.Start && (now < item.End || (item.End * 1000000.0 >= GTickBefore && item.Start * 1000000.0 < GTickStart)))
            Press(state, item.Name);
    }
}

void SetPadVibration(uint32_t, uint16_t, uint16_t)
{
}

void BeginTick(bool menuOpen)
{
    GMenusOpen = menuOpen;
    GTickBefore = GTickStart;
    GTickStart = sceKernelGetProcessTimeWide();
}

// the vita's own keyboard, opened by the gpu thread at its next swap (PollTextDialog); EDAY_TEXT (dev.txt) answers at once
// for test runs
void AskText(const char16_t* prompt, const char16_t* suggested, uint32_t maxLength, std::function<void(const char16_t*)> done)
{
    if (const char* answer = std::getenv("EDAY_TEXT")) {
        const std::string text = answer;
        done(std::u16string(text.begin(), text.end()).c_str());
        return;
    }
    std::lock_guard<std::mutex> lock(GTextLock);
    GText.Prompt = prompt ? prompt : u"";
    GText.Suggested = suggested ? suggested : u"";
    GText.MaxLength = std::max<uint32_t>(1, std::min<uint32_t>(maxLength, SCE_IME_DIALOG_MAX_TEXT_LENGTH));
    GText.Done = std::move(done);
    GText.Wanted = true;
}

namespace vita {
// true while the keyboard is up, so the swap draws it (vglSwapBuffers(GL_TRUE)); called by the gpu thread before each swap
bool PollTextDialog()
{
    // port dev aid: EDAY_KEYBOARD_TEST opens the keyboard once at 15 s and logs what comes back
    static bool tested = false;
    if (!tested && std::getenv("EDAY_KEYBOARD_TEST") && sceKernelGetProcessTimeWide() > 15000000) {
        tested = true;
        AskText(u"Keyboard test", u"Marcus", 20, [](const char16_t* text) {
            std::string out;
            for (; text != nullptr && *text != 0; text++)
                out += *text < 0x80 ? char(*text) : '?';
            Log("keyboard test: %s \"%s\"", text != nullptr || !out.empty() ? "entered" : "cancelled", out.c_str());
        });
    }
    std::unique_lock<std::mutex> lock(GTextLock);
    if (GText.Wanted && !GText.Open) {
        GText.Wanted = false;
        std::memset(GText.Buffer, 0, sizeof(GText.Buffer));
        SceImeDialogParam param;
        sceImeDialogParamInit(&param);
        param.supportedLanguages = 0;
        param.languagesForced = SCE_FALSE;
        param.type = SCE_IME_TYPE_DEFAULT;
        param.option = 0;
        param.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_DEFAULT;
        param.maxTextLength = GText.MaxLength;
        param.title = reinterpret_cast<const SceWChar16*>(GText.Prompt.c_str());
        param.initialText = reinterpret_cast<SceWChar16*>(const_cast<char16_t*>(GText.Suggested.c_str()));
        param.inputTextBuffer = reinterpret_cast<SceWChar16*>(GText.Buffer);
        if (sceImeDialogInit(&param) >= 0)
            GText.Open = true;
        else {
            Log("keyboard: could not open");
            auto done = std::move(GText.Done);
            const std::u16string suggested = GText.Suggested;
            lock.unlock();
            done(suggested.c_str());
            return false;
        }
    }
    if (!GText.Open)
        return false;
    if (sceImeDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED)
        return true;
    SceImeDialogResult result;
    std::memset(&result, 0, sizeof(result));
    sceImeDialogGetResult(&result);
    sceImeDialogTerm();
    GText.Open = false;
    auto done = std::move(GText.Done);
    const bool entered = result.button == SCE_IME_DIALOG_BUTTON_ENTER;
    const std::u16string text = GText.Buffer;
    lock.unlock();
    done(entered ? text.c_str() : nullptr);
    return true;
}
}

const char* StoragePath()
{
    static const std::string path = [] {
        const std::string folder = std::string(vita::Root) + "/storage";
        sceIoMkdir(folder.c_str(), 0777);
        return folder;
    }();
    return path.c_str();
}

const char* CommandLine()
{
    return GCommandLine.c_str();
}

}
