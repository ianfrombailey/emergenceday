// the calls of the system library that turn a status of the kernel into an error code and 0 or 1.
#pragma once

#include "Decomp.h"

namespace XeSystem
{
using Status = s32; // below 0 is a failure

// what a call that goes on in the background writes to
struct Overlapped {
    static constexpr Status Pending = 0x103;

    volatile Status Result; // 0x00
    u32 BytesDone;          // 0x04
    u32 Offset, OffsetHigh; // 0x08
    void* Event;            // 0x10
};
struct Rect {
    s32 Left, Top, Right, Bottom;
};
using TimerRoutine = void (*)(void* context, u32 timeLow, s32 timeHigh);

void FillMemory(void* memory, u8 value, u32 size);                                // 8294eb58
bool SetRect(Rect& rect, s32 left, s32 top, s32 right, s32 bottom);               // 8294eb38
bool GetOverlappedResult(void* file, Overlapped& overlapped, u32& bytes, bool wait); // 8294ed70
bool CancelIo(void* file);                                                        // 8294ee18, the console has none
bool FlushFileBuffers(void* file);                                                // 8294eec8
void OutputDebugString(const char16_t* text);                                     // 8294ef08
[[noreturn]] void ExitThread(u32 code);                                           // 8294ef78
bool CancelWaitableTimer(void* timer);                                            // 8294f068
bool SetWaitableTimer(void* timer, const s64& dueTime, s32 period, TimerRoutine routine, void* context, bool resume); // 8294f0a8
void* CreateWaitableTimer(void* security, bool manualReset, const char* name);    // 8294f110
bool DuplicateHandle(void* sourceProcess, void* source, void* targetProcess, void** target, u32 access, bool inherit, u32 options); // 8294f198
}  // namespace XeSystem
