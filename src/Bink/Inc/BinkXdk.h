// the xdk functions the bink library calls. the host's xdk layer defines them.
#pragma once

#include "Decomp.h"

namespace Xdk
{
// 826128b8: Sleep
void Sleep(u32 milliseconds);
// 827a9138: GetTickCount
u32 KeTimeStampTickCount();
// 827a8520: OutputDebugStringA
void OutputDebugStringA(const char* text);
// 82612768: XQueryMemoryProtect
u32 XQueryMemoryProtect(const void* address);

// 82611e90 / 82612390 / 827a8168: CreateFileA, ReadFile, SetFilePointer
void* CreateFileA(const char* path, u32 access, u32 share, void* security, u32 disposition, u32 flags, void* templateFile);
u32 ReadFile(void* file, void* buffer, u32 size, u32* read, void* overlapped);
u32 SetFilePointer(void* file, s32 distance, s32* distanceHigh, u32 method);
// 82612078: CloseHandle
u32 CloseHandle(void* handle);

// 827a8738 / 82613900 / 82613828 / 827a8748: CreateThread, XSetThreadProcessor, SetThreadPriority, ResumeThread
void* CreateThread(void* security, u32 stackSize, u32 (*start)(void*), void* parameter, u32 flags, u32* threadId);
u32 XSetThreadProcessor(void* thread, u32 processor);
u32 SetThreadPriority(void* thread, s32 priority);
u32 ResumeThread(void* thread);
// 8294efe0 / 8294efa0: CreateMutexA, ReleaseMutex
void* CreateMutexA(void* security, u32 initialOwner, const char* name);
u32 ReleaseMutex(void* mutex);
// 826121f0 / 827a86c0: CreateEventA, SetEvent
void* CreateEventA(void* security, u32 manualReset, u32 initialState, const char* name);
u32 SetEvent(void* event);
// 82613318 / 827a86b8: WaitForSingleObject, WaitForMultipleObjects
u32 WaitForSingleObject(void* handle, u32 milliseconds);
u32 WaitForMultipleObjects(u32 count, void* const* handles, bool waitAll, u32 milliseconds);

// the source voice calls of xaudio, by address where the name is not known
s32 XAudioVoiceCreate825e9088(const void* parameters, void** voice);
s32 XAudioVoiceDestroy825e88b0(void* voice);
s32 XAudioVoiceSetMix825e8988(void* voice, const void* output);
s32 XAudioVoiceIsRunning825e8a38(void* voice, u8* running);
s32 XAudioVoiceSubmit825e8b38(void* voice, const void* packet, u32 flags);
s32 XAudioVoice825e8b98(void* voice);
s32 XAudioVoiceStart825e8bf0(void* voice, u32 flags);
s32 XAudioVoiceStop825e8c38(void* voice, u32 flags);
s32 XAudioVoice825e8cf8(void* voice, u32* position);
s32 XAudioVoice825e8d50(void* voice, u32* position);
s32 XAudioVoice825e8da8(void* voice, u32 value);
s32 XAudioVoiceSetVolume825e8e00(void* voice, float volume);
s32 XAudioVoiceSetPitch825e8e78(void* voice, float octaves);
}  // namespace Xdk
