// the vita platform layer: start up, the pad, the folders and the dev aids.
#include "PortApp.h"
#include "HostCensus.h"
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
#include <string>
#include <vector>

namespace host {
void LogBigRequest(size_t size, bool always, const char* what);
void NoteThread(const char* name);
void LogThreadTimes();
void StartWatch();
#ifdef EDAY_CENSUS
extern unsigned GCensusNews, GCensusNewBytes;
#endif
}

extern "C" {
// newlib's heap: the host's malloc and new (the game's own heaps are in HostMemory.cpp's block)
// port dev aid: test builds that compile shaders in vita3k set EDAY_DEV_NEWLIB_MB=36 (the compiler waits for 14 MB free)
#ifndef EDAY_DEV_NEWLIB_MB
#define EDAY_DEV_NEWLIB_MB 28
#endif
unsigned int _newlib_heap_size_user = EDAY_DEV_NEWLIB_MB * 1024 * 1024;
unsigned int _pthread_stack_default_user = 256 * 1024;
// vita-elf-create reads it by name. the native layout tables' static initializers need the room.
__attribute__((used, externally_visible)) int sceUserMainThreadStackSize = 4 * 1024 * 1024;
}

// the graphics call it while a long shader compile runs (fo3 has no watchdog to keep alive); its address is the census's anchor
void KickWatchdog() {}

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
int GArgc;
char** GArgv;
std::string GCommandLine;

// xinput's button bits
enum : uint16_t {
    PadUp = 0x1, PadDown = 0x2, PadLeft = 0x4, PadRight = 0x8, PadStart = 0x10, PadBack = 0x20, PadThumbL = 0x40,
    PadThumbR = 0x80, PadBumperL = 0x100, PadBumperR = 0x200, PadA = 0x1000, PadB = 0x2000, PadX = 0x4000, PadY = 0x8000,
};

int GameThread(SceSize, void*)
{
    host::NoteThread("game");
    return GGame(GArgc, GArgv);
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
            GCommandLine = std::string(equals + 1) + " -nostream";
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
    if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &touch, 1) >= 0)
        ReadRearQuarters(state, touch);
    for (int i = 0; i < count; i++)
        if (touches[i].timeStamp >= GTickBefore && touches[i].timeStamp < GTickStart)
            ReadRearQuarters(state, touches[i]);
}

}

namespace host {
extern void (*GTakeBackVideo)();
void* NewFromGameBlock(size_t size); // (HostMemory.cpp)
}
namespace port::gfx {
extern int GpuThreadId; // (VitaSubmit.cpp)
}

// the request operator new could not meet, for the new handler's log
static size_t GAskedFor;
static void* GAskedFrom;

#ifdef EDAY_CENSUS
// one request in 32, by thread and by the code that asks: who makes memory each frame
static void CensusNew(size_t size, const void* from)
{
    if (host::GCensusNews % 32)
        return;
    const char* const thread = host::CensusThread();
    port::census::AddTo(port::census::Keyed(reinterpret_cast<uintptr_t>(thread), reinterpret_cast<uintptr_t>(from), 0x32, "system/new", "%s makes memory at %08x (bytes, one call in 32)", thread,
                                            static_cast<unsigned>(reinterpret_cast<uintptr_t>(from))), static_cast<int64_t>(size));
}
#endif

// dev aid: EDAY_NEW_LOG=bytes logs every host request of that size or more with its first callers (who fills newlib)
static void LogBigNew(size_t size)
{
    static const size_t from = [] {
        const char* value = std::getenv("EDAY_NEW_LOG");
        return value ? size_t(std::strtoul(value, nullptr, 0)) : size_t(0);
    }();
    if (!from || size < from)
        return;
    // (no unwinder in this sdk: the stack's words that look like return addresses into the game's code, thumb bit set)
    extern char __executable_start[], etext[];
    const uintptr_t low = reinterpret_cast<uintptr_t>(__executable_start), high = reinterpret_cast<uintptr_t>(etext);
    uintptr_t found[6] = {};
    int count = 0;
    const uintptr_t* stack = static_cast<const uintptr_t*>(__builtin_frame_address(0));
    for (int i = 0; i < 160 && count < 6; i++)
        if ((stack[i] & 1) && stack[i] > low && stack[i] < high)
            found[count++] = stack[i];
    const struct mallinfo heap = mallinfo();
    port::vita::Log("big new: %u bytes, newlib %u KB used; from %08x %08x %08x %08x %08x", unsigned(size), unsigned(heap.uordblks / 1024),
              unsigned(found[0]), unsigned(found[1]), unsigned(found[2]), unsigned(found[3]), unsigned(found[4]));
}

