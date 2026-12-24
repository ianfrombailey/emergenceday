// the parts of the decoder the api calls.
#pragma once

#include "Bink.h"

// 82aee5b8: the sizes of the nine bundle buffers of a movie this wide
void BinkBundleSizes(u32* sizes, u32 width);
// 82af0530: decodes the planes of a frame into the current frame buffers
u32 BinkDecompressPlanes(BINKFRAMEBUFFERS* buffers, u8* maskPlane, u32 maskPitch, const void* data, u32 key, void** bundles, u32 openFlags, u32 binkType);

// 82aec770 / 82aecbd0
BINKAUDIODECOMP* BinkAudioDecompressOpen(u32 rate, u32 channels, u32 flags);
void BinkAudioDecompressClose(BINKAUDIODECOMP* decomp);
// 82aecaa8: decodes one block; next gets the position behind it
void BinkAudioDecompress(BINKAUDIODECOMP* decomp, u8** output, u32* outputBytes, const u8* data, const u8** next);

// 82af10e0: the reader for plain files
s32 BinkFileOpen(BINKIO* io, const char* name, u32 flags);

// the frame pipeline (Planes.cpp). Start: the frame's planes read on a reader thread; the frame buffer it goes into,
// -1 when it is decoded in BinkDoFrame. Finish: the builder may write it, and the frame to show is waited for (false: none
// was started). Close: everything under way finished and the memory given back
s32 BinkPipeStart(const void* owner, BINKFRAMEBUFFERS* buffers, u32 frame, u32 lastFrame, const u8* video, u32 bytes, u32 key, u32 openFlags, u32 binkType, u32 maskPitch, u32 maskLength,
                  u32 largestFrame);
bool BinkPipeFinish(const void* owner, BINKFRAMEBUFFERS* buffers, u32 frame, u32 lastFrame);
void BinkPipeClose(const void* owner);
// everything under way finished (before a frame decoded in BinkDoFrame)
void BinkPipeDrain(const void* owner);
