#pragma once

#include <chrono>

#include "Decomp.h"

namespace XeVoice
{
inline u64 GetMilliseconds()
{
    return static_cast<u64>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline u32 GetTicks() { return static_cast<u32>(GetMilliseconds()); }
}  // namespace XeVoice
