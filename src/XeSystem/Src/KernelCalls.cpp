#include "KernelCalls.h"

#include <cstring>

#include "XeSystemXdk.h"

namespace XeSystem
{
namespace
{
constexpr Status StatusNotImplemented = static_cast<Status>(0xc0000002);
constexpr Status StatusTimerResumeIgnored = 0x40000025;
constexpr Status StatusNameExists = 0x40000000;
constexpr u32 ErrorNone = 0;
constexpr u32 ErrorNotSupported = 0x32;
constexpr u32 ErrorAlreadyExists = 0xb7;
constexpr u32 ErrorIoIncomplete = 0x3e4;
constexpr u32 WaitDone = 0;
constexpr u32 WaitTimeout = 0x102;
constexpr u32 Forever = ~0u;

bool Succeed(Status status)
{
    if (status >= 0)
        return true;
    Xdk::SetLastStatus(status);
    return false;
}
}  // namespace

void FillMemory(void* memory, u8 value, u32 size) { std::memset(memory, value, size); }

bool SetRect(Rect& rect, s32 left, s32 top, s32 right, s32 bottom)
{
    rect = {left, top, right, bottom};
    return true;
}

bool GetOverlappedResult(void* file, Overlapped& overlapped, u32& bytes, bool wait)
{
    if (overlapped.Result == Overlapped::Pending) {
        const u32 result = wait ? Xdk::WaitForSingleObject(overlapped.Event ? overlapped.Event : file, Forever) : WaitTimeout;
        if (result == WaitTimeout)
            Xdk::SetLastError(ErrorIoIncomplete);
        if (result != WaitDone)
            return false;
    }
    bytes = overlapped.BytesDone;
    return Succeed(overlapped.Result);
}

bool CancelIo(void*) { return Succeed(StatusNotImplemented); }

bool FlushFileBuffers(void* file) { return Succeed(Xdk::NtFlushBuffersFile(file)); }

void OutputDebugString(const char16_t* text)
{
    char* narrow = nullptr;
    if (Xdk::NarrowString(text, narrow) < 0) {
        Xdk::OutputDebugStringA("");
        return;
    }
    Xdk::OutputDebugStringA(narrow);
    Xdk::FreeNarrowString(narrow);
}

void ExitThread(u32 code)
{
    Xdk::RunThreadNotifications(false);
    Xdk::ExTerminateThread(code);
}

bool CancelWaitableTimer(void* timer) { return Succeed(Xdk::NtCancelTimer(timer)); }

bool SetWaitableTimer(void* timer, const s64& dueTime, s32 period, TimerRoutine routine, void* context, bool resume)
{
    const Status status = Xdk::NtSetTimerEx(timer, dueTime, routine, context, resume, period);
    if (!Succeed(status))
        return false;
    Xdk::SetLastError(status == StatusTimerResumeIgnored ? ErrorNotSupported : ErrorNone);
    return true;
}

void* CreateWaitableTimer(void*, bool manualReset, const char* name)
{
    void* timer = nullptr;
    const Status status = Xdk::NtCreateTimer(timer, name, !manualReset);
    if (!Succeed(status))
        return nullptr;
    Xdk::SetLastError(status == StatusNameExists ? ErrorAlreadyExists : ErrorNone);
    return timer;
}

// there is only one process, the access and the inheritance do not count
bool DuplicateHandle(void*, void* source, void*, void** target, u32, bool, u32 options) { return Succeed(Xdk::NtDuplicateObject(source, target, options)); }
}  // namespace XeSystem
