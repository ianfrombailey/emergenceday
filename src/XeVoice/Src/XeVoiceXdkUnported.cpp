#include "XeVoiceXdk.h"

namespace XeVoice::Kernel
{
s32 VoiceCreate(u32, u32, void*&) { NOT_PORTED(0x82943920); }
void VoiceClose(void*) { NOT_PORTED(0x82943210); }
s32 VoiceSubmitPacket(void*, bool, Packet&) { NOT_PORTED(0x82947620); }
bool VoiceHeadsetPresent(void*) { NOT_PORTED(0x82942c30); }
u32 UserGetSigninState(u32) { NOT_PORTED(0x82942c30); }
u32 UserReadProfileSettings(u32, const u32*, u32, u32&, ProfileSettings*, Overlapped*) { NOT_PORTED(0x829439d8); }
u32 UserCheckPrivilege(u32, u32, bool&) { NOT_PORTED(0x82942c30); }
u32 UserAreUsersFriends(u32, const u64&, bool&) { NOT_PORTED(0x82944388); }
u32 GetOverlappedResult(Overlapped&) { NOT_PORTED(0x82612290); }
void CancelOverlapped(Overlapped&) { NOT_PORTED(0x82943210); }
void* NotifyCreateListener() { NOT_PORTED(0x82941fc0); }
bool NotifyGetNext(void*, u32&) { NOT_PORTED(0x82941748); }
void NotifyCloseListener(void*) { NOT_PORTED(0x82612078); }
}  // namespace XeVoice::Kernel
