// the console calls of the window: the controllers and the kind of screen. a port puts its own layer here.
#pragma once

#include "Decomp.h"

namespace Xdk
{
struct XInputGamepad {
    u16 Buttons;
    u8 LeftTrigger, RightTrigger;
    s16 LeftX, LeftY, RightX, RightY;
};
struct XInputState {
    u32 PacketNumber;
    XInputGamepad Gamepad;
};
struct XInputVibration {
    u16 LeftMotorSpeed, RightMotorSpeed;
};
// 826127c8: 0 when there is a controller
u32 XInputGetState(u32 controller, XInputState& state);
// 826127d8
u32 XInputSetState(u32 controller, const XInputVibration& vibration);
// XGetVideoMode, its wide screen flag
bool IsWideScreen();
// the same call, whether the screen is set to a high resolution (82ac61f4)
bool IsHighDefinition();

struct XNetStartupParams {
    u8 SizeOfStruct;
    u8 Flags;
    u8 MaxDgramSockets;
    u8 MaxStreamSockets;
    u8 DefaultRecvBufsizeInK;
    u8 DefaultSendBufsizeInK;
    u8 Reserved[7];
};
// what the look up of a name found. it is filled while the caller waits.
struct XNetDns {
    static constexpr s32 InProgress = 10036;

    volatile s32 Status;
    u32 Count;
    u32 Addresses[8]; // in the order of the network
};
s32 XNetStartup(const XNetStartupParams& params); // 826b9fc8
s32 XNetCleanup();                                // 826b9fd8
s32 WsaStartup(u16 version);                      // 827d9040
s32 WsaCleanup();                                 // 827d9050
s32 WsaGetLastError();                            // 827d9198
s32 XNetDnsLookup(const char* name, XNetDns*& dns); // 826ba038
void XNetDnsRelease(XNetDns* dns);                // 826ba050
u32 XNetGetTitleAddress(u32& address);            // 826ba0f8, 0 while there is none
u32 XOnlineStartup();                             // 828cd338
u32 XOnlineCleanup();                             // 828cd398
u32 GetLastError();                               // 826124f8
void Sleep(u32 milliseconds);                     // 826128b8

// events and threads. a handle of 0 is none.
constexpr u32 Infinite = 0xffffffff;
constexpr u32 WaitTimeout = 0x102;
void* CreateEvent(bool manualReset, bool initialState, const char* name); // 826121f0
u32 SetEvent(void* event);                                               // 827a86c0
void ResetEvent(void* event);                                             // 827a8700
void PulseEvent(void* event);                                             // 827a85c8
u32 CloseHandle(void* handle);                                           // 82612078
u32 WaitForSingleObject(void* handle, u32 milliseconds);                  // 82613318
void* CreateThread(u32 stackSize, u32 (*entry)(void*), void* parameter, u32& threadId); // 827a8738
void SetThreadProcessor(void* thread, u32 processor);                     // 82613900
u32 SetThreadPriority(void* thread, s32 priority);                       // 82613828
void SuspendThread(void* thread);                                         // 826138a8
u32 ResumeThread(void* thread);                                          // 827a8748

// what the system does when nothing else takes over its memory
void* DefaultAlloc(u32 size, u32 attributes);     // 82612800
void DefaultFree(void* memory, u32 attributes);   // 82612898
}  // namespace Xdk
