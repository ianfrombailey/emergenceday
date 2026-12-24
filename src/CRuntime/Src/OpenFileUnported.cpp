#include "OpenFile.h"

#include "Decomp.h"

namespace crt {

s32 CommonMode;
s32 NumOpenedStreams;

FStream* GetFreeStream() { NOT_PORTED(0x828e2288); }
void UnlockStream(FStream*) { NOT_PORTED(0x828d1fa8); }
s32 OpenDescriptor(s32&, const char*, u32, s32, s32) { NOT_PORTED(0x828e2260); }

}
