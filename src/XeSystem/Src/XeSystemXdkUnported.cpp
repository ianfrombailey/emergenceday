#include "Decomp.h"
#include "EndianSwap.h"
#include "XeSystemXdk.h"

namespace XeSystem
{
u32 AlignSurface(u32&, u32&, u32&, u32, u32, u32, u32) { NOT_PORTED(0x8221e960); }

namespace Xdk
{
void SetLastStatus(Status) { NOT_PORTED(0x82612fc0); }
void SetLastError(u32) { NOT_PORTED(0x82612fa8); }
u32 WaitForSingleObject(void*, u32) { NOT_PORTED(0x82613318); }
void OutputDebugStringA(const char*) { NOT_PORTED(0x827a8520); }
void RunThreadNotifications(bool) { NOT_PORTED(0x82613ba0); }
void ExTerminateThread(u32) { NOT_PORTED(0x8294ef78); }
Status NtFlushBuffersFile(void*) { NOT_PORTED(0x8294eec8); }
Status NarrowString(const char16_t*, char*&) { NOT_PORTED(0x82ac6f34); }
void FreeNarrowString(char*) { NOT_PORTED(0x82ac6f24); }
Status NtCancelTimer(void*) { NOT_PORTED(0x8294f068); }
Status NtSetTimerEx(void*, const s64&, TimerRoutine, void*, bool, s32) { NOT_PORTED(0x82ac6f84); }
Status NtCreateTimer(void*&, const char*, bool) { NOT_PORTED(0x82ac6f94); }
Status NtDuplicateObject(void*, void**, u32) { NOT_PORTED(0x82ac6fa4); }
void HalveColorsVector(void*, const void*, u32, u32, u32) { NOT_PORTED(0x827affc8); }
void HalveColorsAlphaVector(void*, const void*, u32, u32, u32) { NOT_PORTED(0x827b00c0); }
}  // namespace Xdk
}  // namespace XeSystem
