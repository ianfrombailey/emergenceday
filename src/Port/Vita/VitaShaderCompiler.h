// port: the console's shader compiler kept in a state it can be put back to (used by the compile list alone).
#pragma once

#include <cstddef>
#include <cstdint>

namespace port::vita {

// remembers the compiler as it is now: its data, its thread's values and every block of memory it holds. false when it is not found
bool HoldCompiler();
// puts it back to that state. what it took since is given back, so an internal error or a long shader leaves nothing behind
void ResetCompiler();
// the memory it took since it was held
size_t CompilerTook();
// whether it still makes a small shader
bool IsCompilerWell();

}
