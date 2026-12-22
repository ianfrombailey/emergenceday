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