// the library's, keeping the size and caller of a request that fails
void* operator new(size_t size)
{
    LogBigNew(size);
#ifdef EDAY_CENSUS
    host::GCensusNews++;
    host::GCensusNewBytes += static_cast<unsigned>(size);
    CensusNew(size, __builtin_return_address(0));
#endif
    // dev aid: EDAY_NEW_FALLBACK_FROM=bytes sends requests of that size or more to the game block, as when newlib is full
    // (read at each big request: dev.txt is read after the first news)
    const char* forcedFrom = size >= 16 * 1024 ? std::getenv("EDAY_NEW_FALLBACK_FROM") : nullptr;
    const bool forced = forcedFrom && size >= std::strtoul(forcedFrom, nullptr, 0);
    for (;;) {
        if (!forced)
            if (void* memory = std::malloc(size ? size : 1))
                return memory;
        // what the graphics borrowed comes back before this is given up (not from its own thread: it waits for that one)
        static std::atomic<bool> asking;
        if (!forced && host::GTakeBackVideo && sceKernelGetThreadId() != port::gfx::GpuThreadId && !asking.exchange(true)) {
            host::GTakeBackVideo();
            asking = false;
            if (void* memory = std::malloc(size ? size : 1))
                return memory;
        }
        // newlib's heap is a fixed 28 MB: a big request then comes from the game block (test 8: 921600 bytes failed with 38 MB free there).
        // (small ones stay out: the arena's own map nodes come from newlib, and a fallback inside its lock would never return)
        if (size >= 16 * 1024) {
            if (void* memory = host::NewFromGameBlock(size)) {
                static std::atomic<int> told;
                if (told++ < 20) {
                    const struct mallinfo heap = mallinfo();
                    port::vita::Log("operator new: newlib full (%u KB used), %u KB from the game block for %p", unsigned(heap.uordblks / 1024),
                              unsigned((size + 1023) / 1024), __builtin_return_address(0));
                }
                return memory;
            }
        }
        GAskedFor = size;
        GAskedFrom = __builtin_return_address(0);
        const std::new_handler handler = std::get_new_handler();
        if (!handler)
            throw std::bad_alloc();
        handler();
    }
}

namespace port {

int RunApp(int (*game)(int, char**), int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IOLBF, 1024);
    std::setvbuf(stderr, nullptr, _IOLBF, 1024);
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    sceIoMkdir(vita::Root, 0777);

    SceIoStat info;
    std::memset(&info, 0, sizeof(info));
    sceIoGetstat("app0:eboot.bin", &info);
    vita::Log("columbia district: eboot %u bytes; clocks: cpu %d, bus %d, gpu %d, xbar %d MHz", static_cast<unsigned>(info.st_size),
              scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(),
              scePowerGetGpuXbarClockFrequency());
    vita::Log("shader compiler: %s", sceIoGetstat("ur0:data/libshacccg.suprx", &info) >= 0 ? "there" : "NOT there");
    host::NoteThread("main");
    vita::LogMemory("start");
    ReadDevFile();
    // dev aid: EDAY_HARDWARE_MEMORY=1 takes what vita3k gives a program beyond a vita (the logs of hardware tests 5: 68.6 MB of main
    // memory free here with 262 MB of heaps, vita3k 103.4, and 7 MB more went before vitaGL began)
    if (std::getenv("EDAY_HARDWARE_MEMORY")) {
        sceKernelAllocMemBlock("as on a vita", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, 42 * 1024 * 1024, nullptr);
        vita::LogMemory("as on a vita");
    }
    // the engine's cost breakdowns (game tick stages, render thread scene stages, gpu thread, audio, file io) go to the
    // log on every run: they are what hardware tests are for. dev.txt can set EDAY_THREAD_TIME=0 (off) or 2 (adds
    // the per draw traces).
    if (const char* level = std::getenv("EDAY_THREAD_TIME"); !level)
        setenv("EDAY_THREAD_TIME", "1", 1);
    else if (std::strcmp(level, "0") == 0)
        unsetenv("EDAY_THREAD_TIME");
    vita::StartProfiler();
    std::set_new_handler([] {
        std::set_new_handler(nullptr);
        vita::Log("out of memory in operator new: %u bytes asked from %p", unsigned(GAskedFor), GAskedFrom);
        host::LogBigRequest(GAskedFor, true, "operator new");
        vita::LogMemory("out");
    });

    vita::InstallGame();
    host::StartWatch();

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);

    GGame = game;
    GArgc = argc;
    GArgv = argv;
    const SceUID thread = sceKernelCreateThread("game main", GameThread, 0x10000100, 8 * 1024 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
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

void SetMenusOpen(bool open)
{
    GMenusOpen = open;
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
        AskText(u"Keyboard test", u"Vault 101", 20, [](const char16_t* text) {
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

const char* GameRoot()
{
    return "ux0:data/emergenceday/game";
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
