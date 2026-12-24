#include "XeAudioXdk.h"

#include "Decomp.h"

namespace Xdk
{
s32 XAudioRegisterEffects(XAudioEffectRegistration*, u32) { NOT_PORTED(0x824a18d8); }
s32 XAudioUnregisterEffects(const u8*, u32) { NOT_PORTED(0x824a1b00); }
void XAudioShutDown() { NOT_PORTED(0x825e9008); }
s32 XAudioCreateSourceVoice(const XAudioSourceVoiceInit&, XAudioVoice*&) { NOT_PORTED(0x825eb138); }
s32 XAudioCreateSubmixVoice(const XAudioSubmixVoiceInit&, XAudioVoice*&) { NOT_PORTED(0x825e90e8); }
void XAudioAddRefVoice(XAudioVoice*) { NOT_PORTED(0x825e8848); }
s32 XAudioDiscontinuity(XAudioVoice*) { NOT_PORTED(0x825e8c90); }
s32 XAudioSetVoiceOutputs(XAudioVoice*, const XAudioVoiceOutput*, u8) { NOT_PORTED(0x825e8988); }
s32 XAudioQueryEffectSize0(const void*, u32&) { NOT_PORTED(0x825eddd0); }
s32 XAudioCreateEffect0(const void*, void*, XAudioCustomEffect*&) { NOT_PORTED(0x825ede30); }
s32 XAudioQueryEffectSize1(const void*, u32&) { NOT_PORTED(0x825f1f90); }
s32 XAudioCreateEffect1(const void*, void*, XAudioCustomEffect*&) { NOT_PORTED(0x825f1fd8); }
s32 XAudioQueryEffectSize2(const void*, u32&) { NOT_PORTED(0x825ee2d8); }
s32 XAudioCreateEffect2(const void*, void*, XAudioCustomEffect*&) { NOT_PORTED(0x825ee2e8); }
void XAudioReleaseVoice(XAudioVoice*) { NOT_PORTED(0x825e88b0); }
s32 XAudioSubmitPacket(XAudioVoice*, const XAudioPacket&) { NOT_PORTED(0x8249fee8); }
s32 XAudioStartVoice(XAudioVoice*) { NOT_PORTED(0x825eb660); }
s32 XAudioStopVoice(XAudioVoice*) { NOT_PORTED(0x824a02b8); }
s32 XAudioGetVoiceState(XAudioVoice*, u32&) { NOT_PORTED(0x824a03b8); }
s32 XAudioSetPitch(XAudioVoice*, float) { NOT_PORTED(0x825e8e78); }
s32 XAudioSetOutputVolumes(XAudioVoice*, const XAudioEntryVolume*, u8) { NOT_PORTED(0x824a0568); }
s32 XAudioSetEffectParameter(XAudioVoice*, u8, u8, XAudioParameterType, const void*) { NOT_PORTED(0x825e8918); }
void X3DAudioCalculate(const X3DListener&, const X3DEmitter&, X3DResult&) { NOT_PORTED(0x8260f0a8); }
// the host plays no music of its own
void OverrideUserMusic() {}
void RestoreUserMusic() {}
}  // namespace Xdk
