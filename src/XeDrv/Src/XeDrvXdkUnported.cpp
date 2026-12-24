#include "XeDrvXdk.h"

#include "Decomp.h"

namespace Xdk
{
u32 XInputGetState(u32, XInputState&) { NOT_PORTED(0x826127c8); }
u32 XInputSetState(u32, const XInputVibration&) { NOT_PORTED(0x826127d8); }
bool IsWideScreen() { NOT_PORTED(0x825a69b8); }
}  // namespace Xdk
