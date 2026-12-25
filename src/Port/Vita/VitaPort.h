// what the vita's port files share.
#pragma once

#include <atomic>
#include <cstddef>

namespace port::vita {

// the folder the port keeps everything in
extern const char* const Root;

__attribute__((format(printf, 1, 2))) void Log(const char* format, ...);
// the shader compiler had an internal error
inline std::atomic<bool> GCompilerBroken{false};
// whether shaders may be compiled in this run (EDAY_COMPILE)
bool IsCompilerOpen();
// logs a shader the package does not have and writes its text to data/emergenceday/missing, so that it can be shipped
void KeepMissingShader(const char* text, size_t size, bool isVertex);
// waits (two seconds at most) until the log is on the card
void FlushLog();
void LogMemory(const char* when);
// finds the player's disc image, or explains and exits
void FindDisc();
// the keyboard AskText asked for: opened, kept up and answered at the gpu thread's swaps; true while it shows
bool PollTextDialog();
// dev aid: the sampling profiler (VitaProfile.cpp), when EDAY_PROFILE is set
void StartProfiler();
// dev aid: the gxm calls since the last report a frame (VitaGxmCount.cpp, cmake EDAY_GXM_COUNT)
void GxmCountReport(unsigned frames);

}
