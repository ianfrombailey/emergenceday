// what the vita's port files share.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace port::vita {

// the folder the port keeps everything in
extern const char* const Root;

__attribute__((format(printf, 1, 2))) void Log(const char* format, ...);
// the shader compiler had an internal error
inline std::atomic<bool> GCompilerBroken{false};
// whether shaders may be compiled in this run (EDAY_COMPILE)
bool IsCompilerOpen();
// logs a shader the package does not have and writes its text to data/emergenceday/missing, so that it can be shipped
// joined: of two pairs drawn as one, which are drawn one after the other without it
void KeepMissingShader(const char* text, size_t size, bool isVertex, bool joined = false);
// why a draw never reached the gpu (VitaLeftOut.cpp)
enum class LeftOut : uint8_t { NoState, NoVertices, NoTarget, NoProgram, TargetNotBound, EmptyScissor, PastIndices, TooFarApart, WrongKind, Count };
// counts a lost draw. any thread
void LeaveOut(LeftOut why, uint32_t pixelShader);
// whether a draw with this pixel shader was lost and nobody said yet whose it is; the thread that records the draws then says so
bool WantsName(uint32_t pixelShader);
void NameLeftOut(uint32_t pixelShader, uint32_t triangles, const char* whose);
void ReportLeftOut(); // each present
// waits (two seconds at most) until the log is on the card
void FlushLog();
// whether the calling thread is in the middle of a line of the log, whose lock other threads may wait for
bool HoldsLog();
void LogMemory(const char* when);
// while a thread's register stands here, its requests to the c allocator are counted and its frees taken off: what a call
// left behind (the shader patcher's refusals, VitaGxmFilter.cpp)
inline std::atomic<uintptr_t> GWatchedThread{0};
inline std::atomic<int> GWatchedBlocks{0};
inline std::atomic<unsigned> GWatchedBytes{0};
// whether the shader patcher refused a program since the last call, from vitaGL's draws too
bool TakePatcherRefusals();
// one line about the patcher's refusals, when there were any since the start
void ReportPatcher(const char* when);
// the code that holds the most heap blocks, by the remembered ones (VitaApp.cpp). always: also when its turn has not come
void ReportHeapSamples(bool always);
// finds the player's disc image, or explains and exits
void FindDisc();
// the keyboard AskText asked for: opened, kept up and answered at the gpu thread's swaps; true while it shows
bool PollTextDialog();
// dev aid: the sampling profiler (VitaProfile.cpp), when EDAY_PROFILE is set
void StartProfiler();
// dev aid: the gxm calls since the last report a frame (VitaGxmCount.cpp, cmake EDAY_GXM_COUNT)
void GxmCountReport(unsigned frames);

}
