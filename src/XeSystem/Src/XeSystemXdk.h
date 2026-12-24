// what the system library asks of the kernel. a port puts its own layer here.
#pragma once

#include "Decomp.h"
#include "KernelCalls.h"

namespace XeSystem::Xdk
{
void SetLastStatus(Status status);                      // 82612fc0
void SetLastError(u32 error);                           // 82612fa8
u32 WaitForSingleObject(void* handle, u32 milliseconds); // 82613318
void OutputDebugStringA(const char* text);              // 827a8520
void RunThreadNotifications(bool starts);               // 82613ba0
[[noreturn]] void ExTerminateThread(u32 code);
Status NtFlushBuffersFile(void* file);
Status NarrowString(const char16_t* text, char*& narrow); // RtlInitUnicodeString and RtlUnicodeStringToAnsiString
void FreeNarrowString(char* narrow);                      // RtlFreeAnsiString
Status NtCancelTimer(void* timer);
Status NtSetTimerEx(void* timer, const s64& dueTime, TimerRoutine routine, void* context, bool resume, s32 period);
Status NtCreateTimer(void*& timer, const char* name, bool resetsItself);
Status NtDuplicateObject(void* source, void** target, u32 options);

void HalveColorsVector(void* to, const void* from, u32 width, u32 height, u32 pitch);      // 827affc8
void HalveColorsAlphaVector(void* to, const void* from, u32 width, u32 height, u32 pitch); // 827b00c0
}  // namespace XeSystem::Xdk
