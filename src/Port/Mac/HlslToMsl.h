// port: the small hlsl sources of the gfx renderer as metal shading language.
#pragma once

#include <string>

namespace port {

// false if the source uses something the renderer's shaders don't
bool HlslToMsl(const char* source, bool pixel, std::string* out, std::string* error);

}
