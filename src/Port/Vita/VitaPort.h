// what the vita's port files share.
#pragma once

namespace port::vita {

// the folder the port keeps everything in
extern const char* const Root;

__attribute__((format(printf, 1, 2))) void Log(const char* format, ...);
// waits (two seconds at most) until the log is on the card
void FlushLog();
void LogMemory(const char* when);
// returns once the game folder is whole: extracts it from a disc image when needed, or explains and exits
void InstallGame();
// the keyboard AskText asked for: opened, kept up and answered at the gpu thread's swaps; true while it shows
bool PollTextDialog();
// dev aid: the sampling profiler (VitaProfile.cpp), when EDAY_PROFILE is set
void StartProfiler();
// dev aid: the gxm calls since the last report a frame (VitaGxmCount.cpp, cmake EDAY_GXM_COUNT)
void GxmCountReport(unsigned frames);

}
