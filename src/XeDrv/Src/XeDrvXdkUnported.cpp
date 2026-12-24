#include "XeDrvXdk.h"

#include "Decomp.h"

namespace Xdk
{
u32 XInputGetState(u32, XInputState&) { NOT_PORTED(0x826127c8); }
u32 XInputSetState(u32, const XInputVibration&) { NOT_PORTED(0x826127d8); }
bool IsWideScreen() { NOT_PORTED(0x825a69b8); }
bool IsHighDefinition() { NOT_PORTED(0x82ac61f4); }

s32 XNetStartup(const XNetStartupParams&) { NOT_PORTED(0x826b9fc8); }
s32 XNetCleanup() { NOT_PORTED(0x826b9fd8); }
s32 WsaStartup(u16) { NOT_PORTED(0x827d9040); }
s32 WsaCleanup() { NOT_PORTED(0x827d9050); }
s32 WsaGetLastError() { NOT_PORTED(0x827d9198); }
s32 XNetDnsLookup(const char*, XNetDns*&) { NOT_PORTED(0x826ba038); }
void XNetDnsRelease(XNetDns*) { NOT_PORTED(0x826ba050); }
u32 XNetGetTitleAddress(u32&) { NOT_PORTED(0x826ba0f8); }
u32 XOnlineStartup() { NOT_PORTED(0x828cd338); }
u32 XOnlineCleanup() { NOT_PORTED(0x828cd398); }
u32 GetLastError() { NOT_PORTED(0x826124f8); }
void Sleep(u32) { NOT_PORTED(0x826128b8); }

void* CreateEvent(bool, bool, const char*) { NOT_PORTED(0x826121f0); }
u32 SetEvent(void*) { NOT_PORTED(0x827a86c0); }
void ResetEvent(void*) { NOT_PORTED(0x827a8700); }
void PulseEvent(void*) { NOT_PORTED(0x827a85c8); }
u32 CloseHandle(void*) { NOT_PORTED(0x82612078); }
u32 WaitForSingleObject(void*, u32) { NOT_PORTED(0x82613318); }
void* CreateThread(u32, u32 (*)(void*), void*, u32&) { NOT_PORTED(0x827a8738); }
void SetThreadProcessor(void*, u32) { NOT_PORTED(0x82613900); }
u32 SetThreadPriority(void*, s32) { NOT_PORTED(0x82613828); }
void SuspendThread(void*) { NOT_PORTED(0x826138a8); }
u32 ResumeThread(void*) { NOT_PORTED(0x827a8748); }
void* DefaultAlloc(u32, u32) { NOT_PORTED(0x82612800); }
void DefaultFree(void*, u32) { NOT_PORTED(0x82612898); }
}  // namespace Xdk
