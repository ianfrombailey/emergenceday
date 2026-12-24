// the system calls under the bink library. a port puts its own xdk layer here.
#include "BinkXdk.h"

namespace Xdk
{
void Sleep(u32) { NOT_PORTED(0x826128b8); }
u32 KeTimeStampTickCount() { NOT_PORTED(0x827a9138); }
void OutputDebugStringA(const char*) { NOT_PORTED(0x827a8520); }
u32 XQueryMemoryProtect(const void*) { NOT_PORTED(0x82612768); }
void* CreateFileA(const char*, u32, u32, void*, u32, u32, void*) { NOT_PORTED(0x82611e90); }
u32 ReadFile(void*, void*, u32, u32*, void*) { NOT_PORTED(0x82612390); }
u32 SetFilePointer(void*, s32, s32*, u32) { NOT_PORTED(0x827a8168); }
u32 CloseHandle(void*) { NOT_PORTED(0x82612078); }
void* CreateThread(void*, u32, u32 (*)(void*), void*, u32, u32*) { NOT_PORTED(0x827a8738); }
u32 XSetThreadProcessor(void*, u32) { NOT_PORTED(0x82613900); }
u32 SetThreadPriority(void*, s32) { NOT_PORTED(0x82613828); }
u32 ResumeThread(void*) { NOT_PORTED(0x827a8748); }
void* CreateMutexA(void*, u32, const char*) { NOT_PORTED(0x8294efe0); }
u32 ReleaseMutex(void*) { NOT_PORTED(0x8294efa0); }
void* CreateEventA(void*, u32, u32, const char*) { NOT_PORTED(0x826121f0); }
u32 SetEvent(void*) { NOT_PORTED(0x827a86c0); }
u32 WaitForSingleObject(void*, u32) { NOT_PORTED(0x82613318); }
u32 WaitForMultipleObjects(u32, void* const*, bool, u32) { NOT_PORTED(0x827a86b8); }
}  // namespace Xdk
