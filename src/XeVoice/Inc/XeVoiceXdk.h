// the system calls the voice library makes: headsets, profiles and notices. a port puts its own layer here.
#pragma once

#include "Decomp.h"

namespace XeVoice
{
struct Packet;
}

namespace XeVoice::Kernel
{
constexpr u32 ErrorInsufficientBuffer = 0x7a;
constexpr u32 ErrorPending = 0x3e5;

struct Overlapped {
    volatile u32 Result;
};
struct ProfileSetting { // 0x28 bytes
    u32 Id;    // 0x10
    s32 Value; // 0x20
};
struct ProfileSettings {
    u32 Count;
    ProfileSetting* Settings;
};

s32 VoiceCreate(u32 user, u32 maxPackets, void*& headset);
void VoiceClose(void* headset);
// capture fills the packet, otherwise it is played. its status leaves pending when that is done.
s32 VoiceSubmitPacket(void* headset, bool capture, Packet& packet);
bool VoiceHeadsetPresent(void* headset);

u32 UserGetSigninState(u32 user); // 0 is nobody
u32 UserReadProfileSettings(u32 user, const u32* ids, u32 count, u32& size, ProfileSettings* settings, Overlapped* overlapped);
u32 UserCheckPrivilege(u32 user, u32 privilege, bool& allowed);
u32 UserAreUsersFriends(u32 user, const u64& player, bool& friends);
u32 GetOverlappedResult(Overlapped& overlapped);
void CancelOverlapped(Overlapped& overlapped); // returns when the request has ended

void* NotifyCreateListener();
bool NotifyGetNext(void* listener, u32& id);
void NotifyCloseListener(void* listener);
}  // namespace XeVoice::Kernel
