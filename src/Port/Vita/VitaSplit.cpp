// two threads that record the draws of one pass (PortSplit.h).
#include "PortSplit.h"
#include "HostVita.h"
#include "PortThread.h"
#include "VitaPort.h"

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <vector>

namespace port::split {
namespace {

enum : uint8_t { Open, Recorded, Refused };
constexpr uint32_t MostChunks = 256;

Work GWork;
std::atomic<uint32_t> GNext{0};
std::atomic<uint8_t> GStates[MostChunks];
gfx::DrawList* GLists[MostChunks];  // each chunk's, of the thread that took it
gfx::DrawList* GMade[2][MostChunks]; // the calling thread's and the second one's
gfx::DrawList* GOwn;
uint32_t GFront; // chunks before it are in the ring
bool GActive, GDirect;
std::atomic<bool> GOpen{false}, GInside{false}, GWaiting{false};
SceUID GWake = -1, GDone = -1;

struct {
    uint32_t Passes, OwnDraws, Refused, FirstChunks, SecondChunks;
    std::atomic<uint32_t> SecondDraws{0}, SecondMicros{0};
    uint32_t FirstMicros, WaitMicros;
} GCounts;

uint32_t Micros(uint64_t since) { return static_cast<uint32_t>(sceKernelGetProcessTimeWide() - since); }

// a chunk into a list that takes only what is ready; refused, it is drawn once more at its turn
void Record(uint32_t chunk, int thread)
{
    gfx::DrawList*& list = GMade[thread][chunk];
    if (!list)
        list = gfx::MakeDrawList(thread);
    gfx::StartDrawList(list, true);
    GWork.Draw(GWork.Of, chunk, thread ? 1 : 2, list);
    gfx::EndDrawList(list);
    GLists[chunk] = list;
}

int SecondThread(SceSize, void*)
{
    port::SetThread("recorder", RenderPriority + 1);
    gfx::SetListsHelper();
    for (;;) {
        // (a wait the kernel refuses is a look every half millisecond)
        if (sceKernelWaitSema(GWake, 1, nullptr) < 0)
            sceKernelDelayThread(500);
        GInside = true;
        if (GOpen) {
            const uint64_t start = sceKernelGetProcessTimeWide();
            uint32_t draws = 0;
            for (uint32_t chunk; (chunk = GNext++) < GWork.Count;) {
                Record(chunk, 1);
                draws += GLists[chunk]->Refused ? 0 : GLists[chunk]->Draws;
                GStates[chunk] = GLists[chunk]->Refused ? Refused : Recorded;
                if (GWaiting.exchange(false))
                    sceKernelSignalSema(GDone, 1);
            }
            GCounts.SecondDraws += draws;
            GCounts.SecondMicros += Micros(start);
        }
        GInside = false;
    }
    return 0;
}

bool HasSecond()
{
    static int state = -1;
    if (state >= 0)
        return state;
    state = 0;
    // (the other switches want every draw looked at one after the other)
    for (const char* const off : {"EDAY_ONE_RECORDER", "EDAY_ALL_CONSTANTS", "EDAY_CHECK_STAMPS"})
        if (std::getenv(off))
            return false;
    GWake = sceKernelCreateSema("recorder", 0, 0, 1, nullptr);
    GDone = sceKernelCreateSema("recorder done", 0, 0, 1, nullptr);
    const SceUID thread = GWake >= 0 && GDone >= 0 ? sceKernelCreateThread("recorder", SecondThread, RenderPriority + 1, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr) : -1;
    state = thread >= 0 && sceKernelStartThread(thread, 0, nullptr) >= 0;
    if (!state)
        vita::Log("no second recording thread: one thread records");
    return state;
}

void DrawDirect(uint32_t chunk)
{
    GDirect = true;
    GWork.Draw(GWork.Of, chunk, 2, nullptr);
    GDirect = false;
}

void Settle()
{
    // (a chunk drawn straight into the ring: all before it is handed in already)
    if (GActive && !GDirect)
        End();
}

void Report()
{
    if (++GCounts.Passes < 600)
        return;
    vita::Log("two recorders, in 600 passes: %u chunks and %u draws after them by the first thread in %.1f ms, %u chunks with %u draws by the second in %.1f ms; %.1f ms waited for the second, "
              "%u chunks drawn again (something new in them)",
              unsigned(GCounts.FirstChunks), unsigned(GCounts.OwnDraws), GCounts.FirstMicros / 1000., unsigned(GCounts.SecondChunks), unsigned(GCounts.SecondDraws.exchange(0)),
              GCounts.SecondMicros.exchange(0) / 1000., GCounts.WaitMicros / 1000., unsigned(GCounts.Refused));
    GCounts.Passes = GCounts.OwnDraws = GCounts.Refused = GCounts.FirstChunks = GCounts.SecondChunks = GCounts.FirstMicros = GCounts.WaitMicros = 0;
}
uint64_t GStart;

}

gfx::DrawList* Begin(const Work& work)
{
    if (!work.Count || work.Count > MostChunks || !HasSecond())
        return nullptr;
    GStart = sceKernelGetProcessTimeWide();
    GWork = work;
    std::fill_n(GStates, work.Count, uint8_t(Open));
    GNext = 0;
    GFront = 0;
    GActive = true;
    if (!GOwn)
        GOwn = gfx::MakeDrawList(0);
    gfx::OpenDrawLists(Settle);
    gfx::StartDrawList(GOwn, false);
    GOpen = true;
    sceKernelSignalSema(GWake, 1);
    return GOwn;
}

void Poll()
{
    if (!GActive || GDirect)
        return;
    for (; GFront < GWork.Count; GFront++) {
        const uint8_t state = GStates[GFront];
        if (state == Open)
            return;
        if (state == Recorded) {
            gfx::SubmitDrawList(GLists[GFront]);
        } else {
            GCounts.Refused++;
            DrawDirect(GFront);
        }
    }
}

void End()
{
    if (!GActive || GDirect)
        return;
    for (Poll(); GFront < GWork.Count; Poll()) {
        if (const uint32_t chunk = GNext < GWork.Count ? GNext++ : GWork.Count; chunk < GWork.Count) {
            GCounts.FirstChunks++;
            if (chunk == GFront) {
                DrawDirect(chunk);
                GFront++;
                continue;
            }
            Record(chunk, 0);
            GStates[chunk] = GLists[chunk]->Refused ? Refused : Recorded;
            continue;
        }
        const uint64_t start = sceKernelGetProcessTimeWide();
        while (GStates[GFront] == Open) {
            GWaiting = true;
            // (whichever side clears it has seen the other)
            if (GStates[GFront] != Open && GWaiting.exchange(false))
                break;
            if (sceKernelWaitSema(GDone, 1, nullptr) < 0)
                sceKernelDelayThread(500);
        }
        GCounts.WaitMicros += Micros(start);
    }
    GOpen = false;
    while (GInside)
        sceKernelDelayThread(20);
    GCounts.OwnDraws += GOwn->Draws;
    gfx::SubmitDrawList(GOwn);
    gfx::CloseDrawLists();
    GActive = false;
    GCounts.FirstMicros += Micros(GStart);
    for (uint32_t chunk = 0; chunk < GWork.Count; chunk++)
        GCounts.SecondChunks += GLists[chunk] && GLists[chunk] == GMade[1][chunk];
    std::fill_n(GLists, GWork.Count, nullptr);
    Report();
}

}
